; ==================================================================================================
; Title:      StrCCompW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCCompW_SCL, StrCCompW_SSE2 and StrCCompW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCCompW.
;               - Only the symbol StrCCompW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCCompW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCompW
; Purpose:    Compare 2 WIDE strings with case sensitivity up to a maximal number of
;             characters.
; Arguments:  Arg1: -> WIDE string 1.
;             Arg2: -> WIDE string 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

OPTION PROC:NONE

.code
align 16
StrCCompW proc pString1:PTR, pString2:PTR, dMaxChars:DWORD
  jmp StrCCompW_SCL
StrCCompW endp

OPTION PROC:DEFAULT

end
