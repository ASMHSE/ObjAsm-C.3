; ==================================================================================================
; Title:      hex2dword_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


externdef h2dw_Tbl1:BYTE
externdef h2dw_Tbl2:BYTE

if TARGET_BITNESS eq 32
  $Tbl1 textequ <offset h2dw_Tbl1>
  $Tbl2 textequ <offset h2dw_Tbl2>
else
  $Tbl1 textequ <r8>
  $Tbl2 textequ <r9>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2dwordA / hex2dwordW
; Purpose:    Load a string hexadecimal representation of a DWORD.
; Arguments:  Arg1: -> hexadecimal string with 8 characters.
; Return:     eax = DWORD.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pHex:POINTER
  ?mov ecx, [esp + 4]                                   ;pHex
if TARGET_BITNESS eq 64
  lea r8, h2dw_Tbl1
  lea r9, h2dw_Tbl2
endif
$ChrPos = 0
repeat 4                                                ;2 characters => 1 BYTE
  if $ChrPos ne 0
    shl eax, 8
  endif
  movzx edx, CHR ptr [xcx + sizeof(CHR)*$ChrPos]
  mov al, [$Tbl1 + xdx - 48]
  movzx edx, CHR ptr [xcx + sizeof(CHR)*$ChrPos + sizeof(CHR)]
  add al, [$Tbl2 + xdx - 48]
  $ChrPos = $ChrPos + 2
endm
  ret @ArgSize
ProcName endp

OPTION PROC:DEFAULT
