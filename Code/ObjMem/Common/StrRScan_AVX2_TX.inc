; ==================================================================================================
; Title:      StrRScan_AVX2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Single forward pass that searches the ZTC and remembers the last block with a
;                 hit.
;               - Aligned blocks of 32 BYTEs up to the next 128 BYTE boundary, then blocks of 128
;                 BYTEs.
;               - Page safe: all loads are aligned. A 128 BYTE block is aligned, so it lies in a
;                 single page.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $vpcmpeq textequ <vpcmpeqw>
  $vpminu textequ <vpminuw>
  $vpbroadcast textequ <vpbroadcastw>
else
  $vpcmpeq textequ <vpcmpeqb>
  $vpminu textequ <vpminub>
  $vpbroadcast textequ <vpbroadcastb>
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
; Procedure:  StrRScanA_AVX2 / StrRScanW_AVX2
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
  vmovd xmm1, DWORD ptr [esp + 8]                       ;cChar
  push ebx
else
  vmovd xmm1, edx
endif
  $vpbroadcast ymm1, xmm1                               ;ymm1 = character in all positions
  vpxor xmm0, xmm0, xmm0
  mov xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  and xax, -32                                          ;xax -> first aligned block
  and ecx, 31                                           ;cl = misalignment
  $vpcmpeq ymm2, ymm1, ymmword ptr [xax]                ;Character
  $vpcmpeq ymm3, ymm0, ymmword ptr [xax]                ;ZTC
  vpmovmskb $Mask, ymm3
  shr $Mask, cl                                         ;Discard the BYTEs in front of the string
  shl $Mask, cl
  mov $dLast, $Mask
  vpmovmskb $Mask, ymm2
  shr $Mask, cl
  shl $Mask, cl
  mov ecx, $dLast                                       ;ecx = ZTC mask, $Mask = character mask
  xor $dLast, $dLast                                    ;$Last -> last block with a hit, if any
  test ecx, ecx
  jnz @@Final
  test $Mask, $Mask
  cmovnz $Last, xax
  add xax, 32
@@Single:
  test al, 127
  jz @@Block
@@SingleInBlock:
  $vpcmpeq ymm2, ymm1, ymmword ptr [xax]                ;Character
  $vpcmpeq ymm3, ymm0, ymmword ptr [xax]                ;ZTC
  vpmovmskb ecx, ymm3
  vpmovmskb $Mask, ymm2
  test ecx, ecx
  jnz @@Final
  test $Mask, $Mask
  cmovnz $Last, xax
  add xax, 32
  jmp @@Single

align ALIGN_CODE
@@Block:
  vmovdqa ymm3, ymmword ptr [xax]
  $vpcmpeq ymm4, ymm1, ymm3                             ;Character
  vmovdqa ymm2, ymmword ptr [xax + 32]
  $vpminu ymm3, ymm3, ymm2                              ;ZTC
  $vpcmpeq ymm2, ymm2, ymm1
  vpor ymm4, ymm4, ymm2
  vmovdqa ymm2, ymmword ptr [xax + 64]
  $vpminu ymm3, ymm3, ymm2                              ;ZTC
  $vpcmpeq ymm2, ymm2, ymm1
  vpor ymm4, ymm4, ymm2
  vmovdqa ymm2, ymmword ptr [xax + 96]
  $vpminu ymm3, ymm3, ymm2                              ;ZTC
  $vpcmpeq ymm2, ymm2, ymm1
  vpor ymm4, ymm4, ymm2
  $vpcmpeq ymm3, ymm3, ymm0
  vpmovmskb ecx, ymm3
  test ecx, ecx
  jnz @@SingleInBlock                                   ;The ZTC is in one of the 4 parts
  vpmovmskb $Mask, ymm4
  lea xcx, [xax + 96]
  test $Mask, $Mask
  cmovnz $Last, xcx                                     ;-> last part of this block
  add xax, 128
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
  $vpcmpeq ymm2, ymm1, ymmword ptr [xax]                ;3 parts in front of it
  vpmovmskb $Mask, ymm2
  test $Mask, $Mask
  jnz @@Found
  sub xax, 32
  jmp @@Back

@@Found:
  bsr $Mask, $Mask                                      ;Last hit
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and $Mask, -2
endif
  add xax, $xMask
@@Exit:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  pop ebx
  ret 8
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  vmovd $Mask, xmm1                                     ;Low WORD = character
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
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  pop ebx
  ret 8
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
