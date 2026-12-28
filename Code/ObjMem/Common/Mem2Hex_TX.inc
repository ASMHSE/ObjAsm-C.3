; ==================================================================================================
; Title:      Mem2Hex_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


%externdef HexCharTable&TARGET_STR_AFFIX:CHR

if TARGET_BITNESS eq 32
  $HexTable textequ @CatStr(<offset HexCharTable>, %TARGET_STR_AFFIX)
else
  $HexTable textequ <r10>
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $DChr textequ <eax>
else
  $DChr textequ <ax>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexA / Mem2HexW
; Purpose:    Convert the memory content into a hex string representation.
; Arguments:  Arg1: -> character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc uses xbx pBuffer:POINTER, pMem:POINTER, dCount:DWORD
  ?mov ecx, pBuffer
  ?mov edx, pMem
  ?mov ebx, dCount
  ??mov ebx, r8d
if TARGET_BITNESS eq 64
  %mov r10, offset HexCharTable&TARGET_STR_AFFIX
endif
  .while ebx != 0
    movzx eax, BYTE ptr [xdx]
    mov $DChr, DCHR ptr [$HexTable + sizeof(DCHR)*xax]
    mov DCHR ptr [xcx], $DChr
    add xcx, sizeof(DCHR)
    inc xdx
    dec ebx
  .endw
  m2z CHR ptr [xcx]                                     ;Set ZTC
  ret
ProcName endp
