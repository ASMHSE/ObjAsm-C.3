; ==================================================================================================
; Title:      Mem2HexW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <Mem2HexW_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexW_AVX2
; Purpose:    Convert the memory content into a hex WIDE string representation.
; Arguments:  Arg1: -> WIDE character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

% include &ObjMemPath&Common\Mem2Hex_TX.inc

end
