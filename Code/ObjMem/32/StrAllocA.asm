; ==================================================================================================
; Title:      StrAllocA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Uses Common\StrAlloc_TX.inc like the 64 bit version.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrAllocA>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrAllocA
; Purpose:    Allocate space for a string with n characters.
; Arguments:  Arg1: Character count without the ZTC.
; Return:     eax -> New allocated string or NULL if failed.

% include &ObjMemPath&Common\StrAlloc_TX.inc

end
