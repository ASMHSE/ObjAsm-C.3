; ==================================================================================================
; Title:      MemFill_AVX_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Common code of MemFillB_AVX, MemFillW_AVX and MemZero_AVX.
;                 Before including this file, define ProcName and FILL_TYPE.
;               - Page safe: only BYTEs that belong to the memory block are written and nothing
;                 is read from memory.
;               - Only AVX instructions are used, AVX2 is not required.
; ==================================================================================================

;   Size [BYTE]                      Method
;   -------------------------------  ---------------------------------------------------------------
;   0                                Nothing to do
;   1                                BYTE
;   2 .. 3                           BYTE and WORD, overlapping
;   4 .. 7                           2 overlapping DWORDs
;   8 .. 15                          2 overlapping QWORDs
;   16 .. 32                         2 overlapping XMMWORDs
;   33 .. 64                         2 overlapping YMMWORDs
;   65 .. 128                        4 overlapping YMMWORDs
;   129 .. MF_AVX_REP_MIN - 1        Loop, 4 YMMWORDs per iteration, aligned
;   MF_AVX_REP_MIN ..                rep stos
;
;   MF_AVX_REP_MIN applies to the BYTEs that remain after the address has been aligned. It was
;   measured on an i7-4770K (Haswell). Non-temporal stores were slower there than rep stos with all
;   sizes up to 16 MB.

ifndef MF_AVX_REP_MIN
  MF_AVX_REP_MIN = 8000h
endif

FILL_TYPE_ZERO    equ 0
FILL_TYPE_BYTE    equ 1
FILL_TYPE_WORD    equ 2

; --------------------------------------------------------------------------------------------------
; Macro:      $$Return
; Purpose:    Return to the caller.
; Arguments:  None.

$$Return macro
  if TARGET_BITNESS eq 32
    if FILL_TYPE eq FILL_TYPE_ZERO
      ret 8
    else
      ret 12
    endif
  else
    ret
  endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillB_AVX / MemFillW_AVX / MemZero_AVX
; Purpose:    Fill a memory block with a given BYTE value, a given WORD value or with zeros.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: MemFillB, MemZero: number of BYTEs to fill.
;                   MemFillW: number of WORDs to fill.
;             Arg3: MemFillB: BYTE value, MemFillW: WORD value, MemZero: not available.
; Return:     Nothing.

OPTION PROC:NONE

.code
align ALIGN_CODE
if FILL_TYPE eq FILL_TYPE_ZERO
ProcName proc pMem:POINTER, dCount:DWORD
elseif FILL_TYPE eq FILL_TYPE_BYTE
ProcName proc pMem:POINTER, dCount:DWORD, bFillByte:BYTE
else
ProcName proc pMem:POINTER, dCount:DWORD, wFillWord:WORD
endif
  ?mov ecx, [esp + 4]                                   ;xcx -> Memory block
  ?mov edx, [esp + 8]                                   ;edx = dCount
  ??mov edx, edx                                        ;rdx = dCount, zero extended
if FILL_TYPE eq FILL_TYPE_WORD
  add xdx, xdx                                          ;xdx = number of BYTEs
endif
if FILL_TYPE eq FILL_TYPE_ZERO
  xor eax, eax
elseif FILL_TYPE eq FILL_TYPE_BYTE
if TARGET_BITNESS eq 32
  movzx eax, BYTE ptr [esp + 12]
else
  movzx eax, r8b
endif
  imul eax, eax, 01010101h                              ;eax = fill value in all BYTEs
else
if TARGET_BITNESS eq 32
  movzx eax, WORD ptr [esp + 12]
else
  movzx eax, r8w
endif
  imul eax, eax, 00010001h                              ;eax = fill value in both WORDs
endif
  cmp xdx, 16
  jae @@Above15
  cmp edx, 8
  jae @@Size8to15
  cmp edx, 4
  jae @@Size4to7
if FILL_TYPE eq FILL_TYPE_WORD
  test edx, edx                                         ;0 or 2 BYTEs
  jz @@Exit
  mov WORD ptr [xcx], ax
else
  cmp edx, 1
  jb @@Exit
  mov BYTE ptr [xcx], al
  je @@Exit
  mov WORD ptr [xcx + xdx - 2], ax                      ;2 .. 3 BYTEs
endif
@@Exit:
  $$Return

align ALIGN_CODE
@@Size4to7:
  mov DWORD ptr [xcx], eax
  mov DWORD ptr [xcx + xdx - 4], eax
  $$Return

align ALIGN_CODE
@@Size8to15:
if FILL_TYPE eq FILL_TYPE_ZERO
  vpxor xmm0, xmm0, xmm0
else
  vmovd xmm0, eax
  vpshufd xmm0, xmm0, 0
endif
  vmovq QWORD ptr [xcx], xmm0
  vmovq QWORD ptr [xcx + xdx - 8], xmm0
  $$Return

align ALIGN_CODE
@@Above15:
if FILL_TYPE eq FILL_TYPE_ZERO
  vpxor xmm0, xmm0, xmm0
else
  vmovd xmm0, eax
  vpshufd xmm0, xmm0, 0
endif
  cmp xdx, 32
  ja @@Above32
  vmovdqu xmmword ptr [xcx], xmm0
  vmovdqu xmmword ptr [xcx + xdx - 16], xmm0
  $$Return

align ALIGN_CODE
@@Above32:
if FILL_TYPE ne FILL_TYPE_ZERO
  vinsertf128 ymm0, ymm0, xmm0, 1                       ;The upper half is already zero otherwise
endif
  cmp xdx, 128
  ja @@Above128
  vmovdqu ymmword ptr [xcx], ymm0
  cmp edx, 64
  jbe @F
  vmovdqu ymmword ptr [xcx + 32], ymm0
  vmovdqu ymmword ptr [xcx + xdx - 64], ymm0
@@:
  vmovdqu ymmword ptr [xcx + xdx - 32], ymm0
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  $$Return

align ALIGN_CODE
@@Above128:
  ;Fill the head and advance the pointer by 1..32 BYTEs up to an aligned address
  vmovdqu ymmword ptr [xcx], ymm0
  add xdx, xcx                                          ;xdx -> End of the memory block
if FILL_TYPE eq FILL_TYPE_WORD
  test cl, 1                                            ;Odd address => the aligned YMMWORDs begin
  jz @F                                                 ;  with the high BYTE of the fill value
  rol eax, 8
@@:
  vmovd xmm1, eax
  vpshufd xmm1, xmm1, 0
  vinsertf128 ymm1, ymm1, xmm1, 1                       ;ymm1 = fill value for aligned addresses
else
  vmovdqa ymm1, ymm0
endif
  add xcx, 32
  and xcx, -32                                          ;xcx -> Memory block, aligned
  sub xdx, xcx                                          ;xdx = remaining BYTEs
  cmp xdx, MF_AVX_REP_MIN
  jae @@Large
  lea xdx, [xcx + xdx - 128]                            ;xdx -> Last 128 BYTEs
  cmp xcx, xdx
  jae @@Tail

align ALIGN_CODE
@@Loop:
  vmovdqa ymmword ptr [xcx], ymm1
  vmovdqa ymmword ptr [xcx + 32], ymm1
  vmovdqa ymmword ptr [xcx + 64], ymm1
  vmovdqa ymmword ptr [xcx + 96], ymm1
  sub xcx, -128
  cmp xcx, xdx
  jb @@Loop

@@Tail:
  ;Fill the last 128 BYTEs, they overlap those already filled
  vmovdqu ymmword ptr [xdx], ymm0
  vmovdqu ymmword ptr [xdx + 32], ymm0
  vmovdqu ymmword ptr [xdx + 64], ymm0
  vmovdqu ymmword ptr [xdx + 96], ymm0
  vzeroupper
  $$Return

align ALIGN_CODE
@@Large:
  add xdx, xcx                                          ;xdx -> End of the memory block
if TARGET_BITNESS eq 32
  push edi
else
  mov r9, rdi                                           ;Preserve rdi
endif
  mov xdi, xcx
  mov xcx, xdx
  sub xcx, xdi                                          ;xcx = remaining BYTEs
  shr xcx, 2
  rep stosd
if TARGET_BITNESS eq 32
  pop edi
else
  mov rdi, r9
endif
  vmovdqu xmmword ptr [xdx - 16], xmm0
  vzeroupper
  $$Return
ProcName endp

OPTION PROC:DEFAULT
