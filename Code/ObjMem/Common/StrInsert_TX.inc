; ==================================================================================================
; Title:      StrInsert_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - The other procedures are called in the same variant. If there is no AVX2 variant,
;                 AVX.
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
$MemShift textequ @CatStr(<MemShift>, %$LowSuffix)
$MemClone textequ @CatStr(<MemClone>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrInsertA_SCL / _SSE2 / _AVX2, StrInsertW_SCL / _SSE2 / _AVX2
; Purpose:    Insert a string into another string.
; Arguments:  Arg1: -> Destination string. The buffer must have enough room for both strings.
;             Arg2: -> String to insert. It must not overlap the destination buffer.
;             Arg3: Zero based character index. If it is beyond the end, the string is appended.
; Return:     eax = New string length in characters.


.code
align ALIGN_CODE
ProcName proc uses xbx xsi xdi pString:POINTER, pInsertStr:POINTER, dStartChar:DWORD
if TARGET_BITNESS eq 64
  mov pString, rcx
  mov pInsertStr, rdx
  mov dStartChar, r8d
endif
  invoke $StrLength, pString
  mov ebx, eax                                          ;ebx = string length
  invoke $StrLength, pInsertStr
  mov esi, eax                                          ;esi = number of characters to insert
  mov edi, dStartChar
  cmp edi, ebx
  cmova edi, ebx                                        ;edi = insert position
  mov xax, pString
  lea xdx, [xax + sizeof(CHR)*xdi]                      ;xdx -> insert position
  mov pString, xdx
  lea xax, [xdx + sizeof(CHR)*xsi]
  neg edi
  add edi, ebx
  lea edi, [sizeof(CHR)*edi + sizeof(CHR)]              ;Tail including the ZTC
  invoke $MemShift, xax, xdx, edi
  lea eax, [sizeof(CHR)*esi]
  invoke $MemClone, pString, pInsertStr, eax
  lea eax, [ebx + esi]
  ret
ProcName endp
