; ==================================================================================================
; Title:      ActivatePrevInstanceA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\ActivatePrevInstance_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ActivatePrevInstanceA>

; --------------------------------------------------------------------------------------------------
; Procedure:  ActivatePrevInstanceA
; Purpose:    Activate a previously existing instance of an application.
; Arguments:  Arg1: -> ANSI application name.
;             Arg2: -> ANSI class name.
; Return:     eax = TRUE if activated, otherwise FALSE.

% include &ObjMemPath&Common\ActivatePrevInstance_TX.inc

end
