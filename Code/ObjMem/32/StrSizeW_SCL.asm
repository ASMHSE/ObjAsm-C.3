; ==================================================================================================
; Title:      StrSizeW_SCL.asm
; Author:     G. Friedrich
; Version:    C.2.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.2.0, May 2026
;               - ~30% faster than C.1.0 on typical workloads.
;             Version C.2.1, December 2026
;               - Strings on odd addresses return the correct size.
;             Version C.2.2, December 2026
;               - Faster code in Common\StrEnd_SCL_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrSizeW_SCL>
$Result textequ <RESULT_SIZE>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSizeW_SCL (scalar)
; Purpose:    Determine the size of a WIDE string including the zero terminating character (ZTC).
; Arguments:  Arg1: -> Wide string.
; Return:     eax = String size in BYTEs including the zero terminating character.

% include &ObjMemPath&Common\StrEnd_SCL_TX.inc

end
