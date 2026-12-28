; ==================================================================================================
; Title:      BStrCCatChar_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCCatChar
; Purpose:    Append a WIDE character to a BSTR with length limitation.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> WIDE character.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     Nothing.

if TARGET_BITNESS eq 32
  @ArgSize equ 12                                       ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
BStrCCatChar proc pDstBStr:POINTER, wChar:CHRW, dMaxChars:DWORD
  ?mov ecx, [esp + 4]                                   ;pDstBStr
  ?mov eax, [esp + 12]                                  ;dMaxChars
  ??mov eax, r8d
  shl eax, 1                                            ;eax = dMaxChars in BYTEs
  .if DWORD ptr [xcx - sizeof(DWORD)] < eax             ;Check max char count
    ?mov edx, [esp + 8]                                 ;wChar
    mov eax, DWORD ptr [xcx - sizeof(DWORD)]            ;Get the size of DstBStr
    movzx edx, dx                                       ;Include the ZTC in the write operation
    add DWORD ptr [xcx - sizeof(DWORD)], sizeof(CHRW)   ;Increment the size
    mov DCHRW ptr [xcx + xax], edx                      ;Write character and ZTC
  .endif
  ret @ArgSize
BStrCCatChar endp

OPTION PROC:DEFAULT
