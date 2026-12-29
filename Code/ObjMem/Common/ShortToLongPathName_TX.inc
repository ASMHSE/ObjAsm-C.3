; ==================================================================================================
; Title:      ShortToLongPathName_TX.inc
; Author:     G. Friedrich / J. Trudgen
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - ANSI and WIDE code. It replaces ShortToLongPathName_AX.inc.
;               - GetLongPathName is used. Before, long paths could overflow the buffers.
; ==================================================================================================




; --------------------------------------------------------------------------------------------------
; Procedure:  ShortToLongPathNameA / ShortToLongPathNameW
; Purpose:    Allocate a new string containing the long path of a short path string.
; Arguments:  Arg1: -> Short path string.
; Return:     xax -> Long path string or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi pShortPathName:POINTER
if TARGET_BITNESS eq 64
  mov pShortPathName, rcx
endif
  ;Without the characters "~" and "\", there is nothing to replace
  invoke StrLScan, pShortPathName, "~"
  test xax, xax
  jz @@Copy
  invoke StrLScan, pShortPathName, "\"
  test xax, xax
  jz @@Copy
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  invoke GetLongPathNameA, pShortPathName, NULL, 0
else
  invoke GetLongPathNameW, pShortPathName, NULL, 0
endif
  test eax, eax
  jz @@Exit                                             ;Path not found, return NULL
  mov ebx, eax                                          ;Characters including the ZTC
  invoke StrAlloc, ebx
  mov xdi, xax
  test xax, xax
  jz @@Exit
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  invoke GetLongPathNameA, pShortPathName, xdi, ebx
else
  invoke GetLongPathNameW, pShortPathName, xdi, ebx
endif
  test eax, eax
  jz @@Release
  cmp eax, ebx
  jae @@Release                                         ;Changed in the meantime
  mov xax, xdi
@@Exit:
  ret
@@Copy:
  invoke StrNew, pShortPathName
  ret
@@Release:
  invoke StrDispose, xdi
  xor eax, eax
  ret
ProcName endp
