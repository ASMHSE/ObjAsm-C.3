; ==================================================================================================
; Title:      StrFillChr_TXP.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020.
;               - Initial release.
;               - Character, bitness and platform independent code.
;             Version C.1.3, December 2026
;               - Common code of all variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX).
;               - The ZTC is written first. The fill procedure of the same instruction set has the
;                 same arguments, so it is reached with a jump and returns to the caller.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $MemFill textequ @CatStr(<MemFillW>, %SIMD_SUFFIX)
else
  $MemFill textequ @CatStr(<MemFillB>, %SIMD_SUFFIX)
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrA_SCL / _SSE2 / _AVX, StrFillChrW_SCL / _SSE2 / _AVX
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character count.
;             Arg3: Character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER, dCount:DWORD, cChar:CHR
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String
  mov eax, [esp + 8]                                    ;eax = dCount
else
  mov eax, edx                                          ;rax = dCount, zero extended
endif
  mov CHR ptr [xcx + xax*sizeof(CHR)], 0                ;Set ZTC
  jmp $MemFill                                          ;Same arguments
ProcName endp

OPTION PROC:DEFAULT
