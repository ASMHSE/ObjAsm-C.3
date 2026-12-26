; ==================================================================================================
; Title:      StrCopyW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCopyW_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyW_SCL
; Purpose:    Copy a WIDE string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

% include &ObjMemPath&Common\StrCopy_SCL_TX.inc

end
