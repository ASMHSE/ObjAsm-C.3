; ==================================================================================================
; Title:      StrCCopy_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - All called procedures use the same instruction set or, if they have no AVX2
;                 variant, AVX.
;               - The ZTC is written after the characters, so the strings may overlap.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrCLength textequ @CatStr(<StrCLength>, %$ChrSuffix, %SIMD_SUFFIX)
$MemShift textequ @CatStr(<MemShift>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCopyA_SCL / _SSE2 / _AVX2, StrCCopyW_SCL / _SSE2 / _AVX2
; Purpose:    Copy a string to a destination buffer with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     eax = Number of copied BYTEs, including the ZTC.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrCLength, [esp + 12], [esp + 12]            ;pSrcStr, dMaxChars
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  add eax, eax                                          ;Characters => BYTEs
endif
  push eax
  invoke $MemShift, [esp + 16], [esp + 16], eax         ;pDstStr, pSrcStr
  pop eax
  mov ecx, [esp + 4]                                    ;ecx -> DstStr
  m2z CHR ptr [ecx + eax]                               ;Set ZTC
  add eax, sizeof(CHR)
  ret 12
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc uses rbx pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrCLength, rdx, r8d                          ;pSrcStr, dMaxChars
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  add eax, eax                                          ;Characters => BYTEs
endif
  mov ebx, eax                                          ;rbx = number of BYTEs, excluding the ZTC
  invoke $MemShift, pDstStr, pSrcStr, eax
  mov rcx, pDstStr
  m2z CHR ptr [rcx + rbx]                               ;Set ZTC
  lea eax, [ebx + sizeof(CHR)]
  ret
ProcName endp

endif
