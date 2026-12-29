; ==================================================================================================
; Title:      BStrCat_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrCat_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat_SCL
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

% include &ObjMemPath&Common\BStrCat_X.inc

end
