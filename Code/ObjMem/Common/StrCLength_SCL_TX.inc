; ==================================================================================================
; Title:      StrCLength_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Checks a DWORD (32 bit) or a QWORD (64 bit) at once.
;               - Page safe: the loads are aligned, so they never cross a page boundary, and each of
;                 them contains at least 1 BYTE of the string within the limit.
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

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCLengthA_SCL / StrCLengthW_SCL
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
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif

if TARGET_BITNESS eq 32
  mov [esp + 8], edx                                    ;Replace dMaxChars by the end address
  mov eax, ecx
  and eax, -4                                           ;eax -> first aligned DWORD
  shl ecx, 3                                            ;cl = 8*misalignment (modulo 32)
  mov edx, [eax]
  not edx                                               ;Set all BYTEs in front of the string to FFh
  shr edx, cl
  shl edx, cl
  not edx
align ALIGN_CODE
@@Scan:
repeat 3
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits                                    ;Lowest bit set = high bit of the ZTC
  jnz @@Found
  add eax, sizeof(DWORD)
  cmp eax, [esp + 8]
  jae @@Done                                            ;Limit reached
  mov edx, [eax]
endm
  lea ecx, [edx - $LowBits]
  not edx
  and ecx, edx
  and ecx, $HighBits
  jnz @@Found
  add eax, sizeof(DWORD)
  cmp eax, [esp + 8]
  jae @@Done
  mov edx, [eax]
  jmp @@Scan

@@Found:
  bsf ecx, ecx
  shr ecx, 3
  add eax, ecx                                          ;eax -> ZTC (WIDE: ZTC + 1)
@@Done:
  mov ecx, [esp + 4]                                    ;ecx -> String
  mov edx, [esp + 8]                                    ;edx -> end
else
  mov r9, rcx                                           ;r9 -> String
  mov r10, $LowBits
  mov r11, $HighBits
  mov rax, rcx
  and rax, -8                                           ;rax -> first aligned QWORD
  shl ecx, 3                                            ;cl = 8*misalignment (modulo 64)
  mov r8, [rax]
  not r8                                                ;Set all BYTEs in front of the string to FFh
  shr r8, cl
  shl r8, cl
  not r8
align ALIGN_CODE
@@Scan:
repeat 3
  mov rcx, r8
  sub rcx, r10
  not r8
  and rcx, r8
  and rcx, r11                                          ;Lowest bit set = high bit of the ZTC
  jnz @@Found
  add rax, sizeof(QWORD)
  cmp rax, rdx
  jae @@Done                                            ;Limit reached
  mov r8, [rax]
endm
  mov rcx, r8
  sub rcx, r10
  not r8
  and rcx, r8
  and rcx, r11
  jnz @@Found
  add rax, sizeof(QWORD)
  cmp rax, rdx
  jae @@Done
  mov r8, [rax]
  jmp @@Scan

@@Found:
  bsf rcx, rcx
  shr ecx, 3
  add rax, rcx                                          ;rax -> ZTC (WIDE: ZTC + 1)
@@Done:
  mov rcx, r9                                           ;rcx -> String
endif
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

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  mov xax, xcx
@@:
  cmp WORD ptr [xax], 0
  je @@Result
  add xax, sizeof(CHR)
  cmp xax, xdx
  jb @B
  jmp @@Result
endif
ProcName endp

OPTION PROC:DEFAULT
