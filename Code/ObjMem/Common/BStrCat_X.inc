; ==================================================================================================
; Title:      BStrCat_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

.code
align ALIGN_CODE
BStrCat proc pDstBStr:POINTER, pSrcBStr:POINTER
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]              ;eax = destination size in BYTEs
  mov edx, DWORD ptr [xdx - sizeof(DWORD)]              ;edx = source size in BYTEs
  add DWORD ptr [xcx - sizeof(DWORD)], edx              ;Set the new size
  add xcx, xax                                          ;xcx -> ZTC of the destination
  lea eax, [xdx + sizeof(CHRW)]                         ;Include the ZTC
  invoke MemClone, xcx, pSrcBStr, eax
  ret
BStrCat endp
