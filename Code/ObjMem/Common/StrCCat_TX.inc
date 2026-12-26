; ==================================================================================================
; Title:      StrCCat_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - All called procedures use the same instruction set or, if they have no AVX2
;                 variant, AVX.
;               - The destination string is only scanned up to dMaxChars.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrCLength textequ @CatStr(<StrCLength>, %$ChrSuffix, %SIMD_SUFFIX)
$StrCCopy textequ @CatStr(<StrCCopy>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatA_SCL / _SSE2 / _AVX2, StrCCatW_SCL / _SSE2 / _AVX2
; Purpose:    Append a string to another with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     eax = Number of added BYTEs.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrCLength, [esp + 8], [esp + 12]             ;pDstStr, dMaxChars
  mov ecx, [esp + 12]
  sub ecx, eax                                          ;ecx = number of characters that fit
  jz @@Full
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  add eax, eax                                          ;Characters => BYTEs
endif
  add eax, [esp + 4]                                    ;eax -> ZTC of DstStr
  invoke $StrCCopy, eax, [esp + 12], ecx                ;pSrcStr
  sub eax, sizeof(CHR)                                  ;Exclude the ZTC
  ret 12
@@Full:
  xor eax, eax
  ret 12
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrCLength, rcx, r8d                          ;pDstStr, dMaxChars
  mov r8d, dMaxChars
  sub r8d, eax                                          ;r8d = number of characters that fit
  jz @@Full
  mov rcx, pDstStr
  lea rcx, [rcx + sizeof(CHR)*rax]                      ;rcx -> ZTC of DstStr
  invoke $StrCCopy, rcx, pSrcStr, r8d
  sub eax, sizeof(CHR)                                  ;Exclude the ZTC
  ret
@@Full:
  xor eax, eax
  ret
ProcName endp

endif
