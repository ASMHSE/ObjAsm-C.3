; ==================================================================================================
; Title:      Err2Str_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  Err2StrA / Err2StrW
; Purpose:    Translate a system error code to a string.
; Arguments:  Arg1: Error code.
;             Arg2: -> String buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc dError:DWORD, pBuffer:POINTER, dMaxChars:DWORD
  ?mov edx, pBuffer
  .if xdx != NULL
    m2z CHR ptr [xdx]
    invoke FormatMessage, FORMAT_MESSAGE_FROM_SYSTEM, 0, dError, 0, pBuffer, dMaxChars, 0
  .endif
  ret
ProcName endp
