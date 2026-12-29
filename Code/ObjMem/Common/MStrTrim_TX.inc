; ==================================================================================================
; Title:      MStrTrim_TX.inc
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
; ==================================================================================================


$MStrNewFromMem textequ @CatStr(<MStrNewFromMem>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrTrim
; Purpose:    Get the left & right trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New left & right trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

.code
align ALIGN_CODE
ProcName proc pSrcMStrPayload:PSTRING
  $$ChrReg textequ $SubReg(eax, sizeof(CHR))

if TARGET_BITNESS eq 32
  mov edx, pSrcMStrPayload
else
  mov rdx, rcx
endif
  mov ecx, [xdx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
  sub ecx, sizeof(CHR)                                  ;Exclude the ZTC
  .if CARRY?
    xor ecx, ecx
  .endif
  add xcx, xdx                                          ;xcx -> ZTC (end)
@@:                                                     ;Skip leading spaces/tabs
  cmp xdx, xcx
  jae @F
  mov $$ChrReg, [xdx]
  .if $$ChrReg == ' ' || $$ChrReg == TAB
    add xdx, sizeof(CHR)                                ;Move to next char
    jmp @B
  .endif
@@:                                                     ;Skip trailing spaces/tabs
  cmp xcx, xdx
  jbe @F
  mov $$ChrReg, [xcx - sizeof(CHR)]                     ;Previous char
  .if $$ChrReg == ' ' || $$ChrReg == TAB
    sub xcx, sizeof(CHR)
    jmp @B
  .endif
@@:
  sub xcx, xdx                                          ;ecx = trimmed byte count without ZTC
  mov eax, ecx
  add ecx, sizeof(CHR)                                  ;Minimal size with room for the ZTC
  invoke $MStrNewFromMem, ecx, xdx, eax
  MStrAddZTC
  ret
ProcName endp
