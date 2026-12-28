; ==================================================================================================
; Title:      BStrCScan_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCScan
; Purpose:    Scan from the beginning of a BSTR for a character with length limitation.
; Arguments:  Arg1: -> Source WIDE string.
;             Arg2: Maximal character count.
;             Arg3: WIDE character to search for.
; Return:     xax -> Character address or NULL if not found.

.code
align ALIGN_CODE
BStrCScan proc uses xdi pBStr:POINTER, dMaxChars:DWORD, wChar:CHRW
  ?mov ecx, pBStr
  ?mov edx, dMaxChars
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  shr eax, 1                                            ;eax = length in characters
  cmp eax, edx                                          ;edx = dMaxChars
  cmova eax, edx                                        ;eax = min(length, dMaxChars)
  .if eax != 0                                          ;Nothing to scan => return NULL
    mov xdi, xcx                                        ;xdi = pBStr
    mov ecx, eax                                        ;ecx = scan count
    ?mov ax, wChar
    ??mov eax, r8d
    repne scasw
    mov eax, NULL                                       ;Don't change flags!
    jne @F
    lea xax, [xdi - sizeof(CHRW)]
  .endif
@@:
  ret
BStrCScan endp
