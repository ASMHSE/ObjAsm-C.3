; ==================================================================================================
; Title:      HnsecsMacros_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Macros of HnsecsToDate and HnsecsToDateTime.
;               - Bitness neutral code.
; ==================================================================================================


;Destroyed by the macros: eax, ecx, edx and $Year
if TARGET_BITNESS eq 32
  $Year textequ <ebx>
else
  $Year textequ <r8d>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      DaysToDate
; Purpose:    Calculate the date of the Gregorian calendar.
; Arguments:  eax = Days since January 1, 1601.
; Return:     $Year = year, eax = month, ecx = day.
; Link:       https://onlinelibrary.wiley.com/doi/10.1002/spe.3172 (Neri, Schneider)

DaysToDate macro
  lea ecx, [4*eax + 4*584694 + 3]                       ;Days since March 1, 0000
  mov eax, 15051803                                     ;2^41/146097 + 1
  mul ecx
  shr edx, 9                                            ;edx = century
  mov $Year, edx
  imul eax, edx, 146097                                 ;4*Days in a century
  sub ecx, eax
  or ecx, 3
  mov eax, 2939745                                      ;2^32/1461 + 1
  mul ecx                                               ;edx = year of the century
  imul $Year, $Year, 100
  add $Year, edx
  mov ecx, 1531969483                                   ;2^52/2939745 + 1
  mul ecx
  shr edx, 22                                           ;edx = days since March 1
  imul eax, edx, 2141
  add eax, 197913
  movzx ecx, ax
  shr eax, 16                                           ;eax = month [3..14]
  imul ecx, ecx, 31345                                  ;2^26/2141 + 1
  shr ecx, 26
  inc ecx                                               ;ecx = day
  cmp edx, 306
  sbb edx, edx
  inc edx                                               ;edx = 1: January or February
  add $Year, edx
  neg edx
  and edx, 12
  sub eax, edx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      MillisToTime
; Purpose:    Split milliseconds and store them into a DTL_TIME.
; Arguments:  eax = Milliseconds of the day.
;             Arg1: Pointer register of the DTL_TIME.

MillisToTime macro TimeReg:req
  mov ecx, eax
  mov edx, 68719477                                     ;2^36/1000 + 1
  mul edx
  shr edx, 4                                            ;edx = seconds of the day
  imul eax, edx, 1000
  sub ecx, eax
  mov [TimeReg].DTL_TIME.wMilli, cx
  imul eax, edx, 37283                                  ;2^27/3600 + 1
  shr eax, 27
  mov [TimeReg].DTL_TIME.wHour, ax
  imul eax, eax, 3600
  sub edx, eax                                          ;edx = seconds of the hour
  imul eax, edx, 2185                                   ;2^17/60 + 1
  shr eax, 17
  mov [TimeReg].DTL_TIME.wMinute, ax
  imul eax, eax, 60
  sub edx, eax
  mov [TimeReg].DTL_TIME.wSecond, dx
endm
