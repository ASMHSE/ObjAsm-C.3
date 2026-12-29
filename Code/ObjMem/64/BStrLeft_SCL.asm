; ==================================================================================================
; Title:      BStrLeft_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrLeft_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLeft_SCL
; Purpose:    Extract the left n characters of the source BSTR.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Number of characters to extract.
; Return:     rax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\BStrLeft_X.inc

end
