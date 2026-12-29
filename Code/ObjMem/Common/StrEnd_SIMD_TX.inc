; ==================================================================================================
; Title:      StrEnd_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces the separate sources of StrEnd and StrSize.
;               - StrLength, StrSize and StrEnd for SSE2, AVX and AVX2. The including file must
;                 define ProcName, SIMD_SUFFIX and $Result (RESULT_LENGTH, RESULT_SIZE, RESULT_END).
;               - Character and bitness neutral code.
;               - The first 64 BYTEs are checked in 2 steps, then single vectors, finally aligned
;                 blocks of 64 BYTEs.
;               - Page safe: the loads are aligned or don't cross a page boundary.
;             Version C.1.1, December 2026
;               - Fewer jumps that are hard to predict, short test for long strings.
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

;Compare the characters of an aligned block of 64 BYTEs with zero. Register 5 <> 0: ZTC found.
CompareBlock macro
ifidn SIMD_SUFFIX, <_SSE2>
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    movdqa xmm5, xmmword ptr [xax]
    pminub xmm5, xmmword ptr [xax + 16]
    pminub xmm5, xmmword ptr [xax + 32]
    pminub xmm5, xmmword ptr [xax + 48]
    pcmpeqb xmm5, xmm0
  else
    movdqa xmm5, xmmword ptr [xax]                      ;;SSE2 has no pminuw
    movdqa xmm1, xmmword ptr [xax + 16]
    movdqa xmm2, xmmword ptr [xax + 32]
    movdqa xmm3, xmmword ptr [xax + 48]
    pcmpeqw xmm5, xmm0
    pcmpeqw xmm1, xmm0
    pcmpeqw xmm2, xmm0
    pcmpeqw xmm3, xmm0
    por xmm5, xmm1
    por xmm2, xmm3
    por xmm5, xmm2
  endif
elseifidn SIMD_SUFFIX, <_AVX>
  vmovdqa xmm5, xmmword ptr [xax]
  vmovdqa xmm4, xmmword ptr [xax + 32]
  @CatStr(<vpminu>, %$CmpEq) xmm5, xmm5, xmmword ptr [xax + 16]
  @CatStr(<vpminu>, %$CmpEq) xmm4, xmm4, xmmword ptr [xax + 48]
  @CatStr(<vpminu>, %$CmpEq) xmm5, xmm5, xmm4
  @CatStr(<vpcmpeq>, %$CmpEq) xmm5, xmm5, xmm0
else
  vmovdqa ymm5, ymmword ptr [xax]
  @CatStr(<vpminu>, %$CmpEq) ymm5, ymm5, ymmword ptr [xax + 32]
  @CatStr(<vpcmpeq>, %$CmpEq) ymm5, ymm5, ymm0
endif
endm

if TARGET_BITNESS eq 64
;rdx = mask of the ZTCs in the aligned block of 64 BYTEs. Changes r8, r9 and r10
GetBlockMask macro
  CompareWithZero 1, movdqa, [rax]
  CompareWithZero 2, movdqa, [rax + @VecSize]
  if @VecSize eq 16
    CompareWithZero 3, movdqa, [rax + 32]
    CompareWithZero 4, movdqa, [rax + 48]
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
  shl edx, 16
  or eax, edx
  jz @F
  bsf eax, eax
  ReturnIndex 16
@@:
  GetMask eax, 3
  test eax, eax
  jz @@Blocks
  bsf eax, eax
  ReturnIndex 48
endif

  ;Aligned vectors, then aligned blocks of 64 BYTEs. The first ones can overlap the BYTEs that are
  ;already checked, but they never start in front of the string.
align ALIGN_CODE
@@Blocks:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  lea xax, [xcx + 64]
  and xax, -@VecSize
repeat 224/@VecSize                                     ;Medium strings: the position is known early
  CompareWithZero 1, movdqa, [xax]
  GetMask edx, 1
  test edx, edx
  jnz @@FoundMask
  add xax, @VecSize
endm
  and xax, -64
  jmp @@Block
align ALIGN_CODE
@@NextBlock:
  add xax, 64
@@Block:
  CompareBlock
  GetMask edx, 5
  test edx, edx
  jz @@NextBlock

if TARGET_BITNESS eq 64
  GetBlockMask
@@FoundMask:
  bsf rdx, rdx
  add rax, rdx                                          ;rax -> ZTC
  ReturnResult
else
  CompareWithZero 1, movdqa, [eax]
if @VecSize eq 16
  CompareWithZero 2, movdqa, [eax + 16]
  GetMask ecx, 1
  GetMask edx, 2
  shl edx, 16
  or edx, ecx
else
  GetMask edx, 1
endif
  test edx, edx
  jnz @@FoundMask
  add eax, 32
  CompareWithZero 1, movdqa, [eax]
if @VecSize eq 16
  CompareWithZero 2, movdqa, [eax + 16]
  GetMask ecx, 1
  GetMask edx, 2
  shl edx, 16
  or edx, ecx
else
  GetMask edx, 1
endif
@@FoundMask:
  bsf edx, edx
  add eax, edx                                          ;eax -> ZTC
  ReturnResult
endif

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
  jz @@NextBlock
  bsf rax, rdx
  ReturnIndex 0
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
  jz @@Block                                            ;Next page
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
