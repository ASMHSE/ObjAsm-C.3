; ==================================================================================================
; Title:      StrA2NewBStr_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrLengthA textequ @CatStr(<StrLengthA>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewBStr
; Purpose:    Create a new BSTR with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     xax = BSTR. When no longer needed, it must be freed using BStrDispose or
;             SysFreeString.

.code
align ALIGN_CODE
ProcName proc uses xbx pStringA:POINTER
  local bstr:BSTR

  invoke $StrLengthA, pStringA
  .if eax != 0
    mov ebx, eax
    mov bstr, $invoke(BStrAlloc, eax)
    inc ebx                                             ;Include the ZTC
    invoke MultiByteToWideChar, CP_ACP, 0, pStringA, ebx, xax, ebx
    mov xax, bstr
    lea edx, [sizeof(CHRW)*ebx - sizeof(CHRW)]          ;Convert to BYTE count, without the ZTC
    mov [xax - sizeof DWORD], edx                       ;Store the BYTE count
  .endif
  ret
ProcName endp
