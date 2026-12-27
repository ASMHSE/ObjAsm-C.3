; ==================================================================================================
; Title:      GetLogProcCount.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\GetLogProcCount_X.inc.
; Links:      - http://software.intel.com/en-us/articles/multi-core-detect
;             - http://cache-www.intel.com/cd/00/00/27/66/276613_276613.pdf
;             - http://cache-www.intel.com/cd/00/00/27/66/276611_276611.txt
;             - http://www.koders.com/cpp/fid3BC912972A64FC64C38645FD079927D1081454F9.aspx
;             - http://software.intel.com/en-us/articles/multi-core-detect
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  GetLogProcCount
; Purpose:    Return the number of logical CPUs on the current system.
; Arguments:  Arg1: -> DWORD array that receives the affinity mask of each available logical
;                   processor or NULL.
; Return:     eax = Number of logical processors.

% include &ObjMemPath&Common\GetLogProcCount_X.inc

end
