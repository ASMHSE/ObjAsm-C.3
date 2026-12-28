; ==================================================================================================
; Title:      DllErr2Str_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  DllErr2StrA / DllErr2StrW
; Purpose:    Translate an error code to a string stored in a DLL.
; Arguments:  Arg1: Error code.
;             Arg2: -> Preallocated character buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
;             Arg4: -> DLL name.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc uses xbx dError:DWORD, pBuffer:POINTER, dMaxChars:DWORD, pDllName:POINTER
  ?mov edx, pBuffer
  m2z CHR ptr [xdx]
  invoke LoadLibraryEx, pDllName, 0, LOAD_LIBRARY_AS_DATAFILE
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
