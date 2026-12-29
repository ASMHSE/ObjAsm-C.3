; ==================================================================================================
; Title:      StrSubst_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - The other procedures are called in the same variant. If there is no AVX2 variant,
;                 AVX.
;               - The source string is read only once. Call it with pBuffer = NULL to get the needed
;                 buffer size.
;             Version C.1.1, December 2026
;               - AVX2: calls the new AVX2 variant of StrLength.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, %SIMD_SUFFIX)
$StrPos textequ @CatStr(<StrPos>, %$ChrSuffix, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSubstA_SCL / _SSE2 / _AVX2, StrSubstW_SCL / _SSE2 / _AVX2
; Purpose:    Copy a string and replace all occurrences of a string by another string. The search is
;             case sensitive and runs from left to right. Replaced text is not searched again.
; Arguments:  Arg1: -> Destination buffer or NULL to calculate only the length. It must have enough
;                   room for the result including the ZTC and must not overlap the other strings.
;             Arg2: -> Source string.
;             Arg3: -> Searched string. If it is empty, nothing is replaced.
;             Arg4: -> Replacing string. It can be empty.
; Return:     eax = Length of the result in characters, not including the ZTC.


.code
align ALIGN_CODE
ProcName proc uses xbx xsi xdi pBuffer:POINTER, pSrcString:POINTER, pSearchStr:POINTER, \
                               pReplaceStr:POINTER
  local dSearchSize:DWORD, dReplaceSize:DWORD, xSize:XWORD

if TARGET_BITNESS eq 64
  mov pBuffer, rcx
  mov pSrcString, rdx
  mov pSearchStr, r8
  mov pReplaceStr, r9
endif
  invoke $StrLength, pSearchStr
  lea eax, [sizeof(CHR)*eax]
  mov dSearchSize, eax                                  ;Sizes in BYTEs
  invoke $StrLength, pReplaceStr
  lea eax, [sizeof(CHR)*eax]
  mov dReplaceSize, eax
  mov xsi, pSrcString                                   ;xsi -> rest of the source string
  mov xdi, pBuffer                                      ;xdi -> destination or NULL
  mov xSize, 0

@@Next:
  invoke $StrPos, xsi, pSearchStr
  test xax, xax
  jz @@Rest
  mov xbx, xax                                          ;xbx -> occurrence
  sub xax, xsi
  add xSize, xax                                        ;Characters in front of it
  test xdi, xdi
  jz @@Skip
  mov xcx, xdi
  add xdi, xax
  invoke $MemClone, xcx, xsi, eax
  mov xcx, xdi
  mov eax, dReplaceSize
  add xdi, xax
  invoke $MemClone, xcx, pReplaceStr, eax
@@Skip:
  mov eax, dReplaceSize
  add xSize, xax
  mov eax, dSearchSize
  lea xsi, [xbx + xax]                                  ;Continue behind this occurrence
  jmp @@Next

@@Rest:
  invoke $StrLength, xsi
  lea xax, [sizeof(CHR)*xax]
  add xSize, xax
  test xdi, xdi
  jz @@Exit
  add eax, sizeof(CHR)                                  ;Including the ZTC
  invoke $MemClone, xdi, xsi, eax
@@Exit:
  mov xax, xSize
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1                                            ;BYTEs => characters
endif
  ret
ProcName endp
