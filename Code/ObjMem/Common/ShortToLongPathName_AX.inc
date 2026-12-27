; ==================================================================================================
; Title:      ShortToLongPathName_AX.inc
; Author:     G. Friedrich / J. Trudgen
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  ShortToLongPathNameA
; Purpose:    Allocate a new ANSI string containing the long path of a short path string.
; Arguments:  Arg1: -> Short path ANSI string.
; Return:     xax -> Long path ANSI string or NULL if failed.

.code
align ALIGN_CODE
ShortToLongPathNameA proc uses xdi xsi pShortPathNameA:POINTER
  local Buffer[MAX_PATH]:CHRA
  local Result[MAX_PATH]:CHRA
  local FFD:WIN32_FIND_DATA

  invoke StrLScanA, pShortPathNameA, "~"
  test xax, xax
  jz @@0
  invoke StrLScanA, pShortPathNameA, "\"
  test xax, xax
  jnz @@1
@@0:
  invoke StrNewA, pShortPathNameA
  jmp @@Exit
@@1:
  mov xsi, xax
  sub xax, pShortPathNameA
  inc xsi
  invoke StrCCopyA, addr Result, pShortPathNameA, eax
  invoke StrEndA, pShortPathNameA
  mov xdi, xax
@@2:
  invoke StrLScanA, xsi, "\"
  mov xsi, xax
  invoke StrCatCharA, addr Result, "\"
  test xsi, xsi
  jnz @@3
  mov xax, xdi
  jmp @@4
@@3:
  mov xax, xsi
@@4:
  sub xax, pShortPathNameA
  invoke StrCCopyA, addr Buffer, pShortPathNameA, eax
  invoke FindFirstFile, addr Buffer, addr FFD
  cmp xax, INVALID_HANDLE_VALUE
  je @@Fail                                             ;Path component not found
  invoke FindClose, xax
  invoke StrCatA, addr Result, addr FFD.cFileName
  test xsi, xsi
  jz @@5
  inc xsi
  cmp xsi, xdi
  jne @@2
  invoke StrCatCharA, addr Result, "\"
@@5:
  invoke StrNewA, addr Result
@@Exit:
  ret
@@Fail:
  xor eax, eax                                          ;Return NULL
  ret
ShortToLongPathNameA endp
