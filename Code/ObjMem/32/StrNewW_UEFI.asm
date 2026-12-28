; ==================================================================================================
; Title:      StrNewW_UEFI.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemUefi.cop

ProcName textequ <StrNewW_UEFI>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrNewW_UEFI
; Purpose:    Allocate a new copy of the source string.
;             If the pointer to the source string is NULL, StrNew returns NULL and doesn't allocate
;             any memory space. Otherwise, StrNew makes a duplicate of the source string.
;             The allocated memory space is Length(String) + ZTC.
; Arguments:  Arg1: -> Source WIDE string.
; Return:     eax -> New string copy.

% include &ObjMemPath&Common\StrNew_TXP.inc

end
