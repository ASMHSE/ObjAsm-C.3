; ==================================================================================================
; Title:      ComGetErrStrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, August 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - ObjMemWin.cop is used instead of ObjMemUefi.cop.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ComGetErrStrW>

; --------------------------------------------------------------------------------------------------
; Procedure:  ComGetErrStrW
; Purpose:    Return a description WIDE string from a COM error code.
; Arguments:  Arg1: COM error code.
; Return:     eax -> Error string.

% include &ObjMemPath&Common\\ComGetErrStr_TX.inc

end
