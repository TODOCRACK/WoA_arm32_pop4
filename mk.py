import struct
k=bytearray(open('BootShim/BootShim.bin','rb').read()+open('workspace/Build/MSM8909Pkg/DEBUG_GCC5/FV/MSM8909PKG_UEFI.fd','rb').read())
assert struct.unpack_from('<I',k,0x24)[0]==0x016f2818
struct.pack_into('<I',k,0x2c,len(k)); k=bytes(k)
for i in range(3): k+=open(f'/home/claude/{i}.dtb','rb').read()
rd=bytes(4); pg=2048; pad=lambda b:b+bytes(-len(b)%pg)
h=b'ANDROID!'+struct.pack('<10I',len(k),0x80008000,len(rd),0x81000000,0,0x80f00000,0x80000100,pg,0,0)+bytes(16)+b'uefi-pop4'.ljust(512,b'\0')+bytes(32)
open('/mnt/user-data/outputs/uefi-pop4.img','wb').write(pad(h)+pad(k)+pad(rd))
print(len(k))
