; ==================================================================================================
; Title:      DateToStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Digits taken from a table instead of using WriteF.
; ==================================================================================================


% include &MacPath&StringF.inc
% include &ObjMemPath&Common\DigitMacros_TX.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  DateToStrA / DateToStrW
; Purpose:    Convert a DTL_DATE to a formated string representation.
; Arguments:  Arg1: -> Destination Buffer
;             Arg2: Format flags
;             Arg3: -> DTL_DATE
; Return:     eax = Number of bytes copied, including the ZTC.

if TARGET_BITNESS eq 32
  $YearReg  textequ <edx>
  $YearRegX textequ <edx>
else
  $YearReg  textequ <r8d>
  $YearRegX textequ <r8>
endif

;Write the parts of a date
WriteDay macro
  movzx eax, [xsi].DTL_DATE.wDay
  Write2Digits xax
endm

WriteMonth macro
  movzx eax, [xsi].DTL_DATE.wMonth
  Write2Digits xax
endm

;Get the century in eax and the year of the century in the register
SplitYear macro Reg:req
  movzx Reg, [xsi].DTL_DATE.wYear
  mov eax, Reg
  shr eax, 2
  imul eax, eax, 5243                                   ;2^17/25 + 1
  shr eax, 17
  imul ecx, eax, 100
  sub Reg, ecx
endm

WriteYear2 macro
  SplitYear $YearReg
  Write2Digits $YearRegX
endm

WriteYear4 macro
  local Done
  SplitYear $YearReg
  .if eax > 99
    movzx eax, [xsi].DTL_DATE.wYear
    invoke udword2dec, xdi, eax                         ;5 digits
    lea xdi, [xdi + xax - sizeof(CHR)]
    jmp Done
  .endif
  Write2Digits xax
  Write2Digits $YearRegX
Done:
endm

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDest:PSTRING, dFormat:DWORD, pDate:PDTL_DATE
  local cLocaleBuffer[4]:CHR

.const
D2S_JumpTable label POINTER
  POINTER offset @@DDMMYYYY
  POINTER offset @@DDMMYY
  POINTER offset @@YYYY
  POINTER offset @@YYYYMM
  POINTER offset @@YYYYMMDD
  POINTER offset @@YY
  POINTER offset @@YYMM
  POINTER offset @@YYMMDD
  POINTER offset @@MMDDYYYY
  POINTER offset @@MMDDYY
D2S_JumpTableEntries = ($ - D2S_JumpTable)/sizeof(POINTER)
D2S_DaysPerMonth BYTE 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31

.code
  mov xdi, pDest
  mov xsi, pDate
  movzx eax, [xsi].DTL_DATE.wCalID
  .if eax == CAL_DEFAULT || eax == CAL_GREGORIAN
    ;Sanity check for this calendar
    movzx eax, [xsi].DTL_DATE.wMonth
    lea ecx, [eax - 1]
    cmp ecx, 12
    jae @@Error
    lea xdx, D2S_DaysPerMonth
    movzx edx, BYTE ptr [xdx + xax]
    movzx ecx, [xsi].DTL_DATE.wDay
    dec ecx
    .if ecx >= edx                                      ;Zero, too large or February 29
      .if eax != 2 || ecx != 28
        jmp @@Error
      .endif
      movzx ecx, [xsi].DTL_DATE.wYear
      invoke IsLeapYear, ecx
      test eax, eax
      jz @@Error
    .endif

    GetSeparator dFormat, TF_DATESEP_OFFSET, LOCALE_SDATE
    mov ebx, eax                                        ;ebx = separator
    movzx eax, BYTE ptr dFormat
    cmp eax, D2S_JumpTableEntries
    jae @@Error
    lea xcx, D2S_JumpTable
    jmp POINTER ptr [xcx + sizeof(POINTER)*xax]

  align ALIGN_CODE
  @@DDMMYYYY:
    WriteDay
    WriteSeparator ebx
    WriteMonth
    WriteSeparator ebx
    jmp @@YYYY

  align ALIGN_CODE
  @@DDMMYY:
    WriteDay
    WriteSeparator ebx
    WriteMonth
    WriteSeparator ebx
    jmp @@YY

  align ALIGN_CODE
  @@YYYY:
    WriteYear4
    jmp @@Exit

  align ALIGN_CODE
  @@YYYYMM:
    WriteYear4
    WriteSeparator ebx
    WriteMonth
    jmp @@Exit

  align ALIGN_CODE
  @@YYYYMMDD:
    WriteYear4
    WriteSeparator ebx
    WriteMonth
    WriteSeparator ebx
    WriteDay
    jmp @@Exit

  align ALIGN_CODE
  @@YY:
    WriteYear2
    jmp @@Exit

  align ALIGN_CODE
  @@YYMM:
    WriteYear2
    WriteSeparator ebx
    WriteMonth
    jmp @@Exit

  align ALIGN_CODE
  @@YYMMDD:
    WriteYear2
    WriteSeparator ebx
    WriteMonth
    WriteSeparator ebx
    WriteDay
    jmp @@Exit

  align ALIGN_CODE
  @@MMDDYYYY:
    WriteMonth
    WriteSeparator ebx
    WriteDay
    WriteSeparator ebx
    jmp @@YYYY

  align ALIGN_CODE
  @@MMDDYY:
    WriteMonth
    WriteSeparator ebx
    WriteDay
    WriteSeparator ebx
    jmp @@YY

@@Exit:
    m2z CHR ptr [xdi]                                   ;Set ZTC
    mov xax, xdi
    sub xax, pDest
    add eax, sizeof(CHR)
  .else
@@Error:
    mov xdi, pDest
    FillString [xdi], <?>
    mov eax, ??StrSize
  .endif
  ret
ProcName endp
