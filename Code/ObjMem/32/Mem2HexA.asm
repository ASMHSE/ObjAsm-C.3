; ==================================================================================================
; Title:      Mem2HexA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\Mem2Hex_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <Mem2HexA>

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexA
; Purpose:    Convert the memory content into a hex ANSI string representation.
; Arguments:  Arg1: -> ANSI character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

% include &ObjMemPath&Common\Mem2Hex_TX.inc

end
