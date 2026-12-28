; ==================================================================================================
; Title:      WideToUTF8_XP.inc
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
; Links:      https://en.wikipedia.org/wiki/UTF-8
;             https://en.wikipedia.org/wiki/UTF-16
; ==================================================================================================


% include &ObjMemPath&Common\UTF8Macros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  WideToUTF8_SCL / _SSE2 / _AVX2
; Purpose:    Convert an WIDE string to an UTF8 encoded stream.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Destination buffer size in BYTEs.
; Return:     eax = Number of BYTEs written.
;             ecx = 0: succeeded
;                   1: buffer full
; Notes:      - The destination stream is always zero terminated (only if buffer size >= 1).
;             - Nothing is written behind this ZTC, so a size of -1 can be used if the buffer is
;               known to be large enough.
;             - Isolated surrogates are replaced by U+FFFD.

if SIMD_BYTES eq 32
.const
align 16
$$UTF8_TableW2 label BYTE
  $$Table1
$$UTF8_TableW3 label BYTE
  $$Table2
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
  sub ebx, 1                                            ;ebx = free BYTEs, without the ZTC
  jc @@NoBuffer                                         ;Not even a ZTC can be written
if SIMD_BYTES eq 32
  lea xax, [xsi + 64]                                   ;Not worth it for short texts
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
    movzx eax, WORD ptr [xsi + 2*$Index]
    test eax, eax
    jz @CatStr(<@@End>, %$Index)
    cmp eax, 80h
    jae @CatStr(<@@Stop>, %$Index)                      ;No ASCII character
    mov BYTE ptr [xdi + $Index], al                     ;1 BYTE encoding (0xxxxxxx)
    $Index = $Index + 1
  endm
  add xsi, 16*sizeof(WORD)
  add xdi, 16
  sub ebx, 16
if SIMD_BYTES eq 0
  jmp @@Singles
endif

if SIMD_BYTES ne 0
; ----- 16 ASCII characters at once -----
  $$xOp pxor, xmm5, xmm5
align ALIGN_CODE
@@Block:
  $$PageCheck esi, 32, @@Singles, eax
  $$xMov movdqu, xmm0, xmmword ptr [xsi]
  $$xMov movdqu, xmm1, xmmword ptr [xsi + 16]
  $$xOp packuswb, xmm0, xmm1                            ;0100h..7FFFh => 0FFh, 8000h..0FFFFh => 0
  $$xMov movdqa, xmm1, xmm0
  $$xOp pcmpgtb, xmm1, xmm5                             ;Signed: 01h..7Fh
  $$xMov pmovmskb, eax, xmm1
  mov ecx, 16
  xor eax, 0FFFFh
  jnz @@Part
  cmp ebx, 16
  jb @@Limit
  $$xMov movdqu, xmmword ptr [xdi], xmm0
  add xsi, 32
  add xdi, 16
  sub ebx, 16
if SIMD_BYTES eq 16
  jmp @@Block
else
; ----- 32 ASCII characters at once -----
align ALIGN_CODE
@@Block32:
  $$PageCheck esi, 64, @@Leave32, eax
  cmp ebx, 32
  jb @@Leave32
  vmovdqu ymm0, ymmword ptr [xsi]
  vpackuswb ymm0, ymm0, ymmword ptr [xsi + 32]
  vpcmpgtb ymm1, ymm0, ymm5
  vpmovmskb eax, ymm1
  cmp eax, -1
  jne @@Leave32
  vpermq ymm0, ymm0, 11011000y                          ;Correct the order of the QWORDs
  vmovdqu ymmword ptr [xdi], ymm0
  add xsi, 64
  add xdi, 32
  sub ebx, 32
  jmp @@Block32
@@Leave32:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  jmp @@Block
endif

; ----- Less than 16 ASCII characters or less than 16 free BYTEs -----
align ALIGN_CODE
@@Part:
  bsf ecx, eax                                          ;ecx = number of ASCII characters
  cmp WORD ptr [xsi + 2*xcx], 0                         ;Not the ZTC: single characters are faster
  jne @@Singles
@@Limit:
  cmp ecx, ebx
  cmova ecx, ebx
  cmp ecx, 8
  jae @@Part8
  cmp ecx, 4
  jae @@Part4
  test ecx, ecx
  jz @@Stop
  mov edx, ecx                                          ;1 to 3 characters: first, middle, last
  shr edx, 1
  movzx eax, WORD ptr [xsi]
  mov BYTE ptr [xdi], al
  movzx eax, WORD ptr [xsi + 2*xdx]
  mov BYTE ptr [xdi + xdx], al
  movzx eax, WORD ptr [xsi + 2*xcx - 2]
  mov BYTE ptr [xdi + xcx - 1], al
  jmp @@Advance
align ALIGN_CODE
@@Part4:
  $$xMov movq, xmm1, QWORD ptr [xsi + 2*xcx - 8]
  $$xOp packuswb, xmm1, xmm1
  $$xMov movd, DWORD ptr [xdi], xmm0
  $$xMov movd, DWORD ptr [xdi + xcx - 4], xmm1
  jmp @@Advance
align ALIGN_CODE
@@Part8:
  $$xMov movdqu, xmm1, xmmword ptr [xsi + 2*xcx - 16]
  $$xOp packuswb, xmm1, xmm1
  $$xMov movq, QWORD ptr [xdi], xmm0
  $$xMov movq, QWORD ptr [xdi + xcx - 8], xmm1
@@Advance:
  lea xsi, [xsi + 2*xcx]
  add xdi, xcx
  sub ebx, ecx
  jmp @@Stop
endif

; ----- Exits of the single characters -----
  $Index = 1
  repeat 15
@CatStr(<@@Stop>, %$Index):
    add xsi, $Index*sizeof(WORD)
    add xdi, $Index
    sub ebx, $Index
    jmp @@Multi
@CatStr(<@@End>, %$Index):
    mov ecx, $Index
    jmp @@Ended
    $Index = $Index + 1
  endm
align ALIGN_CODE
@@Ended:
  add xdi, xcx
@@End0:
  xor ecx, ecx
  mov BYTE ptr [xdi], cl                                ;Write ZTC
  lea xax, [xdi + 1]
  sub xax, pDest
  ret

; ----- Next character, not ASCII or no room -----
align ALIGN_CODE
@@Stop:
  movzx eax, WORD ptr [xsi]
  test eax, eax
  jz @@Succeeded
  cmp eax, 80h
  jae @@Multi
  jmp @@BufferFull

; ----- Less than 16 free BYTEs -----
align ALIGN_CODE
@@Few:
  movzx eax, WORD ptr [xsi]
  test eax, eax
  jz @@Succeeded
  cmp eax, 80h
  jae @@Multi
  test ebx, ebx
  jz @@BufferFull
  mov BYTE ptr [xdi], al
  add xsi, sizeof(WORD)
  inc xdi
  dec ebx
  jmp @@Few

; ----- Other characters -----
align ALIGN_CODE
@@Stop0:
@@Multi:
  cmp eax, 0800h
  jae @@Multi3
  ;2 BYTE encoding (110xxxxx 10xxxxxx)
  cmp ebx, 2
  jb @@BufferFull
  mov ecx, eax
  shr eax, 6
  and ecx, 00111111y
  shl ecx, 8
  lea eax, [xax + xcx + 1000000011000000y]
  mov WORD ptr [xdi], ax
  add xsi, sizeof(WORD)
  add xdi, 2
  sub ebx, 2
if SIMD_BYTES eq 32
  cmp xsi, pNextTry
  jae @@Mixed
endif
  movzx eax, WORD ptr [xsi]
  cmp eax, 80h
  jae @@Multi                                           ;Often several of them follow each other
  jmp @@Singles

align ALIGN_CODE
@@Multi3:
  mov ecx, eax
  and ecx, 0F800h
  cmp ecx, SURROGATE_HIGH                               ;0D800h..0DFFFh
  je @@Surrogate
@@Encode3:
  ;3 BYTE encoding (1110xxxx 10xxxxxx 10xxxxxx)
  cmp ebx, 3
  jb @@BufferFull
  mov ecx, eax
  mov edx, eax
  shr eax, 12
  shl ecx, 2                                            ;-6+8 = +2
  and ecx, 0011111100000000y
  or eax, ecx
  and edx, 00111111y
  shl edx, 16
  lea eax, [xax + xdx + 8080E0h]
  mov DWORD ptr [xdi], eax                              ;The 4th BYTE is the place of the ZTC
  add xsi, sizeof(WORD)
  add xdi, 3
  sub ebx, 3
if SIMD_BYTES eq 32
  cmp xsi, pNextTry
  jae @@Mixed
endif
  movzx eax, WORD ptr [xsi]
  cmp eax, 80h
  jae @@Multi                                           ;Often several of them follow each other
  jmp @@Singles

align ALIGN_CODE
@@Surrogate:
  cmp eax, SURROGATE_LOW
  jae @@Replace                                         ;Isolated low surrogate
  movzx ecx, WORD ptr [xsi + sizeof(WORD)]              ;At least the ZTC follows
  sub ecx, SURROGATE_LOW
  cmp ecx, 400h
  jae @@Replace                                         ;Isolated high surrogate
  ;4 BYTE encoding (11110xxx 10xxxxxx 10xxxxxx 10xxxxxx)
  cmp ebx, 4
  jb @@BufferFull
  sub eax, SURROGATE_HIGH - 40h                         ;40h = 10000h shr 10
  shl eax, 10
  or ecx, eax                                           ;ecx = Code Point
  mov eax, ecx
  shr eax, 18
  mov edx, ecx
  shr edx, 4                                            ;-12+8 = -4
  and edx, 00003F00h
  or eax, edx
  mov edx, ecx
  shl edx, 10                                           ;-6+16 = +10
  and edx, 003F0000h
  or eax, edx
  shl ecx, 24
  and ecx, 3F000000h
  or eax, ecx
  or eax, 808080F0h
  mov DWORD ptr [xdi], eax
  add xsi, 2*sizeof(WORD)
  add xdi, 4
  sub ebx, 4
  jmp @@Singles
@@Replace:
  mov eax, 0FFFDh                                       ;Replacement character
  jmp @@Encode3

if SIMD_BYTES eq 32
; ----- 8 characters of 1 to 3 BYTEs -----
; They are only converted if none of the next 8 characters is the ZTC. Up to 8 BYTEs are written too
; much, which are overwritten by these next characters. So nothing remains behind the ZTC.
align ALIGN_CODE
@@Mixed:
  $$PageCheck esi, 32, @@MixedFailed, eax
  cmp ebx, 40
  jb @@MixedFailed
  vpxor xmm5, xmm5, xmm5
  vmovdqu xmm0, xmmword ptr [xsi]
  vpcmpeqw xmm1, xmm0, xmm5
  vpcmpeqw xmm2, xmm5, xmmword ptr [xsi + 16]
  vpor xmm1, xmm1, xmm2
  vptest xmm1, xmm1
  jnz @@MixedFailed                                     ;ZTC
  vpsubusw xmm1, xmm0, xmmword ptr $$UTF8_W7FF
  vptest xmm1, xmm1
  jnz @@Mixed3

  ;1 or 2 BYTEs
  vpsubusw xmm1, xmm0, xmmword ptr $$UTF8_W7F
  vpcmpeqw xmm1, xmm1, xmm5                             ;-1 = ASCII character
  vpsrlw xmm2, xmm0, 6
  vpsllw xmm3, xmm0, 8
  vpand xmm3, xmm3, xmmword ptr $$UTF8_W3F00
  vpor xmm2, xmm2, xmm3
  vpor xmm2, xmm2, xmmword ptr $$UTF8_W80C0
  vpblendvb xmm2, xmm2, xmm0, xmm1
  vpacksswb xmm1, xmm1, xmm1
  vpmovmskb eax, xmm1
  movzx ecx, al
  popcnt edx, ecx                                       ;Number of ASCII characters
  shl ecx, 4
if TARGET_BITNESS eq 32
  vpshufb xmm2, xmm2, xmmword ptr [$$UTF8_TableW2 + ecx]
else
  lea r8, $$UTF8_TableW2
  vpshufb xmm2, xmm2, xmmword ptr [r8 + rcx]
endif
  vmovdqu xmmword ptr [xdi], xmm2
  mov eax, 16
  sub eax, edx                                          ;Number of written BYTEs
  add xsi, 16
  add xdi, xax
  sub ebx, eax
  cmp edx, 8
  jne @@Mixed
  jmp @@Block                                           ;Only ASCII characters

  ;1 to 3 BYTEs
align ALIGN_CODE
@@Mixed3:
  vpxor xmm1, xmm0, xmmword ptr $$UTF8_WD800
  vpsubusw xmm1, xmm1, xmmword ptr $$UTF8_W7FF
  vpcmpeqw xmm1, xmm1, xmm5
  vptest xmm1, xmm1
  jnz @@MixedFailed                                     ;Surrogate
  vpmovzxwd ymm0, xmm0
  vmovdqu ymm1, ymmword ptr $$UTF8_D80
  vpcmpgtd ymm1, ymm1, ymm0                             ;-1 = ASCII character
  vmovdqu ymm2, ymmword ptr $$UTF8_D800
  vpcmpgtd ymm2, ymm2, ymm0                             ;-1 = 1 or 2 BYTEs
  vpand ymm3, ymm0, ymmword ptr $$UTF8_D3F
  vpor ymm3, ymm3, ymmword ptr $$UTF8_D80
  vpblendvb ymm3, ymm3, ymm0, ymm1                      ;Last BYTE
  vpsrld ymm4, ymm0, 6
  vpand ymm4, ymm4, ymmword ptr $$UTF8_D3F
  vpor ymm4, ymm4, ymmword ptr $$UTF8_D80
  vpand ymm5, ymm2, ymmword ptr $$UTF8_D40
  vpor ymm4, ymm4, ymm5                                 ;Second last BYTE
  vpsrld ymm0, ymm0, 12
  vpor ymm0, ymm0, ymmword ptr $$UTF8_DE0               ;First BYTE of 3
  vpslld ymm4, ymm4, 8
  vpslld ymm3, ymm3, 16
  vpor ymm0, ymm0, ymm4
  vpor ymm0, ymm0, ymm3
  vmovmskps eax, ymm1
  vmovmskps ecx, ymm2
  mov edx, ecx
  shl edx, 4
  xor edx, eax
  and edx, 0F0h
  xor edx, eax                                          ;Bits 0..3 of eax, bits 0..3 of ecx
  movzx edx, dl
  and ecx, 0F0h
  shr eax, 4
  or ecx, eax                                           ;Bits 4..7 of eax, bits 4..7 of ecx
  vextracti128 xmm1, ymm0, 1
  shl edx, 4
  shl ecx, 4
if TARGET_BITNESS eq 32
  vpshufb xmm0, xmm0, xmmword ptr [$$UTF8_TableW3 + edx]
  vpshufb xmm1, xmm1, xmmword ptr [$$UTF8_TableW3 + ecx]
else
  lea r8, $$UTF8_TableW3
  vpshufb xmm0, xmm0, xmmword ptr [r8 + rdx]
  vpshufb xmm1, xmm1, xmmword ptr [r8 + rcx]
endif
  popcnt edx, edx
  popcnt ecx, ecx
  neg edx
  neg ecx
  add edx, 12                                           ;Number of written BYTEs
  add ecx, 12
  vmovdqu xmmword ptr [xdi], xmm0
  add xdi, xdx
  vmovq QWORD ptr [xdi], xmm1                           ;Not more than 12 BYTEs
  vpextrd DWORD ptr [xdi + 8], xmm1, 2
  add xdi, xcx
  add edx, ecx
  sub ebx, edx
  add xsi, 16
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  jmp @@Mixed

@@MixedFailed:
  lea xax, [xsi + 48]
  mov pNextTry, xax
  movzx eax, WORD ptr [xsi]
  cmp eax, 80h
  jae @@Multi
  jmp @@Singles
endif

@@Succeeded:
  xor ecx, ecx
@@Exit:
  mov BYTE ptr [xdi], 0                                 ;Write ZTC
  lea xax, [xdi + 1]
  sub xax, pDest
  ret
@@BufferFull:
  mov ecx, 1
  jmp @@Exit
@@NoBuffer:
  xor eax, eax                                          ;No BYTE written
  mov ecx, 1                                            ;Buffer full
  ret
ProcName endp
