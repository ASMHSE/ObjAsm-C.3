; ==================================================================================================
; Title:      CenterForm.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, November 2026
;               - A window larger than the screen returned a huge value (unsigned shift of a
;                 negative difference), placing the window at 32767. Now 0 is returned.
;             Version C.1.2, December 2026
;               - Code moved to Common\CenterForm_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  CenterForm
; Purpose:    Calculate the starting coordinate of a window based on the screen and the window size.
; Arguments:  Arg1: Window size in pixel.
;             Arg2: Screen size in pixel.
; Return:     eax = Starting point in pixel, 0 if the window is larger than the screen.

% include &ObjMemPath&Common\CenterForm_X.inc

end
