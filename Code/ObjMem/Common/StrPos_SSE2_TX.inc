; ==================================================================================================
; Title:      StrPos_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrPos (POS_LIMITED = FALSE) and StrCPos (POS_LIMITED = TRUE).
;               - The first 2 characters of string 2 are searched in 16 BYTEs at once. Only where
;                 both fit, the others are compared one by one.
;               - A string 2 with a single character is searched with StrLScan or StrCScan.
;               - The strings are read only once, their lengths are not needed.
;               - If string 1 ends while an occurrence is checked, there can't be a later one.
;               - Page safe: the loads don't cross a page boundary. The positions in front of a page
;                 end are checked one by one.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $StrScanName  textequ <W>
  $pcmpeq       textequ <pcmpeqw>
else
  $StrScanName  textequ <A>
  $pcmpeq       textequ <pcmpeqb>
endif
if POS_LIMITED
  $StrScan textequ @CatStr(<StrCScan>, %$StrScanName, <_SSE2>)
else
  $StrScan textequ @CatStr(<StrLScan>, %$StrScanName, <_SSE2>)
endif

if TARGET_BITNESS eq 32
  $Str2  textequ <esi>                                  ;-> String2
  $Cand  textequ <edi>                                  ;-> Occurrence that is checked
  $Chr   textequ <ebx>
  $End   textequ <[esp + 24]>                           ;-> First BYTE beyond the limit
  $Last  textequ <edx>                                  ;-> Last safe load of string 1
  $Ends  textequ <DWORD ptr [esp + 16]>                 ;Bits of the ZTCs
  $Hits  textequ <DWORD ptr [esp + 20]>                 ;Bits of the remaining occurrences
else
  $Str2  textequ <rdx>
  $Cand  textequ <r11>
  $Chr   textequ <r10d>
  $End   textequ <r8>
  $Last  textequ <r9>
  $Ends  textequ <DWORD ptr [rsp + 8]>                  ;In the shadow space
  $Hits  textequ <DWORD ptr [rsp + 16]>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosA_SSE2 / StrPosW_SSE2
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2 = string to search for.
; Return:     xax -> Occurrence or NULL if not found. An empty string 2 is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCPosA_SSE2 / StrCPosW_SSE2
; Purpose:    Find the first occurrence of string 2 in string 1 with length limitation.
;             Characters beyond dMaxChars are not evaluated, so string 1 may have no ZTC there.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2 = string to search for.
;             Arg3: Maximal character count of string 1. -1 = no limitation.
; Return:     xax -> Occurrence or NULL if not found. An empty string 2 is never found.

if POS_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if POS_LIMITED
ProcName proc pString1:POINTER, pString2:POINTER, dMaxChars:DWORD
else
ProcName proc pString1:POINTER, pString2:POINTER
endif
  ?mov edx, [esp + 8]                                   ;xdx -> String2
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@Zero                                             ;String2 is empty
if TARGET_BITNESS eq 32
  movzx ecx, CHR ptr [edx + sizeof(CHR)]
  test ecx, ecx
  jz @@Single
  movd xmm1, eax
  movd xmm2, ecx
  mov ecx, [esp + 4]                                    ;ecx -> String1
else
  movzx r9d, CHR ptr [rdx + sizeof(CHR)]
  test r9d, r9d
  jz @@Single
  movd xmm1, eax
  movd xmm2, r9d
endif
if POS_LIMITED
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dMaxChars
  test eax, eax
  jz @@Zero
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add eax, eax
    jnc @F
    mov eax, -1                                         ;Limit to FFFFFFFFh on overflow
@@:
  endif
  add eax, ecx
  jnc @F
  mov eax, -1
@@:
  mov [esp + 12], eax                                   ;Replace dMaxChars by the end address
else
  mov eax, r8d                                          ;Clear the upper DWORD
  test eax, eax
  jz @@Zero
  lea r8, [rcx + sizeof(CHR)*rax]                       ;r8 -> end = first BYTE beyond the limit
endif
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  punpcklbw xmm1, xmm1
  punpcklbw xmm2, xmm2
endif
  pshuflw xmm1, xmm1, 0
  pshuflw xmm2, xmm2, 0
  pshufd xmm1, xmm1, 0                                  ;xmm1 = first character in all positions
  pshufd xmm2, xmm2, 0                                  ;xmm2 = second character in all positions
  pxor xmm0, xmm0
if TARGET_BITNESS eq 32
  push ebx
  push esi
  push edi
  mov esi, edx
endif

@@Page:                                                 ;Calculate how far the loads are safe
  mov eax, ecx
  and eax, PAGESIZE - 1
  neg xax
  lea $Last, [xcx + xax + PAGESIZE - 16 - sizeof(CHR)]
  cmp xcx, $Last
  ja @@Chars

align ALIGN_CODE
@@Block:
  movdqu xmm3, xmmword ptr [xcx]
  movdqu xmm4, xmmword ptr [xcx + sizeof(CHR)]
  movdqa xmm5, xmm3
  $pcmpeq xmm3, xmm1                                    ;First character
  $pcmpeq xmm4, xmm2                                    ;Second character
  $pcmpeq xmm5, xmm0                                    ;ZTC
  pand xmm3, xmm4                                       ;Both characters
  movdqa xmm4, xmm3
  por xmm4, xmm5
  pmovmskb eax, xmm4
  test eax, eax
  jnz @@Hit
@@NextBlock:
  add xcx, 16
if POS_LIMITED
  cmp xcx, $End
  jae @@Null                                            ;Limit reached
endif
  cmp xcx, $Last
  jbe @@Block
  jmp @@Page

align ALIGN_CODE
@@Hit:
  pmovmskb $Chr, xmm3                                   ;Occurrences of both characters
  pmovmskb eax, xmm5
  mov $Ends, eax
  test eax, eax
  jz @F
  lea $Cand, [xax - 1]
  xor eax, $SubReg($Cand, 4)                            ;Bits up to the first ZTC
  and $Chr, eax                                         ;Discard everything behind it
@@:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and $Chr, 5555h                                       ;One bit for each character
endif
  test $Chr, $Chr
  jz @@NoHit
@@CheckHit:
  bsf eax, $Chr
  lea $Cand, [xcx + xax]                                ;-> occurrence
  mov eax, $Chr
  dec eax
  and eax, $Chr                                         ;Remove its bit
  mov $Hits, eax
if POS_LIMITED
  lea xax, [$Cand + sizeof(CHR)]
  cmp xax, $End
  jae @@Null                                            ;Limit reached
endif
  mov eax, 2*sizeof(CHR)                                ;Check the other characters
@@CheckChar:
  movzx $Chr, CHR ptr [$Str2 + xax]
  test $Chr, $Chr
  jz @@Found
if POS_LIMITED
  add xax, $Cand
  cmp xax, $End
  jae @@Null                                            ;Limit reached
  sub xax, $Cand
endif
  cmp $SubReg($Chr, sizeof(CHR)), CHR ptr [$Cand + xax]
  jne @@CheckEnd
  add xax, sizeof(CHR)
  jmp @@CheckChar
@@CheckEnd:
  cmp CHR ptr [$Cand + xax], 0
  je @@Null                                             ;String1 is too short for a later occurrence
  mov $Chr, $Hits
  test $Chr, $Chr
  jnz @@CheckHit
@@NoHit:
  cmp $Ends, 0
  je @@NextBlock
@@Null:
  xor eax, eax
@@Exit:
if TARGET_BITNESS eq 32
  pop edi
  pop esi
  pop ebx
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Found:
  mov xax, $Cand
  jmp @@Exit

align ALIGN_CODE
@@Chars:                                                ;Check the next 16 BYTEs one by one
  lea $Last, [xcx + 16]
@@Char:
  movzx eax, CHR ptr [xcx]
  test eax, eax
  jz @@Null
  cmp $ChrReg(rax), CHR ptr [$Str2]
  jne @@NextChar
  mov eax, sizeof(CHR)
@@CharCheck:
  movzx $Chr, CHR ptr [$Str2 + xax]
  test $Chr, $Chr
  jz @@CharFound
if POS_LIMITED
  lea $Cand, [xcx + xax]
  cmp $Cand, $End
  jae @@Null                                            ;Limit reached
endif
  cmp $SubReg($Chr, sizeof(CHR)), CHR ptr [xcx + xax]
  jne @@CharEnd
  add xax, sizeof(CHR)
  jmp @@CharCheck
@@CharEnd:
  cmp CHR ptr [xcx + xax], 0
  je @@Null                                             ;String1 is too short for a later occurrence
@@NextChar:
  add xcx, sizeof(CHR)
if POS_LIMITED
  cmp xcx, $End
  jae @@Null                                            ;Limit reached
endif
  cmp xcx, $Last
  jb @@Char
  jmp @@Page
@@CharFound:
  mov xax, xcx
  jmp @@Exit

align ALIGN_CODE
@@Single:                                               ;Same arguments as the scan procedure
if TARGET_BITNESS eq 32
if POS_LIMITED
  mov ecx, [esp + 12]
  mov [esp + 8], ecx                                    ;dMaxChars
  mov [esp + 12], eax                                   ;Character
else
  mov [esp + 8], eax                                    ;Character
endif
else
if POS_LIMITED
  mov edx, r8d                                          ;dMaxChars
  mov r8d, eax                                          ;Character
else
  mov edx, eax                                          ;Character
endif
endif
  jmp $StrScan

@@Zero:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
