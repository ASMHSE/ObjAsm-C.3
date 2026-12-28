; ==================================================================================================
; Title:      byte2hex_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


%externdef HexCharTable&TARGET_STR_AFFIX:CHR

if TARGET_BITNESS eq 32
  $HexTable textequ @CatStr(<offset HexCharTable>, %TARGET_STR_AFFIX)
else
  $HexTable textequ <r10>
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $DChr textequ <eax>
else
  $DChr textequ <ax>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  byte2hexA / byte2hexW
; Purpose:    Convert a BYTE to its hexadecimal string representation.
; Arguments:  Arg1: -> Destination string buffer.
;             Arg2: BYTE value.
; Return:     Nothing.
; Notes:      The destination buffer must be at least 3 characters large (2 characters + ZTC).

if TARGET_BITNESS eq 32
  @ArgSize equ 8                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pBuffer:POINTER, bValue:BYTE
  ?mov ecx, [esp + 4]                                   ;pBuffer
  ?mov edx, [esp + 8]                                   ;bValue
if TARGET_BITNESS eq 64
  %mov r10, offset HexCharTable&TARGET_STR_AFFIX
endif
  movzx eax, dl
  mov $DChr, DCHR ptr [$HexTable + sizeof(DCHR)*xax]
  mov DCHR ptr [xcx], $DChr
  m2z CHR ptr [xcx + sizeof(DCHR)]                      ;Set ZTC
  ret @ArgSize
ProcName endp

OPTION PROC:DEFAULT
