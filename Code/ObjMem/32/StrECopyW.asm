; ==================================================================================================
; Title:      StrECopyW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrECopyW_SCL, StrECopyW_SSE2 and StrECopyW_AVX. ObjMem.inc selects
;                 one of them for the base name StrECopyW.
;               - Only the symbol StrECopyW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrECopyW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECopyW
; Purpose:    Copy a WIDE string to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECopyW proc pDstStr:PTR, pSrcStr:PTR
  jmp StrECopyW_SCL
StrECopyW endp

OPTION PROC:DEFAULT

end
