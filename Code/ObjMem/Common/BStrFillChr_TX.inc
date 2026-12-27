; ==================================================================================================
; Title:      BStrFillChr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020.
;               - Initial release.
;               - Character and bitness neutral code.
;             Version C.1.3, December 2026
;               - Common code of all variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX).
;               - The length and the ZTC are written first. The fill procedure of the same
;                 instruction set has the same arguments, so it is reached with a jump and returns
;                 to the caller.
; ==================================================================================================


$MemFill textequ @CatStr(<MemFillW>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrFillChr_SCL / _SSE2 / _AVX
; Purpose:    Fill a preallocated BSTR with a character.
; Arguments:  Arg1: -> BSTR.
;             Arg2: Character count.
;             Arg3: WIDE character.
; Return:     Nothing.
; Note:       The procedure sets the length of the BSTR and after dCount chars a ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pBStr:POINTER, dCount:DWORD, wChar:CHRW
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> BSTR
  mov eax, [esp + 8]                                    ;eax = dCount
else
  mov eax, edx                                          ;rax = dCount, zero extended
endif
  add eax, eax                                          ;eax = number of BYTEs
  mov DWORD ptr [xcx - sizeof(DWORD)], eax              ;Set BSTR length in BYTEs
  mov CHRW ptr [xcx + xax], 0                           ;Set ZTC
  jmp $MemFill                                          ;Same arguments
ProcName endp

OPTION PROC:DEFAULT
