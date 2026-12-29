; ==================================================================================================
; Title:      StrECatChar_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2). The called procedures use the same instruction
;                 set or, if they have no AVX2 variant, AVX.
; ==================================================================================================


$StrEnd textequ @CatStr(<StrEnd>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatCharA / StrECatCharW
; Purpose:    Append a character to a string and return the address of the ending zero.
;             StrECatCharA does not perform any length checking. The destination buffer must have
;             enough room for at least StrLengthA(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination string buffer.
;             Arg2: -> character.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
ProcName proc pBuffer:POINTER, cChar:CHR
  invoke $StrEnd, pBuffer
  movzx ecx, cChar
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  mov DCHR ptr [xax], ecx                               ;Writes cChar and ZTC
else
  mov DCHR ptr [xax], cx                                ;Writes cChar and ZTC
endif
  add xax, sizeof(CHR)
  ret
ProcName endp
