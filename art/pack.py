"""Pack tile plates, fractional reel phases, original 5 × 7 type and OAM."""
from pathlib import Path
from collections import Counter
from PIL import Image

header = open('build/art.h','w')
banks = {}
def emit(bank,name,data,bits=8):
    if bank not in banks:
        banks[bank]=open('build/art%d.c'%bank,'w')
        print('#pragma bank',bank,file=banks[bank])
    decl='const unsigned '+('int' if bits==16 else 'char')+' '+name+'[%d]'%len(data)
    print('extern '+decl+';',file=header)
    print(decl+'={'+','.join(map(str,data))+'};',file=banks[bank])
def palette(p):
    a=[round(i*31/255) for i in p.getpalette()[:96]]
    assert len(a)==96
    return [r+g*32+b*1024 for r,g,b in zip(a[::3],a[1::3],a[2::3])]
def tile(data):
    out=[]
    for y in range(8):
        for b in range(2):
            out.append(sum(((data[y*8+x]>>b)&1)<<(7-x) for x in range(8)))
    return bytes(out)
def block(p,x,y):
    data=list(p.crop((x,y,x+8,y+8)).tobytes())
    palettes=Counter(v//4 for v in data if v%4)
    return tile(data),palettes.most_common(1)[0][0] if palettes else 0

p=Image.open('art/symbols.png')
emit(4,'colors',palette(p),16)
gfx=[]; attrs=[]
for s in range(8):
    for offset in (0,3,-3):
        for y in range(0,24,8):
            for x in range(0,24,8):
                t,c=block(p,s*24+x,y-offset)
                gfx.extend(t)
                attrs.append(8+c)
emit(4,'icons',gfx)
# Kept in fixed ROM for quick access from the reel compositor
emit(0,'ink',attrs)
for bank,name in [(5,'cabinet'),(6,'ignition'),(7,'jackpot'),(11,'junction'),(16,'overdrive'),(17,'atlas'),(18,'rival'),(19,'nova')]:
    path=Path('art',name+'.png')
    if not path.exists():continue
    p=Image.open(path)
    assert p.size==(160,144)
    tiles={}; ids=[]; flags=[]
    for y in range(0,144,8):
        for x in range(0,160,8):
            t,c=block(p,x,y)
            idx=tiles.setdefault(t,len(tiles))
            ids.append(idx%192);flags.append(c+(8 if idx>=192 else 0))
        ids.extend([0]*12);flags.extend([0]*12)
    n=len(tiles)
    assert n<=(64 if name in ('cabinet','overdrive') else 348 if name in ('jackpot','nova') else 384),n
    print(name,n)
    emit(bank,name+'_pal',palette(p),16)
    emit(bank,name+'_pic',list(b''.join(tiles)))
    emit(bank,name+'_map',ids+flags)
# Typeface, one 5-bit row per byte
forms={
'A':'0e11111f111111','B':'1e11111e11111e','C':'0f10101010100f',
'D':'1e11111111111e','E':'1f10101e10101f','F':'1f10101e101010',
'G':'0f10101311110f','H':'1111111f111111','I':'0e04040404040e',
'J':'0702020212120c','K':'11121418141211','L':'1010101010101f',
'M':'111b1515111111','N':'11191915131311','O':'0e11111111110e',
'P':'1e11111e101010','Q':'0e11111115120d','R':'1e11111e141211',
'S':'0f10100e01011e','T':'1f040404040404','U':'1111111111110e',
'V':'11111111110a04','W':'11111115151b11','X':'11110a040a1111',
'Y':'11110a04040404','Z':'1f01020408101f',
'0':'0e11111111110e','1':'040c040404040e','2':'1e01010e10101f',
'3':'1e01010e01011e','4':'02060a121f0202','5':'1f10101e01011e',
'6':'0e10101e11110e','7':'1f010204080808','8':'0e11110e11110e',
'9':'0e11110f01010e','!':'04040404040004','?':'0e110102040004',
'-':'0000000e000000','+':'0004041f040400','.':'00000000000606',
'<':'00020408040200','>':'00080402040800','/':'01020204080810',
':':'00040400040400','*':'0404150e150404','=':'00001f001f0000',
'%':'19190204081313','#':'0a0a1f0a1f0a0a',' ':'00000000000000',
'@':'0e1f1f1f1f1f0e','|':'04040404040404'}
font=[]
for n in range(32,96):
    rows=bytes.fromhex(forms.get(chr(n),forms[' ']))
    pixels=[0]*64
    for y,row in enumerate(rows):
        for x in range(5):
            if row&(16>>x):
                k=y*8+x+1
                pixels[k]=3 if y<5 else 2
                pixels[k+9]=1
    font.extend(tile(pixels))
emit(4,'typeface',font)
stars=['0008187e3c180800','0000183c18000000','183c7e7e7e7e3c18','081c3e7f3e1c0800',
       '7e8100000000817e','ff80808080808080','ff01010101010101','80808080808080ff','01010101010101ff',
       '00183c7eff3c1800','0010387c38100000','0000001818000000','00101c7e1c100000']
sprites=[]
for i,mask in enumerate(stars):
    rows=bytes.fromhex(mask)
    sprites.extend(tile([(3 if y<4 or i!=2 else 2) if rows[y]&(128>>x) else 0
                         for y in range(8) for x in range(8)]))
emit(4,'flecks',sprites)
# Oversized counting digits and metallic frame corners
glyphs=[]
for digit in '0123456789':
    rows=bytes.fromhex(forms[digit])
    pixels=[0]*256
    for y,row in enumerate(rows):
        for x in range(5):
            if row&(16>>x):
                for a in range(3):
                    for b in range(2):
                        k=(2*y+b)*16+x*3+a
                        pixels[k]=3 if y<3 else 2
                        pixels[k+17]=1
    for y in (0,8):
        for x in (0,8):
            glyphs.extend(tile([pixels[(y+j)*16+x+i] for j in range(8) for i in range(8)]))
emit(4,'huge',glyphs)
# In cabinet bank, tiles 64..99 are cores, 100..126 dragon and 127..141 eyes
sheet=[]; dyes=[]
for name,width in [('cargo',3),('dragon',3),('blink',5)]:
    p=Image.open('art/'+name+'.png')
    for k in range(0,p.width,8*width):
        for y in range(0,p.height,8):
            for x in range(k,k+8*width,8):
                t,c=block(p,x,y)
                sheet.extend(t);dyes.append(c)
emit(4,'special',sheet)
emit(0,'tint',dyes)
for name,bank in [('faces',4),('fire',4),('ranks',20),('relics',20)]:
    p=Image.open('art/'+name+'.png')
    pixels=[]; shades=[]
    for y in range(0,p.height,8):
        for x in range(0,p.width,8):
            t,c=block(p,x,y)
            pixels.extend(t);shades.append(c)
    emit(bank,name,pixels)
    if name!='fire':emit(0,name+'_ink',shades)
