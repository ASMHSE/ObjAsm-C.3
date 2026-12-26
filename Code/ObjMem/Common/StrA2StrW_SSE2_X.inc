; ==================================================================================================
; Title:      StrA2StrW_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Strings up to 15 characters are converted directly. For longer ones the length is
;                 determined by StrLengthA_SSE2 and the string is converted backward in blocks of
;                 16 characters. The destination of these blocks is aligned.
;               - Page safe: the first load doesn't cross a page boundary, all others and all stores
;                 are inside of the strings.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2StrW_SSE2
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
StrA2StrW_SSE2 proc pDstStrW:POINTER, pSrcStrA:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrW
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrA
  mov eax, edx
  and eax, PAGESIZE - 1
  pxor xmm0, xmm0
  cmp eax, PAGESIZE - 16
  ja @@Long                                             ;16 BYTEs would cross the page boundary
  movdqu xmm1, xmmword ptr [xdx]
  pcmpeqb xmm1, xmm0
  pmovmskb eax, xmm1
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
  pinsrw xmm1, WORD ptr [xdx], 0
  punpcklbw xmm1, xmm0
  movd DWORD ptr [xcx], xmm1
@@Empty:
  mov WORD ptr [xcx + 2*xax], 0                         ;Set ZTC
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size4to7:                                             ;Number of characters including the ZTC
  movd xmm1, DWORD ptr [xdx]
  punpcklbw xmm1, xmm0
  movd xmm2, DWORD ptr [xdx + xax - 3]
  punpcklbw xmm2, xmm0
  movq QWORD ptr [xcx], xmm1
  movq QWORD ptr [xcx + 2*xax - 6], xmm2
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size8to16:                                            ;Number of characters including the ZTC
  movq xmm1, QWORD ptr [xdx]
  punpcklbw xmm1, xmm0
  movq xmm2, QWORD ptr [xdx + xax - 7]
  punpcklbw xmm2, xmm0
  movdqu xmmword ptr [xcx], xmm1
  movdqu xmmword ptr [xcx + 2*xax - 14], xmm2
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Long:
if TARGET_BITNESS eq 32
  invoke StrLengthA_SSE2, edx
  mov ecx, [esp + 4]                                    ;ecx -> DstStrW
  mov edx, [esp + 8]                                    ;edx -> SrcStrA
else
  mov [rsp + 8], rcx                                    ;Save the arguments in the shadow space
  mov [rsp + 16], rdx
  sub rsp, 40                                           ;Shadow space and stack alignment
  mov rcx, rdx
  call StrLengthA_SSE2
  add rsp, 40
  mov rcx, [rsp + 8]                                    ;rcx -> DstStrW
  mov rdx, [rsp + 16]                                   ;rdx -> SrcStrA
endif
  pxor xmm0, xmm0
  cmp eax, 16
  jb @@Short                                            ;Short string at the end of a page
  movdqu xmm1, xmmword ptr [xdx]                        ;First 16 characters
  movdqa xmm2, xmm1
  punpcklbw xmm1, xmm0
  punpckhbw xmm2, xmm0
  movdqu xmm3, xmmword ptr [xdx + xax - 15]             ;Last 16 characters
  movdqa xmm4, xmm3
  punpcklbw xmm3, xmm0
  punpckhbw xmm4, xmm0
  movdqu xmmword ptr [xcx + 2*xax - 30], xmm3
  movdqu xmmword ptr [xcx + 2*xax - 14], xmm4
  cmp eax, 31
  jbe @@First
if TARGET_BITNESS eq 32
  push eax                                              ;Save the string length
else
  mov r8d, eax
endif
  lea xax, [xcx + 2*xax - 15]                           ;Align the destination of the next blocks
  and xax, -16
  sub xax, xcx
  shr xax, 1                                            ;xax = number of remaining characters
align ALIGN_CODE
@@Block:
  sub xax, 16
  movdqu xmm3, xmmword ptr [xdx + xax]
  movdqa xmm4, xmm3
  punpcklbw xmm3, xmm0
  punpckhbw xmm4, xmm0
  movdqu xmmword ptr [xcx + 2*xax], xmm3
  movdqu xmmword ptr [xcx + 2*xax + 16], xmm4
  cmp xax, 16
  ja @@Block
if TARGET_BITNESS eq 32
  pop eax                                               ;eax = string length
else
  mov eax, r8d
endif
@@First:
  movdqu xmmword ptr [xcx], xmm1
  movdqu xmmword ptr [xcx + 16], xmm2
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
StrA2StrW_SSE2 endp

OPTION PROC:DEFAULT
