import struct,bisect,sys
from array import array
d=open('/Volumes/LexarSSD/Bottles/WINE11/drive_c/WINSteam/steamapps/common/The Witcher 3 REDkit/bin/x64_RedKit/editor.exe','rb').read()
o=0xb599000; n=0x567fc0//12
st=[struct.unpack_from('<II',d,o+12*i) for i in range(n)]; ks=[s[0] for s in st]
def fn(r): return st[bisect.bisect_right(ks,r)-1][0]
tg=[int(x,16) for x in sys.argv[1:]]
want={}
for t in tg:
    for e in (0,1,4): want[t-e]=(t,e)
L=0x5eee200
for al in range(4):
    a=array('i'); a.frombytes(d[0x600+al:0x600+al+((L-al)//4)*4])
    base=0x1000+al+4
    for k,v in enumerate(a):
        r=base+4*k+v
        if r in want:
            t,e=want[r]; p=base+4*k-4
            print(hex(t),'imm+%d'%e,'disp at',hex(p),'fn',hex(fn(p)),d[0x600+p-0x1000-3:0x600+p-0x1000+4+e].hex())
