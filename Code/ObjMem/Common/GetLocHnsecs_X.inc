; ==================================================================================================
; Title:      GetLocHnsecs_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetLocHnsecs
; Purpose:    Return the current local date and time in hnsecs, in the FILETIME format.
; Arguments:  Arg1: -> DTL_HNSECS.
; Return:     Nothing.

.code
align ALIGN_CODE
GetLocHnsecs proc pDest:PDTL_HNSECS
  local UtcTime:FILETIME

  invoke GetSystemTimeAsFileTime, addr UtcTime
  invoke FileTimeToLocalFileTime, addr UtcTime, pDest
  ret
GetLocHnsecs endp
