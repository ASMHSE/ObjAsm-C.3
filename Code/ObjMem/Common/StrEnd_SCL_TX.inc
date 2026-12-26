; ==================================================================================================
; Title:      StrEnd_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Checks a DWORD (32 bit) or a QWORD (64 bit) at once.
;               - Page safe: the loads are aligned, so they never cross a page boundary, and each
;                 of them contains at least 1 BYTE of the string.
; ==================================================================================================


if TARGET_BITNESS eq 32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <00010001h>
    $HighBits textequ <80008000h>
  else
    $LowBits  textequ <01010101h>
    $HighBits textequ <80808080h>
  endif
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <0001000100010001h>
    $HighBits textequ <8000800080008000h>
  else
    $LowBits  textequ <0101010101010101h>
    $HighBits textequ <8080808080808080h>
  endif
endif

if TARGET_BITNESS eq 32
  $Val textequ <edx>
else
  $Val textequ <r8>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_SCL / StrEndW_SCL
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     xax -> ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> String

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  ??mov r10, $LowBits
  ??mov r11, $HighBits
  mov xax, xcx
  and xax, -sizeof(POINTER)                             ;xax -> first aligned block
  shl ecx, 3                                            ;cl = 8*misalignment
  mov $Val, [xax]
  not $Val                                              ;Set all BYTEs in front of the string to FFh
  shr $Val, cl
  shl $Val, cl
  not $Val
align ALIGN_CODE
@@Scan:
repeat 3
if TARGET_BITNESS eq 32
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits                                    ;Lowest bit set = high bit of the ZTC
else
  mov rcx, r8
  sub rcx, r10
  not r8
  and rcx, r8
  and rcx, r11                                          ;Lowest bit set = high bit of the ZTC
endif
  jnz @@Found
  mov $Val, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
endm
if TARGET_BITNESS eq 32
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits
else
  mov rcx, r8
  sub rcx, r10
  not r8
  and rcx, r8
  and rcx, r11
endif
  jnz @@Found
  mov $Val, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
  jmp @@Scan

@@Found:
  bsf xcx, xcx
  shr ecx, 3
  add xax, xcx                                          ;xax -> ZTC (WIDE: ZTC + 1)
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and xax, -2
endif
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  lea xax, [xcx - sizeof(CHR)]
@@:
  add xax, sizeof(CHR)
  cmp WORD ptr [xax], 0
  jne @B
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
