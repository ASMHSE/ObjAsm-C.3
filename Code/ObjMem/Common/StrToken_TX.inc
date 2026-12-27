; ==================================================================================================
; Title:      StrToken_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - The other procedures are called in the same variant. If there is no AVX2 variant,
;                 AVX.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrSpan textequ @CatStr(<StrSpan>, %$ChrSuffix, %SIMD_SUFFIX)
$StrCSpan textequ @CatStr(<StrCSpan>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTokenA_SCL / _SSE2 / _AVX2, StrTokenW_SCL / _SSE2 / _AVX2
; Purpose:    Get the next token of a string. Consecutive separators count as one, so a token is
;             never empty.
; Arguments:  Arg1: -> String on the first call, NULL on the following ones. The string is modified:
;                   the separator behind each token is replaced by a ZTC.
;             Arg2: -> Separator characters (string). They can be different on each call.
;             Arg3: -> POINTER variable that holds the current position.
; Return:     xax -> Token or NULL if there are no more tokens.
; Notes:      The position is held by the caller, so several strings can be processed at the same
;             time.


.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, pSeparators:POINTER, ppContext:POINTER
if TARGET_BITNESS eq 32
  mov ebx, pString
  mov ecx, ppContext
else
  mov rbx, rcx
  mov pSeparators, rdx
  mov ppContext, r8
  mov rcx, r8
endif
  test xbx, xbx
  jnz @F
  mov xbx, [xcx]                                        ;Continue with the current position
  test xbx, xbx
  jz @@None
@@:
  invoke $StrSpan, xbx, pSeparators
  lea xbx, [xbx + sizeof(CHR)*xax]                      ;xbx -> token
  cmp CHR ptr [xbx], 0
  jne @F
  mov xcx, ppContext
  mov [xcx], xbx                                        ;Stay at the end of the string
@@None:
  xor eax, eax
  ret
@@:
  invoke $StrCSpan, xbx, pSeparators
  lea xax, [xbx + sizeof(CHR)*xax]                      ;xax -> behind the token
  cmp CHR ptr [xax], 0
  je @F
  mov CHR ptr [xax], 0
  add xax, sizeof(CHR)
@@:
  mov xcx, ppContext
  mov [xcx], xax
  mov xax, xbx
  ret
ProcName endp
