; ==================================================================================================
; Title:      uqword2dec_T32.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, May 2022
;               - Initial release.
; Links       https://publik.tuwien.ac.at/files/publik_287602.pdf
;             https://calc.penjee.com/  128 hex calculator
;             https://de.wikipedia.org/wiki/Integer_(Datentyp)
;             Version C.1.1, December 2026
;               - The number is split into parts of 9 digits with 1 to 3 divisions.
;                 The digits are calculated with multiplications.
;               - Only the characters of the number and the ZTC are written into the buffer.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  uqword2decA / uqword2decW
; Purpose:    Convert an unsigned QWORD to its decimal string representation.
; Arguments:  Arg1: -> Destination string buffer.
;             Arg2: QWORD value.
; Return:     eax = Number of BYTEs copied to the destination buffer, including the ZTC.

OPTION PROC:NONE

;Append exactly 9 decimal digits. In: eax = 0..999'999'999, edi -> Destination. Out: edi += 9 CHRs.
Append9Digits macro
  mov edx, 1441151881                                   ;2^57/10^8 + 1
  mul edx
  shrd eax, edx, 25
  shr edx, 25                                           ;edx = 1st digit
  add eax, 1                                            ;eax = fraction, scaled with 2^32
  add edx, '0'
  mov [edi], $SubReg(edx, sizeof(CHR))
  ??Pos = 1
  repeat 4
    mul ebx                                             ;x100 => edx = 2 decimal digits
    %mov edx, DWORD ptr TwoDecDigitTable&TARGET_STR_AFFIX[sizeof(DCHR)*edx]
    mov [edi + sizeof(CHR)*??Pos], $SubReg(edx, sizeof(DCHR))
    ??Pos = ??Pos + 2
  endm
  add edi, 9*sizeof(CHR)
endm

.code
align ALIGN_CODE
ProcName proc pBuffer:POINTER, qValue:QWORD
  mov edx, [esp + 12]                                   ;edx = high DWORD
  test edx, edx
  jnz @F
  invoke udword2dec, POINTER ptr [esp + 8], DWORD ptr [esp + 8]
  ret 12

align ALIGN_CODE
@@:
  push ebx
  push esi
  push edi
  mov eax, [esp + 20]                                   ;eax = low DWORD
  mov edi, [esp + 16]                                   ;edi -> Buffer
  mov ebx, 1000000000
  cmp edx, ebx
  jae @@Long
  div ebx                                               ;eax = upper 1 to 10 digits, edx = lower 9
  mov esi, edx
  invoke udword2dec, edi, eax
  mov ebx, 100
  lea edi, [edi + eax - sizeof(CHR)]                    ;edi -> ZTC
  mov eax, esi
@@Last9:
  Append9Digits
  mov eax, edi
  m2z CHR ptr [edi]                                     ;Set ZTC
  sub eax, [esp + 16]
  pop edi
  pop esi
  add eax, sizeof(CHR)                                  ;eax = number of BYTEs written incl. the ZTC
  pop ebx
  ret 12

;19 or 20 digits
align ALIGN_CODE
@@Long:
  mov esi, eax
  mov eax, edx
  xor edx, edx
  div ebx                                               ;eax = 1..4
  mov ecx, eax
  mov eax, esi
  div ebx
  mov esi, edx                                          ;esi = lower 9 digits
  mov edx, ecx
  div ebx                                               ;eax = 4..18, edx = middle 9 digits
  cmp eax, 10
  jb @F
  mov CHR ptr [edi], '1'
  add edi, sizeof(CHR)
  sub eax, 10
@@:
  add eax, '0'
  mov [edi], $SubReg(eax, sizeof(CHR))
  add edi, sizeof(CHR)
  mov eax, edx
  mov ebx, 100
  Append9Digits
  mov eax, esi
  jmp @@Last9
ProcName endp

OPTION PROC:DEFAULT
