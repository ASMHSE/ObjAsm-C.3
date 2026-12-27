; ==================================================================================================
; Title:      MemSwap_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Page safe: only BYTEs that belong to the memory blocks are read and written.
;               - Only general purpose registers are used.
; ==================================================================================================

;   Size [BYTE], 32 bit   64 bit         Method
;   --------------------  -------------  -----------------------------------------------------------
;   0 .. 3                0 .. 3         WORD and BYTE
;                         4 .. 7         2 overlapping DWORDs
;   4 ..                  8 ..           The last XWORDs are read first and written at the end.
;                                        Loop, 4 XWORDs per iteration, then a single XWORD
;                                        per iteration while more than 1 XWORD remains

if TARGET_BITNESS eq 32
  $$Tmp1  textequ <ebx>                                 ;Auxiliary registers
  $$Tmp1D textequ <ebx>
  $$Tmp1W textequ <bx>
  $$Tmp1B textequ <bl>
  $$Tmp2  textequ <esi>
  $$Tmp2D textequ <esi>
  $$Tmp2W textequ <si>
else
  $$Tmp1  textequ <r8>
  $$Tmp1D textequ <r8d>
  $$Tmp1W textequ <r8w>
  $$Tmp1B textequ <r8b>
  $$Tmp2  textequ <r9>
  $$Tmp2D textequ <r9d>
  $$Tmp2W textequ <r9w>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$SwapX
; Purpose:    Exchange a single XWORD.
; Arguments:  Arg1: Offset relative to xcx (memory block 1) and xdx (memory block 2).

$$SwapX macro Offs:req
  mov $$Tmp1, XWORD ptr [xcx + Offs]
  mov $$Tmp2, XWORD ptr [xdx + Offs]
  mov XWORD ptr [xdx + Offs], $$Tmp1
  mov XWORD ptr [xcx + Offs], $$Tmp2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Return
; Purpose:    Return to the caller.
; Arguments:  None. Expects the original values of esi and ebx on the stack (32 bit).

$$Return macro
  if TARGET_BITNESS eq 32
    pop esi
    pop ebx
    ret 12
  else
    ret
  endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MemSwap_SCL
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
if TARGET_BITNESS eq 32
  push ebx
  push esi
endif
  cmp eax, sizeof(XWORD)
  jb @@Below1X
if TARGET_BITNESS eq 32
  push XWORD ptr [ecx + eax - sizeof(XWORD)]            ;Read the last XWORDs, they overlap others
  push XWORD ptr [edx + eax - sizeof(XWORD)]
else
  mov r10, XWORD ptr [rcx + rax - sizeof(XWORD)]        ;Read the last XWORDs, they overlap others
  mov r11, XWORD ptr [rdx + rax - sizeof(XWORD)]
endif
  sub xax, 4*sizeof(XWORD)
  jbe @@Rest

align ALIGN_CODE
@@Loop4X:
  $$SwapX 0
  $$SwapX sizeof(XWORD)
  $$SwapX 2*sizeof(XWORD)
  $$SwapX 3*sizeof(XWORD)
  add xcx, 4*sizeof(XWORD)
  add xdx, 4*sizeof(XWORD)
  sub xax, 4*sizeof(XWORD)
  ja @@Loop4X

@@Rest:
  add xax, 3*sizeof(XWORD)                              ;xax = remaining BYTEs - sizeof(XWORD)
  jle @@Tail                                            ;1..sizeof(XWORD) BYTEs remain

align ALIGN_CODE
@@LoopX:
  $$SwapX 0
  add xcx, sizeof(XWORD)
  add xdx, sizeof(XWORD)
  sub xax, sizeof(XWORD)
  ja @@LoopX

@@Tail:
  ;Here is -sizeof(XWORD) < xax <= 0
if TARGET_BITNESS eq 32
  pop $$Tmp2
  pop $$Tmp1
  mov XWORD ptr [ecx + eax], $$Tmp2
  mov XWORD ptr [edx + eax], $$Tmp1
else
  mov XWORD ptr [rcx + rax], r11
  mov XWORD ptr [rdx + rax], r10
endif
  $$Return

align ALIGN_CODE
@@Below1X:
if TARGET_BITNESS eq 64
  cmp eax, 4
  jb @F
  mov r8d, DWORD ptr [rcx]
  mov r9d, DWORD ptr [rdx]
  mov r10d, DWORD ptr [rcx + rax - 4]
  mov r11d, DWORD ptr [rdx + rax - 4]
  mov DWORD ptr [rdx], r8d
  mov DWORD ptr [rcx], r9d
  mov DWORD ptr [rdx + rax - 4], r10d
  mov DWORD ptr [rcx + rax - 4], r11d
  $$Return
@@:
endif
  test eax, 1
  jz @F
  movzx $$Tmp1D, BYTE ptr [xcx + xax - 1]               ;Last BYTE
  movzx $$Tmp2D, BYTE ptr [xdx + xax - 1]
  mov BYTE ptr [xdx + xax - 1], $$Tmp1B
  mov $$Tmp1D, $$Tmp2D
  mov BYTE ptr [xcx + xax - 1], $$Tmp1B
@@:
  test eax, 2
  jz @F
  movzx $$Tmp1D, WORD ptr [xcx]
  movzx $$Tmp2D, WORD ptr [xdx]
  mov WORD ptr [xdx], $$Tmp1W
  mov WORD ptr [xcx], $$Tmp2W
@@:
  $$Return
ProcName endp

OPTION PROC:DEFAULT
