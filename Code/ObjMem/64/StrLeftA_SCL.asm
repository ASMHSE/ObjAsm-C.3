; ==================================================================================================
; Title:      StrLeftA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLeftA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLeftA_SCL
; Purpose:    Extract the left n characters of the source ANSI string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\StrLeft_TX.inc

end
