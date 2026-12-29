; ==================================================================================================
; Title:      StrRightW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrRightW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure: StrRightW
; Purpose:   Copy the right n characters from the source string into the destination buffer.
; Arguments: Arg1: -> Destination WIDE character buffer.
;            Arg2: -> Source WIDE string.
;            Arg3: Character count.
; Return:    Nothing.

% include &ObjMemPath&Common\StrRight_TX.inc

end
