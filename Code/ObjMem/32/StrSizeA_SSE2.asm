; ==================================================================================================
; Title:      StrSizeA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, May 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Uses Common\StrSize_SSE2_TX.inc like the 64 bit version.
;             Version C.1.2, December 2026
;               - New code in Common\StrEnd_SIMD_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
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
