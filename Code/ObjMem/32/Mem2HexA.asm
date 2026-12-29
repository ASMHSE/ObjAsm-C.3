; ==================================================================================================
; Title:      Mem2HexA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\Mem2Hex_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by Mem2HexA_SCL, Mem2HexA_SSE2 and Mem2HexA_AVX2.
;                 ObjMem.inc selects one of them for the base name Mem2HexA.
;               - Only the symbol Mem2HexA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

Mem2HexA_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexA
; Purpose:    Convert the memory content into a hex ANSI string representation.
; Arguments:  Arg1: -> ANSI character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
Mem2HexA proc p1:PTR, p2:PTR, p3:DWORD
  jmp Mem2HexA_SCL
Mem2HexA endp

OPTION PROC:DEFAULT

end
