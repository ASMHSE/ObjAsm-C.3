; ==================================================================================================
; Title:      StrLeftA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrLeft_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrLeftA_SCL, StrLeftA_SSE2 and StrLeftA_AVX2.
;                 ObjMem.inc selects one of them for StrLeftA.
;               - Only the symbol StrLeftA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrLeftA_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLeftA
; Purpose:    Extract the left n characters of the source ANSI string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of copied characters, not including the ZTC.

OPTION PROC:NONE

.code
align 16
StrLeftA proc p1:PTR, p2:PTR, p3:DWORD
  jmp StrLeftA_SCL
StrLeftA endp

OPTION PROC:DEFAULT

end
