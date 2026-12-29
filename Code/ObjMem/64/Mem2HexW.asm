; ==================================================================================================
; Title:      Mem2HexW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\Mem2Hex_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by Mem2HexW_SCL, Mem2HexW_SSE2 and Mem2HexW_AVX2.
;                 ObjMem.inc selects one of them for the base name Mem2HexW.
;               - Only the symbol Mem2HexW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

Mem2HexW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexW
; Purpose:    Convert the memory content into a hex WIDE string representation.
; Arguments:  Arg1: -> WIDE character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
Mem2HexW proc p1:PTR, p2:PTR, p3:DWORD
  jmp Mem2HexW_SCL
Mem2HexW endp

OPTION PROC:DEFAULT

end
