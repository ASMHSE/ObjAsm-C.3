; ==================================================================================================
; Title:      MemSwap_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Page safe: only BYTEs that belong to the memory blocks are read and written.
; ==================================================================================================

;   Size [BYTE]     Method
;   --------------  --------------------------------------------------------------------------------
;   0               Nothing to do
;   1               BYTE
;   2 .. 3          2 overlapping WORDs
;   4 .. 7          2 overlapping DWORDs
;   8 .. 15         2 overlapping QWORDs
;   16 .. 32        2 overlapping XMMWORDs
;   33 .. 128       Loop, 1 XMMWORD per iteration. The last XMMWORDs are read first and written at
;                   the end, they overlap others
;   129 ..          Loop, 4 XMMWORDs per iteration, memory block 1 aligned. The first and the last
;                   XMMWORDs are read first and written at the end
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
; Purpose:    Exchange a single XMMWORD.
; Arguments:  Arg1: Offset relative to xcx (memory block 1) and xdx (memory block 2).
;             Arg2: Instruction used to access the memory block 1.

$$SwapV macro Offs:req, MovInstr:req
  MovInstr xmm0, xmmword ptr [xcx + Offs]
  movdqu xmm1, xmmword ptr [xdx + Offs]
  movdqu xmmword ptr [xdx + Offs], xmm0
  MovInstr xmmword ptr [xcx + Offs], xmm1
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
; Procedure:  MemSwap_SSE2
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
  pinsrw xmm0, WORD ptr [xcx + xax - 2], 0
  pinsrw xmm1, WORD ptr [xdx + xax - 2], 0
  pinsrw xmm2, WORD ptr [xdx], 0
  movzx $$Tmp, WORD ptr [xcx]
  mov WORD ptr [xdx], $$TmpW
  movd $$Tmp, xmm2
  mov WORD ptr [xcx], $$TmpW
  movd $$Tmp, xmm0
  mov WORD ptr [xdx + xax - 2], $$TmpW
  movd $$Tmp, xmm1
  mov WORD ptr [xcx + xax - 2], $$TmpW
if TARGET_BITNESS eq 32
  pop ebx
endif
  $$Return

align ALIGN_CODE
@@Size4to7:
  movd xmm0, DWORD ptr [xcx]
  movd xmm1, DWORD ptr [xdx]
  movd xmm2, DWORD ptr [xcx + xax - 4]
  movd xmm3, DWORD ptr [xdx + xax - 4]
  movd DWORD ptr [xdx], xmm0
  movd DWORD ptr [xcx], xmm1
  movd DWORD ptr [xdx + xax - 4], xmm2
  movd DWORD ptr [xcx + xax - 4], xmm3
  $$Return

align ALIGN_CODE
@@Size8to15:
  movq xmm0, QWORD ptr [xcx]
  movq xmm1, QWORD ptr [xdx]
  movq xmm2, QWORD ptr [xcx + xax - 8]
  movq xmm3, QWORD ptr [xdx + xax - 8]
  movq QWORD ptr [xdx], xmm0
  movq QWORD ptr [xcx], xmm1
  movq QWORD ptr [xdx + xax - 8], xmm2
  movq QWORD ptr [xcx + xax - 8], xmm3
  $$Return

align ALIGN_CODE
@@Size16to32:
  movdqu xmm0, xmmword ptr [xcx]
  movdqu xmm1, xmmword ptr [xdx]
  movdqu xmm2, xmmword ptr [xcx + xax - 16]
  movdqu xmm3, xmmword ptr [xdx + xax - 16]
  movdqu xmmword ptr [xdx], xmm0
  movdqu xmmword ptr [xcx], xmm1
  movdqu xmmword ptr [xdx + xax - 16], xmm2
  movdqu xmmword ptr [xcx + xax - 16], xmm3
  $$Return

align ALIGN_CODE
@@Above32:
  movdqu xmm4, xmmword ptr [xcx + xax - 16]             ;Read the tail, it overlaps others
  movdqu xmm5, xmmword ptr [xdx + xax - 16]
  cmp eax, 128
  ja @@Above128
  sub xax, 16

align ALIGN_CODE
@@LoopV:
  $$SwapV 0, movdqu
  add xcx, 16
  add xdx, 16
  sub xax, 16
  ja @@LoopV

  ;Here is -16 < xax <= 0
  movdqu xmmword ptr [xcx + xax], xmm5
  movdqu xmmword ptr [xdx + xax], xmm4
  $$Return

align ALIGN_CODE
@@Above128:
  ;Read the head and advance both pointers by 1..16 BYTEs up to an aligned memory block 1
  movdqu xmm2, xmmword ptr [xcx]
  movdqu xmm3, xmmword ptr [xdx]
if TARGET_BITNESS eq 64
  mov r8, rcx                                           ;Preserve both pointers
  mov r9, rdx
endif
  sub xdx, xcx                                          ;xdx = Mem2 - Mem1
  add xax, xcx                                          ;xax -> End of memory block 1
  add xcx, 16
  and xcx, -16                                          ;xcx -> Memory block 1, aligned
  sub xax, xcx                                          ;xax = remaining BYTEs
  add xdx, xcx                                          ;xdx -> Memory block 2
  sub xax, 64

align ALIGN_CODE
@@Loop4V:
  $$SwapV 0, movdqa
  $$SwapV 16, movdqa
  $$SwapV 32, movdqa
  $$SwapV 48, movdqa
  add xcx, 64
  add xdx, 64
  sub xax, 64
  ja @@Loop4V
  add xax, 48                                           ;xax = remaining BYTEs - 16
  jle @@Ends

align ALIGN_CODE
@@LoopRest:
  $$SwapV 0, movdqa
  add xcx, 16
  add xdx, 16
  sub xax, 16
  ja @@LoopRest

@@Ends:
  ;Here is -16 < xax <= 0. Write the tail and the head
  movdqu xmmword ptr [xcx + xax], xmm5
  movdqu xmmword ptr [xdx + xax], xmm4
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]
  mov edx, [esp + 8]
  movdqu xmmword ptr [ecx], xmm3
  movdqu xmmword ptr [edx], xmm2
else
  movdqu xmmword ptr [r8], xmm3
  movdqu xmmword ptr [r9], xmm2
endif
  $$Return
ProcName endp

OPTION PROC:DEFAULT
