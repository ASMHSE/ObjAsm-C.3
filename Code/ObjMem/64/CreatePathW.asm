; ==================================================================================================
; Title:      CreatePathW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\CreatePath_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <CreatePathW>

; --------------------------------------------------------------------------------------------------
; Procedure:  CreatePathW
; Purpose:    Create a path on the destination drive.
; Arguments:  Arg1: -> WIDE path string.
; Return:     Nothing.

% include &ObjMemPath&Common\CreatePath_TX.inc

end
