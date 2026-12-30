; ==================================================================================================
; Title:      dec2qword_T32.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - 32-bit version, the 64-bit code is in dec2xword_TX.inc.
;             Version C.1.1, December 2026
;               - Up to 9 digits are collected before the QWORD is calculated.
;             Version C.1.2, December 2026
;               - Too small negative numbers and a sign without digits are reported as failed.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  dec2qwordA / dec2qwordW
; Purpose:    Convert a decimal string to a QWORD.
; Arguments:  Arg1: -> Source string. Possible leading characters are " ", tab, "+" and "-",
;                   followed by a sequence of chars between "0".."9" and finalized by a ZTC.
;                   Other characters terminate the conversion returning zero, like a sign without
;                   digits and numbers that do not fit in a QWORD. Range: -2^63..2^64-1.
; Return:     edx::eax = Converted QWORD.
;             ecx = Conversion result. Zero if succeeded, otherwise failed.

.const
align 4
Dec2QwordPowers DWORD 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  push ebx
  push esi
  push edi
  push ebp
  mov esi, [esp + 20]                                   ;esi -> String
  xor ebp, ebp                                          ;Sign: 0 or -1
  push ebp                                              ;[esp + 4]::[esp] = number
  push ebp
@@:
  movzx eax, CHR ptr [esi]
  add esi, sizeof(CHR)
  cmp eax, " "                                          ;Skip leading blanks
  je @B
  cmp eax, 9
  je @B
  cmp eax, "+"
  je @F
  cmp eax, "-"
  jne @@Part
  dec ebp
@@:
  movzx eax, CHR ptr [esi]                              ;At least one digit must follow
  add esi, sizeof(CHR)

;Collect up to 9 digits in ebx
@@Part:
  xor ebx, ebx
  xor ecx, ecx                                          ;Digit count
@@Digit:
  sub eax, "0"
  cmp eax, 9
  ja @@Failed
  lea ebx, [ebx + 4*ebx]
  inc ecx
  lea ebx, [eax + 2*ebx]                                ;ebx = eax + 10*ebx
  movzx eax, CHR ptr [esi]
  add esi, sizeof(CHR)
  test eax, eax
  jz @F
  cmp ecx, 9
  jne @@Digit
@@:
  ;Number = Number*10^ecx + ebx
  mov edi, eax                                          ;Save the next character
  mov ecx, Dec2QwordPowers[sizeof(DWORD)*ecx]
  mov eax, [esp + 4]
  mul ecx
  jc @@Failed
  xchg eax, ecx                                         ;ecx = high DWORD
  mul DWORD ptr [esp]
  add eax, ebx
  adc edx, 0
  add edx, ecx
  jc @@Failed
  mov [esp], eax
  mov [esp + 4], edx
  mov eax, edi
  test edi, edi
  jnz @@Part

  pop eax
  pop edx
  test ebp, ebp
  jnz @@Negative
@@Succeeded:
  xor ecx, ecx
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret 4

@@Negative:
  neg edx                                               ;Sign correction
  neg eax
  sbb edx, 0
  js @@Succeeded                                        ;-2^63..-1
  mov ecx, eax
  or ecx, edx
  jz @@Succeeded                                        ;-0
  jmp @@Error                                           ;Smaller than -2^63
@@Failed:
  add esp, 8
@@Error:
  xor eax, eax
  xor edx, edx
  mov ecx, -1
  pop ebp
  pop edi
  pop esi
  pop ebx
  ret 4
ProcName endp

OPTION PROC:DEFAULT
