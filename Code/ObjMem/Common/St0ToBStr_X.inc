; ==================================================================================================
; Title:      St0ToBStr_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  St0ToBStr
; Purpose:    Create a BSTR representation of the content of the st(0) FPU register.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: Minimal number of places from the start of string up to the decimal point.
;                   (f_NOR only)
;             Arg3: Number of decimal places after the decimal point.
;             Arg4: Format flag (f_NOR, f_SCI, f_TRIM, f_ALIGN, f_PLUS) defined in fMath.inc
; Return:     eax = Result code f_OK, f_ERROR, f_NAN, ...
; Notes:      - Same text as St0ToStrW, also if the result code is not f_OK.
;             - The buffer needs room for sizeof(DWORD) + ST0TOSTR_MAX_CHARS*sizeof(CHRW) BYTEs.
;             - st4, st5, st6 and st7 must be empty.

.code
align ALIGN_CODE
St0ToBStr proc uses xbx pDstBStr:POINTER, dPadding:DWORD, dDecimals:DWORD, dFlags:DWORD
  invoke St0ToStrW, pDstBStr, dPadding, dDecimals, dFlags
  mov ebx, eax                                          ;Keep the result code
  invoke StrLengthW, pDstBStr
  mov xcx, pDstBStr
  add eax, eax                                          ;Size in BYTEs without the ZTC
  mov DWORD ptr [xcx - sizeof(DWORD)], eax
  mov eax, ebx
  ret
St0ToBStr endp
