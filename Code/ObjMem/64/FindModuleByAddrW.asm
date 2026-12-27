; ==================================================================================================
; Title:      FindModuleByAddrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Code from E. Hansen.
;             Version C.1.1, December 2026
;               - Code moved to Common\FindModuleByAddr_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <FindModuleByAddrW>

; --------------------------------------------------------------------------------------------------
; Procedure:  FindModuleByAddrW
; Purpose:    Find the module name from an address on a WinNT system.
; Arguments:  Arg1: Address.
;             Arg2: -> WIDE module name buffer.
; Return:     eax = Number of characters copied into the buffer.

% include &ObjMemPath&Common\FindModuleByAddr_TX.inc

end
