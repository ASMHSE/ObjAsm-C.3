; ==================================================================================================
; Title:      StrLeft_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2). The called procedures use the same instruction
;                 set or, if they have no AVX2 variant, AVX.
; ==================================================================================================


ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrCLength textequ @CatStr(<StrCLength>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$MemShift textequ @CatStr(<MemShift>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLeftA / StrLeftW
; Purpose:    Extract the left n characters of the source string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string.
; Return:     eax = Number of copied characters, not including the ZTC.

.code
align ALIGN_CODE
ProcName proc uses xbx pBuffer:POINTER, pSrcString:POINTER, dCharCount:DWORD
  invoke $StrCLength, pSrcString, dCharCount
  mov ebx, eax                                          ;ebx = number of characters
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  add eax, eax                                          ;Convert to BYTEs
endif
  invoke $MemShift, pBuffer, pSrcString, eax
  mov eax, ebx                                          ;Return the number of copied characters
  mov xdx, pBuffer
  m2z CHR ptr [xdx + sizeof(CHR)*xax]                   ;Set ZTC
  ret
ProcName endp
