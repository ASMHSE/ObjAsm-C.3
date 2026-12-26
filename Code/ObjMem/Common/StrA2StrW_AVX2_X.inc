; ==================================================================================================
; Title:      StrA2StrW_AVX2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Strings up to 15 characters are converted directly. For longer ones the length is
;                 determined by StrLengthA_AVX and the string is converted backward in blocks of
;                 32 characters. The destination of these blocks is aligned.
;               - Page safe: the first load doesn't cross a page boundary, all others and all stores
;                 are inside of the strings.
;               - StrLengthA_AVX is called, since no AVX2 variant of it exists.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2StrW_AVX2
; Purpose:    Convert an ANSI string into a WIDE string. Each BYTE is zero extended to a WORD, no
;             code page is used.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of characters, excluding the ZTC.
; Note:       The buffers may overlap if the destination doesn't start below the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align ALIGN_CODE
StrA2StrW_AVX2 proc pDstStrW:POINTER, pSrcStrA:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrW
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrA
  mov eax, edx
  and eax, PAGESIZE - 1
  vpxor xmm0, xmm0, xmm0
  cmp eax, PAGESIZE - 16
  ja @@Long                                             ;16 BYTEs would cross the page boundary
  vpcmpeqb xmm1, xmm0, xmmword ptr [xdx]
  vpmovmskb eax, xmm1
  test eax, eax
  jz @@Long
  bsf eax, eax
@@Short:                                                ;eax = string length, 0..15 characters
  cmp eax, 7
  jae @@Size8to16
  cmp eax, 3
  jae @@Size4to7
  test eax, eax
  jz @@Empty
  vpinsrw xmm1, xmm0, WORD ptr [xdx], 0
  vpunpcklbw xmm1, xmm1, xmm0
  vmovd DWORD ptr [xcx], xmm1
@@Empty:
  mov WORD ptr [xcx + 2*xax], 0                         ;Set ZTC
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size4to7:                                             ;Number of characters including the ZTC
  vmovd xmm1, DWORD ptr [xdx]
  vpunpcklbw xmm1, xmm1, xmm0
  vmovd xmm2, DWORD ptr [xdx + xax - 3]
  vpunpcklbw xmm2, xmm2, xmm0
  vmovq QWORD ptr [xcx], xmm1
  vmovq QWORD ptr [xcx + 2*xax - 6], xmm2
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size8to16:                                            ;Number of characters including the ZTC
  vpmovzxbw xmm1, QWORD ptr [xdx]
  vpmovzxbw xmm2, QWORD ptr [xdx + xax - 7]
  vmovdqu xmmword ptr [xcx], xmm1
  vmovdqu xmmword ptr [xcx + 2*xax - 14], xmm2
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Long:
if TARGET_BITNESS eq 32
  invoke StrLengthA_AVX, edx
  mov ecx, [esp + 4]                                    ;ecx -> DstStrW
  mov edx, [esp + 8]                                    ;edx -> SrcStrA
else
  mov [rsp + 8], rcx                                    ;Save the arguments in the shadow space
  mov [rsp + 16], rdx
  sub rsp, 40                                           ;Shadow space and stack alignment
  mov rcx, rdx
  call StrLengthA_AVX
  add rsp, 40
  mov rcx, [rsp + 8]                                    ;rcx -> DstStrW
  mov rdx, [rsp + 16]                                   ;rdx -> SrcStrA
endif
  vpxor xmm0, xmm0, xmm0
  cmp eax, 16
  jb @@Short                                            ;Short string at the end of a page
  vpmovzxbw ymm1, xmmword ptr [xdx]                     ;First 16 characters
  vpmovzxbw ymm2, xmmword ptr [xdx + xax - 15]          ;Last 16 characters
  vmovdqu ymmword ptr [xcx + 2*xax - 30], ymm2
  cmp eax, 31
  jbe @@First
if TARGET_BITNESS eq 32
  push eax                                              ;Save the string length
else
  mov r8d, eax
endif
  lea xax, [xcx + 2*xax + 1]                            ;Align the destination of the next blocks
  and xax, -32
  sub xax, xcx
  shr xax, 1                                            ;xax = number of remaining characters
  cmp xax, 32
  jbe @@Block16
align ALIGN_CODE
@@Block32:
  sub xax, 32
  vpmovzxbw ymm2, xmmword ptr [xdx + xax + 16]
  vpmovzxbw ymm3, xmmword ptr [xdx + xax]
  vmovdqu ymmword ptr [xcx + 2*xax + 32], ymm2
  vmovdqu ymmword ptr [xcx + 2*xax], ymm3
  cmp xax, 32
  ja @@Block32
@@Block16:
  cmp xax, 16
  jbe @F
  vpmovzxbw ymm2, xmmword ptr [xdx + xax - 16]
  vmovdqu ymmword ptr [xcx + 2*xax - 32], ymm2
@@:
if TARGET_BITNESS eq 32
  pop eax                                               ;eax = string length
else
  mov eax, r8d
endif
@@First:
  vmovdqu ymmword ptr [xcx], ymm1
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
StrA2StrW_AVX2 endp

OPTION PROC:DEFAULT
