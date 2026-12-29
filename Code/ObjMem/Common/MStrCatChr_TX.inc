; ==================================================================================================
; Title:      MStrCatChr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;               - Bitness neutral code.
;               - String type neutral code (ProcName is set by the including module).
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
;               - Writable destination with enough capacity: the character is appended directly.
; ==================================================================================================


$MStrCat textequ @CatStr(<MStrCat>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatChr
; Purpose:    Concatenate a char to a MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: Character.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat.

.code
align ALIGN_CODE
ProcName proc pDstMStrPayload:PSTRING, Char:CHR
  local $MStr(MStrChar, 2)                              ;Local (temporary) MStr: Char + ZTC

  ?mov ecx, pDstMStrPayload
if TARGET_BITNESS eq 32
  movzx $SubReg(edx, 2*sizeof(CHR)), Char               ;Load the ZTC at the same time
else
  movzx $SubReg(edx, 2*sizeof(CHR)), $SubReg(edx, sizeof(CHR))
endif
  .ifBitSet [xcx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags, MBF_WRITABLE
    mov eax, [xcx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
    cmp eax, sizeof(CHR)
    jae @F
    mov eax, sizeof(CHR)                                ;Uninitialized payload => empty string
@@:
    add eax, sizeof(CHR)                                ;eax = required payload size
    .if eax <= [xcx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dSize
      mov [xcx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, eax
      mov DCHR ptr [xcx + xax - 2*sizeof(CHR)], $SubReg(xdx, 2*sizeof(CHR))   ;Char + ZTC
      mov xax, xcx
      ret
    .endif
  .endif
  mov MStrChar.MemBlockHeader.wOffset, 0
  mov MStrChar.MemBlockHeader.wFlags, 0                 ;Read only, static
  mov MStrChar.MemBlockHeader.dSize, 2*sizeof(CHR)
  mov MStrChar.MemBlockHeader.dUsed, 2*sizeof(CHR)
  mov DCHR ptr MStrChar.MemBlock.bPayload[0], $SubReg(xdx, 2*sizeof(CHR))   ;Store the Payload
  invoke $MStrCat, xcx, addr MStrChar.MemBlock.bPayload ;Append the local MStr
  ret
ProcName endp
