; ==================================================================================================
; Title:      BStrCNew.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCNew_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCNew_SCL, BStrCNew_SSE2 and BStrCNew_AVX.
;                 ObjMem.inc selects one of them for BStrCNew.
;               - Only the symbol BStrCNew is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrCNew_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCNew
; Purpose:    Allocate a new copy of the source BSTR with length limitation.
;             If the pointer to the source string is NULL or points to an empty string, BStrCNew
;             returns NULL and doesn't allocate any heap space. Otherwise, StrCNew makes a duplicate
;             of the source string. The maximal size of the new string is limited to the second
;             parameter.
; Arguments:  Arg1: -> Source BSTR.
;             Arg2: Maximal character count.
; Return:     eax -> New BSTR copy.

OPTION PROC:NONE

.code
align 16
BStrCNew proc p1:PTR, p2:DWORD
  jmp BStrCNew_SCL
BStrCNew endp

OPTION PROC:DEFAULT

end
