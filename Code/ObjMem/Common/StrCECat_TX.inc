; ==================================================================================================
; Title:      StrCECat_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - All called procedures use the same instruction set or, if they have no AVX2
;                 variant, AVX.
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
$StrSize textequ @CatStr(<StrSize>, %$ChrSuffix, %$LowSuffix)
$StrCECopy textequ @CatStr(<StrCECopy>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECatA_SCL / _SSE2 / _AVX2, StrCECatW_SCL / _SSE2 / _AVX2
; Purpose:    Append a string to another with length limitation and return the address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     xax -> ZTC.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrSize, [esp + 4]                            ;pDstStr
  sub eax, sizeof(CHR)
  mov ecx, eax
  add eax, [esp + 4]                                    ;eax -> ZTC of DstStr
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1                                            ;ecx = number of characters
endif
  mov edx, [esp + 12]                                   ;edx = dMaxChars
  sub edx, ecx                                          ;edx = number of characters that fit
  jbe @@Exit
  invoke $StrCECopy, eax, [esp + 12], edx               ;pSrcStr
@@Exit:
  ret 12
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER, dMaxChars:DWORD
  invoke $StrSize, rcx                                  ;pDstStr
  sub eax, sizeof(CHR)
  mov ecx, eax
  add rax, pDstStr                                      ;rax -> ZTC of DstStr
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1                                            ;ecx = number of characters
endif
  mov r8d, dMaxChars
  sub r8d, ecx                                          ;r8d = number of characters that fit
  jbe @@Exit
  invoke $StrCECopy, rax, pSrcStr, r8d
@@Exit:
  ret
ProcName endp

endif
