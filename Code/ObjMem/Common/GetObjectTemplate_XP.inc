; ==================================================================================================
; Title:      GetObjectTemplate_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017.
;               - Initial release.
;               - Bitness and platform independent code.
;             Version C.1.1, December 2026
;               - Found objects are saved in a small cache.
; ==================================================================================================


% include &ObjMemPath&Common\ObjectCache_XP.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  GetObjectTemplate
; Purpose:    Get the template address of an object type ID.
; Arguments:  Arg1: Object type ID.
; Return:     xax -> Object template or NULL if not found.
;             ecx = Object template size or zero if not found.

OPTION PROC:NONE

.code
align ALIGN_CODE
GetObjectTemplate proc dObjectID:DWORD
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
  mov ecx, [xdx + sizeof(POINTER)]                      ;ecx = sizeof(TPL)
  lea xax, [xdx + sizeof(POINTER) + sizeof(XWORD)]      ;xax -> object template
  ret @ArgSize

@@NotFound:
  xor eax, eax
  xor ecx, ecx
  ret @ArgSize
GetObjectTemplate endp

OPTION PROC:DEFAULT
