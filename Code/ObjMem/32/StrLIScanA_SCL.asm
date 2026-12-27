; ==================================================================================================
; Title:      StrLIScanA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLIScanA_SCL>
SIMD_SUFFIX textequ <_SCL>
SCAN_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLIScanA_SCL
; Purpose:    Scan from the beginning of a string for a character without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     eax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrIScan_SCL_TX.inc

end
