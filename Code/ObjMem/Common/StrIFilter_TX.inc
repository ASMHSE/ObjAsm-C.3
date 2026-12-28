; ==================================================================================================
; Title:      StrIFilter_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


if TARGET_BITNESS eq 32
  $pStr    textequ <edi>
  $pFlt    textequ <esi>
  $pStrBak textequ <ecx>
  $pFltBak textequ <edx>
else
  $pStr    textequ <rcx>
  $pFlt    textequ <rdx>
  $pStrBak textequ <r8>
  $pFltBak textequ <r9>
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrS textequ <ax>                                    ;String character
  if TARGET_BITNESS eq 32
    $ChrF textequ <bx>                                  ;Filter character
    $Regs textequ <uses ebx edi esi>
  else
    $ChrF textequ <r10w>
    $Regs textequ <>
  endif
else
  $ChrS textequ <al>
  $ChrF textequ <ah>
  if TARGET_BITNESS eq 32
    $Regs textequ <uses edi esi>
  else
    $Regs textequ <>
  endif
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIFilterA / StrIFilterW
; Purpose:    Perform a case insensitive string match test using wildcards (* and ?).
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Filter string.
; Return:     eax = TRUE if strings match, otherwise FALSE.

.code
align ALIGN_CODE
%ProcName proc $Regs pString:POINTER, pFilter:POINTER
  ?mov $pStr, pString
  ?mov $pFlt, pFilter
  .while TRUE
    mov $ChrF, [$pFlt]
    .break .if $ChrF == "*"
    mov $ChrS, [$pStr]
    .break .if $ChrS == 0
    .if $ChrF != "?"
      .if $ChrF != $ChrS
        .if ($ChrF >= "A" && $ChrF <= "Z") || ($ChrF >= "a" && $ChrF <= "z")
          xor $ChrF, 20h
        .endif
        .if $ChrF != $ChrS
          xor eax, eax
          ret
        .endif
      .endif
    .endif
    add $pStr, sizeof(CHR)
    add $pFlt, sizeof(CHR)
  .endw

  .while TRUE
    mov $ChrS, [$pStr]
    .break .if $ChrS == 0
    mov $ChrF, [$pFlt]
    .if $ChrF == "*"
      add $pFlt, sizeof(CHR)
      mov $ChrF, [$pFlt]
      .if $ChrF == 0
        xor eax, eax
        inc eax
        ret
      .endif
      mov $pStrBak, $pStr
      mov $pFltBak, $pFlt
      add $pStrBak, sizeof(CHR)
    .elseif $ChrF == "?"
      add $pStr, sizeof(CHR)
      add $pFlt, sizeof(CHR)
    .else
      .if $ChrF != $ChrS
        .if ($ChrF >= "A" && $ChrF <= "Z") || ($ChrF >= "a" && $ChrF <= "z")
          xor $ChrF, 20h
        .endif
        .if $ChrF != $ChrS
          mov $pStr, $pStrBak
          mov $pFlt, $pFltBak
          add $pStrBak, sizeof(CHR)
          .continue
        .endif
      .endif
      add $pStr, sizeof(CHR)
      add $pFlt, sizeof(CHR)
    .endif
  .endw

  .while CHR ptr [$pFlt] == "*"
    add $pFlt, sizeof(CHR)
  .endw

  xor eax, eax
  .if CHR ptr [$pFlt] == 0
    inc eax
  .endif

  ret
ProcName endp
