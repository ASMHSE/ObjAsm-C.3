; ==================================================================================================
; Title:      StrCLength_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The first 16 BYTEs are checked at once, then aligned blocks of 16 BYTEs up to the
;                 next 64 BYTE boundary and finally blocks of 64 BYTEs.
;               - Page safe: the loads are 16 BYTE aligned or don't cross a page boundary. A 64 BYTE
;                 block is aligned, so it lies in a single page, and starts within the limit.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $pcmpeq textequ <pcmpeqw>
else
  $pcmpeq textequ <pcmpeqb>
endif
if TARGET_BITNESS eq 32
  $Mask textequ <ecx>
  $xMask textequ <ecx>
else
  $Mask textequ <r8d>
  $xMask textequ <r8>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCLengthA_SSE2 / StrCLengthW_SSE2
; Purpose:    Get the character count of a string with length limitation. Characters beyond
;             dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
; Return:     eax = Limited character count, excluding the ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER, dMaxChars:DWORD
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String
  mov edx, [esp + 8]                                    ;edx = dMaxChars
  test edx, edx
  jz @@Zero
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add edx, edx
    sbb eax, eax
    or edx, eax                                         ;Limit to FFFFFFFFh on overflow
  endif
  add edx, ecx
  sbb eax, eax
  or edx, eax                                           ;edx -> end = first BYTE beyond the limit
else
  test edx, edx
  jz @@Zero
  mov edx, edx                                          ;Clear the upper DWORD
  lea rdx, [rcx + sizeof(CHR)*rdx]                      ;rdx -> end = first BYTE beyond the limit
endif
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
  cmp xax, xdx
  cmova xax, xdx                                        ;Don't exceed the limit
  sub xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1
endif
if TARGET_BITNESS eq 32
  ret 8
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
  cmp xax, xdx
  jae @@Done                                            ;Limit reached
  test al, 63
  jz @@Block
  movdqa xmm1, xmmword ptr [xax]
  $pcmpeq xmm1, xmm0
  pmovmskb $Mask, xmm1
  test $Mask, $Mask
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
  pmovmskb $Mask, xmm5
  test $Mask, $Mask
  jnz @@FoundInBlock
  add xax, 64
  cmp xax, xdx
  jb @@Block
  jmp @@Done                                            ;Limit reached

@@FoundInBlock:
  pmovmskb $Mask, xmm1
  test $Mask, $Mask
  jnz @@Found
  add xax, 16
  pmovmskb $Mask, xmm2
  test $Mask, $Mask
  jnz @@Found
  add xax, 16
  pmovmskb $Mask, xmm3
  test $Mask, $Mask
  jnz @@Found
  add xax, 16
  pmovmskb $Mask, xmm4
@@Found:
  bsf $Mask, $Mask
  add xax, $xMask                                       ;xax -> ZTC
@@Done:
  ?mov ecx, [esp + 4]                                   ;xcx -> String
@@Result:
  cmp xax, xdx
  cmova xax, xdx                                        ;Don't exceed the limit
  sub xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1
endif
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

@@Zero:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@PageEnd:
  mov xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@OddScan
endif
  and xax, -16
  movdqa xmm1, xmmword ptr [xax]
  $pcmpeq xmm1, xmm0
  pmovmskb eax, xmm1
  shl eax, 16                                           ;Bit 4 of the address is always set here
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
  jmp @@Result

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  lea xax, [xcx + 16]
@@OddScan:
  cmp xax, xdx
  jae @@Result                                          ;Limit reached
  cmp WORD ptr [xax], 0
  je @@Result
  add xax, sizeof(CHR)
  jmp @@OddScan
endif
ProcName endp

OPTION PROC:DEFAULT
