; ==================================================================================================
; Title:      StrScan_AVX2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrLScan (SCAN_LIMITED = FALSE) and StrCScan (SCAN_LIMITED = TRUE).
;               - The character and the ZTC are searched in a single pass.
;               - The first 32 BYTEs are checked at once, then aligned blocks of 32 BYTEs up to the
;                 next 128 BYTE boundary and finally blocks of 128 BYTEs.
;               - Page safe: the loads are 32 BYTE aligned or don't cross a page boundary. A 128
;                 BYTE block is aligned, so it lies in a single page, and starts within the string
;                 and the limit.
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
; Procedure:  StrLScanA_AVX2 / StrLScanW_AVX2
; Purpose:    Scan from the beginning of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanA_AVX2 / StrCScanW_AVX2
; Purpose:    Scan from the beginning of a string for a character with length limitation.
;             Characters beyond dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
;             Arg3: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

if SCAN_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if SCAN_LIMITED
ProcName proc pString:POINTER, dMaxChars:DWORD, cChar:CHR
else
ProcName proc pString:POINTER, cChar:CHR
endif
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String
  vmovd xmm1, DWORD ptr [esp + $RetSize]                ;cChar is the last argument
elseif SCAN_LIMITED
  vmovd xmm1, r8d
else
  vmovd xmm1, edx
endif
if SCAN_LIMITED
if TARGET_BITNESS eq 32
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
endif
  $vpbroadcast ymm1, xmm1                               ;ymm1 = character in all positions
  vpxor xmm0, xmm0, xmm0
  mov eax, ecx
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - 32
  ja @@PageEnd                                          ;32 BYTEs would cross the page boundary
  vpxor ymm2, ymm1, ymmword ptr [xcx]                   ;Zero where the character is
  $vpminu ymm2, ymm2, ymmword ptr [xcx]                 ;Zero also where a ZTC is
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb eax, ymm2
  test eax, eax
  jz @@Next
  bsf eax, eax
  add xax, xcx                                          ;xax -> character or ZTC
@@Check:
  xor ecx, ecx
  cmp CHR ptr [xax], $ChrReg(rcx)
  cmove xax, xcx                                        ;Return NULL if the ZTC was reached
if SCAN_LIMITED
  cmp xax, xdx
  cmovae xax, xcx                                       ;Return NULL if it is beyond the limit
endif
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret $RetSize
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
if SCAN_LIMITED
  cmp xax, xdx
  jae @@Null                                            ;Limit reached
endif
  test al, 127
  jz @@Block
  vpxor ymm2, ymm1, ymmword ptr [xax]                   ;Zero where the character is
  $vpminu ymm2, ymm2, ymmword ptr [xax]                 ;Zero also where a ZTC is
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb ecx, ymm2
  test ecx, ecx
  jnz @@Found
  add xax, 32
  jmp @@Single

align ALIGN_CODE
@@Block:
  vpxor ymm2, ymm1, ymmword ptr [xax]
  $vpminu ymm2, ymm2, ymmword ptr [xax]
  vpxor ymm3, ymm1, ymmword ptr [xax + 32]
  $vpminu ymm3, ymm3, ymmword ptr [xax + 32]
  vpxor ymm4, ymm1, ymmword ptr [xax + 64]
  $vpminu ymm4, ymm4, ymmword ptr [xax + 64]
  vpxor ymm5, ymm1, ymmword ptr [xax + 96]
  $vpminu ymm5, ymm5, ymmword ptr [xax + 96]
  $vpminu ymm2, ymm2, ymm3
  $vpminu ymm4, ymm4, ymm5
  $vpminu ymm2, ymm2, ymm4
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb ecx, ymm2
  test ecx, ecx
  jnz @@FoundInBlock
  add xax, 128
if SCAN_LIMITED
  cmp xax, xdx
  jae @@Null                                            ;Limit reached
endif
  jmp @@Block

@@FoundInBlock:                                         ;Locate it, it is in one of the 4 parts
repeat 3
  vpxor ymm2, ymm1, ymmword ptr [xax]                   ;Zero where the character is
  $vpminu ymm2, ymm2, ymmword ptr [xax]                 ;Zero also where a ZTC is
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb ecx, ymm2
  test ecx, ecx
  jnz @@Found
  add xax, 32
endm
  vpxor ymm2, ymm1, ymmword ptr [xax]                   ;Zero where the character is
  $vpminu ymm2, ymm2, ymmword ptr [xax]                 ;Zero also where a ZTC is
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb ecx, ymm2
@@Found:
  bsf ecx, ecx
  add xax, xcx                                          ;xax -> character or ZTC
  xor ecx, ecx
  cmp CHR ptr [xax], $ChrReg(rcx)
  cmove xax, xcx                                        ;Return NULL if the ZTC was reached
if SCAN_LIMITED
  cmp xax, xdx
  cmovae xax, xcx                                       ;Return NULL if it is beyond the limit
endif
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret $RetSize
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
  vpxor ymm2, ymm1, ymmword ptr [xax]                   ;Zero where the character is
  $vpminu ymm2, ymm2, ymmword ptr [xax]                 ;Zero also where a ZTC is
  $vpcmpeq ymm2, ymm2, ymm0
  vpmovmskb eax, ymm2
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jz @@NextAligned
  bsf eax, eax
  add xax, xcx                                          ;xax -> character or ZTC
  jmp @@Check

if SCAN_LIMITED
@@Zero:
  xor eax, eax                                          ;The upper YMM parts are still unused
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  add xcx, 32
@@OddStart:
  mov xax, xcx
  vmovd ecx, xmm1                                       ;cx = character
@@OddScan:
if SCAN_LIMITED
  cmp xax, xdx
  jae @@Null                                            ;Limit reached
endif
  cmp WORD ptr [xax], 0
  je @@Null
  cmp [xax], cx
  je @@Exit
  add xax, sizeof(CHR)
  jmp @@OddScan
endif

if SCAN_LIMITED or (TARGET_STR_TYPE eq STR_TYPE_WIDE)
@@Null:
  xor eax, eax
@@Exit:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
