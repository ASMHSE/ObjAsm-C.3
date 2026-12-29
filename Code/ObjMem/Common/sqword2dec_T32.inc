; ==================================================================================================
; Title:      sqword2dec_T32.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, May 2022
;               - Initial release.
; Links       https://publik.tuwien.ac.at/files/publik_287602.pdf
;             https://calc.penjee.com/  128 hex calculator
;             https://de.wikipedia.org/wiki/Integer_(Datentyp)
;             Version C.1.1, December 2026
;               - The sign is written here, uqword2dec converts the absolute value.
;               - Only the characters of the number and the ZTC are written into the buffer.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  sqword2decA / sqword2decW
; Purpose:    Convert a signed QWORD to its decimal string representation.
; Arguments:  Arg1: -> Destination string buffer.
;             Arg2: SQWORD value.
; Return:     eax = Number of BYTEs copied to the destination buffer, including the ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pBuffer:POINTER, sqValue:SQWORD
  mov edx, [esp + 12]                                   ;edx = high DWORD
  test edx, edx
  jns uqword2dec                                        ;Same arguments
  mov eax, [esp + 8]
  mov ecx, [esp + 4]
  neg eax
  adc edx, 0
  neg edx                                               ;edx::eax = absolute value
  mov CHR ptr [ecx], '-'
  add ecx, sizeof(CHR)
  push edx
  push eax
  push ecx
  call uqword2dec
  add eax, sizeof(CHR)
  ret 12
ProcName endp

OPTION PROC:DEFAULT
