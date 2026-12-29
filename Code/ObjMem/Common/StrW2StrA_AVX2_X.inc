; ==================================================================================================
; Title:      StrW2StrA_AVX2_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - The source is checked and converted in a single pass. The first 16 characters are
;                 converted at once, then aligned blocks of 32 characters.
;               - Page safe: the loads are aligned or don't cross a page boundary. Only BYTEs that
;                 belong to the string are written.
;               - Strings on odd addresses with more than 15 characters are converted character by
;                 character.
;             Version C.1.1, December 2026
;               - 16 to 63 characters: fewer jumps that depend on the alignment.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2StrA_AVX2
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
StrW2StrA_AVX2 proc pDstStrA:POINTER, pSrcStrW:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStrA
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStrW
  ??mov r9, rcx                                         ;r9 -> DstStrA
  mov eax, edx
  and eax, PAGESIZE - 1
  vpxor xmm0, xmm0, xmm0
  cmp eax, PAGESIZE - 32
  ja @@Chars                                            ;32 BYTEs would cross the page boundary
  vmovdqu xmm1, xmmword ptr [xdx]
  vmovdqu xmm2, xmmword ptr [xdx + 16]
  vpackuswb xmm3, xmm1, xmm2                            ;xmm3 = 16 ANSI characters
  vpsrlw xmm1, xmm1, 8
  vpsrlw xmm2, xmm2, 8
  vpackuswb xmm1, xmm1, xmm2
  vpcmpeqb xmm1, xmm1, xmm0                             ;0FFh: high BYTE = 0
  vpcmpeqb xmm2, xmm3, xmm0                             ;0FFh: ZTC or character > 7FFFh
  vpandn xmm1, xmm2, xmm1
  vpmovmskb eax, xmm1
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
  vmovd xmm1, DWORD ptr [xdx]
  vpackuswb xmm1, xmm1, xmm1
  vmovd edx, xmm1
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
  vmovq xmm1, QWORD ptr [xdx]
  vmovq xmm2, QWORD ptr [xdx + 2*xax - 6]
  vpackuswb xmm1, xmm1, xmm1
  vpackuswb xmm2, xmm2, xmm2
  vmovd DWORD ptr [xcx], xmm1
  vmovd DWORD ptr [xcx + xax - 3], xmm2
  jmp @@Return

align ALIGN_CODE
@@Size8to16:                                            ;Number of characters including the ZTC
  vmovdqu xmm1, xmmword ptr [xdx]
  vmovdqu xmm2, xmmword ptr [xdx + 2*xax - 14]
  vpackuswb xmm1, xmm1, xmm1
  vpackuswb xmm2, xmm2, xmm2
  vmovq QWORD ptr [xcx], xmm1
  vmovq QWORD ptr [xcx + xax - 7], xmm2
  jmp @@Return

align ALIGN_CODE
@@Above15:
  test dl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Chars
  mov xax, xdx
  sub xax, xcx
  cmp xax, 16                                           ;The store would change characters that are
  jb @@Chars                                            ;  read again (in place conversion)
  vmovdqu xmmword ptr [xcx], xmm3
  lea xax, [xdx + 32]
  and xax, -32                                          ;xax -> next aligned block
  sub xax, xdx
  add xdx, xax
  shr xax, 1
  add xcx, xax
  ;The next 32 characters without a jump that depends on the alignment
  vmovdqa xmm1, xmmword ptr [xdx]
  vmovdqa xmm2, xmmword ptr [xdx + 16]
  vpackuswb xmm3, xmm1, xmm2                            ;xmm3 = 16 ANSI characters
  vpsrlw xmm1, xmm1, 8
  vpsrlw xmm2, xmm2, 8
  vpackuswb xmm1, xmm1, xmm2
  vpcmpeqb xmm1, xmm1, xmm0                             ;0FFh: high BYTE = 0
  vpcmpeqb xmm2, xmm3, xmm0                             ;0FFh: ZTC or character > 7FFFh
  vpandn xmm1, xmm2, xmm1
  vpmovmskb eax, xmm1
  xor eax, 0FFFFh                                       ;Bits of the ZTCs and invalid characters
  jnz @@Last
  vmovdqu xmmword ptr [xcx], xmm3
  add xdx, 32
  add xcx, 16
  vmovdqa xmm1, xmmword ptr [xdx]
  vmovdqa xmm2, xmmword ptr [xdx + 16]
  vpackuswb xmm3, xmm1, xmm2                            ;xmm3 = 16 ANSI characters
  vpsrlw xmm1, xmm1, 8
  vpsrlw xmm2, xmm2, 8
  vpackuswb xmm1, xmm1, xmm2
  vpcmpeqb xmm1, xmm1, xmm0                             ;0FFh: high BYTE = 0
  vpcmpeqb xmm2, xmm3, xmm0                             ;0FFh: ZTC or character > 7FFFh
  vpandn xmm1, xmm2, xmm1
  vpmovmskb eax, xmm1
  xor eax, 0FFFFh                                       ;Bits of the ZTCs and invalid characters
  jnz @@Last
  vmovdqu xmmword ptr [xcx], xmm3
  add xdx, 32
  add xcx, 16
@@Block:
  test dl, 32
  jz @@Block64
@@Block32:
  vmovdqa xmm1, xmmword ptr [xdx]
  vmovdqa xmm2, xmmword ptr [xdx + 16]
  vpackuswb xmm3, xmm1, xmm2                            ;xmm3 = 16 ANSI characters
  vpsrlw xmm1, xmm1, 8
  vpsrlw xmm2, xmm2, 8
  vpackuswb xmm1, xmm1, xmm2
  vpcmpeqb xmm1, xmm1, xmm0                             ;0FFh: high BYTE = 0
  vpcmpeqb xmm2, xmm3, xmm0                             ;0FFh: ZTC or character > 7FFFh
  vpandn xmm1, xmm2, xmm1
  vpmovmskb eax, xmm1
  xor eax, 0FFFFh                                       ;Bits of the ZTCs and invalid characters
  jnz @@Last
  vmovdqu xmmword ptr [xcx], xmm3
  add xdx, 32
  add xcx, 16
  test dl, 32
  jnz @@Block32                                         ;The second half of a block of 64 BYTEs

align ALIGN_CODE
@@Block64:
  vmovdqa ymm1, ymmword ptr [xdx]
  vmovdqa ymm2, ymmword ptr [xdx + 32]
  vpackuswb ymm3, ymm1, ymm2
  vpsrlw ymm1, ymm1, 8
  vpsrlw ymm2, ymm2, 8
  vpackuswb ymm1, ymm1, ymm2
  vpcmpeqb ymm1, ymm1, ymm0                             ;0FFh: high BYTE = 0
  vpcmpeqb ymm2, ymm3, ymm0                             ;0FFh: ZTC or character > 7FFFh
  vpandn ymm1, ymm2, ymm1
  vpmovmskb eax, ymm1
  cmp eax, -1
  jne @F                                                ;ZTC or invalid character
  vpermq ymm3, ymm3, 0D8h                               ;Restore the order of the characters
  vmovdqu ymmword ptr [xcx], ymm3
  add xdx, 64
  add xcx, 32
  jmp @@Block64
@@:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
  jmp @@Block32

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
StrW2StrA_AVX2 endp

OPTION PROC:DEFAULT
