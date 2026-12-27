; ==================================================================================================
; Title:      MemComp_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Blocks up to 32 BYTEs are loaded at once and the BYTEs that don't belong to them
;                 are masked out. Larger blocks are compared with 4 overlapping XMMWORDs, from
;                 65 BYTEs on in a loop with 64 BYTEs per iteration.
;               - Page safe: only BYTEs that belong to the blocks are read. Blocks up to 32 BYTEs
;                 are the exception, but there the loads don't cross a page boundary.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  MemComp_SSE2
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
MemComp_SSE2 proc pMemBlock1:POINTER, pMemBlock2:POINTER, dCount:DWORD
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
  movdqu xmm0, xmmword ptr [xcx]
  movdqu xmm1, xmmword ptr [xdx]
  pcmpeqb xmm0, xmm1
  movdqu xmm2, xmmword ptr [xcx + 16]
  movdqu xmm3, xmmword ptr [xdx + 16]
  pcmpeqb xmm2, xmm3
  mov ecx, 32
  sub ecx, eax                                          ;ecx = number of BYTEs to ignore
  pmovmskb eax, xmm0
  pmovmskb edx, xmm2
  shl edx, 16
  or eax, edx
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
  movdqu xmm0, xmmword ptr [xcx]
  movdqu xmm4, xmmword ptr [xdx]
  pcmpeqb xmm0, xmm4
  movdqu xmm1, xmmword ptr [xcx + 16]
  movdqu xmm4, xmmword ptr [xdx + 16]
  pcmpeqb xmm1, xmm4
  movdqu xmm2, xmmword ptr [xcx + xax - 32]
  movdqu xmm4, xmmword ptr [xdx + xax - 32]
  pcmpeqb xmm2, xmm4
  movdqu xmm3, xmmword ptr [xcx + xax - 16]
  movdqu xmm4, xmmword ptr [xdx + xax - 16]
  pcmpeqb xmm3, xmm4
  pand xmm0, xmm1
  pand xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above64:
  movdqu xmm0, xmmword ptr [xcx]
  movdqu xmm1, xmmword ptr [xdx]
  pcmpeqb xmm0, xmm1
if TARGET_BITNESS eq 32
  lea eax, [ecx + eax - 64]
  mov [esp + 12], eax                                   ;-> last 64 BYTEs of MemBlock1
  $Last textequ <DWORD ptr [esp + 12]>
else
  lea r8, [rcx + rax - 64]                              ;r8 -> last 64 BYTEs of MemBlock1
  $Last textequ <r8>
endif
  pmovmskb eax, xmm0
  cmp eax, 0FFFFh
  jne @@Different                                       ;Often the blocks differ at the beginning
  sub xdx, xcx                                          ;xdx = distance between the blocks
  add xcx, 16
  and xcx, -16                                          ;xcx -> next aligned XMMWORD of MemBlock1
  cmp xcx, $Last
  jae @@Last

align ALIGN_CODE
@@Block:
  movdqu xmm0, xmmword ptr [xcx + xdx]
  pcmpeqb xmm0, xmmword ptr [xcx]
  movdqu xmm1, xmmword ptr [xcx + xdx + 16]
  pcmpeqb xmm1, xmmword ptr [xcx + 16]
  movdqu xmm2, xmmword ptr [xcx + xdx + 32]
  pcmpeqb xmm2, xmmword ptr [xcx + 32]
  movdqu xmm3, xmmword ptr [xcx + xdx + 48]
  pcmpeqb xmm3, xmmword ptr [xcx + 48]
  pand xmm0, xmm1
  pand xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
  cmp eax, 0FFFFh
  jne @@Different
  add xcx, 64
  cmp xcx, $Last
  jb @@Block

@@Last:                                                 ;The last 64 BYTEs, they may overlap
  mov xcx, $Last
  movdqu xmm0, xmmword ptr [xcx + xdx]
  movdqu xmm4, xmmword ptr [xcx]
  pcmpeqb xmm0, xmm4
  movdqu xmm1, xmmword ptr [xcx + xdx + 16]
  movdqu xmm4, xmmword ptr [xcx + 16]
  pcmpeqb xmm1, xmm4
  movdqu xmm2, xmmword ptr [xcx + xdx + 32]
  movdqu xmm4, xmmword ptr [xcx + 32]
  pcmpeqb xmm2, xmm4
  movdqu xmm3, xmmword ptr [xcx + xdx + 48]
  movdqu xmm4, xmmword ptr [xcx + 48]
  pcmpeqb xmm3, xmm4
  pand xmm0, xmm1
  pand xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;eax = 0 if all BYTEs are equal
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
  movdqu xmm0, xmmword ptr [xcx]
  movdqu xmm1, xmmword ptr [xdx]
  pcmpeqb xmm0, xmm1
  movdqu xmm2, xmmword ptr [xcx + xax - 16]
  movdqu xmm3, xmmword ptr [xdx + xax - 16]
  pcmpeqb xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;eax = 0 if all BYTEs are equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
@@:
  cmp eax, 8
  jb @F
  movq xmm0, QWORD ptr [xcx]
  movq xmm1, QWORD ptr [xdx]
  movq xmm2, QWORD ptr [xcx + xax - 8]
  movq xmm3, QWORD ptr [xdx + xax - 8]
  pcmpeqb xmm0, xmm1
  pcmpeqb xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
  xor eax, 0FFFFh                                       ;The unused upper QWORDs are always equal
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
@@:
  cmp eax, 4
  jb @F
  movd xmm0, DWORD ptr [xcx]
  movd xmm1, DWORD ptr [xdx]
  movd xmm2, DWORD ptr [xcx + xax - 4]
  movd xmm3, DWORD ptr [xdx + xax - 4]
  pcmpeqb xmm0, xmm1
  pcmpeqb xmm2, xmm3
  pand xmm0, xmm2
  pmovmskb eax, xmm0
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
MemComp_SSE2 endp

OPTION PROC:DEFAULT
