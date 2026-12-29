; ==================================================================================================
; Title:      BStrReplaceWithCopy_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrReplaceWithCopy_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrReplaceWithCopy_SCL
; Purpose:    Dispose a BSTR and replace it with a copy of another BSTR.
; Arguments:  Arg1: -> BSTR to be replaced.
;             Arg2: -> Replacing source BSTR.
; Return:     eax -> Replacing BSTR copy or NULL if failed.

% include &ObjMemPath&Common\BStrReplaceWithCopy_X.inc

end
