; ==================================================================================================
; Title:      StrW2BStr.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrW2BStr_SCL, StrW2BStr_SSE2 and StrW2BStr_AVX.
;                 ObjMem.inc selects one of them for StrW2BStr.
;               - Only the symbol StrW2BStr is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrW2BStr_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2BStr
; Purpose:    Convert a WIDE string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

OPTION PROC:NONE

.code
align 16
StrW2BStr proc p1:PTR, p2:PTR
  jmp StrW2BStr_SCL
StrW2BStr endp

OPTION PROC:DEFAULT

end
