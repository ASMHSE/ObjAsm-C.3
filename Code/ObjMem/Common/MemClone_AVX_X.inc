; ==================================================================================================
; Title:      MemClone_AVX_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Combines the AVX block copies (small and medium sizes) with the string
;                 instruction of MemClone (large blocks). See the table below.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
;               - Only AVX instructions are used, AVX2 is not required.
;               - Overlapping blocks are only allowed if the destination starts at or below the
;                 source. StrLTrim and others need this to work in place. Such blocks are always
;                 copied forward.
; ==================================================================================================

;   Size [BYTE]                      Method
;   -------------------------------  ---------------------------------------------------------------
;   0                                Nothing to do
;   1                                BYTE
;   2 .. 3                           2 overlapping WORDs
;   4 .. 7                           2 overlapping DWORDs
;   8 .. 16                          2 overlapping QWORDs
;   17 .. 32                         2 overlapping XMMWORDs
;   33 .. 64                         2 overlapping YMMWORDs
;   65 .. 128                        4 overlapping YMMWORDs
;   129 .. 256                       Loop, 2 YMMWORDs per iteration, aligned destination
;   257 .. MC_AVX_REP_MIN - 1        Loop, 4 YMMWORDs per iteration, aligned destination
;   MC_AVX_REP_MIN .. _NT_MIN - 1    rep movs, exceptionally the loop (see below)
;   MC_AVX_NT_MIN ..                 Loop with non-temporal stores
;
;   The limits apply to the BYTEs that remain after the destination has been aligned.
;   They were measured on an i7-4770K (Haswell, L1D = 32 KB, L3 = 8 MB).
;
;   rep movs is only used if source and destination are equally aligned (modulo 8). With other
;   alignments it is faster than the loop on Haswell, but much slower on newer CPUs (Xeon).
;   It is also slow if the destination starts 1..31 BYTEs above the source modulo 4 KB, probably
;   since the CPU then assumes that the blocks overlap. In these cases the loop is used.

MC_AVX_REP_MIN      equ 4000h                           ;16 KB = half of the L1 data cache
MC_AVX_NT_MIN       equ 400000h                         ;4 MB = half of the L3 cache

; --------------------------------------------------------------------------------------------------
; Procedure:  MemClone_AVX
; Purpose:    Copy a memory block from a source to a destination buffer.
;             Overlapping blocks are only allowed if the destination starts at or below the source.
;             Destination buffer must be at least as large as number of BYTEs to copy, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source buffer.
;             Arg3: Number of BYTEs to copy.
; Return:     eax = Number of copied BYTEs.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstMem:POINTER, pSrcMem:POINTER, dCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov edx, [esp + 8]                                   ;xdx -> SrcMem
  ?mov eax, [esp + 12]                                  ;eax = dCount
  ??mov eax, r8d                                        ;rax = dCount, zero extended
  cmp eax, 16
  ja @@Above16
  cmp eax, 8
  jae @@Size8to16
  cmp eax, 4
  jae @@Size4to7
  cmp eax, 1
  ja @@Size2to3
  jb @@Exit
  movzx edx, BYTE ptr [xdx]
  mov BYTE ptr [xcx], dl
@@Exit:
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Size2to3:
  vpinsrw xmm0, xmm0, WORD ptr [xdx + xax - 2], 0
  movzx edx, WORD ptr [xdx]
  mov WORD ptr [xcx], dx
  vmovd edx, xmm0
  mov WORD ptr [xcx + xax - 2], dx
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Size4to7:
  vmovd xmm0, DWORD ptr [xdx]
  vmovd xmm1, DWORD ptr [xdx + xax - 4]
  vmovd DWORD ptr [xcx], xmm0
  vmovd DWORD ptr [xcx + xax - 4], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Size8to16:
  vmovq xmm0, QWORD ptr [xdx]
  vmovq xmm1, QWORD ptr [xdx + xax - 8]
  vmovq QWORD ptr [xcx], xmm0
  vmovq QWORD ptr [xcx + xax - 8], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above16:
  cmp eax, 32
  ja @@Above32
  vmovdqu xmm0, xmmword ptr [xdx]
  vmovdqu xmm1, xmmword ptr [xdx + xax - 16]
  vmovdqu xmmword ptr [xcx], xmm0
  vmovdqu xmmword ptr [xcx + xax - 16], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above32:
  vmovdqu ymm0, ymmword ptr [xdx]                       ;Head
  vmovdqu ymm1, ymmword ptr [xdx + xax - 32]            ;Tail
  cmp eax, 128
  ja @@Above128
  cmp eax, 64
  jbe @F
  vmovdqu ymm2, ymmword ptr [xdx + 32]
  vmovdqu ymm3, ymmword ptr [xdx + xax - 64]
  vmovdqu ymmword ptr [xcx + 32], ymm2
  vmovdqu ymmword ptr [xcx + xax - 64], ymm3
@@:
  vmovdqu ymmword ptr [xcx], ymm0
  vmovdqu ymmword ptr [xcx + xax - 32], ymm1
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above128:
  ;Copy the head and advance both pointers by 1..32 BYTEs up to an aligned destination address
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  cmp xdx, xax                                          ;0 .. dCount - 1 => blocks overlap
  jb @@Overlap
  vmovdqu ymmword ptr [xcx], ymm0
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, 32
  and xcx, -32                                          ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;eax = remaining BYTEs, at least 97
  add xdx, xcx                                          ;xdx -> SrcMem
  cmp eax, 256
  ja @@Above256
  sub xax, 64

align ALIGN_CODE
@@Loop64:
  vmovdqu ymm2, ymmword ptr [xdx]
  vmovdqu ymm3, ymmword ptr [xdx + 32]
  add xdx, 64
  vmovdqa ymmword ptr [xcx], ymm2
  vmovdqa ymmword ptr [xcx + 32], ymm3
  add xcx, 64
  sub xax, 64
  ja @@Loop64

  ;Here is -64 < xax <= 0. Copy the last 64 BYTEs, they overlap the BYTEs already copied
  vmovdqu ymm2, ymmword ptr [xdx + xax]
  vmovdqu ymmword ptr [xcx + xax], ymm2
  vmovdqu ymmword ptr [xcx + xax + 32], ymm1
  vzeroupper
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dCount
  ret 12
else
  mov eax, r8d                                          ;eax = dCount
  ret
endif

align ALIGN_CODE
@@Above256:
  cmp eax, MC_AVX_REP_MIN
  jae @@Large
@@Medium:
  sub xax, 128

align ALIGN_CODE
@@Loop128:
  vmovdqu ymm2, ymmword ptr [xdx]
  vmovdqu ymm3, ymmword ptr [xdx + 32]
  vmovdqu ymm4, ymmword ptr [xdx + 64]
  vmovdqu ymm5, ymmword ptr [xdx + 96]
  sub xdx, -128
  vmovdqa ymmword ptr [xcx], ymm2
  vmovdqa ymmword ptr [xcx + 32], ymm3
  vmovdqa ymmword ptr [xcx + 64], ymm4
  vmovdqa ymmword ptr [xcx + 96], ymm5
  sub xcx, -128
  sub xax, 128
  ja @@Loop128

@@Tail128:
  ;Here is -128 < xax <= 0. Copy the last 128 BYTEs, they overlap the BYTEs already copied
  vmovdqu ymm2, ymmword ptr [xdx + xax]
  vmovdqu ymm3, ymmword ptr [xdx + xax + 32]
  vmovdqu ymm4, ymmword ptr [xdx + xax + 64]
  vmovdqu ymmword ptr [xcx + xax], ymm2
  vmovdqu ymmword ptr [xcx + xax + 32], ymm3
  vmovdqu ymmword ptr [xcx + xax + 64], ymm4
  vmovdqu ymmword ptr [xcx + xax + 96], ymm1
  vzeroupper
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dCount
  ret 12
else
  mov eax, r8d                                          ;eax = dCount
  ret
endif

align ALIGN_CODE
@@Large:
  cmp eax, MC_AVX_NT_MIN
  jae @@Huge
  test edx, 7                                           ;Unaligned source => loop
  jnz @@Medium
if TARGET_BITNESS eq 32
  push edi
  mov edi, ecx
  sub edi, edx
  dec edi                                               ;0..30: DstMem is 1..31 BYTEs above SrcMem
  and edi, 0FFFh                                        ;  regarding only the offsets in a page
  cmp edi, 31
  pop edi                                               ;Flags are not changed
else
  mov r9d, ecx
  sub r9d, edx
  dec r9d                                               ;0..30: DstMem is 1..31 BYTEs above SrcMem
  and r9d, 0FFFh                                        ;  regarding only the offsets in a page
  cmp r9d, 31
endif
  jb @@Medium
if TARGET_BITNESS eq 32
  push edi
  push esi
else
  mov r9, rdi                                           ;Preserve rdi and rsi
  mov r10, rsi
endif
  mov xdi, xcx
  mov xsi, xdx
  lea xdx, [xcx + xax - 32]                             ;xdx -> Last 32 BYTEs of DstMem
  mov ecx, eax
if TARGET_BITNESS eq 32
  shr ecx, 2
  rep movsd
  pop esi
  pop edi
  vmovdqu ymmword ptr [edx], ymm1                       ;Tail, loaded at @@Above32
  vzeroupper
  mov eax, [esp + 12]                                   ;eax = dCount
  ret 12
else
  shr ecx, 3
  rep movsq
  mov rsi, r10
  mov rdi, r9
  vmovdqu ymmword ptr [rdx], ymm1                       ;Tail, loaded at @@Above32
  vzeroupper
  mov eax, r8d                                          ;eax = dCount
  ret
endif

align ALIGN_CODE
@@Huge:
  sub xax, 128

align ALIGN_CODE
@@LoopNT:
  vmovdqu ymm2, ymmword ptr [xdx]
  vmovdqu ymm3, ymmword ptr [xdx + 32]
  vmovdqu ymm4, ymmword ptr [xdx + 64]
  vmovdqu ymm5, ymmword ptr [xdx + 96]
  sub xdx, -128
  vmovntdq ymmword ptr [xcx], ymm2
  vmovntdq ymmword ptr [xcx + 32], ymm3
  vmovntdq ymmword ptr [xcx + 64], ymm4
  vmovntdq ymmword ptr [xcx + 96], ymm5
  sub xcx, -128
  sub xax, 128
  ja @@LoopNT
  sfence                                                ;Make the non-temporal stores visible
  jmp @@Tail128

align ALIGN_CODE
@@Overlap:
  ;The destination starts at or below the source and the blocks overlap => copy strictly forward
  add xdx, xcx                                          ;xdx -> SrcMem
  vzeroupper
if TARGET_BITNESS eq 32
  push edi
  push esi
  mov edi, ecx
  mov esi, edx
  mov ecx, eax
  shr ecx, 2
  rep movsd
  mov ecx, eax
  and ecx, 3
  rep movsb
  pop esi
  pop edi
  ret 12
else
  mov r9, rdi                                           ;Preserve rdi and rsi
  mov r10, rsi
  mov rdi, rcx
  mov rsi, rdx
  mov ecx, eax
  shr ecx, 3
  rep movsq
  mov ecx, eax
  and ecx, 7
  rep movsb
  mov rsi, r10
  mov rdi, r9
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
