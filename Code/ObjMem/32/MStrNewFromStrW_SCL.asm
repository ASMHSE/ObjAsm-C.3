; ==================================================================================================
; Title:      MStrNewFromStrW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MStrNewFromStrW_SCL>
SIMD_SUFFIX textequ <_SCL>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromStrW_SCL
; Purpose:    Create a new dynamic MStr and copy a regular zero terminated string to the payload.
; Arguments:  Arg1: Minimal payload size in bytes.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (empty MStr).
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       dUsed includes the ZTC. The free payload space is at least
;             MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond the requested size.

% include &ObjMemPath&Common\MStrNewFromStr_TX.inc

end
