; ==================================================================================================
; Title:      StrSizeA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.3.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.2.0, May 2026
;               - ~30% faster than C.1.0 on typical workloads.
;             Version C.3.0, December 2026
;               - Real SSE2 code (16 byte aligned blocks).
;             Version C.3.1, December 2026
;               - New code in Common\StrEnd_SIMD_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrSizeA_SSE2>
SIMD_SUFFIX textequ <_SSE2>
$Result textequ <RESULT_SIZE>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSizeA_SSE2
; Purpose:    Determine the size of a ANSI string including the ZTC.
; Arguments:  Arg1: -> ANSI string.
; Return:     eax = String size in BYTEs including the zero terminating character.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
