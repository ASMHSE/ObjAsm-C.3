; ==================================================================================================
; Title:      StrScan_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrLScan (SCAN_LIMITED = FALSE) and StrCScan (SCAN_LIMITED = TRUE).
;               - The character and the ZTC are searched in a single pass.
;               - The first 16 BYTEs are checked at once, then aligned blocks of 16 BYTEs up to the
;                 next 64 BYTE boundary and finally blocks of 64 BYTEs.
;               - Page safe: the loads are 16 BYTE aligned or don't cross a page boundary. A 64
;                 BYTE block is aligned, so it lies in a single page, and starts within the string
;                 and the limit.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $pcmpeq textequ <pcmpeqw>
else
  $pcmpeq textequ <pcmpeqb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLScanA_SSE2 / StrLScanW_SSE2
; Purpose:    Scan from the beginning of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanA_SSE2 / StrCScanW_SSE2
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
  movd xmm1, DWORD ptr [esp + $RetSize]                 ;cChar is the last argument
elseif SCAN_LIMITED
  movd xmm1, r8d
else
  movd xmm1, edx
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
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  punpcklbw xmm1, xmm1
endif
  pshuflw xmm1, xmm1, 0
  pshufd xmm1, xmm1, 0                                  ;xmm1 = character in all positions
  pxor xmm0, xmm0
  mov eax, ecx
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - 16
  ja @@PageEnd                                          ;16 BYTEs would cross the page boundary
  movdqu xmm2, xmmword ptr [xcx]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  por xmm2, xmm3
  pmovmskb eax, xmm2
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
  lea xax, [xcx + 16]
  and xax, -16                                          ;xax -> next aligned block
@@Single:
if SCAN_LIMITED
  cmp xax, xdx
  jae @@Null                                            ;Limit reached
endif
  test al, 63
  jz @@Block
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  por xmm2, xmm3
  pmovmskb ecx, xmm2
  test ecx, ecx
  jnz @@Found
  add xax, 16
  jmp @@Single

align ALIGN_CODE
@@Block:
  movdqa xmm4, xmmword ptr [xax]
  movdqa xmm3, xmm4
  $pcmpeq xmm4, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm3
  movdqa xmm2, xmmword ptr [xax + 16]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm4, xmm3
  movdqa xmm2, xmmword ptr [xax + 32]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm4, xmm3
  movdqa xmm2, xmmword ptr [xax + 48]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1
  $pcmpeq xmm3, xmm0
  por xmm4, xmm2
  por xmm4, xmm3
  pmovmskb ecx, xmm4
  test ecx, ecx
  jnz @@FoundInBlock
  add xax, 64
if SCAN_LIMITED
  cmp xax, xdx
  jae @@Null                                            ;Limit reached
endif
  jmp @@Block

@@FoundInBlock:                                         ;Locate it, it is in one of the 4 parts
repeat 3
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  por xmm2, xmm3
  pmovmskb ecx, xmm2
  test ecx, ecx
  jnz @@Found
  add xax, 16
endm
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  por xmm2, xmm3
  pmovmskb ecx, xmm2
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
  and xax, -16
  movdqa xmm2, xmmword ptr [xax]
  movdqa xmm3, xmm2
  $pcmpeq xmm2, xmm1                                    ;Character
  $pcmpeq xmm3, xmm0                                    ;ZTC
  por xmm2, xmm3
  pmovmskb eax, xmm2
  shl eax, 16                                           ;Bit 4 of the address is always set here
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
  add xcx, 16
@@OddStart:
  mov xax, xcx
  movd ecx, xmm1                                        ;cx = character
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
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
