; ==================================================================================================
; Title:      MemBlockClone_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, January 2023
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, November 2026
;               - No parameter access after a call, dUsed taken from the source.
;               - Split from MemBlock.inc.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MemBlockClone
; Purpose:    Clone a MemBlock.
; Arguments:  Arg1: -> MemBlock.bPayload
; Return:     xax -> Cloned MemBlock.bPayload or NULL if failed.
; Note:       MemBlockHeader.wFlags are set to MBF_DYNAMIC or MBF_WRITABLE.

.code
align ALIGN_CODE
ProcName proc uses xbx xsi pMemBlockPayload:POINTER
  _ProcName_ textequ <%ProcName>

  ?mov xcx, pMemBlockPayload                            ;xcx -> source bPayload
  lea xbx, [xcx - MEMBLOCK_HEADER_SIZE]                 ;xbx -> source MemBlockHeader
  invoke MemBlockAlloc, [xbx].MemBlockHeader.dSize      ;xax -> new bPayload or NULL
  test xax, xax
  jz @@Exit                                             ;Propagate NULL on failure
  mov xsi, xax                                          ;xsi -> new payload
  invoke $MemClone, xsi, addr [xbx + MEMBLOCK_HEADER_SIZE], [xbx].MemBlockHeader.dUsed
  mov ecx, [xbx].MemBlockHeader.dUsed
  mov [xsi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, ecx  ;Same usage as the source
  mov xax, xsi                                          ;xax -> new payload (flags set by Alloc)
@@Exit:
  ret
ProcName endp
