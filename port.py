import re
P='MSM8909Pkg/'
def rd(f): return open(f,newline='').read().replace('\r','')
def wr(f,t): open(f,'w').write(t)
def sub(f,a,b,c=1):
    t=rd(f); t,n=re.subn(a,lambda m:b,t,count=c,flags=re.S); assert n,(f,a); wr(f,t)
# mapa de memoria
rows=[(0x80000000,0x200000,'HLOS 0','Conv')]
def R(a,l,n,hob,res,cap,typ,attr): return '{0x%08X, 0x%08X, "%s", %s, %s, %s, %s, %s},'%(a,l,n,hob,res,cap,typ,attr)
def ram(a,l,n,typ='Conv',attr='WRITE_BACK'): return R(a,l,n,'AddMem','SYS_MEM','SYS_MEM_CAP',typ,attr)
B=0x80000000
M=[ram(B,0x200000,'HLOS 0'),ram(B+0x200000,0x100000,'UEFI FD','BsCode'),
 ram(B+0x300000,0x900000,'HLOS low'),ram(B+0xC00000,0x40000,'UEFI Stack','BsData'),
 ram(B+0xC40000,0x10000,'CPU Vectors','BsCode'),ram(B+0xC50000,0x23B0000,'HLOS 1'),
 R(0x83000000,0xC00000,'Display Reserved','AddMem','MEM_RES','WRITE_THROUGH','MaxMem','WRITE_THROUGH'),
 ram(0x83C00000,0x2400000,'HLOS 2'),
 R(0x86000000,0x8000000,'Firmware','AddMem','MEM_RES','UNCACHEABLE','Reserv','UNCACHED_UNBUFFERED'),
 ram(0x8E000000,0x32000000,'HLOS 3'),
 R(0x01000000,0x0F000000,'Peripherals','AddDev','MMAP_IO','UNCACHEABLE','MmIO','NS_DEVICE'),
 '{0, 0, "Terminator", 0, 0, 0, 0, 0}']
f=P+'Include/Configuration/DeviceMemoryMap.h'
sub(f,r'gDeviceMemoryDescriptorEx\[\] = \{.*\n\};','gDeviceMemoryDescriptorEx[] = {\n'+'\n'.join(M)+'\n};')
d=P+'Devices/pop4.dsc'
t=rd(P+'Devices/s3neo.dsc')
t=t.replace('SystemMemoryBase|0x00000000','SystemMemoryBase|0x80000000').replace('0x60000000','0x40000000')
t+='\n  gMSM8909PkgTokenSpaceGuid.PcdMipiFrameBufferAddress|0x83200000\n  gMSM8909PkgTokenSpaceGuid.PcdMipiFrameBufferPixelBpp|24\n  gEmbeddedTokenSpaceGuid.PcdPrePiStackBase|0x80C00000\n  gMSM8909PkgTokenSpaceGuid.PcdPreAllocatedMemorySize|0x20000000\n'
wr(d,t)
f=P+'CommonDsc.dsc.inc'; wr(f,rd(f).replace('PcdPrePiStackBase|0x00C00000','PcdPrePiStackBase|0x80C00000'))
f=P+'MSM8909Pkg.dsc'
sub(f,r'PcdGicDistributorBase\|0xf9000000','PcdGicDistributorBase|0x0B000000')
sub(f,r'PcdGicInterruptInterfaceBase\|0xf9002000','PcdGicInterruptInterfaceBase|0x0B002000')
sub(f,r'FrameBufferBltLib\|MSM8909Pkg/Library/FrameBufferBltLib/FrameBufferBltLib.inf','FrameBufferBltLib|MdeModulePkg/Library/FrameBufferBltLib/FrameBufferBltLib.inf')
f=P+'MSM8909Pkg.fdf'; sub(f,r'BaseAddress   = 0x00200000','BaseAddress   = 0x80200000')
# fuera los controladores escritos para otro chip
drop=r'(BamDxe|GpioTlmm\w*Dxe|SpmiDxe|Pm8x41Dxe|ClockDxe|SdhciMMCHSDxe|UsbBusDxe|UsbMassStorageDxe|FastbootTransportUsbDxe|AndroidFastbootApp|MSM8909PkgDxe|Acpi\w*Dxe|BootGraphicsResourceTableDxe|SmbiosPlatformDxe|SmbiosDxe)/[\w]+\.inf'
f=P+'MSM8909Pkg.fdf'; wr(f,'\n'.join(l for l in rd(f).split('\n') if not (l.strip().startswith('INF') and re.search(drop,l)))+'\n')
f=P+'MSM8909Pkg.dsc'; wr(f,'\n'.join(l for l in rd(f).split('\n') if not (l.strip().endswith('.inf') and re.match(r'\s+\S*/',l) and re.search(drop,l)))+'\n')
f=P+'PrePi/Pi.c'
sub(f,r'  UINT8 \*base = .*?SerialPortInitialize\(\);','''  volatile UINT8 *base = (UINT8 *)0x83200000;
  for (UINTN i = 0; i < 720 * 1280 * 3; i++) {
    base[i] = 0;
  }
  SerialPortInitialize();''')
sub(f,r'TianoCore on MSM8226 \(ARM\)','UEFI Alcatel Pop 4 (MSM8909)')
# pantalla de 24 bits
f=P+'Drivers/SimpleFbDxe/SimpleFbDxe.c'
sub(f,r'MipiFrameBufferWidth \* VNBYTES\(VIDEO_BPP32\)','MipiFrameBufferWidth * 3')
sub(f,r'PixelFormat = PixelRedGreenBlueReserved8BitPerColor;','''PixelFormat = PixelBitMask;
    mDisplay.Mode->Info->PixelInformation.RedMask = 0x00FF0000;
    mDisplay.Mode->Info->PixelInformation.GreenMask = 0x0000FF00;
    mDisplay.Mode->Info->PixelInformation.BlueMask = 0x000000FF;
    mDisplay.Mode->Info->PixelInformation.ReservedMask = 0;''')
f='BootShim/BootShim.S'
sub(f,r'_start:\n','_start:\n\tb\t\tstart\n\t.org\t0x24\n\t.word\t0x016f2818, 0, 0\nstart:\n')
f=P+'Library/MSM8909PkgLib/MSM8909PkgMem.c'
sub(f,r'\n    ARM_MEMORY_REGION_DESCRIPTOR MemoryDescriptor\[','\n    STATIC ARM_MEMORY_REGION_DESCRIPTOR MemoryDescriptor[')
f=P+'Include/Platform/iomap.h'
for n,v in [('MSM_GIC_DIST_BASE','0x0B000000'),('MSM_GIC_CPU_BASE','0x0B002000'),('APPS_APCS_QTMR_AC_BASE','0x0B020000'),('APPS_APCS_F0_QTMR_V1_BASE','0x0B021000'),('MSM_SHARED_IMEM_BASE','0x08600000')]:
    sub(f,r'#define '+n+r' +[^\n]*','#define %s %s'%(n,v))
f=P+'Include/Configuration/DeviceMemoryMap.h'
sub(f,r'\{0x01000000, 0x0F000000, "Peripherals"','{0x00400000, 0x0FC00000, "Peripherals"')
f=P+'PrePi/Pi.c'
sub(f,r'UefiMemoryBase, UefiMemorySize, StackBase, StackSize\)\);','(UINT64)UefiMemoryBase, (UINT64)UefiMemorySize, (UINT64)(UINTN)StackBase, (UINT64)StackSize));')
sub(f,r'Status = QGicPeim\(\);','DEBUG((EFI_D_ERROR, "Iniciando GIC...\\n"));\n    Status = QGicPeim();\n    DEBUG((EFI_D_ERROR, "GIC listo\\n"));')
import glob
for h in glob.glob(P+'**/*.h',recursive=True):
    t=rd(h)
    if re.search(r'#define\s+SCALE_FACTOR\s+\d+',t): wr(h,re.sub(r'(#define\s+SCALE_FACTOR\s+)\d+',r'\g<1>2',t)); print('escala',h)
wr(P+'Library/ResetSystemLib/ResetSystemLib.c','''#include <PiDxe.h>
#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/EfiResetSystemLib.h>

#define MSM8909_PS_HOLD 0x004AB000 /* qcom,pshold en el arbol de dispositivo */

EFI_STATUS EFIAPI LibResetSystem (IN EFI_RESET_TYPE ResetType, IN EFI_STATUS ResetStatus,
                                  IN UINTN DataSize, IN CHAR16 *ResetData OPTIONAL)
{
  MmioWrite32 (MSM8909_PS_HOLD, 0);
  CpuDeadLoop ();
  return EFI_UNSUPPORTED;
}

EFI_STATUS EFIAPI LibInitializeResetSystem (IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  return EFI_SUCCESS;
}
''')
f=P+'Library/ResetSystemLib/ResetSystemLib.inf'
sub(f,r'\[LibraryClasses\].*?(?=\n\[|\Z)','[LibraryClasses]\n  BaseLib\n  IoLib\n')
import os,shutil
shutil.copytree('/home/claude/sd',P+'Drivers/SdCardDxe',dirs_exist_ok=True)
f=P+'MSM8909Pkg.dsc'; sub(f,r'  MSM8909Pkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf\n','  MSM8909Pkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf\n  MSM8909Pkg/Drivers/SdCardDxe/SdCardDxe.inf\n')
f=P+'MSM8909Pkg.fdf'
sub(f,r'  INF MSM8909Pkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf\n','  INF MSM8909Pkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf\n  INF MSM8909Pkg/Drivers/SdCardDxe/SdCardDxe.inf\n')
# sin consola duplicada por la "UART" en pantalla
wr(f,'\n'.join(l for l in rd(f).split('\n') if not re.search(r'INF .*/(TerminalDxe|SerialDxe)\.inf',l))+'\n')
# en DXE solo se muestran los mensajes de error
wr(d,rd(d)+'  gEfiMdePkgTokenSpaceGuid.PcdDebugPrintErrorLevel|0x80000000\n')

f=P+'MSM8909Pkg.dsc'
sub(f,r'PcdArmArchTimerIntrNum\|0x12','PcdArmArchTimerIntrNum|19')
sub(f,r'PcdArmArchTimerVirtIntrNum\|0x13','PcdArmArchTimerVirtIntrNum|20\n  gArmTokenSpaceGuid.PcdArmArchTimerSecIntrNum|18\n  gArmTokenSpaceGuid.PcdArmArchTimerHypIntrNum|17')
shutil.copytree('/home/claude/kp',P+'Drivers/KeysDxe',dirs_exist_ok=True)
for f,pre in ((P+'MSM8909Pkg.dsc','  '),(P+'MSM8909Pkg.fdf','  INF ')):
    sub(f,re.escape(pre+'MSM8909Pkg/Drivers/SdCardDxe/SdCardDxe.inf\n'),pre+'MSM8909Pkg/Drivers/SdCardDxe/SdCardDxe.inf\n'+pre+'MSM8909Pkg/Drivers/KeysDxe/KeysDxe.inf\n')
