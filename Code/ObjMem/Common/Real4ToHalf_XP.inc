; ==================================================================================================
; Title:      Real4ToHalf_XP.inc
; Author:     AW @ http://masm32.com/board/index.php?topic=7406.0, G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, April 2020.
;               - Initial release.
;               - Bitness neutral version.
;             Version C.1.1, December 2026
;               - Numbers in the regular range need no jumps, no registers are saved.
;             Version C.1.2, December 2026
;               - Rounding of denormal numbers and of numbers above 65504 corrected.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  Real4ToHalf
; Purpose:    Convert a REAL4 to an HALF.
; Arguments:  Arg1: REAL4 value.
; Return:     ax = HALF.
; Note:       alternative code using VCVTPS2PH:
;                movss xmm0, r4Value
;                VCVTPS2PH xmm1, xmm0, 0
;                movd eax, xmm1

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
Real4ToHalf proc r4Value:REAL4
  if TARGET_BITNESS eq 32
    mov ecx, [esp + 4]                                  ;r4Value
  else
    movd ecx, xmm0                                      ;Win64 passes a REAL4 in xmm0
  endif
  mov edx, ecx
  and ecx, 7FFFFFFFh                                    ;ecx = absolute value
  shr edx, 16
  lea eax, [ecx - 38800000h]
  and edx, 8000h                                        ;edx = sign of the result
  cmp eax, 477FEFFFh - 38800000h                        ;Up to 65519.996 is rounded to 65504
  ja @@Special
  mov eax, ecx                                          ;Regular number
  shr eax, 13
  and eax, 1
  lea eax, [eax + ecx - 38000000h + 0FFFh]              ;New exponent, round half to even
  shr eax, 13
  or eax, edx
  ret @ArgSize

align ALIGN_CODE
@@Special:
  cmp ecx, 38800000h
  jb @@Small
  cmp ecx, 7F800001h                                    ;Carry if not NAN
  sbb eax, eax
  and eax, 7C00h - 7FFFh
  add eax, 7FFFh                                        ;7C00h = infinite, 7FFFh = NAN
  or eax, edx
  ret @ArgSize

@@Small:                                                ;Denormal number or zero
  mov eax, ecx
  shr ecx, 23
  and eax, 7FFFFFh
  sub ecx, 113
  or eax, 800000h
  neg ecx                                               ;ecx = shift count
  cmp ecx, 32
  jae @@Zero                                            ;Too small, flushes to zero
  mov edx, eax
  shr eax, cl
  shl eax, cl
  cmp eax, edx                                          ;Carry if bits are lost
  setb dl
  shr eax, cl
  movzx edx, dl
  or eax, edx                                           ;Remember the lost bits for the rounding
  if TARGET_BITNESS eq 32
    mov edx, [esp + 4]                                  ;r4Value
  else
    movd edx, xmm0
  endif
  shr edx, 16
  and edx, 8000h                                        ;edx = sign of the result
  mov ecx, eax
  shr ecx, 13
  and ecx, 1
  lea eax, [eax + ecx + 0FFFh]
  shr eax, 13
  or eax, edx
  ret @ArgSize
@@Zero:
  mov eax, edx
  ret @ArgSize
Real4ToHalf endp

OPTION PROC:DEFAULT
