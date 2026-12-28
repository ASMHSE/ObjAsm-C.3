; ==================================================================================================
; Title:      BStrCNew_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCNew
; Purpose:    Allocate a new copy of the source BSTR with length limitation.
;             If the pointer to the source string is NULL, BStrCNew returns NULL and doesn't
;             allocate any space. Otherwise, StrCNew makes a duplicate of the source string.
;             The maximal size of the new string is limited to the second parameter.
; Arguments:  Arg1: -> Source BSTR.
;             Arg2: Maximal character count.
; Return:     xax -> New BSTR copy or NULL.

.code
align ALIGN_CODE
BStrCNew proc uses xbx xdi pBStr:POINTER, dMaxChars:DWORD
  ?mov ecx, pBStr
  .if xcx == NULL
    xor eax, eax
  .else
    ?mov edx, dMaxChars
    mov xdi, xcx                                        ;xdi = pBStr
    mov ebx, DWORD ptr [xcx - sizeof(DWORD)]
    shr ebx, 1                                          ;ebx = source length in characters
    cmp ebx, edx                                        ;edx = dMaxChars
    cmova ebx, edx
    invoke BStrAlloc, ebx
    .if xax != NULL
      add ebx, ebx                                      ;ebx = size in BYTEs
      mov DWORD ptr [xax - sizeof(DWORD)], ebx
      mov CHRW ptr [xax + xbx], 0                       ;Set ZTC
      mov xdx, xdi
      mov xdi, xax
      invoke MemClone, xdi, xdx, ebx                    ;Copy string with limit
      mov xax, xdi
    .endif
  .endif
  ret
BStrCNew endp
