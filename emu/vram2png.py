import sys
from PIL import Image
pal=[(0,0,0),(0,0,0),(36,219,36),(109,255,109),(36,36,255),(73,109,255),(182,36,36),(73,219,255),
     (255,36,36),(255,109,109),(219,219,36),(219,219,146),(36,146,36),(219,73,182),(182,182,182),(255,255,255)]
d=open(sys.argv[1],'rb').read()
r7,r12=d[0x1800],d[0x1801]
W,H=80*6,26*8+4
im=Image.new('RGB',(W+32,H+16),pal[r7&15])
px=im.load()
for y in range(26):
    for x in range(80):
        c=d[y*80+x]
        bl=(d[0xA00+y*10+x//8]>>(7-x%8))&1
        fg,bg=(r12>>4,r12&15) if bl else (r7>>4,r7&15)
        for ry in range(8):
            row=d[0x1000+c*8+ry]
            for rx in range(6):
                px[16+x*6+rx,8+y*8+ry]=pal[fg if row&(0x80>>rx) else bg]
im=im.resize((im.width*2,int(im.height*3.4)),Image.NEAREST)
im.save(sys.argv[2])
