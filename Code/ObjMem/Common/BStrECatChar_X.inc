; ==================================================================================================
; Title:      BStrECatChar_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECatChar
; Purpose:    Append a WIDE character to a BSTR and return the address of the ZTC.
;             BStrECatChar does not perform any length checking. The destination buffer must have
;             enough room for at least BStrLength(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> WIDE character.
; Return:     xax -> ZTC.

if TARGET_BITNESS eq 32
  @ArgSize equ 8                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
BStrECatChar proc pDstBStr:POINTER, wChar:CHRW
  ?mov ecx, [esp + 4]                                   ;pDstBStr
  ?mov edx, [esp + 8]                                   ;wChar
  mov eax, [xcx - sizeof(DWORD)]                        ;Get the size of DstBStr
  add xax, xcx                                          ;xax = insertion pointer
  add DWORD ptr [xcx - sizeof(DWORD)], sizeof(CHRW)     ;Increment the size
  movzx edx, dx                                         ;Include the ZTC in the write operation
  mov DCHRW ptr [xax], edx                              ;Write character and ZTC
  add xax, sizeof(CHRW)                                 ;Return xax -> ZTC
  ret @ArgSize
BStrECatChar endp

OPTION PROC:DEFAULT
