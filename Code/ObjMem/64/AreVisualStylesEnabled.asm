; ==================================================================================================
; Title:      AreVisualStylesEnabled.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\AreVisualStylesEnabled_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  AreVisualStylesEnabled
; Purpose:    Determine if there is an activated theme for the running application
; Arguments:  None.
; Return:     rax = TRUE if the application is themed, otherwise FALSE.

% include &ObjMemPath&Common\AreVisualStylesEnabled_X.inc

end
