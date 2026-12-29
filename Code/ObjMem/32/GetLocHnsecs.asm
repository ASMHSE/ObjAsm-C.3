; ==================================================================================================
; Title:      GetLocHnsecs.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

% include &IncPath&ObjAsm\DateTime.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  GetLocHnsecs
; Purpose:    Return the current local date and time in hnsecs, in the FILETIME format.
; Arguments:  Arg1: -> DTL_HNSECS.
; Return:     Nothing.

% include &ObjMemPath&Common\GetLocHnsecs_X.inc

end
