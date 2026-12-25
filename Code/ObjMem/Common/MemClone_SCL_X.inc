; ==================================================================================================
; Title:      MemClone_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Only general purpose registers and string instructions are used.
;               - Page safe: only BYTEs that belong to the source are read and only BYTEs that
;                 belong to the destination are written.
;               - Overlapping blocks are only allowed if the destination starts at or below the
;                 source. StrLTrim and others need this to work in place. Such blocks are always
;                 copied forward.
; ==================================================================================================

;   Size [BYTE], 32 bit   64 bit         Method
;   --------------------  -------------  -----------------------------------------------------------
;   0                     0              Nothing to do
;   1                     1              BYTE
;   2 .. 3                2 .. 3         2 overlapping WORDs
;                         4 .. 7         2 overlapping DWORDs
;   4 .. 8                8 .. 16        2 overlapping XWORDs
;   9 .. 16               17 .. 32       4 overlapping XWORDs
;   17 .. 32              33 .. 64       8 overlapping XWORDs
;   33 ..                 65 ..          Loop, 4 XWORDs per iteration, aligned destination
;   MC_SCL_REP_MIN ..                    rep movs, exceptionally the loop (see below)
;
;   The limits apply to the BYTEs that remain after the destination has been aligned.
;   They were measured on an i7-4770K (Haswell).
;
;   rep movs is slow if the destination starts 1..31 BYTEs above the source modulo 4 KB, probably
;   since the CPU then assumes that the blocks overlap. In this case the loop is used.

if TARGET_BITNESS eq 32
  MC_SCL_REP_MIN  equ 160h                              ;352 BYTEs
else
  MC_SCL_REP_MIN  equ 280h                              ;640 BYTEs
endif

if TARGET_BITNESS eq 32
  $$Tmp   textequ <ebx>                                 ;Auxiliary register: XWORD, DWORD & WORD
  $$TmpD  textequ <ebx>
  $$TmpW  textequ <bx>
else
  $$Tmp   textequ <r9>
  $$TmpD  textequ <r9d>
  $$TmpW  textequ <r9w>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$CopyX
; Purpose:    Copy a single XWORD.
; Arguments:  Arg1: Offset relative to xdx (source) and xcx (destination).

$$CopyX macro Offs:req
  mov $$Tmp, XWORD ptr [xdx + Offs]
  mov XWORD ptr [xcx + Offs], $$Tmp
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
; Procedure:  MemClone_SCL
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
if TARGET_BITNESS eq 32
  push ebx
endif
  cmp eax, 2*sizeof(XWORD)
  ja @@Above2X
  cmp eax, sizeof(XWORD)
  jb @@Below1X
  mov $$Tmp, XWORD ptr [xdx]                            ;Read all before writing: overlapping blocks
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
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  cmp xdx, xax                                          ;0 .. dCount - 1 => blocks overlap
  jb @@Overlap
  add xdx, xcx                                          ;xdx -> SrcMem
  cmp eax, 8*sizeof(XWORD)
  ja @@Above8X
  $$CopyX 0
  $$CopyX sizeof(XWORD)
  cmp eax, 4*sizeof(XWORD)
  jbe @F
  $$CopyX 2*sizeof(XWORD)
  $$CopyX 3*sizeof(XWORD)
  $$CopyX <xax - 4*sizeof(XWORD)>
  $$CopyX <xax - 3*sizeof(XWORD)>
@@:
  $$CopyX <xax - 2*sizeof(XWORD)>
  $$CopyX <xax - sizeof(XWORD)>
  $$Return

align ALIGN_CODE
@@Above8X:
  ;Copy the head and advance both pointers by 1..sizeof(XWORD) BYTEs up to an aligned destination
  $$CopyX 0
  sub xdx, xcx                                          ;xdx = SrcMem - DstMem
  add xax, xcx                                          ;xax -> End of DstMem
  add xcx, sizeof(XWORD)
  and xcx, -sizeof(XWORD)                               ;xcx -> DstMem, aligned
  sub xax, xcx                                          ;eax = remaining BYTEs
  add xdx, xcx                                          ;xdx -> SrcMem
  cmp eax, MC_SCL_REP_MIN
  jae @@Large
@@Medium:
  sub xax, 4*sizeof(XWORD)

align ALIGN_CODE
@@Loop:
  $$CopyX 0
  $$CopyX sizeof(XWORD)
  $$CopyX 2*sizeof(XWORD)
  $$CopyX 3*sizeof(XWORD)
  add xdx, 4*sizeof(XWORD)
  add xcx, 4*sizeof(XWORD)
  sub xax, 4*sizeof(XWORD)
  ja @@Loop

  ;Here is -4*sizeof(XWORD) < xax <= 0. Copy the last 4 XWORDs, they overlap those already copied
  $$CopyX xax
  $$CopyX <xax + sizeof(XWORD)>
  $$CopyX <xax + 2*sizeof(XWORD)>
  $$CopyX <xax + 3*sizeof(XWORD)>
  ??mov eax, r8d                                        ;eax = dCount
  ?mov eax, [esp + 16]
  $$Return

align ALIGN_CODE
@@Large:
  mov $$TmpD, ecx
  sub $$TmpD, edx
  dec $$TmpD                                            ;0..30: DstMem is 1..31 BYTEs above SrcMem
  and $$TmpD, 0FFFh                                     ;  regarding only the offsets in a page
  cmp $$TmpD, 31
  jb @@Medium
  ;rep movs is faster if the destination is 32 BYTE aligned => copy 32 BYTEs and skip 0..31 of them
  $$CopyX 0
  $$CopyX sizeof(XWORD)
  $$CopyX 2*sizeof(XWORD)
  $$CopyX 3*sizeof(XWORD)
if TARGET_BITNESS eq 32
  $$CopyX 16
  $$CopyX 20
  $$CopyX 24
  $$CopyX 28
  mov ebx, DWORD ptr [edx + eax - 4]                    ;ebx = last DWORD
  push edi
  push esi
else
  mov r11, QWORD ptr [rdx + rax - 8]                    ;r11 = last QWORD
  mov r9, rdi                                           ;Preserve rdi and rsi
  mov r10, rsi
endif
  lea xdi, [xcx + 31]
  and xdi, -32                                          ;xdi -> DstMem, 32 BYTE aligned
  mov xsi, xdi
  sub xsi, xcx                                          ;xsi = 0..31
  add xsi, xdx                                          ;xsi -> SrcMem
  lea xdx, [xcx + xax]                                  ;xdx -> End of DstMem
  mov xcx, xdx
  sub xcx, xdi                                          ;ecx = remaining BYTEs
if TARGET_BITNESS eq 32
  shr ecx, 2
  rep movsd
  pop esi
  pop edi
  mov DWORD ptr [edx - 4], ebx                          ;Tail
  mov eax, [esp + 16]                                   ;eax = dCount
else
  shr ecx, 3
  rep movsq
  mov rsi, r10
  mov rdi, r9
  mov QWORD ptr [rdx - 8], r11                          ;Tail
  mov eax, r8d                                          ;eax = dCount
endif
  $$Return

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
  $$Return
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
  $$Return
endif
ProcName endp

OPTION PROC:DEFAULT
