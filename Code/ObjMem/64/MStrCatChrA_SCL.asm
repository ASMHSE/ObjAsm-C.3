; ==================================================================================================
; Title:      MStrCatChrA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MStrCatChrA_SCL>
SIMD_SUFFIX textequ <_SCL>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatChrA_SCL
; Purpose:    Concatenate a char to a MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: Character.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat.

% include &ObjMemPath&Common\MStrCatChr_TX.inc

end
