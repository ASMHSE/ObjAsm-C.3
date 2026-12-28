; ==================================================================================================
; Title:      TwoDecDigitTableW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

% include &ObjMemPath&Common\TwoDecDigitTableW_X.inc

end
