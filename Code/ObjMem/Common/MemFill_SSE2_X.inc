; ==================================================================================================
; Title:      MemFill_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Common code of MemFillB_SSE2, MemFillW_SSE2 and MemZero_SSE2.
;                 Before including this file, define ProcName and FILL_TYPE.
;               - Page safe: only BYTEs that belong to the memory block are written and nothing
;                 is read from memory.
; ==================================================================================================

;   Size [BYTE]                      Method
;   -------------------------------  ---------------------------------------------------------------
;   0                                Nothing to do
;   1                                BYTE
;   2 .. 3                           BYTE and WORD, overlapping
;   4 .. 7                           2 overlapping DWORDs
;   8 .. 15                          2 overlapping QWORDs
;   16 .. 32                         2 overlapping XMMWORDs
;   33 .. 64                         4 overlapping XMMWORDs
;   65 .. 128                        8 overlapping XMMWORDs
;   129 .. MF_SSE2_REP_MIN - 1       Loop, 4 XMMWORDs per iteration, aligned
;   MF_SSE2_REP_MIN ..               rep stos
;
;   MF_SSE2_REP_MIN applies to the BYTEs that remain after the address has been aligned. It was
;   measured on an i7-4770K (Haswell). Non-temporal stores were slower there than rep stos with all
;   sizes up to 16 MB.

ifndef MF_SSE2_REP_MIN
  MF_SSE2_REP_MIN = 500h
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
; Procedure:  MemFillB_SSE2 / MemFillW_SSE2 / MemZero_SSE2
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
  pxor xmm0, xmm0
else
  movd xmm0, eax
  pshufd xmm0, xmm0, 0
endif
  movq QWORD ptr [xcx], xmm0
  movq QWORD ptr [xcx + xdx - 8], xmm0
  $$Return

align ALIGN_CODE
@@Above15:
if FILL_TYPE eq FILL_TYPE_ZERO
  pxor xmm0, xmm0
else
  movd xmm0, eax
  pshufd xmm0, xmm0, 0
endif
  cmp xdx, 32
  ja @@Above32
  movdqu xmmword ptr [xcx], xmm0
  movdqu xmmword ptr [xcx + xdx - 16], xmm0
  $$Return

align ALIGN_CODE
@@Above32:
  cmp xdx, 128
  ja @@Above128
  movdqu xmmword ptr [xcx], xmm0
  movdqu xmmword ptr [xcx + 16], xmm0
  cmp edx, 64
  jbe @F
  movdqu xmmword ptr [xcx + 32], xmm0
  movdqu xmmword ptr [xcx + 32 + 16], xmm0
  movdqu xmmword ptr [xcx + xdx - 64], xmm0
  movdqu xmmword ptr [xcx + xdx - 64 + 16], xmm0
@@:
  movdqu xmmword ptr [xcx + xdx - 32], xmm0
  movdqu xmmword ptr [xcx + xdx - 32 + 16], xmm0
  $$Return

align ALIGN_CODE
@@Above128:
  ;Fill the head and advance the pointer by 1..16 BYTEs up to an aligned address
  movdqu xmmword ptr [xcx], xmm0
  add xdx, xcx                                          ;xdx -> End of the memory block
if FILL_TYPE eq FILL_TYPE_WORD
  test cl, 1                                            ;Odd address => the aligned XMMWORDs begin
  jz @F                                                 ;  with the high BYTE of the fill value
  rol eax, 8
@@:
  movd xmm1, eax
  pshufd xmm1, xmm1, 0
else
  movdqa xmm1, xmm0                                     ;xmm1 = fill value for aligned addresses
endif
  add xcx, 16
  and xcx, -16                                          ;xcx -> Memory block, aligned
  sub xdx, xcx                                          ;xdx = remaining BYTEs
  cmp xdx, MF_SSE2_REP_MIN
  jae @@Large
  lea xdx, [xcx + xdx - 64]                             ;xdx -> Last 64 BYTEs

align ALIGN_CODE
@@Loop:
  movdqa xmmword ptr [xcx], xmm1
  movdqa xmmword ptr [xcx + 16], xmm1
  movdqa xmmword ptr [xcx + 32], xmm1
  movdqa xmmword ptr [xcx + 48], xmm1
  add xcx, 64
  cmp xcx, xdx
  jb @@Loop

@@Tail:
  ;Fill the last 64 BYTEs, they overlap those already filled
  movdqu xmmword ptr [xdx], xmm0
  movdqu xmmword ptr [xdx + 16], xmm0
  movdqu xmmword ptr [xdx + 32], xmm0
  movdqu xmmword ptr [xdx + 48], xmm0
  $$Return

align ALIGN_CODE
@@Large:
  add xdx, xcx                                          ;xdx -> End of the memory block
if TARGET_BITNESS eq 32
  push edi
else
  mov r9, rdi                                           ;Preserve rdi
endif
  movdqa xmmword ptr [xcx], xmm1                        ;rep stos is faster if the address is 32
  lea xdi, [xcx + 31]                                   ;  BYTE aligned => skip 0 or 16 BYTEs
  and xdi, -32
  mov xcx, xdx
  sub xcx, xdi                                          ;xcx = remaining BYTEs
  shr xcx, 2
  rep stosd
if TARGET_BITNESS eq 32
  pop edi
else
  mov rdi, r9
endif
  movdqu xmmword ptr [xdx - 16], xmm0
  $$Return
ProcName endp

OPTION PROC:DEFAULT
