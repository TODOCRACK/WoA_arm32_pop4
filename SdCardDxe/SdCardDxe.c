/* microSD (SDC2) del MSM8909: PIO, SOLO LECTURA. Reutiliza relojes y pines que deja lk2nd. */
#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/DevicePath.h>

#define CORE 0x07864000
#define HC   0x07864900
#define GCC  0x01800000           /* reloj de SDC2: registros como en MSM8916/8909 */
#define R32(o)    MmioRead32 (HC + (o))
#define W32(o, v) MmioWrite32 (HC + (o), (v))
#define W16(o, v) MmioWrite16 (HC + (o), (v))
#define W8(o, v)  MmioWrite8 (HC + (o), (v))
#define LOG(...)  DEBUG ((DEBUG_ERROR, "SD: " __VA_ARGS__))

#define RSP_NONE 0x00
#define RSP_136  0x09
#define RSP_48   0x1A
#define RSP_48B  0x1B
#define RSP_R3   0x02
#define DATA     0x20

static UINT32  mRca;

static BOOLEAN mHighCap;

static void PowerAck (void)
{
  UINT32 i, s;
  for (i = 0; i < 100; i++) {
    s = MmioRead32 (CORE + 0xDC);
    if (s != 0) {
      MmioWrite32 (CORE + 0xE4, s);
      MmioWrite32 (CORE + 0xE8, ((s & 3) ? 1 : 0) | ((s & 12) ? 4 : 0));
    }
    MicroSecondDelay (100);
  }
}

static void Enable (UINT32 Reg)
{
  UINT32 i;
  MmioOr32 (Reg, 1);
  for (i = 0; i < 1000 && (MmioRead32 (Reg) & 0x80000000); i++) MicroSecondDelay (10);
}

#define SDC2_PADS (0x01000000 + 0x109000)  /* TLMM: fuerza y resistencias de SDC2 */

static void ClockInit (void)
{
  UINT32 i;
  Enable (GCC + 0x4301C);                 /* reloj de bus (AHB) */
  MmioWrite32 (GCC + 0x43008, 0);         /* origen: cristal de 19,2 MHz */
  MmioOr32 (GCC + 0x43004, 1);
  for (i = 0; i < 1000 && (MmioRead32 (GCC + 0x43004) & 1); i++) MicroSecondDelay (10);
  Enable (GCC + 0x43018);                 /* reloj de la tarjeta */
}

static BOOLEAN Wait (UINT32 Bit)
{
  UINT32 i, s;
  for (i = 0; i < 100000; i++) {
    s = R32 (0x30);
    if (s & 0x8000) break;
    if (s & Bit) { W32 (0x30, Bit); return TRUE; }
    MicroSecondDelay (10);
  }
  return FALSE;
}

static void ResetLines (UINT8 m)
{
  UINT32 i;
  W8 (0x2F, m);
  for (i = 0; i < 1000 && (MmioRead8 (HC + 0x2F) & m); i++) MicroSecondDelay (10);
}

static BOOLEAN Cmd (UINT32 Idx, UINT32 Arg, UINT32 Flags)
{
  UINT32 i;
  for (i = 0; i < 100000 && (R32 (0x24) & ((Flags & DATA) ? 3 : 1)); i++) MicroSecondDelay (10);
  W32 (0x30, 0xFFFFFFFF);
  W32 (0x08, Arg);
  if (Flags & DATA) { W16 (0x04, 512); W16 (0x06, 1); W16 (0x0C, 0x10); }
  else W16 (0x0C, 0);
  W16 (0x0E, (UINT16)((Idx << 8) | Flags));
  {
    BOOLEAN ok = Wait (1);
    if (!ok) { ResetLines (6); return FALSE; }
    MicroSecondDelay (200);
  }
  return TRUE;
}

static void Clock (UINT32 Div)
{
  UINT32 i;
  UINT16 v = (UINT16)(((Div & 0xFF) << 8) | (((Div >> 8) & 3) << 6) | 1);
  W16 (0x2C, 0);
  W16 (0x2C, v);
  for (i = 0; i < 1000 && !(MmioRead16 (HC + 0x2C) & 2); i++) MicroSecondDelay (10);
  W16 (0x2C, v | 4);
  MicroSecondDelay (2000);
}

static UINT32 Bits (UINT32 *r, UINT32 Start, UINT32 Size)
{
  /* la respuesta R2 llega sin los 8 bits de CRC */
  UINT32 s = Start - 8, v = r[s / 32] >> (s % 32);
  if (s % 32 + Size > 32) v |= r[s / 32 + 1] << (32 - s % 32);
  return v & ((1u << Size) - 1);
}

static EFI_STATUS CardInit (UINT64 *Blocks)
{
  UINT32 i, ocr = 0, csd[4];
  BOOLEAN v2;

  ClockInit ();
  MmioWrite32 (CORE + 0x00, MmioRead32 (CORE + 0x00) | 0x80); /* reinicio del nucleo */
  MicroSecondDelay (2000);
  PowerAck ();
  MmioWrite32 (CORE + 0x78, MmioRead32 (CORE + 0x78) | 1);    /* modo SDHCI */
  MmioOr32 (CORE + 0x78, 0x2000);                             /* FF_CLK_SW_RST_DIS */
  MmioWrite32 (CORE + 0x10C, 0xA1C);                          /* valor por defecto de vendor spec */
  ResetLines (1);
  PowerAck ();
  W32 (0x34, 0xFFFFFFFF);
  W32 (0x38, 0);
  W8 (0x2E, 0x0E);
  W8 (0x28, 0);
  W8 (0x29, 0x0A);  PowerAck ();
  W8 (0x29, 0x0B);  PowerAck ();
  Clock (24);                     /* 19,2 MHz / 48 = 400 kHz */

  MmioWrite32 (SDC2_PADS, 0x1FE4);   /* CLK 16 mA; CMD y DATA 10 mA con pull-up */
  MicroSecondDelay (20000);
  MicroSecondDelay (250000);        /* margen para que la tarjeta arranque */
  Cmd (0, 0, RSP_NONE);
  MicroSecondDelay (2000);
  v2 = Cmd (8, 0x1AA, RSP_48);
  for (i = 0; i < 200; i++) {
    if (!Cmd (55, 0, RSP_48) || !Cmd (41, 0x00FF8000 | (v2 ? 0x40000000 : 0), RSP_R3)) {
      LOG ("la tarjeta no responde, error=%04x estado=%08x\n", MmioRead16 (HC + 0x32), R32 (0x24));
      return EFI_NO_MEDIA;
    }
    ocr = R32 (0x10);
    if (ocr & 0x80000000) break;
    MicroSecondDelay (10000);
  }
  if (!(ocr & 0x80000000)) { LOG ("la tarjeta no termina de arrancar\n"); return EFI_TIMEOUT; }
  mHighCap = (ocr & 0x40000000) != 0;
  if (!Cmd (2, 0, RSP_136) || !Cmd (3, 0, RSP_48)) return EFI_DEVICE_ERROR;
  mRca = R32 (0x10) & 0xFFFF0000;
  if (!Cmd (9, mRca, RSP_136)) return EFI_DEVICE_ERROR;
  for (i = 0; i < 4; i++) csd[i] = R32 (0x10 + i * 4);
  if (Bits (csd, 126, 2) == 1) {
    *Blocks = ((UINT64)Bits (csd, 48, 22) + 1) * 1024;
  } else {
    *Blocks = ((UINT64)(Bits (csd, 62, 12) + 1) << (Bits (csd, 47, 3) + 2)) *
              (1u << Bits (csd, 80, 4)) / 512;
  }
  if (!Cmd (7, mRca, RSP_48B)) return EFI_DEVICE_ERROR;
  if (!mHighCap && !Cmd (16, 512, RSP_48)) return EFI_DEVICE_ERROR;
  if (Cmd (55, mRca, RSP_48) && Cmd (6, 2, RSP_48)) W8 (0x28, 0x02);  /* bus de 4 bits */
  Clock (0);                      /* 19,2 MHz */
  return EFI_SUCCESS;
}

/* lectura o escritura de hasta 128 bloques seguidos */
static BOOLEAN Chunk (UINT64 Lba, UINT32 N, UINT8 *Buf, BOOLEAN Wr)
{
  UINT32 i, k, w, idx = Wr ? (N > 1 ? 25 : 24) : (N > 1 ? 18 : 17);
  UINT16 mode = (UINT16)((Wr ? 0 : 0x10) | (N > 1 ? 0x26 : 0));   /* multi, cuenta, CMD12 automatico */

  for (i = 0; i < 100000 && (R32 (0x24) & 3); i++) MicroSecondDelay (10);
  W32 (0x30, 0xFFFFFFFF);
  W32 (0x08, (UINT32)(mHighCap ? Lba : Lba * 512));
  W16 (0x04, 512);
  W16 (0x06, (UINT16)N);
  W16 (0x0C, mode);
  W16 (0x0E, (UINT16)((idx << 8) | RSP_48 | DATA));
  if (!Wait (1) || (R32 (0x10) & 0xFDF90000)) return FALSE;       /* errores de la tarjeta */
  for (k = 0; k < N; k++) {
    if (!Wait (Wr ? 0x10 : 0x20)) return FALSE;
    for (i = 0; i < 128; i++) {
      if (Wr) { CopyMem (&w, Buf + k * 512 + i * 4, 4); W32 (0x20, w); }
      else    { w = R32 (0x20); CopyMem (Buf + k * 512 + i * 4, &w, 4); }
    }
  }
  if (!Wait (2)) return FALSE;
  if (!Wr) return TRUE;
  for (i = 0; i < 20000; i++) {          /* esperar a que la tarjeta termine de grabar */
    if ((R32 (0x24) & 0x00100000) && Cmd (13, mRca, RSP_48)) {
      w = R32 (0x10);
      if (w & 0xFDF90000) return FALSE;
      if ((w & 0x100) && ((w >> 9) & 0xF) == 4) return TRUE;
    }
    MicroSecondDelay (100);
  }
  return FALSE;
}

static EFI_STATUS Transfer (UINT64 Lba, UINTN Count, UINT8 *Buf, BOOLEAN Wr)
{
  UINT32 n, t;
  while (Count) {
    n = Count > 128 ? 128 : (UINT32)Count;
    for (t = 0; t < 3 && !Chunk (Lba, n, Buf, Wr); t++) {
      ResetLines (6);
      Cmd (12, 0, RSP_48B);              /* cortar la transferencia a medias */
      MicroSecondDelay (10000);
    }
    if (t == 3) { LOG ("error de %a en el sector %ld\n", Wr ? "escritura" : "lectura", Lba); return EFI_DEVICE_ERROR; }
    Lba += n; Count -= n; Buf += n * 512;
  }
  return EFI_SUCCESS;
}

static EFI_BLOCK_IO_MEDIA mMedia = { 1, TRUE, TRUE, FALSE, FALSE, FALSE, 512, 4, 0 };

static EFI_STATUS Check (UINT32 Id, EFI_LBA Lba, UINTN Size, VOID *Buf)
{
  if (Id != mMedia.MediaId) return EFI_MEDIA_CHANGED;
  if (Size % 512) return EFI_BAD_BUFFER_SIZE;
  if (Size && (Buf == NULL || Lba > mMedia.LastBlock || Size / 512 > mMedia.LastBlock - Lba + 1)) return EFI_INVALID_PARAMETER;
  return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI BlkReset (EFI_BLOCK_IO_PROTOCOL *This, BOOLEAN Ext) { return EFI_SUCCESS; }
static EFI_STATUS EFIAPI BlkFlush (EFI_BLOCK_IO_PROTOCOL *This) { return EFI_SUCCESS; }
static EFI_STATUS EFIAPI BlkRead (EFI_BLOCK_IO_PROTOCOL *This, UINT32 Id, EFI_LBA Lba, UINTN Size, VOID *Buf)
{
  EFI_STATUS s = Check (Id, Lba, Size, Buf);
  return EFI_ERROR (s) ? s : Transfer (Lba, Size / 512, Buf, FALSE);
}
static EFI_STATUS EFIAPI BlkWrite (EFI_BLOCK_IO_PROTOCOL *This, UINT32 Id, EFI_LBA Lba, UINTN Size, VOID *Buf)
{
  EFI_STATUS s = Check (Id, Lba, Size, Buf);
  return EFI_ERROR (s) ? s : Transfer (Lba, Size / 512, Buf, TRUE);
}

static EFI_BLOCK_IO_PROTOCOL mBlk = { EFI_BLOCK_IO_PROTOCOL_REVISION, &mMedia, BlkReset, BlkRead, BlkWrite, BlkFlush };

static struct { VENDOR_DEVICE_PATH V; EFI_DEVICE_PATH_PROTOCOL End; } mPath = {
  { { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { sizeof (VENDOR_DEVICE_PATH), 0 } },
    { 0x6b1f0c52, 0x8a1e, 0x4c0b, { 0x9d, 0x0a, 0x50, 0x4f, 0x50, 0x34, 0x53, 0x44 } } },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

EFI_STATUS EFIAPI SdCardEntry (EFI_HANDLE Image, EFI_SYSTEM_TABLE *St)
{
  EFI_HANDLE h = NULL;
  EFI_STATUS s;
  UINT64 n = 0;
  UINT32 i;
  for (i = 0; i < 4; i++) {
    s = CardInit (&n);
    if (!EFI_ERROR (s)) break;
    W8 (0x29, 0);  PowerAck ();
    MicroSecondDelay (300000);
  }
  if (EFI_ERROR (s)) { LOG ("no se puede iniciar la tarjeta: %r\n", s); return EFI_SUCCESS; }
  mMedia.LastBlock = n - 1;
  return gBS->InstallMultipleProtocolInterfaces (&h, &gEfiDevicePathProtocolGuid, &mPath,
                                                 &gEfiBlockIoProtocolGuid, &mBlk, NULL);
}
