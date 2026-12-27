; ==================================================================================================
; Title:      StrTrim_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName, SIMD_SUFFIX and the flags TRIM_LEFT and
;                 TRIM_RIGHT (TRUE or FALSE).
;               - SIMD_SUFFIX must be _SSE2 or _AVX2.
;               - Short strings are trimmed with a single block. For longer ones, the ZTC is searched
;                 in the next aligned block and then with StrEnd, and the end is trimmed backward in blocks.
;               - Page safe: a block is only loaded if it does not cross a page boundary or if it
;                 lies completely in the string, otherwise a single character is checked.
; ==================================================================================================

% include &ObjMemPath&Common\StrMacros_X.inc

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrEnd textequ @CatStr(<StrEnd>, %$ChrSuffix, %SIMD_SUFFIX)
if SIMD_BYTES eq 32
  $MemShift textequ <MemShift_AVX>
else
  $MemShift textequ <MemShift_SSE2>
endif

ifndef $TrimSpaces
.const
align 16
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $TrimSpaces WORD 16 dup(" ")
  $TrimTabs   WORD 16 dup(TAB)
else
  $TrimSpaces BYTE 32 dup(" ")
  $TrimTabs   BYTE 32 dup(TAB)
endif
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLTrimA_SCL / _SSE2 / _AVX2, StrLTrimW_SCL / _SSE2 / _AVX2
; Purpose:    Trim blank and tab characters from the beginning of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRTrimA_SCL / _SSE2 / _AVX2, StrRTrimW_SCL / _SSE2 / _AVX2
; Purpose:    Trim blank and tab characters from the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLRTrimA_SCL / _SSE2 / _AVX2, StrLRTrimW_SCL / _SSE2 / _AVX2
; Purpose:    Trim blank and tab characters from the beginning and the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

.code
align ALIGN_CODE
if TRIM_RIGHT
ProcName proc uses xbx xdi xsi pBuffer:POINTER, pString:POINTER
else
ProcName proc uses xdi xsi pBuffer:POINTER, pString:POINTER
endif
if TARGET_BITNESS eq 32
  mov edi, pBuffer
  mov esi, pString
else
  mov rdi, rcx
  mov rsi, rdx
endif
  $$vLoadU 1, <$Vec ptr $TrimSpaces>
  $$vLoadU 2, <$Vec ptr $TrimTabs>
  $$vZero 0

@@First:
  mov eax, esi
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - SIMD_BYTES
  ja @@PageEnd                                          ;The block would cross the page boundary
  $$vLoadU 3, <$Vec ptr [xsi]>
  $$vLoad 5, $V3
  $$vLoad 4, $V3
  $$vEq 3, $V1
  $$vEq 4, $V2
  $$vOr 3, $V4                                          ;Blanks and tabs
  $$vEq 5, $V0                                          ;ZTC
  $$vMask ecx, 3
  $$vMask edx, 5
if SIMD_BYTES eq 32
  not ecx
else
  xor ecx, 0FFFFh
endif
if TRIM_LEFT
  bsf eax, ecx                                          ;eax = offset of the first other character
  jz @@AllBlank
else
  xor eax, eax
endif
  test edx, edx
  jz @@Long

  ;The whole string lies in this block
if TRIM_RIGHT
  lea ebx, [edx - 1]
  not edx
  and ebx, edx                                          ;BYTEs in front of the ZTC
  and ebx, ecx                                          ;  that are not blank
  jz @@Empty
  bsr ebx, ebx
  add xsi, xax
  sub ebx, eax
  lea eax, [ebx + 1]                                    ;eax = size in BYTEs
else
  bsf edx, edx
  add xsi, xax
  sub edx, eax
  mov eax, edx                                          ;eax = size in BYTEs
endif
  jmp @@Copy

if TRIM_RIGHT
@@Empty:
  xor eax, eax
  jmp @@Copy
endif

if TRIM_LEFT
align ALIGN_CODE
@@AllBlank:
  add xsi, SIMD_BYTES
  jmp @@First
endif

align ALIGN_CODE
@@PageEnd:
if TRIM_LEFT
  movzx eax, CHR ptr [xsi]
  cmp eax, " "
  je @F
  cmp eax, TAB
  jne @@Search
@@:
  add xsi, sizeof(CHR)
  jmp @@First
endif
@@Search:
  mov xax, xsi
  jmp @F

align ALIGN_CODE
@@Long:
  add xax, xsi
  mov xcx, xsi
  mov xsi, xax                                          ;xsi -> first character to copy
  lea xax, [xcx + SIMD_BYTES]                           ;There is no ZTC in the first block
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test al, 1
  jnz @F                                                ;WCHARs are never aligned
endif
  and xax, -SIMD_BYTES                                  ;xax -> next aligned block
  $$vEq 0, <$Vec ptr [xax]>
  $$vMask ecx, 0
  add xax, SIMD_BYTES
  test ecx, ecx
  jz @F
  bsf ecx, ecx
  lea xax, [xax + xcx - SIMD_BYTES]                     ;xax -> ZTC
  jmp @@Found
@@:
  invoke $StrEnd, xax                                   ;xax -> ZTC
@@Found:

if TRIM_RIGHT
  cmp xax, xsi
  je @@Size                                             ;Nothing left
  movzx ecx, CHR ptr [xax - sizeof(CHR)]
  cmp ecx, " "
  je @F
  cmp ecx, TAB
  jne @@Size                                            ;Nothing to trim at the end
@@:
  mov xbx, xax                                          ;xbx -> behind the last character
  $$vLoadU 1, <$Vec ptr $TrimSpaces>
  $$vLoadU 2, <$Vec ptr $TrimTabs>

align ALIGN_CODE
@@Right:
  cmp xbx, xsi
  jbe @@Nothing                                         ;There are only blanks
  lea xax, [xbx - SIMD_BYTES]
  lea ecx, [ebx - 1]
  xor ecx, eax
  test ecx, -PAGESIZE
  jnz @@PageStart                                       ;The block starts in the previous page
@@RightBlock:
  $$vLoadU 3, <$Vec ptr [xax]>
  $$vLoad 4, $V3
  $$vEq 3, $V1
  $$vEq 4, $V2
  $$vOr 3, $V4                                          ;Blanks and tabs
  $$vMask ecx, 3
  mov xbx, xax
if SIMD_BYTES eq 32
  not ecx
  test ecx, ecx
else
  xor ecx, 0FFFFh
endif
  jz @@Right
  bsr ecx, ecx
  lea xax, [xax + xcx + 1]                              ;xax -> behind the last character to copy
  cmp xax, xsi
  jb @@Nothing                                          ;This character precedes the string
  jmp @@Size

@@PageStart:
  cmp xax, xsi
  jae @@RightBlock                                      ;The block lies in the string
  movzx ecx, CHR ptr [xbx - sizeof(CHR)]
  mov xax, xbx
  sub xbx, sizeof(CHR)
  cmp ecx, " "
  je @@Right
  cmp ecx, TAB
  je @@Right
  jmp @@Size

@@Nothing:
  mov xax, xsi
@@Size:
endif
  sub xax, xsi

@@Copy:
  $$vEnd
if TRIM_RIGHT
  mov ebx, eax                                          ;ebx = size in BYTEs without ZTC
  .if xdi != xsi
    invoke $MemShift, xdi, xsi, ebx
  .endif
  mov eax, ebx
  mov CHR ptr [xdi + xax], 0                            ;Set ZTC
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1                                          ;BYTEs => characters
  endif
else
  add eax, sizeof(CHR)                                  ;The ZTC is moved together with the string
  .if xdi != xsi
    invoke $MemShift, xdi, xsi, eax                     ;Returns eax unchanged
  .endif
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1                                          ;BYTEs => characters
  endif
  dec eax                                               ;Exclude the ZTC
endif
  ret
ProcName endp
