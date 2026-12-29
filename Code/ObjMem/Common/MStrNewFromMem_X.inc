; ==================================================================================================
; Title:      MStrNewFromMem_X.inc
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


$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromMem
; Purpose:    Create a new dynamic MStr and copy the content pointed to by pMem to the payload.
; Arguments:  Arg1: Minimal payload size.
;             Arg2: -> Source memory or NULL (payload is not initialized, but dUsed = Arg3).
;             Arg3: Source memory size. In case of a regular string, include the ZTC in the count.
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       The free payload space is at least MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond
;             the requested size (see MemBlockAlloc_X).

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi dMinSize:DWORD, pMem:POINTER, dMemSize:DWORD
if TARGET_BITNESS eq 32
  mov ecx, dMinSize
  mov esi, pMem
  mov ebx, dMemSize
else
  mov rsi, rdx
  mov ebx, r8d
endif
  cmp ecx, ebx
  cmovb ecx, ebx                                        ;ecx = Max(ecx, ebx), unsigned
  invoke MemBlockAlloc, ecx                             ;xax -> Payload
  test xax, xax
  jz @@Exit
  mov [xax - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, ebx
  .if xsi != NULL
    mov xdi, xax
    invoke $MemClone, xax, xsi, ebx
    mov xax, xdi
  .endif
@@Exit:
  ret
ProcName endp
