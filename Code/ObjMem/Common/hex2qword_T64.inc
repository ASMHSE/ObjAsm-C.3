; ==================================================================================================
; Title:      hex2qword_T64.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character neutral code, 64 bit.
;               - All characters are converted at the same time (SSE2).
; ==================================================================================================


.const
align 16
  h2r_0     db 16 dup("0")
  h2r_9     db 16 dup(9)
  h2r_20    db 16 dup(20h)
  h2r_a     db 16 dup("a")
  h2r_5     db 16 dup(5)
  h2r_10    db 16 dup(10)
  h2r_FF    dw 8 dup(0FFh)

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2qwordA / hex2qwordW
; Purpose:    Load a string hexadecimal representation of a QWORD.
; Arguments:  Arg1: -> Hexadecimal string with 16 characters.
; Return:     rax = QWORD.
; Note:       Characters that are not hexadecimal digits count as 0.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pHex:POINTER
  movdqu xmm0, xmmword ptr [rcx]
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  movdqu xmm1, xmmword ptr [rcx + 16]
  packuswb xmm0, xmm1
endif
  movdqa xmm1, xmm0
  psubb xmm0, xmmword ptr h2r_0                         ;0..9
  por xmm1, xmmword ptr h2r_20
  psubb xmm1, xmmword ptr h2r_a                         ;0..5
  movdqa xmm2, xmmword ptr h2r_9
  pminub xmm2, xmm0
  pcmpeqb xmm2, xmm0                                    ;0FFh = "0".."9"
  movdqa xmm3, xmmword ptr h2r_5
  pminub xmm3, xmm1
  pcmpeqb xmm3, xmm1                                    ;0FFh = "a".."f", "A".."F"
  paddb xmm1, xmmword ptr h2r_10
  pand xmm0, xmm2
  pand xmm1, xmm3
  por xmm0, xmm1                                        ;1 digit per BYTE, 0 = invalid character
  ;2 digits => 1 BYTE
  movdqa xmm1, xmm0
  psllw xmm0, 4
  psrlw xmm1, 8
  por xmm0, xmm1
  pand xmm0, xmmword ptr h2r_FF
  packuswb xmm0, xmm0
  movq rax, xmm0
  bswap rax
  ret
ProcName endp

OPTION PROC:DEFAULT
