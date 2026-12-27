; ==================================================================================================
; Title:      MemSwap_AVX_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Page safe: only BYTEs that belong to the memory blocks are read and written.
;               - Only AVX instructions are used, AVX2 is not required.
; ==================================================================================================

;   Size [BYTE]     Method
;   --------------  --------------------------------------------------------------------------------
;   0               Nothing to do
;   1               BYTE
;   2 .. 3          2 overlapping WORDs
;   4 .. 7          2 overlapping DWORDs
;   8 .. 15         2 overlapping QWORDs
;   16 .. 32        2 overlapping XMMWORDs
;   33 .. 64        2 overlapping YMMWORDs
;   65 .. 256       Loop, 1 YMMWORD per iteration. The last YMMWORDs are read first and written at
;                   the end, they overlap others
;   257 ..          Loop, 4 YMMWORDs per iteration, memory block 1 aligned. The first and the last
;                   YMMWORDs are read first and written at the end
;
;   Only the registers xmm0..xmm5 are used, since the others are not volatile in 64 bit.

if TARGET_BITNESS eq 32
  $$Tmp   textequ <ebx>                                 ;Auxiliary register: DWORD, WORD & BYTE
  $$TmpW  textequ <bx>
  $$TmpB  textequ <bl>
else
  $$Tmp   textequ <r8d>
  $$TmpW  textequ <r8w>
  $$TmpB  textequ <r8b>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$SwapV
; Purpose:    Exchange a single YMMWORD.
; Arguments:  Arg1: Offset relative to xcx (memory block 1) and xdx (memory block 2).
;             Arg2: Instruction used to access the memory block 1.

$$SwapV macro Offs:req, MovInstr:req
  MovInstr ymm0, ymmword ptr [xcx + Offs]
  vmovdqu ymm1, ymmword ptr [xdx + Offs]
  vmovdqu ymmword ptr [xdx + Offs], ymm0
  MovInstr ymmword ptr [xcx + Offs], ymm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Return
; Purpose:    Return to the caller.
; Arguments:  None.

$$Return macro
  if TARGET_BITNESS eq 32
    ret 12
  else
    ret
  endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MemSwap_AVX
; Purpose:    Exchange the content of 2 memory blocks.
;             The blocks must NOT overlap, but both pointers can be equal.
;             Both blocks must be at least as large as the number of BYTEs to exchange, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to exchange.
; Return:     Nothing.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pMem1:POINTER, pMem2:POINTER, dCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> Memory block 1
  ?mov edx, [esp + 8]                                   ;xdx -> Memory block 2
  ?mov eax, [esp + 12]                                  ;eax = dCount
  ??mov eax, r8d                                        ;rax = dCount, zero extended
  cmp eax, 32
  ja @@Above32
  cmp eax, 16
  jae @@Size16to32
  cmp eax, 8
  jae @@Size8to15
  cmp eax, 4
  jae @@Size4to7
  test eax, eax
  jz @@Exit
if TARGET_BITNESS eq 32
  push ebx
endif
  cmp eax, 1
  jne @F
  movzx eax, BYTE ptr [xcx]
  movzx $$Tmp, BYTE ptr [xdx]
  mov BYTE ptr [xdx], al
  mov BYTE ptr [xcx], $$TmpB
if TARGET_BITNESS eq 32
  pop ebx
endif
@@Exit:
  $$Return
@@:
  vpinsrw xmm0, xmm0, WORD ptr [xcx + xax - 2], 0
  vpinsrw xmm1, xmm1, WORD ptr [xdx + xax - 2], 0
  vpinsrw xmm2, xmm2, WORD ptr [xdx], 0
  movzx $$Tmp, WORD ptr [xcx]
  mov WORD ptr [xdx], $$TmpW
  vmovd $$Tmp, xmm2
  mov WORD ptr [xcx], $$TmpW
  vmovd $$Tmp, xmm0
  mov WORD ptr [xdx + xax - 2], $$TmpW
  vmovd $$Tmp, xmm1
  mov WORD ptr [xcx + xax - 2], $$TmpW
if TARGET_BITNESS eq 32
  pop ebx
endif
  $$Return

align ALIGN_CODE
@@Size4to7:
  vmovd xmm0, DWORD ptr [xcx]
  vmovd xmm1, DWORD ptr [xdx]
  vmovd xmm2, DWORD ptr [xcx + xax - 4]
  vmovd xmm3, DWORD ptr [xdx + xax - 4]
  vmovd DWORD ptr [xdx], xmm0
  vmovd DWORD ptr [xcx], xmm1
  vmovd DWORD ptr [xdx + xax - 4], xmm2
  vmovd DWORD ptr [xcx + xax - 4], xmm3
  $$Return

align ALIGN_CODE
@@Size8to15:
  vmovq xmm0, QWORD ptr [xcx]
  vmovq xmm1, QWORD ptr [xdx]
  vmovq xmm2, QWORD ptr [xcx + xax - 8]
  vmovq xmm3, QWORD ptr [xdx + xax - 8]
  vmovq QWORD ptr [xdx], xmm0
  vmovq QWORD ptr [xcx], xmm1
  vmovq QWORD ptr [xdx + xax - 8], xmm2
  vmovq QWORD ptr [xcx + xax - 8], xmm3
  $$Return

align ALIGN_CODE
@@Size16to32:
  vmovdqu xmm0, xmmword ptr [xcx]
  vmovdqu xmm1, xmmword ptr [xdx]
  vmovdqu xmm2, xmmword ptr [xcx + xax - 16]
  vmovdqu xmm3, xmmword ptr [xdx + xax - 16]
  vmovdqu xmmword ptr [xdx], xmm0
  vmovdqu xmmword ptr [xcx], xmm1
  vmovdqu xmmword ptr [xdx + xax - 16], xmm2
  vmovdqu xmmword ptr [xcx + xax - 16], xmm3
  $$Return

align ALIGN_CODE
@@Above32:
  cmp eax, 64
  ja @@Above64
  vmovdqu ymm0, ymmword ptr [xcx]
  vmovdqu ymm1, ymmword ptr [xdx]
  vmovdqu ymm2, ymmword ptr [xcx + xax - 32]
  vmovdqu ymm3, ymmword ptr [xdx + xax - 32]
  vmovdqu ymmword ptr [xdx], ymm0
  vmovdqu ymmword ptr [xcx], ymm1
  vmovdqu ymmword ptr [xdx + xax - 32], ymm2
  vmovdqu ymmword ptr [xcx + xax - 32], ymm3
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  $$Return

align ALIGN_CODE
@@Above64:
  vmovdqu ymm4, ymmword ptr [xcx + xax - 32]            ;Read the tail, it overlaps others
  vmovdqu ymm5, ymmword ptr [xdx + xax - 32]
  cmp eax, 256
  ja @@Above256
  sub xax, 32

align ALIGN_CODE
@@LoopV:
  $$SwapV 0, vmovdqu
  add xcx, 32
  add xdx, 32
  sub xax, 32
  ja @@LoopV

  ;Here is -32 < xax <= 0
  vmovdqu ymmword ptr [xcx + xax], ymm5
  vmovdqu ymmword ptr [xdx + xax], ymm4
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  $$Return

align ALIGN_CODE
@@Above256:
  ;Read the head and advance both pointers by 1..32 BYTEs up to an aligned memory block 1
  vmovdqu ymm2, ymmword ptr [xcx]
  vmovdqu ymm3, ymmword ptr [xdx]
if TARGET_BITNESS eq 64
  mov r8, rcx                                           ;Preserve both pointers
  mov r9, rdx
endif
  sub xdx, xcx                                          ;xdx = Mem2 - Mem1
  add xax, xcx                                          ;xax -> End of memory block 1
  add xcx, 32
  and xcx, -32                                          ;xcx -> Memory block 1, aligned
  sub xax, xcx                                          ;xax = remaining BYTEs
  add xdx, xcx                                          ;xdx -> Memory block 2
  sub xax, 128

align ALIGN_CODE
@@Loop4V:
  $$SwapV 0, vmovdqa
  $$SwapV 32, vmovdqa
  $$SwapV 64, vmovdqa
  $$SwapV 96, vmovdqa
  sub xcx, -128
  sub xdx, -128
  sub xax, 128
  ja @@Loop4V
  add xax, 96                                           ;xax = remaining BYTEs - 32
  jle @@Ends

align ALIGN_CODE
@@LoopRest:
  $$SwapV 0, vmovdqa
  add xcx, 32
  add xdx, 32
  sub xax, 32
  ja @@LoopRest

@@Ends:
  ;Here is -32 < xax <= 0. Write the tail and the head
  vmovdqu ymmword ptr [xcx + xax], ymm5
  vmovdqu ymmword ptr [xdx + xax], ymm4
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]
  mov edx, [esp + 8]
  vmovdqu ymmword ptr [ecx], ymm3
  vmovdqu ymmword ptr [edx], ymm2
else
  vmovdqu ymmword ptr [r8], ymm3
  vmovdqu ymmword ptr [r9], ymm2
endif
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  $$Return
ProcName endp

OPTION PROC:DEFAULT
