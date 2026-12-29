; ==================================================================================================
; Title:      StrToSt0_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces StrToSt0_AX and StrToSt0_WX.
;               - Bitness neutral code. The WIDE string is not converted to ANSI first.
;               - The digits are collected in general purpose registers instead of a packed BCD.
;               - Powers of 10 from a table instead of the exponential function. Up to 10^27 they are
;                 exact, so the result is the nearest REAL10 number.
; ==================================================================================================


% include &ObjMemPath&Common\PowerOf10Macros_X.inc

if TARGET_BITNESS eq 32
.const
StrToSt0Factors DWORD 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrToSt0A/W
; Purpose:    Load a string representation of a floating point number into the st(0) FPU register.
; Arguments:  Arg1: -> String floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:       - Leading spaces are skipped.
;             - Up to 18 digits are allowed, with a decimal point and an exponent up to 4931.
;             - WIDE: more than 1023 characters behind the leading spaces return f_ERROR.

; --------------------------------------------------------------------------------------------------
; Macro:      GetDigits
; Purpose:    Read digits and add them to the number.
; Arguments:  eax = first character, xsi -> next character.
; Return:     eax = first character that is not a digit, minus "0".
;             xbx = Number (32 bit: last 9 digits, dHigh = digits before them), ecx = digits.

GetDigits macro
  local NextDigit, Add10, Done
  sub eax, "0"
  cmp eax, 9
  ja Done
NextDigit:
  inc ecx
  cmp ecx, 18
  ja @@Error                                            ;;More than 18 digits
if TARGET_BITNESS eq 32
  cmp ecx, 10
  jne Add10
  mov dHigh, ebx
  xor ebx, ebx
Add10:
  lea ebx, [ebx + 4*ebx]
  lea ebx, [eax + 2*ebx]
else
  lea rbx, [rbx + 4*rbx]
  lea rbx, [rax + 2*rbx]
endif
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  sub eax, "0"
  cmp eax, 9
  jbe NextDigit
Done:
endm

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pSource:POINTER
  local dHigh:DWORD, dSign:DWORD, qNumber:QWORD
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  local pStart:POINTER
endif

  mov xsi, pSource
@@:
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  cmp eax, " "
  je @B                                                 ;Skip leading spaces

  mov dSign, eax
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  mov pStart, xsi                                       ;-> second character
endif
  cmp eax, "-"
  je @F
  cmp eax, "+"
  jne @@Digits
@@:
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)

@@Digits:
  xor ebx, ebx                                          ;Number
  xor ecx, ecx                                          ;Number of digits
  xor edi, edi                                          ;Exponent
  GetDigits
  cmp eax, "." - "0"
  jne @F
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  mov edi, ecx
  GetDigits
  sub edi, ecx                                          ;-Number of digits after the point
@@:
  test ecx, ecx
  jz @@Error                                            ;No digits
  cmp eax, -"0"
  je @@Calculate                                        ;End of the string
  cmp eax, "e" - "0"
  je @F
  cmp eax, "E" - "0"
  jne @@Error                                           ;Unacceptable character

  ;Get the exponent
@@:
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  xor edx, edx
  cmp eax, "-"
  sete dl
  je @F
  cmp eax, "+"
  jne @@FirstDigit
@@:
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
@@FirstDigit:
  neg edx                                               ;edx = sign of the exponent, 0 or -1
  push xcx
  xor ecx, ecx
  sub eax, "0"
@@NextDigit:
  cmp eax, 9
  ja @@ExponentError                                    ;No digit
  lea ecx, [ecx + 4*ecx]
  lea ecx, [eax + 2*ecx]
  cmp ecx, 4931
  ja @@ExponentError                                    ;Exponent too large
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  sub eax, "0"
  cmp eax, -"0"
  jne @@NextDigit
  xor ecx, edx
  sub ecx, edx
  add edi, ecx
  pop xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  mov xax, xsi
  sub xax, pStart
  cmp xax, 1023*sizeof(CHR)
  ja @@Error                                            ;String too long (zeros in the exponent)
endif

@@Calculate:
  ;Clear old errors only if necessary, because fnclex is very slow
  fnstsw ax
  test eax, 11000001b                                   ;Error, stack fault, invalid operation
  jz @F
  fnclex
@@:
if TARGET_BITNESS eq 32
  cmp ecx, 9
  ja @F
  mov DWORD ptr qNumber, ebx
  fild DWORD ptr qNumber
  jmp @@Scale
@@:
  mov eax, dHigh
  mul StrToSt0Factors[sizeof(DWORD)*ecx - 9*sizeof(DWORD)]
  add eax, ebx
  adc edx, 0
  mov DWORD ptr qNumber, eax
  mov DWORD ptr qNumber[4], edx
  fild qNumber
else
  mov qNumber, rbx
  fild qNumber
endif

@@Scale:
  test edi, edi
  jz @@SetSign
  lea xdx, PowerOf10Table
  mov eax, edi
  neg eax
  js @F
  cmp eax, 27
  ja @@LargeExponent
  shl eax, 4
  fld REAL10 ptr [xdx + xax]
  fdivp st(1), st(0)
  jmp @@SetSign
@@:
  mov eax, edi
  cmp eax, 27
  ja @@LargeExponent
  shl eax, 4
  fld REAL10 ptr [xdx + xax]
  fmulp st(1), st(0)
@@SetSign:
  cmp dSign, "-"
  jne @F
  fchs
@@:
  fnstsw ax
  test eax, 1                                           ;Test for invalid operation
  jnz @@Error
  mov eax, f_OK
  ret

align ALIGN_CODE
@@LargeExponent:
  mov eax, edi
  ScaleByPowerOf10
  jmp @@SetSign

@@ExponentError:
  pop xcx
@@Error:
  mov eax, f_ERROR
  ret
ProcName endp
