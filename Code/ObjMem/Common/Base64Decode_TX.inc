; ==================================================================================================
; Title:      Base64Encode_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2023.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, October 2024
;               - Decode table added.
;               - Bug corrections.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX2 code.
;               - The SIMD code is used with the 2 decode tables of ObjMem. Other tables are
;                 processed with the scalar code.
;               - Data without padding is accepted. Before, more characters than available were
;                 read if their number was not a multiple of 4.
; ==================================================================================================


externdef BASE64_DEFAULT_DECODE_TABLE:BYTE
externdef BASE64_URL_DECODE_TABLE:BYTE

SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64Decode
; Purpose:    Decode a CHR stream using the BASE64 algoritm.
; Arguments:  Arg1: -> Encoded CHR data buffer.
;             Arg2: Encoded data size in BYTEs. The padding characters may be missing.
;             Arg3: Decode table. If NULL, BASE64_DEFAULT_DECODE_TABLE is used.
;                   BASE64_URL_DECODE_TABLE can be used to decode URL content.
; Return:     xax -> Decoded data. When no longer needed, it should be freed using MemFree.
;             ecx = Decoded data size in BYTEs.
;             On error, xax and ecx are zero.
; Links:      https://en.wikipedia.org/wiki/Base64
;             https://datatracker.ietf.org/doc/html/rfc4648
;
; Layout:
;                    -----------------------------------------------
;                   |  a  |  b  |  c  |  d  |  e  |  f  |  g  |  h  |
;                   |-----------------------------------------------|
;                   |   A   |   B   |   C   |   D   |   E   |   F   |
;                    -----------------------------------------------
;                    -----------------------------------------------
;                   |  a  |  b  |  c  |  d  |  e  |  f  |  g  |  =  |   Input chars (= means 3Dh)
;                   |-----------------------------------------------
;                   |   A   |   B   |   C   |   D   |   E   |           Output data
;                    ---------------------------------------
;                    -----------------------------------------------
;                   |  a  |  b  |  c  |  d  |  e  |  f  |  =  |  =  |
;                   |-----------------------------------------------
;                   |   A   |   B   |   C   |   D   |
;                    -------------------------------

BASE64_PADDING equ '='

;Load character Index and convert it to its value. In: xbx -> table. Reg32 < 0 if it is invalid.
B64Value macro Reg32:req, Index:req, ErrorLabel:=<@@Error>
  movzx Reg32, CHR ptr [xsi + (Index)*sizeof(CHR)]
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    cmp Reg32, 255
    ja ErrorLabel
  endif
  movsx Reg32, BYTE ptr [xbx + $SubReg(Reg32, @WordSize)]
endm

if SIMD_BYTES eq 32
.const
align 16
B64_0F       db 32 dup(0Fh)
B64_8        db 32 dup(8)
B64_Mul1     dd 8 dup(01400140h)
B64_Mul2     dd 8 dup(00011000h)
B64_Pack     db 2,1,0, 6,5,4, 10,9,8, 14,13,12, 4 dup(80h)
B64_Perm     dd 0, 1, 2, 4, 5, 6, 7, 7
;Tables indexed with the lower and the upper 4 bits. A character is invalid if they have a common
;bit. 3rd table: offset from the character to its value, the character 63 uses the index + 8.
B64_Tables   label BYTE
  db  85,  65,  65,  65,  65,  65,  65,  65,  65,  65,  67, 106, 107, 107, 107, 106
  db  64,  64,   1,   2,   4,   8,  16,  32,  64,  64,  64,  64,  64,  64,  64,  64
  db   0,   0,  19,   4, 191, 191, 185, 185,   0,   0,  16,   0,   0,   0,   0,   0
             db 16 dup('/')
B64_TablesUrl label BYTE
  db  85,  65,  65,  65,  65,  65,  65,  65,  65,  65,  67, 107, 107, 106, 107,  99
  db  64,  64,   1,   2,   4,   8,  16,  32,  64,  64,  64,  64,  64,  64,  64,  64
  db   0,   0,  17,   4, 191, 191, 185, 185,   0,   0,   0,   0,   0, 224,   0,   0
             db 16 dup('_')
endif

if SIMD_BYTES eq 16
.const
align 16
B64_LoA      db 16 dup('A')
B64_LoB      db 16 dup('a' - 'A')
B64_Lo0      db 16 dup('0')
B64_25       db 16 dup(25)
B64_9        db 16 dup(9)
B64_OfsA     db 16 dup(-65)
B64_OfsB     db 16 dup(-71)
B64_Ofs0     db 16 dup(4)
B64_W0FC0    dw 8 dup(0FC0h)
B64_WMul     dw 4 dup(1000h, 1)
B64_DFF00    dd 4 dup(0000FF00h)
;Characters 62 and 63 and their offsets
B64_Special  db 16 dup('+')
             db 16 dup(62 - '+')
             db 16 dup('/')
             db 16 dup(63 - '/')
B64_SpecialUrl db 16 dup('-')
             db 16 dup(62 - '-')
             db 16 dup('_')
             db 16 dup(63 - '_')
endif

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pEncDataBuffer:POINTER, dEncDataSize:DWORD, pDecodeTable:POINTER
  local pDecodedDataBuffer:POINTER, dCount:DWORD, dBytes:DWORD

if TARGET_BITNESS eq 32
  mov esi, pEncDataBuffer
  mov eax, dEncDataSize
  mov ebx, pDecodeTable
else
  mov rsi, rcx
  mov eax, edx
  mov rbx, r8
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr eax, 1                                            ;Size in BYTEs -> character count
endif
  test xsi, xsi
  jz @@Fail
  test eax, eax
  jz @@Fail
  mov dCount, eax
  shr eax, 2
  lea eax, [xax + 2*xax + 32]                           ;Up to 8 BYTEs are written behind the data
  mov dBytes, eax
  MemAlloc dBytes
  test xax, xax
  jz @@Fail
  mov pDecodedDataBuffer, xax
  mov xdi, xax
  test xbx, xbx
  jnz @F
  lea xbx, BASE64_DEFAULT_DECODE_TABLE
@@:

if SIMD_BYTES ne 0
; ----- 32 or 16 characters per step -----
  mov ecx, dCount                                       ;ecx = remaining characters
  cmp ecx, SIMD_BYTES
  jb @@Scalar
  if SIMD_BYTES eq 32
    lea xdx, B64_Tables
    lea xax, BASE64_DEFAULT_DECODE_TABLE
    cmp xbx, xax
    je @F
    lea xdx, B64_TablesUrl
  else
    lea xdx, B64_Special
    lea xax, BASE64_DEFAULT_DECODE_TABLE
    cmp xbx, xax
    je @F
    lea xdx, B64_SpecialUrl
  endif
    lea xax, BASE64_URL_DECODE_TABLE
    cmp xbx, xax
    jne @@Scalar                                        ;Unknown table
@@:
  if SIMD_BYTES eq 32
    vmovdqu ymm5, YMMWORD ptr B64_0F
    vpxor xmm4, xmm4, xmm4
align ALIGN_CODE
@@Block:
    vmovdqu ymm0, YMMWORD ptr [xsi]
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      vpackuswb ymm0, ymm0, YMMWORD ptr [xsi + 32]      ;Characters > 255 give 0 or 255
      vpermq ymm0, ymm0, 11011000b
    endif
    vpsrld ymm1, ymm0, 4
    vpand ymm1, ymm1, ymm5                              ;Upper 4 bits
    vpand ymm2, ymm0, ymm5                              ;Lower 4 bits
    vbroadcasti128 ymm3, OWORD ptr [xdx]
    vpshufb ymm2, ymm3, ymm2
    vbroadcasti128 ymm3, OWORD ptr [xdx + 16]
    vpshufb ymm3, ymm3, ymm1
    vpand ymm2, ymm2, ymm3
    vpcmpeqb ymm2, ymm2, ymm4
    vpmovmskb eax, ymm2
    cmp eax, -1
    jne @@BlockEnd                                      ;Padding or invalid character
    vbroadcasti128 ymm3, OWORD ptr [xdx + 48]
    vpcmpeqb ymm3, ymm3, ymm0
    vpand ymm3, ymm3, YMMWORD ptr B64_8
    vpor ymm1, ymm1, ymm3
    vbroadcasti128 ymm3, OWORD ptr [xdx + 32]
    vpshufb ymm1, ymm3, ymm1
    vpaddb ymm0, ymm0, ymm1                             ;32 values of 6 bits
    vpmaddubsw ymm0, ymm0, YMMWORD ptr B64_Mul1
    vpmaddwd ymm0, ymm0, YMMWORD ptr B64_Mul2
    vbroadcasti128 ymm3, OWORD ptr B64_Pack
    vmovdqu ymm1, YMMWORD ptr B64_Perm
    vpshufb ymm0, ymm0, ymm3
    vpermd ymm0, ymm1, ymm0
    vmovdqu YMMWORD ptr [xdi], ymm0                     ;24 BYTEs
    add xsi, 32*sizeof(CHR)
    add xdi, 24
    sub ecx, 32
    cmp ecx, 32
    jae @@Block
@@BlockEnd:
    vzeroupper
  else
align ALIGN_CODE
@@Block:
    movdqu xmm0, XMMWORD ptr [xsi]
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      movdqu xmm1, XMMWORD ptr [xsi + 16]
      packuswb xmm0, xmm1                               ;Characters > 255 give 0 or 255
    endif
    movdqa xmm1, xmm0
    movdqa xmm2, xmm0
    psubb xmm1, XMMWORD ptr B64_LoA
    psubb xmm2, XMMWORD ptr B64_Lo0
    movdqa xmm3, xmm1
    movdqa xmm4, xmm2
    pminub xmm3, XMMWORD ptr B64_25
    pminub xmm4, XMMWORD ptr B64_9
    pcmpeqb xmm3, xmm1                                  ;Capital letters
    pcmpeqb xmm4, xmm2                                  ;Digits
    psubb xmm1, XMMWORD ptr B64_LoB
    pand xmm3, XMMWORD ptr B64_OfsA
    movdqa xmm2, xmm1
    pand xmm4, XMMWORD ptr B64_Ofs0
    pminub xmm2, XMMWORD ptr B64_25
    por xmm3, xmm4
    pcmpeqb xmm2, xmm1                                  ;Small letters
    movdqa xmm1, XMMWORD ptr [xdx]
    movdqa xmm4, XMMWORD ptr [xdx + 32]
    pand xmm2, XMMWORD ptr B64_OfsB
    pcmpeqb xmm1, xmm0
    pcmpeqb xmm4, xmm0
    por xmm3, xmm2
    pand xmm1, XMMWORD ptr [xdx + 16]
    pand xmm4, XMMWORD ptr [xdx + 48]
    por xmm3, xmm1
    por xmm3, xmm4                                      ;Offsets, 0 = invalid character
    pxor xmm5, xmm5
    paddb xmm0, xmm3                                    ;16 values of 6 bits
    pcmpeqb xmm5, xmm3
    pmovmskb eax, xmm5
    test eax, eax
    jnz @@Scalar                                        ;Padding or invalid character
    movdqa xmm1, xmm0
    psllw xmm0, 6
    psrlw xmm1, 8
    pand xmm0, XMMWORD ptr B64_W0FC0
    por xmm0, xmm1                                      ;12 bits per WORD
    pmaddwd xmm0, XMMWORD ptr B64_WMul                  ;24 bits per DWORD, wrong BYTE order
    movdqa xmm1, xmm0
    movdqa xmm2, xmm0
    psrld xmm1, 16
    pand xmm2, XMMWORD ptr B64_DFF00
    pslld xmm0, 16
    por xmm1, xmm2
    por xmm0, xmm1                                      ;The 4th BYTE is overwritten
    movd DWORD ptr [xdi], xmm0
    pshufd xmm1, xmm0, 01010101b
    pshufd xmm2, xmm0, 10101010b
    pshufd xmm3, xmm0, 11111111b
    movd DWORD ptr [xdi + 3], xmm1
    movd DWORD ptr [xdi + 6], xmm2
    movd DWORD ptr [xdi + 9], xmm3
    add xsi, 16*sizeof(CHR)
    add xdi, 12
    sub ecx, 16
    cmp ecx, 16
    jae @@Block
  endif
@@Scalar:
  mov dCount, ecx
endif

; ----- 4 characters per step -----
  sub dCount, 4
  jb @@Last
align ALIGN_CODE
@@Next:
  B64Value eax, 0, @@Group
  B64Value ecx, 1, @@Group
  shl eax, 6
  or eax, ecx
  B64Value edx, 2, @@Group
  B64Value ecx, 3, @@Group
  shl eax, 6
  or eax, edx
  shl eax, 6
  or eax, ecx
  js @@Group                                            ;Padding or invalid character
  shl eax, 8
  add xsi, 4*sizeof(CHR)
  bswap eax
  mov [xdi], eax                                        ;3 BYTEs + 1
  add xdi, 3
  sub dCount, 4
  jae @@Next

; ----- Characters without padding -----
@@Last:
  add dCount, 4
  jz @@Done
  cmp dCount, 2
  jb @@Error                                            ;1 character contains only 6 bits
  jmp @@Special
@@Group:
  mov dCount, 4

; ----- 4 characters, one of them is no valid character, or the last 2 or 3 characters -----
@@Special:
  B64Value eax, 0
  B64Value ecx, 1
  shl eax, 6
  or eax, ecx
  js @@Error
  mov edx, eax
  shr edx, 4
  mov [xdi], dl
  add xdi, 1
  cmp dCount, 2
  je @@Done
  cmp CHR ptr [xsi + 2*sizeof(CHR)], BASE64_PADDING
  je @@Done
  B64Value ecx, 2
  shl eax, 6
  or eax, ecx
  js @@Error
  mov edx, eax
  shr edx, 2
  mov [xdi], dl
  add xdi, 1
  cmp dCount, 3
  je @@Done
  cmp CHR ptr [xsi + 3*sizeof(CHR)], BASE64_PADDING
  je @@Done
@@Error:
  MemFree pDecodedDataBuffer
@@Fail:
  xor eax, eax
  xor ecx, ecx
  ret

@@Done:
  mov xax, pDecodedDataBuffer
  mov xcx, xdi
  sub xcx, xax                                          ;ecx = decoded data size
  ret
ProcName endp
