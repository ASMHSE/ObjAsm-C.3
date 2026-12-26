; ==================================================================================================
; Title:      MemShift_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
;               - Source and destination may overlap in both directions. The direction flag is
;                 never changed.
;               - Blocks that don't overlap are passed to MemClone_SSE2.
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
;   97 ..                            Blocks don't overlap: MemClone_SSE2
;                                    Destination below the source: loop, 4 XMMWORDs, forward, or
;                                      rep movs (see below)
;                                    Destination above the source: loop, 4 XMMWORDs, backward

;   In the forward direction rep movs is used from MS_SSE2_REP_MIN on, but only if the distance is a
;   multiple of 8 and lies between 64 and 4064 BYTEs modulo 4 KB. Otherwise it is slow on newer CPUs
;   (Xeon). The limit was measured on an i7-4770K (Haswell). Backward (std) rep movs is always slow,
;   so it is never used. Non-temporal stores bring no advantage, since the cache lines of overlapping
;   blocks are read anyway.

MS_SSE2_REP_MIN     equ 1000h                           ;4 KB

; --------------------------------------------------------------------------------------------------
; Procedure:  MemShift_SSE2
; Purpose:    Copy a memory block from a source to a destination buffer.
;             Source and destination may overlap.
;             Destination buffer must be at least as large as number of BYTEs to shift, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source buffer.
;             Arg3: Number of BYTEs to shift.
; Return:     eax = Number of BYTEs shifted.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstMem:POINTER, pSrcMem:POINTER, dByteCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov edx, [esp + 8]                                   ;xdx -> SrcMem
  ?mov eax, [esp + 12]                                  ;eax = dByteCount
  ??mov eax, r8d                                        ;rax = dByteCount, zero extended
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
  cmp eax, 32
  ja @@Above32
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + xax - 16]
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
  ;All BYTEs are read before the first one is written, so the direction doesn't matter
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + xax - 16]
  movdqu xmm2, xmmword ptr [xdx + 16]
  movdqu xmm3, xmmword ptr [xdx + xax - 32]
  cmp eax, 64
  jbe @@Store4
  movdqu xmm4, xmmword ptr [xdx + 32]
  movdqu xmm5, xmmword ptr [xdx + xax - 48]
  movdqu xmmword ptr [xcx + 32], xmm4
  movdqu xmmword ptr [xcx + xax - 48], xmm5
@@Store4:
  movdqu xmmword ptr [xcx + 16], xmm2
  movdqu xmmword ptr [xcx + xax - 32], xmm3
  movdqu xmmword ptr [xcx], xmm0
  movdqu xmmword ptr [xcx + xax - 16], xmm1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above96:
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  cmp xdx, xax                                          ;0 .. dByteCount - 1 => destination is
  jb @@Forward                                          ;  below the source and they overlap
  neg xdx                                               ;xdx = DstMem - SrcMem
  cmp xdx, xax                                          ;1 .. dByteCount - 1 => destination is
  jb @@Backward                                         ;  above the source and they overlap
if TARGET_BITNESS eq 64
  neg rdx
  add rdx, rcx                                        ;rdx -> SrcMem, rcx and r8d are unchanged
endif
  jmp MemClone_SSE2

align ALIGN_CODE
@@Forward:
  test xdx, xdx                                         ;Same address => nothing to do
  jz @@Exit
  add xdx, xcx                                          ;xdx -> SrcMem
  ??mov r9, rcx                                         ;r9 -> DstMem
  ;The first and the last BYTEs are read now and written at the end
  movdqu xmm4, xmmword ptr [xdx]                        ;Head
  movdqu xmm2, xmmword ptr [xdx + xax - 32]             ;Tail
  movdqu xmm3, xmmword ptr [xdx + xax - 16]
  ;Advance both pointers by 1..16 BYTEs up to an aligned destination address
  sub xdx, xcx
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, 16
  and xcx, -16                                          ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;xax = remaining BYTEs, at least 81
  cmp eax, MS_SSE2_REP_MIN
  jae @@LargeF
@@MediumF:
  add xdx, xcx                                          ;xdx -> SrcMem
  sub xax, 64

align ALIGN_CODE
@@LoopF:
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + 16]
  movdqa xmmword ptr [xcx], xmm0
  movdqa xmmword ptr [xcx + 16], xmm1
  movdqu xmm0, xmmword ptr [xdx + 32]
  movdqu xmm1, xmmword ptr [xdx + 48]
  movdqa xmmword ptr [xcx + 32], xmm0
  movdqa xmmword ptr [xcx + 48], xmm1
  add xdx, 64
  add xcx, 64
  sub xax, 64
  ja @@LoopF

  ;Here is -64 < xax <= 0. The tail covers the last 32 BYTEs
  cmp xax, -32
  jle @F
  movdqu xmm0, xmmword ptr [xdx]
  movdqu xmm1, xmmword ptr [xdx + 16]
  movdqa xmmword ptr [xcx], xmm0
  movdqa xmmword ptr [xcx + 16], xmm1
@@:
@@DoneF:
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov eax, [esp + 12]                                  ;eax = dByteCount
  ??mov rcx, r9
  ??mov eax, r8d
  movdqu xmmword ptr [xcx + xax - 32], xmm2
  movdqu xmmword ptr [xcx + xax - 16], xmm3
  movdqu xmmword ptr [xcx], xmm4
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@LargeF:
  ;rep movs is slow if the distance modulo 4 KB is less than 64 or more than 4064 BYTEs. It is also
  ;slow on newer CPUs if the distance is not a multiple of 8
  test edx, 7                                           ;xdx = SrcMem - DstMem
  jnz @@MediumF
if TARGET_BITNESS eq 32
  push edi
  mov edi, edx
  and edi, 0FFFh
  sub edi, 64
  cmp edi, 4000
  pop edi                                               ;Flags are not changed
  ja @@MediumF
  add edx, ecx                                          ;edx -> SrcMem
  push edi
  push esi
  mov edi, ecx
  mov esi, edx
  mov ecx, eax
  shr ecx, 2
  rep movsd
  pop esi
  pop edi
else
  mov r10d, edx
  and r10d, 0FFFh
  sub r10d, 64
  cmp r10d, 4000
  ja @@MediumF
  add rdx, rcx                                          ;rdx -> SrcMem
  mov r10, rdi                                          ;Preserve rdi and rsi
  mov r11, rsi
  mov rdi, rcx
  mov rsi, rdx
  mov ecx, eax
  shr ecx, 3
  rep movsq
  mov rsi, r11
  mov rdi, r10
endif
  jmp @@DoneF

align ALIGN_CODE
@@Backward:
  neg xdx
  add xdx, xcx                                          ;xdx -> SrcMem
  ??mov r9, rcx                                         ;r9 -> DstMem
  ;The first and the last BYTEs are read now and written at the end
  movdqu xmm4, xmmword ptr [xdx + xax - 16]             ;Tail
  movdqu xmm2, xmmword ptr [xdx]                        ;Head
  movdqu xmm3, xmmword ptr [xdx + 16]
  ;Start 1..16 BYTEs before the end, at an aligned destination address
  sub xdx, xcx
  lea xax, [xcx + xax - 1]
  and xax, -16                                          ;xax -> End of DstMem, aligned
  add xdx, xax                                          ;xdx -> End of SrcMem
  xchg xax, xcx                                         ;xcx -> End of DstMem, xax -> DstMem
  neg xax
  add xax, xcx                                          ;xax = remaining BYTEs, at least 81
  sub xax, 64

align ALIGN_CODE
@@LoopB:
  movdqu xmm0, xmmword ptr [xdx - 16]
  movdqu xmm1, xmmword ptr [xdx - 32]
  movdqa xmmword ptr [xcx - 16], xmm0
  movdqa xmmword ptr [xcx - 32], xmm1
  movdqu xmm0, xmmword ptr [xdx - 48]
  movdqu xmm1, xmmword ptr [xdx - 64]
  movdqa xmmword ptr [xcx - 48], xmm0
  movdqa xmmword ptr [xcx - 64], xmm1
  sub xdx, 64
  sub xcx, 64
  sub xax, 64
  ja @@LoopB

  ;Here is -64 < xax <= 0. The head covers the first 32 BYTEs
  cmp xax, -32
  jle @F
  movdqu xmm0, xmmword ptr [xdx - 16]
  movdqu xmm1, xmmword ptr [xdx - 32]
  movdqa xmmword ptr [xcx - 16], xmm0
  movdqa xmmword ptr [xcx - 32], xmm1
@@:
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov eax, [esp + 12]                                  ;eax = dByteCount
  ??mov rcx, r9
  ??mov eax, r8d
  movdqu xmmword ptr [xcx], xmm2
  movdqu xmmword ptr [xcx + 16], xmm3
  movdqu xmmword ptr [xcx + xax - 16], xmm4
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
