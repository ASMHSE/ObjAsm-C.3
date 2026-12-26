; ==================================================================================================
; Title:      StrScan_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrLScan (SCAN_LIMITED = FALSE) and StrCScan (SCAN_LIMITED = TRUE).
;               - The character and the ZTC are searched in a single pass. Checks a DWORD (32 bit)
;                 or a QWORD (64 bit) at once.
;               - With n = not Value, not(n + LowBits) and n and HighBits is not zero if Value
;                 contains a zero character. The lowest bit set belongs to the first one.
;               - Page safe: the loads are aligned, so they never cross a page boundary, and each
;                 of them contains at least 1 BYTE of the string within the limit.
; ==================================================================================================


if TARGET_BITNESS eq 32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <00010001h>
    $HighBits textequ <80008000h>
  else
    $LowBits  textequ <01010101h>
    $HighBits textequ <80808080h>
  endif
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <0001000100010001h>
    $HighBits textequ <8000800080008000h>
  else
    $LowBits  textequ <0101010101010101h>
    $HighBits textequ <8080808080808080h>
  endif
endif

if TARGET_BITNESS eq 32
  $Val textequ <ebx>
  $Pattern textequ <esi>
else
  $Val textequ <r11>
  $Pattern textequ <r8>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLScanA_SCL / StrLScanW_SCL
; Purpose:    Scan from the beginning of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanA_SCL / StrCScanW_SCL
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
if TARGET_BITNESS eq 32
if SCAN_LIMITED
  mov [esp + 8], edx                                    ;Replace dMaxChars by the end address
  $End textequ <[esp + 16]>
endif
  push ebx
  push esi
  movzx esi, CHR ptr [esp + $RetSize + 8]               ;cChar is the last argument
else
if SCAN_LIMITED
  mov [rsp + 16], rdx                                   ;Store the end address in the shadow space
  $End textequ <[rsp + 16]>
  movzx r8d, $ChrReg(r8)
else
  movzx r8d, $ChrReg(rdx)
endif
endif
  mov xax, xcx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
if TARGET_BITNESS eq 32
  imul esi, esi, $LowBits                               ;esi = character in all positions
else
  mov r9, $LowBits
  mov r10, $HighBits
  imul r8, r9                                           ;r8 = character in all positions
endif
  and xax, -sizeof(POINTER)                             ;xax -> first aligned block
  shl ecx, 3                                            ;cl = 8*misalignment
  mov xdx, -1
  shl xdx, cl                                           ;Mask of the BYTEs that belong to the string
  mov $Val, [xax]
  not $Val
  and $Val, xdx                                         ;The other BYTEs can't be a hit
  and xdx, $Pattern
if TARGET_BITNESS eq 32
  lea ecx, [ebx + $LowBits]
  not ecx
  and ecx, ebx                                          ;ZTC
  xor ebx, edx
  lea edx, [ebx + $LowBits]
  not edx
  and edx, ebx                                          ;Character
  or ecx, edx
  and ecx, $HighBits                                    ;Lowest bit set = first hit
else
  lea rcx, [r11 + r9]
  not rcx
  and rcx, r11                                          ;ZTC
  xor r11, rdx
  lea rdx, [r11 + r9]
  not rdx
  and rdx, r11                                          ;Character
  or rcx, rdx
  and rcx, r10                                          ;Lowest bit set = first hit
endif
  jnz @@Found
align ALIGN_CODE
@@Scan:
  add xax, sizeof(POINTER)
if SCAN_LIMITED
  cmp xax, $End
  jae @@Null                                            ;Limit reached
endif
  mov $Val, [xax]
  not $Val
if TARGET_BITNESS eq 32
  lea ecx, [ebx + $LowBits]
  not ecx
  and ecx, ebx                                          ;ZTC
  xor ebx, esi
  lea edx, [ebx + $LowBits]
  not edx
  and edx, ebx                                          ;Character
  or ecx, edx
  and ecx, $HighBits                                    ;Lowest bit set = first hit
else
  lea rcx, [r11 + r9]
  not rcx
  and rcx, r11                                          ;ZTC
  xor r11, r8
  lea rdx, [r11 + r9]
  not rdx
  and rdx, r11                                          ;Character
  or rcx, rdx
  and rcx, r10                                          ;Lowest bit set = first hit
endif
  jz @@Scan

@@Found:
  bsf xcx, xcx
  shr ecx, 3
  add xax, xcx                                          ;xax -> character or ZTC (WIDE: + 1)
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  and xax, -2
endif
  xor ecx, ecx
  cmp CHR ptr [xax], $ChrReg(rcx)
  cmove xax, xcx                                        ;Return NULL if the ZTC was reached
if SCAN_LIMITED
  cmp xax, $End
  cmovae xax, xcx                                       ;Return NULL if it is beyond the limit
endif
@@Exit:
if TARGET_BITNESS eq 32
  pop esi
  pop ebx
  ret $RetSize
else
  ret
endif

if SCAN_LIMITED or (TARGET_STR_TYPE eq STR_TYPE_WIDE)
@@Null:
  xor eax, eax
  jmp @@Exit
endif

if SCAN_LIMITED
@@Zero:
  xor eax, eax                                          ;Nothing was pushed until here
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
if SCAN_LIMITED
  cmp xax, $End
  jae @@Null                                            ;Limit reached
endif
  movzx ecx, WORD ptr [xax]
  test ecx, ecx
  jz @@Null
if TARGET_BITNESS eq 32
  cmp ecx, esi
else
  cmp ecx, r8d
endif
  je @@Exit
  add xax, sizeof(CHR)
  jmp @@Odd
endif
ProcName endp

OPTION PROC:DEFAULT
