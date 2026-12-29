; ==================================================================================================
; Title:      StrLeftW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrLeft_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrLeftW_SCL, StrLeftW_SSE2 and StrLeftW_AVX2.
;                 ObjMem.inc selects one of them for StrLeftW.
;               - Only the symbol StrLeftW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrLeftW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLeftW
; Purpose:    Extract the left n characters of the source WIDE string.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of copied characters, not including the ZTC.

OPTION PROC:NONE

.code
align 16
StrLeftW proc p1:PTR, p2:PTR, p3:DWORD
  jmp StrLeftW_SCL
StrLeftW endp

OPTION PROC:DEFAULT

end
