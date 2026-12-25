; ==================================================================================================
; Title:      MemClone_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Combines the SSE2 block copies (small and medium sizes) with the string
;                 instruction of MemClone (large blocks). See the table below.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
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
;   33 .. 64                         4 overlapping XMMWORDs
;   65 .. 96                         6 overlapping XMMWORDs
;   97 .. MC_SSE2_REP_MIN - 1        Loop, 4 XMMWORDs per iteration, aligned destination
;   MC_SSE2_REP_MIN .. _NT_MIN - 1   rep movs, exceptionally the loop (see below)
;   MC_SSE2_NT_MIN ..                Loop with non-temporal stores
;
;   The limits apply to the BYTEs that remain after the destination has been aligned.
;   They were measured on an i7-4770K (Haswell, L1D = 32 KB, L3 = 8 MB).
;
;   rep movs is only used if source and destination are equally aligned (modulo 8). With other
;   alignments it is faster than the loop on Haswell, but much slower on newer CPUs (Xeon).
;   It is also slow if the destination starts 1..31 BYTEs above the source modulo 4 KB, probably
;   since the CPU then assumes that the blocks overlap. In these cases the loop is used.

MC_SSE2_REP_MIN     equ 800h                            ;2 KB
MC_SSE2_NT_MIN      equ 400000h                         ;4 MB = half of the L3 cache

; --------------------------------------------------------------------------------------------------
; Procedure:  MemClone_SSE2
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
  pinsrw xmm0, WORD ptr [xdx + xax - 2], 0
  movzx edx, WORD ptr [xdx]
  mov WORD ptr [xcx], dx
  movd edx, xmm0
  mov WORD ptr [xcx + xax - 2], dx
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Size4to7:
  movd xmm0, DWORD ptr [xdx]
  movd xmm1, DWORD ptr [xdx + xax - 4]
  movd DWORD ptr [xcx], xmm0
  movd DWORD ptr [xcx + xax - 4], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Size8to16:
  movq xmm0, QWORD ptr [xdx]
  movq xmm1, QWORD ptr [xdx + xax - 8]
  movq QWORD ptr [xcx], xmm0
  movq QWORD ptr [xcx + xax - 8], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above16:
  movdqu xmm0, xmmword ptr [xdx]                        ;Head
  movdqu xmm1, xmmword ptr [xdx + xax - 16]             ;Tail
  cmp eax, 32
  ja @@Above32
  movdqu xmmword ptr [xcx], xmm0
  movdqu xmmword ptr [xcx + xax - 16], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above32:
  cmp eax, 96
  ja @@Above96
  movdqu xmm2, xmmword ptr [xdx + 16]
  movdqu xmm3, xmmword ptr [xdx + xax - 32]
  cmp eax, 64
  jbe @F
  movdqu xmm4, xmmword ptr [xdx + 32]
  movdqu xmm5, xmmword ptr [xdx + xax - 48]
  movdqu xmmword ptr [xcx + 32], xmm4
  movdqu xmmword ptr [xcx + xax - 48], xmm5
@@:
  movdqu xmmword ptr [xcx], xmm0
  movdqu xmmword ptr [xcx + 16], xmm2
  movdqu xmmword ptr [xcx + xax - 32], xmm3
  movdqu xmmword ptr [xcx + xax - 16], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above96:
  ;Copy the head and advance both pointers by 1..16 BYTEs up to an aligned destination address
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  cmp xdx, xax                                          ;0 .. dCount - 1 => blocks overlap
  jb @@Overlap
  movdqu xmmword ptr [xcx], xmm0
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, 16
  and xcx, -16                                          ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;eax = remaining BYTEs, at least 81
  add xdx, xcx                                          ;xdx -> SrcMem
  cmp eax, MC_SSE2_REP_MIN
  jae @@Large
@@Medium:
  sub xax, 64

align ALIGN_CODE
@@Loop:
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + 16]
  movdqu xmm2, xmmword ptr [xdx + 32]
  movdqu xmm3, xmmword ptr [xdx + 48]
  add xdx, 64
  movdqa xmmword ptr [xcx], xmm0
  movdqa xmmword ptr [xcx + 16], xmm1
  movdqa xmmword ptr [xcx + 32], xmm2
  movdqa xmmword ptr [xcx + 48], xmm3
  add xcx, 64
  sub xax, 64
  ja @@Loop

@@Tail64:
  ;Here is -64 < xax <= 0. Copy the last 64 BYTEs, they overlap the BYTEs already copied
  movdqu xmm0, xmmword ptr [xdx + xax]
  movdqu xmm1, xmmword ptr [xdx + xax + 16]
  movdqu xmm2, xmmword ptr [xdx + xax + 32]
  movdqu xmm3, xmmword ptr [xdx + xax + 48]
  movdqu xmmword ptr [xcx + xax], xmm0
  movdqu xmmword ptr [xcx + xax + 16], xmm1
  movdqu xmmword ptr [xcx + xax + 32], xmm2
  movdqu xmmword ptr [xcx + xax + 48], xmm3
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dCount
  ret 12
else
  mov eax, r8d                                          ;eax = dCount
  ret
endif

align ALIGN_CODE
@@Large:
  cmp eax, MC_SSE2_NT_MIN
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
  ;rep movs is faster if the destination is 32 BYTE aligned => copy 16 BYTEs and skip them if needed
  movdqu xmm0, xmmword ptr [xdx]
  movdqa xmmword ptr [xcx], xmm0
if TARGET_BITNESS eq 32
  push edi
  push esi
else
  mov r9, rdi                                           ;Preserve rdi and rsi
  mov r10, rsi
endif
  lea xdi, [xcx + 16]
  and xdi, -32                                          ;xdi -> DstMem, 32 BYTE aligned
  mov xsi, xdi
  sub xsi, xcx                                          ;xsi = 0 or 16
  add xsi, xdx                                          ;xsi -> SrcMem
  lea xdx, [xcx + xax - 16]                             ;xdx -> Last 16 BYTEs of DstMem
  lea xcx, [xdx + 16]
  sub xcx, xdi                                          ;ecx = remaining BYTEs
if TARGET_BITNESS eq 32
  shr ecx, 2
  rep movsd
  pop esi
  pop edi
  movdqu xmmword ptr [edx], xmm1                        ;Tail, loaded at @@Above16
  mov eax, [esp + 12]                                   ;eax = dCount
  ret 12
else
  shr ecx, 3
  rep movsq
  mov rsi, r10
  mov rdi, r9
  movdqu xmmword ptr [rdx], xmm1                        ;Tail, loaded at @@Above16
  mov eax, r8d                                          ;eax = dCount
  ret
endif

align ALIGN_CODE
@@Huge:
  sub xax, 64

align ALIGN_CODE
@@LoopNT:
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + 16]
  movdqu xmm2, xmmword ptr [xdx + 32]
  movdqu xmm3, xmmword ptr [xdx + 48]
  add xdx, 64
  movntdq xmmword ptr [xcx], xmm0
  movntdq xmmword ptr [xcx + 16], xmm1
  movntdq xmmword ptr [xcx + 32], xmm2
  movntdq xmmword ptr [xcx + 48], xmm3
  add xcx, 64
  sub xax, 64
  ja @@LoopNT
  sfence                                                ;Make the non-temporal stores visible
  jmp @@Tail64

align ALIGN_CODE
@@Overlap:
  ;The destination starts at or below the source and the blocks overlap => copy strictly forward
  add xdx, xcx                                          ;xdx -> SrcMem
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
