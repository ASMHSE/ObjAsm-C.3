; ==================================================================================================
; Title:      StrCLength_AVX2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The first 32 BYTEs are checked at once, then aligned blocks of 32 BYTEs up to the
;                 next 128 BYTE boundary and finally blocks of 128 BYTEs.
;               - Page safe: the loads are 32 BYTE aligned or don't cross a page boundary. A 128
;                 BYTE block is aligned, so it lies in a single page, and starts within the limit.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $vpcmpeq textequ <vpcmpeqw>
else
  $vpcmpeq textequ <vpcmpeqb>
endif
$Mask textequ <ecx>                                     ;UASM 2.57 encodes r8d with ymmN wrongly
$xMask textequ <xcx>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCLengthA_AVX2 / StrCLengthW_AVX2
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
  vpxor xmm0, xmm0, xmm0
  cmp eax, PAGESIZE - 32
  ja @@PageEnd                                          ;32 BYTEs would cross the page boundary
  $vpcmpeq ymm1, ymm0, ymmword ptr [xcx]
  vpmovmskb eax, ymm1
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
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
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
  ??mov r8, rcx                                         ;r8 -> String
  lea xax, [xcx + 32]
  and xax, -32                                          ;xax -> next aligned block
@@Single:
  cmp xax, xdx
  jae @@Done                                            ;Limit reached
  test al, 127
  jz @@Block
  $vpcmpeq ymm1, ymm0, ymmword ptr [xax]
  vpmovmskb $Mask, ymm1
  test $Mask, $Mask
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
  vpmovmskb $Mask, ymm5
  test $Mask, $Mask
  jnz @@FoundInBlock
  add xax, 128
  cmp xax, xdx
  jb @@Block
  jmp @@Done                                            ;Limit reached

@@FoundInBlock:
  vpmovmskb $Mask, ymm1
  test $Mask, $Mask
  jnz @@Found
  add xax, 32
  vpmovmskb $Mask, ymm2
  test $Mask, $Mask
  jnz @@Found
  add xax, 32
  vpmovmskb $Mask, ymm3
  test $Mask, $Mask
  jnz @@Found
  add xax, 32
  vpmovmskb $Mask, ymm4
@@Found:
  bsf $Mask, $Mask
  add xax, $xMask                                       ;xax -> ZTC
@@Done:
  ?mov ecx, [esp + 4]                                   ;xcx -> String
  ??mov rcx, r8
@@Result:
  cmp xax, xdx
  cmova xax, xdx                                        ;Don't exceed the limit
  sub xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1
endif
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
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
  and xax, -32
  $vpcmpeq ymm1, ymm0, ymmword ptr [xax]
  vpmovmskb eax, ymm1
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
  jmp @@Result

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  lea xax, [xcx + 32]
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
