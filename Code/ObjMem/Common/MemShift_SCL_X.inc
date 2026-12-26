; ==================================================================================================
; Title:      MemShift_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Only general purpose registers and string instructions are used.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
;               - Source and destination may overlap in both directions. The direction flag is
;                 never changed.
;               - Blocks that don't overlap are passed to MemClone_SCL.
; ==================================================================================================

;   Size [BYTE], 32 bit   64 bit         Method
;   --------------------  -------------  -----------------------------------------------------------
;   0                     0              Nothing to do
;   1                     1              BYTE
;   2 .. 3                2 .. 3         2 overlapping WORDs
;                         4 .. 7         2 overlapping DWORDs
;   4 .. 8                8 .. 16        2 overlapping XWORDs
;   9 .. 16               17 .. 32       4 overlapping XWORDs
;   17 ..                 33 ..          Blocks don't overlap: MemClone_SCL
;                                        Destination below the source: loop, 4 XWORDs, forward, or
;                                          rep movs (see below)
;                                        Destination above the source: loop, 4 XWORDs, backward

;   In the forward direction rep movs is used from MS_SCL_REP_MIN on, except if the destination starts
;   1..31 BYTEs above the source modulo 4 KB. There it is slow, probably since the CPU then assumes
;   that the source is overwritten before it is read. Backward (std) rep movs is always slow, so it
;   is never used.
;   The limit was measured on an i7-4770K (Haswell). On newer CPUs (Xeon) the loop is faster if the
;   distance is less than 64 BYTEs or not a multiple of 8, but on Haswell rep movs is.

if TARGET_BITNESS eq 32
  MS_SCL_REP_MIN  equ 160h                              ;352 BYTEs
else
  MS_SCL_REP_MIN  equ 300h                              ;768 BYTEs
endif

if TARGET_BITNESS eq 32
  $$Tmp   textequ <ebx>                                 ;Auxiliary register: XWORD, DWORD & WORD
  $$TmpD  textequ <ebx>
  $$TmpW  textequ <bx>
  $$Tail  textequ <esi>
  $$Data  textequ <edi>
else
  $$Tmp   textequ <r9>
  $$TmpD  textequ <r9d>
  $$TmpW  textequ <r9w>
  $$Tail  textequ <r10>
  $$Data  textequ <r11>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$MoveX
; Purpose:    Copy a single XWORD.
; Arguments:  Arg1: Offset relative to xdx (source) and xcx (destination).

$$MoveX macro Offs:req
  mov $$Data, XWORD ptr [xdx + Offs]
  mov XWORD ptr [xcx + Offs], $$Data
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Return
; Purpose:    Return to the caller.
; Arguments:  None. Expects the return value in eax and the original value of ebx on the stack.

$$Return macro
  if TARGET_BITNESS eq 32
    pop ebx
    ret 12
  else
    ret
  endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MemShift_SCL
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
if TARGET_BITNESS eq 32
  push ebx
endif
  cmp eax, 2*sizeof(XWORD)
  ja @@Above2X
  cmp eax, sizeof(XWORD)
  jb @@Below1X
  mov $$Tmp, XWORD ptr [xdx]                            ;Read all before writing
  mov xdx, XWORD ptr [xdx + xax - sizeof(XWORD)]
  mov XWORD ptr [xcx], $$Tmp
  mov XWORD ptr [xcx + xax - sizeof(XWORD)], xdx
  $$Return

align ALIGN_CODE
@@Below1X:
if TARGET_BITNESS eq 64
  cmp eax, 4
  jb @F
  mov $$TmpD, DWORD ptr [xdx]
  mov edx, DWORD ptr [xdx + xax - 4]
  mov DWORD ptr [xcx], $$TmpD
  mov DWORD ptr [xcx + xax - 4], edx
  $$Return
@@:
endif
  cmp eax, 1
  jb @@Exit
  je @F
  movzx $$TmpD, WORD ptr [xdx]
  movzx edx, WORD ptr [xdx + xax - 2]
  mov WORD ptr [xcx], $$TmpW
  mov WORD ptr [xcx + xax - 2], dx
@@Exit:
  $$Return
@@:
  movzx edx, BYTE ptr [xdx]
  mov BYTE ptr [xcx], dl
  $$Return

align ALIGN_CODE
@@Above2X:
  cmp eax, 4*sizeof(XWORD)
  ja @@Above4X
if TARGET_BITNESS eq 32
  push esi
  push edi
endif
  mov $$Tmp, XWORD ptr [xdx]                            ;Read all before writing
  mov $$Tail, XWORD ptr [xdx + sizeof(XWORD)]
  mov $$Data, XWORD ptr [xdx + xax - 2*sizeof(XWORD)]
  mov xdx, XWORD ptr [xdx + xax - sizeof(XWORD)]
  mov XWORD ptr [xcx], $$Tmp
  mov XWORD ptr [xcx + sizeof(XWORD)], $$Tail
  mov XWORD ptr [xcx + xax - 2*sizeof(XWORD)], $$Data
  mov XWORD ptr [xcx + xax - sizeof(XWORD)], xdx
if TARGET_BITNESS eq 32
  pop edi
  pop esi
endif
  $$Return

align ALIGN_CODE
@@Above4X:
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  cmp xdx, xax                                          ;0 .. dByteCount - 1 => destination is
  jb @@Forward                                          ;  below the source and they overlap
  neg xdx                                               ;xdx = DstMem - SrcMem
  cmp xdx, xax                                          ;1 .. dByteCount - 1 => destination is
  jb @@Backward                                         ;  above the source and they overlap
@@Clone:
if TARGET_BITNESS eq 64
  neg rdx
  add rdx, rcx                                        ;rdx -> SrcMem, rcx and r8d are unchanged
endif
if TARGET_BITNESS eq 32
  pop ebx
endif
  jmp MemClone_SCL

align ALIGN_CODE
@@Forward:
  test xdx, xdx                                         ;Same address => nothing to do
  jz @@Exit
  add xdx, xcx                                          ;xdx -> SrcMem
if TARGET_BITNESS eq 32
  push esi
  push edi
endif
  ;The first and the last XWORD are read now and written at the end
  mov $$Tmp, XWORD ptr [xdx]                            ;Head
  mov $$Tail, XWORD ptr [xdx + xax - sizeof(XWORD)]     ;Tail
  ;Advance both pointers by 1..sizeof(XWORD) BYTEs up to an aligned destination address
  sub xdx, xcx
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, sizeof(XWORD)
  and xcx, -sizeof(XWORD)                               ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;xax = remaining BYTEs
  cmp eax, MS_SCL_REP_MIN
  jae @@LargeF
@@MediumF:
  add xdx, xcx                                          ;xdx -> SrcMem
  sub xax, 4*sizeof(XWORD)
  jbe @@RestF

align ALIGN_CODE
@@LoopF:
  $$MoveX 0
  $$MoveX sizeof(XWORD)
  $$MoveX 2*sizeof(XWORD)
  $$MoveX 3*sizeof(XWORD)
  add xdx, 4*sizeof(XWORD)
  add xcx, 4*sizeof(XWORD)
  sub xax, 4*sizeof(XWORD)
  ja @@LoopF

@@RestF:
  ;Here is -4*sizeof(XWORD) < xax <= 0. Copy up to 3 XWORDs, the tail covers the last one
  add xax, 3*sizeof(XWORD)
  jle @@DoneF
@@:
  $$MoveX 0
  add xdx, sizeof(XWORD)
  add xcx, sizeof(XWORD)
  sub xax, sizeof(XWORD)
  jg @B
@@DoneF:
  mov XWORD ptr [xcx + xax], $$Tail                     ;xcx + xax -> Last XWORD of DstMem
  add xcx, xax
if TARGET_BITNESS eq 32
  pop edi
  pop esi
endif
  ?mov eax, [esp + 16]                                  ;eax = dByteCount
  ??mov eax, r8d
  sub xcx, xax
  mov XWORD ptr [xcx + sizeof(XWORD)], $$Tmp
  $$Return

align ALIGN_CODE
@@LargeF:
  ;rep movs is slow if the distance modulo 4 KB is more than 4064 BYTEs => use the loop
  mov $$Data, xdx                                       ;$$Data = SrcMem - DstMem
  and $$Data, 0FFFh
  cmp $$Data, 4064
  ja @@MediumF
  add xdx, xcx                                          ;xdx -> SrcMem
if TARGET_BITNESS eq 32
  mov edi, ecx                                          ;edi -> DstMem
  add ecx, eax                                          ;ecx -> End of DstMem
  shr eax, 2
  xchg eax, ecx                                         ;eax -> End of DstMem, ecx = DWORDs
  xchg edx, esi                                         ;edx = tail, esi -> SrcMem
  rep movsd
  pop edi
  pop esi
  mov DWORD ptr [eax - 4], edx                          ;Tail
  mov edx, [esp + 16]                                   ;edx = dByteCount
  sub eax, edx                                          ;eax -> DstMem
  mov DWORD ptr [eax], ebx                              ;Head
  mov eax, edx
else
  mov r11, rdi                                          ;Preserve rdi and rsi
  mov rdi, rcx                                          ;rdi -> DstMem
  add rcx, rax                                          ;rcx -> End of DstMem
  shr eax, 3
  xchg rax, rcx                                         ;rax -> End of DstMem, ecx = QWORDs
  xchg rdx, rsi                                         ;rsi -> SrcMem
  rep movsq
  mov rsi, rdx
  mov rdi, r11
  mov QWORD ptr [rax - 8], r10                          ;Tail
  mov ecx, r8d
  sub rax, rcx                                          ;rax -> DstMem
  mov QWORD ptr [rax], r9                               ;Head
  mov eax, r8d                                          ;eax = dByteCount
endif
  $$Return

align ALIGN_CODE
@@Backward:
  neg xdx
  add xdx, xcx                                          ;xdx -> SrcMem
if TARGET_BITNESS eq 32
  push esi
  push edi
endif
  ;The first and the last XWORD are read now and written at the end
  mov $$Tmp, XWORD ptr [xdx]                            ;Head
  mov $$Tail, XWORD ptr [xdx + xax - sizeof(XWORD)]     ;Tail
  ;Start 1..sizeof(XWORD) BYTEs before the end, at an aligned destination address
  sub xdx, xcx
  lea xax, [xcx + xax - 1]
  and xax, -sizeof(XWORD)                               ;xax -> End of DstMem, aligned
  add xdx, xax                                          ;xdx -> End of SrcMem
  xchg xax, xcx                                         ;xcx -> End of DstMem, xax -> DstMem
  neg xax
  add xax, xcx                                          ;xax = remaining BYTEs
  sub xax, 4*sizeof(XWORD)
  jbe @@RestB

align ALIGN_CODE
@@LoopB:
  $$MoveX -sizeof(XWORD)
  $$MoveX -2*sizeof(XWORD)
  $$MoveX -3*sizeof(XWORD)
  $$MoveX -4*sizeof(XWORD)
  sub xdx, 4*sizeof(XWORD)
  sub xcx, 4*sizeof(XWORD)
  sub xax, 4*sizeof(XWORD)
  ja @@LoopB

@@RestB:
  ;Here is -4*sizeof(XWORD) < xax <= 0. Copy up to 3 XWORDs, the head covers the first one
  add xax, 3*sizeof(XWORD)
  jle @@DoneB
@@:
  $$MoveX -sizeof(XWORD)
  sub xdx, sizeof(XWORD)
  sub xcx, sizeof(XWORD)
  sub xax, sizeof(XWORD)
  jg @B
@@DoneB:
  sub xcx, xax
  mov XWORD ptr [xcx - sizeof(XWORD)], $$Tmp            ;xcx - sizeof(XWORD) -> DstMem
  ?mov eax, [esp + 24]                                  ;eax = dByteCount
  ??mov eax, r8d
  mov XWORD ptr [xcx + xax - 2*sizeof(XWORD)], $$Tail
if TARGET_BITNESS eq 32
  pop edi
  pop esi
endif
  $$Return
ProcName endp

OPTION PROC:DEFAULT
