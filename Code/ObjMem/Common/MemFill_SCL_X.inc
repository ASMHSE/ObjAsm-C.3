; ==================================================================================================
; Title:      MemFill_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Common code of MemFillB_SCL, MemFillW_SCL and MemZero_SCL.
;                 Before including this file, define ProcName and FILL_TYPE.
;               - Page safe: only BYTEs that belong to the memory block are written and nothing
;                 is read from memory.
;               - Only general purpose registers and string instructions are used.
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
;   33 ..                 65 ..          Loop, 4 XWORDs per iteration, aligned
;   MF_SCL_REP_MIN ..                    rep stos
;
;   MF_SCL_REP_MIN applies to the BYTEs that remain after the address has been aligned. It was
;   measured on an i7-4770K (Haswell).

ifndef MF_SCL_REP_MIN
  if TARGET_BITNESS eq 32
    MF_SCL_REP_MIN = 160h
  else
    MF_SCL_REP_MIN = 2C0h
  endif
endif

FILL_TYPE_ZERO    equ 0
FILL_TYPE_BYTE    equ 1
FILL_TYPE_WORD    equ 2

; --------------------------------------------------------------------------------------------------
; Macro:      $$FillX
; Purpose:    Store the fill value in consecutive XWORDs.
; Arguments:  Arg1: Address of the first XWORD.
;             Arg2: Number of XWORDs.

$$FillX macro Addr:req, Count:req
  local Offs
  Offs = 0
  repeat Count
    mov XWORD ptr [Addr + Offs], xax
    Offs = Offs + sizeof(XWORD)
  endm
endm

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
; Procedure:  MemFillB_SCL / MemFillW_SCL / MemZero_SCL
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
  imul eax, eax, 01010101h                             ;xax = fill value in all BYTEs
else
  movzx eax, r8b
  mov r9, 0101010101010101h
  imul rax, r9
endif
else
if TARGET_BITNESS eq 32
  movzx eax, WORD ptr [esp + 12]
  imul eax, eax, 00010001h                             ;xax = fill value in all WORDs
else
  movzx eax, r8w
  mov r9, 0001000100010001h
  imul rax, r9
endif
endif
  cmp xdx, 2*sizeof(XWORD)
  ja @@Above2X
  cmp edx, sizeof(XWORD)
  jb @@Below1X
  $$FillX xcx, 1
  $$FillX <xcx + xdx - sizeof(XWORD)>, 1
  $$Return

align ALIGN_CODE
@@Below1X:
if TARGET_BITNESS eq 64
  cmp edx, 4
  jb @F
  mov DWORD ptr [rcx], eax
  mov DWORD ptr [rcx + rdx - 4], eax
  $$Return
@@:
endif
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
@@Above2X:
  cmp xdx, 8*sizeof(XWORD)
  ja @@Above8X
  $$FillX xcx, 2
  cmp edx, 4*sizeof(XWORD)
  jbe @F
  $$FillX <xcx + 2*sizeof(XWORD)>, 2
  $$FillX <xcx + xdx - 4*sizeof(XWORD)>, 2
@@:
  $$FillX <xcx + xdx - 2*sizeof(XWORD)>, 2
  $$Return

align ALIGN_CODE
@@Above8X:
  ;Fill the head and advance the pointer by 1..sizeof(XWORD) BYTEs up to an aligned address
  $$FillX xcx, 1
  add xdx, xcx                                          ;xdx -> End of the memory block
if FILL_TYPE eq FILL_TYPE_WORD
  test cl, 1                                            ;Odd address => aligned XWORDs begin with
  jz @F                                                 ;  the high BYTE of the fill value
  rol xax, 8
@@:
endif
  add xcx, sizeof(XWORD)
  and xcx, -sizeof(XWORD)                               ;xcx -> Memory block, aligned
  sub xdx, xcx                                          ;xdx = remaining BYTEs
  cmp xdx, MF_SCL_REP_MIN
  jae @@Large
  lea xdx, [xcx + xdx - 4*sizeof(XWORD)]                ;xdx -> Last 4 XWORDs

align ALIGN_CODE
@@Loop:
  $$FillX xcx, 4
  add xcx, 4*sizeof(XWORD)
  cmp xcx, xdx
  jb @@Loop

  ;Fill the last 4 XWORDs, they overlap those already filled
if FILL_TYPE eq FILL_TYPE_WORD
  test dl, 1
  jz @F
  rol xax, 8                                            ;Restore the order of the BYTEs
@@:
endif
  $$FillX xdx, 4
  $$Return

align ALIGN_CODE
@@Large:
  ;rep stos is faster if the address is 32 BYTE aligned => fill 32 BYTEs and skip 0..31 of them
  $$FillX xcx, 32/sizeof(XWORD)
  add xdx, xcx                                          ;xdx -> End of the memory block
if TARGET_BITNESS eq 32
  push edi
else
  mov r9, rdi                                           ;Preserve rdi
endif
  lea xdi, [xcx + 31]
  and xdi, -32
  mov xcx, xdx
  sub xcx, xdi                                          ;xcx = remaining BYTEs
if TARGET_BITNESS eq 32
  shr ecx, 2
  rep stosd
  pop edi
else
  shr rcx, 3
  rep stosq
  mov rdi, r9
endif
if FILL_TYPE eq FILL_TYPE_WORD
  test dl, 1
  jz @F
  rol xax, 8                                            ;Restore the order of the BYTEs
@@:
endif
  $$FillX <xdx - sizeof(XWORD)>, 1                      ;Tail
  $$Return
ProcName endp

OPTION PROC:DEFAULT
