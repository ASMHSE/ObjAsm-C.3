; ==================================================================================================
; Title:      MemBlockClone_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MemBlockClone_SSE2>
SIMD_SUFFIX textequ <_SSE2>
% include &MacPath&MemBlock.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MemBlockClone_SSE2
; Purpose:    Clone a MemBlock.
; Arguments:  Arg1: -> MemBlock.bPayload
; Return:     eax -> Cloned MemBlock.bPayload or NULL if failed.
; Note:       MemBlockHeader.wFlags are set to MBF_DYNAMIC or MBF_WRITABLE.

% include &ObjMemPath&Common\MemBlockClone_X.inc

end
