; ==================================================================================================
; Title:      MemComp_AVX2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Blocks up to 32 BYTEs are loaded at once and the BYTEs that don't belong to them
;                 are masked out. Larger blocks are compared with 2 or 4 overlapping YMMWORDs, from
;                 129 BYTEs on in a loop with 128 BYTEs per iteration.
;               - Page safe: only BYTEs that belong to the blocks are read. Blocks up to 32 BYTEs
;                 are the exception, but there the loads don't cross a page boundary.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  MemComp_AVX2
; Purpose:    Compare 2 memory blocks.
;             Both memory blocks must be at least as large as the number of BYTEs to compare,
;             otherwise a fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to compare.
; Return:     If MemBlock1 != MemBlock2, then eax <> 0.
;             If MemBlock1 == MemBlock2, then eax = 0.
; Note:       The value of eax does not tell which block is greater nor where the difference is.

OPTION PROC:NONE

.code
align ALIGN_CODE
MemComp_AVX2 proc pMemBlock1:POINTER, pMemBlock2:POINTER, dCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> MemBlock1
  ?mov edx, [esp + 8]                                   ;xdx -> MemBlock2
  ?mov eax, [esp + 12]                                  ;eax = dCount
  ??mov eax, r8d
  cmp xcx, xdx
  je @@Equal                                            ;The memory is not accessed
  cmp eax, 32
  ja @@Above32
  test eax, eax
  jz @@Exit                                             ;Nothing to compare: eax = 0
if TARGET_BITNESS eq 32
  and ecx, PAGESIZE - 1
  and edx, PAGESIZE - 1
  cmp ecx, PAGESIZE - 32
  ja @@PageEnd                                          ;32 BYTEs would cross the page boundary
  cmp edx, PAGESIZE - 32
  ja @@PageEnd
  mov ecx, [esp + 4]
  mov edx, [esp + 8]
else
  mov r9d, ecx
  mov r10d, edx
  and r9d, PAGESIZE - 1
  and r10d, PAGESIZE - 1
  cmp r9d, PAGESIZE - 32
  ja @@PageEnd                                          ;32 BYTEs would cross the page boundary
  cmp r10d, PAGESIZE - 32
  ja @@PageEnd
endif
  vmovdqu ymm0, ymmword ptr [xcx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xdx]
  mov ecx, 32
  sub ecx, eax                                          ;ecx = number of BYTEs to ignore
  vpmovmskb eax, ymm0
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  not eax                                               ;Bits of the different BYTEs
  shl eax, cl                                           ;Discard the BYTEs behind the blocks
@@Exit:
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above32:
  cmp eax, 64
  ja @@Above64
  vmovdqu ymm0, ymmword ptr [xcx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xdx]
  vmovdqu ymm1, ymmword ptr [xcx + xax - 32]
  vpcmpeqb ymm1, ymm1, ymmword ptr [xdx + xax - 32]
  vpand ymm0, ymm0, ymm1
  vpmovmskb eax, ymm0
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  not eax                                               ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above64:
  cmp eax, 128
  ja @@Above128
  vmovdqu ymm0, ymmword ptr [xcx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xdx]
  vmovdqu ymm1, ymmword ptr [xcx + 32]
  vpcmpeqb ymm1, ymm1, ymmword ptr [xdx + 32]
  vmovdqu ymm2, ymmword ptr [xcx + xax - 64]
  vpcmpeqb ymm2, ymm2, ymmword ptr [xdx + xax - 64]
  vmovdqu ymm3, ymmword ptr [xcx + xax - 32]
  vpcmpeqb ymm3, ymm3, ymmword ptr [xdx + xax - 32]
  vpand ymm0, ymm0, ymm1
  vpand ymm2, ymm2, ymm3
  vpand ymm0, ymm0, ymm2
  vpmovmskb eax, ymm0
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  not eax                                               ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above128:
  vmovdqu ymm0, ymmword ptr [xcx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xdx]
if TARGET_BITNESS eq 32
  lea eax, [ecx + eax - 128]
  mov [esp + 12], eax                                   ;-> last 128 BYTEs of MemBlock1
  $Last textequ <DWORD ptr [esp + 12]>
else
  lea r8, [rcx + rax - 128]                             ;r8 -> last 128 BYTEs of MemBlock1
  $Last textequ <r8>
endif
  vpmovmskb eax, ymm0
  cmp eax, -1
  jne @@Different                                       ;Often the blocks differ at the beginning
  sub xdx, xcx                                          ;xdx = distance between the blocks
  add xcx, 32
  and xcx, -32                                          ;xcx -> next aligned YMMWORD of MemBlock1
  cmp xcx, $Last
  jae @@Last

align ALIGN_CODE
@@Block:
  vmovdqu ymm0, ymmword ptr [xcx + xdx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xcx]
  vmovdqu ymm1, ymmword ptr [xcx + xdx + 32]
  vpcmpeqb ymm1, ymm1, ymmword ptr [xcx + 32]
  vmovdqu ymm2, ymmword ptr [xcx + xdx + 64]
  vpcmpeqb ymm2, ymm2, ymmword ptr [xcx + 64]
  vmovdqu ymm3, ymmword ptr [xcx + xdx + 96]
  vpcmpeqb ymm3, ymm3, ymmword ptr [xcx + 96]
  vpand ymm0, ymm0, ymm1
  vpand ymm2, ymm2, ymm3
  vpand ymm0, ymm0, ymm2
  vpmovmskb eax, ymm0
  cmp eax, -1
  jne @@Different
  add xcx, 128
  cmp xcx, $Last
  jb @@Block

@@Last:                                                 ;The last 128 BYTEs, they may overlap
  mov xcx, $Last
  vmovdqu ymm0, ymmword ptr [xcx + xdx]
  vpcmpeqb ymm0, ymm0, ymmword ptr [xcx]
  vmovdqu ymm1, ymmword ptr [xcx + xdx + 32]
  vpcmpeqb ymm1, ymm1, ymmword ptr [xcx + 32]
  vmovdqu ymm2, ymmword ptr [xcx + xdx + 64]
  vpcmpeqb ymm2, ymm2, ymmword ptr [xcx + 64]
  vmovdqu ymm3, ymmword ptr [xcx + xdx + 96]
  vpcmpeqb ymm3, ymm3, ymmword ptr [xcx + 96]
  vpand ymm0, ymm0, ymm1
  vpand ymm2, ymm2, ymm3
  vpand ymm0, ymm0, ymm2
  vpmovmskb eax, ymm0
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  not eax                                               ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

@@Equal:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

@@Different:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  mov eax, 1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@PageEnd:                                              ;1 .. 32 BYTEs, only these are read
  ?mov ecx, [esp + 4]
  ?mov edx, [esp + 8]
  cmp eax, 16
  jb @F
  vmovdqu xmm0, xmmword ptr [xcx]
  vpcmpeqb xmm0, xmm0, xmmword ptr [xdx]
  vmovdqu xmm2, xmmword ptr [xcx + xax - 16]
  vpcmpeqb xmm2, xmm2, xmmword ptr [xdx + xax - 16]
  vpand xmm0, xmm0, xmm2
  vpmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
@@:
  cmp eax, 8
  jb @F
  vmovq xmm0, QWORD ptr [xcx]
  vmovq xmm1, QWORD ptr [xdx]
  vmovq xmm2, QWORD ptr [xcx + xax - 8]
  vmovq xmm3, QWORD ptr [xdx + xax - 8]
  vpcmpeqb xmm0, xmm0, xmm1
  vpcmpeqb xmm2, xmm2, xmm3
  vpand xmm0, xmm0, xmm2
  vpmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;The unused upper QWORDs are always equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
@@:
  cmp eax, 4
  jb @F
  vmovd xmm0, DWORD ptr [xcx]
  vmovd xmm1, DWORD ptr [xdx]
  vmovd xmm2, DWORD ptr [xcx + xax - 4]
  vmovd xmm3, DWORD ptr [xdx + xax - 4]
  vpcmpeqb xmm0, xmm0, xmm1
  vpcmpeqb xmm2, xmm2, xmm3
  vpand xmm0, xmm0, xmm2
  vpmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;The unused upper DWORDs are always equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
@@:
  dec eax                                               ;1 .. 3 BYTEs, starting with the last one
if TARGET_BITNESS eq 32
  push ebx
@@:
  mov bl, [ecx + eax]
  cmp bl, [edx + eax]
  jne @F
  dec eax
  jns @B
@@:
  pop ebx
  inc eax                                               ;eax = 0 if all BYTEs are equal
  ret 12
else
@@:
  mov r9b, [rcx + rax]
  cmp r9b, [rdx + rax]
  jne @F
  dec eax
  jns @B
@@:
  inc eax                                               ;eax = 0 if all BYTEs are equal
  ret
endif
MemComp_AVX2 endp

OPTION PROC:DEFAULT
