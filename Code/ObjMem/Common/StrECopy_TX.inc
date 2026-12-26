; ==================================================================================================
; Title:      StrECopy_TX.inc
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
$StrCopy textequ @CatStr(<StrCopy>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECopyA_SCL / _SSE2 / _AVX, StrECopyW_SCL / _SSE2 / _AVX
; Purpose:    Copy a string to a destination buffer and return the address of the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
; Return:     xax -> ZTC.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrCopy, [esp + 8], [esp + 8]                 ;pDstStr, pSrcStr
  add eax, [esp + 4]                                    ;pDstStr
  sub eax, sizeof(CHR)                                  ;eax -> ZTC
  ret 8
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrCopy, rcx, rdx
  add rax, pDstStr
  sub rax, sizeof(CHR)                                  ;rax -> ZTC
  ret
ProcName endp

endif
