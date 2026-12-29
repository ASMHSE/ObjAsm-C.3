; ==================================================================================================
; Title:      MStrMidW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrMidW_SCL, MStrMidW_SSE2 and MStrMidW_AVX.
;                 ObjMem.inc selects one of them for MStrMidW.
;               - Only the symbol MStrMidW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrMidW_SCL proto :PTR, :SDWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrMidW
; Purpose:    Extract a subMStr from an MStr.
; Arguments:  Arg1: -> Source MStr.
;             Arg2: From position (0 = first char). If negative, the counting starts from the end
;                   (-1 = last char).
;             Arg3: Character count. Use MSTR_ALL to get the rest of the MStr.
; Return:     xax -> New dynamic MemBlock.bPayload or NULL if failed.
;             If the range is outside the source, an empty MStr is returned.

OPTION PROC:NONE

.code
align 16
MStrMidW proc p1:PTR, p2:SDWORD, p3:DWORD
  jmp MStrMidW_SCL
MStrMidW endp

OPTION PROC:DEFAULT

end
