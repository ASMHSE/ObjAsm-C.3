; ==================================================================================================
; Title:      BStrSize_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrSize
; Purpose:    Determine the size of a BSTR including the ZTC + leading DWORD.
; Arguments:  Arg1: -> Source BSTR.
; Return:     eax = String size including the length field and ZTC in BYTEs.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
BStrSize proc pBStr:POINTER
  ?mov ecx, [esp + 4]                                   ;pBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]              ;Size in BYTEs
  add eax, sizeof(DWORD) + sizeof(CHRW)                 ;Size field (DWORD) + ZTC (WORD)
  ret @ArgSize
BStrSize endp

OPTION PROC:DEFAULT
