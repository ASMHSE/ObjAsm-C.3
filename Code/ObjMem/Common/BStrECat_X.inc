; ==================================================================================================
; Title:      BStrECat_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECat
; Purpose:    Append a BSTR to another and return the address of the ZTC.
;             BStrECat does not perform any length checking. The destination buffer must have room
;             for at least BStrLength(Destination) + BStrLength(Source) + 1 characters.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Added BSTR.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
BStrECat proc pDstBStr:POINTER, pSrcBStr:POINTER
  invoke BStrCat, pDstBStr, pSrcBStr
  mov xcx, pDstBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  add xax, xcx                                          ;xax -> ZTC
  ret
BStrECat endp
