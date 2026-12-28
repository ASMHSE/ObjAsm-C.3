; ==================================================================================================
; Title:      WaitForProcess.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Based on Donkey's code (http://donkey.visualassembler.com/).
;             Version C.1.1, December 2026
;               - Code moved to Common\WaitForProcess_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  WaitForProcess
; Purpose:    Synchronisation procedure that waits until a process has finished.
; Arguments:  Arg1: Process ID.
;             Arg2: Timeout value in ms.
; Return:     eax = Wait result (WAIT_ABANDONED, WAIT_OBJECT_0 or WAIT_TIMEOUT) or -1 if failed.

% include &ObjMemPath&Common\WaitForProcess_X.inc

end
