; ==================================================================================================
; Title:      IsLeapYear_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - One multiplication instead of a division, no stack frame.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  IsLeapYear
; Purpose:    Check if a given year is a leap year (Gregorian calendar only).
; Arguments:  Arg1: Year, e.g. 2023
; Return:     eax = TRUE if the year is a leap year, otherwise FALSE
; Link:       https://en.wikipedia.org/wiki/Gregorian_calendar#:~:text=The%20rule%20for%20leap%20years%20is
; Note:       A year will be a leap year if it is divisible by 4 but not by 100. If a year is
;             divisible by 4 and by 100, it is not a leap year unless it is also divisible by 400.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
IsLeapYear proc dYear:DWORD
  ?mov ecx, [esp + 4]                                   ;ecx = Year
  imul eax, ecx, 0C28F5C29h                             ;Inverse of 25 modulo 2^32
  cmp eax, 0A3D70A4h                                    ;Carry if the year is divisible by 25
  sbb eax, eax
  and eax, 12
  or eax, 3                                             ;Divisible by 25: must be divisible by 16,
  and eax, ecx                                          ;  otherwise by 4
  setz al                                               ;Set TRUE/FALSE
  ret @ArgSize
IsLeapYear endp

OPTION PROC:DEFAULT
