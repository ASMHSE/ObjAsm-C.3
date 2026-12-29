; ==================================================================================================
; Title:      DigitMacros_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Macros of DateToStr and TimeToStr.
;               - Character and bitness neutral code.
; ==================================================================================================


%externdef TwoDecDigitTable&TARGET_STR_AFFIX:CHR

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $LoadPair textequ <mov ecx, DCHR ptr>
  $PairReg  textequ <ecx>
else
  $LoadPair textequ <movzx ecx, DCHR ptr>
  $PairReg  textequ <cx>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      Write2Digits
; Purpose:    Write a number with 2 digits.
; Arguments:  Arg1: XWORD register with the number [0..99]. xdi -> Destination.
; Return:     xdi -> behind the digits. xcx and xdx are changed.

Write2Digits macro Number:req
if TARGET_BITNESS eq 64
  %lea rdx, TwoDecDigitTable&TARGET_STR_AFFIX
  $LoadPair [rdx + sizeof(DCHR)*Number]
else
  %$LoadPair TwoDecDigitTable&TARGET_STR_AFFIX[sizeof(DCHR)*Number]
endif
  mov [xdi], $PairReg
  add xdi, sizeof(DCHR)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      WriteSeparator
; Purpose:    Write a character if it is not zero.
; Arguments:  Arg1: DWORD register with the character. xdi -> Destination.
; Return:     xdi -> next character.

WriteSeparator macro Char:req
  local Skip
  test Char, Char
  jz Skip
  mov [xdi], $SubReg(Char, sizeof(CHR))
  add xdi, sizeof(CHR)
Skip:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      GetSeparator
; Purpose:    Get a separator character from the format flags.
; Arguments:  Arg1: Format flags.
;             Arg2: Position of the BYTE.
;             Arg3: Type of the information if the locale separator is requested.
; Return:     eax = Character or zero.

GetSeparator macro Format:req, ByteOffset:req, LocaleInfo:req
  movzx eax, BYTE ptr Format[ByteOffset]
  .if eax == 1                                          ;Locale
    m2z cLocaleBuffer[0]
    invoke GetLocaleInfoEx, LOCALE_NAME_USER_DEFAULT, LocaleInfo, addr cLocaleBuffer, \
                            lengthof(cLocaleBuffer)
    movzx eax, cLocaleBuffer[0]
  .endif
endm
