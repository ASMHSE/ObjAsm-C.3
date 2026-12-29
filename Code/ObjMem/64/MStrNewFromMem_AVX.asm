; ==================================================================================================
; Title:      MStrNewFromMem_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <MStrNewFromMem_AVX>
SIMD_SUFFIX textequ <_AVX>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromMem_AVX
; Purpose:    Create a new dynamic MStr and copy the content pointed to by pMem to the payload.
; Arguments:  Arg1: Minimal payload size.
;             Arg2: -> Source memory or NULL (payload is not initialized, but dUsed = Arg3).
;             Arg3: Source memory size. In case of a regular string, include the ZTC in the count.
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       The free payload space is at least MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond
;             the requested size (see MemBlockAlloc_X).

% include &ObjMemPath&Common\MStrNewFromMem_X.inc

end
