; ==================================================================================================
; Title:      GetAncestorID_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017.
;               - Initial release.
;               - Bitness and platform independent version.
;             Version C.1.1, December 2026
;               - Found objects are saved in a small cache.
; ==================================================================================================


% include &ObjMemPath&Common\ObjectCache_XP.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  GetAncestorID
; Purpose:    Retrieve the ancestor type ID of an object type ID.
; Arguments:  Arg1: -> Object class ID.
; Return:     eax = Ancestor type ID or zero if not found.

OPTION PROC:NONE

.code
align ALIGN_CODE
GetAncestorID proc dObjectID:DWORD
if TARGET_BITNESS eq 32
  mov eax, [esp + 4]
  @ArgSize equ 4
else
  mov eax, ecx
  @ArgSize equ 0
endif
  test eax, eax
  jz @@NotFound
  FindObject @@NotFound
  mov eax, [xcx - sizeof(DWORD)]                        ;Return ancestor ID
  ret @ArgSize

@@NotFound:
  xor eax, eax
  ret @ArgSize
GetAncestorID endp

OPTION PROC:DEFAULT
