; ==================================================================================================
; Title:      StrMid_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrMidA / StrMidW
; Purpose:    Extract a substring from an source string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg3: Character count.
; Return:     eax = Number of copied characters.

.code
align ALIGN_CODE
ProcName proc uses xbx pBuffer:POINTER, pSrcString:POINTER, dStartChar:DWORD, dCharCount:DWORD
  invoke StrLength, pSrcString
  mov ecx, dStartChar
  .if eax <= ecx
    xor ebx, ebx                                        ;Source too small => empty string
  .else
    mov ebx, eax
    sub ebx, ecx                                        ;ebx = available characters
    .if ebx > dCharCount
      mov ebx, dCharCount                               ;Clip to the requested count
    .endif
    mov xdx, pSrcString
    lea xdx, [xdx + sizeof(CHR)*xcx]                    ;xdx -> first character to copy
    mov eax, ebx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add eax, eax                                        ;Convert to BYTEs
endif
    invoke MemShift, pBuffer, xdx, eax
  .endif
  mov eax, ebx                                          ;Return the number of copied characters
  mov xdx, pBuffer
  m2z CHR ptr [xdx + sizeof(CHR)*xax]                   ;Set ZTC
  ret
ProcName endp
