from pyboy import PyBoy
from collections import Counter
p=PyBoy("build/bench.gbc",window="null",sound_emulated=True)
p.set_emulation_speed(0)
p.tick(150)
def get(name):
    return p.memory[int(next(l.split()[2] for l in open("build/bench.noi") if l.startswith("DEF _"+name+" ")),16)]
last=get('frame')
m=[];vb=[]
for i in range(600):
    p.tick()
    m.append((get('frame')-last)&255)
    last=get('frame')
    vb.append(get('late'))
    if i==220:p.screen.image.save('build/benchmark.png')
print('Updates per frame',Counter(m),'LY after DMA',Counter(vb))
p.stop(False)
assert sum(m)>=594 and all(144<=x<154 for x in vb)
