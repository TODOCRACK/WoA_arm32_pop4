/* Botones del Alcatel Pop 4: Subir = GPIO 90; Bajar y Encendido = PON del PM8909 (solo lectura). */
#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/DevicePath.h>
#include <Protocol/PlatformVirtualKeyboard.h>

#define VOLUP_CFG   (0x01000000 + 90 * 0x1000)
#define SPMI_CORE   0x0200F000
#define SPMI_OBS    0x02C00000
#define PON_RT_STS  0x10            /* registro 0x810: bit0 encendido, bit1 bajar */
#define LARGA_MS    800
#define LOG(...)    DEBUG ((DEBUG_ERROR, "BOTON: " __VA_ARGS__))

static INT32   mApid = -1;
static BOOLEAN mUp, mDown, mPwr, mPwrLarga;
static UINT64  mPwrDesde;

static INT32 ReadPon (void)
{
  UINT32 base, i, s;
  if (mApid < 0) return -1;
  base = SPMI_OBS + 0x8000 * (UINT32)mApid;
  MmioWrite32 (base, (1u << 27) | (PON_RT_STS << 4));   /* lectura de 1 byte */
  for (i = 0; i < 1000; i++) {
    s = MmioRead32 (base + 0x08);
    if (s & 0xF) return (s == 1) ? (INT32)(MmioRead32 (base + 0x18) & 0xFF) : -1;
    MicroSecondDelay (1);
  }
  return -1;
}

static void Leer (BOOLEAN *Up, BOOLEAN *Down, BOOLEAN *Pwr)
{
  INT32 p = ReadPon ();
  *Up   = (MmioRead32 (VOLUP_CFG + 4) & 1) == 0;        /* activo a nivel bajo */
  *Down = (p >= 0) && (p & 2) != 0;
  *Pwr  = (p >= 0) && (p & 1) != 0;
}

static UINT64 Ms (void)
{
  return GetTimeInNanoSecond (GetPerformanceCounter ()) / 1000000;
}

static BOOLEAN EFIAPI Query (VIRTUAL_KBD_KEY *K)
{
  BOOLEAN up, down, pwr, hay = FALSE;
  Leer (&up, &down, &pwr);
  K->Signature = VIRTUAL_KEYBOARD_KEY_SIGNATURE;
  K->Key.ScanCode = SCAN_NULL;
  K->Key.UnicodeChar = 0;
  if (up && !mUp) {
    K->Key.ScanCode = SCAN_UP; hay = TRUE;
  } else if (down && !mDown) {
    K->Key.ScanCode = SCAN_DOWN; hay = TRUE;
  } else if (pwr && !mPwr) {
    mPwrDesde = Ms (); mPwrLarga = FALSE;
  } else if (pwr && !mPwrLarga && Ms () - mPwrDesde >= LARGA_MS) {
    mPwrLarga = TRUE;
    K->Key.ScanCode = SCAN_ESC; hay = TRUE;
  } else if (!pwr && mPwr && !mPwrLarga) {
    K->Key.UnicodeChar = CHAR_CARRIAGE_RETURN; hay = TRUE;
  }
  mUp = up; mDown = down; mPwr = pwr;
  return hay;
}

static EFI_STATUS EFIAPI Registrar (VOID) { return EFI_SUCCESS; }
static EFI_STATUS EFIAPI Reiniciar (VOID) { Leer (&mUp, &mDown, &mPwr); mPwrLarga = mPwr; return EFI_SUCCESS; }
static EFI_STATUS EFIAPI Limpiar (VIRTUAL_KBD_KEY *K) { return EFI_SUCCESS; }

static PLATFORM_VIRTUAL_KBD_PROTOCOL mKbd = { Registrar, Reiniciar, Query, Limpiar };
static UINT8 mMarca;

static struct { VENDOR_DEVICE_PATH V; EFI_DEVICE_PATH_PROTOCOL End; } mPath = {
  { { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { sizeof (VENDOR_DEVICE_PATH), 0 } },
    { 0x2f7a9e14, 0x0c3b, 0x4d6e, { 0x91, 0x55, 0x50, 0x4f, 0x50, 0x34, 0x4b, 0x59 } } },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

EFI_STATUS EFIAPI KeysEntry (EFI_HANDLE Image, EFI_SYSTEM_TABLE *St)
{
  EFI_HANDLE h = NULL;
  UINT32 i, v;

  MmioWrite32 (VOLUP_CFG, 0x3);             /* GPIO de entrada con resistencia a 1 */
  for (i = 0; i < 512; i++) {               /* canal del arbitro SPMI para el PON */
    v = MmioRead32 (SPMI_CORE + 0x800 + 4 * i);
    if (v != 0 && ((v >> 8) & 0xFFF) == 0x008) { mApid = (INT32)i; break; }
  }
  MicroSecondDelay (1000);
  Reiniciar ();
  return gBS->InstallMultipleProtocolInterfaces (&h,
           &gEfiDevicePathProtocolGuid, &mPath,
           &gPlatformVirtualKeyboardProtocolGuid, &mKbd,
           &gEFIDroidKeypadDeviceProtocolGuid, &mMarca, NULL);
}
