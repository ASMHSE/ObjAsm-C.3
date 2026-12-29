; ==================================================================================================
; Title:      BStrLeft_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrLeft_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure: BStrLeft
; Purpose:   Extract the left n characters of the source BSTR.
; Arguments: Arg1: -> Destination BSTR buffer.
;            Arg2: -> Source BSTR.
; Return:    eax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\BStrLeft_X.inc

end
