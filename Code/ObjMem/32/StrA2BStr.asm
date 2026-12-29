; ==================================================================================================
; Title:      StrA2BStr.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrA2BStr_SCL, StrA2BStr_SSE2 and StrA2BStr_AVX.
;                 ObjMem.inc selects one of them for StrA2BStr.
;               - Only the symbol StrA2BStr is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrA2BStr_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2BStr
; Purpose:    Convert a ANSI string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

OPTION PROC:NONE

.code
align 16
StrA2BStr proc p1:PTR, p2:PTR
  jmp StrA2BStr_SCL
StrA2BStr endp

OPTION PROC:DEFAULT

end
