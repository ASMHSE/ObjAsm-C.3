; ==================================================================================================
; Title:      StrCopy_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $StrSize textequ <StrSizeW_SCL>
else
  $StrSize textequ <StrSizeA_SCL>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyA_SCL / StrCopyW_SCL
; Purpose:    Copy a string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrSize, [esp + 8]                            ;pSrcStr
  invoke MemShift_SCL, [esp + 12], [esp + 12], eax      ;pDstStr, pSrcStr
  ret 8
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  invoke $StrSize, rdx                                  ;pSrcStr
  invoke MemShift_SCL, pDstStr, pSrcStr, eax
  ret
ProcName endp

endif
