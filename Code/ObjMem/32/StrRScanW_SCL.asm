; ==================================================================================================
; Title:      StrRScanW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrRScanW_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRScanW_SCL
; Purpose:    Scan from the end of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     eax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrRScan_SCL_TX.inc

end
