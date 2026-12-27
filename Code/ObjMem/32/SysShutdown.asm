; ==================================================================================================
; Title:      SysShutdown.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Based on E. Harris' code (http://donkey.visualassembler.com/).
;             Version C.1.1, December 2026
;               - Code moved to Common\SysShutdown_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  SysShutdown
; Purpose:    Shut down the system.
; Arguments:  Arg1: Shutdown type.
;             Arg2: Shutdown reason (see System Shutdown Reason Codes).
; Return:     Nothing.

% include &ObjMemPath&Common\SysShutdown_X.inc

end
