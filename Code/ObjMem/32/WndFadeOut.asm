; ==================================================================================================
; Title:      WndFadeOut.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\WndFadeOut_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  WndFadeOut
; Purpose:    Fade out a window when WS_EX_LAYERED is set.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Transparency start value.
;             Arg3: Transparency end value.
;             Arg4: Transparency decrement value.
;             Arg5: Delay between steps.
; Return:     Nothing.

% include &ObjMemPath&Common\WndFadeOut_X.inc

end
