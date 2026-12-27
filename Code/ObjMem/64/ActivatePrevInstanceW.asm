; ==================================================================================================
; Title:      ActivatePrevInstanceW.asm
; Author:     G. Friedrich / J. Trudgen
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\ActivatePrevInstance_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ActivatePrevInstanceW>

; --------------------------------------------------------------------------------------------------
; Procedure:  ActivatePrevInstanceW
; Purpose:    Activate a previously existing instance of an application.
; Arguments:  Arg1: -> WIDE application name.
;             Arg2: -> WIDE class name.
; Return:     rax = TRUE if activated, otherwise FALSE.

% include &ObjMemPath&Common\ActivatePrevInstance_TX.inc

end
