import struct
d=bytearray(open('lk2nd.img','rb').read())
ks,_,rs,_,ss,_,_,pg,dt,_=struct.unpack_from('<10I',d,8)
o=pg+sum((s+pg-1)//pg*pg for s in (ks,rs,ss))
n=struct.unpack_from('<I',d,o+8)[0]
E=[struct.unpack_from('<6I',d,o+12+i*24) for i in range(n)]
base=next(e for e in E if e[:3]==(0xf5,8,0x100))
new=[(m,8,s,0,base[4],base[5]) for m in (0xf5,0x102,0x109,0x113) for s in (0,3,0x100) if (m,8,s) != (0xf5,8,0x100)]
A=new+E
assert 12+len(A)*24+4 <= min(e[4] for e in E)
assert d[o+base[4]:o+base[4]+4]==b'\xd0\x0d\xfe\xed'
struct.pack_into('<I',d,o+8,len(A))
for i,e in enumerate(A): struct.pack_into('<6I',d,o+12+i*24,*e)
struct.pack_into('<I',d,o+12+len(A)*24,0)
open('/mnt/user-data/outputs/lk2nd-pop4.img','wb').write(d)
print(len(E),'->',len(A),base)
