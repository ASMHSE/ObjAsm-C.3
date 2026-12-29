; ==================================================================================================
; Title:      reg2bin_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. It replaces reg2binA_32/64.inc and reg2binW_32/64.inc.
;               - Bitness neutral code.
;               - 4 characters are read from a table in one step.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  byte2bin, word2bin, dword2bin, qword2bin, ANSI and WIDE
; Purpose:    Convert a BYTE, WORD, DWORD or QWORD to its binary string representation.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Value.
; Return:     Nothing.

%externdef BinCharTable&TARGET_STR_AFFIX:CHR

;Write 8 characters of the BYTE Index, counted from the lowest one
Write8BinChars macro Index:req
  ??Pos = 8*sizeof(CHR)*(sizeof(VALUE_TYPE) - 1 - Index)
  if TARGET_BITNESS eq 32
    movzx eax, BYTE ptr [esp + 8 + Index]
  else
    movzx eax, BYTE ptr [rsp + 16 + Index]
  endif
  mov edx, eax
  and eax, 0Fh
  shr edx, 4
  if TARGET_BITNESS eq 32
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      mov eax, DWORD ptr BinCharTableA[4*eax]
      mov edx, DWORD ptr BinCharTableA[4*edx]
      mov [ecx + ??Pos + 4], eax
      mov [ecx + ??Pos], edx
    else
      push DWORD ptr BinCharTableW[8*eax]
      mov eax, DWORD ptr BinCharTableW[8*eax + 4]
      mov [ecx + ??Pos + 12], eax
      mov eax, DWORD ptr BinCharTableW[8*edx]
      mov edx, DWORD ptr BinCharTableW[8*edx + 4]
      mov [ecx + ??Pos], eax
      mov [ecx + ??Pos + 4], edx
      pop DWORD ptr [ecx + ??Pos + 8]
    endif
  else
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      mov eax, DWORD ptr [r8 + 4*rax]
      mov edx, DWORD ptr [r8 + 4*rdx]
      mov [rcx + ??Pos + 4], eax
      mov [rcx + ??Pos], edx
    else
      mov rax, QWORD ptr [r8 + 8*rax]
      mov rdx, QWORD ptr [r8 + 8*rdx]
      mov [rcx + ??Pos + 8], rax
      mov [rcx + ??Pos], rdx
    endif
  endif
endm

if TARGET_BITNESS eq 32
  @ArgSize equ 4 + (sizeof(VALUE_TYPE) + 3)/4*4         ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pBuffer:POINTER, Value:VALUE_TYPE
  if TARGET_BITNESS eq 32
    mov ecx, [esp + 4]                                  ;ecx -> Buffer
  else
    mov [rsp + 16], rdx                                 ;Value, the BYTEs are read from here
    %lea r8, BinCharTable&TARGET_STR_AFFIX
  endif
  ??Idx = 0
  repeat sizeof(VALUE_TYPE)
    Write8BinChars ??Idx
    ??Idx = ??Idx + 1
  endm
  m2z CHR ptr [xcx + 8*sizeof(CHR)*sizeof(VALUE_TYPE)]  ;Set ZTC
  ret @ArgSize
ProcName endp

OPTION PROC:DEFAULT
