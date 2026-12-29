; ==================================================================================================
; Title:      StrEnd_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces the separate sources of StrEnd and StrSize.
;               - StrLength, StrSize and StrEnd for SSE2, AVX and AVX2. The including file must
;                 define ProcName, SIMD_SUFFIX and $Result (RESULT_LENGTH, RESULT_SIZE, RESULT_END).
;               - Character and bitness neutral code.
;               - The first 64 BYTEs are checked in 2 steps, then come single vectors, blocks of
;                 4 vectors with kept results and finally a short loop for long strings.
;               - Page safe: the loads are aligned or don't cross a page boundary.
;             Version C.1.1, December 2026
;               - Fewer jumps that are hard to predict, short test for long strings.
;             Version C.1.2, December 2026
;               - Faster with 256 and more characters: earlier change to blocks, the results of the
;                 compares are kept to get the position of the ZTC.
; ==================================================================================================


RESULT_LENGTH equ 0
RESULT_SIZE   equ 1
RESULT_END    equ 2

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $CmpEq textequ <w>
else
  $CmpEq textequ <b>
endif

ifidn SIMD_SUFFIX, <_AVX2>
  @VecSize equ 32
  $V textequ <ymm>
else
  @VecSize equ 16
  $V textequ <xmm>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      CompareWithZero
; Purpose:    Compare the characters of a block with zero (register 0).
; Arguments:  Arg1: Number of the vector register for the result.
;             Arg2: Load instruction for SSE2 (movdqa or movdqu).
;             Arg3: Address of the block.

CompareWithZero macro Number:req, Load:req, Address:req
ifidn SIMD_SUFFIX, <_SSE2>
  Load @CatStr(<xmm>, Number), xmmword ptr Address
  @CatStr(<pcmpeq>, %$CmpEq) @CatStr(<xmm>, Number), xmm0
elseifidn SIMD_SUFFIX, <_AVX>
  @CatStr(<vpcmpeq>, %$CmpEq) @CatStr(<xmm>, Number), xmm0, xmmword ptr Address
else
  @CatStr(<vpcmpeq>, %$CmpEq) @CatStr(<ymm>, Number), ymm0, ymmword ptr Address
endif
endm

;Compare an aligned block of 64 BYTEs with zero, few instructions. Register 5 <> 0: ZTC found.
CompareLong macro
ifidn SIMD_SUFFIX, <_SSE2>
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    movdqa xmm5, xmmword ptr [xax]
    pminub xmm5, xmmword ptr [xax + 16]
    pminub xmm5, xmmword ptr [xax + 32]
    pminub xmm5, xmmword ptr [xax + 48]
    pcmpeqb xmm5, xmm0
  else
    movdqa xmm1, xmmword ptr [xax]                      ;;SSE2 has no pminuw
    movdqa xmm2, xmmword ptr [xax + 16]
    movdqa xmm3, xmmword ptr [xax + 32]
    movdqa xmm4, xmmword ptr [xax + 48]
    pcmpeqw xmm1, xmm0
    pcmpeqw xmm2, xmm0
    pcmpeqw xmm3, xmm0
    pcmpeqw xmm4, xmm0
    movdqa xmm5, xmm1
    por xmm5, xmm2
    por xmm5, xmm3
    por xmm5, xmm4
  endif
elseifidn SIMD_SUFFIX, <_AVX>
  vmovdqa xmm5, xmmword ptr [xax]
  vmovdqa xmm4, xmmword ptr [xax + 32]
  @CatStr(<vpminu>, %$CmpEq) xmm5, xmm5, xmmword ptr [xax + 16]
  @CatStr(<vpminu>, %$CmpEq) xmm4, xmm4, xmmword ptr [xax + 48]
  @CatStr(<vpminu>, %$CmpEq) xmm5, xmm5, xmm4
  @CatStr(<vpcmpeq>, %$CmpEq) xmm5, xmm5, xmm0
endif
endm


LOOP_KEEP equ 0                                         ;Only blocks with kept results
LOOP_LONG equ 1                                         ;Only the short test for long strings
LOOP_BOTH equ 2                                         ;First LOOP_KEEP, then LOOP_LONG
ifidn SIMD_SUFFIX, <_SSE2>
  LOOP_TYPE equ LOOP_BOTH
elseifidn SIMD_SUFFIX, <_AVX>
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    LOOP_TYPE equ LOOP_LONG
  else
    LOOP_TYPE equ LOOP_BOTH
  endif
else
  LOOP_TYPE equ LOOP_KEEP                               ;Blocks of 128 BYTEs
endif
LONG_BYTES equ 1024*sizeof(CHR)                         ;Length of the first loop with LOOP_BOTH
ifidn SIMD_SUFFIX, <_SSE2>
  LONG_KEEPS equ (TARGET_STR_TYPE eq STR_TYPE_WIDE)     ;No pminuw: the long loop keeps the results
else
  LONG_KEEPS equ 0
endif
BLOCK_BYTES equ 4*@VecSize                              ;Block size of the loops

  ;BYTEs that are checked in single vectors: the position is known early, but it needs more
  ;instructions per BYTE than the blocks
ifidn SIMD_SUFFIX, <_SSE2>
  SINGLE_BYTES equ 64
elseifidn SIMD_SUFFIX, <_AVX>
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    SINGLE_BYTES equ 96
  else
    SINGLE_BYTES equ 64
  endif
else
  SINGLE_BYTES equ 224
endif

;Compare an aligned block of 4 vectors with zero and keep the results in registers 1 to 4.
;SSE2: registers 1 to 4 must be 0. Registers 0 to 4 are 0 afterwards if no ZTC is found.
CompareKeep macro
ifidn SIMD_SUFFIX, <_SSE2>
  @CatStr(<pcmpeq>, %$CmpEq) xmm1, xmmword ptr [xax]
  @CatStr(<pcmpeq>, %$CmpEq) xmm2, xmmword ptr [xax + 16]
  @CatStr(<pcmpeq>, %$CmpEq) xmm3, xmmword ptr [xax + 32]
  @CatStr(<pcmpeq>, %$CmpEq) xmm4, xmmword ptr [xax + 48]
  movdqa xmm5, xmm1
  movdqa xmm0, xmm3
  por xmm5, xmm2
  por xmm0, xmm4
  por xmm5, xmm0
elseifidn SIMD_SUFFIX, <_AVX>
  @CatStr(<vpcmpeq>, %$CmpEq) xmm1, xmm0, xmmword ptr [xax]
  @CatStr(<vpcmpeq>, %$CmpEq) xmm2, xmm0, xmmword ptr [xax + 16]
  @CatStr(<vpcmpeq>, %$CmpEq) xmm3, xmm0, xmmword ptr [xax + 32]
  @CatStr(<vpcmpeq>, %$CmpEq) xmm4, xmm0, xmmword ptr [xax + 48]
  vpor xmm5, xmm1, xmm2
  vpor xmm5, xmm5, xmm3
  vpor xmm5, xmm5, xmm4
else
  @CatStr(<vpcmpeq>, %$CmpEq) ymm1, ymm0, ymmword ptr [xax]
  @CatStr(<vpcmpeq>, %$CmpEq) ymm2, ymm0, ymmword ptr [xax + 32]
  @CatStr(<vpcmpeq>, %$CmpEq) ymm3, ymm0, ymmword ptr [xax + 64]
  @CatStr(<vpcmpeq>, %$CmpEq) ymm4, ymm0, ymmword ptr [xax + 96]
  vpor ymm5, ymm1, ymm2
  vpor ymm5, ymm5, ymm3
  vpor ymm5, ymm5, ymm4
endif
endm

;edx = mask of the ZTCs in an aligned vector. SSE2: register 0 stays 0 if no ZTC is found.
AlignedMask macro Offs:req
ifidn SIMD_SUFFIX, <_SSE2>
  @CatStr(<pcmpeq>, %$CmpEq) xmm0, xmmword ptr [xax + Offs]
  pmovmskb edx, xmm0
else
  CompareWithZero 1, movdqa, [xax + Offs]
  GetMask edx, 1
endif
endm

;Collect the results of 2 compares in 1 register: 1 BYTE per WCHAR
PackMasks macro Number1:req, Number2:req
ifidn SIMD_SUFFIX, <_SSE2>
  packsswb xmm&Number1, xmm&Number2
else
  vpacksswb xmm&Number1, xmm&Number1, xmm&Number2
endif
endm

if TARGET_BITNESS eq 64
  $Limit textequ <r8>
  $Mask  textequ <r8d>
else
  $Limit textequ <ecx>
  $Mask  textequ <ecx>
endif

if TARGET_BITNESS eq 64
;rdx = mask of the ZTCs in the aligned block of 64 BYTEs. Changes r8, r9 and r10
KeepMask macro
  if @VecSize eq 16
    GetMask edx, 1
    GetMask r8d, 2
    GetMask r9d, 3
    GetMask r10d, 4
    shl r8d, 16
    shl r10d, 16
    or edx, r8d
    or r9d, r10d
    shl r9, 32
    or rdx, r9
  else
    GetMask edx, 1
    GetMask r8d, 2
    shl r8, 32
    or rdx, r8
  endif
endm

GetBlockMask macro
  CompareWithZero 1, movdqa, [rax]
  CompareWithZero 2, movdqa, [rax + @VecSize]
  if @VecSize eq 16
    CompareWithZero 3, movdqa, [rax + 32]
    CompareWithZero 4, movdqa, [rax + 48]
  endif
  KeepMask
endm
endif

GetMask macro Register:req, Number:req
ifidn SIMD_SUFFIX, <_SSE2>
  pmovmskb Register, @CatStr(<xmm>, Number)
else
  vpmovmskb Register, @CatStr(%$V, Number)
endif
endm

;Calculate the result and return. xax -> ZTC
ReturnResult macro
ifidn SIMD_SUFFIX, <_AVX2>
  vzeroupper                                            ;;Avoid AVX-SSE transition penalties
endif
if $Result ne RESULT_END
  if TARGET_BITNESS eq 32
    sub eax, [esp + 4]
  else
    sub rax, rcx
  endif
  if $Result eq RESULT_SIZE
    add eax, sizeof(CHR)
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1
  endif
endif
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endm

;Return. xax = BYTEs in front of the ZTC, Offs = BYTEs in front of the vector
ReturnIndex macro Offs:req
ifidn SIMD_SUFFIX, <_AVX2>
  vzeroupper                                            ;;Avoid AVX-SSE transition penalties
endif
if $Result eq RESULT_END
  lea xax, [xcx + xax + Offs]
elseif $Result eq RESULT_SIZE
  add eax, Offs + sizeof(CHR)
else
  if Offs ne 0
    add eax, Offs
  endif
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1
  endif
endif
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endm

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> String
  mov eax, ecx
  and eax, PAGESIZE - 1
ifidn SIMD_SUFFIX, <_SSE2>
  pxor xmm0, xmm0
else
  vpxor xmm0, xmm0, xmm0
endif
  cmp eax, PAGESIZE - 64
  ja @@PageEnd                                          ;64 BYTEs would cross the page boundary

  ;First step: 16 or 32 BYTEs
  CompareWithZero 1, movdqu, [xcx]
  GetMask eax, 1
  test eax, eax
  jz @@Next
  bsf eax, eax                                          ;BYTEs in front of the ZTC
  ReturnIndex 0

  ;Second step: the rest of the first 64 BYTEs
align ALIGN_CODE
@@Next:
if @VecSize eq 32
  CompareWithZero 1, movdqu, [xcx + 32]
  GetMask eax, 1
  test eax, eax
  jz @@Blocks
  bsf eax, eax
  ReturnIndex 32
elseif TARGET_BITNESS eq 64
  CompareWithZero 1, movdqu, [rcx + 16]
  CompareWithZero 2, movdqu, [rcx + 32]
  CompareWithZero 3, movdqu, [rcx + 48]
  GetMask eax, 1
  GetMask edx, 2
  GetMask r8d, 3
  shl edx, 16
  shl r8, 32
  or eax, edx
  or rax, r8
  jz @@Blocks
  bsf rax, rax
  ReturnIndex 16
else
  CompareWithZero 1, movdqu, [ecx + 16]
  CompareWithZero 2, movdqu, [ecx + 32]
  CompareWithZero 3, movdqu, [ecx + 48]
  GetMask eax, 1
  GetMask edx, 2
  GetMask ecx, 3
  shl edx, 16
  or eax, edx
  mov edx, eax
  or edx, ecx
  jz @@Restore
  bsf ecx, ecx
  lea ecx, [ecx + 32]
  bsf eax, eax
  cmovz eax, ecx                                        ;The first 2 vectors have priority
if $Result eq RESULT_END
  mov ecx, [esp + 4]
endif
  ReturnIndex 16
align ALIGN_CODE
@@Restore:
  mov ecx, [esp + 4]                                    ;ecx -> String
endif

  ;Aligned vectors, then aligned blocks of 4 vectors. The first ones can overlap the BYTEs that are
  ;already checked, but they never start in front of the string.
align ALIGN_CODE
@@Blocks:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  lea xax, [xcx + 64]
  and xax, -@VecSize
  @Offs = 0
repeat SINGLE_BYTES/@VecSize                            ;Medium strings: the position is known early
  AlignedMask @Offs
  test edx, edx
  jnz @CatStr(<@@Found>, %@Offs)
  @Offs = @Offs + @VecSize
endm
  add xax, SINGLE_BYTES
  and xax, -BLOCK_BYTES

  ;Blocks of 4 vectors. The results of the compares are kept to get the position quickly.
@@Start:
ifidn SIMD_SUFFIX, <_SSE2>
  pxor xmm1, xmm1
  pxor xmm2, xmm2
  pxor xmm3, xmm3
  pxor xmm4, xmm4
endif
if LOOP_TYPE eq LOOP_BOTH
  lea $Limit, [xax + LONG_BYTES]
endif
if LOOP_TYPE ne LOOP_LONG
align 16
@@KeepBlock:
  CompareKeep
  GetMask edx, 5
  add xax, BLOCK_BYTES
  test edx, edx
  if LOOP_TYPE eq LOOP_KEEP
    jz @@KeepBlock
  else
    jnz @@FoundBlock
    cmp xax, $Limit
    jb @@KeepBlock
  endif
endif
if LOOP_TYPE ne LOOP_KEEP

  ;Long strings: fewer instructions per block
align 16
@@LongBlock:
  CompareLong
  GetMask edx, 5
  add xax, BLOCK_BYTES
  test edx, edx
  jz @@LongBlock
  if LONG_KEEPS eq 0
    sub xax, BLOCK_BYTES
    CompareKeep
    add xax, BLOCK_BYTES
  endif
endif

@@FoundBlock:
  sub xax, BLOCK_BYTES
if (@VecSize eq 16) and (TARGET_STR_TYPE eq STR_TYPE_WIDE)
  PackMasks 1, 2                                        ;1 BYTE per character
  PackMasks 3, 4
  GetMask edx, 1
  GetMask $Mask, 3
  shl $Mask, 16
  or edx, $Mask
  bsf edx, edx
  lea xax, [xax + 2*xdx]                                ;xax -> ZTC
elseif TARGET_BITNESS eq 64
  KeepMask
  if @VecSize eq 32
    GetMask r8d, 3
    GetMask r9d, 4
    shl r9, 32
    or r8, r9                                           ;Last 64 BYTEs
    lea r9, [rax + 64]
    test rdx, rdx
    cmovz rdx, r8
    cmovz rax, r9
  endif
  bsf rdx, rdx
  add rax, rdx                                          ;rax -> ZTC
elseif @VecSize eq 32
  GetMask edx, 4
  bsf ecx, edx
  add ecx, 96
  GetMask edx, 3
  bsf edx, edx
  lea edx, [edx + 64]                                   ;Doesn't change the flags
  cmovnz ecx, edx                                       ;The first vector with a ZTC has priority
  GetMask edx, 2
  bsf edx, edx
  lea edx, [edx + 32]
  cmovnz ecx, edx
  GetMask edx, 1
  bsf edx, edx
  cmovnz ecx, edx
  add eax, ecx                                          ;eax -> ZTC
else
  push ebx
  GetMask edx, 1
  GetMask ecx, 2
  shl ecx, 16
  or edx, ecx                                           ;First 32 BYTEs
  GetMask ecx, 3
  GetMask ebx, 4
  shl ebx, 16
  or ecx, ebx                                           ;Last 32 BYTEs
  lea ebx, [eax + 32]
  test edx, edx
  cmovz edx, ecx
  cmovz eax, ebx
  pop ebx
  bsf edx, edx
  add eax, edx                                          ;eax -> ZTC
endif
  ReturnResult

  ;The ZTC is in one of the single vectors
  @Offs = 0
repeat SINGLE_BYTES/@VecSize
align 8
@CatStr(<@@Found>, %@Offs, <:>)
  if @Offs ne 0
    add xax, @Offs
  endif
  bsf edx, edx
  add xax, xdx                                          ;xax -> ZTC
  ReturnResult
  @Offs = @Offs + @VecSize
endm

  ;The string starts in the last 64 BYTEs of a page
align ALIGN_CODE
@@PageEnd:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@Odd
endif
if TARGET_BITNESS eq 64
  mov rax, rcx
  and rax, -64
  GetBlockMask
  shr rdx, cl                                           ;Discard the BYTEs in front of the string
  test rdx, rdx
  jz @@NextPage
  bsf rax, rdx
  ReturnIndex 0
align ALIGN_CODE
@@NextPage:
  add rax, 64                                           ;Next page
  jmp @@Start
else
  mov eax, ecx
  and eax, -@VecSize
  CompareWithZero 1, movdqa, [eax]
  GetMask edx, 1
if @VecSize eq 16
  and ecx, 15
endif
  shr edx, cl                                           ;Discard the BYTEs in front of the string
  shl edx, cl
@@:
  test edx, edx
  jnz @F
  add eax, @VecSize
  test al, 63
  jz @@Start                                            ;Next page
  CompareWithZero 1, movdqa, [eax]
  GetMask edx, 1
  jmp @B
@@:
  bsf edx, edx
  add eax, edx                                          ;eax -> ZTC
  ReturnResult
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  mov xax, xcx
@@:
  cmp WORD ptr [xax], 0
  lea xax, [xax + sizeof(CHR)]
  jne @B
  sub xax, sizeof(CHR)
  ReturnResult
endif
ProcName endp

OPTION PROC:DEFAULT
