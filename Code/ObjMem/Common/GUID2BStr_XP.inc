; ==================================================================================================
; Title:      GUID2BStr_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;               - Bitness and platform independent code.
;             Version C.1.1, December 2026
;               - GUID2StrW writes the characters.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GUID2BStr
; Purpose:    Convert a GUID to a BSTR.
; Arguments:  Arg1: -> Destination BSTR Buffer. It must hold at least
;                   36 characters plus a terminating zero.
;             Arg2: -> GUID.
; Return:     Nothing.

OPTION PROC:NONE

.code
align ALIGN_CODE
GUID2BStr proc pBString:POINTER, pGUID:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> BString
  mov DWORD ptr [xcx - sizeof(DWORD)], 36*sizeof(CHRW)  ;Size of the string in BYTEs
  jmp GUID2StrW                                         ;Same arguments
GUID2BStr endp

OPTION PROC:DEFAULT
