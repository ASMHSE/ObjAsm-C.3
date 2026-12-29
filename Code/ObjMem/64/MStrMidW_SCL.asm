; ==================================================================================================
; Title:      MStrMidW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MStrMidW_SCL>
SIMD_SUFFIX textequ <_SCL>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrMidW_SCL
; Purpose:    Extract a subMStr from an MStr.
; Arguments:  Arg1: -> Source MStr.
;             Arg2: From position (0 = first char). If negative, the counting starts from the end
;                   (-1 = last char).
;             Arg3: Character count. Use MSTR_ALL to get the rest of the MStr.
; Return:     xax -> New dynamic MemBlock.bPayload or NULL if failed.
;             If the range is outside the source, an empty MStr is returned.

% include &ObjMemPath&Common\MStrMid_TX.inc

end
