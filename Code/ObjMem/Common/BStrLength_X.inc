; ==================================================================================================
; Title:      BStrLength_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLength
; Purpose:    Determine the length of a BSTR not including the ZTC.
; Arguments:  Arg1: -> Source BSTR.
; Return:     eax = Length of the string in characters.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
BStrLength proc pBStr:POINTER
  ?mov ecx, [esp + 4]                                   ;pBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]              ;Size in BYTEs
  shr eax, 1                                            ;Character count
  ret @ArgSize
BStrLength endp

OPTION PROC:DEFAULT
