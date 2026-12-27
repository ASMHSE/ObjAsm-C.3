; ==================================================================================================
; Title:      StrTrim_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName, SIMD_SUFFIX and the flags TRIM_LEFT and
;                 TRIM_RIGHT (TRUE or FALSE).
;               - In 64 bit ANSI, 8 characters are checked at once if there is something to trim at
;                 the end. With 4 or fewer characters, this is slower than checking them one by one.
;               - Page safe: a QWORD is only loaded if it does not cross a page boundary or if it
;                 lies completely in the string, otherwise a single character is checked.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrEnd textequ @CatStr(<StrEnd>, %$ChrSuffix, %SIMD_SUFFIX)
$MemShift textequ <MemShift_SCL>
if TARGET_BITNESS eq 32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $Blanks textequ <00200020h>
  else
    $Blanks textequ <20202020h>
  endif
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $Blanks textequ <0020002000200020h>
  else
    $Blanks textequ <2020202020202020h>
    $Tabs   textequ <0909090909090909h>
    $Low    textequ <7F7F7F7F7F7F7F7Fh>
  endif
endif

if (TARGET_BITNESS eq 64) and (TARGET_STR_TYPE eq STR_TYPE_ANSI)
  $TrimQWord = TRUE
else
  $TrimQWord = FALSE
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$TextMask
; Purpose:    Find the characters of a QWORD that are neither blanks nor tabs (64 bit ANSI only).
; Arguments:  None. Expects rcx = characters, r9 = $Low, r10 = $Blanks, r11 = $Tabs.
; Return:     rcx = Highest bit of each of these characters, zero flag set if there are none.
;             rdx and r8 are destroyed.

ifndef $$TRIM_MACROS
$$TRIM_MACROS equ 1
$$TextMask macro
  mov rdx, rcx
  xor rcx, r10                                          ;;0 = blank
  xor rdx, r11                                          ;;0 = tab
  mov r8, rcx
  and r8, r9
  add r8, r9                                            ;;No carry into the next character
  or rcx, r8                                            ;;Highest bit set = no blank
  mov r8, rdx
  and r8, r9
  add r8, r9
  or rdx, r8                                            ;;Highest bit set = no tab
  and rcx, rdx
  mov r8, r9
  not r8
  and rcx, r8
endm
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
if TARGET_BITNESS eq 32
OPTION PROC:NONE                                        ;No stack frame
ProcName proc pBuffer:POINTER, pString:POINTER
  push edi
  push esi
  mov edi, [esp + 12]                                   ;pBuffer
  mov esi, [esp + 16]                                   ;pString
else
ProcName proc uses rdi rsi pBuffer:POINTER, pString:POINTER
  mov rdi, rcx
  mov rsi, rdx
endif

if TRIM_LEFT
@@Left:
  movzx eax, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  cmp eax, " "
  je @@Left
  cmp eax, TAB
  je @@Left
  sub xsi, sizeof(CHR)                                  ;xsi -> first character to copy
endif

  invoke $StrEnd, xsi                                   ;xax -> ZTC
if TRIM_RIGHT
if $TrimQWord eq FALSE
repeat 4
  cmp xax, xsi
  je @@Copy                                             ;Nothing left
  movzx ecx, CHR ptr [xax - sizeof(CHR)]
  cmp ecx, " "
  je @F
  cmp ecx, TAB
  jne @@Copy                                            ;xax -> behind the last character to copy
@@:
  sub xax, sizeof(CHR)
endm

  ;Many blanks
  ??mov rdx, $Blanks
@@Blanks:                                               ;4 or 8 BYTEs with spaces at once
  lea xcx, [xax - sizeof(POINTER)]
  cmp xcx, xsi
  jb @@Right
if TARGET_BITNESS eq 32
  cmp DWORD ptr [ecx], $Blanks
else
  cmp [rcx], rdx
endif
  jne @@Right
  mov xax, xcx
  jmp @@Blanks

@@Right:
  cmp xax, xsi
  je @@Copy                                             ;Nothing left
  movzx ecx, CHR ptr [xax - sizeof(CHR)]
  sub xax, sizeof(CHR)
  cmp ecx, " "
  je @@Right
  cmp ecx, TAB
  je @@Right
  add xax, sizeof(CHR)                                  ;xax -> behind the last character to copy
else
  cmp rax, rsi
  je @@Copy                                             ;Nothing left
  cmp CHR ptr [rax - sizeof(CHR)], " "
  ja @@Copy                                             ;Nothing to trim
  mov r9, $Low
  mov r10, $Blanks
  mov r11, $Tabs
@@Right:
  test eax, PAGESIZE - 8
  jz @@PageStart                                        ;The QWORD can start in the previous page
@@RightBlock:
  mov rcx, [rax - 8]
  $$TextMask
  jz @@RightNext
  bsr rcx, rcx
  shr ecx, 3
  lea rax, [rax + rcx - 7]                              ;rax -> behind the last character to copy
  cmp rax, rsi
  ja @@Copy
@@Nothing:
  mov rax, rsi                                          ;This character precedes the string
  jmp @@Copy
@@RightNext:
  sub rax, 8
  cmp rax, rsi
  ja @@Right
  jmp @@Nothing                                         ;There are only blanks

@@PageStart:
  lea rcx, [rax - 8]
  cmp rcx, rsi
  jae @@RightBlock                                      ;The QWORD lies in the string
  movzx ecx, CHR ptr [rax - sizeof(CHR)]
  cmp ecx, " "
  je @F
  cmp ecx, TAB
  jne @@Copy
@@:
  sub rax, sizeof(CHR)
  cmp rax, rsi
  ja @@Right
endif
@@Copy:
endif
  sub xax, xsi
if TRIM_RIGHT
  .if xdi != xsi
    invoke $MemShift, xdi, xsi, eax                     ;Returns eax unchanged
  .endif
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
if TARGET_BITNESS eq 32
  pop esi
  pop edi
  ret 8
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
