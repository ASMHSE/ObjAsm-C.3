; ==================================================================================================
; Title:      StrA2BStr_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrA2BStr_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2BStr_SSE2
; Purpose:    Convert a ANSI string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

% include &ObjMemPath&Common\StrA2BStr_X.inc

end
