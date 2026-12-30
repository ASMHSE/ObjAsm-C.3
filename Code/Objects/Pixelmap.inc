; ==================================================================================================
; Title:      Pixelmap.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    Select the code of the Pixelmap object.
; Notes:      Version C.1.3, December 2026
;               - FloodFill and Resize, see Pixelmap_SCL.inc.
;             Version C.1.2, December 2026
;               - Option PIXELMAP_AVX2.
;             Version C.1.1, December 2026
;               - The object code moved to Pixelmap_SCL.inc, Pixelmap_SSE2.inc and
;                 Pixelmap_AVX2.inc.
;             Version C.1.0, October 2017
;               - Initial release.
;
;             Pixelmap_SCL:   scalar code.
;             Pixelmap_SSE2:  SSE2 code, derived from Pixelmap_SCL.
;             Pixelmap_AVX2:  AVX2 code, derived from Pixelmap_SSE2.
;             Pixelmap:       alias of one of them, depending on the CPU(...) option of SysSetup:
;                               - CPU(AVX2) or better selects Pixelmap_AVX2. The program does not
;                                 check the CPU and crashes on PCs without AVX2.
;                               - CPU(SSE2) up to CPU(AVX) selects Pixelmap_SSE2.
;                               - 64-bit targets always have SSE2 and select at least Pixelmap_SSE2.
;             All objects are available and can also be used with their own names. A program that does not need
;               the AVX2 objects gets smaller with this line before MakeObjects Pixelmap:
;                 PIXELMAP_AVX2 equ FALSE
;               It applies to Pixelmap and PixelCanvas and has no effect with CPU(AVX2) or better.
;             This works with MakeObjects and LoadObjects, Pixelmap.lib contains all objects.
;             The selected object always gets PixelmapID. A stream can be loaded by all programs, no
;               matter which code they use.
; ==================================================================================================


ifndef PIXELMAP_AVX2
  PIXELMAP_AVX2     equ   TRUE                          ;See Notes
endif

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  Pixelmap_SCL_ID   equ   PixelmapAltID
  Pixelmap_SSE2_ID  equ   PixelmapAlt2ID
  Pixelmap_AVX2_ID  equ   PixelmapID
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  Pixelmap_SCL_ID   equ   PixelmapAltID
  Pixelmap_SSE2_ID  equ   PixelmapID
  Pixelmap_AVX2_ID  equ   PixelmapAlt2ID
else
  Pixelmap_SCL_ID   equ   PixelmapID
  Pixelmap_SSE2_ID  equ   PixelmapAltID
  Pixelmap_AVX2_ID  equ   PixelmapAlt2ID
endif

%include &ObjPath&Pixelmap_SCL.inc
%include &ObjPath&Pixelmap_SSE2.inc
if PIXELMAP_AVX2 or (TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2)
  %include &ObjPath&Pixelmap_AVX2.inc
endif

if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  @CatStr(%??ObjPfx, <Pixelmap>) textequ @CatStr(%??ObjPfx, <Pixelmap_AVX2>)
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  @CatStr(%??ObjPfx, <Pixelmap>) textequ @CatStr(%??ObjPfx, <Pixelmap_SSE2>)
else
  @CatStr(%??ObjPfx, <Pixelmap>) textequ @CatStr(%??ObjPfx, <Pixelmap_SCL>)
endif
