; ==================================================================================================
; Title:      StrIScan_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Used for StrLIScan (SCAN_LAST = FALSE) and StrRIScan (SCAN_LAST = TRUE).
;               - The character and the ZTC are searched in a single forward pass. StrRIScan
;                 remembers the last block with a hit.
;               - Page safe: all loads are aligned and contain at least 1 BYTE of the string.
;               - WIDE strings on odd addresses are passed to the scalar version.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
if SCAN_LAST
  $SclName textequ @CatStr(<StrRIScan>, %$ChrSuffix, <_SCL>)
else
  $SclName textequ @CatStr(<StrLIScan>, %$ChrSuffix, <_SCL>)
endif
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
if SCAN_LAST
ProcName proc uses xbx xsi xdi pString:POINTER, cChar:CHR
else
ProcName proc uses xbx pString:POINTER, cChar:CHR
endif
if TARGET_BITNESS eq 32
  mov ebx, pString
  movzx eax, cChar
else
  mov rbx, rcx
  movzx eax, $ChrReg(edx)
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test bl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
if SCAN_LAST
  xor edi, edi                                          ;edi = hit mask of the last block with a hit
endif
  test eax, eax
  jz @@Null                                             ;The ZTC is never found
  $$FoldChar
  $$vSplat 0, eax                                       ;Character
  $$vSplat 1, edx                                       ;Case bit
  $$vZero 2
  mov ecx, ebx
  and ecx, SIMD_BYTES - 1                               ;ecx = BYTEs in front of the string
  and xbx, -SIMD_BYTES                                  ;xbx -> first aligned block
  $$vLoad 3, <$Vec ptr [xbx]>
  $$vLoad 4, $V3
  $$vOr 4, $V1
  $$vEq 4, $V0                                          ;Hits
  $$vEq 3, $V2                                          ;ZTC
  $$vMask eax, 4
  $$vMask edx, 3
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  shl eax, cl
  shr edx, cl
  shl edx, cl
  jmp @@Check

align ALIGN_CODE
@@Next:
  add xbx, SIMD_BYTES
  $$vLoad 3, <$Vec ptr [xbx]>
  $$vLoad 4, $V3
  $$vOr 4, $V1
  $$vEq 4, $V0                                          ;Hits
  $$vEq 3, $V2                                          ;ZTC
  $$vMask eax, 4
  $$vMask edx, 3
@@Check:
  mov ecx, eax
  or ecx, edx
  jz @@Next
if SCAN_LAST
  test edx, edx
  jnz @@Last
  mov edi, eax                                          ;Remember this block
  mov xsi, xbx
  jmp @@Next
@@Last:
  lea ecx, [edx - 1]
  not edx
  and ecx, edx                                          ;BYTEs in front of the ZTC
  and eax, ecx
  jnz @@Found
  test edi, edi
  jz @@Null
  mov eax, edi
  mov xbx, xsi
@@Found:
  bsr eax, eax
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  dec eax                                               ;Each WCHAR sets 2 bits
endif
  add xax, xbx
else
  bsf ecx, ecx                                          ;First hit or ZTC
  bt eax, ecx
  jnc @@Null                                            ;ZTC
  lea xax, [xbx + xcx]
endif
  $$vEnd
  ret
@@Null:
  $$vEnd
  xor eax, eax
  ret
if TARGET_STR_TYPE eq STR_TYPE_WIDE
@@Odd:
  mov edx, eax
  invoke $SclName, xbx, $ChrReg(edx)
  ret
endif
ProcName endp
