; ==================================================================================================
; Title:      DrawTransparentBitmap.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\DrawTransparentBitmap_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawTransparentBitmap
; Purpose:    Draw a bitmap with transparency on a device context.
; Arguments:  Arg1: DC HANDLE.
;             Arg2: Bitmap HANDLE to draw.
;             Arg3; X start position on DC.
;             Arg4: Y start position on DC.
;             Arg5: RGB transparent color. Use TBM_FIRSTPIXEL to indicate that the pixel in the
;                   upper left corner contains the transparent color.
; Return:     Nothing.
; Notes:      Original source by Microsoft.
;             "HOWTO: Drawing Transparent Bitmaps (Q79212)"
;             (http://support.microsoft.com/default.aspx?scid=kb;EN-US;q79212)
;             Transcribed by Ernest Murphy.

% include &ObjMemPath&Common\DrawTransparentBitmap_X.inc

end
