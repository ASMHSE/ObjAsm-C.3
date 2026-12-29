; ==================================================================================================
; Title:      ADE_Messages.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - language dependent message boxes.
; Notes:      - The texts are in the language string tables of ADE.rc, at
;               IDMSG_BASE + 1000 * language index + MSG_xxx (EN 10000, DE 11000, ..., ZH 15000).
;               A text missing in a language falls back to English.
;             - Text, template and caption arguments are either pointers or MSG_xxx IDs (< 10000h),
;               like MAKEINTRESOURCE.
;             - A NULL caption is chosen from the icon: Warning, Error, Question or Information.
;             - Templates use the placeholders %1, %2 and %3, so each language can place them freely.
; ==================================================================================================


IDMSG_BASE          equ   10000                         ;Must match IDMSG_ENGLISH in ADE.rc
APP_MSG_CHARS       equ   1024                          ;Stack buffers stay below one page
.erre LANGUAGE_STEP eq 200, <AppStrLoad: dLangID * 5 must give a step of 1000>

;Message IDs (+ IDMSG_BASE + 1000 * language index)
MSG_CAP_WARNING          equ   1
MSG_CAP_ERROR            equ   2
MSG_CAP_QUESTION         equ   3
MSG_CAP_INFO             equ   4
MSG_BTN_YES              equ   5
MSG_BTN_NO               equ   6
MSG_BTN_CANCEL           equ   7
MSG_SAVE_BEFORE_ADD      equ   10
MSG_FILE_IN_PROJECT      equ   11
MSG_CONF_NOT_FOUND       equ   12
MSG_CONF_OUTDATED        equ   13
MSG_FILE_OPEN_FAIL       equ   14
MSG_FILE_TYPE_UNKNOWN    equ   15
MSG_FILE_CHANGED_DIRTY   equ   16
MSG_FILE_CHANGED         equ   17
MSG_FILE_RELOAD_FAIL     equ   18
MSG_PROJ_IN_SLN          equ   19
MSG_SLN_WRITE_FAIL       equ   20
MSG_WSP_WRITE_FAIL       equ   21
MSG_PROJ_WRITE_SOME      equ   22
MSG_SLN_NOT_SAVED        equ   23
MSG_EDITOR_CREATE        equ   24
MSG_BOM_UTF8             equ   25
MSG_BOM_UTF16            equ   26
MSG_NOT_UTF16            equ   27
MSG_SAVE_NEW             equ   28
MSG_SAVE_CHANGES         equ   29
MSG_UNKNOWN_FORMAT       equ   30
MSG_SAVE_FAIL            equ   31
MSG_LINE_OOM             equ   32
MSG_NO_MORE_FOUND        equ   33
MSG_NO_MORE_REPLACED     equ   34
MSG_N_REPLACED           equ   35
MSG_NOTHING_SELECTED     equ   36
MSG_MRU_NOT_FOUND        equ   37
MSG_ITEM_IN_GROUP_PROJ   equ   39
MSG_ITEM_IN_GROUP_SLN    equ   40
MSG_ITEM_IN_PROJ         equ   41
MSG_ITEM_IN_SLN          equ   42
MSG_NO_BUILD_CMD         equ   43
MSG_DELETE_GROUP         equ   44
MSG_PROJ_FILE_IN_SLN     equ   45
MSG_PROJ_WRITE_FAIL      equ   46
MSG_SLN_FILE_WRITE_FAIL  equ   47
MSG_PROJ_UNSAVED         equ   48
MSG_WSP_LOAD_FAIL        equ   49
MSG_KEY_ASSIGNED         equ   50
MSG_KEY_ASSIGNED_OTHER   equ   51
MSG_KEY_USED_CMD         equ   52
MSG_KEY_USED_ITEM        equ   53
MSG_SCRIPT_LOAD_FAIL     equ   54
MSG_WSP_LOADING          equ   55
MSG_REGEX_ERROR          equ   56
MSG_DUPLICATE_ITEM       equ   57
MSG_PLEASE_WAIT          equ   58
MSG_NO_PROJ_FILE         equ   60
MSG_DEFAULTS             equ   61
MSG_NO_SLN_FILE          equ   62
MSG_NOTHING_LOADED       equ   63
MSG_INVALID_SLN          equ   64
MSG_NOT_ADE_SLN          equ   65
MSG_OLD_PROJ             equ   66
MSG_DEFAULTS_REQ         equ   67
MSG_INVALID_PROJ         equ   68
MSG_NOT_ADE_PROJ         equ   69
MSG_FIND_ABORTED         equ   70
MSG_REPL_ABORTED         equ   71
MSG_CT_SCANNING          equ   72
MSG_Q_FILE               equ   73                        ;Questions of an operation (QOP_xxx):
MSG_Q_FILE_NEW           equ   74                        ;  %1 = file or project count,
MSG_Q_SLN                equ   75                        ;  %2 = "before ..." phrase,
MSG_Q_WSP                equ   76                        ;  %3 = "Cancel stops ..." phrase
MSG_OP_FIRST             equ   77                        ;2 phrases per QOP_xxx (77..90)
MSG_NAME_SLN             equ   91                        ;Empty name in the tree
MSG_NAME_PRJ             equ   92
MSG_NAME_GRP             equ   93
MSG_NAME_ITEM            equ   94
MSG_CONF_REPLACE_FAIL    equ   95                        ;ADE.ini could not be replaced
MSG_FA_UC_ASK            equ   96                        ;File associations (ADE_FileAssoc.inc),
MSG_FA_UC_FAIL           equ   97                        ;  English only (fallback)
MSG_FA_ELEVATE_FAIL      equ   98
MSG_FA_EXT_INVALID       equ   99
MSG_FA_EXT_PRESENT       equ   100
MSG_FA_RUN_WARN          equ   101
MSG_DIR_SEL_TITLE        equ   102                       ;Folder picker of the item properties dialog
MSG_DIR_SEL_LABEL        equ   103
MSG_DIR_SEL_OK           equ   104
;File dialogs (AppFileDlgTexts)
MSG_FD_CANCEL            equ   105
MSG_FD_OPEN              equ   106
MSG_FD_SAVE              equ   107
MSG_FD_ADD               equ   108
MSG_FD_SEL_FILE          equ   109
MSG_FD_SEL_FILES         equ   110
MSG_FD_OPEN_FILE         equ   111
MSG_FD_ADD_FILES         equ   112
MSG_FD_SAVE_FILE_AS      equ   113
MSG_FD_OPEN_SLN          equ   114
MSG_FD_ADD_PRJ           equ   115
MSG_FD_SAVE_PRJ_AS       equ   116
MSG_FD_EXPORT_PRJ        equ   117
MSG_FD_SAVE_SLN_AS       equ   118
MSG_FD_SAVE_NEW_PRJ      equ   119
MSG_FD_SAVE_WSP_AS       equ   120
MSG_FD_LOAD_WSP          equ   121
MSG_TOUCH_CLEAROUT       equ   122                      ;Two-finger tap in the output pane

;Operation that may ask questions (dQOp). The questions name it and Cancel stops it.
QOP_NONE                 equ   -1                        ;No operation: the old questions
QOP_SWITCH               equ   0                         ;Switch the workspace
QOP_CLOSEWSP             equ   1                         ;Close the workspace
QOP_OPENSLN              equ   2                         ;Open another solution
QOP_NEWSLN               equ   3                         ;Create a new solution
QOP_CLOSESLN             equ   4                         ;Close the solution
QOP_EXIT                 equ   5                         ;Exit ADE
QOP_GENERIC              equ   6                         ;Any other operation

.const
;AppMsgBoxTV text: %1 = title, %2 = detail
CStr szAppTVWarning, "%1", 13, 10, 13, 10, "%2"
.code

.data
dQOp                SDWORD    QOP_NONE                  ;Running operation (QOP_xxx)
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AppStrLoad
; Purpose:    Load a message string (MSG_xxx) in the current language.
; Arguments:  Arg1: MSG_xxx ID.
;             Arg2: -> Buffer.
;             Arg3: Buffer size in characters.
; Return:     Nothing. The buffer is empty if the string does not exist.

AppStrLoad proc dMsgID:DWORD, pBuffer:PSTRING, dChars:DWORD
  local dResID:DWORD

  mov eax, $ObjTmpl(Application).dLangID
  lea eax, [eax + 4*eax]                                ;Language step 200 => 1000
  add eax, IDMSG_BASE
  add eax, dMsgID
  mov dResID, eax
  invoke LoadString, hInstance, dResID, pBuffer, dChars
  .if eax == 0
    mov eax, dMsgID
    add eax, IDMSG_BASE                                 ;English fallback
    mov dResID, eax
    invoke LoadString, hInstance, dResID, pBuffer, dChars
    .if eax == 0
      mov xcx, pBuffer
      mov CHR ptr [xcx], 0
    .endif
  .endif
  ret
AppStrLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppFileDlgTexts
; Purpose:    Set the texts of a common item dialog (IFileOpenDialog / IFileSaveDialog) in the ADE
;             language: title, OK button, file name label and the Cancel button (MSG_FD_CANCEL).
; Arguments:  Arg1: -> IFileDialog (any file dialog interface).
;             Arg2: Title: MSG_xxx ID (< 10000h), -> wide string or NULL (dialog default).
;             Arg3: MSG_xxx ID of the OK button or 0 (dialog default).
;             Arg4: MSG_xxx ID of the file name label or 0 (dialog default).
; Return:     Nothing.

AppFileDlgTexts proc uses xdi pIFileDlg:POINTER, pTitle:POINTER, dOkID:DWORD, dLabelID:DWORD
  local pIFileDialog2:POINTER, cText[128]:CHR

  lea xdi, cText
  mov xax, pTitle
  .if xax != NULL
    .if xax < 10000h
      invoke AppStrLoad, eax, xdi, lengthof cText
      ICall pIFileDlg::IFileDialog.SetTitle, xdi
    .else
      ICall pIFileDlg::IFileDialog.SetTitle, pTitle
    .endif
  .endif
  .if dOkID != 0
    invoke AppStrLoad, dOkID, xdi, lengthof cText
    ICall pIFileDlg::IFileDialog.SetOkButtonLabel, xdi
  .endif
  .if dLabelID != 0
    invoke AppStrLoad, dLabelID, xdi, lengthof cText
    ICall pIFileDlg::IFileDialog.SetFileNameLabel, xdi
  .endif
  ICall pIFileDlg::IFileDialog.QueryInterface, offset IID_IFileDialog2, addr pIFileDialog2
  .if SUCCEEDED(eax)
    invoke AppStrLoad, MSG_FD_CANCEL, xdi, lengthof cText
    ICall pIFileDialog2::IFileDialog2.SetCancelButtonLabel, xdi
    ICall pIFileDialog2::IFileDialog2.Release
  .endif
  ret
AppFileDlgTexts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  QopTexts
; Purpose:    Load the two phrases of the running operation (dQOp) for the questions:
;             A follows "before" (e.g. "switching the workspace"), B follows "Cancel stops" (e.g.
;             "the switch").
; Arguments:  Arg1: -> Buffer A.
;             Arg2: -> Buffer B.
;             Arg3: Size of each buffer in characters.
; Return:     Nothing.

QopTexts proc pTextA:PSTRING, pTextB:PSTRING, dChars:DWORD
  local dID:DWORD

  mov eax, dQOp
  .if SDWORD ptr eax < 0 || eax > QOP_GENERIC
    mov eax, QOP_GENERIC
  .endif
  lea eax, [2*eax + MSG_OP_FIRST]
  mov dID, eax
  invoke AppStrLoad, dID, pTextA, dChars
  inc dID
  invoke AppStrLoad, dID, pTextB, dChars
  ret
QopTexts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppFormat
; Purpose:    Build a text from a template, replacing %1, %2 and %3 with the arguments.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Destination size in characters.
;             Arg3: -> Template or MSG_xxx ID.
;             Arg4: -> Text for %1 or NULL.
;             Arg5: -> Text for %2 or NULL.
;             Arg6: -> Text for %3 or NULL.
; Return:     Nothing. The result is truncated to the destination size.

AppFormat proc uses xbx xdi xsi pDest:PSTRING, dChars:DWORD, pTemplate:POINTER, \
                                p1:PSTRING, p2:PSTRING, p3:PSTRING
  local cTmpl[APP_MSG_CHARS]:CHR, pEnd:POINTER, dID:DWORD

  mov xsi, pTemplate
  .if xsi < 10000h
    mov dID, esi
    invoke AppStrLoad, dID, addr cTmpl, lengthof cTmpl
    lea xsi, cTmpl
  .endif
  mov xdi, pDest
  mov eax, dChars
  dec eax
  lea xax, [xdi + sizeof(CHR)*xax]
  mov pEnd, xax                                         ;Room for the ZTC

  .while TRUE
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    add xsi, sizeof(CHR)
    .if eax == "%"
      movzx ecx, CHR ptr [xsi]
      .if ecx >= "1" && ecx <= "3"
        add xsi, sizeof(CHR)
        .if ecx == "1"
          mov xbx, p1
        .elseif ecx == "2"
          mov xbx, p2
        .else
          mov xbx, p3
        .endif
        .if xbx != NULL
          .while TRUE
            movzx eax, CHR ptr [xbx]
            .break .if eax == 0
            .break .if xdi >= pEnd
            mov CHR ptr [xdi], $SubReg(xax, sizeof(CHR))
            add xdi, sizeof(CHR)
            add xbx, sizeof(CHR)
          .endw
        .endif
        .continue
      .endif
    .endif
    .break .if xdi >= pEnd
    mov CHR ptr [xdi], $SubReg(xax, sizeof(CHR))
    add xdi, sizeof(CHR)
  .endw
  mov CHR ptr [xdi], 0
  ret
AppFormat endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppNeoBox
; Purpose:    Message box with NeoUX. Errors and warnings have a colored caption that blinks.
; Arguments:  Arg1: Owner window HANDLE.
;             Arg2: -> Text.
;             Arg3: -> Caption.
;             Arg4: MessageBox type (MB_xxx).
; Return:     eax = Result like MessageBox.
; Note:       The button texts are those of Windows (user32.dll, strings 800...), so they have the
;             same language as before.

.const
;Buttons of MB_OK to MB_CANCELTRYCONTINUE: user32 string 800 + n, -1 = none
AppBoxButtons       SBYTE     0, -1, -1,  0, 1, -1,  2, 3, 4,  5, 6, 1,  5, 6, -1,  3, 1, -1,  1, 9, 10
.code

AppNeoBox proc uses xbx xdi hWnd:HWND, pText:PSTRING, pCaption:PSTRING, dType:DWORD
  local Box:NEO_BOX, cButtons[128]:CHR, cButton[32]:CHR, hUser:HANDLE, dID:DWORD

  invoke MemZero, addr Box, sizeof(NEO_BOX)
  m2m Box.pTitle, pCaption, xax
  m2m Box.pText, pText, xax
  m2m Box.dFlags, dType, eax

  mov cButtons[0], 0
  mov hUser, $invoke(GetModuleHandle, $OfsCStr("user32.dll"))
  mov eax, dType
  and eax, 0Fh                                          ;MB_TYPEMASK
  .if eax <= MB_CANCELTRYCONTINUE
    lea eax, [eax + 2*eax]
    mov ebx, eax
    lea edi, [eax + 3]
    .while ebx < edi
      lea xcx, AppBoxButtons
      movsx eax, SBYTE ptr [xcx + xbx]
      .break .if eax == -1
      add eax, 800
      mov dID, eax
      invoke LoadString, hUser, dID, addr cButton, lengthof cButton
      .if eax == 0
        mov cButtons[0], 0                              ;Texts of NeoMessageBox
        .break
      .endif
      .if cButtons[0] != 0
        invoke StrCatW, addr cButtons, $OfsCStrW("|")
      .endif
      invoke StrCatW, addr cButtons, addr cButton
      inc ebx
    .endw
  .endif
  .if cButtons[0] != 0
    lea xax, cButtons
    mov Box.pButtons, xax
  .endif
  DCall NULL::NeoMessageBox.Popup, hWnd, addr Box
  ret
AppNeoBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMsgBox
; Purpose:    MsgBox with language dependent text and caption.
; Arguments:  Arg1: Owner window HANDLE.
;             Arg2: -> Text or MSG_xxx ID.
;             Arg3: -> Caption, MSG_xxx ID or NULL (caption from the icon).
;             Arg4: MessageBox type (MB_xxx).
; Return:     eax = MessageBox result.

AppMsgBox proc hWnd:HWND, pText:POINTER, pCaption:POINTER, dType:DWORD
  local cText[APP_MSG_CHARS]:CHR, cCaption[64]:CHR, dID:DWORD

  mov xax, pText
  .if xax < 10000h
    mov dID, eax                                        ;No register next to "addr" (32 bit)
    invoke AppStrLoad, dID, addr cText, lengthof cText
    lea xax, cText
    mov pText, xax
  .endif
  mov xax, pCaption
  .if xax == NULL
    mov eax, dType
    and eax, 0F0h                                       ;MB_ICONMASK
    .if eax == MB_ICONERROR
      mov eax, MSG_CAP_ERROR
    .elseif eax == MB_ICONWARNING
      mov eax, MSG_CAP_WARNING
    .elseif eax == MB_ICONQUESTION
      mov eax, MSG_CAP_QUESTION
    .else
      mov eax, MSG_CAP_INFO
    .endif
  .endif
  .if xax < 10000h
    mov dID, eax
    invoke AppStrLoad, dID, addr cCaption, lengthof cCaption
    lea xax, cCaption
    mov pCaption, xax
  .endif
  invoke AppNeoBox, hWnd, pText, pCaption, dType
  ret
AppMsgBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMsgBoxF
; Purpose:    AppMsgBox with a template (%1, %2, %3). The caption is chosen from the icon.
; Arguments:  Arg1: Owner window HANDLE.
;             Arg2: MessageBox type (MB_xxx).
;             Arg3: -> Template or MSG_xxx ID.
;             Arg4: -> Text for %1 or NULL.
;             Arg5: -> Text for %2 or NULL.
;             Arg6: -> Text for %3 or NULL.
; Return:     eax = MessageBox result.

AppMsgBoxF proc hWnd:HWND, dType:DWORD, pTemplate:POINTER, p1:PSTRING, p2:PSTRING, p3:PSTRING
  local cText[APP_MSG_CHARS]:CHR

  invoke AppFormat, addr cText, lengthof cText, pTemplate, p1, p2, p3
  invoke AppMsgBox, hWnd, addr cText, NULL, dType
  ret
AppMsgBoxF endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppMsgBoxTV
; Purpose:    Warning or error (MsgBox: themed frame) with a title and a detail line. It can
;             also be shown before the main window exists (no owner then).
; Arguments:  Arg1: MSG_xxx ID of the title.
;             Arg2: MSG_xxx ID of the detail line.
;             Arg3: MB_ICONWARNING or MB_ICONERROR (selects the caption and the frame theme).
; Return:     eax = MessageBox result.

AppMsgBoxTV proc dTitle:DWORD, dDetail:DWORD, dIcon:DWORD
  local cCaption[64]:CHR, cTitle[128]:CHR, cDetail[256]:CHR, cText[APP_MSG_CHARS]:CHR

  .if dIcon == MB_ICONERROR
    invoke AppStrLoad, MSG_CAP_ERROR, addr cCaption, lengthof cCaption
  .else
    mov dIcon, MB_ICONWARNING
    invoke AppStrLoad, MSG_CAP_WARNING, addr cCaption, lengthof cCaption
  .endif
  invoke AppStrLoad, dTitle, addr cTitle, lengthof cTitle
  invoke AppStrLoad, dDetail, addr cDetail, lengthof cDetail
  invoke AppFormat, addr cText, lengthof cText, offset szAppTVWarning, \
                    addr cTitle, addr cDetail, NULL
  invoke AppNeoBox, $ObjTmpl(Application).hWnd, addr cText, addr cCaption, dIcon
  ret
AppMsgBoxTV endp
