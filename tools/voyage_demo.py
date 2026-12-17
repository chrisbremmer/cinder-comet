"""Record an entire Voyage with controller input, without seed or memory edits."""
from io import BytesIO
from pathlib import Path
from argparse import Namespace
from record import capture
from pyboy import PyBoy
import sys

rom=Path('dist/cinder-comet.gbc')
symbols={line.split()[1][1:]:int(line.split()[2],16) for line in rom.with_suffix('.noi').read_text().splitlines() if line.startswith('DEF _')}
gb=PyBoy(BytesIO(rom.read_bytes()),window='null',sound_emulated=True)
gb.set_emulation_speed(0)
mem=gb.memory
frame=0
buttons=[]
def get(off):
    return mem[symbols['p']+off]
def stage():
    return mem[symbols['stage']]
def skip(n):
    global frame
    gb.tick(n,True,True)
    frame+=n
def key(name,n=20):
    buttons.append(f'{frame}:{name}')
    gb.button(name,3)
    skip(n)
def save(name):
    gb.screen.image.save('build/'+name+'.png')
def wait(states,bound=3000):
    prev=-1
    for i in range(bound):
        s=stage()
        if s in states:
            skip(7)
            return
        if prev!=s:
            prev=s
            elapsed=0
        if s==6 and elapsed==80:key('a')
        elif s==8 and elapsed==70:key('a')
        else:skip(1)
        elapsed+=1
    raise RuntimeError((states,stage(),frame))

gb.tick(80,True,True)
skip(90)
key('right',50)
key('a',90)
save('charm')
key('left',75)
key('a',88)
save('map')
for index in range(3):
    assert stage()==15,(frame,stage())
    key('a',58)
    assert stage()==1
    save('voyage')
    for i in range(12):
        key('a',14)
        wait([1,16,17])
        if stage()!=1:break
        skip(10)
    print('Stop',index+1,'spins',get(76),'distance',get(121),'target',get(196),'stage',stage(),flush=True)
    if stage()==16:
        skip(90)
        assert get(120)==1,'different startup sequence, retry timing'
        key('a',95)
    else:
        assert stage()==17 and index==2
skip(71)
save('duel')
c=0
for _ in range(15):
    t=(1,4,0,3,1,5,0,3)[(get(195)+get(191))%8]
    act=2 if get(194)>=3 else 0
    if t>=3 and get(193)>(6 if act else 2):act=1
    if c!=act:key('right' if (act-c)%3==1 else 'left',33)
    c=act
    key('a',62)
    if stage()==16:break
assert stage()==16 and get(120)==2
skip(110)
save('summit')
print('Summit in',get(76),'spins. Capture length',frame)
gb.stop(False)
if len(sys.argv)>1:
    capture(Namespace(rom=rom,output=Path(sys.argv[1]),qa_overdrive=False,boot=80,frames=frame,buttons=buttons,grab=[]))
