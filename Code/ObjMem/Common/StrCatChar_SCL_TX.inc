; ==================================================================================================
; Title:      StrCatChar_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and the flag CAT_LIMITED: FALSE =
;                 StrCatChar, TRUE = StrCCatChar.
;               - Checks a DWORD (32 bit) or a QWORD (64 bit) at once.
;               - Page safe: the loads are aligned. The limit is checked once per aligned block of
;                 32 BYTEs, which lies in a single page.
; ==================================================================================================

if TARGET_BITNESS eq 32
  $Val textequ <edx>
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <00010001h>
    $HighBits textequ <80008000h>
  else
    $LowBits  textequ <01010101h>
    $HighBits textequ <80808080h>
  endif
else
  $Val textequ <r9>
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <0001000100010001h>
    $HighBits textequ <8000800080008000h>
  else
    $LowBits  textequ <0101010101010101h>
    $HighBits textequ <8080808080808080h>
  endif
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharA_SCL / _SSE2 / _AVX2, StrCatCharW_SCL / _SSE2 / _AVX2
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatCharA_SCL / _SSE2 / _AVX2, StrCCatCharW_SCL / _SSE2 / _AVX2
; Purpose:    Append a character to the end of a string with length limitation.
;             Nothing is changed if the string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
;                   -1 = no limitation.
; Return:     Nothing.

if CAT_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$CheckLimit
; Purpose:    Exit if an address lies beyond the maximal number of characters. ecx is destroyed.
; Arguments:  None. Expects xax -> character and in 64 bit r8 -> first BYTE beyond the limit.

ifndef $$CAT_MACROS
$$CAT_MACROS equ 1
$$CheckLimit macro
if TARGET_BITNESS eq 32
  mov ecx, eax
  sub ecx, [esp + 4]                                    ;;pString
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1
endif
  cmp ecx, [esp + 12]                                   ;;dMaxChars
else
  cmp rax, r8                                           ;;End
endif
  jae @@Exit
endm
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if CAT_LIMITED
ProcName proc pString:POINTER, cChar:CHR, dMaxChars:DWORD
else
ProcName proc pString:POINTER, cChar:CHR
endif
  ?mov ecx, [esp + 4]                                   ;xcx -> String
if CAT_LIMITED
if TARGET_BITNESS eq 32
  cmp DWORD ptr [esp + 12], 0                           ;dMaxChars
else
  mov r8d, r8d                                          ;Clear the upper DWORD
  lea r8, [rcx + sizeof(CHR)*r8]                        ;r8 -> end = first BYTE beyond the limit
  cmp r8, rcx
endif
  je @@Exit                                             ;dMaxChars = 0
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@Odd
endif
  ??mov r10, $LowBits
  ??mov r11, $HighBits
  mov xax, xcx
  and xax, -sizeof(POINTER)                             ;xax -> first aligned load
  shl ecx, 3                                            ;cl = 8*misalignment
  mov $Val, [xax]
  not $Val                                              ;Set all BYTEs in front of the string to FFh
  shr $Val, cl
  shl $Val, cl
  not $Val
align ALIGN_CODE
@@Scan:
if CAT_LIMITED eq FALSE
repeat 3
if TARGET_BITNESS eq 32
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits
else
  mov rcx, r9
  sub rcx, r10
  not r9
  and rcx, r9
  and rcx, r11
endif
  jnz @@Found
  mov $Val, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
endm
endif
if TARGET_BITNESS eq 32
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits                                    ;Lowest bit set = high bit of the ZTC
else
  mov rcx, r9
  sub rcx, r10
  not r9
  and rcx, r9
  and rcx, r11                                          ;Lowest bit set = high bit of the ZTC
endif
  jnz @@Found
if CAT_LIMITED
  add xax, sizeof(POINTER)
  test al, 32 - 1
  jz @@Block                                            ;Start of an aligned block
  mov $Val, [xax]
else
  mov $Val, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
endif
  jmp @@Scan

if CAT_LIMITED
align ALIGN_CODE
@@Block:
  $$CheckLimit                                          ;Limit reached
  mov $Val, [xax]
repeat 32/sizeof(POINTER) - 1
if TARGET_BITNESS eq 32
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits
else
  mov rcx, r9
  sub rcx, r10
  not r9
  and rcx, r9
  and rcx, r11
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
  mov rcx, r9
  sub rcx, r10
  not r9
  and rcx, r9
  and rcx, r11
endif
  jnz @@Found
  add xax, sizeof(POINTER)
  jmp @@Block
endif

align ALIGN_CODE
@@Found:
  bsf xcx, xcx
  shr ecx, 3
  add xax, xcx                                          ;xax -> ZTC (WIDE: ZTC + 1)
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and xax, -2
endif
@@Check:
if CAT_LIMITED
  $$CheckLimit                                          ;No room
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  if TARGET_BITNESS eq 32
    movzx edx, WORD ptr [esp + 8]                       ;cChar
  else
    movzx edx, dx
  endif
  mov DWORD ptr [xax], edx                              ;Write the character and the ZTC
else
  if TARGET_BITNESS eq 32
    movzx edx, BYTE ptr [esp + 8]                       ;cChar
  else
    movzx edx, dl
  endif
  mov WORD ptr [xax], dx                                ;Write the character and the ZTC
endif
@@Exit:
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:                                                  ;WCHARs are never aligned
  mov xax, xcx
@@:
if CAT_LIMITED
  $$CheckLimit                                          ;Limit reached
endif
  cmp WORD ptr [xax], 0
  je @@Check
  add xax, sizeof(CHR)
  jmp @B
endif
ProcName endp

OPTION PROC:DEFAULT
