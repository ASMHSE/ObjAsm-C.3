; ==================================================================================================
; Title:      GUID2Str_WXP.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, August 2022
;               - Char shifting bug detected by HSE.
;             Version C.1.0, October 2017
;               - Initial release.
;               - Bitness and platform independent code.
;             Version C.1.2, December 2026
;               - Each BYTE is converted directly at its final position, without calls.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GUID2StrW
; Purpose:    Convert a GUID to a WIDE string.
; Arguments:  Arg1: -> Destination WIDE string Buffer.
;                   It must hold at least 36 characters plus a ZTC (= 74 BYTEs).
;             Arg2: -> GUID.
; Return:     Nothing.

externdef HexCharTableW:CHRW

;Write the 2 hexadecimal characters of a BYTE of the GUID
WriteHexByte macro ByteIndex:req, CharPos:req
  if TARGET_BITNESS eq 32
    movzx eax, BYTE ptr [edx + ByteIndex]
    mov eax, DWORD ptr HexCharTableW[sizeof(DCHRW)*eax]
    mov DCHRW ptr [ecx + sizeof(CHRW)*CharPos], eax
  else
    movzx eax, BYTE ptr [rdx + ByteIndex]
    mov eax, DWORD ptr [r8 + sizeof(DCHRW)*rax]
    mov DCHRW ptr [rcx + sizeof(CHRW)*CharPos], eax
  endif
endm

if TARGET_BITNESS eq 32
  @ArgSize equ 8                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
GUID2StrW proc pBuffer:POINTER, pGUID:POINTER
  if TARGET_BITNESS eq 32
    mov ecx, [esp + 4]                                  ;ecx -> Buffer
    mov edx, [esp + 8]                                  ;edx -> GUID
  else
    lea r8, HexCharTableW                               ;rcx -> Buffer, rdx -> GUID
  endif
  WriteHexByte 3, 0
  WriteHexByte 2, 2
  WriteHexByte 1, 4
  WriteHexByte 0, 6
  mov CHRW ptr [xcx + sizeof(CHRW)*8], "-"
  WriteHexByte 5, 9
  WriteHexByte 4, 11
  mov CHRW ptr [xcx + sizeof(CHRW)*13], "-"
  WriteHexByte 7, 14
  WriteHexByte 6, 16
  mov CHRW ptr [xcx + sizeof(CHRW)*18], "-"
  WriteHexByte 8, 19
  WriteHexByte 9, 21
  mov CHRW ptr [xcx + sizeof(CHRW)*23], "-"
  WriteHexByte 10, 24
  WriteHexByte 11, 26
  WriteHexByte 12, 28
  WriteHexByte 13, 30
  WriteHexByte 14, 32
  WriteHexByte 15, 34
  m2z CHRW ptr [xcx + sizeof(CHRW)*36]                  ;Set ZTC
  ret @ArgSize
GUID2StrW endp

OPTION PROC:DEFAULT
