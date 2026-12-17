"""Produce a six-screen proof and the reel excerpt from the showcase controls."""
from io import BytesIO
from pathlib import Path
from pyboy import PyBoy
from PIL import Image
from record import SHOWCASE

steps={int(b.split(':')[0]):b.split(':')[1] for b in SHOWCASE}
at=[58,216,700,1140,2543,1680]
card=Image.new('RGB',(3*160+4*4,2*144+4*3),'#20162c')
gb=PyBoy(BytesIO(Path('dist/cinder-comet.gbc').read_bytes()),window='null',sound_emulated=True)
gb.set_emulation_speed(0)
gb.tick(78,True,True)
frames=[]
for f in range(max(at)+1):
    if f in steps:gb.button(steps[f],3)
    gb.tick(1,True,True)
    if f in at:
        i=at.index(f)
        card.paste(gb.screen.image,(4+164*(i%3),4+148*(i//3)))
    if 210<=f<=324 and f%2==0:
        frames.append(gb.screen.image.convert('RGB').resize((480,432),Image.Resampling.NEAREST))
gb.stop(False)
card.resize((992,600),Image.Resampling.NEAREST).save('docs/cinder-comet.png')
frames[0].save('docs/spin.gif',save_all=True,append_images=frames[1:],
               duration=[30,30,40]*20,loop=0,disposal=1)
