import sys, zlib, struct
d=open(sys.argv[1],'rb').read()
v=d[:0x20000]; p=d[0x20000:0x20020]
pal=[]
for i in range(16):
    b0=p[2*i]; b1=p[2*i+1]
    r=(b0>>4)&7; b=b0&7; g=b1&7
    pal.append((r*255//7,g*255//7,b*255//7))
page=int(sys.argv[3]) if len(sys.argv)>3 else 0
H=212 if page==0 else 256
rows=[]
for y in range(H):
    row=bytearray([0])
    base=page*0x10000+y*256
    for x in range(256):
        c=v[base+x]
        for n in (c>>4,c&15):
            px=pal[n]; row+=bytes(px)*2   # double width -> 1024
    rows.append(bytes(row)); 
# double height too, aspect ~ 1024x424
raw=b''.join(r+b'' for r in rows for _ in (0,1))
def chunk(t,dd): return struct.pack('>I',len(dd))+t+dd+struct.pack('>I',zlib.crc32(t+dd)&0xffffffff)
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1024,H*2,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
open(sys.argv[2],'wb').write(png)
