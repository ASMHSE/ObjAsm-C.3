; ==================================================================================================
; Title:      BStrComp_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - Common code of all variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - Bug corrected: BSTRs with embedded zeros were compared only up to the first one.
;                 Now MemComp compares all characters.
; ==================================================================================================


$MemComp textequ @CatStr(<MemComp>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrComp_SCL / BStrComp_SSE2 / BStrComp_AVX2
; Purpose:    Compare 2 BSTRs.
; Arguments:  Arg1: First BSTR.
;             Arg2: Second BSTR.
; Return:     eax = 0 if both BSTRs are identical, otherwise non zero.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc bstr1:POINTER, bstr2:POINTER
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]
  mov edx, [esp + 8]
endif
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]              ;Length in BYTEs without ZTC
  cmp eax, DWORD ptr [xdx - sizeof(DWORD)]
  jne @@Different
if TARGET_BITNESS eq 32
  push eax
  push edx
  push ecx
  call $MemComp
  ret 8
else
  mov r8d, eax
  jmp $MemComp                                          ;It returns to the caller
endif

@@Different:
  mov eax, 1
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
