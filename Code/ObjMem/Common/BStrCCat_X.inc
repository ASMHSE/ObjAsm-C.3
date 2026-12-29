; ==================================================================================================
; Title:      BStrCCat_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCCat
; Purpose:    Concatenate 2 BSTRs with length limitation.
;             The destination string buffer should have at least enough room for the maximum number
;             of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc uses xbx pDstBStr:POINTER, pSrcBStr:POINTER, dMaxChars:DWORD
  ?mov ecx, pDstBStr
  ?mov eax, dMaxChars
  ??mov eax, r8d
  shl eax, 1                                            ;eax = dMaxChars in BYTEs
  mov ebx, DWORD ptr [xcx - sizeof(DWORD)]              ;ebx = current size in BYTEs
  .if ebx < eax                                         ;Check max char count
    sub eax, ebx                                        ;eax = free BYTEs
    add xbx, xcx                                        ;xbx -> ZTC of the destination
    ?mov edx, pSrcBStr
    cmp eax, DWORD ptr [xdx - sizeof(DWORD)]
    cmova eax, DWORD ptr [xdx - sizeof(DWORD)]          ;eax = BYTEs to append
    add DWORD ptr [xcx - sizeof(DWORD)], eax            ;Set the new size
    mov CHRW ptr [xbx + xax], 0                         ;Set ZTC
    invoke $MemClone, xbx, xdx, eax
  .endif
  ret
ProcName endp
