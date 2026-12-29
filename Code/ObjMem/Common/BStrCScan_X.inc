; ==================================================================================================
; Title:      BStrCScan_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 code instead of repne scasw.
; ==================================================================================================

SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCScan
; Purpose:    Scan from the beginning of a BSTR for a character with length limitation.
; Arguments:  Arg1: -> Source WIDE string.
;             Arg2: Maximal character count.
;             Arg3: WIDE character to search for.
; Return:     xax -> Character address or NULL if not found.

if TARGET_BITNESS eq 32
  @ArgSize equ 12                                       ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pBStr:POINTER, dMaxChars:DWORD, wChar:CHRW
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]
  mov eax, [esp + 8]
  mov edx, [ecx - sizeof(DWORD)]
else
  mov eax, edx                                          ;eax = dMaxChars
  mov edx, [rcx - sizeof(DWORD)]
endif
  shr edx, 1                                            ;edx = length in characters
  cmp edx, eax
  cmova edx, eax                                        ;edx = min(length, dMaxChars)
if TARGET_BITNESS eq 32
  movzx eax, WORD ptr [esp + 12]
else
  movzx eax, r8w
endif
  lea xdx, [xcx + sizeof(CHRW)*xdx]                     ;xdx -> behind the last character to check
if SIMD_BYTES ne 0
  add xcx, SIMD_BYTES
  cmp xcx, xdx
  ja @@Short
  if SIMD_BYTES eq 32
    vmovd xmm1, eax
    vpbroadcastw ymm1, xmm1
  else
    movd xmm1, eax
    punpcklwd xmm1, xmm1
    pshufd xmm1, xmm1, 0
  endif
align ALIGN_CODE
@@Block:
  if SIMD_BYTES eq 32
    vpcmpeqw ymm0, ymm1, YMMWORD ptr [xcx - SIMD_BYTES]
    vpmovmskb eax, ymm0
  else
    movdqu xmm0, XMMWORD ptr [xcx - SIMD_BYTES]
    pcmpeqw xmm0, xmm1
    pmovmskb eax, xmm0
  endif
  test eax, eax
  jnz @@Found
  add xcx, SIMD_BYTES
  cmp xcx, xdx
  jbe @@Block
  sub xcx, SIMD_BYTES
  cmp xcx, xdx
  je @@NotFound
  mov xcx, xdx                                          ;Last block, overlaps the previous one
  jmp @@Block
@@Found:
  bsf eax, eax
  lea xax, [xcx + xax - SIMD_BYTES]
  if SIMD_BYTES eq 32
    vzeroupper
  endif
  ret @ArgSize
@@NotFound:
  xor eax, eax
  if SIMD_BYTES eq 32
    vzeroupper
  endif
  ret @ArgSize
@@Short:
  sub xcx, SIMD_BYTES
endif
  ;Scalar code
  sub xdx, 3*sizeof(CHRW)                               ;Limit for 4 characters
  cmp xcx, xdx
  jae @@Last
align ALIGN_CODE
@@Next4:
  cmp ax, [xcx]
  je @@Char0
  cmp ax, [xcx + 2]
  je @@Char1
  cmp ax, [xcx + 4]
  je @@Char2
  cmp ax, [xcx + 6]
  je @@Char3
  add xcx, 4*sizeof(CHRW)
  cmp xcx, xdx
  jb @@Next4
@@Last:
  add xdx, 3*sizeof(CHRW)
@@:
  cmp xcx, xdx
  jae @F
  cmp ax, [xcx]
  je @@Char0
  add xcx, sizeof(CHRW)
  jmp @B
@@:
  xor eax, eax
  ret @ArgSize
@@Char3:
  add xcx, sizeof(CHRW)
@@Char2:
  add xcx, sizeof(CHRW)
@@Char1:
  add xcx, sizeof(CHRW)
@@Char0:
  mov xax, xcx
  ret @ArgSize
ProcName endp

OPTION PROC:DEFAULT
