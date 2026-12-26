; ==================================================================================================
; Title:      ErrorMessageBox_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Common code for 32/64 bit and ANSI/WIDE.
;               - The text is composed in a heap block instead of a dynamic stack area.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  ErrorMessageBox
; Purpose:    Show a messagebox containing an user string and the system error string.
; Arguments:  Arg1: Messagebox parent window HANDLE.
;             Arg2: -> User string.
;             Arg3: Locale ID.
;             Arg4: API error code.
; Return:     Nothing.

ERROR_MSGBOX_STYLE equ MB_ICONERROR or MB_OK or MB_APPLMODAL or MB_TOPMOST or MB_SETFOREGROUND

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi hWnd:HWND, pUserMsg:POINTER, wLangID:WORD, dErrorCode:DWORD
  local pErrorMsg:POINTER

  xor ebx, ebx                                          ;xbx -> Composed text, NULL = none
  invoke FormatMessage, FORMAT_MESSAGE_ALLOCATE_BUFFER or FORMAT_MESSAGE_FROM_SYSTEM or \
                        FORMAT_MESSAGE_IGNORE_INSERTS, \
                        NULL, dErrorCode, 0, addr pErrorMsg, 0, NULL
  .if eax != 0
    mov esi, eax                                        ;esi = length(ErrorMessage)
    invoke StrLength, pUserMsg
    mov edi, eax                                        ;edi = length(UserMessage)
    lea eax, [edi + esi + 3]                            ;CR + LF + ZTC
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      add edi, edi                                      ;Characters => BYTEs
      add eax, eax
    endif
    invoke LocalAlloc, LMEM_FIXED, xax
    .if xax != NULL
      mov xbx, xax
      invoke MemClone, xbx, pUserMsg, edi
      add xdi, xbx                                      ;xdi -> End of the user message
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        mov DCHR ptr [xdi], 000A000Dh                   ;CR + LF
      else
        mov DCHR ptr [xdi], 0A0Dh                       ;CR + LF
      endif
      add xdi, sizeof(DCHR)
      invoke StrCopy, xdi, pErrorMsg
    .endif
    invoke LocalFree, pErrorMsg
  .endif

  .if xbx != NULL
    invoke MessageBoxEx, hWnd, xbx, offset szError, ERROR_MSGBOX_STYLE, wLangID
    invoke LocalFree, xbx
  .else
    invoke MessageBox, hWnd, pUserMsg, offset szError, ERROR_MSGBOX_STYLE
  .endif
  ret
ProcName endp
