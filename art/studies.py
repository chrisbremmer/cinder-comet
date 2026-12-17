"""160 × 144 RGB555 cabinet layout studies. Leaves two colors in many frame tiles."""
from PIL import Image, ImageDraw
from pathlib import Path
import math
import random

def palette(s):
    return [tuple(round(round(int(c[i:i+2],16)*31/255)*255/31) for i in (0,2,4)) for c in s.split()]

def text(d,x,y,s,k=3,stretch=1,stroke=1):
    glyphs={
    ' ': [0]*5, '0':[7,5,5,5,7], '1':[2,6,2,2,7], '2':[7,1,7,4,7], '3':[7,1,7,1,7],
    '4':[5,5,7,1,1], '5':[7,4,7,1,7], '6':[7,4,7,5,7], '7':[7,1,2,2,2], '8':[7,5,7,5,7],
    '9':[7,5,7,1,7], 'A':[2,5,7,5,5], 'B':[6,5,6,5,6], 'C':[3,4,4,4,3], 'D':[6,5,5,5,6],
    'E':[7,4,6,4,7], 'F':[7,4,6,4,4], 'G':[3,4,5,5,7], 'H':[5,5,7,5,5], 'I':[7,2,2,2,7],
    'J':[7,1,1,5,2], 'K':[5,5,6,5,5], 'L':[4,4,4,4,7], 'M':[5,7,7,5,5], 'N':[5,7,7,7,5],
    'O':[2,5,5,5,2], 'P':[6,5,6,4,4], 'Q':[2,5,5,7,3], 'R':[6,5,6,5,5], 'S':[3,4,2,1,6],
    'T':[7,2,2,2,2], 'U':[5,5,5,5,7], 'V':[5,5,5,5,2], 'W':[5,5,7,7,5], 'X':[5,5,2,5,5],
    'Y':[5,5,2,2,2], 'Z':[7,1,2,4,7], '+':[0,2,7,2,0]}
    for j,a in enumerate(s):
        bx=x+(j*4-len(s)*2)*stretch
        for dy,v in enumerate(glyphs[a]):
            for dx,b in enumerate((4,2,1)):
                if v&b:
                    x0=bx+dx*stretch; y0=y+dy*stretch
                    d.rectangle([x0,y0,x0+stretch-1,y0+stretch-1],k)
def star(d,x,y,k=3,r=2):
    d.line([x-r,y,x+r,y],k)
    d.line([x,y-r-1,x,y+r+1],k)

def create(moth):
    bg='100d23' if moth!=2 else '081723'
    rgb=palette(' '.join(bg+' '+s for s in [
        '643b35 e29e42 fff1a1', '8e2643 f65342 ffc767', '146275 32dbc8 caffdf',
        '423482 b863fe f7d5ff','6c2757 f05291 ffe4ab','2b3868 639dce defffc',
        '313554 7c87ba f5f3ff','542956 af5646 ffaa4a']))
    img=Image.new('P',(160,144))
    img.putpalette(sum((list(s) for s in rgb),[]))
    d=ImageDraw.Draw(img)
    random.seed(235)
    def ring(x,y,r,k):
        d.ellipse((x-r,y-r,x+r,y+r),k)
    def mothwing(x,y,r,wide,k):
        for s in [-1,1]:
            def shape(points,c):
                d.polygon([(x+s*round(u*r/10),y+round(v*r/10)) for u,v in points],c)
            shape([(0,-3),(6,-7),(10,-8),(9,-3),(6,1),(7,3),(5,8),(0,4)],k+1)
            shape([(0,-1),(6,-6),(8,-6),(5,-1),(2,0)],k+2)
            shape([(1,2),(5,2),(4,6)],k+2)
            ring(x+s*r//2,y-r//3,r//8,k+3)
            d.line([x,y-3,x+s*3,y-8],k+3)
        d.line([x,y-3,x,y+5],k+3,2)
    def symbol(x,y,n):
        if moth==2 and n==3:
            for s in [-1,1]:
                d.polygon([(x+s*8,y+6),(x+s*6,y+1),(x+s*5,y-5),(x,y-7),(x,y+6)],1)
            ring(x,y+6,3,2)
            d.polygon([(x-6,y+3),(x-5,y-5),(x,y-7),(x+2,y-5),(x+3,y+3)],2)
            d.line([x-3,y-3,x-4,y+1],3,2)
            d.line([x-8,y+4,x+7,y+4],3,2)
            ring(x,y-7,2,2)
        elif moth==2 and n==1:
            d.line([x-6,y+6,x+3,y-3],10,3)
            d.line([x-6,y+6,x-3,y+9],11,2)
            d.line([x-3,y+3,x,y+6],11,2)
            ring(x+4,y-4,5,10);ring(x+4,y-4,3,8)
            d.arc([x-1,y-9,x+9,y+1],180,270,11,2)
        elif moth==2 and n==5:
            d.polygon([(x-8,y+7),(x-5,y-2),(x+1,y-6),(x+8,y-8),(x+5,y+2),(x-1,y+5)],22)
            d.polygon([(x-8,y+7),(x+8,y-8),(x+5,y+2),(x-1,y+5)],21)
            d.line([x-9,y+8,x+7,y-7],23)
            for n2 in (-2,2):
                d.line([x+n2,y+5-n2,x+n2-1,y+3-n2],20)
        elif n==0:
            for a in range(6):
                t=a*math.pi/3
                u=x+round(6*math.cos(t)); v=y+round(6*math.sin(t))
                ring(u,v,4,17); ring(u,v,3,18); d.line([u-1,v-2,u+1,v-2],19)
            ring(x,y,4,16); ring(x,y,2,19)
        elif n==1:
            d.polygon([(x-9,y-3),(x-5,y-8),(x+5,y-8),(x+9,y-3),(x,y+8)],9)
            d.polygon([(x-9,y-3),(x,y-3),(x,y+8)],10)
            d.polygon([(x-8,y-4),(x-5,y-8),(x+5,y-8),(x+8,y-4)],10)
            d.polygon([(x-4,y-3),(x+3,y-3),(x,y+7)],11)
            d.line([x-8,y-4,x,y-4],11)
            star(d,x-5,y-7,11)
        elif n==2:
            ring(x,y,9,13);ring(x-1,y-1,8,14);ring(x+3,y-4,8,12)
            star(d,x+5,y-4,15,3);d.arc([x-8,y-8,x+8,y+8],120,215,15,1)
        elif n==3:
            if moth:mothwing(x,y,11,10,0)
            else:
                d.polygon([(x,y-10),(x-7,y-4),(x-5,y-3),(x-9,y+2),(x-7,y+7),(x,y+10),(x+8,y+6),(x+9,y-4),(x+6,y-2)],5)
                d.polygon([(x+1,y-7),(x-5,y+1),(x-6,y-1),(x-7,y+5),(x,y+9),(x+6,y+4)],6)
                d.polygon([(x+1,y-2),(x-4,y+5),(x-1,y+8),(x+4,y+6)],7)
        elif n==4:
            ring(x,y,9,1); ring(x-1,y-1,8,2); ring(x-1,y-1,6,1)
            d.arc([x-9,y-9,x+7,y+7],175,273,3,2)
            for s in (-1,1):
                d.line([x+s*4,y-3,x+s*3,y+3,x,y-2],3,2)
        elif n==5:
            d.polygon([(x-10,y-5),(x-5,y),(x,y-7),(x+5,y),(x+10,y-5),(x+7,y+6),(x-7,y+6)],1)
            d.polygon([(x-10,y-5),(x-5,y),(x,y-7),(x+5,y),(x+9,y-5),(x+5,y+3),(x-8,y+3)],2)
            d.line([x-7,y+5,x+6,y+5],3);star(d,x,y-6,3)
        elif n==6:
            d.rounded_rectangle([x-8,y-7,x+8,y+6],2,21);d.rectangle([x-6,y-5,x+6,y+4],22)
            for s in (-1,1):ring(x+s*8,y,2,20)
            star(d,x,y,23,3)
        else:
            d.rounded_rectangle((x-6,y-9,x+6,y+8),2,9);ring(x,y,8,9)
            ring(x,y,6,10);ring(x-1,y,4,11);d.line([x,y-4,x,y+3],9);d.line([x-7,y-8,x+7,y-8],11)
    if moth==2:
        for i in range(45):d.point([random.randrange(160),random.randrange(32)],22)
        ring(79,25,22,21);ring(79,25,19,22);ring(79,25,17,20)
        for x,s in [(71,-1),(87,1)]:
            d.polygon([(79,10),(x+s*11,2),(x+s*8,20),(79,30)],21)
            ring(x,17,8,22);ring(x,17,6,20);ring(x,17,4,23);ring(x,17,3,20)
            star(d,x-2,15,23,1)
            d.line([79,14,x+s*8,7],23,2)
        d.polygon([(76,19),(82,19),(79,24)],23)
    elif moth:
        for i in range(64):
            x=random.randrange(160);y=random.randrange(32)
            d.point((x,y),random.choice([13,14,15]))
        ring(79,26,24,13);ring(79,26,22,14);ring(79,25,19,13);ring(79,25,16,12)
        mothwing(80,16,18,10,12)
        for x in [4,49,109,154]:star(d,x,15,15)
    else:
        for i in range(32):
            x=random.randrange(160);y=random.randrange(32)
            d.point((x,y),6)
        ring(79,24,22,5);ring(79,24,20,6);ring(79,24,16,7)
        for x in range(0,160,4):
            h=random.randrange(7,20)
            d.rectangle([x,31-h,x+3,31],4)
            if x%8==0:d.line([x+1,32-h,x+1,33-h],6)
        for x in range(0,133,16):
            d.rectangle([x,24,x+13,29],5)
            ring(x+4,30,1,7);ring(x+9,30,1,7)
            d.line([x+1,25,x+10,25],7)
        d.rectangle([140,25,154,29],5);d.rectangle([149,22,152,26],5);d.line([148,22,153,22],7);ring(145,29,2,7);ring(153,30,1,7)
        for x,y,r in [(146,21,1),(140,19,1),(133,17,2),(126,14,3),(120,12,2)]:ring(x,y,r,6)
    for x,v,name in [(28,'02480','GRAND'),(132,'0520','MAJOR')]:
        d.rounded_rectangle((x-21,2,x+20,22),3,0,1)
        text(d,x,4,name,2);text(d,x,10,v,3,2)
    d.rectangle([0,32,159,119],1)
    d.rectangle([5,33,154,117],0,2)
    for x in range(10,150,8):
        d.rectangle([x,35,x+4,37],3 if x%16==2 else 1)
        d.rectangle([x,118,x+4,119],3 if x%16==2 else 1)
    board=([0,1,3,4,2,3,2,0,1,5,1,5,4,3,0] if moth else [6,1,3,4,7,3,2,6,1,5,1,5,4,3,6])
    for i,n in enumerate(board):
        x=16+32*(i%5);y=52+24*(i//5)
        d.rectangle([x-11,y-10,x+10,y+10],0)
        symbol(x,y,n)
    for x in range(28,154,32):
        k=12 if moth else 0
        d.line([x,40,x,111],k+1);d.line([x+6,40,x+6,111],k+1)
        for y in (52,76,100):
            d.polygon([(x+1,y),(x+3,y-4),(x+5,y),(x+3,y+4)],k+2)
            d.point([x+3,y-1],k+3)
    for x,v,name in [(28,'03506','BANK'),(79,'05','BET'),(132,'0200','WIN')]:
        text(d,x,121,name,2);text(d,x,128,v,3 if x!=132 else 11,2)
    d.line([0,140,159,140],2);d.line([0,141,159,141],1)
    return img.convert('RGB')

if __name__=='__main__':
    for mode,name in enumerate(('ember','moonmoth','belltower')):
        p=create(mode)
        p.save(name+'.png'); p.resize((640,576),Image.Resampling.NEAREST).save(name+'4.png')
