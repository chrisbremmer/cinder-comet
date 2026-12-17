"""Build native captures for the Overdrive guide from the compiled ROM.
Run tools/voyage_demo.py first to capture the unseeded route and duel.
The last row uses the QA Nova vector documented in docs/OVERDRIVE.md.
"""
from io import BytesIO
from pathlib import Path
from pyboy import PyBoy
from PIL import Image
from record import OverdriveReplay, OVERDRIVE

path=Path('dist/cinder-comet.gbc')
rom=path.read_bytes()
symbols={line.split()[1][1:]:int(line.split()[2],16)
         for line in path.with_suffix('.noi').read_text().splitlines()
         if line.startswith('DEF _')}
def open_cart():
    gb=PyBoy(BytesIO(rom),window='null',sound_emulated=True)
    gb.set_emulation_speed(0)
    gb.tick(80)
    return gb

images={}
def snap(name):
    images[name]=gb.screen.image.convert('RGB').copy()
def button(key,ticks=14):
    gb.button(key,3)
    gb.tick(ticks)

gb=open_cart()
gb.tick(90)
snap('title')
button('a',40)
snap('base')
button('start',38)
for _ in range(4):button('down')
button('a',111)
assert gb.memory[symbols['stage']]==18
snap('jukebox')
gb.stop(False)
for key in ['map','duel']:
    images[key]=Image.open('build/'+key+'.png').convert('RGB')

gb=open_cart()
qa=OverdriveReplay(path,rom)
buttons={int(step.split(':')[0]):step.split(':')[1] for step in OVERDRIVE}
mem=gb.memory
frames=[]
for f in range(4200):
    qa.before(mem)
    if f in buttons:gb.button(buttons[f],3)
    gb.tick()
    stage=mem[symbols['stage']]
    step=mem[symbols['step']]
    if 240<=f<344 and f%2==0:
        frames.append(gb.screen.image.convert('RGB').resize((480,432),0))
    if stage==19 and step==42 and mem[symbols['scene']]==0:snap('ignition')
    if stage==4 and step==21 and mem[qa.p+61]==3 and mem[qa.p+58]==3:snap('wild')
    if stage==10 and step==124:snap('nova')
    if qa.done(mem):break
else:raise RuntimeError('Missing Nova')
button('b',38)
snap('slip')
gb.stop(False)
order=['title','base','jukebox','map','duel','slip','ignition','wild','nova']
card=Image.new('RGB',(3*164+4,3*148+4),'#21192f')
for i,key in enumerate(order):
    card.paste(images[key],(4+(i%3)*164,4+(i//3)*148))
card.save('build/native.png')
card.resize((card.width*2,card.height*2),0).save('docs/cinder-comet.png')
frames[0].save('docs/spin.gif',save_all=True,append_images=frames[1:],
               duration=[30,30,40]*18,loop=0,disposal=1)
