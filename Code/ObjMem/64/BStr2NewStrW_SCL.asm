; ==================================================================================================
; Title:      BStr2NewStrW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStr2NewStrW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStr2NewStrW_SCL
; Purpose:    Create a new STRINGW with the content of a BSTR.
; Arguments:  Arg1: BSTR.
; Return:     rax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

% include &ObjMemPath&Common\BStr2NewStrW_X.inc

end
