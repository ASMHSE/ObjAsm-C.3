; ==================================================================================================
; Title:      MemBlockClone_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MemBlockClone_SCL>
SIMD_SUFFIX textequ <_SCL>
% include &MacPath&MemBlock.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MemBlockClone_SCL
; Purpose:    Clone a MemBlock.
; Arguments:  Arg1: -> MemBlock.bPayload
; Return:     rax -> Cloned MemBlock.bPayload or NULL if failed.
; Note:       MemBlockHeader.wFlags are set to MBF_DYNAMIC or MBF_WRITABLE.

% include &ObjMemPath&Common\MemBlockClone_X.inc

end
