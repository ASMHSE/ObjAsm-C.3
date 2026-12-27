; ==================================================================================================
; Title:      StrFind_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX.
;               - Used for StrIPos (FIND_ICASE = TRUE), StrCIPos (FIND_ICASE = TRUE, FIND_LIMITED =
;                 TRUE) and StrRPos (FIND_LAST = TRUE).
;               - The first character is searched, then the rest is compared. The source string is
;                 read only once and never beyond its ZTC.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, <_SCL>)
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
  local xLast:POINTER, pLimit:POINTER, dCase:DWORD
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

  movzx eax, CHR ptr [xsi]
if FIND_ICASE
  $$FoldChar
  mov dCase, edx                                        ;Case bit
endif
  mov edi, eax                                          ;edi = first character
  jmp @@Load

align ALIGN_CODE
@@Scan:
if FIND_ICASE
  or eax, edx
endif
  cmp eax, edi
  je @@Check
@@Next:
  add xbx, sizeof(CHR)
if FIND_LIMITED
  cmp xbx, pLimit
  ja @@NotFound
endif
@@Load:
  movzx eax, CHR ptr [xbx]
  test eax, eax
  jnz @@Scan
@@NotFound:
if FIND_LAST
  mov xax, xLast
else
  xor eax, eax
endif
  ret

@@Check:
  mov xax, xbx
  $$VerifyMatch FIND_ICASE, @@Different
if FIND_LAST
  mov xLast, xbx
else
  ret                                                   ;xax -> occurrence
endif
@@Different:
if FIND_ICASE
  mov edx, dCase
endif
  jmp @@Next
ProcName endp
