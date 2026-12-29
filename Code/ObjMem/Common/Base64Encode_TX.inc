; ==================================================================================================
; Title:      Base64Encode_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2023.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, October 2024
;               - Encode alphabet added.
;               - Bug corrections.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX2 code.
;               - The SIMD code is used with the 2 alphabets of ObjMem. Other alphabets are
;                 processed with the scalar code.
; ==================================================================================================


externdef BASE64_DEFAULT_ALPHABET:CHRA
externdef BASE64_URL_ALPHABET:CHRA

SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif
SIMD_READ = 28                                          ;BYTEs read by one step
if SIMD_BYTES eq 16
  SIMD_READ = 13
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64Encode
; Purpose:    Encode a data stream using the BASE64 algoritm. The output stream contains ANSI
;             characters from the passed alphabet (BASE64_DEFAULT_ALPHABET, BASE64_URL_ALPHABET)
; Arguments:  Arg1: -> Input data buffer.
;             Arg2: Input data size in BYTEs.
;             Arg3: Character alphabet used to encode the data. If NULL, BASE64_DEFAULT_ALPHABET
;                   is used. BASE64_URL_ALPHABET can be used to encode URL content.
; Return:     xax -> Buffer containing the encoded data. When no longer needed, it should be
;                    released using MemFree.
;             ecx = Encoded data size in BYTEs, always a multiple of 4*sizeof(CHR)
; Links:      https://en.wikipedia.org/wiki/Base64
;             https://datatracker.ietf.org/doc/html/rfc4648
; Note:       No ZTC is added to the encoded buffer.
;
; Layout:
;                    -----------------------------------------------
; Remaninder = 0    |   A   |   B   |   C   |   D   |   E   |   F   |
;                   |-----------------------------------------------|
; 8R0               |  a  |  b  |  c  |  d  |  e  |  f  |  g  |  h  |
;                    -----------------------------------------------
;                    -----------------------------------------------
; Remaninder = 4    |   A   |   B   |   C   |   D   |   E   |XXXXXXX|   Data (X: don't touched BYTE)
;                   |-----------------------------------------------|
; 6R4               |  a  |  b  |  c  |  d  |  e  |  f  |  g  |  =  |   Output chars ('=' padding)
;                    -----------------------------------------------
;                    -----------------------------------------------
; Remaninder = 2    |   A   |   B   |   C   |   D   |XXXXXXX|XXXXXXX|
;                   |-----------------------------------------------|
; 5R2               |  a  |  b  |  c  |  d  |  e  |  f  |  =  |  =  |
;                    -----------------------------------------------

BASE64_PADDING equ '='

;Write the character of bits 0 to 5 of ecx. xbx -> alphabet, ecx is destroyed.
B64Char macro Index:req
  and ecx, 63
  movzx ecx, BYTE ptr [xbx + xcx]
  mov [xdi + Index*sizeof(CHR)], $SubReg(ecx, sizeof(CHR))
endm

if SIMD_BYTES eq 32
.const
align 16
B64_Shuffle  db 1,0,2,1, 4,3,5,4, 7,6,8,7, 10,9,11,10, 1,0,2,1, 4,3,5,4, 7,6,8,7, 10,9,11,10
B64_AndHi    dd 8 dup(0FC0FC00h)
B64_MulHi    dd 8 dup(04000040h)
B64_AndLo    dd 8 dup(003F03F0h)
B64_MulLo    dd 8 dup(01000010h)
B64_51       db 32 dup(51)
B64_26       db 32 dup(26)
B64_13       db 32 dup(13)
;Offset from the 6 bit value to the character: a..z, 0..9 (10 times), value 62, value 63, A..Z
B64_Offsets  label BYTE
  db  71, 252, 252, 252, 252, 252, 252, 252, 252, 252, 252, 237, 240,  65,   0,   0
B64_OffsetsUrl label BYTE
  db  71, 252, 252, 252, 252, 252, 252, 252, 252, 252, 252, 239,  32,  65,   0,   0
endif

if SIMD_BYTES eq 16
.const
align 16
B64_And0     dd 4 dup(0000003Fh)
B64_And1a    dd 4 dup(00003000h)
B64_And1b    dd 4 dup(00000F00h)
B64_And2a    dd 4 dup(003C0000h)
B64_And2b    dd 4 dup(00030000h)
B64_And3     dd 4 dup(3F000000h)
B64_A        db 16 dup('A')
B64_25       db 16 dup(25)
B64_51       db 16 dup(51)
B64_6        db 16 dup(6)
B64_75       db 16 dup(75)
B64_61       db 16 dup(61)
B64_62       db 16 dup(62)
;Corrections of the values above 61 and of value 63
B64_Special  db 16 dup('+' - 58)
             db 16 dup('/' - '+' - 1)
B64_SpecialUrl db 16 dup('-' - 58)
             db 16 dup('_' - '-' - 1)
endif

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDataBuffer:POINTER, dDataSize:DWORD, pAlphabet:POINTER
  local pEncodedDataBuffer:POINTER, dEncodedDataSize:DWORD, dCount:DWORD

if TARGET_BITNESS eq 32
  mov esi, pDataBuffer
  mov eax, dDataSize
  mov ebx, pAlphabet
else
  mov rsi, rcx
  mov eax, edx
  mov rbx, r8
endif
  xor ecx, ecx
  test xsi, xsi
  jz @@Fail
  test eax, eax
  jz @@Fail
  mov dCount, eax
  add eax, 2
  mov edx, 0AAAAAAABh
  mul edx
  shr edx, 1                                            ;edx = number of groups of 3 BYTEs
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shl edx, 3
else
  shl edx, 2
endif
  mov dEncodedDataSize, edx
  MemAlloc dEncodedDataSize
  test xax, xax
  jz @@Fail
  mov pEncodedDataBuffer, xax
  mov xdi, xax
  mov eax, dCount                                       ;eax = remaining BYTEs
  test xbx, xbx
  jnz @F
  lea xbx, BASE64_DEFAULT_ALPHABET
@@:

if SIMD_BYTES ne 0
; ----- 24 or 12 BYTEs per step -----
  cmp eax, SIMD_READ
  jb @@Scalar
  if SIMD_BYTES eq 32
    lea xdx, B64_Offsets
    lea xcx, BASE64_DEFAULT_ALPHABET
    cmp xbx, xcx
    je @F
    lea xdx, B64_OffsetsUrl
  else
    lea xdx, B64_Special
    lea xcx, BASE64_DEFAULT_ALPHABET
    cmp xbx, xcx
    je @F
    lea xdx, B64_SpecialUrl
  endif
    lea xcx, BASE64_URL_ALPHABET
    cmp xbx, xcx
    jne @@Scalar                                        ;Unknown alphabet
@@:
  if SIMD_BYTES eq 32
    vbroadcasti128 ymm5, OWORD ptr [xdx]                ;Offsets
    vmovdqu ymm4, YMMWORD ptr B64_Shuffle
align ALIGN_CODE
@@Block:
    vmovdqu xmm0, XMMWORD ptr [xsi]
    vinserti128 ymm0, ymm0, XMMWORD ptr [xsi + 12], 1
    vpshufb ymm0, ymm0, ymm4                            ;Each DWORD: b1 b0 b2 b1
    vpand ymm1, ymm0, YMMWORD ptr B64_AndHi
    vpand ymm0, ymm0, YMMWORD ptr B64_AndLo
    vpmulhuw ymm1, ymm1, YMMWORD ptr B64_MulHi
    vpmullw ymm0, ymm0, YMMWORD ptr B64_MulLo
    vpor ymm0, ymm0, ymm1                               ;32 values of 6 bits
    vpsubusb ymm1, ymm0, YMMWORD ptr B64_51             ;0 = letter, 1..12 = digit, 62, 63
    vmovdqu ymm2, YMMWORD ptr B64_26
    vpcmpgtb ymm2, ymm2, ymm0                           ;-1 = capital letter
    vpand ymm2, ymm2, YMMWORD ptr B64_13
    vpor ymm1, ymm1, ymm2
    vpshufb ymm1, ymm5, ymm1
    vpaddb ymm0, ymm0, ymm1
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      vextracti128 xmm1, ymm0, 1
      vpmovzxbw ymm0, xmm0
      vpmovzxbw ymm1, xmm1
      vmovdqu YMMWORD ptr [xdi], ymm0
      vmovdqu YMMWORD ptr [xdi + 32], ymm1
    else
      vmovdqu YMMWORD ptr [xdi], ymm0
    endif
    add xsi, 24
    add xdi, 32*sizeof(CHR)
    sub eax, 24
    cmp eax, SIMD_READ
    jae @@Block
    vzeroupper
  else
align ALIGN_CODE
@@Block:
    movd xmm0, DWORD ptr [xsi]
    movd xmm1, DWORD ptr [xsi + 3]
    movd xmm2, DWORD ptr [xsi + 6]
    movd xmm3, DWORD ptr [xsi + 9]
    punpckldq xmm0, xmm1
    punpckldq xmm2, xmm3
    punpcklqdq xmm0, xmm2                               ;Each DWORD: b0 b1 b2 xx
    movdqa xmm1, xmm0
    movdqa xmm2, xmm0
    movdqa xmm3, xmm0
    movdqa xmm4, xmm0
    psrld xmm1, 2
    pslld xmm2, 12
    pslld xmm3, 10
    pand xmm1, XMMWORD ptr B64_And0
    pand xmm2, XMMWORD ptr B64_And1a
    pand xmm3, XMMWORD ptr B64_And2a
    por xmm1, xmm2
    movdqa xmm2, xmm0
    por xmm1, xmm3
    psrld xmm4, 4
    psrld xmm2, 6
    pslld xmm0, 8
    pand xmm4, XMMWORD ptr B64_And1b
    pand xmm2, XMMWORD ptr B64_And2b
    pand xmm0, XMMWORD ptr B64_And3
    por xmm1, xmm4
    por xmm0, xmm2
    por xmm0, xmm1                                      ;16 values of 6 bits
    movdqa xmm1, xmm0
    movdqa xmm2, xmm0
    movdqa xmm3, xmm0
    movdqa xmm4, xmm0
    pcmpgtb xmm1, XMMWORD ptr B64_25
    pcmpgtb xmm2, XMMWORD ptr B64_51
    pcmpgtb xmm3, XMMWORD ptr B64_61
    pcmpgtb xmm4, XMMWORD ptr B64_62
    paddb xmm0, XMMWORD ptr B64_A
    pand xmm1, XMMWORD ptr B64_6
    pand xmm2, XMMWORD ptr B64_75
    pand xmm3, XMMWORD ptr [xdx]
    pand xmm4, XMMWORD ptr [xdx + 16]
    paddb xmm0, xmm1
    psubb xmm0, xmm2
    paddb xmm3, xmm4
    paddb xmm0, xmm3
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      pxor xmm2, xmm2
      movdqa xmm1, xmm0
      punpcklbw xmm0, xmm2
      punpckhbw xmm1, xmm2
      movdqu XMMWORD ptr [xdi], xmm0
      movdqu XMMWORD ptr [xdi + 16], xmm1
    else
      movdqu XMMWORD ptr [xdi], xmm0
    endif
    add xsi, 12
    add xdi, 16*sizeof(CHR)
    sub eax, 12
    cmp eax, SIMD_READ
    jae @@Block
  endif
@@Scalar:
endif

; ----- 3 BYTEs per step, 4 BYTEs are read -----
  cmp eax, 4
  jb @@Last
  mov dCount, eax
align ALIGN_CODE
@@Next:
  mov eax, [xsi]
  add xsi, 3
  bswap eax
  mov ecx, eax
  mov edx, eax
  shr ecx, 26
  shr edx, 20
  movzx ecx, BYTE ptr [xbx + xcx]
  and edx, 63
  mov [xdi], $SubReg(ecx, sizeof(CHR))
  movzx edx, BYTE ptr [xbx + xdx]
  mov ecx, eax
  mov [xdi + sizeof(CHR)], $SubReg(edx, sizeof(CHR))
  shr ecx, 14
  shr eax, 8
  and ecx, 63
  and eax, 63
  movzx ecx, BYTE ptr [xbx + xcx]
  movzx eax, BYTE ptr [xbx + xax]
  mov [xdi + 2*sizeof(CHR)], $SubReg(ecx, sizeof(CHR))
  mov [xdi + 3*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  add xdi, 4*sizeof(CHR)
  sub dCount, 3
  cmp dCount, 4
  jae @@Next
  mov eax, dCount

; ----- Last 0 to 3 BYTEs -----
@@Last:
  test eax, eax
  jz @@Done
  movzx edx, BYTE ptr [xsi]
  shl edx, 16
  cmp eax, 2
  jb @F
  movzx ecx, BYTE ptr [xsi + 1]
  shl ecx, 8
  or edx, ecx
  cmp eax, 3
  jb @F
  movzx ecx, BYTE ptr [xsi + 2]
  or edx, ecx
@@:
  mov ecx, edx
  shr ecx, 18
  B64Char 0
  mov ecx, edx
  shr ecx, 12
  B64Char 1
  mov ecx, edx
  shr ecx, 6
  B64Char 2
  mov ecx, edx
  B64Char 3
  cmp eax, 2
  ja @@Done
  mov CHR ptr [xdi + 3*sizeof(CHR)], BASE64_PADDING
  je @@Done
  mov CHR ptr [xdi + 2*sizeof(CHR)], BASE64_PADDING
@@Done:
  mov xax, pEncodedDataBuffer
  mov ecx, dEncodedDataSize
  ret

@@Fail:
  xor eax, eax
  xor ecx, ecx
  ret
ProcName endp
