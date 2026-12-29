; ==================================================================================================
; Title:      xword2base_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;               - Bitness neutral code.
;             Original proc UINT64__Baseform
;             Modification from bitRAKE's fasmg_playground
;             https://github.com/bitRAKE/fasmg_playground/blob/master/string/baseform.asm
;             Version C.1.1, December 2026
;               - All div instructions replaced by multiplications with the reciprocal of the base.
;               - Bases 2, 4, 8, 16 and 32 are converted with shifts.
;               - A base outside of 2..36 returns an empty string. Before, it crashed.
; ==================================================================================================



; --------------------------------------------------------------------------------------------------
; Procedure:  xword2base
; Purpose:    Convert an sxword/xword to a defined base.
; Arguments:  Arg1: -> Buffer
;             Arg2: Number
;             Arg3: Base, 2 to 36.
; Return:     xax -> Transformed number to base x.
;             ecx = BYTEs contained in the buffer, including the ZTC.

ifdef InputIsDword
  INPUT_TYPE textequ <DWORD>
else
  INPUT_TYPE textequ <XWORD>
endif

.const
align 64
DIGIT_TABLE CHR '0','1','2','3','4','5','6','7','8','9'
            CHR 'A','B','C','D','E','F','G','H','I','J','K','L','M'
            CHR 'N','O','P','Q','R','S','T','U','V','W','X','Y','Z'

align @WordSize
RECIPROCAL_TABLE label XWORD                            ;2^TARGET_BITNESS/base, bases 2 to 36
if TARGET_BITNESS eq 32
  DWORD 080000000h, 055555555h, 040000000h, 033333333h, 02AAAAAAAh, 024924924h
  DWORD 020000000h, 01C71C71Ch, 019999999h, 01745D174h, 015555555h, 013B13B13h
  DWORD 012492492h, 011111111h, 010000000h, 00F0F0F0Fh, 00E38E38Eh, 00D79435Eh
  DWORD 00CCCCCCCh, 00C30C30Ch, 00BA2E8BAh, 00B21642Ch, 00AAAAAAAh, 00A3D70A3h
  DWORD 009D89D89h, 0097B425Eh, 009249249h, 008D3DCB0h, 008888888h, 008421084h
  DWORD 008000000h, 007C1F07Ch, 007878787h, 007507507h, 0071C71C7h
else
  QWORD 08000000000000000h, 05555555555555555h, 04000000000000000h, 03333333333333333h
  QWORD 02AAAAAAAAAAAAAAAh, 02492492492492492h, 02000000000000000h, 01C71C71C71C71C71h
  QWORD 01999999999999999h, 01745D1745D1745D1h, 01555555555555555h, 013B13B13B13B13B1h
  QWORD 01249249249249249h, 01111111111111111h, 01000000000000000h, 00F0F0F0F0F0F0F0Fh
  QWORD 00E38E38E38E38E38h, 00D79435E50D79435h, 00CCCCCCCCCCCCCCCh, 00C30C30C30C30C30h
  QWORD 00BA2E8BA2E8BA2E8h, 00B21642C8590B216h, 00AAAAAAAAAAAAAAAh, 00A3D70A3D70A3D70h
  QWORD 009D89D89D89D89D8h, 0097B425ED097B425h, 00924924924924924h, 008D3DCB08D3DCB08h
  QWORD 00888888888888888h, 00842108421084210h, 00800000000000000h, 007C1F07C1F07C1F0h
  QWORD 00787878787878787h, 00750750750750750h, 0071C71C71C71C71Ch
endif

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pBuffer:POINTER, xInput:INPUT_TYPE, dBase:DWORD
  local cDigits[TARGET_BITNESS + 2]:CHR                 ;Digits, written from the end

  mov xdi, pBuffer
if TARGET_BITNESS eq 32
  mov ecx, xInput
  mov ebx, dBase
else
  ifdef InputIsDword
    if Signed
      movsxd rcx, edx                                   ;rcx = Number
    else
      mov ecx, edx
    endif
  else
    mov rcx, rdx                                        ;rcx = Number
  endif
  mov ebx, r8d                                          ;ebx = Base
endif
  lea eax, [ebx - 2]
  cmp eax, 34
  ja @@BadBase
if Signed
  test xcx, xcx
  jns @F
  mov CHR ptr [xdi], "-"
  add xdi, sizeof(CHR)
  neg xcx
@@:
endif
  lea xsi, cDigits[sizeof(CHR)*(TARGET_BITNESS + 1)]
  m2z CHR ptr [xsi]                                     ;ZTC
  lea edx, [ebx - 1]
  test edx, ebx
  jz @@PowerOf2

if TARGET_BITNESS eq 64
  lea r11, DIGIT_TABLE
  lea r9, RECIPROCAL_TABLE
  mov r9, [r9 + sizeof(XWORD)*rax]
align ALIGN_CODE
@@Next:
  mov rax, rcx
  mul r9                                                ;rdx = quotient or quotient - 1
  mov rax, rdx
  imul rax, rbx
  sub rcx, rax                                          ;rcx = remainder or remainder + base
  mov rax, rcx
  sub rax, rbx
  cmovae rcx, rax
  cmc
  adc rdx, 0
  sub rsi, sizeof(CHR)
  movzx eax, CHR ptr [r11 + sizeof(CHR)*rcx]
  mov [rsi], $SubReg(eax, sizeof(CHR))
  mov rcx, rdx
  test rdx, rdx
  jnz @@Next
else
  push edi
  mov edi, [RECIPROCAL_TABLE + sizeof(XWORD)*eax]
align ALIGN_CODE
@@Next:
  mov eax, ecx
  mul edi                                               ;edx = quotient or quotient - 1
  mov eax, edx
  imul eax, ebx
  sub ecx, eax                                          ;ecx = remainder or remainder + base
  mov eax, ecx
  sub eax, ebx
  cmovae ecx, eax
  cmc
  adc edx, 0
  sub esi, sizeof(CHR)
  movzx eax, CHR ptr [DIGIT_TABLE + sizeof(CHR)*ecx]
  mov [esi], $SubReg(eax, sizeof(CHR))
  mov ecx, edx
  test edx, edx
  jnz @@Next
  pop edi
endif

; ----- Copy the digits and the ZTC -----
@@Copy:
  lea xcx, cDigits[sizeof(CHR)*(TARGET_BITNESS + 2)]
  sub xcx, xsi                                          ;xcx = number of BYTEs incl. ZTC
  add xsi, xcx
  add xdi, xcx
  neg xcx
align ALIGN_CODE
@@:
  movzx eax, CHR ptr [xsi + xcx]
  mov [xdi + xcx], $SubReg(eax, sizeof(CHR))
  add xcx, sizeof(CHR)
  jnz @B
@@Exit:
  mov xax, pBuffer                                      ;Return -> Buffer
  sub xdi, xax                                          ;Return the number of BYTEs in the buffer,
  mov ecx, edi                                          ;including the ZTC
  ret

; ----- 1 to 5 bits per digit, written directly into the buffer -----
align ALIGN_CODE
@@PowerOf2:
  mov xsi, xcx                                          ;xsi = Number
  bsf ecx, ebx                                          ;ecx = bits per digit
  mov xax, xsi
  add xdi, sizeof(CHR)                                  ;ZTC
@@:
  add xdi, sizeof(CHR)
  shr xax, cl
  jnz @B
  mov xbx, xdi
  m2z CHR ptr [xbx - sizeof(CHR)]
  sub xbx, sizeof(CHR)
if TARGET_BITNESS eq 64
  lea r11, DIGIT_TABLE
endif
align ALIGN_CODE
@@:
  mov eax, esi
  and eax, edx
if TARGET_BITNESS eq 64
  movzx eax, CHR ptr [r11 + sizeof(CHR)*rax]
else
  movzx eax, CHR ptr [DIGIT_TABLE + sizeof(CHR)*eax]
endif
  sub xbx, sizeof(CHR)
  mov [xbx], $SubReg(eax, sizeof(CHR))
  shr xsi, cl
  jnz @B
  jmp @@Exit

@@BadBase:
  m2z CHR ptr [xdi]
  add xdi, sizeof(CHR)
  jmp @@Exit
ProcName endp
