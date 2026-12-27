; ==================================================================================================
; Title:      WndFadeIn.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\WndFadeIn_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  WndFadeIn
; Purpose:    Fade in a window when WS_EX_LAYERED is set.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Transparency start value.
;             Arg3: Transparency end value.
;             Arg4: Transparency increment value.
;             Arg5: Delay between steps.
; Return:     Nothing.

% include &ObjMemPath&Common\WndFadeIn_X.inc

end
