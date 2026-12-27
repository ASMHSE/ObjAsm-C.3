; ==================================================================================================
; Title:      BStrFillChr.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020
;               - Initial release.
;             Version C.1.3, December 2026
;               - Replaced by BStrFillChr_SCL, BStrFillChr_SSE2 and BStrFillChr_AVX.
;                 ObjMem.inc selects one of them for the base name BStrFillChr.
;               - Only the symbol BStrFillChr is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrFillChr_SCL proto :PTR, :DWORD, :WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrFillChr
; Purpose:    Fill a preallocated BSTR with a character.
; Arguments:  Arg1: -> BSTR.
;             Arg2: Character count.
;             Arg3: WIDE character.
; Return:     Nothing.
; Note:       The procedure sets the length of the BSTR and after dCount chars a ZTC.

OPTION PROC:NONE

.code
align 16
BStrFillChr proc pBStr:PTR, dCount:DWORD, wChar:WORD
  jmp BStrFillChr_SCL
BStrFillChr endp

OPTION PROC:DEFAULT

end
