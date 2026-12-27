; ==================================================================================================
; Title:      ParseW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Simple translation of ParseA. Needs optimizations.
;             Version C.1.1, December 2026
;               - Code moved to Common\Parse_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ParseW>

; --------------------------------------------------------------------------------------------------
; Procedure:  ParseW
; Purpose:    Extract a blank (space or tab) separated substring from a source string.
; Arguments:  Arg1: -> Destination buffer. Must be large enough to hold the WIDE substring.
;             Arg2: -> Source WIDE string.
;             Arg3: Zero based index of the requested WIDE substring.
; Return:     eax = 1: success.
;                   2: insufficient number of components.
;                   3: non matching quotation marks.
;                   4: empty quote.

% include &ObjMemPath&Common\Parse_TX.inc

end
