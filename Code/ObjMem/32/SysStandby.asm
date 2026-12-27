; ==================================================================================================
; Title:      SysStandby.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\SysStandby_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  SysStandby
; Purpose:    Set the system in standby modus.
; Arguments:  None.
; Return:     Nothing.

% include &ObjMemPath&Common\SysStandby_X.inc

end
