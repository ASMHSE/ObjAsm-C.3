; ==================================================================================================
; Title:      StrEnd_AVX2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The first 32 BYTEs are checked at once, then aligned blocks of 32 BYTEs up to the
;                 next 128 BYTE boundary and finally blocks of 128 BYTEs.
;               - Page safe: the loads are 32 BYTE aligned or don't cross a page boundary. A 128
;                 BYTE block is aligned, so it lies in a single page.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $vpcmpeq textequ <vpcmpeqw>
  $vpminu textequ <vpminuw>
  $vpbroadcast textequ <vpbroadcastw>
else
  $vpcmpeq textequ <vpcmpeqb>
  $vpminu textequ <vpminub>
  $vpbroadcast textequ <vpbroadcastb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_AVX2 / StrEndW_AVX2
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
  vpxor xmm0, xmm0, xmm0
  cmp eax, PAGESIZE - 32
  ja @@PageEnd                                          ;32 BYTEs would cross the page boundary
  $vpcmpeq ymm1, ymm0, ymmword ptr [xcx]
  vpmovmskb eax, ymm1
  test eax, eax
  jz @@Next
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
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
  lea xax, [xcx + 32]
  and xax, -32                                          ;xax -> next aligned block
@@Single:
  test al, 127
  jz @@Block
  $vpcmpeq ymm1, ymm0, ymmword ptr [xax]
  vpmovmskb ecx, ymm1
  test ecx, ecx
  jnz @@Found
  add xax, 32
  jmp @@Single

align ALIGN_CODE
@@Block:
  $vpcmpeq ymm1, ymm0, ymmword ptr [xax]
  $vpcmpeq ymm2, ymm0, ymmword ptr [xax + 32]
  $vpcmpeq ymm3, ymm0, ymmword ptr [xax + 64]
  $vpcmpeq ymm4, ymm0, ymmword ptr [xax + 96]
  vpor ymm5, ymm1, ymm2
  vpor ymm5, ymm5, ymm3
  vpor ymm5, ymm5, ymm4
  vpmovmskb ecx, ymm5
  test ecx, ecx
  jnz @@FoundInBlock
  add xax, 128
  jmp @@Block

@@FoundInBlock:
  vpmovmskb ecx, ymm1
  test ecx, ecx
  jnz @@Found
  add xax, 32
  vpmovmskb ecx, ymm2
  test ecx, ecx
  jnz @@Found
  add xax, 32
  vpmovmskb ecx, ymm3
  test ecx, ecx
  jnz @@Found
  add xax, 32
  vpmovmskb ecx, ymm4
@@Found:
  bsf ecx, ecx
  add xax, xcx                                          ;xax -> ZTC
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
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
  and xax, -32
  $vpcmpeq ymm1, ymm0, ymmword ptr [xax]
  vpmovmskb eax, ymm1
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  add xcx, 32
@@OddStart:
  lea xax, [xcx - sizeof(CHR)]
@@:
  add xax, sizeof(CHR)
  cmp WORD ptr [xax], 0
  jne @B
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
