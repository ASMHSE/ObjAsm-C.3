; ==================================================================================================
; Title:      GetFileLinesW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <GetFileLinesW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileLinesW_SSE2
; Purpose:    Return an array of line ending offsets of an WIDE text file.
; Arguments:  Arg1: File HANDLE.
; Return:     eax = Number of lines.
;             rcx -> Mem block containing an array of DWORD offsets in BYTEs.
;                    The user must dispose it using MemFree.
;
; Notes:     - Lines must be terminated with the WIDE char sequence 13, 10 (CRLF).
;            - The last line may not terminate with a CRLF.

% include &ObjMemPath&Common\GetFileLines_TX.inc

end
