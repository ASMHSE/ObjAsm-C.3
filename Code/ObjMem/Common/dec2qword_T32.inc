; ==================================================================================================
; Title:      dec2qword_T32.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - 32-bit version, the 64-bit code is in dec2xword_TX.inc.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  dec2qwordA / dec2qwordW
; Purpose:    Convert a decimal string to a QWORD.
; Arguments:  Arg1: -> Source string. Possible leading characters are " ", tab, "+" and "-",
;                   followed by a sequence of chars between "0".."9" and finalized by a ZTC.
;                   Other characters terminate the conversion returning zero, like numbers that
;                   do not fit in a QWORD.
; Return:     edx::eax = Converted QWORD.
;             ecx = Conversion result. Zero if succeeded, otherwise failed.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  push ebx
  push esi
  push edi
  push ebp
  mov esi, [esp + 20]                                   ;esi -> String
  xor ebx, ebx                                          ;edi::ebx = number
  xor edi, edi
  xor ebp, ebp                                          ;Sign
@@:
  movzx ecx, CHR ptr [esi]
  add esi, sizeof(CHR)
  cmp ecx, " "                                          ;Skip leading blanks
  je @B
  cmp ecx, 9
  je @B
  cmp ecx, "+"
  je @@NextChar
  cmp ecx, "-"
  jne @@Digit
  mov ebp, -1
  jmp @@NextChar

align ALIGN_CODE
@@Digit:
  sub ecx, "0"
  cmp ecx, 9
  ja @@Failed
  mov edx, 10
  mov eax, edi
  mul edx
  mov edi, eax                                          ;New high DWORD
  jc @@Failed
  mov edx, 10
  mov eax, ebx
  mul edx
  add eax, ecx
  adc edx, 0
  mov ebx, eax
  add edi, edx
  jc @@Failed
@@NextChar:
  movzx ecx, CHR ptr [esi]
  add esi, sizeof(CHR)
  test ecx, ecx
  jnz @@Digit
  mov eax, ebx                                          ;ecx = 0 = succeeded
  mov edx, edi
  xor eax, ebp                                          ;Sign correction
  xor edx, ebp
  sub eax, ebp
  sbb edx, ebp
@@Exit:
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret 4
@@Failed:
  xor eax, eax
  xor edx, edx
  mov ecx, -1
  jmp @@Exit
ProcName endp

OPTION PROC:DEFAULT
