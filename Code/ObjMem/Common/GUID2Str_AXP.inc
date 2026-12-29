; ==================================================================================================
; Title:      GUID2Str_AXP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;               - Bitness and platform independent code.
;             Version C.1.1, December 2026
;               - Each BYTE is converted directly at its final position, without calls.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GUID2StrA
; Purpose:    Convert a GUID to an ANSI string.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;                   It must hold at least 36 characters plus a ZTC (= 37 BYTEs).
;             Arg2: -> GUID.
; Return:     Nothing.

externdef HexCharTableA:CHRA

;Write the 2 hexadecimal characters of a BYTE of the GUID
WriteHexByte macro ByteIndex:req, CharPos:req
  if TARGET_BITNESS eq 32
    movzx eax, BYTE ptr [edx + ByteIndex]
    mov eax, DWORD ptr HexCharTableA[sizeof(DCHRA)*eax]
    mov DCHRA ptr [ecx + sizeof(CHRA)*CharPos], ax
  else
    movzx eax, BYTE ptr [rdx + ByteIndex]
    mov eax, DWORD ptr [r8 + sizeof(DCHRA)*rax]
    mov DCHRA ptr [rcx + sizeof(CHRA)*CharPos], ax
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
GUID2StrA proc pBuffer:POINTER, pGUID:POINTER
  if TARGET_BITNESS eq 32
    mov ecx, [esp + 4]                                  ;ecx -> Buffer
    mov edx, [esp + 8]                                  ;edx -> GUID
  else
    lea r8, HexCharTableA                               ;rcx -> Buffer, rdx -> GUID
  endif
  WriteHexByte 3, 0
  WriteHexByte 2, 2
  WriteHexByte 1, 4
  WriteHexByte 0, 6
  mov CHRA ptr [xcx + sizeof(CHRA)*8], "-"
  WriteHexByte 5, 9
  WriteHexByte 4, 11
  mov CHRA ptr [xcx + sizeof(CHRA)*13], "-"
  WriteHexByte 7, 14
  WriteHexByte 6, 16
  mov CHRA ptr [xcx + sizeof(CHRA)*18], "-"
  WriteHexByte 8, 19
  WriteHexByte 9, 21
  mov CHRA ptr [xcx + sizeof(CHRA)*23], "-"
  WriteHexByte 10, 24
  WriteHexByte 11, 26
  WriteHexByte 12, 28
  WriteHexByte 13, 30
  WriteHexByte 14, 32
  WriteHexByte 15, 34
  m2z CHRA ptr [xcx + sizeof(CHRA)*36]                  ;Set ZTC
  ret @ArgSize
GUID2StrA endp

OPTION PROC:DEFAULT
