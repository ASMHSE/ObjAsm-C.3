; ==================================================================================================
; Title:      StrRScan_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Single forward pass that searches the ZTC and remembers the last block with a
;                 hit.
;               - Aligned blocks of 16 BYTEs up to the next 64 BYTE boundary, then blocks of 64
;                 BYTEs.
;               - Page safe: all loads are aligned. A 64 BYTE block is aligned, so it lies in a
;                 single page.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $pcmpeq textequ <pcmpeqw>
else
  $pcmpeq textequ <pcmpeqb>
endif
if TARGET_BITNESS eq 32
  $Mask textequ <ebx>
  $xMask textequ <ebx>
  $wMask textequ <bx>
  $Last textequ <edx>
  $dLast textequ <edx>
else
  $Mask textequ <edx>
  $xMask textequ <rdx>
  $wMask textequ <dx>
  $Last textequ <r8>
  $dLast textequ <r8d>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRScanA_SSE2 / StrRScanW_SSE2
; Purpose:    Scan from the end of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER, cChar:CHR
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String
  movd xmm1, DWORD ptr [esp + 8]                        ;cChar
  push ebx
else
  movd xmm1, edx
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  punpcklbw xmm1, xmm1
endif
  pshuflw xmm1, xmm1, 0
  pshufd xmm1, xmm1, 0                                  ;xmm1 = character in all positions
  pxor xmm0, xmm0
  mov xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  and xax, -16                                          ;xax -> first aligned block
  and ecx, 15                                           ;cl = misalignment
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  pmovmskb $Mask, xmm3
  shr $Mask, cl                                         ;Discard the BYTEs in front of the string
  shl $Mask, cl
  mov $dLast, $Mask
  pmovmskb $Mask, xmm2
  shr $Mask, cl
  shl $Mask, cl
  mov ecx, $dLast                                       ;ecx = ZTC mask, $Mask = character mask
  xor $dLast, $dLast                                    ;$Last -> last block with a hit, if any
  test ecx, ecx
  jnz @@Final
  test $Mask, $Mask
  cmovnz $Last, xax
  add xax, 16
@@Single:
  test al, 63
  jz @@Block
@@SingleInBlock:
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  pmovmskb ecx, xmm3
  pmovmskb $Mask, xmm2
  test ecx, ecx
  jnz @@Final
  test $Mask, $Mask
  cmovnz $Last, xax
  add xax, 16
  jmp @@Single

align ALIGN_CODE
@@Block:
  movdqa xmm4, xmmword ptr [xax]
  movdqa xmm5, xmm4
  $pcmpeq xmm4, xmm1                                    ;Character
  $pcmpeq xmm5, xmm0                                    ;ZTC
  movdqa xmm2, xmmword ptr [xax + 16]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm5, xmm3
  movdqa xmm2, xmmword ptr [xax + 32]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm5, xmm3
  movdqa xmm2, xmmword ptr [xax + 48]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm5, xmm3
  pmovmskb ecx, xmm5
  test ecx, ecx
  jnz @@SingleInBlock                                   ;The ZTC is in one of the 4 parts
  pmovmskb $Mask, xmm4
  lea xcx, [xax + 48]
  test $Mask, $Mask
  cmovnz $Last, xcx                                     ;-> last part of this block
  add xax, 64
  jmp @@Block

@@Final:
  bsf ecx, ecx                                          ;Discard the BYTEs from the ZTC on
  xor ecx, 31
  shl $Mask, cl
  add $Mask, $Mask
  shr $Mask, 1
  shr $Mask, cl
  test $Mask, $Mask
  jnz @@Found
  mov xax, $Last
  test xax, xax
  jz @@Exit                                             ;Return NULL
@@Back:                                                 ;The hit is in this part or in one of the
  movdqa xmm2, xmmword ptr [xax]                        ;3 parts in front of it
  $pcmpeq xmm2, xmm1
  pmovmskb $Mask, xmm2
  test $Mask, $Mask
  jnz @@Found
  sub xax, 16
  jmp @@Back

@@Found:
  bsr $Mask, $Mask                                      ;Last hit
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and $Mask, -2
endif
  add xax, $xMask
@@Exit:
if TARGET_BITNESS eq 32
  pop ebx
  ret 8
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  movd $Mask, xmm1                                      ;Low WORD = character
  xor $dLast, $dLast
@@OddScan:
  cmp WORD ptr [xax], 0
  je @@OddDone
  cmp [xax], $wMask
  cmove $Last, xax
  add xax, sizeof(CHR)
  jmp @@OddScan
@@OddDone:
  mov xax, $Last
if TARGET_BITNESS eq 32
  pop ebx
  ret 8
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
