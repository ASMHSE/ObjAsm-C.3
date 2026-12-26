; ==================================================================================================
; Title:      MemShift_AVX_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Only AVX instructions are used, AVX2 is not required.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
;               - Source and destination may overlap in both directions. The direction flag is
;                 never changed.
;               - Blocks that don't overlap are passed to MemClone_AVX.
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
;   129 .. 192                       6 overlapping YMMWORDs
;   193 ..                           Blocks don't overlap: MemClone_AVX
;                                    Destination below the source: loop, 4 YMMWORDs, forward
;                                    Destination above the source: loop, 4 YMMWORDs, backward

; --------------------------------------------------------------------------------------------------
; Procedure:  MemShift_AVX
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
  cmp eax, 192
  ja @@Above192
  ;All BYTEs are read before the first one is written, so the direction doesn't matter
  vmovdqu ymm0, ymmword ptr [xdx]
  vmovdqu ymm1, ymmword ptr [xdx + xax - 32]
  cmp eax, 64
  jbe @@Store2
  vmovdqu ymm2, ymmword ptr [xdx + 32]
  vmovdqu ymm3, ymmword ptr [xdx + xax - 64]
  cmp eax, 128
  jbe @@Store4
  vmovdqu ymm4, ymmword ptr [xdx + 64]
  vmovdqu ymm5, ymmword ptr [xdx + xax - 96]
  vmovdqu ymmword ptr [xcx + 64], ymm4
  vmovdqu ymmword ptr [xcx + xax - 96], ymm5
@@Store4:
  vmovdqu ymmword ptr [xcx + 32], ymm2
  vmovdqu ymmword ptr [xcx + xax - 64], ymm3
@@Store2:
  vmovdqu ymmword ptr [xcx], ymm0
  vmovdqu ymmword ptr [xcx + xax - 32], ymm1
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Above192:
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
  jmp MemClone_AVX

align ALIGN_CODE
@@Forward:
  test xdx, xdx                                         ;Same address => nothing to do
  jz @@Exit
  add xdx, xcx                                          ;xdx -> SrcMem
  ??mov r9, rcx                                         ;r9 -> DstMem
  ;The first and the last BYTEs are read now and written at the end
  vmovdqu ymm4, ymmword ptr [xdx]                       ;Head
  vmovdqu ymm2, ymmword ptr [xdx + xax - 64]            ;Tail
  vmovdqu ymm3, ymmword ptr [xdx + xax - 32]
  ;Advance both pointers by 1..32 BYTEs up to an aligned destination address
  sub xdx, xcx
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, 32
  and xcx, -32                                          ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;xax = remaining BYTEs, at least 161
  add xdx, xcx                                          ;xdx -> SrcMem
  sub xax, 128

align ALIGN_CODE
@@LoopF:
  vmovdqu ymm0, ymmword ptr [xdx]
  vmovdqu ymm1, ymmword ptr [xdx + 32]
  vmovdqa ymmword ptr [xcx], ymm0
  vmovdqa ymmword ptr [xcx + 32], ymm1
  vmovdqu ymm0, ymmword ptr [xdx + 64]
  vmovdqu ymm1, ymmword ptr [xdx + 96]
  vmovdqa ymmword ptr [xcx + 64], ymm0
  vmovdqa ymmword ptr [xcx + 96], ymm1
  sub xdx, -128
  sub xcx, -128
  sub xax, 128
  ja @@LoopF

  ;Here is -128 < xax <= 0. The tail covers the last 64 BYTEs
  cmp xax, -64
  jle @F
  vmovdqu ymm0, ymmword ptr [xdx]
  vmovdqu ymm1, ymmword ptr [xdx + 32]
  vmovdqa ymmword ptr [xcx], ymm0
  vmovdqa ymmword ptr [xcx + 32], ymm1
@@:
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov eax, [esp + 12]                                  ;eax = dByteCount
  ??mov rcx, r9
  ??mov eax, r8d
  vmovdqu ymmword ptr [xcx + xax - 64], ymm2
  vmovdqu ymmword ptr [xcx + xax - 32], ymm3
  vmovdqu ymmword ptr [xcx], ymm4
  vzeroupper
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Backward:
  neg xdx
  add xdx, xcx                                          ;xdx -> SrcMem
  ??mov r9, rcx                                         ;r9 -> DstMem
  ;The first and the last BYTEs are read now and written at the end
  vmovdqu ymm4, ymmword ptr [xdx + xax - 32]            ;Tail
  vmovdqu ymm2, ymmword ptr [xdx]                       ;Head
  vmovdqu ymm3, ymmword ptr [xdx + 32]
  ;Start 1..32 BYTEs before the end, at an aligned destination address
  sub xdx, xcx
  lea xax, [xcx + xax - 1]
  and xax, -32                                          ;xax -> End of DstMem, aligned
  add xdx, xax                                          ;xdx -> End of SrcMem
  xchg xax, xcx                                         ;xcx -> End of DstMem, xax -> DstMem
  neg xax
  add xax, xcx                                          ;xax = remaining BYTEs, at least 161
  sub xax, 128

align ALIGN_CODE
@@LoopB:
  vmovdqu ymm0, ymmword ptr [xdx - 32]
  vmovdqu ymm1, ymmword ptr [xdx - 64]
  vmovdqa ymmword ptr [xcx - 32], ymm0
  vmovdqa ymmword ptr [xcx - 64], ymm1
  vmovdqu ymm0, ymmword ptr [xdx - 96]
  vmovdqu ymm1, ymmword ptr [xdx - 128]
  vmovdqa ymmword ptr [xcx - 96], ymm0
  vmovdqa ymmword ptr [xcx - 128], ymm1
  add xdx, -128
  add xcx, -128
  sub xax, 128
  ja @@LoopB

  ;Here is -128 < xax <= 0. The head covers the first 64 BYTEs
  cmp xax, -64
  jle @F
  vmovdqu ymm0, ymmword ptr [xdx - 32]
  vmovdqu ymm1, ymmword ptr [xdx - 64]
  vmovdqa ymmword ptr [xcx - 32], ymm0
  vmovdqa ymmword ptr [xcx - 64], ymm1
@@:
  ?mov ecx, [esp + 4]                                   ;xcx -> DstMem
  ?mov eax, [esp + 12]                                  ;eax = dByteCount
  ??mov rcx, r9
  ??mov eax, r8d
  vmovdqu ymmword ptr [xcx], ymm2
  vmovdqu ymmword ptr [xcx + 32], ymm3
  vmovdqu ymmword ptr [xcx + xax - 32], ymm4
  vzeroupper
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
