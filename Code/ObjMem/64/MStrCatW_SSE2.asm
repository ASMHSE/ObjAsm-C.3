; ==================================================================================================
; Title:      MStrCatW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MStrCatW_SSE2>
SIMD_SUFFIX textequ <_SSE2>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatW_SSE2
; Purpose:    Concatenate 2 MStr's.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source MStr. It can be the same as the destination MStr.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       If the destination MStr is writable and has enough capacity, the operation is done
;             in place.
;             If the destination MStr is dynamic and writable but has not the capacity to hold
;             the concatenated string, it is replaced by a new MemBlock (all flags are kept) and
;             the old one is freed. The old pointer becomes invalid.
;             Otherwise (not writable, or writable but not dynamic and too short), a new dynamic
;             MStr with the necessary capacity is allocated. The destination is left unchanged.
;             Always continue with the returned pointer: p = MStrCat(p, x).

% include &ObjMemPath&Common\MStrCat_TX.inc

end
