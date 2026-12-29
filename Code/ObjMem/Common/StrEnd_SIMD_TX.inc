; ==================================================================================================
; Title:      StrEnd_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces the separate sources of StrEnd and StrSize.
;               - StrLength, StrSize and StrEnd for SSE2, AVX and AVX2. The including file must
;                 define ProcName, SIMD_SUFFIX and $Result (RESULT_LENGTH, RESULT_SIZE, RESULT_END).
;               - Character and bitness neutral code.
;               - The first 16 or 32 BYTEs are checked at once, then 4 aligned blocks, then blocks
;                 of 4 vectors.
;               - Page safe: the loads are aligned or don't cross a page boundary.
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
    sub rax, r8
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
  cmp eax, PAGESIZE - @VecSize
  ja @@PageEnd                                          ;The block would cross the page boundary
  CompareWithZero 1, movdqu, [xcx]
  GetMask eax, 1
  test eax, eax
  jz @@Next
  bsf eax, eax                                          ;BYTEs in front of the ZTC
@@FoundFirst:
ifidn SIMD_SUFFIX, <_AVX2>
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
endif
if $Result eq RESULT_END
  add xax, xcx
elseif $Result eq RESULT_SIZE
  add eax, sizeof(CHR)
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr eax, 1
endif
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

align ALIGN_CODE
@@Next:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
@@NextAligned:
if $Result ne RESULT_END
  ??mov r8, rcx                                         ;r8 -> String
endif
  lea xax, [xcx + @VecSize]
  and xax, -@VecSize                                    ;xax -> next aligned block
repeat 3
  CompareWithZero 1, movdqa, [xax]
  GetMask ecx, 1
  test ecx, ecx
  jnz @@Found
  add xax, @VecSize
endm
  CompareWithZero 1, movdqa, [xax]
  GetMask ecx, 1
  test ecx, ecx
  jnz @@Found

  ;Blocks of 4 vectors. They are aligned, so each one lies in a single page. The first one can start
  ;before the current position, but not before the string.
  add xax, @VecSize
  and xax, -4*@VecSize
align ALIGN_CODE
@@Block:
  CompareWithZero 1, movdqa, [xax]
  CompareWithZero 2, movdqa, [xax + @VecSize]
  CompareWithZero 3, movdqa, [xax + 2*@VecSize]
  CompareWithZero 4, movdqa, [xax + 3*@VecSize]
ifidn SIMD_SUFFIX, <_SSE2>
  movdqa xmm5, xmm3
  por xmm5, xmm4
  por xmm5, xmm1
  por xmm5, xmm2
else
  vpor @CatStr(%$V, 5), @CatStr(%$V, 1), @CatStr(%$V, 2)
  vpor @CatStr(%$V, 5), @CatStr(%$V, 5), @CatStr(%$V, 3)
  vpor @CatStr(%$V, 5), @CatStr(%$V, 5), @CatStr(%$V, 4)
endif
  sub xax, -4*@VecSize
  GetMask ecx, 5
  test ecx, ecx
  jz @@Block

  add xax, -4*@VecSize
  ;Combine the masks, the position of the ZTC is hardly predictable
if (TARGET_BITNESS eq 64) and (@VecSize eq 16)
  GetMask ecx, 1
  GetMask edx, 2
  GetMask r9d, 3
  GetMask r10d, 4
  shl edx, 16
  shl r10d, 16
  or ecx, edx
  or r9d, r10d
  shl r9, 32
  or rcx, r9
  bsf rcx, rcx
  add rax, rcx                                          ;rax -> ZTC
  ReturnResult
elseif TARGET_BITNESS eq 64
  GetMask ecx, 1
  GetMask edx, 2
  shl rdx, 32
  or rcx, rdx
  jnz @F
  add rax, 2*@VecSize
  GetMask ecx, 3
  GetMask edx, 4
  shl rdx, 32
  or rcx, rdx
@@:
  bsf rcx, rcx
  add rax, rcx                                          ;rax -> ZTC
  ReturnResult
elseif @VecSize eq 16
  GetMask ecx, 1
  GetMask edx, 2
  shl edx, 16
  or ecx, edx
  jnz @@Found
  add eax, 2*@VecSize
  GetMask ecx, 3
  GetMask edx, 4
  shl edx, 16
  or ecx, edx
else
  GetMask ecx, 1
  test ecx, ecx
  jnz @@Found
  add eax, @VecSize
  GetMask ecx, 2
  test ecx, ecx
  jnz @@Found
  add eax, @VecSize
  GetMask ecx, 3
  test ecx, ecx
  jnz @@Found
  add eax, @VecSize
  GetMask ecx, 4
endif
@@Found:
  bsf ecx, ecx
  add xax, xcx                                          ;xax -> ZTC
  ReturnResult

align ALIGN_CODE
@@PageEnd:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@OddStart
endif
  mov xax, xcx
  and xax, -@VecSize
  CompareWithZero 1, movdqa, [xax]
  GetMask eax, 1
if @VecSize eq 16
  shl eax, 16                                           ;Bit 4 of the address is always set here
endif
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  jmp @@FoundFirst

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
@@OddStart:
if $Result ne RESULT_END
  ??mov r8, rcx                                         ;r8 -> String
endif
  lea xax, [xcx - sizeof(CHR)]
@@:
  add xax, sizeof(CHR)
  cmp WORD ptr [xax], 0
  jne @B
  ReturnResult
endif
ProcName endp

OPTION PROC:DEFAULT
