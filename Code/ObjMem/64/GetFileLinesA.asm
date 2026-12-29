; ==================================================================================================
; Title:      GetFileLinesA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2020
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by GetFileLinesA_SCL, GetFileLinesA_SSE2 and GetFileLinesA_AVX2.
;                 ObjMem.inc selects one of them for the base name GetFileLinesA.
;               - Only the symbol GetFileLinesA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

GetFileLinesA_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileLinesA
; Purpose:    Return an array of line ending offsets of an ANSI text file.
; Arguments:  Arg1: File HANDLE.
; Return:     eax = Number of lines.
;             rcx -> Mem block containing an array of DWORD offsets.
;                    The user must dispose it using MemFree.
;
; Notes:     - Lines must be terminated with the ANSI char sequence 13, 10 (CRLF).
;            - The last line may not terminate with a CRLF.

OPTION PROC:NONE

.code
align 16
GetFileLinesA proc p1:PTR
  jmp GetFileLinesA_SCL
GetFileLinesA endp

OPTION PROC:DEFAULT

end
