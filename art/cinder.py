"""Cinder Comet | Hand-drawn pixel masters for GBC indexed-color backgrounds.

Every 8-square on a plate has its own four-color ramp. All shades are quantized
up front, preventing surprises when the art is encoded as 15-bit cartridge color.
"""
from pathlib import Path
from PIL import Image, ImageDraw
import random

RAMPS = [
    "100d20 80402a f8b13a fff4ac", # 0 cast brass
    "100d20 8c1f3d ff4933 ffcd4a", # 1 burning coal
    "100d20 145772 15dab6 cdffe4", # 2 ghost light
    "100d20 503792 b373ff ffe0ff", # 3 violet hour
    "100d20 9c3924 ff7a11 fff28c", # 4 dragon gold
    "100d20 303258 6e8cb7 c5f0ff", # 5 gunmetal
    "100d20 902568 ff6b9d fff0df", # 6 ticket stock
    "100d20 482239 c05d39 ffc848", # 7 old copper
]

def new(w,h,ramps=RAMPS):
    p=Image.new('P',(w,h))
    p.putpalette([round(round(int(hexval[i:i+2],16)*31/255)*255/31)
                  for ramp in ramps for hexval in ramp.split() for i in (0,2,4)])
    return p

def tint(p,rect,k):
    x0,y0,x1,y1=rect
    for i in (x0,y0,x1,y1):
        assert i%8==0,rect
    for y in range(y0,y1):
        for x in range(x0,x1):
            p.putpixel((x,y),k*4+(p.getpixel((x,y))&3))

def stamp(p,x,y,pattern,flip=False):
    for v,row in enumerate(pattern.strip().split()):
        for u,c in enumerate(reversed(row) if flip else row):
            if c!='.':p.putpixel((x+u,y+v),int(c))

def export(p,path):
    """Verify palette assignment and report raw tile budget."""
    seen=set()
    for y in range(0,p.height,8):
        for x in range(0,p.width,8):
            data=p.crop((x,y,x+8,y+8)).tobytes()
            assert len({c//4 for c in data})==1,(path,x,y)
            seen.add(bytes(c&3 for c in data))
    print('%s: %d distinct tiles'%(path,len(seen)))
    p.save(path)

# Dots are untouched, 0 cuts through, 1 = carved shadow, 2 = body, 3 = rim light.
# Keep empty rows above and below for the independently travelling drum masks.
GLYPHS=[
(5, '''
.......11...........
......22211...1.....
.....23223321121....
....3222233212221...
...323330200222211..
..2322202000022111..
..3220022110001111..
..22000122110000121.
.122000012221000121.
.21200000121100211..
..0120000012000211..
..1012000001222111..
.21102222221221111..
.1211111211100111...
..12111100111111....
...1111111..111.....
.....1111111........
'''),
(1, '''
..........2.........
..........22...1....
.....1...1221..2....
.....2..122221......
....12..2222211..1..
..1.12122222221..2..
..2.122222322211.21.
.121222223322221221.
.122222123332222221.
.122221123333222221.
.122221233333223221.
.122223333333333221.
..1222333333333321..
..1122233333333221..
...11222333333211...
.....1122233221.....
.......112211.......
'''),
(2, '''
........3333........
.......32..12.......
.......32..12.......
.....3223332221.....
....321111111121....
...23333322222221...
....1.21111121.1....
....1.22233221.1....
....1.22333322.2....
....1.22333322.2....
....1.23333332.2....
....1.22333322.2....
....1.22233221.1....
....2.12222211.2....
...12321111112221...
...33222222222221...
....111111111111....
'''),
(3, '''
........12222.......
......23332....3....
.....33221.....3....
....33221.....232...
...332211...2333332.
...322211.....232...
..2322211......3....
..23222211.....3....
..23222221..........
..2322222211.....12.
...3222222221111221.
...2322222222222211.
....23222222222221..
.....222222222211...
......1222222111....
........111111......
'''),
(0, '''
.........33.........
........3223........
.........21.........
..3......32......3..
.333....3321....333.
..32....3222....32..
..332..322221..322..
..2322233212223221..
...32223231122222...
...32123213122121...
...32223231122221...
...12222222222211...
....111111111111....
....333322222222....
....211211211211....
....233222222221....
.....1111111111.....
'''),
(1, '''
..........3333......
.33332222.11221.....
..2111121..22.......
..2331121..21.......
..2321121.322211....
..222222332223321...
..2111122122322221..
..2222222122320321..
..2111112122322221..
..233222222223321...
..111111111111111...
.322222222222223331.
..11221..1221.12121.
..120121.1201.21212.
..12221..1221.21212.
...111....11.1111111
''',[1,4,0,1,1,0,5,5,1]),
(4, '''
..33...........11...
...2331.....12221...
....233221122221....
.22..1232222222.2...
..222222222322121...
...1122110223221....
.12222333002222221..
...1222332022233322.
....122211222222201.
..12322222211122211.
.12221122213311111..
....112221.3..3.....
...122221111111122..
..1222212222222221..
..122221122211111...
.122222212221.......
.111122211211.......
''',[0,4,1,1,4,4,1,4,0]),
(6, '''
........33..........
.......2332.........
..3333333333222221..
.332222222222222221.
.321113111111211121.
.3212.32.3..32.2121.
..312.2..3..22.212..
...12..23332.2.21...
...12.33333332.21...
...12..23332.2.21...
..212..32.23.2.212..
.3212.22...222.2121.
.321113111111211121.
.222222222222222221.
..1111111111111111..
........2112........
.........11.........
''')]

def symbols():
    sheet=new(len(GLYPHS)*24,24)
    for i,(base,pattern,*extra) in enumerate(GLYPHS):
        p=new(24,24)
        stamp(p,2,3,pattern)
        d=ImageDraw.Draw(p)
        d.line((23,4,23,19),1)
        for j,v in enumerate(extra[0] if extra else [base]*9):
            x=j%3*8;y=j//3*8
            tint(p,(x,y,x+8,y+8),v)
        sheet.paste(p,(24*i,0))
    return sheet
if __name__=='__main__':
    export(symbols(),'symbols.png')

# Dragon couchant over the jackpot dials. One half, reflected about x=75.5.
MASK = """
.........................3..
..33....................33..
...332...........2..2..332..
...33221.........22.223322.3
....33221........12212222.33
....2332221......12222212232
.....2322222....112211223222
......32212221..123322122221
.......322221212233322212211
........22222321322222211232
...222...1222212322222112332
....232221112221222221123322
.....22333222111212211233221
......1233222233221112332211
.......112222223333223322112
......2211111112223332221122
.....32222100011122222211222
....322221033300111222112221
...2211221033333001111122211
...11.1221033330333011222112
.....12222133320333012221122
....122211102220332012211222
...1222112221110221121122322
...2211.12222221111211233322
..121..122211122221112332222
..11..1221100111111122222222
.....12110033000000122001222
....111000033000000121000222
..00000000023000000012111222
...........21000000001222221
............1.........11111.
............................
"""

def mirror(p,x,y,w,h):
    q=p.crop((x,y,x+w,y+h))
    p.paste(q.transpose(Image.Transpose.FLIP_LEFT_RIGHT),(x+w,y))

LABELS = {
'A':[14,17,17,31,17,17], 'B':[30,17,30,17,17,30], 'K':[17,18,28,18,17,17],
'N':[17,25,21,21,19,17], 'E':[31,16,30,16,16,31], 'T':[31,4,4,4,4,4],
'W':[17,17,21,21,21,10], 'I':[14,4,4,4,4,14],
}

def cabinet():
    p=new(160,144); d=ImageDraw.Draw(p)
    # Top riser, inlaid bolts and stepped brass bezel
    for x in range(0,160,8):
        stamp(p,x,0,"""
        11111111
        32222223
        11233211
        01122110
        00111100
        00000000
        00000000
        00000000
        """)
        stamp(p,x,24,"""
        00000000
        00111100
        11222211
        23333332
        22111122
        11111111
        22222222
        10000001
        """)
    for y in (8,16):
        stamp(p,0,y,"""
        12201112
        13311112
        23320012
        21121012
        21121012
        12211012
        11100112
        11000112
        """)
        p.paste(p.crop((0,y,8,y+8)).transpose(Image.Transpose.FLIP_LEFT_RIGHT),(144,y))
    for y in range(8,24):
        d.line([48,y,103,y],0)
    d.rectangle((48,0,103,31),0)
    for x in [48,52,56]:
        d.line([x,30,x,19-(x-48)//2],1)
        d.line([x+1,30,x+1,26-(x-48)//2],2)
    d.line([48,30,75,30],2)
    stamp(p,48,0,MASK)
    mirror(p,48,0,28,32)
    tint(p,(0,0,152,8),0)
    tint(p,(0,24,152,32),0)
    tint(p,(48,0,104,32),1)
    for x in [48,88]:
        tint(p,(x,0,x+16,8),0)
    for x in [56,80]:
        tint(p,(x,16,x+16,24),4)
    tint(p,(72,16,80,32),4)
    # Tall side pillars. Lamps share a special palette with nothing but the lights.
    for y in range(32,104,24):
        stamp(p,0,y,"""
        1122111122223210
        1232121121122210
        1321133321112210
        1210233321012210
        1100233321002210
        1000122210001210
        1000011100001210
        1000000000001110
        1000111110001110
        1001222221001210
        1012333322101210
        1123333322111210
        1123322222111210
        1012222211101210
        1001111111001210
        1000000000001110
        1000011100001110
        1000122210001210
        1100233321001210
        1210233321012210
        1321133321112210
        1232121121122210
        1122111122223210
        1111111111111110
        """)
    p.paste(p.crop((0,32,16,104)).transpose(Image.Transpose.FLIP_LEFT_RIGHT),(136,32))
    for x in [0,136]:
        tint(p,(x,32,x+16,104),7)
    for y in range(0,104,8):
        stamp(p,152,y,"""
        01222110
        01232210
        01232110
        01222110
        01121110
        01111110
        00111000
        00000000
        """)
    tint(p,(152,0,160,104),7)
    # Bottom bar with chevron ends.
    for x in range(0,160,8):
        stamp(p,x,104,"""
        00000000
        32222223
        11111111
        01222210
        00122100
        11111111
        00000000
        00000000
        """)
        stamp(p,x,128,"""
        00000000
        00000000
        11111111
        22222222
        11111111
        00000000
        00000000
        00000000
        """)
    for x in (0,64,88,152):
        stamp(p,x,112,"""
        00000000
        00011000
        00122100
        01233210
        01233210
        00122100
        00011000
        00011000
        00011000
        00011000
        00011000
        00011000
        00122100
        01233210
        00122100
        00011000
        """)
    for x,label in [(36,'BANK'),(80,'BET'),(124,'WIN')]:
        xx=x-3*len(label)
        for letter in label:
            for v,row in enumerate(LABELS[letter]):
                for i in range(5):
                    if row & (16>>i):
                        d.point((xx+i,112+v),3 if v<2 else 2)
            xx+=6
    tint(p,(96,112,152,120),2)
    return p

def layout():
    p=cabinet(); s=symbols(); d=ImageDraw.Draw(p)
    for i,n in enumerate([5,1,6,7,4,0,2,3,0,1,7,4,2,3,5]):
        p.paste(s.crop((24*n,0,24*n+24,24)),(16+24*(i%5),32+24*(i//5)))
    from studies import text
    for x,y,l,k in ((28,9,'GRAND',2),(124,9,'MAJOR',2),(28,17,'20384',3),(124,17,'12562',3),
                    (36,121,'0002500',3),(80,121,'10',3),(124,121,'0000200',11),(80,137,'A  SPIN    DOWN  PAYS    START  MENU',23)):
        for i,letter in enumerate(l):
            text(d,x+(2*i+1-len(l))*(4 if y<136 else 2),y,letter,k)
    return p
if __name__=='__main__':
    export(cabinet(),'cabinet.png')
    layout().save('layout.png')

# Illustrated plates use different ramps, but #0 remains full-bright hand lettering.
ILLUSTRATION = [
    RAMPS[0], RAMPS[1],
    "100d20 095066 36cdc5 d7ffef",
    "100d20 342958 774769 d37176",
    RAMPS[4],
    "100d20 352750 775588 e29896",
    "100d20 663059 e35140 ff9e51",
    "100d20 56273f af423f ff7d3a",
]

CAST = {
'C': ['111111','111111','110000','110000','110000','110000','110000','111111','111111'],
'I': ['1111','1111','0110','0110','0110','0110','0110','1111','1111'],
'N': ['1100011','1110011','1110011','1111011','1101111','1100111','1100111','1100011','1100011'],
'D': ['111110','111111','110011','110011','110011','110011','110011','111111','111110'],
'E': ['111111','111111','110000','111110','111110','110000','110000','111111','111111'],
'R': ['111110','111111','110011','110011','111110','111100','110110','110011','110011'],
'O': ['011110','111111','110011','110011','110011','110011','110011','111111','011110'],
'M': ['11000011','11100111','11111111','11011011','11011011','11000011','11000011','11000011','11000011'],
'T': ['111111','111111','001100','001100','001100','001100','001100','001100','001100'],
}

def word(p,s,y,lean=4):
    masks=[]
    for a in s:
        g=CAST[a]
        q=Image.new('1',(len(g[0])*3,18))
        d=ImageDraw.Draw(q)
        for v,r in enumerate(g):
            for u,c in enumerate(r):
                if c=='1':d.rectangle((3*u,2*v,3*u+2,2*v+1),1)
        # Cut angular corners into cast letters.
        for x,dx in [(0,1),(q.width-1,-1)]:
            for z,dz in [(0,1),(17,-1)]:
                if a in 'CO' or (a in 'DR' and dx<0 and (z==0 or a=='D')):
                    for i in range(3):
                        for j in range(3-i):
                            d.point((x+dx*i,z+dz*j),0)
        masks.append(q)
    x=(160-sum(q.width for q in masks)-3*(len(s)-1)-lean)//2
    ink=set()
    for q in masks:
        for v in range(18):
            for u in range(q.width):
                if q.getpixel((u,v)):
                    ink.add((x+u+((17-v)*lean)//17,y+v))
        x+=q.width+3
    d=ImageDraw.Draw(p)
    for x,v in ink:
        d.rectangle([x-1,v-1,x+2,v+4],0)
    for x,v in ink:
        d.point((x+1,v+3),1)
        d.point((x+1,v+2),1)
    for x,v in ink:
        color=3 if v-y<5 else 2
        if v-y in (8,9):color=1
        if v-y>13:color=3
        if (x+1,v) not in ink:color=2 if color==3 else 1
        elif (x-1,v) not in ink or (x,v-1) not in ink:color=3
        if (x,v+1) not in ink:color=1
        d.point((x,v),color)

def twinkle(d,x,y,k=3,r=2):
    d.line([x-r,y,x+r,y],k)
    d.line([x,y-r-1,x,y+r+1],k)
    if r>2:
        d.line([x-1,y-1,x+1,y+1],k)
        d.line([x-1,y+1,x+1,y-1],k)

def disc(d,x,y,r,k):
    d.ellipse([x-r,y-r,x+r,y+r],k)

def locomotive(p):
    d=ImageDraw.Draw(p)
    # Three passenger carriages banking toward the viewer.
    for a,b in [(0,8),(10,23),(25,43),(45,67)]:
        t=89-b//3
        u=94+b//7
        d.rectangle((a,t,b,u),0)
        d.line((a,t,b,t),2)
        d.line((a,t+2,b,t+2),1)
        for x in range(a+1,b-2,4):
            d.rectangle((x,t+4,x+2,t+5+b//14),1)
            d.rectangle((x,t+5,x+1,t+5+b//14),3)
        d.line((a,t+9+b//14,b,t+9+b//14),2)
        d.line((a,u-3,b,u-3),1)
        d.rectangle((b+1,t+2,b+1,u-5),1)
        for x in (a+2,b-3):
            disc(d,x,u,max(1,b//16),1)
            disc(d,x,u,max(0,b//16-1),0)
    # Cab roof, recessed skylights, boiler and chimney against the sunset.
    d.polygon([(46,58),(70,52),(80,56),(80,83),(47,83)],0)
    d.line([(43,58),(70,51),(81,55)],2,2)
    d.line([(46,60),(69,54),(78,57)],1)
    d.polygon([(49,63),(62,59),(62,73),(49,75)],1)
    d.polygon([(50,63),(60,60),(60,71),(50,73)],3)
    d.line((54,61,54,73),0,2)
    d.line((50,65,61,62),2)
    d.rounded_rectangle((68,58,76,72),3,0,1)
    d.line((69,60,72,59),2)
    d.polygon([(83,49),(105,49),(101,56),(101,66),(87,66),(87,56)],0)
    d.line((83,49,105,49),1)
    d.line((84,51,104,51),2)
    d.line((88,57,100,57),1)
    d.line((89,58,89,65),1,2)
    d.polygon([(57,76),(87,62),(114,76),(117,97),(56,97)],0)
    d.line([(59,76),(86,64)],2,2)
    d.line([(59,79),(87,68)],1,3)
    d.line((51,82,78,82),2)
    for x in [64,73]:
        d.line((x,77,x+1,89),1,2)
    d.rectangle((42,87,126,94),0)
    d.line((43,87,124,87),2)
    d.line((46,90,119,90),1)
    # Cast wheels with spokes, golden hubs and offset axle bar.
    for x,r in [(49,5),(61,7),(78,9)]:
        y=89+r
        disc(d,x,y,r+1,0)
        disc(d,x,y,r,1)
        disc(d,x,y,r-1,0)
        d.arc((x-r,y-r,x+r,y+r),28,165,2)
        for a,b in [(r-1,0),(0,r-1),(r-2,r-2),(2-r,r-2)]:
            d.line((x+a,y+b,x-a,y-b),1)
        disc(d,x,y,r//3,2);disc(d,x,y,1,3)
    d.line((46,95,76,102),0,3)
    d.line((46,94,76,101),2)
    d.line((46,95,76,102),1)
    # Cowcatcher.
    d.polygon([(86,93),(123,93),(141,111),(82,111)],0)
    for x in range(87,124,4):
        d.line((x,95,x+(x-94)//2,109),1,2)
        d.line((x,95,x+(x-94)//2,107),2)
    d.line((84,110,141,110),2,2)
    d.line((84,111,141,111),1)
    d.rectangle((81,90,126,97),0)
    d.line((80,92,126,92),2)
    d.line((80,94,126,94),1)
    # Dragon on the cast faceplate.
    disc(d,99,79,18,0)
    disc(d,99,79,17,1)
    disc(d,99,79,16,0)
    stamp(p,72,61,MASK.replace('.','0'))
    mirror(p,72,61,28,32)
    for x in (81,118):
        disc(d,x,91,5,0)
        disc(d,x,91,4,1)
        disc(d,x,91,3,2)
        disc(d,x,91,2,3)
        twinkle(d,x,91,3,4)

def title():
    p=new(160,144,ILLUSTRATION);d=ImageDraw.Draw(p)
    rng=random.Random(86)
    for i in range(80):
        x=rng.randrange(160);y=rng.randrange(54)
        d.point((x,y),rng.randint(1,3))
    for y in range(48,96):
        d.line((0,y,159,y),1 if y<65 else 2)
    disc(d,98,73,31,2)
    disc(d,98,73,27,3)
    for i in range(32):
        x=rng.randrange(160);y=rng.randrange(49,85)
        d.line((x,y,x+rng.randrange(2,17),y),1 if i%3 else 2)
    # Evening haze, two mountain ranges.
    for x in range(0,186,9):
        h=rng.randrange(56,79)
        d.polygon([(x-20,h+23),(x,h),(x+18,h+26)],1)
        d.line((x,h,x+8,h+9),2)
    d.polygon([(0,78),(19,71),(27,77),(50,65),(102,84),(118,78),(143,66),(150,71),(159,62),(159,120),(0,120)],0)
    for x in range(0,160,3):
        h=rng.randrange(68,85)
        d.line((x,h,x,88),0)
        for i in range(3):
            d.polygon([(x-2,h+i*3+4),(x,h+i*3),(x+2,h+i*3+4)],0)
    # Track curving in from the left.
    for x in range(0,160,5):
        y=95+x//6
        d.line((x,y,x-4,y+7),1,2)
    d.line((0,97,134,117),1,3)
    d.line((0,96,134,116),2)
    d.line((0,98,134,118),1)
    locomotive(p)
    for x,y in [(7,28),(149,11),(130,38),(20,52),(34,59),(143,54),(149,83),(23,103),(65,112),(137,95),(111,102)]:
        twinkle(d,x,y,3,2)
    for i in range(4):
        d.line((3+i*4,29+i*4,29,32+i*4),2,2)
        d.line((131,32+i*4,156-i*4,29+i*4),2,2)
    word(p,'CINDER',4);word(p,'COMET',26)
    for x,y in [(18,6),(97,20),(44,28),(123,42)]:twinkle(d,x,y)
    for y in (120,136):
        for x in [4,17,26,134,143,156]:
            d.line((x,y+3,x+1,y+3),1)
    for x in [12,147]:
        twinkle(d,x,127,2,3)
    for x in range(0,160,8):
        d.line((x,139,x+7,139),1)
    d.line((56,139,102,139),2)
    # Select each palette once per 8px block.
    tint(p,(0,0,160,24),0)
    tint(p,(0,24,160,48),4)
    tint(p,(0,48,160,88),6)
    tint(p,(0,88,160,120),7)
    tint(p,(0,80,48,104),7)
    tint(p,(48,56,72,112),0)
    tint(p,(72,48,128,64),0)
    tint(p,(72,64,128,88),1)
    tint(p,(80,72,120,88),4)
    tint(p,(72,88,128,96),0)
    tint(p,(72,96,80,112),0)
    tint(p,(80,96,144,112),1)
    return p

if __name__=='__main__':
    export(title(),'title.png')

def coin(d,x,y,r,k=3):
    disc(d,x,y+1,r+1,0)
    disc(d,x,y+1,r,1)
    disc(d,x,y,r,2)
    d.arc((x-r,y-r,x+r,y+r),143,293,k)
    if r>=4:
        disc(d,x,y,r-2,1)
        twinkle(d,x,y,k,r-3)
    elif r>2:
        d.point((x-1,y-1),k)
        d.line((x,y,x,y+1),1)

def jackpot():
    p=new(160,144,ILLUSTRATION);d=ImageDraw.Draw(p)
    rng=random.Random(198)
    # Radial rays/sky
    for i in range(20):
        x=6*i-42
        d.polygon([(74,65),(x,0),(x-4,0)],1)
    for i in range(38):
        y=i*3
        d.polygon([(76,59),(0,y),(0,y+1)],1)
    for i in range(50):
        d.point((rng.randrange(1,80),rng.randrange(60)),2)
    for x,y in [(5,18),(29,3),(42,37),(67,5),(9,53),(18,40)]:
        twinkle(d,x,y,3)
    # An unfurling ribbed wing
    d.polygon([(49,68),(35,45),(2,31),(12,48),(17,73),(32,64),(56,77)],0)
    d.line([(52,69),(34,45),(4,32)],1,4)
    d.line([(48,66),(33,44),(4,31)],2,2)
    d.polygon([(8,36),(30,47),(24,47),(14,45)],1)
    d.polygon([(12,42),(32,50),(38,59),(28,54),(17,55)],1)
    d.polygon([(19,59),(29,57),(36,60),(26,61),(19,67)],1)
    d.line([(9,37),(13,41),(23,44)],2)
    # A huge fan of backlit spines
    d.polygon([(58,72),(26,54),(39,52),(23,34),(45,37),(40,16),(65,26),(64,11),(78,21),(79,66)],0)
    d.polygon([(51,64),(32,55),(44,53),(28,37),(49,40),(43,21),(65,30),(68,18),(76,24),(78,70)],1)
    d.polygon([(42,50),(29,38),(49,42),(43,46)],2)
    d.line([(31,39),(42,43)],3,2)
    d.polygon([(35,55),(48,54),(46,59)],2)
    # Horn with bands and reflected highlights.
    d.polygon([(57,40),(31,27),(18,14),(15,1),(35,14),(57,19),(63,27)],0)
    d.polygon([(57,38),(31,25),(20,14),(17,5),(36,16),(57,21),(62,29)],1)
    d.polygon([(57,34),(34,23),(22,14),(17,5),(36,16),(57,21),(61,25)],2)
    d.polygon([(17,5),(36,16),(55,21),(40,20),(30,17)],3)
    for x,y in [(32,15),(41,18),(50,20)]:
        d.line((x,y+9,x+5,y+2),1,2)
        d.line((x+2,y+9,x+6,y+3),3)
    # Scaled cheeks, temple, crown of sparks
    d.polygon([(62,21),(74,16),(79,8),(79,79),(56,76),(46,66),(40,53),(48,35)],0)
    d.polygon([(59,25),(73,19),(79,10),(79,77),(57,74),(47,65),(43,54),(49,37)],1)
    d.polygon([(62,26),(73,19),(79,10),(79,32),(71,34),(60,35),(52,40),(50,36)],2)
    d.polygon([(79,14),(79,25),(74,29),(73,23)],3)
    d.polygon([(70,22),(67,28),(60,31),(65,24)],3)
    d.polygon([(51,33),(60,27),(57,32),(51,35)],3)
    d.polygon([(43,54),(53,43),(65,42),(79,37),(79,61),(58,66),(47,62)],2)
    d.polygon([(50,58),(44,55),(50,53),(55,53)],3)
    d.polygon([(54,56),(59,53),(56,58)],1)
    # Happy eyes and brows
    d.polygon([(43,38),(48,30),(59,28),(70,34),(72,38),(67,37),(60,34),(50,35),(46,40)],1)
    d.polygon([(44,36),(48,29),(58,26),(69,32),(72,36),(65,34),(58,31),(50,32)],2)
    d.line([(47,31),(55,28),(60,28)],3,2)
    d.polygon([(48,48),(49,41),(54,36),(61,35),(68,38),(70,44),(66,43),(58,41),(54,42)],0)
    d.polygon([(49,47),(56,40),(62,39),(69,43),(66,47),(55,49)],3)
    d.polygon([(56,42),(61,40),(62,45),(60,48),(58,48)],0)
    d.line((56,42,58,42),3,2)
    d.line((53,49,62,49),1,2)
    # Open grin
    d.polygon([(48,60),(55,62),(70,64),(79,62),(79,86),(64,82),(55,73)],1)
    d.polygon([(49,57),(58,60),(79,59),(79,81),(67,79),(58,71)],0)
    d.polygon([(63,75),(69,71),(76,71),(79,73),(79,78),(68,78)],1)
    d.line((66,75,72,73),2,2)
    d.polygon([(54,60),(62,61),(59,68)],3)
    d.polygon([(64,60),(70,62),(66,66)],3)
    d.polygon([(60,73),(61,68),(65,76)],3)
    # Snout so big it casts a shadow over that grin
    d.polygon([(60,59),(60,53),(67,47),(79,44),(79,63),(67,63)],1)
    d.polygon([(61,57),(62,53),(69,48),(79,45),(79,61),(68,61)],2)
    d.polygon([(61,54),(63,51),(69,48),(74,48),(69,50),(65,54)],3)
    d.polygon([(67,54),(71,54),(75,59),(70,58)],0)
    d.line((68,53,71,53),1)
    d.line((76,48,79,47),3,2)
    # Clawed hands reaching out of the treasure.
    for i in range(17):
        x=rng.randrange(-1,54);y=rng.randrange(72,88)
        coin(d,x,y,rng.randrange(4,9))
    for x,y in [(36,73),(44,70),(52,74)]:
        disc(d,x,y,6,0);disc(d,x,y,5,1);disc(d,x,y-2,4,2)
        d.polygon([(x-4,y+1),(x,y+1),(x-3,y+9)],3)
    mirror(p,0,0,80,88)
    # A deliberate asymmetric cascade of coins
    for x,y,r in [(3,9,4),(10,26,5),(41,10,4),(145,12,6),(125,5,4),(135,44,4),(150,57,5),(21,58,4),(84,5,3)]:
        coin(d,x,y,r)
    for x,y,r in [(6,65,6),(27,83,7),(42,88,5),(48,88,5),(55,86,5),(63,89,4),(70,86,6),(80,86,7),(86,89,5),(94,87,4),(111,88,5),(138,81,7),(151,68,6),(158,85,6)]:
        coin(d,x,y,r)
    for x in range(0,160,8):
        stamp(p,x,89,"""
        00000000
        22222222
        33333333
        21111112
        11122111
        00011000
        00000000
        """)
    for x,y in [(8,23),(49,6),(11,66),(57,84),(122,77),(147,14),(79,86)]:
        twinkle(d,x,y,3,3)
    d.rectangle((0,96,159,143),0)
    # Left and right medal edging for reward lettering
    for x in (0,152):
        for y in range(96,136,8):
            stamp(p,x,y,"""
            00122100
            01233210
            00122100
            00011000
            00011000
            00011000
            00011000
            00011000
            """)
    d.line((8,139,151,139),1)
    d.line((36,139,123,139),2)
    for x in (28,80,131):
        twinkle(d,x,139,3,2)
    tint(p,(0,0,160,88),3)
    tint(p,(0,24,160,72),1)
    tint(p,(0,72,160,96),0)
    tint(p,(16,0,144,32),0)
    tint(p,(48,16,112,48),1)
    tint(p,(56,16,104,32),4)
    tint(p,(48,40,112,64),4)
    tint(p,(48,64,112,80),1)
    for x in (0,144):
        tint(p,(x,0,x+16,32),0)
        tint(p,(x,56,x+16,80),0)
    return p

if __name__=='__main__':
    export(jackpot(),'jackpot.png')

def junction():
    night=ILLUSTRATION[:]
    night[3]='100d20 332462 9154d9 f5d1ff'
    night[5]='100d20 193952 235d60 4fada4'
    p=new(160,144,night)
    d=ImageDraw.Draw(p)
    rng=random.Random(167)
    # Night run. A moon-sized pearl hangs just out of reach of the bridge.
    disc(d,14,11,9,2)
    disc(d,13,10,8,3)
    disc(d,17,8,8,0)
    for i in range(80):
        x=rng.randrange(160);y=rng.randrange(38)
        if (x-16)**2+(y-8)**2>90:d.point((x,y),rng.choice((1,2,3)))
    for x,y,r in [(6,25,1),(32,7,2),(19,8,1),(44,21,1),(48,7,1),(7,41,2),(19,32,1),(39,34,2),(122,9,1),(141,14,2),(153,5,1),(110,18,2)]:
        twinkle(d,x,y,3,r)
    for y in range(52,73,5):
        x=rng.randrange(30)
        d.line((x,y,x+20,y),1)
    for x in range(0,82,3):
        y=rng.randrange(50,55)+(x//8)
        d.polygon([(x-3,y+1),(x,y-3),(x+3,y+1)],1)
    # Freight yard. Chimneys, glass sawtooth roofs, cranes and a caboose.
    for x in range(97,162,4):
        y=rng.randrange(25,39)
        d.rectangle((x,y,x+3,46),1)
        if x%3==0:
            d.line((x,y,x,y-9),1)
            d.point((x,y-10),2)
    for x in range(94,160,9):
        d.polygon([(x,33),(x+8,28),(x+8,41),(x,42)],0)
        d.line((x,33,x+8,28),2)
        for u in range(3):d.line((x+2+u*2,34,x+2+u*2,35),2)
    d.line((145,12,145,57),0,5)
    d.line((143,12,143,57),1,2)
    d.line((126,17,156,17),1,3)
    d.line((126,15,156,15),2)
    d.line([(125,15),(143,11),(155,15)],1)
    d.line((131,18,131,24),2)
    d.line((130,25,132,25),2)
    d.rectangle((125,26,137,32),0,1)
    d.line((126,27,136,27),2)
    d.line((127,28,135,32),1)
    d.line((127,32,135,28),1)
    for x,w in [(134,11),(147,15)]:
        d.rounded_rectangle((x,39,x+w,53),2,0,1)
        d.line((x+1,40,x+w-1,40),2)
        d.rectangle((x+2,43,x+w-2,48),1)
        for u in range(x+2,x+w-2,4):
            d.rectangle((u,43,u+1,46),2)
        for u in (x+2,x+w-2):
            disc(d,u,53,2,0)
            d.point((u,53),2)
    d.line((134,56,159,56),1)
    # Bridge stanchions with diminishing spacing as the trestle climbs.
    for x,y in [(14,28),(21,35),(30,44),(43,51)]:
        d.line((x,y,x,76),0,4)
        d.line((x-1,y,x-1,75),1)
        d.line((x,y+7,x+9,min(73,y+29)),1)
        d.line((x,min(73,y+26),x+7,y+8),1)
        d.line((x-2,y+4,x+5,y+4),2)
    # Rail sleepers and paired rails. Curved left bed, low gradual right bend.
    for i in reversed(range(2)):
        def rail(z):
            if i==0:
                return (int(10+69*z*z),int(24+50*z),int(1+13*z*z))
            return (int(124-45*z*z),int(41+33*z),int(1+14*z*z))
        for v in range(101):
            x,y,w=rail(v/100)
            d.line((x-w-3,y,x+w+3,y),0,4)
        for t in [3,9,15,22,30,38,48,60,74,88,99]:
            x,y,w=rail(t/100)
            d.line((x-w-2,y,x+w+2,y),1,1+int(t>55))
        for s in [-1,1]:
            path=[]
            for v in range(101):
                x,y,w=rail(v/100)
                path.append((x+s*w,y))
            d.line([(u,v+1) for u,v in path],1,2)
            d.line(path,2)
            for x,y in path[::9]:
                d.point((x,y),3)
    # Hanging signal lanterns
    for x,y,k in [(116,37,3),(148,28,3),(136,58,3)]:
        d.line((x,y-12,x,y-6),1)
        d.rectangle((x-3,y-5,x+3,y+5),0,1)
        d.line((x-4,y-5,x+4,y-5),2)
        d.line((x-4,y+5,x+4,y+5),2)
        d.rectangle((x-2,y-3,x+2,y+3),2)
        d.rectangle((x-1,y-2,x+1,y+2),k)
    # The conductor. Mask, hat and chevron signs.
    d.rectangle((52,8,107,43),0)
    for x,y,r in [(51,37,4),(57,38,6),(61,42,5),(70,41,8),(80,47,5),(87,43,7),(97,40,5),(103,38,6)]:
        disc(d,x,y,r,1)
        disc(d,x-1,y-2,r-1,2)
    stamp(p,52,11,MASK)
    d.rectangle((66,5,80,18),0)
    d.polygon([(66,5),(72,2),(79,2),(79,15),(70,15)],1)
    d.line([(66,6),(72,3),(79,3)],2)
    d.line([(70,12),(79,12)],2,2)
    d.line([(67,14),(79,14)],0,2)
    d.line([(67,16),(79,16)],2)
    d.line([(68,17),(79,17)],1,2)
    disc(d,79,8,4,0)
    disc(d,79,8,3,2)
    mirror(p,52,0,28,44)
    twinkle(d,79,8,3,2)
    for x,s in [(57,-1),(102,1)]:
        d.line((x,46,x,61),0,4)
        d.line((x,50,x,61),1,2)
        d.polygon([(x+s*9,47),(x,40),(x,43),(x-s*9,43),(x-s*9,51),(x,51),(x,54)],0)
        d.polygon([(x+s*7,47),(x-s,43),(x-s,45),(x-s*7,45),(x-s*7,49),(x-s,49),(x-s,51)],2)
        d.line((x+s*5,47,x-s*6,47),3)
    d.rectangle((68,55,89,65),0)
    d.rectangle((74,47,85,60),0)
    d.line((77,47,77,59),1,3)
    d.line((82,47,82,59),1,3)
    d.line((76,48,76,58),2)
    d.line((83,48,83,58),2)
    for x in [69,90]:
        d.rectangle((x-1,41,x+1,48),1)
        d.line((x,40,x,43),3)
    d.rectangle((65,42,94,49),0)
    d.line((66,43,93,43),2)
    d.line((66,44,93,44),1)
    d.line((66,47,93,47),1)
    disc(d,79,46,6,0)
    disc(d,79,46,5,1)
    disc(d,79,46,4,2)
    disc(d,79,46,3,1)
    twinkle(d,79,46,3,2)
    d.line((70,60,89,60),1,2)
    d.line((72,59,87,59),2)
    d.line((76,58,83,58),2)
    d.rectangle((0,80,159,143),0)
    for x in range(0,160,8):
        stamp(p,x,75,"""
        00000000
        32222223
        11111111
        00011000
        00000000
        """)
    tint(p,(0,0,64,80),3)
    tint(p,(96,0,160,80),2)
    tint(p,(48,8,112,40),1)
    tint(p,(48,8,64,24),0)
    tint(p,(96,8,112,24),0)
    tint(p,(64,0,96,16),0)
    tint(p,(64,24,96,40),4)
    tint(p,(48,40,64,56),3)
    tint(p,(96,40,112,56),2)
    return p
if __name__=='__main__':
    export(junction(),'junction.png')
