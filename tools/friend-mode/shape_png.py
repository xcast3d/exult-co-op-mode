"""Draw the frames of game shapes (shapes.vga) side by side as PNGs, for
looking at art (docs/friend-mode/shield-in-world.md).
Usage: python3 -I shape_png.py <shape> [<shape>...]  -> shape<N>.png here."""
import os,struct,zlib,sys
S=os.path.expanduser('~/Library/Application Support/Exult/blackgate/static/')
v=open(S+'shapes.vga','rb').read()
pf=open(S+'palettes.flx','rb').read()
po,pl=struct.unpack_from('<II',pf,0x80)
pal=[min(255,c*4) for c in pf[po:po+768]]
def shape_frames(sh):
    off,ln=struct.unpack_from('<II',v,0x80+8*sh)
    first=struct.unpack_from('<I',v,off+4)[0]; n=(first-4)//4
    out=[]
    for f in range(n):
        fo=off+struct.unpack_from('<I',v,off+4+4*f)[0]
        rx,lx,ay,by=struct.unpack_from('<hhhh',v,fo)
        w,h=lx+rx+1,ay+by+1
        img=[[None]*w for _ in range(h)]
        p=fo+8
        while True:
            L=struct.unpack_from('<H',v,p)[0]; p+=2
            if L==0: break
            x,y=struct.unpack_from('<hh',v,p); p+=4
            x+=lx; y+=ay; cnt=L>>1
            if L&1:
                while cnt>0:
                    b=v[p]; p+=1; k=b>>1
                    if b&1:
                        c=v[p]; p+=1
                        for i in range(k): img[y][x+i]=c
                    else:
                        for i in range(k): img[y][x+i]=v[p+i]
                        p+=k
                    x+=k; cnt-=k
            else:
                for i in range(cnt): img[y][x+i]=v[p+i]
                p+=cnt
        out.append(img)
    return out
def png(rows,fn,scale=6):
    h=len(rows)*scale; w=len(rows[0])*scale
    raw=b''
    for r in rows:
        line=b'\0'+b''.join((bytes(pal[3*c:3*c+3])+b'\xff' if c is not None else b'\xff\xff\xff\xff')*scale for c in r)
        raw+=line*scale
    def chunk(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(fn,'wb').write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
# combine frames side by side
for sh in map(int,sys.argv[1:]):
    fr=shape_frames(sh)
    H=max(len(f) for f in fr); rows=[]
    for y in range(H):
        r=[]
        for f in fr:
            r+= (f[y] if y<len(f) else [None]*len(f[0])) + [None]*3
        rows.append(r)
    png(rows,'shape%d.png'%sh)
    print(sh,len(fr),[ (len(f[0]),len(f)) for f in fr])
