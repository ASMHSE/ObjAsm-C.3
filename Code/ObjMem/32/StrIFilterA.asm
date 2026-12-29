; ==================================================================================================
; Title:      StrIFilterA.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Different characters that are not letters no longer match.
;             Version C.1.2, December 2026
;               - Code moved to Common\StrIFilter_TX.inc.
;             Version C.1.3, December 2026
;               - New code in the Common file.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrIFilterA>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIFilterA
; Purpose:    Perform a case insensitive string match test using wildcards (* and ?).
; Arguments:  Arg1: -> Source ANSI string.
;             Arg2: -> Filter ANSI string.
; Return:     eax = TRUE if strings match, otherwise FALSE.

% include &ObjMemPath&Common\StrIFilter_TX.inc

end
