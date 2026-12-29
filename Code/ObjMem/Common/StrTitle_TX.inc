; ==================================================================================================
; Title:      StrTitle_TX.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2023
;               - Initial release.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 code, jumps depending on the text removed.
;             Version C.1.2, December 2026
;               - SSE2, AVX2: 8 to 15 characters and the end of longer strings are converted with
;                 blocks that may overlap, no longer character by character.
;               - AVX2: calls the AVX2 variant of StrLength.
; ==================================================================================================



SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif

.const
align ALIGN_DATA
TITLE_CASE_TABLE label BYTE
;  NUL SOH STX ETX EDT ENQ ACK BEL  BS TAB  LF  VF  FF  CR  SO  SI
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
;  DLE DC1 DC2 DC3 DC4 NAK SYN ETB CAN BM  SUB ESC FS  GS  RS  US
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
;  SPC   !   "   #   $   %   &   '   (   )   *   +   ,   -   .   /
db 004,004,004,004,004,004,004,004,004,004,004,004,004,004,004,004  ;+,/
;    0   1   2   3   4   5   6   7   8   9   :   ;   <   =   >   ?
db 000,000,000,000,000,000,000,000,000,000,004,004,004,004,004,004  ;0..9
;    @   A   B   C   D   E   F   G   H   I   J   K   L   M   N   O
db 004,001,001,001,001,001,001,001,001,001,001,001,001,001,001,001  ;A..O
;    P   Q   R   S   T   U   V   W   X   Y   Z   [   \   ]   ^   _
db 001,001,001,001,001,001,001,001,001,001,001,004,004,004,004,004  ;P..Z
;    `   a   b   c   d   e   f   g   h   i   j   k   l   m   n   o
db 004,002,002,002,002,002,002,002,002,002,002,002,002,002,002,002  ;a..o
;    p   q   r   s   t   u   v   w   x   y   z   {   |   }   ~
db 002,002,002,002,002,002,002,002,002,002,002,004,004,004,004,000  ;p..z
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000
db 000,000,000,000,000,000,000,000,000,000,000,000,000,000,000,000

TC_IS_UPPER equ 1
TC_IS_LOWER equ 2
TC_IS_SEPAR equ 4

$StrLength textequ @CatStr(<StrLength>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)

if SIMD_BYTES ne 0
.const
align 16
STI_20       db 32 dup(20h)
STI_a        db 32 dup('a')
STI_0        db 32 dup('0')
STI_25       db 32 dup(25)
STI_9        db 32 dup(9)
STI_5E       db 32 dup(5Eh)
if TARGET_STR_TYPE eq STR_TYPE_WIDE
STI_WFF00    dw 16 dup(0FF00h)
endif

;Dst = Dst Instr Src. R = x or y selects the register size for AVX2. Dst and Src are numbers.
VecReg macro Instr:req, R:req, Dst:req, Src:req
  if SIMD_BYTES eq 32
    v&Instr R&mm&Dst, R&mm&Dst, R&mm&Src
  else
    Instr xmm&Dst, xmm&Src
  endif
endm

VecMem macro Instr:req, R:req, Dst:req, Src:req
  if SIMD_BYTES eq 32
    ifidn <R>, <y>
      v&Instr ymm&Dst, ymm&Dst, YMMWORD ptr Src
    else
      v&Instr xmm&Dst, xmm&Dst, XMMWORD ptr Src
    endif
  else
    Instr xmm&Dst, XMMWORD ptr Src
  endif
endm

VecCopy macro R:req, Dst:req, Src:req
  if SIMD_BYTES eq 32
    vmovdqa R&mm&Dst, R&mm&Src
  else
    movdqa xmm&Dst, xmm&Src
  endif
endm

;Change 16 (R = x) or 32 (R = y) characters at Addr.
;In/Out: register 5, lowest BYTE (y: highest BYTE) = FFh if a separator is in front of them.
;Half = 1: 8 characters (R = x).
TitleBlock macro R:req, Addr:req, Half:=<0>
  ;;Load
  if Half
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      if SIMD_BYTES eq 32
        vmovq xmm0, QWORD ptr [Addr]
      else
        movq xmm0, QWORD ptr [Addr]
      endif
    elseif SIMD_BYTES eq 32
      vmovdqu xmm0, XMMWORD ptr [Addr]
      vptest xmm0, XMMWORD ptr STI_WFF00
      jnz @@UnicodeHalf
      vpackuswb xmm0, xmm0, xmm0
    else
      movdqu xmm0, XMMWORD ptr [Addr]
      movdqa xmm2, xmm0
      pxor xmm3, xmm3
      pand xmm2, XMMWORD ptr STI_WFF00
      pcmpeqb xmm2, xmm3
      pmovmskb eax, xmm2
      cmp eax, 0FFFFh
      jne @@UnicodeHalf
      packuswb xmm0, xmm0
    endif
  else
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    if SIMD_BYTES eq 32
      vmovdqu R&mm0, [Addr]
    else
      movdqu xmm0, [Addr]
    endif
  else
    ifidn <R>, <y>
      vmovdqu ymm0, YMMWORD ptr [Addr]
      vmovdqu ymm1, YMMWORD ptr [Addr + 32]
      vpor ymm2, ymm0, ymm1
      vptest ymm2, YMMWORD ptr STI_WFF00
      jnz @@Unicode                                     ;;Characters > 255 don't change the state
      vpackuswb ymm0, ymm0, ymm1
      vpermq ymm0, ymm0, 11011000b
    elseif SIMD_BYTES eq 32
      vmovdqu xmm0, XMMWORD ptr [Addr]
      vmovdqu xmm1, XMMWORD ptr [Addr + 16]
      vpor xmm2, xmm0, xmm1
      vptest xmm2, XMMWORD ptr STI_WFF00
      jnz @@Unicode
      vpackuswb xmm0, xmm0, xmm1
    else
      movdqu xmm0, XMMWORD ptr [Addr]
      movdqu xmm1, XMMWORD ptr [Addr + 16]
      movdqa xmm2, xmm0
      por xmm2, xmm1
      pxor xmm3, xmm3
      pand xmm2, XMMWORD ptr STI_WFF00
      pcmpeqb xmm2, xmm3
      pmovmskb eax, xmm2
      cmp eax, 0FFFFh
      jne @@Unicode                                     ;;Characters > 255 don't change the state
      packuswb xmm0, xmm1
    endif
  endif
  endif
  ;;Letters
  VecCopy R, 1, 0
  VecMem por, R, 1, STI_20
  VecMem psubb, R, 1, STI_a
  VecCopy R, 2, 1
  VecMem pminub, R, 2, STI_25
  VecReg pcmpeqb, R, 1, 2                               ;;1 = letters
  ;;Separators = 20h to 7Eh, but no letters and digits
  VecCopy R, 2, 0
  VecMem psubb, R, 2, STI_20
  VecCopy R, 3, 2
  VecMem pminub, R, 3, STI_5E
  VecReg pcmpeqb, R, 2, 3
  VecCopy R, 3, 0
  VecMem psubb, R, 3, STI_0
  VecCopy R, 4, 3
  VecMem pminub, R, 4, STI_9
  VecReg pcmpeqb, R, 3, 4
  VecReg por, R, 3, 1
  VecReg pandn, R, 3, 2                                 ;;3 = separators
  ;;2 = characters behind a separator
  ifidn <R>, <y>
    vperm2i128 ymm2, ymm5, ymm3, 21h
    vpalignr ymm2, ymm3, ymm2, 15
    vmovdqa ymm5, ymm3
  elseif SIMD_BYTES eq 32
    vpslldq xmm2, xmm3, 1
    vpor xmm2, xmm2, xmm5
    vpsrldq xmm5, xmm3, 15
  else
    movdqa xmm2, xmm3
    pslldq xmm2, 1
    por xmm2, xmm5
    movdqa xmm5, xmm3
    psrldq xmm5, 15
  endif
  ;;Change bit 5 of the letters if needed
  VecMem pandn, R, 2, STI_20
  VecCopy R, 4, 0
  VecMem pand, R, 4, STI_20
  VecReg pxor, R, 2, 4
  VecReg pand, R, 2, 1
  if Half
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      VecReg pxor, x, 0, 2
      if SIMD_BYTES eq 32
        vmovq QWORD ptr [Addr], xmm0
      else
        movq QWORD ptr [Addr], xmm0
      endif
    elseif SIMD_BYTES eq 32
      vpmovzxbw xmm2, xmm2
      vpxor xmm2, xmm2, XMMWORD ptr [Addr]
      vmovdqu XMMWORD ptr [Addr], xmm2
    else
      pxor xmm1, xmm1
      punpcklbw xmm2, xmm1
      movdqu xmm3, XMMWORD ptr [Addr]
      pxor xmm2, xmm3
      movdqu XMMWORD ptr [Addr], xmm2
    endif
  elseif TARGET_STR_TYPE eq STR_TYPE_ANSI
    VecReg pxor, R, 0, 2
    if SIMD_BYTES eq 32
      vmovdqu [Addr], R&mm0
    else
      movdqu [Addr], xmm0
    endif
  else
    ifidn <R>, <y>
      vextracti128 xmm1, ymm2, 1
      vpmovzxbw ymm0, xmm2
      vpmovzxbw ymm1, xmm1
      vpxor ymm0, ymm0, YMMWORD ptr [Addr]
      vpxor ymm1, ymm1, YMMWORD ptr [Addr + 32]
      vmovdqu YMMWORD ptr [Addr], ymm0
      vmovdqu YMMWORD ptr [Addr + 32], ymm1
    else
      if SIMD_BYTES eq 32
        vpxor xmm1, xmm1, xmm1
      else
        pxor xmm1, xmm1
      endif
      VecCopy x, 0, 2
      VecReg punpcklbw, x, 0, 1
      VecReg punpckhbw, x, 2, 1
      if SIMD_BYTES eq 32
        vpxor xmm0, xmm0, XMMWORD ptr [Addr]
        vpxor xmm2, xmm2, XMMWORD ptr [Addr + 16]
        vmovdqu XMMWORD ptr [Addr], xmm0
        vmovdqu XMMWORD ptr [Addr + 16], xmm2
      else
        movdqu xmm3, XMMWORD ptr [Addr]
        movdqu xmm4, XMMWORD ptr [Addr + 16]
        pxor xmm0, xmm3
        pxor xmm2, xmm4
        movdqu XMMWORD ptr [Addr], xmm0
        movdqu XMMWORD ptr [Addr + 16], xmm2
      endif
    endif
  endif
endm

;Load register 5 with the state of the character in front of xsi. Uses eax and xcx.
LoadState macro UnicodeLabel:req
  movzx eax, CHR ptr [xsi - sizeof(CHR)]
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    cmp eax, 255
    ja UnicodeLabel
  endif
  lea xcx, TITLE_CASE_TABLE
  movzx eax, BYTE ptr [xcx + xax]
  shr eax, 2                                            ;;1 = separator
  neg eax
  movzx eax, al
  if SIMD_BYTES eq 32
    vmovd xmm5, eax
  else
    movd xmm5, eax
  endif
endm
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTitleA / StrTitleW (_SCL, _SSE2, _AVX2)
; Purpose:    Capitalize the first character of each word. The rest is converted to lowercase.
; Arguments:  Arg1: -> Source string.
; Return:     xax -> Formatted String.

.code
align ALIGN_CODE
if SIMD_BYTES eq 0
OPTION PROC:NONE
ProcName proc pString:POINTER
  if TARGET_BITNESS eq 32
    push ebx
    mov ecx, [esp + 8]
  else
    mov r8, rcx
    lea r9, TITLE_CASE_TABLE
  endif
  mov eax, TC_IS_SEPAR                                  ;Class of the previous character
  movzx edx, CHR ptr [xcx]
  test edx, edx
  jz @@Done
align ALIGN_CODE
@@Next:
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    cmp edx, 255
    ja @@Skip                                           ;Characters > 255 don't change the state
  endif
  if TARGET_BITNESS eq 32
    movzx ebx, BYTE ptr [TITLE_CASE_TABLE + edx]
    $Class textequ <ebx>
  else
    movzx r10d, BYTE ptr [r9 + rdx]
    $Class textequ <r10d>
  endif
  ;eax = 4: change small letters (class 2), eax = 0, 1, 2: change capital letters (class 1)
  shr eax, 2
  add eax, 1
  and eax, $Class                                       ;1 or 2 = change the case
  neg eax
  sbb eax, eax
  and eax, 20h
  xor edx, eax
  mov eax, $Class
  mov [xcx], $SubReg(edx, sizeof(CHR))
@@Skip:
  add xcx, sizeof(CHR)
  movzx edx, CHR ptr [xcx]
  test edx, edx
  jnz @@Next
@@Done:
  if TARGET_BITNESS eq 32
    mov eax, [esp + 8]                                  ;Return pString
    pop ebx
    ret 4
  else
    mov rax, r8
    ret
  endif
ProcName endp
OPTION PROC:DEFAULT

else
ProcName proc uses xbx xdi xsi pString:POINTER
  local pStop:POINTER

  if TARGET_BITNESS eq 32
    mov esi, pString
  else
    mov pString, rcx
    mov rsi, rcx
  endif
  invoke $StrLength, xsi
  mov ebx, TC_IS_SEPAR                                  ;Class of the previous character
  lea xdi, [xsi + sizeof(CHR)*xax]                      ;xdi -> ZTC
  cmp eax, 16
  jae @@Above15
  cmp eax, 8
  mov xax, xdi
  jb @@Scalar                                           ;Short strings don't need SIMD registers

; ----- 8 to 15 characters: 2 blocks that may overlap (a second conversion changes nothing) -----
  mov ecx, 0FFh
  if SIMD_BYTES eq 32
    vmovd xmm5, ecx
  else
    movd xmm5, ecx
  endif
  TitleBlock x, xsi, 1
  lea xsi, [xdi - 8*sizeof(CHR)]
  cmp xsi, pString
  je @@Done
  LoadState @@UnicodeHalf
  TitleBlock x, xsi, 1
  mov xax, pString
  ret
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
@@UnicodeHalf:
    mov xsi, pString                                    ;Convert the whole string again
    mov xax, xdi
    jmp @@Scalar
  endif

align ALIGN_CODE
@@Above15:
  mov eax, edi
  sub eax, esi
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1
  endif
  mov xcx, -1
  if SIMD_BYTES eq 32
    vmovd xmm5, ecx
    vpcmpeqb xmm5, xmm5, xmm5
    vinserti128 ymm5, ymm5, xmm5, 1
    cmp eax, 32
    jb @@Try16
@@Next32:
    TitleBlock y, xsi
    add xsi, 32*sizeof(CHR)
    lea xax, [xsi + 32*sizeof(CHR)]
    cmp xax, xdi
    jbe @@Next32
    vextracti128 xmm5, ymm5, 1
    vpsrldq xmm5, xmm5, 15
    jmp @@Check16
@@Try16:
    vpsrldq xmm5, xmm5, 15
  else
    pcmpeqb xmm5, xmm5
    psrldq xmm5, 15
  endif
@@Check16:
  lea xax, [xsi + 16*sizeof(CHR)]
  cmp xax, xdi
  ja @@Rest
@@Next16:
  TitleBlock x, xsi
  add xsi, 16*sizeof(CHR)
  lea xax, [xsi + 16*sizeof(CHR)]
  cmp xax, xdi
  jbe @@Next16

; ----- Less than 16 characters left: convert the last 16 characters -----
@@Rest:
  if SIMD_BYTES eq 32
    vzeroupper
  endif
  cmp xsi, xdi
  je @@Done
  lea xsi, [xdi - 16*sizeof(CHR)]
  LoadState @@Unicode
  TitleBlock x, xsi
  mov xax, pString
  ret

; ----- Up to 16 characters, xax -> end, ebx = class of the previous character -----
@@Unicode:
  if SIMD_BYTES eq 32
    vzeroupper
  endif
  xor ebx, ebx
  cmp xsi, pString
  je @@First
  mov xcx, xsi
@@:                                                     ;Search the class of the previous character
  sub xcx, sizeof(CHR)
  movzx edx, CHR ptr [xcx]
  cmp edx, 255
  jbe @F
  cmp xcx, pString
  jne @B
@@First:
  mov ebx, TC_IS_SEPAR
  jmp @@SetEnd
@@:
  lea xbx, TITLE_CASE_TABLE
  movzx ebx, BYTE ptr [xbx + xdx]
@@SetEnd:
  lea xax, [xsi + 16*sizeof(CHR)]
@@Scalar:
  cmp xsi, xax
  je @@Done
  if TARGET_BITNESS eq 32
    mov pStop, eax
    xStop textequ <pStop>
  else
    mov r8, rax
    xStop textequ <r8>
    lea r9, TITLE_CASE_TABLE
  endif
@@NextChar:
  movzx edx, CHR ptr [xsi]
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    cmp edx, 255
    ja @@Skip
  endif
  if TARGET_BITNESS eq 32
    movzx ecx, BYTE ptr [TITLE_CASE_TABLE + edx]
  else
    movzx ecx, BYTE ptr [r9 + rdx]
  endif
  shr ebx, 2
  add ebx, 1
  and ebx, ecx                                          ;1 or 2 = change the case
  neg ebx
  sbb ebx, ebx
  and ebx, 20h
  xor edx, ebx
  mov ebx, ecx
  mov [xsi], $SubReg(edx, sizeof(CHR))
@@Skip:
  add xsi, sizeof(CHR)
  cmp xsi, xStop
  jne @@NextChar
  cmp xsi, xdi
  je @@Done
  ;Continue with blocks of 16 characters
  shr ebx, 2
  neg ebx
  and ebx, 0FFh
  if SIMD_BYTES eq 32
    vmovd xmm5, ebx
  else
    movd xmm5, ebx
  endif
  jmp @@Check16
@@Done:
  mov xax, pString
  ret
ProcName endp
endif
