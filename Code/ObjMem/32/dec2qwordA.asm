; ==================================================================================================
; Title:      dec2qwordA.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <dec2qwordA>

; --------------------------------------------------------------------------------------------------
; Procedure:  dec2qwordA
; Purpose:    Convert a decimal ANSI string to a QWORD.
; Arguments:  Arg1: -> Source ANSI string. Possible leading characters are " ", tab, "+" and "-",
;                   followed by a sequence of chars between "0".."9" and finalized by a ZTC.
;                   Other characters terminate the conversion returning zero, like numbers that
;                   do not fit in a QWORD.
; Return:     edx::eax = Converted QWORD.
;             ecx = Conversion result. Zero if succeeded, otherwise failed.

% include &ObjMemPath&Common\dec2qword_T32.inc

end
