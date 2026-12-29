; ==================================================================================================
; Title:      CreatePath_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - Paths longer than MAX_PATH no longer overwrite the stack.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  CreatePathA / CreatePathW
; Purpose:    Create a path on the destination drive.
; Arguments:  Arg1: -> Path string.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc uses xbx xsi pPathName:POINTER
  local FFD:WIN32_FIND_DATA
  local pBuffer:POINTER

  invoke StrSize, pPathName
  add eax, 8*sizeof(CHR)                                ;Room for the search pattern
  MemAlloc xax
  test xax, xax
  jz @@Done
  mov pBuffer, xax
  mov xbx, xax
  invoke StrECopy, xbx, pPathName
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  FillStringW [xax], <\\*.*>
else
  FillStringA [xax], <\\*.*>
endif
  invoke FindFirstFile, xbx, addr FFD
  cmp xax, INVALID_HANDLE_VALUE
  je @@0
  invoke FindClose, xax                                 ;Directory just exists!
  jmp @@Exit
@@0:
  mov xbx, pPathName
  invoke StrLScan, xbx, "\"
  test xax, xax
  jz @@Exit
  add xax, sizeof(CHR)
  mov xsi, xax
@@1:
  invoke StrLScan, xsi, "\"
  mov xsi, xax
  test xax, xax
  je @@2
  sub xax, xbx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1                                            ;Number of characters
endif
  invoke StrCCopy, pBuffer, xbx, eax
  jmp @@3
@@2:
  invoke StrCopy, pBuffer, xbx
@@3:
  invoke CreateDirectory, pBuffer, NULL
  test xsi, xsi
  jz @@Exit
  add xsi, sizeof(CHR)
  jmp @@1
@@Exit:
  MemFree pBuffer
@@Done:
  ret
ProcName endp
