; ==================================================================================================
; Title:      StrInsertA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrInsertA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrInsertA_SCL
; Purpose:    Insert a string into another string.
; Arguments:  Arg1: -> Destination string. The buffer must have enough room for both strings.
;             Arg2: -> String to insert. It must not overlap the destination buffer.
;             Arg3: Zero based character index. If it is beyond the end, the string is appended.
; Return:     eax = New string length in characters.

% include &ObjMemPath&Common\StrInsert_TX.inc

end
