; ==================================================================================================
; Title:      BStrToSt0.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrToSt0
; Purpose:    Load a BSTR representation of a floating point number into the st(0) FPU register.
; Arguments:  Arg1: -> BSTR floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:       - NULL, an empty BSTR or a BSTR with embedded zeros is not a number.
;             - For the format of the number see StrToSt0W.

% include &ObjMemPath&Common\BStrToSt0_X.inc

end
