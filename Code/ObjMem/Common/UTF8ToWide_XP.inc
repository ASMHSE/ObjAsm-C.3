; ==================================================================================================
; Title:      UTF8ToWide_XP.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, February 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Variants _SCL, _SSE2 and _AVX2, all of them in this file.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - _SSE2 and _AVX2 convert ASCII characters in blocks after 16 of them in a row. All
;                 other characters are converted one by one.
;               - Texts with more than 32 characters: _AVX2 also converts blocks with characters of
;                 1 to 3 BYTEs. The CPU must support popcnt, as all CPUs with AVX2 do.
;               - If the text fits exactly into the buffer, ecx = 0 is returned instead of 1.
;               - Page safe: a sequence that is cut off by the ZTC is no longer read beyond it.
; Links:      https://en.wikipedia.org/wiki/UTF-8
;             https://en.wikipedia.org/wiki/UTF-16
; ==================================================================================================


% include &ObjMemPath&Common\UTF8Macros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  UTF8ToWide_SCL / _SSE2 / _AVX2
; Purpose:    Convert an UTF8 byte stream to a WIDE (UTF16) string.
; Arguments:  Arg1: -> Destination WIDE buffer.
;             Arg2: -> Source UTF8 BYTE stream. Must be zero terminated.
;             Arg3: Destination buffer size in BYTEs.
; Return:     eax = Number of BYTEs written.
;             ecx = 0: succeeded
;                   1: buffer full
;                   2: conversion error
; Notes:      - The destination WIDE string is always terminated with a ZTC
;               (only if buffer size >= 2).
;             - Nothing is written behind this ZTC, so a size of -1 can be used if the buffer is
;               known to be large enough.

if SIMD_BYTES eq 32
.const
align 16
$$UTF8_TableU label BYTE
  $$Table3
endif

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDest:POINTER, pSource:POINTER, dBufferSize:DWORD
if SIMD_BYTES eq 32
  local pNextTry:POINTER                                ;Next position to try the mixed blocks
endif

if TARGET_BITNESS eq 32
  mov ebx, dBufferSize
  mov edi, pDest
  mov esi, pSource
else
  mov ebx, r8d
  mov rdi, rcx
  mov rsi, rdx
endif
  shr ebx, 1                                            ;Size in WORDs
  jz @@NoBuffer                                         ;Not even a ZTC can be written
  dec ebx                                               ;ebx = free WORDs, without the ZTC
if SIMD_BYTES eq 32
  lea xax, [xsi + 48]                                   ;Not worth it for short texts
  mov pNextTry, xax
endif

; ----- 16 single characters -----
; The ZTC and the other characters have their own exits, so the CPU can predict them better.
align ALIGN_CODE
@@Singles:
  cmp ebx, 16
  jb @@Few
  $Index = 0
  repeat 16
    movzx eax, BYTE ptr [xsi + $Index]
    test al, al
    jz @CatStr(<@@End>, %$Index)
    js @CatStr(<@@Stop>, %$Index)                       ;First BYTE of a longer sequence
    mov WORD ptr [xdi + 2*$Index], ax                   ;1 BYTE encoding (0xxxxxxx)
    $Index = $Index + 1
  endm
  add xsi, 16
  add xdi, 16*sizeof(WORD)
  sub ebx, 16
if SIMD_BYTES eq 0
  jmp @@Singles
endif

if SIMD_BYTES ne 0
; ----- 16 ASCII characters at once -----
  $$xOp pxor, xmm5, xmm5
align ALIGN_CODE
@@Block:
  $$PageCheck esi, 16, @@Singles, eax
  $$xMov movdqu, xmm0, xmmword ptr [xsi]
  $$xMov movdqa, xmm1, xmm0
  $$xOp pcmpgtb, xmm1, xmm5                             ;Signed: 01h..7Fh
  $$xMov pmovmskb, eax, xmm1
  mov ecx, 16
  xor eax, 0FFFFh
  jnz @@Part
  cmp ebx, 16
  jb @@Limit
  $$xMov movdqa, xmm1, xmm0
  $$xOp punpcklbw, xmm0, xmm5
  $$xOp punpckhbw, xmm1, xmm5
  $$xMov movdqu, xmmword ptr [xdi], xmm0
  $$xMov movdqu, xmmword ptr [xdi + 16], xmm1
  add xsi, 16
  add xdi, 32
  sub ebx, 16
if SIMD_BYTES eq 16
  jmp @@Block
else
; ----- 32 ASCII characters at once -----
align ALIGN_CODE
@@Block32:
  $$PageCheck esi, 32, @@Leave32, eax
  cmp ebx, 32
  jb @@Leave32
  vmovdqu ymm0, ymmword ptr [xsi]
  vpcmpgtb ymm1, ymm0, ymm5
  vpmovmskb eax, ymm1
  cmp eax, -1
  jne @@Leave32
  vpmovzxbw ymm1, xmm0
  vextracti128 xmm0, ymm0, 1
  vpmovzxbw ymm0, xmm0
  vmovdqu ymmword ptr [xdi], ymm1
  vmovdqu ymmword ptr [xdi + 32], ymm0
  add xsi, 32
  add xdi, 64
  sub ebx, 32
  jmp @@Block32
@@Leave32:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  jmp @@Block
endif

; ----- Less than 16 ASCII characters or less than 16 free WORDs -----
align ALIGN_CODE
@@Part:
  bsf ecx, eax                                          ;ecx = number of ASCII characters
  cmp BYTE ptr [xsi + xcx], 0                           ;Not the ZTC: single characters are faster
  jne @@Singles
@@Limit:
  cmp ecx, ebx
  cmova ecx, ebx
  $$xOp punpcklbw, xmm0, xmm5
  cmp ecx, 8
  jae @@Part8
  cmp ecx, 4
  jae @@Part4
  test ecx, ecx
  jz @@Stop
  mov edx, ecx                                          ;1 to 3 characters: first, middle, last
  shr edx, 1
  movzx eax, BYTE ptr [xsi]
  mov WORD ptr [xdi], ax
  movzx eax, BYTE ptr [xsi + xdx]
  mov WORD ptr [xdi + 2*xdx], ax
  movzx eax, BYTE ptr [xsi + xcx - 1]
  mov WORD ptr [xdi + 2*xcx - 2], ax
  jmp @@Advance
align ALIGN_CODE
@@Part4:
  $$xMov movd, xmm1, DWORD ptr [xsi + xcx - 4]
  $$xOp punpcklbw, xmm1, xmm5
  $$xMov movq, QWORD ptr [xdi], xmm0
  $$xMov movq, QWORD ptr [xdi + 2*xcx - 8], xmm1
  jmp @@Advance
align ALIGN_CODE
@@Part8:
  $$xMov movq, xmm1, QWORD ptr [xsi + xcx - 8]
  $$xOp punpcklbw, xmm1, xmm5
  $$xMov movdqu, xmmword ptr [xdi], xmm0
  $$xMov movdqu, xmmword ptr [xdi + 2*xcx - 16], xmm1
@@Advance:
  add xsi, xcx
  lea xdi, [xdi + 2*xcx]
  sub ebx, ecx
  jmp @@Stop
endif

; ----- Exits of the single characters -----
  $Index = 1
  repeat 15
@CatStr(<@@Stop>, %$Index):
    add xsi, $Index
    add xdi, $Index*sizeof(WORD)
    sub ebx, $Index
    jmp @@Multi
@CatStr(<@@End>, %$Index):
    mov ecx, $Index
    jmp @@Ended
    $Index = $Index + 1
  endm
align ALIGN_CODE
@@Ended:
  lea xdi, [xdi + sizeof(WORD)*xcx]
@@End0:
  xor ecx, ecx
  mov WORD ptr [xdi], cx                                ;Write WIDE ZTC
  lea xax, [xdi + sizeof(WORD)]
  sub xax, pDest
  ret

; ----- Next character, not ASCII or no room -----
align ALIGN_CODE
@@Stop:
  movzx eax, BYTE ptr [xsi]
  test al, al
  jz @@Succeeded
  js @@Multi
  jmp @@BufferFull

; ----- Less than 16 free WORDs -----
align ALIGN_CODE
@@Few:
  movzx eax, BYTE ptr [xsi]
  test al, al
  jz @@Succeeded
  js @@Multi
  test ebx, ebx
  jz @@BufferFull
  mov WORD ptr [xdi], ax
  inc xsi
  add xdi, sizeof(WORD)
  dec ebx
  jmp @@Few

; ----- Longer sequences -----
; Convert 4 BYTEs at once. It jumps to Failed if they are not correct or cross a page boundary.
$$Convert4 macro Failed:req
  $$PageCheck esi, 4, Failed, eax
  mov eax, DWORD ptr [xsi]
  bswap eax                                             ;;First BYTE = highest one
  mov ecx, eax
  and ecx, 0F8C0C0C0h
  cmp ecx, 0F0808080h
  jne Failed
  mov ecx, eax                                          ;;Low surrogate
  mov edx, eax
  and ecx, 3Fh
  shr edx, 2
  and edx, 3C0h
  or ecx, edx
  shl ecx, 16
  mov edx, eax                                          ;;High surrogate = Code Point shr 10
  shr edx, 16
  and edx, 700h
  or ecx, edx
  mov edx, eax
  shr edx, 14
  and edx, 0FCh
  or ecx, edx
  shr eax, 12
  and eax, 3
  lea eax, [xax + xcx + SURROGATE_LOW*10000h + SURROGATE_HIGH - 40h]  ;;40h = 10000h shr 10
  mov DWORD ptr [xdi], eax
  add xsi, 4
  add xdi, 2*sizeof(WORD)
  sub ebx, 2
endm

; Each BYTE is checked before the next one is read, so nothing behind the ZTC is read.
align ALIGN_CODE
@@Stop0:
@@Multi:
  test ebx, ebx
  jz @@BufferFull
  cmp eax, 11110000y
  jae @@Multi4
  cmp eax, 11100000y
  jae @@Multi3
  cmp eax, 11000000y
  jb @@Error                                            ;Continuation BYTE without a first BYTE
  ;2 BYTE encoding (110xxxxx 10xxxxxx)
  movzx ecx, BYTE ptr [xsi + 1]
  xor ecx, 10000000y
  cmp ecx, 01000000y
  jae @@Error                                           ;No continuation BYTE
  and eax, 00011111y
  shl eax, 6
  or eax, ecx
  mov WORD ptr [xdi], ax
  add xsi, 2
  add xdi, sizeof(WORD)
  dec ebx
if SIMD_BYTES eq 32
  cmp xsi, pNextTry
  jae @@Mixed
endif
  movzx eax, BYTE ptr [xsi]
  test al, al
  js @@Multi                                            ;Often several of them follow each other
  jmp @@Singles

align ALIGN_CODE
@@Multi3:
  movzx ecx, BYTE ptr [xsi + 1]
  ;3 BYTE encoding (1110xxxx 10xxxxxx 10xxxxxx)
  xor ecx, 10000000y
  cmp ecx, 01000000y
  jae @@Error
  movzx edx, BYTE ptr [xsi + 2]
  xor edx, 10000000y
  cmp edx, 01000000y
  jae @@Error
  shl eax, 12                                           ;Only the lower WORD of eax is used
  shl ecx, 6
  or eax, edx
  or eax, ecx
  mov WORD ptr [xdi], ax
  add xsi, 3
  add xdi, sizeof(WORD)
  dec ebx
if SIMD_BYTES eq 32
  cmp xsi, pNextTry
  jae @@Mixed
endif
  movzx eax, BYTE ptr [xsi]
  test al, al
  js @@Multi                                            ;Often several of them follow each other
  jmp @@Singles

align ALIGN_CODE
@@Multi4:
  cmp ebx, 2                                            ;Room for 2 surrogates?
  jb @@Slow4
  $$Convert4 @@Slow4
  jmp @@Singles

;At a page end, not enough room or a wrong sequence: BYTE by BYTE
@@Slow4:
  movzx eax, BYTE ptr [xsi]
  movzx ecx, BYTE ptr [xsi + 1]
  cmp eax, 11111000y
  jae @@Error
  ;4 BYTE encoding (11110xxx 10xxxxxx 10xxxxxx 10xxxxxx)
  cmp ebx, 2                                            ;Room for 2 surrogates?
  jb @@BufferFull
  xor ecx, 10000000y
  cmp ecx, 01000000y
  jae @@Error
  and eax, 00000111y
  shl eax, 6
  or eax, ecx
  movzx edx, BYTE ptr [xsi + 2]
  xor edx, 10000000y
  cmp edx, 01000000y
  jae @@Error
  shl eax, 6
  or eax, edx
  movzx ecx, BYTE ptr [xsi + 3]
  xor ecx, 10000000y
  cmp ecx, 01000000y
  jae @@Error
  shl eax, 6
  or eax, ecx                                           ;eax = Code Point
  sub eax, 10000h                                       ;Size of BMP (Basic Multilingual Plane)
  mov ecx, eax
  shr eax, 10
  add eax, SURROGATE_HIGH
  and ecx, 3FFh
  add ecx, SURROGATE_LOW
  mov WORD ptr [xdi], ax
  mov WORD ptr [xdi + 2], cx
  add xsi, 4
  add xdi, 2*sizeof(WORD)
  sub ebx, 2
  jmp @@Singles

if SIMD_BYTES eq 32
; ----- 16 BYTEs with characters of 1 or 2 BYTEs, 12 BYTEs with 4 characters of 3 BYTEs -----
; xsi -> first BYTE of a character. 16 BYTEs are only converted if the next 16 are correct too.
; Up to 4 WORDs are written too much, which are overwritten by the characters of these next BYTEs.
; So nothing remains behind the ZTC.

; Check 16 BYTEs. eax = mask of the first BYTEs of 2.
$$CheckMixed macro Address:req, Failed:req
  vmovdqu xmm0, xmmword ptr [Address]
  vpcmpeqb xmm1, xmm0, xmm5                             ;;ZTC
  vpmaxub xmm2, xmm0, xmmword ptr $$UTF8_BE0
  vpcmpeqb xmm2, xmm2, xmm0                             ;;First BYTE of 3 or 4
  vpor xmm1, xmm1, xmm2
  vptest xmm1, xmm1
  jnz Failed
  vmovdqa xmm1, xmmword ptr $$UTF8_BC0
  vpcmpgtb xmm1, xmm1, xmm0                             ;;Signed: 80h..0BFh = continuation BYTEs
  vpmovmskb ecx, xmm1
  vpmovmskb eax, xmm0
  xor eax, ecx                                          ;;First BYTEs of 2
  lea edx, [xax + xax]
  movzx edx, dx
  cmp edx, ecx                                          ;;Each one needs a continuation BYTE
  jne Failed
endm

align ALIGN_CODE
@@Mixed:
  vpxor xmm5, xmm5, xmm5
  $$PageCheck esi, 64, @@MixedFailed, eax
  cmp ebx, 64
  jb @@MixedFailed
  movzx eax, BYTE ptr [xsi]
  cmp eax, 11100000y
  jae @@Mixed3
  $$CheckMixed xsi, @@MixedFailed
align ALIGN_CODE
@@Mixed2:                                               ;eax = mask of the first BYTEs of 2
  test eax, eax
  jz @@Block                                            ;Only ASCII characters
  push xax
  push xsi
  shr eax, 15                                           ;1 = the second BYTE is missing
  add xsi, 16
  sub xsi, xax
  $$PageCheck esi, 64, @@Mixed2Failed, eax
  cmp ebx, 64
  jb @@Mixed2Failed
  $$CheckMixed xsi, @@Mixed2Failed
  mov ecx, eax
  pop xdx
  pop xax                                               ;eax = mask of the current BYTEs
  push xcx                                              ;Mask of the next BYTEs
  not eax
  movzx ecx, al                                         ;Last BYTEs of the characters
  movzx eax, ah
  shl ecx, 4
  shl eax, 4
  vmovdqu xmm0, xmmword ptr [xdx - 1]
  vmovdqu xmm1, xmmword ptr [xdx + 7]
if TARGET_BITNESS eq 32
  vpshufb xmm0, xmm0, xmmword ptr [$$UTF8_TableU + ecx]
  vpshufb xmm1, xmm1, xmmword ptr [$$UTF8_TableU + eax]
else
  lea r8, $$UTF8_TableU
  vpshufb xmm0, xmm0, xmmword ptr [r8 + rcx]
  vpshufb xmm1, xmm1, xmmword ptr [r8 + rax]
endif
  shr ecx, 4
  shr eax, 4
  popcnt ecx, ecx                                       ;Number of characters
  popcnt eax, eax
  irp Reg, <xmm0, xmm1>                                 ;;Lower BYTE = last one
    vpsllw xmm2, Reg, 8
    vpsraw xmm2, xmm2, 15                               ;;-1 = character of 2 BYTEs
    vpsrlw xmm3, Reg, 2
    vpand xmm3, xmm3, xmmword ptr $$UTF8_W07C0
    vpand xmm3, xmm3, xmm2
    vpand Reg, Reg, xmmword ptr $$UTF8_W7Fb
    vpor Reg, Reg, xmm3
  endm
  vmovdqu xmmword ptr [xdi], xmm0
  vmovdqu xmmword ptr [xdi + 2*xcx], xmm1
  add ecx, eax
  lea xdi, [xdi + 2*xcx]
  sub ebx, ecx
  pop xax
  jmp @@Mixed2
@@Mixed2Failed:
  pop xsi                                               ;Convert them one by one
  pop xax

@@MixedFailed:
  lea xax, [xsi + 32]
  mov pNextTry, xax
  movzx eax, BYTE ptr [xsi]
  test al, al
  js @@Multi
  jmp @@Singles

align ALIGN_CODE
@@Mixed3:
  $$PageCheck esi, 16, @@MixedFailed, eax
  cmp ebx, 16
  jb @@MixedFailed
  vmovdqu xmm0, xmmword ptr [xsi]
  vmovdqa xmm1, xmmword ptr $$UTF8_BC0
  vpcmpgtb xmm1, xmm1, xmm0
  vpmovmskb eax, xmm1                                   ;Continuation BYTEs
  vpmaxub xmm1, xmm0, xmmword ptr $$UTF8_BE0
  vpcmpeqb xmm1, xmm1, xmm0
  vpmovmskb ecx, xmm1                                   ;First BYTEs of 3 or 4
  vpmaxub xmm1, xmm0, xmmword ptr $$UTF8_BF0
  vpcmpeqb xmm1, xmm1, xmm0
  vpmovmskb edx, xmm1                                   ;First BYTEs of 4
  and eax, 0FFFh
  and ecx, 0FFFh
  and edx, 0FFFh
  xor eax, 110110110110y
  xor ecx, 001001001001y
  or eax, ecx
  or eax, edx
  jnz @@MixedFailed
  vpshufb xmm1, xmm0, xmmword ptr $$UTF8_Pack3a         ;Third and second BYTEs
  vpshufb xmm2, xmm0, xmmword ptr $$UTF8_Pack3b         ;First BYTEs
  vpand xmm1, xmm1, xmmword ptr $$UTF8_W3F3F
  vmovdqa xmm3, xmmword ptr $$UTF8_W4001
  vpmaddubsw xmm1, xmm3, xmm1                           ;Third BYTE + 64*second BYTE
  vpsllw xmm2, xmm2, 12
  vpor xmm1, xmm1, xmm2
  vmovq QWORD ptr [xdi], xmm1
  add xsi, 12
  add xdi, 4*sizeof(WORD)
  sub ebx, 4
  jmp @@Mixed3
endif

@@Succeeded:
  xor ecx, ecx
@@Exit:
  mov WORD ptr [xdi], 0                                 ;Write WIDE ZTC
  lea xax, [xdi + sizeof(WORD)]
  sub xax, pDest
  ret
@@Error:
  mov ecx, 2
  jmp @@Exit
@@BufferFull:
  mov ecx, 1
  jmp @@Exit
@@NoBuffer:
  xor eax, eax                                          ;No BYTE written (buffer size < 2)
  mov ecx, 1                                            ;Buffer full
  ret
ProcName endp
