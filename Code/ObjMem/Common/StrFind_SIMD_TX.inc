; ==================================================================================================
; Title:      StrFind_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Used for StrIPos (FIND_ICASE = TRUE), StrCIPos (FIND_ICASE = TRUE, FIND_LIMITED =
;                 TRUE) and StrRPos (FIND_LAST = TRUE).
;               - The first 2 characters are searched in aligned blocks, then the rest is compared.
;                 The source string is read only once.
;               - Page safe: all block loads are aligned and contain at least 1 BYTE of the string
;                 within the limit.
;               - WIDE strings on odd addresses are passed to the scalar version.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, %$LowSuffix)
if FIND_LAST
  $SclName textequ @CatStr(<StrRPos>, %$ChrSuffix, <_SCL>)
elseif FIND_LIMITED
  $SclName textequ @CatStr(<StrCIPos>, %$ChrSuffix, <_SCL>)
elseif FIND_ICASE
  $SclName textequ @CatStr(<StrIPos>, %$ChrSuffix, <_SCL>)
else
  $SclName textequ @CatStr(<StrPos>, %$ChrSuffix, <_SCL>)
endif
% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIPosA_SCL / _SSE2 / _AVX2, StrIPosW_SCL / _SSE2 / _AVX2
; Purpose:    Find a string in another string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     xax -> First occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCIPosA_SCL / _SSE2 / _AVX2, StrCIPosW_SCL / _SSE2 / _AVX2
; Purpose:    Find a string in another string without case sensitivity and with length limitation.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
;             Characters beyond dMaxChars are not evaluated, so the source string may have no ZTC
;             there.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
;             Arg3: Maximal character count of the source string. -1 = no limitation.
; Return:     xax -> First occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRPosA_SCL / _SSE2 / _AVX2, StrRPosW_SCL / _SSE2 / _AVX2
; Purpose:    Find the last occurrence of a string in another string with case sensitivity.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     xax -> Last occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

.code
align ALIGN_CODE
if FIND_LIMITED
ProcName proc uses xbx xsi xdi pString1:POINTER, pString2:POINTER, dMaxChars:DWORD
else
ProcName proc uses xbx xsi xdi pString1:POINTER, pString2:POINTER
endif
  local xLast:POINTER, pLimit:POINTER, dZTC:DWORD
if TARGET_BITNESS eq 32
  mov ebx, pString1
  mov esi, pString2
else
  mov rbx, rcx
  mov rsi, rdx
  if FIND_LIMITED
    mov dMaxChars, r8d
  endif
endif
if FIND_LAST
  mov xLast, NULL
endif
  cmp CHR ptr [xsi], 0
  je @@NotFound                                         ;Empty searched string
if FIND_LIMITED
  ;Last position where the searched string fits into the limit
  invoke $StrLength, xsi
  mov ecx, dMaxChars
  sub ecx, eax                                          ;ecx = highest character index
  jb @@NotFound
  if TARGET_BITNESS eq 32
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      add ecx, ecx
      sbb eax, eax
      or ecx, eax                                       ;Limit to FFFFFFFFh on overflow
    endif
    add ecx, ebx
    sbb eax, eax
    or ecx, eax
  else
    lea rcx, [rbx + sizeof(CHR)*rcx]
  endif
  mov pLimit, xcx
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test bl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  ;A position matches if (block or case bit) = character
  movzx eax, CHR ptr [xsi]
if FIND_ICASE
  $$FoldChar
else
  xor edx, edx
endif
  $$vSplat 0, eax                                       ;First character
  $$vSplat 1, edx                                       ;and its case bit
  movzx eax, CHR ptr [xsi + sizeof(CHR)]
  test eax, eax
  jz @@Single
if FIND_ICASE
  $$FoldChar
else
  xor edx, edx
endif
  jmp @@Second
@@Single:
  dec eax                                               ;Only 1 character => the next one always matches
  mov edx, eax
@@Second:
  $$vSplat 2, eax                                       ;Second character
  $$vSplat 3, edx                                       ;and its case bit

  mov ecx, ebx
  and ecx, SIMD_BYTES - 1                               ;ecx = BYTEs in front of the string
  and xbx, -SIMD_BYTES                                  ;xbx -> first aligned block
  $$vLoad 4, <$Vec ptr [xbx]>
  $$vOr 4, $V1
  $$vEq 4, $V0
  $$vMask eax, 4                                        ;First character
  $$vZero 5
  $$vEq 5, <$Vec ptr [xbx]>
  $$vMask edx, 5                                        ;ZTC
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  shl eax, cl
  shr edx, cl
  shl edx, cl
  mov ecx, eax
  or ecx, edx
  jnz @@Check

align ALIGN_CODE
@@Next:
  add xbx, SIMD_BYTES
if FIND_LIMITED
  cmp xbx, pLimit
  ja @@NotFound
endif
  $$vLoad 4, <$Vec ptr [xbx]>
  $$vOr 4, $V1
  $$vEq 4, $V0
  $$vZero 5
  $$vEq 5, <$Vec ptr [xbx]>
  $$vMask eax, 4                                        ;First character
  $$vMask edx, 5                                        ;ZTC
  mov ecx, eax
  or ecx, edx
  jz @@Next

@@Check:
  mov dZTC, edx
  lea ecx, [edx - 1]
  not edx
  and ecx, edx                                          ;BYTEs in front of the ZTC, all if there is none
  and eax, ecx
  jz @@BlockDone
  $$vLoad 4, <$Vec ptr [xbx]>
  $$vOr 4, $V3
  $$vEq 4, $V2
  $$vMask edi, 4                                        ;Second character
  shr edi, sizeof(CHR)
if SIMD_BYTES eq 32
  or edi, -1 shl (32 - sizeof(CHR))                     ;The next character of the last one is not known
else
  or edi, 0FFFFh and (-1 shl (16 - sizeof(CHR)))
endif
  and edi, eax                                          ;edi = positions to check
  jz @@BlockDone

@@Position:
if FIND_LAST
  bsr ecx, edi
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    btr edi, ecx                                        ;Each WCHAR sets 2 bits
    dec ecx
  endif
  btr edi, ecx
else
  bsf ecx, edi
  btr edi, ecx
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    lea eax, [ecx + 1]
    btr edi, eax                                        ;Each WCHAR sets 2 bits
  endif
endif
  lea xax, [xbx + xcx]
if FIND_LIMITED
  cmp xax, pLimit
  ja @@NotFound
endif
  $$VerifyMatch FIND_ICASE, @@Different
if FIND_LAST
  mov xLast, xax                                        ;The other positions of this block are lower
  jmp @@BlockDone
else
  $$vEnd
  ret                                                   ;xax -> occurrence
endif
@@Different:
  test edi, edi
  jnz @@Position
@@BlockDone:
  cmp dZTC, 0
  je @@Next
@@NotFound:
  $$vEnd
if FIND_LAST
  mov xax, xLast
else
  xor eax, eax
endif
  ret

if TARGET_STR_TYPE eq STR_TYPE_WIDE
@@Odd:
if FIND_LIMITED
  invoke $SclName, xbx, xsi, dMaxChars
else
  invoke $SclName, xbx, xsi
endif
  ret
endif
ProcName endp
