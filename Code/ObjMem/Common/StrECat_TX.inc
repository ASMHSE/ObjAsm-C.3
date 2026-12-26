; ==================================================================================================
; Title:      StrECat_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX).
;               - All called procedures use the same instruction set.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrSize textequ @CatStr(<StrSize>, %$ChrSuffix, %SIMD_SUFFIX)
$StrCopy textequ @CatStr(<StrCopy>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatA_SCL / _SSE2 / _AVX, StrECatW_SCL / _SSE2 / _AVX
; Purpose:    Append a string to another and return the address of the ZTC.
; Arguments:  Arg1: -> Destination string. The buffer must have enough room for both strings.
;             Arg2: -> Source string.
; Return:     xax -> ZTC.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrSize, [esp + 4]                            ;pDstStr
  add eax, [esp + 4]
  sub eax, sizeof(CHR)                                  ;eax -> ZTC of DstStr
  mov [esp + 4], eax
  invoke $StrCopy, eax, [esp + 8]                       ;pSrcStr
  add eax, [esp + 4]
  sub eax, sizeof(CHR)                                  ;eax -> new ZTC
  ret 8
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrSize, rcx                                  ;pDstStr
  add rax, pDstStr
  sub rax, sizeof(CHR)                                  ;rax -> ZTC of DstStr
  mov pDstStr, rax
  invoke $StrCopy, rax, pSrcStr
  add rax, pDstStr
  sub rax, sizeof(CHR)                                  ;rax -> new ZTC
  ret
ProcName endp

endif
