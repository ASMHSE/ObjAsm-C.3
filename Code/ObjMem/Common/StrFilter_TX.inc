; ==================================================================================================
; Title:      StrFilter_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - After a "*", the next possible position is searched with a short loop.
; ==================================================================================================



if TARGET_BITNESS eq 32
  $pStr    textequ <edi>
  $pFlt    textequ <esi>
  $pFltBak textequ <ebx>
else
  $pStr    textequ <rcx>
  $pFlt    textequ <rdx>
  $pFltBak textequ <r8>
  $pStrBak textequ <r9>
  $dSrch   textequ <r10d>
  $dSrch2  textequ <r11d>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFilterA / StrFilterW
; Purpose:    Perform a case sensitive string match test using wildcards (* and ?).
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Filter string.
; Return:     eax = TRUE if strings match, otherwise FALSE.
.code
align ALIGN_CODE
if TARGET_BITNESS eq 32
  $F textequ <ecx>
  $T textequ <edx>
ProcName proc uses ebx edi esi pString:POINTER, pFilter:POINTER
  local pStrBak:POINTER

  mov edi, pString
  mov esi, pFilter
else
  $F textequ <r10d>
  $T textequ <r11d>
  pStrBak textequ <r9>
OPTION PROC:NONE
ProcName proc pString:POINTER, pFilter:POINTER
endif

; ----- Compare the characters in front of the first "*" -----
align ALIGN_CODE
@@Head:
  movzx $F, CHR ptr [$pFlt]
  cmp $F, '*'
  je @@Star
  movzx eax, CHR ptr [$pStr]
  test eax, eax
  jz @@EndOfString
  add $pFlt, sizeof(CHR)
  add $pStr, sizeof(CHR)
  cmp $F, '?'
  je @@Head
  cmp eax, $F
  jne @@False
  jmp @@Head

@@False:
  xor eax, eax
  ret

; ----- $pFlt -> "*" -----
align ALIGN_CODE
@@Star:
  cmp CHR ptr [$pStr], 0
  je @@EndOfString
  add $pFlt, sizeof(CHR)
  movzx $F, CHR ptr [$pFlt]
  cmp $F, '*'
  je @@Star
  test $F, $F
  jz @@True                                             ;The filter ends with "*"
  mov $pFltBak, $pFlt                                   ;$pFltBak -> character behind "*"
@@NewSearch:
  cmp $F, '?'
  je @@AnyChar
align ALIGN_CODE
@@Search:
  movzx eax, CHR ptr [$pStr]
  add $pStr, sizeof(CHR)
  cmp eax, $F
  je @@Candidate
  test eax, eax
  jnz @@Search
  jmp @@False                                           ;Character not found
@@AnyChar:
  cmp CHR ptr [$pStr], 0
  je @@False
  add $pStr, sizeof(CHR)
@@Candidate:
  mov pStrBak, $pStr
align ALIGN_CODE
@@Compare:
  add $pFlt, sizeof(CHR)
  movzx eax, CHR ptr [$pStr]
  movzx $F, CHR ptr [$pFlt]
  test eax, eax
  jz @@EndOfString
  cmp $F, '*'
  je @@Star
  add $pStr, sizeof(CHR)
  cmp $F, '?'
  je @@Compare
  cmp eax, $F
  jne @@Back
  jmp @@Compare
@@Back:                                                 ;Try it again behind the last candidate
  mov $pStr, pStrBak
  mov $pFlt, $pFltBak
  movzx $F, CHR ptr [$pFlt]
  jmp @@NewSearch

; ----- Only "*" may follow in the filter -----
@@EndOfString:
  movzx eax, CHR ptr [$pFlt]
  add $pFlt, sizeof(CHR)
  cmp eax, '*'
  je @@EndOfString
  test eax, eax
  jnz @@False
@@True:
  mov eax, TRUE
  ret
ProcName endp
if TARGET_BITNESS eq 64
OPTION PROC:DEFAULT
endif
