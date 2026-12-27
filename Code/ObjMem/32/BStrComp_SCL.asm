; ==================================================================================================
; Title:      BStrComp_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrComp_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrComp_SCL
; Purpose:    Compare 2 BSTRs.
; Arguments:  Arg1: First BSTR.
;             Arg2: Second BSTR.
; Return:     eax = 0 if both BSTRs are identical, otherwise non zero.

% include &ObjMemPath&Common\BStrComp_TX.inc

end
