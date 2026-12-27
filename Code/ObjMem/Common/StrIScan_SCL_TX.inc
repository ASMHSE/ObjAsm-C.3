; ==================================================================================================
; Title:      StrIScan_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrLIScan (SCAN_LAST = FALSE) and StrRIScan (SCAN_LAST = TRUE).
;               - A single forward pass, no byte is read beyond the ZTC.
; ==================================================================================================

% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLIScanA_SCL / _SSE2 / _AVX2, StrLIScanW_SCL / _SSE2 / _AVX2
; Purpose:    Scan from the beginning of a string for a character without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRIScanA_SCL / _SSE2 / _AVX2, StrRIScanW_SCL / _SSE2 / _AVX2
; Purpose:    Scan from the end of a string for a character without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.


.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, cChar:CHR
if SCAN_LAST
  local xLast:POINTER
endif

if TARGET_BITNESS eq 32
  mov ebx, pString
  movzx eax, cChar
else
  mov rbx, rcx
  movzx eax, $ChrReg(edx)
endif
if SCAN_LAST
  mov xLast, NULL
endif
  test eax, eax
  jz @@Null                                             ;The ZTC is never found
  $$FoldChar
  mov ecx, eax                                          ;ecx = character, edx = case bit
  jmp @@Load

align ALIGN_CODE
@@Scan:
  or eax, edx
  cmp eax, ecx
  je @@Found
@@Next:
  add xbx, sizeof(CHR)
@@Load:
  movzx eax, CHR ptr [xbx]
  test eax, eax
  jnz @@Scan
@@Null:
if SCAN_LAST
  mov xax, xLast
else
  xor eax, eax
endif
  ret
@@Found:
if SCAN_LAST
  mov xLast, xbx
  jmp @@Next
else
  mov xax, xbx
  ret
endif
ProcName endp
