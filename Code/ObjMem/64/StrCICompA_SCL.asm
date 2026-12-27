; ==================================================================================================
; Title:      StrCICompA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCICompA_SCL>
COMP_LIMITED = TRUE
COMP_NOCASE = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCICompA_SCL
; Purpose:    Compare 2 ANSI strings without case sensitivity up to a maximal number of
;             characters.
; Arguments:  Arg1: -> ANSI string 1.
;             Arg2: -> ANSI string 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

% include &ObjMemPath&Common\StrComp_SCL_TX.inc

end
