; ==================================================================================================
; Title:      StrW2StrA_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2StrA_SCL
; Purpose:    Convert a WIDE string into an ANSI string. The high BYTE of each character is removed,
;             no code page is used.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of characters, including the ZTC, or
;             0 if a character is greater than 0FFh. In this case the destination contains the
;             characters in front of it and a ZTC.
; Note:       The buffers may overlap if the destination doesn't start above the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align ALIGN_CODE
StrW2StrA_SCL proc pDstStrA:POINTER, pSrcStrW:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrA
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrW
  ??mov r9, rcx                                         ;r9 -> DstStrA
align ALIGN_CODE
@@Chars:
  movzx eax, WORD ptr [xdx]
  test ah, ah
  jnz @@Invalid                                         ;Character > 0FFh
  mov BYTE ptr [xcx], al
  add xdx, sizeof(CHRW)
  inc xcx
  test eax, eax
  jnz @@Chars
  mov xax, xcx
if TARGET_BITNESS eq 32
  sub eax, [esp + 4]                                    ;eax = number of characters
  ret 8
else
  sub rax, r9                                           ;rax = number of characters
  ret
endif

@@Invalid:
  mov BYTE ptr [xcx], 0                                 ;Set ZTC
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
StrW2StrA_SCL endp

OPTION PROC:DEFAULT
