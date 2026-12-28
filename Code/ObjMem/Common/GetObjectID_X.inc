; ==================================================================================================
; Title:      GetObjectID_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetObjectID
; Purpose:    Retrieve the type ID of an object instance.
; Arguments:  Arg1: -> Object instance.
; Return:     eax = Object class ID.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
GetObjectID proc pObjectInstance:POINTER
  ?mov ecx, [esp + 4]                                   ;pObjectInstance
  xor eax, eax
  test xcx, xcx
  jz @F
  mov xdx, [xcx]                                        ;xdx -> DMT
  mov xcx, [xdx - sizeof(POINTER)]                      ;xcx -> ETT
  mov eax, [xcx - 2*sizeof(DWORD)]                      ;eax = Object ID
@@:
  ret @ArgSize
GetObjectID endp

OPTION PROC:DEFAULT
