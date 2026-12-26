; ==================================================================================================
; Title:      StrCScanW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - The string is only measured up to dMaxCount. The code is now in the file
;                 StrCScan_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCScanW>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanW
; Purpose:    Scan from the beginning of a string for a character with length limitation.
; Arguments:  Arg1: -> Source string.
;             Arg2: Maximal character count.
;             Arg3: Character to search for.
; Return:     eax -> Character address or NULL if not found.

% include &ObjMemPath&Common\StrCScan_TX.inc

end
