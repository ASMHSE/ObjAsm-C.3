; ==================================================================================================
; Title:      Random32_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017.
;               - Initial release.
;               - Bitness neutral version.
;             Version C.1.1, December 2026
;               - Fixed division replaced by a multiplication. The sequence of numbers is the same.
; ==================================================================================================


externdef dRandomSeed:DWORD

.data
  dRandomSeed  DWORD  0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  Random32
; Purpose:    Generate a random 32-bit number in a given range [0..Limit-1].
;             Park Miller random number algorithm. Written by Jaymeson Trudgen (NaN) and optimized
;             by Rickey Bowers Jr. (bitRAKE).
; Arguments:  Arg1: Range limit (max. = 07FFFFFFFh).
; Return:     eax = random number in the range [0..Limit-1].

OPTION PROC:NONE

.code
align ALIGN_CODE
Random32 proc dRangeLimit:DWORD
  mov eax, dRandomSeed
  if TARGET_BITNESS eq 64
    mov r8d, ecx                                        ;r8d = Range limit
  endif
  test eax, eax
  jz @@GetSeed
@@Calc:
  mov ecx, eax                                          ;ecx = seed
  mov edx, 2202930014                                   ;2^48/127773
  mul edx                                               ;q = (seed + 1)*2202930014 >> 48
  add eax, 2202930014
  adc edx, 0
  shr edx, 16                                           ;edx = q = seed/127773
  imul eax, ecx, 16807
  add eax, edx
  shl edx, 31
  sub eax, edx                                          ;eax = 16807*seed - (2^31 - 1)*q
  mov dRandomSeed, eax                                  ;Save next seed
  xor edx, edx
  if TARGET_BITNESS eq 32
    div DWORD ptr [esp + 4]
    mov eax, edx
    ret 4
  else
    div r8d
    mov eax, edx
    ret
  endif

@@GetSeed:
  rdtsc
  shr eax, 2
  add eax, 1
  mov dRandomSeed, eax
  jmp @@Calc
Random32 endp

OPTION PROC:DEFAULT
