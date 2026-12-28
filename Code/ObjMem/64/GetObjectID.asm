; ==================================================================================================
; Title:      GetObjectID.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\GetObjectID_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  GetObjectID
; Purpose:    Retrieve the type ID of an object instance.
; Arguments:  Arg1: -> Object instance.
; Return:     eax = Object class ID.

% include &ObjMemPath&Common\GetObjectID_X.inc

end
