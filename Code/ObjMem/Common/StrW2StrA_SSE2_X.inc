; ==================================================================================================
; Title:      StrW2StrA_SSE2_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - The source is checked and converted in a single pass. The first 16 characters are
;                 converted at once, then aligned blocks of 16 characters.
;               - Page safe: the loads are aligned or don't cross a page boundary. Only BYTEs that
;                 belong to the string are written.
;               - Strings on odd addresses with more than 15 characters are converted character by
;                 character.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2StrA_SSE2
; Purpose:    Convert a WIDE string into an ANSI string. The high BYTE of each character is removed,
;             no code page is used.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of characters, including the ZTC, or
;             0 if a character is greater than 0FFh. In this case the destination contains the
;             characters in front of it and a ZTC.
; Note:       The buffers may overlap if the destination doesn't start above the source, so a string
;             can be converted in place.

OPTION PROC:NONE

.code
align ALIGN_CODE
StrW2StrA_SSE2 proc pDstStrA:POINTER, pSrcStrW:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrA
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrW
  ??mov r9, rcx                                         ;r9 -> DstStrA
  mov eax, edx
  and eax, PAGESIZE - 1
  pxor xmm0, xmm0
  cmp eax, PAGESIZE - 32
  ja @@Chars                                            ;32 BYTEs would cross the page boundary
  movdqu xmm1, xmmword ptr [xdx]
  movdqu xmm2, xmmword ptr [xdx + 16]
  movdqa xmm3, xmm1
  packuswb xmm3, xmm2                                   ;xmm3 = 16 ANSI characters
  psrlw xmm1, 8
  psrlw xmm2, 8
  packuswb xmm1, xmm2
  pcmpeqb xmm1, xmm0                                    ;0FFh: high BYTE = 0
  movdqa xmm2, xmm3
  pcmpeqb xmm2, xmm0                                    ;0FFh: ZTC or character > 7FFFh
  pandn xmm2, xmm1
  pmovmskb eax, xmm2
  xor eax, 0FFFFh                                       ;Bits of the ZTCs and invalid characters
  jz @@Above15

@@Last:                                                 ;The ZTC or an invalid character was found
  bsf eax, eax
  cmp WORD ptr [xdx + 2*xax], 0
  jne @@Chars                                           ;Invalid character
  cmp eax, 7
  jae @@Size8to16
  cmp eax, 3
  jae @@Size4to7
  test eax, eax
  jz @@Empty
  movd xmm1, DWORD ptr [xdx]
  packuswb xmm1, xmm1
  movd edx, xmm1
  mov WORD ptr [xcx], dx
@@Empty:
  mov BYTE ptr [xcx + xax], 0                           ;Set ZTC
@@Return:
  lea xax, [xcx + xax + 1]
if TARGET_BITNESS eq 32
  sub eax, [esp + 4]                                    ;eax = number of characters
  ret 8
else
  sub rax, r9                                           ;rax = number of characters
  ret
endif

align ALIGN_CODE
@@Size4to7:                                             ;Number of characters including the ZTC
  movq xmm1, QWORD ptr [xdx]
  movq xmm2, QWORD ptr [xdx + 2*xax - 6]
  packuswb xmm1, xmm1
  packuswb xmm2, xmm2
  movd DWORD ptr [xcx], xmm1
  movd DWORD ptr [xcx + xax - 3], xmm2
  jmp @@Return

align ALIGN_CODE
@@Size8to16:                                            ;Number of characters including the ZTC
  movdqu xmm1, xmmword ptr [xdx]
  movdqu xmm2, xmmword ptr [xdx + 2*xax - 14]
  packuswb xmm1, xmm1
  packuswb xmm2, xmm2
  movq QWORD ptr [xcx], xmm1
  movq QWORD ptr [xcx + xax - 7], xmm2
  jmp @@Return

align ALIGN_CODE
@@Above15:
  test dl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Chars
  mov xax, xdx
  sub xax, xcx
  cmp xax, 16                                           ;The store would change characters that are
  jb @@Chars                                            ;  read again (in place conversion)
  movdqu xmmword ptr [xcx], xmm3
  lea xax, [xdx + 32]
  and xax, -32                                          ;xax -> next aligned block
  sub xax, xdx
  add xdx, xax
  shr xax, 1
  add xcx, xax
align ALIGN_CODE
@@Block:
  movdqa xmm1, xmmword ptr [xdx]
  movdqa xmm2, xmmword ptr [xdx + 16]
  movdqa xmm3, xmm1
  packuswb xmm3, xmm2                                   ;xmm3 = 16 ANSI characters
  psrlw xmm1, 8
  psrlw xmm2, 8
  packuswb xmm1, xmm2
  pcmpeqb xmm1, xmm0                                    ;0FFh: high BYTE = 0
  movdqa xmm2, xmm3
  pcmpeqb xmm2, xmm0                                    ;0FFh: ZTC or character > 7FFFh
  pandn xmm2, xmm1
  pmovmskb eax, xmm2
  xor eax, 0FFFFh                                       ;Bits of the ZTCs and invalid characters
  jnz @@Last
  movdqu xmmword ptr [xcx], xmm3
  add xdx, 32
  add xcx, 16
  jmp @@Block

align ALIGN_CODE
@@Chars:
  movzx eax, WORD ptr [xdx]
  test ah, ah
  jnz @@Invalid                                         ;Character > 0FFh
  mov BYTE ptr [xcx], al
  add xdx, sizeof(CHRW)
  inc xcx
  test eax, eax
  jz @@Done
  test dl, 31
  jnz @@Chars
  jmp @@Block                                           ;Never reached on odd addresses

@@Done:
  mov xax, xcx
if TARGET_BITNESS eq 32
  sub eax, [esp + 4]                                    ;eax = number of characters
  ret 8
else
  sub rax, r9                                           ;rax = number of characters
  ret
endif

@@Invalid:
  mov BYTE ptr [xcx], 0                                 ;Set ZTC
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
StrW2StrA_SSE2 endp

OPTION PROC:DEFAULT
