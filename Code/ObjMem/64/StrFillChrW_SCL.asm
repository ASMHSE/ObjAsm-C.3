; ==================================================================================================
; Title:      StrFillChrW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrFillChrW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrW_SCL
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> StringW.
;             Arg2: Character count.
;             Arg3: WIDE character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

% include &ObjMemPath&Common\StrFillChr_TXP.inc

end
