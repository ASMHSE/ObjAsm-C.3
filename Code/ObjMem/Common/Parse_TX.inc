; ==================================================================================================
; Title:      Parse_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - No stack buffers. Long components and sources overwrote the stack.
;               - Returns 2 if the source is empty or ends with a blank.
;               - The character 254 is not replaced with a blank.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $Chr textequ <ax>
else
  $Chr textequ <al>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  ParseA / ParseW
; Purpose:    Extract a blank (space or tab) separated substring from a source string.
; Arguments:  Arg1: -> Destination buffer. Must be large enough to hold the ANSI substring.
;             Arg2: -> Source string.
;             Arg3: Zero based index of the requested ANSI substring.
; Return:     eax = 1: success.
;                   2: insufficient number of components.
;                   3: non matching quotation marks.
;                   4: empty quote.

.code
align ALIGN_CODE
ProcName proc uses xdi xsi pBuffer:POINTER, pInStr:POINTER, ArgNum:DWORD
  ;Count the quotation marks to see if pairs are matched
  mov xsi, pInStr
  xor ecx, ecx
@@Count:
  mov $Chr, [xsi]
  add xsi, sizeof(CHR)
  cmp $Chr, '"'
  sete dl
  movzx edx, dl
  add ecx, edx
  test $Chr, $Chr
  jnz @@Count
  mov eax, 3                                            ;Non matching quotation marks
  test ecx, 1
  jnz @@Exit

  mov xsi, pInStr
  mov xdi, pBuffer
  mov ecx, ArgNum                                       ;ecx = components to skip
  xor edx, edx                                          ;edx = 1 inside of a quote

  ;Search the start of the next component
@@Blanks:
  mov $Chr, [xsi]
  add xsi, sizeof(CHR)
  cmp $Chr, " "
  je @@Blanks
  cmp $Chr, 9
  je @@Blanks
  test $Chr, $Chr
  jz @@Missing
  test ecx, ecx
  jz @@Check                                            ;$Chr = first character

  ;Skip a component
@@Skip:
  cmp $Chr, '"'
  jne @F
  xor edx, 1
@@:
  mov $Chr, [xsi]
  add xsi, sizeof(CHR)
  test $Chr, $Chr
  jz @@Missing
  test edx, edx
  jnz @@Skip
  cmp $Chr, " "
  je @F
  cmp $Chr, 9
  jne @@Skip
@@:
  dec ecx
  jmp @@Blanks

  ;Copy the component without quotation marks
@@Copy:
  mov $Chr, [xsi]
  add xsi, sizeof(CHR)
@@Check:
  test $Chr, $Chr
  jz @@Finish
  cmp $Chr, '"'
  je @@Quote
  cmp $Chr, 9
  jne @F
  mov $Chr, " "                                         ;Tabs are returned as blanks
@@:
  cmp $Chr, " "
  jne @F
  test edx, edx
  jz @@Finish
@@:
  mov [xdi], $Chr
  add xdi, sizeof(CHR)
  jmp @@Copy
@@Quote:
  xor edx, 1
  jmp @@Copy

@@Finish:
  m2z CHR ptr [xdi]                                     ;Set ZTC
  mov eax, 1                                            ;Success
  cmp xdi, pBuffer
  jne @@Exit
  mov eax, 4                                            ;Empty quote
  jmp @@Exit

@@Missing:
  m2z CHR ptr [xdi]
  mov eax, 2                                            ;Insufficient number of components
@@Exit:
  ret
ProcName endp
