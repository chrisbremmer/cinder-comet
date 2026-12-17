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
    for i in range(9):
        pages.add(bytes(mem[0xd000:0xd240]))
        key('a',12)
    assert len(pages)==9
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
    print('PASS 106 paid spins, gross accounting, nine guide pages, record pages, display switches, Frost and 100-spin badge',seen)
    gb.stop(False)

DUEL,JUKEBOX,IGNITE=range(17,20)
ACTIVE,UNLOCK,PATH,HULL,RIVAL,HEAT,ROUND,GOAL=187,189,191,192,193,194,195,196

def duel(reboot=False, recklessly=False):
    global gb,mem
    check(DUEL)
    cursor=0
    for turn in range(18):
        threat=(1,4,0,3,1,5,0,3)[(get(ROUND)+get(PATH))%8]
        bonus=(get(ACTIVE,2)>>9)&1
        blast=get(HEAT)>=3
        attack=2 if blast else 0
        action=1 if threat>=3 and get(RIVAL)>(6 if blast else 2)+bonus else attack
        if recklessly:action=0
        if action!=cursor:key('right' if (action-cursor)%3==1 else 'left')
        cursor=action
        old=(get(ROUND),get(72,4),get(0,4))
        key('a',58)
        assert get(ROUND)==old[0]+1 and (get(72,4),get(0,4))==old[1:]
        if state()==RESULT:return
        check(DUEL)
        if turn==0 and reboot:
            before=tuple(get(i) for i in range(PATH,GOAL))
            s=BytesIO()
            gb.stop(ram_file=s)
            s.seek(0)
            gb=PyBoy(BytesIO(ROM),ram_file=s,window='null',sound_emulated=True)
            mem=gb.memory
            gb.set_emulation_speed(0)
            gb.tick(175)
            check(DUEL)
            assert tuple(get(i) for i in range(PATH,GOAL))==before
            cursor=0
    raise AssertionError("duel failed to resolve")

def voyage():
    start()
    attempts=summits=0
    stages=set()
    picked=set()
    restarted=duelboot=False
    while attempts<35 and (summits<2 or len(picked)<3):
        check(LOBBY)
        key('down');key('a',40)
        check(TRIP)
        charm=attempts%3
        for _ in range(charm):key('right')
        key('a',20)
        picked.add(get(118))
        assert get(118)==charm+1
        path=summits&1
        for current in range(3):
            check(TRIP)
            assert get(116)==current
            stages.add(current)
            if path:key('right')
            key('a',44)
            check(READY)
            assert get(117)==12 and get(118)==charm+1
            assert get(ACTIVE,2)&(1<<(3+current*2+path))
            assert get(GOAL,2)==(12,14,18,20,22,25)[current*2+path]
            for i in range(12):
                spin(True)
                if get(120):
                    gb.tick(45)
                    if get(120)==4:
                        duel(not duelboot)
                        duelboot=True
                    check(RESULT)
                    break
                assert get(117)==11-i
                if not restarted:
                    prev=tuple(get(i) for i in [116,117,118,121,ACTIVE,PATH,GOAL])
                    again()
                    key('down');key('a',38)
                    check(READY)
                    assert prev==tuple(get(i) for i in [116,117,118,121,ACTIVE,PATH,GOAL])
                    restarted=True
            result=get(120)
            assert result in (1,2,3)
            key('a',44)
            if result==2:
                summits+=1
                assert get(100,4)==summits and get(104)&64
                check(LOBBY)
            if result!=1:break
        attempts+=1
    assert stages=={0,1,2} and picked=={1,2,3}
    assert get(UNLOCK,2)==4095 and summits>=2,(get(UNLOCK,2),summits)
    again()
    key('a',36);key('select',36)
    key('up');key('a');key('a')
    assert get(112)==2 and get(100,4)==summits
    key('a')
    assert get(112)==4
    key('b',40)
    key('b',40)
    check(LOG)
    key('b',40)
    check(READY)
    print('PASS 12 relics, 6 branches, station and duel resume, Rose and Jade in',attempts,'journeys and',get(76,4),'spins')
    gb.stop(False)

if __name__=='__main__':
    classic()
    voyage()
