; ==================================================================================================
; Title:      StrMoveW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrMove_WX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrMoveW_SCL, StrMoveW_SSE2 and StrMoveW_AVX.
;                 ObjMem.inc selects one of them for StrMoveW.
;               - Only the symbol StrMoveW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrMoveW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrMoveW
; Purpose:    Move part of a WIDE string. The ending zero charactrer is not appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Character count.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
StrMoveW proc p1:PTR, p2:PTR, p3:DWORD
  jmp StrMoveW_SCL
StrMoveW endp

OPTION PROC:DEFAULT

end
