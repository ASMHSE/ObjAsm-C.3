; ==================================================================================================
; Title:      SetPrivilegeTokenW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\SetPrivilegeToken_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <SetPrivilegeTokenW>

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPrivilegeTokenW
; Purpose:    Enable privilege tokens.
; Arguments:  Arg1: Process handle.
;             Arg2: -> Privilege name (ANSI string).
;             Arg3: Enable = TRUE, disable = FALSE
; Return:     eax = Zero if failed.

% include &ObjMemPath&Common\SetPrivilegeToken_TX.inc

end
