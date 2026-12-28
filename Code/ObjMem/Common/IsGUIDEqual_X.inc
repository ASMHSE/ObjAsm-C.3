; ==================================================================================================
; Title:      IsGUIDEqual_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  IsGUIDEqual
; Purpose:    Compare 2 GUIDs.
; Arguments:  Arg1: -> GUID1
;             Arg2: -> GUID2.
; Return:     eax = TRUE if they are equal, otherwise FALSE.

if TARGET_BITNESS eq 32
  @ArgSize equ 8                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
IsGUIDEqual proc pGUID1:POINTER, pGUID2:POINTER
  ?mov ecx, [esp + 4]                                   ;pGUID1
  ?mov edx, [esp + 8]                                   ;pGUID2
$Offset = 0
repeat sizeof(GUID)/sizeof(XWORD) ;4 DWORDs or 2 QWORDs
  mov xax, XWORD ptr [xcx + $Offset]
  cmp xax, XWORD ptr [xdx + $Offset]
  jne @F
  $Offset = $Offset + sizeof(XWORD)
endm
  mov eax, TRUE
  ret @ArgSize
@@:
  xor eax, eax
  ret @ArgSize
IsGUIDEqual endp

OPTION PROC:DEFAULT
