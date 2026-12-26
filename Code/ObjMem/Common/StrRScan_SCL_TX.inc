; ==================================================================================================
; Title:      StrRScan_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Calls StrEnd_SCL and scans backwards. Checks a DWORD (32 bit) or a QWORD (64 bit)
;                 at once.
;               - Page safe: the loads are aligned, so they never cross a page boundary, and each
;                 of them contains at least 1 BYTE of the string.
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

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $StrEnd textequ <StrEndW_SCL>
else
  $StrEnd textequ <StrEndA_SCL>
endif

if TARGET_BITNESS eq 32
  $cChr textequ <$ChrReg(ebx)>
else
  $cChr textequ <$ChrReg(r8)>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRScanA_SCL / StrRScanW_SCL
; Purpose:    Scan from the end of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     xax -> Character address or NULL if not found. The ZTC is never found.

if TARGET_BITNESS eq 32
OPTION PROC:NONE
endif

.code
align ALIGN_CODE
ProcName proc pString:POINTER, cChar:CHR
if TARGET_BITNESS eq 32
  invoke $StrEnd, [esp + 4]                             ;eax -> ZTC
  push ebx
  push esi
  mov ecx, [esp + 12]                                   ;ecx -> String
  movzx ebx, CHR ptr [esp + 16]                         ;cChar
  imul ebx, ebx, $LowBits                               ;ebx = character in all positions
else
  invoke $StrEnd, rcx                                   ;rax -> ZTC
  mov rcx, pString
  movzx r8d, cChar
  mov r9, $LowBits
  mov r11, $HighBits
  imul r8, r9                                           ;r8 = character in all positions
endif
@@Chars:                                                ;A WCHAR on an odd address remains here
  cmp xax, xcx
  je @@Null                                             ;Begin of the string reached
  sub xax, sizeof(CHR)
  cmp [xax], $cChr
  je @@Exit
  test al, sizeof(POINTER) - 1
  jnz @@Chars

align ALIGN_CODE
@@Scan:
  cmp xax, xcx
  jbe @@Null                                            ;Begin of the string reached
if TARGET_BITNESS eq 32
  mov edx, [eax - sizeof(POINTER)]
  xor edx, ebx
  lea esi, [edx - $LowBits]
  not edx
  and esi, edx
  test esi, $HighBits
else
  mov rdx, [rax - sizeof(POINTER)]
  xor rdx, r8
  mov r10, rdx
  sub r10, r9
  not rdx
  and r10, rdx
  test r10, r11
endif
  jnz @@Chars                                           ;Hit, possibly in front of the string
  sub xax, sizeof(POINTER)
  jmp @@Scan

@@Null:
  xor eax, eax
@@Exit:
if TARGET_BITNESS eq 32
  pop esi
  pop ebx
  ret 8
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
