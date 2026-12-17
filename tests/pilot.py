"""Controller-only navigation, motion, accounting, Voyage and unlock checks."""
from io import BytesIO
from rom_math import PyBoy, ROM, SYM, word

(LOBBY, READY, ROLL, FALL, FLARE, MARK, FORK, HOLD, PICK, COUNT, AWARD,
 GUIDE, OPTIONS, MENU, LOG, TRIP, RESULT) = range(17)

def start(battery=None):
    global gb, mem
    gb=PyBoy(BytesIO(ROM), ram_file=battery, window='null', sound_emulated=True)
    gb.set_emulation_speed(0)
    mem=gb.memory
    gb.tick(175)
    assert state()==LOBBY

def state():
    return mem[SYM['stage']]

def get(i,size=1):
    return word(mem,i,size)

def key(name,n=10):
    gb.button(name,3)
    gb.tick(n)

def check(target):
    assert state()==target,(target,state())

def again():
    s=BytesIO()
    gb.stop(ram_file=s)
    s.seek(0)
    start(s)

def spin(quick=False):
    check(READY)
    begin=get(76,4)
    cash=get(72,4)
    stake=get(106)
    previous=None
    stages=set()
    stops=[]
    key('a',4)
    for frame in range(4000):
        s=state()
        if s!=previous:
            elapsed=0
            previous=s
        elapsed+=1
        stages.add(s)
        if s==READY and get(76,4)==begin+1 and get(55)==7:
            gb.tick(9)
            break
        if s==ROLL:
            stop=mem[SYM['reelStops']]
            if not stops or stops[-1][0]!=stop:stops.append((stop,frame))
        if s in (FORK,PICK) and elapsed==12:key('a',6)
        elif quick and s in (ROLL,FALL,FLARE,HOLD,MARK,COUNT,AWARD) and elapsed%14==6:
            key('a',5)
        else:gb.tick(1,False,False)
    else:raise AssertionError(('unfinished spin',state(),begin))
    gross=get(4,4)
    assert get(72,4)==min(9999999,(1000 if cash<stake else cash)+gross-stake)
    assert get(76,4)==begin+1
    assert all(v<=7 for v in mem[SYM['p']+22:SYM['p']+37])
    return stops,stages

def classic():
    start()
    key('a',35)
    check(READY)
    key('left',16)
    assert get(106)==10
    key('right',16)
    assert get(106)==1
    stops,_=spin()
    assert [x[0] for x in stops[:5]]==list(range(5)),stops
    assert all(stops[i][1]-stops[i-1][1]==9 for i in (2,3,4)),stops
    print('PASS sequential stops',stops[:5])
    key('down',30)
    check(GUIDE)
    pages=set()
    for i in range(7):
        pages.add(bytes(mem[0xd000:0xd240]))
        key('a',12)
    assert len(pages)==7
    key('b',36)
    check(READY)
    key('start',30)
    check(MENU)
    key('down');key('down');key('a',32)
    check(LOG)
    key('right');key('right');key('b',32)
    check(MENU)
    key('b',32);key('select',32)
    check(OPTIONS)
    key('down');key('down')
    for _ in range(3):
        key('a');key('down')
    key('b',35)
    assert (get(109),get(110),get(111))==(1,1,1)
    again()
    key('a',36)
    assert (get(109),get(110),get(111))==(1,1,1)
    seen=set()
    for i in range(105):
        _,stages=spin(True)
        seen.update(stages)
    assert get(76,4)==106 and get(104)&32
    key('select',34)
    key('up')
    key('a')
    assert get(112)==1
    key('b',35)
    again()
    assert get(112)==1 and get(76,4)==106
    print('PASS 106 paid spins, gross accounting, seven guide pages, record pages, display switches, Frost and 100-spin badge',seen)
    gb.stop(False)

def voyage():
    start()
    key('down')
    key('a',32)
    check(TRIP)
    stages=set()
    attempts=0
    picked=set()
    while attempts<15:
        check(TRIP)
        current=get(116)
        stages.add(current)
        if current==1:key('right')
        if current==2:key('left')
        key('a',38)
        check(READY)
        assert get(117)==12 and get(118)==current+1
        picked.add(get(118))
        for i in range(12):
            spin(True)
            if get(120):
                gb.tick(30)
                check(RESULT)
                break
            assert get(117)==11-i
            if get(76,4)==1:
                prev=(get(116),get(117),get(118),get(121,2))
                again()
                key('down');key('a',38)
                check(READY)
                assert prev==(get(116),get(117),get(118),get(121,2))
        result=get(120)
        assert result in (1,2,3)
        key('a',37)
        if result==2:
            check(LOBBY)
            assert get(100,4)==1 and get(104)&64
            again()
            key('a',36);key('select',36)
            key('up');key('a');key('a')
            assert get(112)==2 and get(100,4)==1
            break
        if result==3:
            attempts+=1
            check(LOBBY);key('down');key('a',38)
    else:raise AssertionError('No summit reached')
    assert stages=={0,1,2} and picked=={1,2,3}
    print('PASS route resume, three stations, three charms, Summit badge and Rose after reboot in',get(76,4),'paid spins')
    gb.stop(False)

if __name__=='__main__':
    classic()
    voyage()
