; ==================================================================================================
; Title:      StrA2StrW_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - The direction flag is never changed.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2StrW_SCL
; Purpose:    Convert an ANSI string into a WIDE string. Each BYTE is zero extended to a WORD, no
;             code page is used.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of characters, excluding the ZTC.
; Note:       The buffers may overlap if the destination doesn't start below the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align ALIGN_CODE
StrA2StrW_SCL proc pDstStrW:POINTER, pSrcStrA:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrW
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrA
if TARGET_BITNESS eq 32
  invoke StrLengthA_SCL, edx
  mov ecx, [esp + 4]                                    ;ecx -> DstStrW
  mov edx, [esp + 8]                                    ;edx -> SrcStrA
else
  mov [rsp + 8], rcx                                    ;Save the arguments in the shadow space
  mov [rsp + 16], rdx
  sub rsp, 40                                           ;Shadow space and stack alignment
  mov rcx, rdx
  call StrLengthA_SCL
  add rsp, 40
  mov rcx, [rsp + 8]                                    ;rcx -> DstStrW
  mov rdx, [rsp + 16]                                   ;rdx -> SrcStrA
endif
if TARGET_BITNESS eq 32
  push eax
  push ebx
  align ALIGN_CODE
@@:
  movzx ebx, BYTE ptr [edx + eax]                       ;Backward, starting with the ZTC
  mov WORD ptr [ecx + 2*eax], bx
  sub eax, 1
  jnc @B
  pop ebx
  pop eax
  ret 8
else
  mov r8d, eax
  align ALIGN_CODE
@@:
  movzx r9d, BYTE ptr [rdx + r8]                        ;Backward, starting with the ZTC
  mov WORD ptr [rcx + 2*r8], r9w
  sub r8, 1
  jnc @B
  ret
endif
StrA2StrW_SCL endp

OPTION PROC:DEFAULT
