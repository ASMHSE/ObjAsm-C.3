; ==================================================================================================
; Title:      St0ToStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces St0ToStr_AXP.inc and St0ToStr_WXP.inc.
;               - Bitness neutral code.
;               - Numbers from 10^-25 to 10^25: powers of 10 from a table instead of logarithm and
;                 exponential function. The positive ones are exact, so the last digit can be more
;                 accurate.
;               - fistp instead of the slow fbstp, fnclex only if necessary.
;               - f_TRIM: the trimmed zeros are no longer written into the buffer.
; ==================================================================================================


% include &ObjMemPath&Common\PowerOf10Macros_X.inc

externdef TwoDecDigitTableA:CHRA

; --------------------------------------------------------------------------------------------------
; Procedure:  St0ToStrA/W
; Purpose:    Create a string representation of the content of the st(0) FPU register.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Minimal number of places from the start of string up to the decimal point,
;                   including the sign (f_NOR only).
;             Arg3: Number of decimal places after the decimal point.
;             Arg4: Format flag (f_NOR, f_SCI, f_TRIM, f_ALIGNED) defined in fMath.inc
; Return:     eax = Result code f_OK, f_ERROR, f_NAN, ...
; Notes:      - Based on the work of Raymond Filiatreault (FpuLib).
;             - st4, st5, st6 and st7 must be empty.
;             - f_NOR: regular output format
;             - f_SCI: Scientific output format
;             - f_TRIM: Trim zeros on the right
;             - f_ALIGN: Add a heading space to align the output with other negative numbers
;             - f_PLUS: like f_ALIGN, but using a "+" character.

; --------------------------------------------------------------------------------------------------
; Macro:      Unpack8Digits
; Purpose:    Write 8 digits as ANSI characters.
; Arguments:  Arg1: Destination. ecx = number [0..99999999].
; Note:       eax, ecx, edx and xsi are changed.

UnpackPair macro Destination:req, Number:req
if TARGET_BITNESS eq 32
  movzx Number, DCHRA ptr TwoDecDigitTableA[2*Number]
else
  movzx Number, DCHRA ptr [xbx + 2*$SubReg(Number, 8)]
endif
  mov DCHRA ptr Destination, $SubReg(Number, 2)
endm

Unpack4Digits macro Offset4:req                         ;;ecx = number, edx is changed
  imul edx, ecx, 5243                                   ;;2^19/100 + 1
  shr edx, 19
  imul eax, edx, 100
  sub ecx, eax
  UnpackPair bUnpacked[Offset4], edx
  UnpackPair bUnpacked[Offset4 + 2], ecx
endm

Unpack8Digits macro Offset8:req
  mov eax, 3518437209                                   ;;2^45/10000 + 1
  mul ecx
  shr edx, 13
  mov esi, edx                                          ;;esi = higher 4 digits
  imul eax, edx, 10000
  sub ecx, eax
  Unpack4Digits Offset8 + 4
  mov ecx, esi
  Unpack4Digits Offset8
endm

; --------------------------------------------------------------------------------------------------
; Macro:      CopyDigits
; Purpose:    Copy digits to the output buffer.
; Arguments:  xsi -> ANSI digits, xcx = number of digits > 0, xdi -> output buffer.
; Return:     xsi and xdi -> behind the digits.

CopyDigits macro
  local Next
  add xsi, xcx
  lea xdi, [xdi + sizeof(CHR)*xcx]
  neg xcx
Next:
  movzx eax, CHRA ptr [xsi + xcx]
  mov [xdi + sizeof(CHR)*xcx], $SubReg(eax, sizeof(CHR))
  inc xcx
  jnz Next
endm

PutChar macro Char:req
  mov CHR ptr [xdi], Char
  add xdi, sizeof(CHR)
endm

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pBuffer:POINTER, dPadding:DWORD, dDecimals:DWORD, dFlags:DWORD
  local dExponent       :DWORD
  local dSign           :DWORD
  local qNumber         :QWORD
  local wPrvCtrlWord    :WORD
  local wTruncCtrlWord  :WORD
  local wStatusWord     :WORD
  local tValue[16]      :BYTE
  local bUnpacked[20]   :BYTE

  ;Limit the number of decimals to 15 and the characters before the decimal point to 17
  mov eax, 15
  cmp dDecimals, eax
  jbe @F
  mov dDecimals, eax
@@:
  mov eax, 17
  cmp dPadding, eax
  jbe @F
  mov dPadding, eax
@@:

  mov eax, " "                                          ;Sign character
  test dFlags, f_PLUS
  jz @F
  mov eax, "+"
@@:
  mov dSign, eax

  ;Clear old errors only if necessary, because fnclex is very slow
  fnstsw ax
  test eax, 11000001b                                   ;Error, stack fault, invalid operation
  jz @F
  fnclex
@@:
  fld st(0)
  fstp REAL10 ptr tValue
  movzx ecx, WORD ptr tValue[8]                         ;Sign and exponent
  mov eax, ecx
  and ecx, 7FFFh
  sub ecx, 16383 - 86
  cmp ecx, 2*86
  ja @@Special                                          ;Zero, very small or large, NAN, infinity
  cmp DWORD ptr tValue[4], 0
  jns @@Special                                         ;Not normalized
  test eax, 8000h
  jz @F
  mov dSign, "-"
@@:

  ;Get the characteristic of the logarithm
  sub ecx, 86                                           ;Binary exponent
  imul ecx, ecx, 78913                                  ;2^18*log10(2)
  sar ecx, 18                                           ;Characteristic or characteristic - 1
  if TARGET_BITNESS eq 64
    movsxd rcx, ecx
  endif
  lea xdx, PowerOf10Table
  lea xax, [xcx + 1]
  shl xax, 4
  fld REAL10 ptr [xdx + xax]
  fld st(1)
  fabs
  fcomip st(0), st(1)
  fstp st(0)
  jb @F
  inc xcx
@@:
  mov dExponent, ecx
  mov eax, dDecimals

  test dFlags, f_SCI
  jnz @@Scientific
  test ecx, ecx                                         ;Check if number is < 1
  js @@Scale
  cmp ecx, 15                                           ;If number is >= 10^16
  ja @@SetScientific                                    ;Switch to scientific notation
  add ecx, eax
  sub ecx, 15                                           ;If integer + decimal digits > 16
  jle @@Scale
  sub eax, ecx                                          ;Reduce decimal digits as required
  mov dDecimals, eax
  jmp @@Scale

@@SetScientific:
  or dFlags, f_SCI
  mov eax, 15
  mov dDecimals, eax
@@Scientific:
  sub eax, dExponent
  cmp eax, 27
  jg @@LargePower
@@Scale:                                                ;eax = power of 10 [-25..27]
  if TARGET_BITNESS eq 64
    cdqe
  endif
  shl xax, 4
  fld REAL10 ptr [xdx + xax]
  fmul st(0), st(1)                                     ;-> integer with up to 16 digits
  jmp @@Unpack

align ALIGN_CODE
@@Special:
  ;Check first if value on FPU is valid or equal to zero
  fnclex
  ftst                                                  ;Test value on FPU
  fnstsw ax                                             ;Get result
  test eax, mask fC3                                    ;Check it for zero and NAN
  jz @F                                                 ;Continue if valid non-zero
  test eax, mask fC0                                    ;Now check it for NAN
  jnz @@Error                                           ;Src is NAN or infinity - cannot convert
  mov dExponent, 0
  fldz
  jmp @@Unpack
@@:
  test eax, mask fC0
  jz @F
  mov dSign, "-"
@@:

  ;Get the size of the number
  fld st(0)                                             ;Copy it
  fabs                                                  ;Insures a positive value
  fLogT                                                 ;log10(Src)
  fnstcw wPrvCtrlWord                                   ;Get current control word
  mov ax, wPrvCtrlWord
  or ax, 0C00h                                          ;Set it for truncating
  mov wTruncCtrlWord, ax
  fldcw wTruncCtrlWord                                  ;Change rounding code of FPU to truncate
  fist dExponent                                        ;Store characteristic of logarithm
  fldcw wPrvCtrlWord                                    ;Load back the former control word
  ftst                                                  ;Test logarithm for its sign
  fnstsw ax                                             ;Get result
  test eax, mask fC0                                    ;Check if negative
  .if !ZERO?
    dec dExponent
  .endif
  fstp st(0)                                            ;Get rid of the logarithm

  mov eax, dDecimals
  .ifBitClr dFlags, f_SCI                               ;Regular decimal notation
    mov ecx, dExponent
    test ecx, ecx                                       ;Check if number is < 1
    .if !SIGN?
      or dFlags, f_SCI                                  ;>= 10^16: switch to scientific notation
      mov eax, 15
      mov dDecimals, eax
      sub eax, ecx
    .endif
  .else
    sub eax, dExponent
  .endif

@@LargePower:
  ;Multiply the number by the power of 10 to generate required integer
  fld st(0)
  ScaleByPowerOf10

@@Unpack:
  fistp qNumber                                         ;Integer with up to 16 digits, or 10^16
  fnstsw ax
  test eax, 1                                           ;Test for invalid operation
  jnz @@Error                                           ;Clean-up and return error

  ;Unpack the digits: 1 position for the sign, then 18 digits
  if TARGET_BITNESS eq 32
    mov eax, DWORD ptr qNumber
    mov edx, DWORD ptr qNumber[4]
    test edx, edx
    jns @F
    neg eax
    adc edx, 0
    neg edx
@@:
    mov ecx, 100000000
    div ecx                                             ;eax = higher part, edx = lower 8 digits
    mov ebx, eax
    mov ecx, edx
  else
    mov rcx, qNumber
    mov rax, rcx
    neg rcx
    cmovs rcx, rax                                      ;Absolute value
    mov rax, 0ABCC77118461CEFDh                         ;2^90/10^8 + 1
    mul rcx
    shr rdx, 26
    imul eax, edx, 100000000
    sub ecx, eax                                        ;ecx = lower 8 digits
    mov edi, edx                                        ;edi = higher part
    lea rbx, TwoDecDigitTableA
  endif
  mov DWORD ptr bUnpacked, 30303030h
  Unpack8Digits 11
  if TARGET_BITNESS eq 32
    mov ecx, ebx
  else
    mov ecx, edi
  endif
  cmp ecx, 100000000
  jb @F
  mov bUnpacked[2], "1"
  xor ecx, ecx
@@:
  Unpack8Digits 3

  ;Write the number
  mov xdi, pBuffer
  mov edx, dSign
  mov ebx, dDecimals
  test dFlags, f_SCI
  jnz @@WriteScientific

  ;REGULAR NOTATION
  mov ecx, dExponent                                    ;At least 1 integer digit
  xor eax, eax
  test ecx, ecx
  cmovs ecx, eax
  inc ecx
  mov eax, 19
  sub eax, ebx
  sub eax, ecx
  lea xsi, bUnpacked
  add xsi, xax                                          ;xsi -> 1st digit to display
  cmp BYTE ptr [xsi - 1], "1"                           ;One digit more after rounding
  jne @F
  dec xsi
  inc ecx
@@:

  ;Padding, the sign character is included
  mov eax, dPadding
  sub eax, ecx
  jle @@WriteSign
  cmp edx, " "
  jne @F
  test dFlags, f_ALIGN
  jz @@Pad
@@:
  dec eax
  jz @@WriteSign
@@Pad:
  PutChar " "
  dec eax
  jnz @@Pad

@@WriteSign:
  cmp edx, " "
  jne @F
  test dFlags, f_ALIGN
  jz @@WriteInteger
@@:
  PutChar $SubReg(edx, sizeof(CHR))

@@WriteInteger:
  CopyDigits
  test ebx, ebx
  jz @@Done
  test dFlags, f_TRIM                                   ;Trim right zeros
  jz @F
@@Trim:
  cmp BYTE ptr [xsi + xbx - 1], "0"
  jne @F
  dec ebx
  jnz @@Trim
  jmp @@Done
@@:
  PutChar "."
  mov ecx, ebx
  CopyDigits
  jmp @@Done

align ALIGN_CODE
@@WriteScientific:
  cmp edx, " "
  jne @F
  test dFlags, f_ALIGN
  jz @@WriteMantissa
@@:
  PutChar $SubReg(edx, sizeof(CHR))
@@WriteMantissa:
  mov eax, 18
  sub eax, ebx
  lea xsi, bUnpacked
  add xsi, xax                                          ;xsi -> 1st digit to display
  mov edx, dExponent
  cmp BYTE ptr [xsi - 1], "1"                           ;One digit more after rounding
  jne @F
  dec xsi
  inc edx
@@:
  movzx eax, BYTE ptr [xsi]
  inc xsi
  PutChar $SubReg(eax, sizeof(CHR))
  PutChar "."
  mov ecx, ebx
  test ecx, ecx
  jz @F
  CopyDigits
@@:
  PutChar "E"
  mov eax, "+"
  test edx, edx
  jns @F
  mov eax, "-"
  neg edx
@@:
  PutChar $SubReg(eax, sizeof(CHR))

  ;Note: the absolute value of the exponent could not exceed 4951
  mov ecx, edx
  if TARGET_BITNESS eq 64
    lea rbx, TwoDecDigitTableA
  endif
  Unpack4Digits 0
  movzx eax, bUnpacked[0]
  movzx edx, bUnpacked[1]
  mov [xdi], $SubReg(eax, sizeof(CHR))
  mov [xdi + sizeof(CHR)], $SubReg(edx, sizeof(CHR))
  movzx eax, bUnpacked[2]
  movzx edx, bUnpacked[3]
  mov [xdi + 2*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  mov [xdi + 3*sizeof(CHR)], $SubReg(edx, sizeof(CHR))
  add xdi, 4*sizeof(CHR)

@@Done:
  m2z CHR ptr [xdi]                                     ;Set ZTC
  mov eax, f_OK
  ret

@@Error:
  fxam
  fstsw wStatusWord                                     ;Retrieve exception flags from FPU

  xor eax, eax
  fwait
  .ifBitSet wStatusWord, mask fC0
    BitSet eax, BIT00
  .endif
  .ifBitSet wStatusWord, mask fC2
    BitSet eax, BIT01
  .endif
  .ifBitSet wStatusWord, mask fC3
    BitSet eax, BIT02
  .endif

  mov xcx, pBuffer
  .if eax == 0
    FillString [xcx], <Error>
    mov eax, f_ERROR
  .elseif eax == 1
    FillString [xcx], <NAN>
    mov eax, f_NAN
  .elseif eax == 2
    FillString [xcx], <Failed>
    mov eax, f_ERROR
  .elseif eax == 3
    .ifBitSet wStatusWord, mask fC1
      FillString [xcx], <-Inf>
      mov eax, f_INFN
    .else
      FillString [xcx], <+Inf>
      mov eax, f_INFP
    .endif
  .elseif eax == 4
    FillString [xcx], <Null>
    mov eax, f_ERROR
  .elseif eax == 5
    FillString [xcx], <Empty>
    mov eax, f_ERROR
  .elseif eax == 6
    FillString [xcx], <Denor>
    mov eax, f_DENOR
  .endif
  fclex                                                 ;Clear FPU exception flags
  ret
ProcName endp
