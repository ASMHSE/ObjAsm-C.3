; ==================================================================================================
; Title:      MStrNew_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$MStrNewFromMem textequ @CatStr(<MStrNewFromMem>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNew
; Purpose:    Create a new dynamic MStr and copy the content from a source MStr.
; Arguments:  Arg1: Minimal payload size.
;             Arg2: -> Source MStr.
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       The free payload space is at least MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond
;             the requested size (see MemBlockAlloc_X).

.code
align ALIGN_CODE
ProcName proc dMinSize:DWORD, pSrcMStrPayload:PSTRING
  ?mov edx, pSrcMStrPayload
  invoke $MStrNewFromMem, dMinSize, xdx, [xdx - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
  ret
ProcName endp
