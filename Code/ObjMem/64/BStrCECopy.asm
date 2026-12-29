; ==================================================================================================
; Title:      BStrCECopy.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCECopy_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCECopy_SCL, BStrCECopy_SSE2 and BStrCECopy_AVX.
;                 ObjMem.inc selects one of them for BStrCECopy.
;               - Only the symbol BStrCECopy is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrCECopy_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCECopy
; Purpose:    Copy the source BSTR with length limitation and return the address of the ZTC.
;             The destination buffer should hold the maximum number of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     rax -> ZTC.

OPTION PROC:NONE

.code
align 16
BStrCECopy proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrCECopy_SCL
BStrCECopy endp

OPTION PROC:DEFAULT

end
