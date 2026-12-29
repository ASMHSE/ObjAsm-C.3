; ==================================================================================================
; Title:      ADE_Translate.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - translation of fixed GUI texts.
; Notes:      - The texts are in the language string tables of ADE.rc at
;               IDMSG_BASE + 1000 * language index + TR_BASE + index (TR_COUNT texts, see
;               ADE_Messages.inc). The English table is the key: a text is translated when it is
;               exactly equal to one of the English texts.
;             - AppTrStr translates a single text, AppTrDialog all Button and Static controls and
;               the caption of a dialog (call it after the controls got their texts, again after a
;               language change for a modeless dialog), AppTrSpecs
;               the type names of the file dialogs.
;             - Application.ChangeLanguage calls AppTrReset and AppTrSpecs.
; ==================================================================================================

TR_BASE             equ   300                           ;First message ID of the texts
TR_COUNT            equ   319                           ;Number of texts
TR_CHARS            equ   512                           ;Longest text + ZTC

.const
CStr szTrProp,      "ADE_Tr"                            ;Window property: text index + 1

.data?
TrEnglish           POINTER   TR_COUNT dup (?)          ;English texts (loaded once)
TrLocal             POINTER   TR_COUNT dup (?)          ;Texts of the current language
TrSaveFileSpec      POINTER   MultiFileSpecCount dup (?);English type names of the file dialogs
TrSaveProjSpec      POINTER   MultiProjSpecCount dup (?)
TrSaveSlnSpec       POINTER   MultiSlnSpecCount dup (?)
TrSaveWspSpec       POINTER   WspSpecCount dup (?)
dTrLoaded           DWORD     ?                         ;TRUE: TrEnglish is loaded
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrFind
; Purpose:    Find the index of an English text.
; Arguments:  Arg1: -> Text.
; Return:     eax = Index or -1 if the text is not in the table.

AppTrFind proc uses xbx xdi pText:PSTRING
  local cText[TR_CHARS]:CHR, dResID:DWORD

  .if dTrLoaded == FALSE
    mov dTrLoaded, TRUE
    xor ebx, ebx
    .while ebx < TR_COUNT
      lea eax, [ebx + IDMSG_BASE + TR_BASE]             ;English string table
      mov dResID, eax
      invoke LoadString, hInstance, dResID, addr cText, lengthof cText
      .if eax != 0
        invoke StrNew, addr cText
        lea xcx, TrEnglish
        mov [xcx + sizeof(POINTER)*xbx], xax
      .endif
      inc ebx
    .endw
  .endif

  lea xdi, TrEnglish
  xor ebx, ebx
  .while ebx < TR_COUNT
    mov xax, [xdi + sizeof(POINTER)*xbx]
    .if xax != NULL
      invoke StrComp, xax, pText
      .if eax == 0
        mov eax, ebx
        ret
      .endif
    .endif
    inc ebx
  .endw
  mov eax, -1
  ret
AppTrFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrIdx
; Purpose:    Text of an index in the ADE language.
; Arguments:  Arg1: Index (0 .. TR_COUNT - 1).
; Return:     xax -> Text or NULL. The text is valid until the language changes (AppTrReset).

AppTrIdx proc uses xbx dIdx:DWORD
  local cText[TR_CHARS]:CHR, dMsgID:DWORD

  mov ebx, dIdx
  .if $ObjTmpl(Application).dLangID == IDLANG_ENGLISH
    lea xcx, TrEnglish
    mov xax, [xcx + sizeof(POINTER)*xbx]
    ret
  .endif
  lea xcx, TrLocal
  mov xax, [xcx + sizeof(POINTER)*xbx]
  .if xax == NULL
    lea eax, [ebx + TR_BASE]
    mov dMsgID, eax
    invoke AppStrLoad, dMsgID, addr cText, lengthof cText
    xor eax, eax
    .if cText != 0
      invoke StrNew, addr cText
      lea xcx, TrLocal
      mov [xcx + sizeof(POINTER)*xbx], xax
    .endif
  .endif
  ret
AppTrIdx endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrStr
; Purpose:    Translate a fixed GUI text into the ADE language.
; Arguments:  Arg1: -> English text.
; Return:     xax -> Translated text or the argument if there is no translation. The translated
;                    text is valid until the language changes (AppTrReset).

AppTrStr proc pText:PSTRING
  mov xax, pText
  .if xax == NULL || $ObjTmpl(Application).dLangID == IDLANG_ENGLISH
    ret
  .endif
  invoke AppTrFind, pText
  .if eax != -1
    invoke AppTrIdx, eax
    .if xax != NULL
      ret
    .endif
  .endif
  mov xax, pText
  ret
AppTrStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrReset
; Purpose:    Discard the translated texts (language change).
; Arguments:  None.
; Return:     Nothing.

AppTrReset proc uses xbx xdi
  lea xdi, TrLocal
  xor ebx, ebx
  .while ebx < TR_COUNT
    mov xax, [xdi + sizeof(POINTER)*xbx]
    .if xax != NULL
      invoke StrDispose, xax
      mov POINTER ptr [xdi + sizeof(POINTER)*xbx], NULL
    .endif
    inc ebx
  .endw
  ret
AppTrReset endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrDone
; Purpose:    Free all texts (end of the application).
; Arguments:  None.
; Return:     Nothing.

AppTrDone proc uses xbx xdi
  invoke AppTrReset
  lea xdi, TrEnglish
  xor ebx, ebx
  .while ebx < TR_COUNT
    mov xax, [xdi + sizeof(POINTER)*xbx]
    .if xax != NULL
      invoke StrDispose, xax
      mov POINTER ptr [xdi + sizeof(POINTER)*xbx], NULL
    .endif
    inc ebx
  .endw
  mov dTrLoaded, FALSE
  ret
AppTrDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrWindow
; Purpose:    Translate the text of a window (caption, button or static control). The index of the
;             text is kept as window property, so the window can be translated again after a
;             language change (also back to English).
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

AppTrWindow proc uses xbx hWnd:HWND
  local cText[TR_CHARS]:CHR

  invoke GetProp, hWnd, offset szTrProp
  mov xbx, xax                                          ;Index + 1 or 0
  .if xbx == 0
    invoke GetWindowText, hWnd, addr cText, lengthof cText
    .if eax == 0
      ret
    .endif
    invoke AppTrFind, addr cText
    .if eax == -1
      ret
    .endif
    lea ebx, [eax + 1]
    invoke SetProp, hWnd, offset szTrProp, xbx
  .endif
  lea eax, [ebx - 1]
  invoke AppTrIdx, eax
  .if xax != NULL
    invoke SetWindowText, hWnd, xax
  .endif
  ret
AppTrWindow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrChildProc
; Purpose:    EnumChildWindows callback of AppTrDialog: translate Button and Static controls.
;             Edit, ComboBox, list and other controls keep their content.
; Arguments:  Arg1: Child window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE to continue the enumeration.

AppTrChildProc proc hWnd:HWND, lParam:LPARAM
  local cClass[32]:CHR

  ANNOTATION use:lParam

  invoke GetClassName, hWnd, addr cClass, lengthof cClass
  invoke StrIComp, addr cClass, $OfsCStr("Button")
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("Static")
  .endif
  .if eax != 0                                          ;ADE_NeoDialog.inc
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoButton")
  .endif
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoCheckBox")
  .endif
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoRadioButton")
  .endif
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoGroupBox")
  .endif
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoLabel")
  .endif
  .if eax == 0
    invoke AppTrWindow, hWnd
  .endif
  mov eax, TRUE
  ret
AppTrChildProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrDialog
; Purpose:    Translate the caption and the Button and Static controls of a dialog (all levels,
;             e.g. the pages of a tab control).
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.

AppTrDialog proc hDlg:HWND
  invoke AppTrWindow, hDlg
  invoke EnumChildWindows, hDlg, offset AppTrChildProc, 0
  invoke EnumChildWindows, hDlg, offset NdtFitProc, 0   ;Check boxes with a longer text
  ret
AppTrDialog endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrSpecArray
; Purpose:    Translate the type names of a COMDLG_FILTERSPEC array. The English names are kept in
;             a save array on the first call.
; Arguments:  Arg1: -> COMDLG_FILTERSPEC array (writable).
;             Arg2: Number of entries.
;             Arg3: -> Save array (POINTERs, one per entry).
; Return:     Nothing.

AppTrSpecArray proc uses xbx xdi xsi pSpec:POINTER, dCount:DWORD, pSave:POINTER
  mov xsi, pSpec
  mov xdi, pSave
  .if POINTER ptr [xdi] == NULL
    xor ebx, ebx
    .while ebx < dCount
      mov eax, ebx
      imul eax, sizeof(COMDLG_FILTERSPEC)
      mov xcx, [xsi + xax].COMDLG_FILTERSPEC.pszName
      mov [xdi + sizeof(POINTER)*xbx], xcx
      inc ebx
    .endw
  .endif
  xor ebx, ebx
  .while ebx < dCount
    invoke AppTrStr, [xdi + sizeof(POINTER)*xbx]
    mov ecx, ebx
    imul ecx, sizeof(COMDLG_FILTERSPEC)
    mov [xsi + xcx].COMDLG_FILTERSPEC.pszName, xax
    inc ebx
  .endw
  ret
AppTrSpecArray endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrSpecs
; Purpose:    Translate the type names of all file dialogs.
; Arguments:  None.
; Return:     Nothing.

AppTrSpecs proc
  invoke AppTrSpecArray, offset MultiFileSpec, MultiFileSpecCount, offset TrSaveFileSpec
  invoke AppTrSpecArray, offset MultiProjSpec, MultiProjSpecCount, offset TrSaveProjSpec
  invoke AppTrSpecArray, offset MultiSlnSpec, MultiSlnSpecCount, offset TrSaveSlnSpec
  invoke AppTrSpecArray, offset WspSpec, WspSpecCount, offset TrSaveWspSpec
  ret
AppTrSpecs endp
