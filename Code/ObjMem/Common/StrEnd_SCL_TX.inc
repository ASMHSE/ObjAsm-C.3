; ==================================================================================================
; Title:      StrEnd_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - StrLength, StrSize and StrEnd. The including file must define ProcName and $Result
;                 (RESULT_LENGTH, RESULT_SIZE or RESULT_END).
;               - Character and bitness neutral code.
;               - The first 2 units (8 or 16 BYTEs) are checked at once without a jump that depends
;                 on the length, the next 6 or 10 units one by one. Then aligned pairs of units are checked
;                 with a short test that is only wrong for characters above 80h (WIDE: 8000h). If one
;                 is found, the rest is checked with the exact test.
;               - Page safe: the loads are aligned or don't cross a page boundary.
;             Version C.1.2, December 2026
;               - Fewer instructions per unit, more single units: faster with 32 to 63 characters.
; ==================================================================================================


RESULT_LENGTH equ 0
RESULT_SIZE   equ 1
RESULT_END    equ 2

if TARGET_BITNESS eq 32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <00010001h>
    $HighBits textequ <80008000h>
  else
    $LowBits  textequ <01010101h>
    $HighBits textequ <80808080h>
  endif
  $ValA textequ <ecx>
  $ValB textequ <edx>
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    $LowBits  textequ <0FFFEFFFEFFFEFFFFh>              ;-0001000100010001h
    $HighBits textequ <8000800080008000h>
  else
    $LowBits  textequ <0FEFEFEFEFEFEFEFFh>              ;-0101010101010101h
    $HighBits textequ <8080808080808080h>
  endif
  $ValA textequ <r8>
  $ValB textequ <r9>
endif

;Replace Val by the high bits of its zero characters. The lowest bit is exact. Changes Temp
ZeroBits macro Val:req, Temp:req
if TARGET_BITNESS eq 32
  lea Temp, [Val - $LowBits]
  not Val
  and Val, Temp
  and Val, $HighBits
else
  lea Temp, [Val + r10]
  not Val
  and Val, Temp
  and Val, r11
endif
endm

ReturnSCL macro
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
endm

;Return the result. xax -> ZTC (WIDE: 2nd BYTE of the ZTC)
ReturnAddress macro
if $Result eq RESULT_END
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    dec xax
  endif
else
  if TARGET_BITNESS eq 32
    sub eax, [esp + 4]
  else
    sub rax, rcx
  endif
  if $Result eq RESULT_SIZE
    inc eax
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1
  endif
endif
  ReturnSCL
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthA_SCL / StrLengthW_SCL
; Purpose:    Determine the length of a string not including the zero terminating character.
; Arguments:  Arg1: -> String.
; Return:     eax = Length of the string in characters.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSizeA_SCL / StrSizeW_SCL
; Purpose:    Determine the size of a string including the zero terminating character.
; Arguments:  Arg1: -> String.
; Return:     eax = Size of the string in BYTEs.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_SCL / StrEndW_SCL
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     xax -> ZTC.

  ;Units that are checked one by one before the pairs of units
if (TARGET_BITNESS eq 64) and (TARGET_STR_TYPE eq STR_TYPE_ANSI)
  SINGLE_UNITS equ 6
else
  SINGLE_UNITS equ 10
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> String
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Odd
endif
  ??mov r10, $LowBits
  ??mov r11, $HighBits
  mov eax, ecx
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - 2*sizeof(POINTER)
  ja @@PageEnd                                          ;The units would cross the page boundary

  ;First 2 units
  mov $ValB, [xcx + sizeof(POINTER)]
  mov $ValA, [xcx]
  ZeroBits $ValB, xax
  ZeroBits $ValA, xax
  mov xax, $ValA
  or xax, $ValB
  jz @@Next
  bsf xax, $ValB
  lea eax, [eax + 8*sizeof(POINTER)]
  bsf $ValA, $ValA
  cmovnz xax, $ValA                                     ;The first unit has priority
if $Result eq RESULT_LENGTH
  shr eax, 2 + sizeof(CHR)                              ;Bits => characters
else
  shr eax, 3                                            ;Bits => BYTEs
  if $Result eq RESULT_SIZE
    inc eax
  elseif TARGET_BITNESS eq 32
    add eax, [esp + 4]
  else
    add rax, rcx
  endif
  if ($Result eq RESULT_END) and (TARGET_STR_TYPE eq STR_TYPE_WIDE)
    dec xax
  endif
endif
  ReturnSCL

align ALIGN_CODE
@@Next:
  ?mov eax, [esp + 4]
  ??mov rax, rcx
  add xax, 2*sizeof(POINTER)
  and xax, -sizeof(POINTER)                             ;xax -> next aligned unit
  @Offs = 0
repeat SINGLE_UNITS                                     ;Short strings: exact test of single units
  mov $ValB, [xax + @Offs]
  ZeroBits $ValB, $ValA
  jnz @CatStr(<@@Found>, %@Offs)
  @Offs = @Offs + sizeof(POINTER)
endm
  add xax, SINGLE_UNITS*sizeof(POINTER)
  and xax, -2*sizeof(POINTER)                           ;xax -> aligned pair
  jmp @@Pair
align ALIGN_CODE
@@NextPair:
  add xax, 4*sizeof(POINTER)
@@Pair:
if TARGET_BITNESS eq 32
  mov ecx, [eax]
  mov edx, [eax + 4]
  sub ecx, $LowBits
  sub edx, $LowBits
  or ecx, edx
  test ecx, $HighBits
  jnz @@Check
  mov ecx, [eax + 8]
  mov edx, [eax + 12]
  sub ecx, $LowBits
  sub edx, $LowBits
  or ecx, edx
  test ecx, $HighBits
  jz @@NextPair
else
  mov r8, [rax]
  mov r9, [rax + 8]
  add r8, r10
  add r9, r10
  or r8, r9
  test r8, r11
  jnz @@Check
  mov r8, [rax + 16]
  mov r9, [rax + 24]
  add r8, r10
  add r9, r10
  or r8, r9
  test r8, r11
  jz @@NextPair
endif
  add xax, 2*sizeof(POINTER)

  ;ZTC or a character above 80h
@@Check:
if TARGET_BITNESS eq 32
  push ebx
  $Temp textequ <ebx>
else
  $Temp textequ <rdx>
endif
  mov $ValA, [xax]
  mov $ValB, [xax + sizeof(POINTER)]
  ZeroBits $ValA, $Temp
  ZeroBits $ValB, $Temp
  mov $Temp, $ValA
  or $Temp, $ValB
  jz @@Exact
  bsf $Temp, $ValB
  lea $Temp, [$Temp + 8*sizeof(POINTER)]
  bsf $ValA, $ValA
  cmovnz $Temp, $ValA                                   ;The first unit has priority
  shr $Temp, 3
  add xax, $Temp
if TARGET_BITNESS eq 32
  pop ebx
endif
  ReturnAddress

  ;Exact test of each unit
align ALIGN_CODE
@@Exact:
if TARGET_BITNESS eq 32
  pop ebx
endif
  add xax, 2*sizeof(POINTER)
  mov $ValB, [xax]
@@Scan:
repeat 3
  ZeroBits $ValB, $ValA
  jnz @@Found
  mov $ValB, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
endm
  ZeroBits $ValB, $ValA
  jnz @@Found
  mov $ValB, [xax + sizeof(POINTER)]
  add xax, sizeof(POINTER)
  jmp @@Scan

@@Found:
  bsf $ValB, $ValB
  shr $ValB, 3
  add xax, $ValB
  ReturnAddress

  ;The ZTC is in one of the single units
  @Offs = 0
repeat SINGLE_UNITS
align 8
@CatStr(<@@Found>, %@Offs, <:>)
  if @Offs ne 0
    add xax, @Offs
  endif
  bsf $ValB, $ValB
  shr $ValB, 3
  add xax, $ValB
  ReturnAddress
  @Offs = @Offs + sizeof(POINTER)
endm

  ;The string starts in the last units of a page
align ALIGN_CODE
@@PageEnd:
  mov xax, xcx
  and xax, -sizeof(POINTER)                             ;xax -> first aligned unit
if TARGET_BITNESS eq 32
  shl ecx, 3                                            ;cl = 8*misalignment
  mov edx, [eax]
  not edx                                               ;Set all BYTEs in front of the string to FFh
  shr edx, cl
  shl edx, cl
  not edx
else
  mov rdx, rcx                                          ;Save the string address
  shl ecx, 3                                            ;cl = 8*misalignment
  mov r9, [rax]
  not r9
  shr r9, cl
  shl r9, cl
  not r9
  mov rcx, rdx
endif
  jmp @@Scan

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:
  mov xax, xcx
@@:
  cmp WORD ptr [xax], 0
  lea xax, [xax + sizeof(CHR)]
  jne @B
  dec xax                                               ;-> 2nd BYTE of the ZTC
  ReturnAddress
endif
ProcName endp

OPTION PROC:DEFAULT
