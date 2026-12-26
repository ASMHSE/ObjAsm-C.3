; ==================================================================================================
; Title:      StrEnd_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The first 16 BYTEs are checked at once, then aligned blocks of 16 BYTEs up to the
;                 next 64 BYTE boundary and finally blocks of 64 BYTEs.
;               - Page safe: the loads are 16 BYTE aligned or don't cross a page boundary. A 64
;                 BYTE block is aligned, so it lies in a single page.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $pcmpeq textequ <pcmpeqw>
else
  $pcmpeq textequ <pcmpeqb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_SSE2 / StrEndW_SSE2
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     xax -> ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> String
  mov eax, ecx
  and eax, PAGESIZE - 1
  pxor xmm0, xmm0
  cmp eax, PAGESIZE - 16
  ja @@PageEnd                                          ;16 BYTEs would cross the page boundary
  movdqu xmm1, xmmword ptr [xcx]
  $pcmpeq xmm1, xmm0
  pmovmskb eax, xmm1
  test eax, eax
  jz @@Next
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

align ALIGN_CODE
@@Next:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
@@NextAligned:
  lea xax, [xcx + 16]
  and xax, -16                                          ;xax -> next aligned block
@@Single:
  test al, 63
  jz @@Block
  movdqa xmm1, xmmword ptr [xax]
  $pcmpeq xmm1, xmm0
  pmovmskb ecx, xmm1
  test ecx, ecx
  jnz @@Found
  add xax, 16
  jmp @@Single

align ALIGN_CODE
@@Block:
  movdqa xmm1, xmmword ptr [xax]
  $pcmpeq xmm1, xmm0
  movdqa xmm2, xmmword ptr [xax + 16]
  $pcmpeq xmm2, xmm0
  movdqa xmm3, xmmword ptr [xax + 32]
  $pcmpeq xmm3, xmm0
  movdqa xmm4, xmmword ptr [xax + 48]
  $pcmpeq xmm4, xmm0
  movdqa xmm5, xmm1
  por xmm5, xmm2
  por xmm5, xmm3
  por xmm5, xmm4
  pmovmskb ecx, xmm5
  test ecx, ecx
  jnz @@FoundInBlock
  add xax, 64
  jmp @@Block

@@FoundInBlock:
  pmovmskb ecx, xmm1
  test ecx, ecx
  jnz @@Found
  add xax, 16
  pmovmskb ecx, xmm2
  test ecx, ecx
  jnz @@Found
  add xax, 16
  pmovmskb ecx, xmm3
  test ecx, ecx
  jnz @@Found
  add xax, 16
  pmovmskb ecx, xmm4
@@Found:
  bsf ecx, ecx
  add xax, xcx                                          ;xax -> ZTC
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

align ALIGN_CODE
@@PageEnd:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@OddStart
endif
  mov xax, xcx
  and xax, -16
  movdqa xmm1, xmmword ptr [xax]
  $pcmpeq xmm1, xmm0
  pmovmskb eax, xmm1
  shl eax, 16                                           ;Bit 4 of the address is always set here
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  add xcx, 16
@@OddStart:
  lea xax, [xcx - sizeof(CHR)]
@@:
  add xax, sizeof(CHR)
  cmp WORD ptr [xax], 0
  jne @B
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
