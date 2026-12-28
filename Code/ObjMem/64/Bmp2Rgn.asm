; ==================================================================================================
; Title:      Bmp2Rgn.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\Bmp2Rgn_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  Bmp2Rgn
; Purpose:    Create a GDI region based on a device dependant or independent bitmap (DDB or DIB).
;             This region is defined by the non transparent area delimited by the transparent color.
; Arguments:  Arg1: Bitmap HANDLE.
;             Arg2: RGB transparent color.
; Return:     rax = Region HANDLE or zero if failed.

% include &ObjMemPath&Common\Bmp2Rgn_X.inc

end
