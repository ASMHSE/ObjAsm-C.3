; ==================================================================================================
; Title:      StrMidA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrMidA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrMidA_SCL
; Purpose:    Extract a substring from an ANSI source string.
; Arguments:  Arg1: -> Destination ANSI character buffer.
;             Arg2: -> Source ANSI string.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg3: Character count.
; Return:     eax = Number of copied characters.

% include &ObjMemPath&Common\StrMid_TX.inc

end
