; ==================================================================================================
; Title:      StrSpan_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrSpan (SPAN_NOT = FALSE) and StrCSpan (SPAN_NOT = TRUE).
;               - The set is converted into a table of 256 bits, so the size of the set has almost
;                 no influence on the speed.
;               - WIDE: characters above 0FFh are found by their low BYTE and searched in the set.
;             Version C.1.1, December 2026
;               - WIDE: a second table for the characters above 0FFh. The characters below are no
;                 longer searched in the set.
;               - StrCSpan: the ZTC is part of the table.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSpanA_SCL / _SSE2 / _AVX2, StrSpanW_SCL / _SSE2 / _AVX2
; Purpose:    Count the characters at the beginning of a string that belong to a character set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCSpanA_SCL / _SSE2 / _AVX2, StrCSpanW_SCL / _SSE2 / _AVX2
; Purpose:    Count the characters at the beginning of a string that do not belong to a character
;             set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters. It is the string length if no character of the set was
;             found.


.code
align ALIGN_CODE
ProcName proc uses xbx xsi xdi pString:POINTER, pCharSet:POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  local dTable[8]:DWORD
else
  local dTable[16]:DWORD                                ;Characters < 256, low BYTE of the others
endif

if TARGET_BITNESS eq 32
  mov ebx, pString
  mov esi, pCharSet
else
  mov rbx, rcx
  mov rsi, rdx
endif
  mov xdi, xsi                                          ;xdi -> CharSet
  xor eax, eax
  for Offs, <0, 1, 2, 3, 4, 5, 6, 7>
    mov dTable[4*Offs], eax
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov dTable[4*Offs + 32], eax
    endif
  endm
if SPAN_NOT
  mov dTable[0], 1                                      ;The ZTC ends the search
endif
  jmp @@SetLoad

@@SetNext:
  movzx ecx, al
  shr ecx, 5
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test ah, ah
  jz @@SetBit
  add ecx, 8                                            ;Second table
@@SetBit:
endif
  mov edx, dTable[4*xcx]
  bts edx, eax                                          ;Uses the lower 5 bits of eax
  mov dTable[4*xcx], edx
  add xsi, sizeof(CHR)
@@SetLoad:
  movzx eax, CHR ptr [xsi]
  test eax, eax
  jnz @@SetNext
  mov xsi, xbx                                          ;xsi -> String
  jmp @@Load

align ALIGN_CODE
@@Next:
  add xsi, sizeof(CHR)
@@Load:
  movzx eax, CHR ptr [xsi]
  movzx ecx, al
  shr ecx, 5
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test ah, ah
  jnz @@Above255
endif
  mov edx, dTable[4*xcx]
  bt edx, eax
if SPAN_NOT
  jnc @@Next
else
  jc @@Next                                             ;The ZTC is not in the table
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  jmp @@Exit

align ALIGN_CODE
@@Above255:
  mov edx, dTable[4*xcx + 32]
  bt edx, eax
  if SPAN_NOT
    jnc @@Next
  else
    jnc @@Exit
  endif
  mov xcx, xdi                                          ;Same low BYTE => search the character
@@Search:
  movzx edx, CHR ptr [xcx]
  add xcx, sizeof(CHR)
  cmp edx, eax
  je @@InSet
  test edx, edx
  jnz @@Search
  if SPAN_NOT
    jmp @@Next                                          ;Not in the set
@@InSet:
  else
    jmp @@Exit                                          ;Not in the set
@@InSet:
    jmp @@Next
  endif
endif
@@Exit:
  mov xax, xsi
  sub xax, xbx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1                                            ;BYTEs => characters
endif
  ret
ProcName endp
