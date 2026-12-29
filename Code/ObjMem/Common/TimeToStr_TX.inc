; ==================================================================================================
; Title:      TimeToStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Digits taken from a table instead of using WriteF.
;               - TF_HHMMSS_PD returned one character too much. Corrected.
;               - AM/PM: midnight and noon are shown as 12, no longer as 00.
;             Version C.1.2, December 2026
;               - TF_HHMMSS_PD: 24 hours or more are an error.
; ==================================================================================================


% include &MacPath&ConstDiv.inc
% include &MacPath&StringF.inc
% include &ObjMemPath&Common\DigitMacros_TX.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  TimeToStrA / TimeToStrW
; Purpose:    Convert a DTL_TIME to a formated string representation.
; Arguments:  Arg1: -> Destination Buffer
;             Arg2: Format flags
;             Arg3: -> DTL_TIME
; Return:     eax = Number of bytes copied, including the ZTC.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDest:PSTRING, dFormat:DWORD, pHMST:PDTL_TIME
  local dHours:DWORD, dPeriod:DWORD, cLocaleBuffer[4]:CHR

  mov xdi, pDest
  mov xsi, pHMST
  ;Sanity check for this calendar
  cmp [xsi].DTL_TIME.wMinute, 60
  jae @@Error
  cmp [xsi].DTL_TIME.wSecond, 60
  jae @@Error
  cmp [xsi].DTL_TIME.wMilli, 1000
  jae @@Error

  GetSeparator dFormat, TF_TIMESEP_OFFSET, LOCALE_STIME
  mov ebx, eax                                          ;ebx = separator

  movzx eax, [xsi].DTL_TIME.wHour
  movzx ecx, BYTE ptr dFormat
  .if ecx == TF_DDHHMMSS || ecx == TF_DDHHMMSSFFF
    cDivMod 24
    mov dHours, edx
    .if eax > 99
      invoke udword2dec, xdi, eax
      lea xdi, [xdi + xax - sizeof(CHR)]
    .else
      Write2Digits xax
    .endif
    WriteSeparator ebx
    mov eax, dHours
  .elseif ecx == TF_HHMMSS_PD
    cmp eax, 24
    jae @@Error
    cDivMod 12
    mov dPeriod, eax
    mov eax, edx
    .if eax == 0
      mov eax, 12                                       ;Midnight and noon are 12:00 AM and 12:00 PM
    .endif
  .endif

  ;All other formats
  cmp eax, 24
  jae @@Error
  Write2Digits xax
  WriteSeparator ebx
  movzx eax, [xsi].DTL_TIME.wMinute
  Write2Digits xax
  WriteSeparator ebx
  movzx eax, [xsi].DTL_TIME.wSecond
  Write2Digits xax

  movzx ecx, BYTE ptr dFormat
  .if ecx == TF_HHMMSSFFF || ecx == TF_DDHHMMSSFFF
    GetSeparator dFormat, TF_MSECSEP_OFFSET, LOCALE_SDECIMAL
    WriteSeparator eax
    movzx eax, [xsi].DTL_TIME.wMilli
    imul edx, eax, 656                                  ;2^16/100 + 1
    shr edx, 16                                         ;edx = hundreds
    imul ecx, edx, 100
    add edx, "0"
    sub eax, ecx
    mov [xdi], $SubReg(edx, sizeof(CHR))
    add xdi, sizeof(CHR)
    Write2Digits xax
  .elseif ecx == TF_HHMMSS_PD
    .if dPeriod == 0
      FillString [xdi], < AM>
    .else
      FillString [xdi], < PM>
    .endif
    add xdi, 3*sizeof(CHR)
  .endif

  m2z CHR ptr [xdi]                                     ;Set ZTC
  mov xax, xdi
  sub xax, pDest
  add eax, sizeof(CHR)
  ret

@@Error:
  mov xdi, pDest
  FillString [xdi], <?>
  mov eax, ??StrSize
  ret
ProcName endp
