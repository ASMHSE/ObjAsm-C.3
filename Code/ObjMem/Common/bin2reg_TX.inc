; ==================================================================================================
; Title:      bin2reg_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2023
;               - Initial release.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - 4 or 8 characters (WIDE: 2 or 4) are converted at the same time. No page behind
;                 the one that contains the end of the string is read.
;               - 32 bit QWORD versions included.
; ==================================================================================================


BLOCK_CHARS equ @WordSize/sizeof(CHR)                   ;Characters converted at the same time

if TARGET_BITNESS eq 64
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    BLOCK_LOW   equ 0001000100010001h                   ;Lowest bit of each character
    BLOCK_ZERO  equ 0030003000300030h                   ;"0000"
    BLOCK_MAGIC equ 8000400020001000h                   ;Collects the bits in the highest ones
  else
    BLOCK_LOW   equ 0101010101010101h
    BLOCK_ZERO  equ 3030303030303030h
    BLOCK_MAGIC equ 8040201008040201h
  endif
  $Low   textequ <r8>
  $Zero  textequ <r9>
  $Magic textequ <r10>
  $Tmp   textequ <r11>
  $TmpD  textequ <r11d>
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    BLOCK_LOW   equ 00010001h
    BLOCK_ZERO  equ 00300030h
    BLOCK_MAGIC equ 80004000h
  else
    BLOCK_LOW   equ 01010101h
    BLOCK_ZERO  equ 30303030h
    BLOCK_MAGIC equ 80402010h
  endif
  $Low   textequ <BLOCK_LOW>
  $Zero  textequ <BLOCK_ZERO>
  $Magic textequ <BLOCK_MAGIC>
  $Tmp   textequ <ebx>
  $TmpD  textequ <ebx>
endif

if (TARGET_BITNESS eq 32) and (BIT_COUNT eq 64)
  $High textequ <esi>                                   ;High DWORD of the result
endif

;Convert one block of characters
ConvertBlock macro
  local Load
  mov edx, ecx
  and edx, PAGESIZE - 1
  cmp edx, PAGESIZE - @WordSize
  jbe Load
  ??CharPos = 0
  repeat BLOCK_CHARS                                    ;The block may cross a page border
    movzx edx, CHR ptr [xcx + sizeof(CHR)*??CharPos]
    sub edx, "0"
    cmp edx, 1
    ja @@Singles
    ??CharPos = ??CharPos + 1
  endm
Load:
  mov xdx, [xcx]
  mov $Tmp, $Low
  xor xdx, $Zero                                        ;Valid characters => 0 or 1
  or $Tmp, xdx
  xor $Tmp, $Low
  jnz @@Tail                                            ;Other characters found
  imul xdx, $Magic
  add xcx, @WordSize
  shr xdx, TARGET_BITNESS - BLOCK_CHARS
  AppendBits BLOCK_CHARS
endm

;Shift the result and insert the bits of xdx
AppendBits macro Count:req
  ifdef $High
    shld $High, eax, Count
  endif
  shl xax, Count
  or xax, xdx
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  bin2byteA / bin2byteW up to bin2qwordA / bin2qwordW
; Purpose:    Conversion of an input string that contains a binary number in the form of a
;             sequence of "0" and "1" into a BYTE, WORD, DWORD or QWORD.
; Arguments:  Arg1: -> Input string.
; Return:     al, ax, eax, rax, edx::eax = Number.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
if TARGET_BITNESS eq 32
  push ebx
  ifdef $High
    push esi
    xor esi, esi
    mov ecx, [esp + 12]                                 ;ecx -> String
  else
    mov ecx, [esp + 8]
  endif
else
  mov r8, BLOCK_LOW
  mov r9, BLOCK_ZERO
  mov r10, BLOCK_MAGIC
endif
  xor eax, eax
  repeat BIT_COUNT/BLOCK_CHARS
    ConvertBlock
  endm
@@Exit:
if TARGET_BITNESS eq 32
  ifdef $High
    mov edx, esi
    pop esi
  endif
  pop ebx
  ret 4
else
  ret
endif

@@Tail:
  bsf $Tmp, $Tmp
  and $TmpD, -8*sizeof(CHR)                             ;Number of valid bits in xdx
  jz @@Exit
  mov ecx, TARGET_BITNESS
  and xdx, $Low
  sub ecx, $TmpD
  shl xdx, cl                                           ;Remove the characters behind them
  mov ecx, $TmpD
  imul xdx, $Magic
  shr ecx, $Log2(8*sizeof(CHR))                         ;ecx = number of valid characters
  shr xdx, TARGET_BITNESS - BLOCK_CHARS
  AppendBits cl
  jmp @@Exit

@@Singles:                                              ;The string ends within the next characters
  movzx edx, CHR ptr [xcx]
  add xcx, sizeof(CHR)
  sub edx, "0"
  cmp edx, 1
  ja @@Exit
  AppendBits 1
  jmp @@Singles
ProcName endp

OPTION PROC:DEFAULT
