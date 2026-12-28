; ==================================================================================================
; Title:      BStrNew_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrNew
; Purpose:    Allocate an new copy of the source BSTR.
;             If the pointer to the source string is NULL, BStrNew returns NULL and doesn't
;             allocate any heap space. Otherwise, BStrNew makes a duplicate of the source string
;             (an empty source BSTR results in a new empty BSTR).
;             The allocated space is Length(String) + 1 character.
; Arguments:  Arg1: -> Source BSTR.
; Return:     xax -> New BSTR copy or NULL.

.code
align ALIGN_CODE
BStrNew proc uses xdi pBStr:POINTER
  ?mov ecx, pBStr
  .if xcx == NULL
    xor eax, eax
  .else
    mov xdi, xcx
    mov ecx, DWORD ptr [xcx - sizeof(DWORD)]
    shr ecx, 1                                          ;ecx = length in characters
    invoke BStrAlloc, ecx
    .if xax != NULL
      mov xdx, xdi
      mov xdi, xax
      invoke BStrCopy, xax, xdx
      mov xax, xdi
    .endif
  .endif
  ret
BStrNew endp
