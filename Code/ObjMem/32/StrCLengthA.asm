; ==================================================================================================
; Title:      StrCLengthA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCLengthA_SCL, StrCLengthA_SSE2 and StrCLengthA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCLengthA.
;               - Only the symbol StrCLengthA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCLengthA_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCLengthA
; Purpose:    Get the character count of a string with length limitation. Characters beyond
;             dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
; Return:     eax = Limited character count, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrCLengthA proc pString:PTR, dMaxChars:DWORD
  jmp StrCLengthA_SCL
StrCLengthA endp

OPTION PROC:DEFAULT

end
