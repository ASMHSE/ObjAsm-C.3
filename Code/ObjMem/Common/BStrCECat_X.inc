; ==================================================================================================
; Title:      BStrCECat_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCECat
; Purpose:    Concatenate 2 BSTRs with length limitation and return the the address of the ZTC.
;             The destination string buffer should have at least enough room for the maximum number
;             of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
BStrCECat proc pDstBStr:POINTER, pSrcBStr:POINTER, dMaxChars:DWORD
  invoke BStrCCat, pDstBStr, pSrcBStr, dMaxChars
  mov xcx, pDstBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  add xax, xcx                                          ;xax -> ZTC
  ret
BStrCECat endp
