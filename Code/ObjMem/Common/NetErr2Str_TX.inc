; ==================================================================================================
; Title:      NetErr2Str_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  NetErr2StrA / NetErr2StrW
; Purpose:    Translate a network error code to a string.
; Arguments:  Arg1: Error code.
;             Arg2: -> character buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
; Return:     eax = Number of characters stored in the output buffer, excluding the ZTC.

.code
align ALIGN_CODE
ProcName proc uses xbx dError:DWORD, pBuffer:POINTER, dMaxChars:DWORD
  ?mov edx, pBuffer
  m2z CHR ptr [xdx]
  invoke LoadLibraryEx, $OfsCStr("NetMsg.dll"), 0, LOAD_LIBRARY_AS_DATAFILE
  .if xax != 0
    mov xbx, xax                                        ;xbx = module HANDLE
    invoke FormatMessage, FORMAT_MESSAGE_FROM_HMODULE or FORMAT_MESSAGE_FROM_SYSTEM, \
                          xbx, dError, 0, pBuffer, dMaxChars, 0
    xchg xax, xbx                                       ;ebx = number of characters
    invoke FreeLibrary, xax
    mov eax, ebx
  .endif
  ret
ProcName endp
