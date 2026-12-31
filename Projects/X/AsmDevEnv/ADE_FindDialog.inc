; ==================================================================================================
; Title:      ADE_FindDialog.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Find dialog implementation.
; ==================================================================================================


; ==================================================================================================
; FindDialog implementation
; ==================================================================================================

IDD_DLG_FIND                    equ 2000
IDC_BTN_FIND                    equ 1
IDC_BTN_REPLACE                 equ 1002
IDC_BTN_REPLACEALL              equ 1003
IDC_BTN_HELP                    equ 1004
IDC_BTN_CANCEL                  equ 2
IDC_STC_FIND                    equ 1006
IDC_CBO_FIND                    equ 1007
IDC_STC_REPLACE                 equ 1008
IDC_CBO_REPLACE                 equ 1009
IDC_GRP_SCOPE                   equ 1010
IDC_RBN_CURRFILE                equ 1011
IDC_RBN_OPENFILES               equ 1012
IDC_RBN_PROJFILES               equ 1013
IDC_RBN_SLNFILES                equ 1014                ;CURRFILE..SLNFILES must be consecutive
IDC_RBN_ALLFILES                equ 1018
IDC_GRP_OPTIONS                 equ 1015
IDC_CHK_MATCHCASE               equ 1016
IDC_CHK_WHOLEWORD               equ 1017
;IDC_CHK_IGNORESPACE             equ 1018
IDC_CHK_USEREGEX                equ 1019
IDC_GRP_DIRECTION               equ 1020
IDC_RBN_DOWN                    equ 1021
IDC_RBN_UP                      equ 1022
IDC_RBN_ALL                     equ 1023
IDD_DLG_FINDHELP                equ 2100                ;Help (Res\ADE_FindDlg.rc)
IDC_EDT_FINDHELP                equ 2101
FINDHELP_BASE                   equ 9000                ;RCDATA: + language index (EN 0, DE 1, ...)
;IDC_CHK_WRAPAROUND              equ 1024

.data?
dFindAbort          DWORD     ?                         ;TRUE: Esc was pressed during a find/replace
dFindBusy           DWORD     ?                         ;TRUE: Find is running, it changes the activation itself
dFindAbortTick      DWORD     ?                         ;Last Esc check (GetTickCount)

.code

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method FindDialog.CtlsGet, uses xbx xdi xsi
  local hComboBox:HWND

;  DbgText "FindDialog.CtlsGet"
  SetObject xsi
  OCall [xsi].FindStrings::%StrCollection.DisposeAll
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_FIND)
  mov ebx, $32($invoke(SendMessage, hComboBox, CB_GETCOUNT, 0, 0))
  xor edi, edi
  test ebx, ebx
  .while !ZERO?
    invoke SendMessage, hComboBox, CB_GETLBTEXTLEN, edi, 0
    invoke StrAlloc, eax
    OCall [xsi].FindStrings::%StrCollection.Insert, xax
    invoke SendMessage, hComboBox, CB_GETLBTEXT, edi, xax
    inc edi
    dec ebx
  .endw

  OCall [xsi].ReplStrings::%StrCollection.DisposeAll   ;Was FindStrings => ReplStrings grew
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_REPLACE)
  mov ebx, $32($invoke(SendMessage, hComboBox, CB_GETCOUNT, 0, 0))
  xor edi, edi
  test ebx, ebx
  .while !ZERO?
    invoke SendMessage, hComboBox, CB_GETLBTEXTLEN, edi, 0
    invoke StrAlloc, eax
    OCall [xsi].ReplStrings::%StrCollection.Insert, xax
    invoke SendMessage, hComboBox, CB_GETLBTEXT, edi, xax
    inc edi
    dec ebx
  .endw

  mov ebx, FDS_ALL_FILES
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_CURRFILE
  .if eax == BST_CHECKED
    mov ebx, FDS_CURRENT_FILE
  .else
    invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_OPENFILES
    .if eax == BST_CHECKED
      mov ebx, FDS_OPEN_FILES
    .else
      invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_PROJFILES
      .if eax == BST_CHECKED
        mov ebx, FDS_PROJECT_FILES
      .else
        invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_SLNFILES
        .if eax == BST_CHECKED
          mov ebx, FDS_SOLUTION_FILES
        .endif
      .endif
    .endif
  .endif
  mov [xsi].Choices.dScope, ebx

  xor ebx, ebx
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_MATCHCASE
  .if eax == BST_CHECKED
    BitSet ebx, FDO_MATCH_CASE
  .endif
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_WHOLEWORD
  .if eax == BST_CHECKED
    BitSet ebx, FDO_WHOLE_WORD
  .endif
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_USEREGEX
  .if eax == BST_CHECKED
    BitSet ebx, FDO_USE_REGEX                           ;Was "mov" => cleared the other options
  .endif
  mov [xsi].Choices.dOptions, ebx

  mov ebx, FDD_ALL
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_DOWN
  .if eax == BST_CHECKED
    mov ebx, FDD_DOWN
  .else
    invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_UP
    .if eax == BST_CHECKED
      mov ebx, FDD_UP
    .endif
  .endif
  mov [xsi].Choices.dDirection, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.CtlsSet
; Purpose:    Set the controls of the setup dialog.
; Arguments:  None.
; Return:     eax = this procedure should return TRUE to direct Windows to set the keyboard focus to
;                   the control specified by hwndFocus. Otherwise, it should return FALSE to prevent
;                   Windows from setting the default keyboard focus.

Method FindDialog.CtlsSet, uses xbx xsi
  local hComboBox:HWND

;  DbgText "FindDialog.CtlsSet"
  SetObject xsi

  ;Fill the comboboxes with initial values
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_FIND)
  invoke SendMessage, hComboBox, CB_RESETCONTENT, 0, 0
  .ColForEach [xsi].FindStrings, ebx
    invoke SendMessage, hComboBox, CB_ADDSTRING, 0, xax
  .ColNext

  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_REPLACE)
  invoke SendMessage, hComboBox, CB_RESETCONTENT, 0, 0
  .ColForEach [xsi].ReplStrings, ebx
    invoke SendMessage, hComboBox, CB_ADDSTRING, 0, xax
  .ColNext

  ;Regular expressions: PCRE2 (ADE_Regex.inc)
  invoke GetDlgItem, [xsi].hWnd, IDC_CHK_USEREGEX
  invoke EnableWindow, xax, TRUE

  ;Set the reamining controls
  OCall xsi.SetScopeRadio, [xsi].Choices.dScope

  ;The direction can only be chosen for the current file
  .if [xsi].Choices.dScope != FDS_CURRENT_FILE
    mov [xsi].Choices.dDirection, FDD_ALL
  .endif

  mov eax, BST_UNCHECKED
  .ifBitSet [xsi].Choices.dOptions, FDO_MATCH_CASE
    mov eax, BST_CHECKED
  .endif
  invoke CheckDlgButton, [xsi].hWnd, IDC_CHK_MATCHCASE, eax

  mov eax, BST_UNCHECKED
  .ifBitSet [xsi].Choices.dOptions, FDO_WHOLE_WORD
    mov eax, BST_CHECKED
  .endif
  invoke CheckDlgButton, [xsi].hWnd, IDC_CHK_WHOLEWORD, eax

  mov eax, BST_UNCHECKED
  .ifBitSet [xsi].Choices.dOptions, FDO_USE_REGEX
    mov eax, BST_CHECKED
  .endif
  invoke CheckDlgButton, [xsi].hWnd, IDC_CHK_USEREGEX, eax

  mov eax, [xsi].Choices.dDirection
  add eax, IDC_RBN_DOWN
  invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_DOWN, IDC_RBN_ALL, eax
  OCall xsi.UpdateDirectionCtls

  OCall xsi.OnUpdateScope, 0, 0                         ;Enable/disable the file scope buttons
  invoke AppTrDialog, [xsi].hWnd
  invoke FindFitGroups, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.Done
; Purpose:    Finalize the FindDialog object.
; Arguments:  None.
; Return:     Nothing.

Method FindDialog.Done, uses xsi
  SetObject xsi
  OCall [xsi].FindStrings::%StrCollection.Done
  OCall [xsi].ReplStrings::%StrCollection.Done
  OCall [xsi].EditorWndHandles::XWCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.Find
; Purpose:    Do the search operation.
; Arguments:  Arg1: -> Active child window object.
; Return:     eax = TRUE if a match was found, otherwise FALSE.

CaptureEditorWndHandle proc uses xdi xsi hChildWnd:HWND, pSelf:POINTER
  ANNOTATION use:pSelf

  SetObject xsi, FindDialog
  invoke SendMessage, hChildWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xdi, xax
    invoke GetObjectID, xdi
    .if eax == ADE_EditorID
      ;Store the window handle, the object instance may be destroyed at some point
      OCall [xsi].EditorWndHandles::XWCollection.Insert, hChildWnd
    .endif
  .endif
  ReleaseObject
  ret
CaptureEditorWndHandle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CountEditorWnd
; Purpose:    EnumChildWindows callback that counts the Editor windows.
; Arguments:  Arg1: Child window handle.
;             Arg2: -> DWORD counter.
; Return:     eax = TRUE to continue the enumeration.

CountEditorWnd proc hChildWnd:HWND, pCount:POINTER
  invoke SendMessage, hChildWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      mov xcx, pCount
      inc DWORD ptr [xcx]
    .endif
  .endif
  mov eax, TRUE
  ret
CountEditorWnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindSkipFile
; Purpose:    Check if a file of the project or solution has to be skipped by Find and Replace all,
;             because it can not be opened as text (icons, bitmaps, executables, ...).
; Arguments:  Arg1: -> Application.
;             Arg2: -> File name.
; Return:     eax = TRUE to skip the file, otherwise FALSE. A missing file is not skipped, so that
;             LaunchEditor reports it.

FindSkipFile proc uses xbx pApp:POINTER, pFileName:PSTRING
  .if pFileName == NULL
    mov eax, TRUE
    ret
  .endif
  mov xbx, pApp
  OCall [xbx].$Obj(Application).FileTypes::FileTypeCollection.GetFileTypeInfo, pFileName
  .if xax == NULL                                       ;Neither a known nor a perceived text type
    mov eax, TRUE
    ret
  .endif
  invoke AdeIsBinaryFile, pFileName                     ;Binary data with the extension of a text file
  ret
FindSkipFile endp

Method FindDialog.Find, uses xbx xdi xsi
  local cFindStr[2024]:CHR, hComboBox:HWND, dRetValue:DWORD, dWasOpen:DWORD, Item:TVITEM
  local hActive:HWND, pItemFile:PSTRING, dScope:DWORD, hPrevFocus:HWND

  SetObject xsi
  ;Opening or activating an Editor moves the focus out of the dialog => restored at the end
  mov dFindBusy, TRUE
  mov hPrevFocus, $invoke(GetFocus)
  .if xax != 0
    invoke IsChild, [xsi].hWnd, hPrevFocus
    .if eax == FALSE
      mov hPrevFocus, 0
    .endif
  .endif
  FindLogStart
  mov dRetValue, FALSE
  invoke FindAbortStart                                 ;Esc aborts a long search

  OCall xsi.CtlsGet
  mov [xsi].dSavedScope, -1                             ;Scope used for a search => keep it
  ;Read the "Find" combobox
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_FIND)
  lea xbx, cFindStr
  invoke SendMessage, hComboBox, WM_GETTEXT, lengthof(cFindStr), xbx
  invoke SendMessage, hComboBox, CB_FINDSTRINGEXACT, -1, xbx
  .if eax == CB_ERR && cFindStr != 0
    invoke SendMessage, hComboBox, CB_INSERTSTRING, 0, xbx
  .endif
  .if cFindStr == 0
    mov [xsi].dContinue, FALSE
    jmp @@Exit                                          ;Nothing to search for
  .endif

  ;"All files" = open files first, then the solution files that were not open (2 phases)
  .if [xsi].Choices.dScope == FDS_ALL_FILES && [xsi].dContinue == FALSE
    mov [xsi].dAllPhase, 0
  .endif
@@Dispatch:
  m2m dScope, [xsi].Choices.dScope, eax
  .if eax == FDS_ALL_FILES
    mov dScope, FDS_OPEN_FILES
    .if [xsi].dAllPhase != 0
      mov dScope, FDS_SOLUTION_FILES
    .endif
  .endif

  .if dScope == FDS_CURRENT_FILE
    ;Get the active Editor (xdi). Only an Editor object is accepted.
    xor edi, edi
    mov xax, [xsi].pOwner
    mov xcx, [xax].$Obj(Application).pClientWnd
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    mov hActive, xax
    .if xax != 0
      invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xbx, xax
        invoke GetObjectID, xbx
        .if eax == ADE_EditorID
          mov xdi, xbx
        .endif
      .endif
    .endif
    ;Another Editor was activated => start a new search
    mov xax, hActive
    .if xdi == NULL || xax != [xsi].hEditor
      mov [xsi].dContinue, FALSE
    .endif
    mov [xsi].hEditor, xax

    .if xdi != NULL
      FindLog "prep"
      .if [xsi].dContinue == FALSE
        OCall xsi.FindFirstMatch, xdi, addr cFindStr
      .else
        OCall xsi.FindNextMatch, xdi, addr cFindStr
      .endif
      mov [xsi].dContinue, eax
      mov dRetValue, eax
      FindLog "match"
      mov eax, dRetValue
      .if eax != FALSE
        invoke RedrawWindow, [xdi].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
        FindLog "redraw"
        mov xax, [xsi].pOwner
        mov xcx, [xax].$Obj(Application).pClientWnd
        invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, [xdi].$Obj(Editor).hWnd, 0
        FindLog "mdiact"
        invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
        invoke EnableWindow, xax, [xsi].dContinue
      .endif
    .else
      mov [xsi].dContinue, FALSE
      mov dRetValue, FALSE
    .endif


  .elseif dScope == FDS_OPEN_FILES
    .if [xsi].dContinue == FALSE
      ;Gatter all open editors in EditorWndHandles collection
      mov xax, [xsi].pOwner
      mov xbx, [xax].$Obj(Application).pClientWnd
      OCall [xsi].EditorWndHandles::XWCollection.DisposeAll
      invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, offset CaptureEditorWndHandle, xsi
      mov [xsi].dContinueSameEditor, FALSE
    .endif

    .while TRUE
      invoke FindAbortCheck
      .if eax != FALSE
        xor eax, eax                                    ;Aborted
        .break
      .endif
      mov eax, [xsi].EditorWndHandles.dCount
      .break .if eax == 0
      OCall [xsi].EditorWndHandles::XWCollection.ItemAt, 0  ;Get the first Editor in the collection
      mov [xsi].hEditor, xax                            ;Used in replace command
      invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xdi, xax
        .if [xsi].dContinueSameEditor == FALSE
          OCall xsi.FindFirstMatch, xdi, addr cFindStr
        .else
          OCall xsi.FindNextMatch, xdi, addr cFindStr
        .endif
        mov [xsi].dContinueSameEditor, eax

        .if eax == FALSE
          ;Nothing found => continue with the next Editor
          invoke RedrawWindow, [xdi].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
          OCall [xsi].EditorWndHandles::XWCollection.DeleteAt, 0
          .continue
        .endif
      .else
        OCall [xsi].EditorWndHandles::XWCollection.DeleteAt, 0  ;Not exist => remove it
        .continue
      .endif
      mov eax, TRUE
      .break
    .endw
    mov [xsi].dContinue, eax
    mov dRetValue, eax

    .if eax != FALSE
      mov xcx, [xdi].$Obj(Editor).pOwner
      invoke RedrawWindow, [xdi].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
      mov xax, [xsi].pOwner
      mov xcx, [xax].$Obj(Application).pClientWnd
      invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, [xdi].$Obj(Editor).hWnd, 0
      invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
      invoke EnableWindow, xax, [xsi].dContinue
    .elseif [xsi].Choices.dScope == FDS_ALL_FILES && [xsi].dAllPhase == 0 && dFindAbort == FALSE
      ;All open files searched => continue with the solution files
      mov [xsi].dAllPhase, 1
      mov [xsi].dContinue, FALSE
      jmp @@Dispatch
    .endif


  .elseif dScope == FDS_PROJECT_FILES || dScope == FDS_SOLUTION_FILES
    ;Loop through all files of the current project or of all projects in the TreeView
    mov xbx, [xsi].pOwner                               ;xbx -> Application
    invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_SETREDRAW, FALSE, 0
    .if [xsi].dContinue == FALSE
      mov [xsi].dContinueSameEditor, FALSE
      .if dScope == FDS_PROJECT_FILES
        OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetCaretProject
      .else
        invoke SendMessage, [xbx].$Obj(Application).SlnMgr.TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
      .endif
      mov [xsi].hScopeItem, xax
      .if xax == 0
        jmp @@ExitProjFiles                             ;No project
      .endif
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, xax, [xsi].hScopeItem
      .if xax == 0
        jmp @@ExitProjFiles                             ;No files in the project
      .endif
      mov [xsi].hFileItem, xax
      mov [xsi].dContinue, TRUE

    .else
      .if [xsi].dContinueSameEditor == FALSE
@@:
        invoke FindAbortCheck
        .if eax != FALSE
          mov [xsi].dContinue, FALSE                    ;Aborted
          mov dRetValue, FALSE
          jmp @@ExitProjFiles
        .endif
        OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, [xsi].hFileItem, [xsi].hScopeItem
        .if xax == 0
          mov [xsi].dContinue, FALSE
          mov dRetValue, FALSE
          jmp @@ExitProjFiles
        .endif
        mov [xsi].hFileItem, xax
      .else
        m2m Item.hItem, [xsi].hFileItem, xax
        mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
        invoke SendMessage, [xbx].$Obj(Application).SlnMgr.TView.hWnd, TVM_GETITEM, 0, addr Item
        .if eax != FALSE
          mov xax, Item.hItem
          mov xcx, Item.lParam
        .else
          mov dRetValue, FALSE
          jmp @@ExitProjFiles
        .endif
      .endif
    .endif

    .if xax != 0
      ;File names can be relative to the project directory
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetItemFullFileName, [xsi].hFileItem
      mov pItemFile, xax
      .if [xsi].dContinueSameEditor == FALSE
        invoke FindSkipFile, xbx, pItemFile
        .if eax != FALSE                                ;Binary file => continue with the next file
          .if pItemFile != NULL
            invoke StrDispose, pItemFile
          .endif
          jmp @B
        .endif
      .endif
      OCall xbx::Application.LaunchEditor, pItemFile, SW_HIDE
      mov xdi, xax
      mov dWasOpen, ecx
      invoke StrDispose, pItemFile
      mov xax, xdi
      .if xax != NULL
        mov xdi, xax                                    ;xdi -> Editor
        .if [xsi].dContinueSameEditor == FALSE
          ;"All files": editors open before this phase were already searched
          .if dWasOpen != FALSE && [xsi].Choices.dScope == FDS_ALL_FILES
            jmp @B
          .endif
          OCall xsi.FindFirstMatch, xdi, addr cFindStr
          .if eax == FALSE
            .if dWasOpen == FALSE
              invoke SendMessage, [xdi].$Obj(Editor).hWnd, WM_CLOSE, 0, 0
            .endif
            jmp @B
          .endif
        .else
          OCall xsi.FindNextMatch, xdi, addr cFindStr
        .endif

        mov [xsi].dContinueSameEditor, eax
        cmp [xsi].dContinueSameEditor, FALSE
        jz @B
        mrm [xsi].hEditor, [xdi].$Obj(Editor).hWnd, xax ;Used by the Replace command
        invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_SETREDRAW, TRUE, 0
        invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
        invoke SetFocus, [xdi].$Obj(Editor).hWnd

        invoke RedrawWindow, [xdi].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
        mov xax, [xsi].pOwner
        mov xcx, [xax].$Obj(Application).pClientWnd
        invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, [xdi].$Obj(Editor).hWnd, 0
        FindLog "mdiact"
        invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
        invoke EnableWindow, xax, [xsi].dContinue

      .else
        ;The file can not be opened => continue with the next file
        mov [xsi].dContinueSameEditor, FALSE
        jmp @B
      .endif
      mov dRetValue, TRUE
    .endif
@@ExitProjFiles:
    invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_SETREDRAW, TRUE, 0
    ;WM_SETREDRAW TRUE doesn't repaint. Editors closed or activated while drawing was off have
    ;  uncovered other windows that still show stale pixels => repaint everything.
    invoke RedrawWindow, [xbx].$Obj(Application).hWnd, NULL, 0, \
                         RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN

  .endif

@@Exit:
  .if dFindAbort != FALSE
    mov [xsi].dContinue, FALSE                          ;Next search starts again
    mov dRetValue, FALSE
  .endif
  .if hPrevFocus != 0
    invoke GetFocus
    .if xax != hPrevFocus
      invoke SetFocus, hPrevFocus                       ;Activates the dialog again
    .endif
  .endif
  mov dFindBusy, FALSE
  FindLogStop [xsi].Choices.dScope
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FindAbortStart
; Purpose:    Prepare the Esc check of a find or replace operation.
; Arguments:  None.
; Return:     Nothing.

FindAbortStart proc
  mov dFindAbort, FALSE
  invoke GetAsyncKeyState, VK_ESCAPE                    ;Discard an earlier key press
  mov dFindAbortTick, $32($invoke(GetTickCount))
  ret
FindAbortStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindAbortCheck
; Purpose:    Check (at most every 30 ms) if Esc is pressed while ADE is the foreground application.
;             The Esc key messages are removed, so they do not close the Find dialog afterwards.
; Arguments:  None.
; Return:     eax = TRUE if the operation must be aborted, otherwise FALSE.

FindAbortCheck proc
  local dPID:DWORD, KeyMsg:MSG

  .if dFindAbort == FALSE
    invoke GetTickCount
    mov ecx, eax
    sub ecx, dFindAbortTick
    .if ecx >= 30
      mov dFindAbortTick, eax
      invoke GetAsyncKeyState, VK_ESCAPE
      .ifBitSet eax, BIT15
        mov dPID, 0
        invoke GetForegroundWindow
        .if xax != 0
          mov xcx, xax
          invoke GetWindowThreadProcessId, xcx, addr dPID
        .endif
        invoke GetCurrentProcessId
        .if eax == dPID
          mov dFindAbort, TRUE
          ;Remove the pending key messages (Esc would close the Find dialog)
          .while TRUE
            invoke PeekMessage, addr KeyMsg, 0, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE
            .break .if eax == 0
          .endw
        .endif
      .endif
    .endif
  .endif
  mov eax, dFindAbort
  ret
FindAbortCheck endp

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.FindFirstMatch
; Purpose:    Initialize search structures and perform the first search.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> String to find.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FindDialog.FindFirstMatch, uses xdi xsi, pEditor:$ObjPtr(Editor), pFindStr:PSTRING
  SetObject xsi
  mov xdi, pEditor
  .if [xsi].Choices.dScope == FDS_CURRENT_FILE
    ;Set SrchBeg
    .if [xsi].Choices.dDirection == FDD_ALL
      ;Start at the first editor line
      mov [xsi].SrchBeg.dLineIndex, 0
      mov [xsi].SrchBeg.dCharIndex, 0
      ;(The view is scrolled by FindStr when a match is found)
    .else
      .if [xdi].$Obj(Editor).SelectionRange.pBegSelInfo != NULL && \    ;Something selected?
          [xdi].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
        ;Selection
        .if [xsi].Choices.dDirection == FDD_DOWN
          ;Use the selection begin
          mov xcx, [xdi].$Obj(Editor).SelectionRange.pBegSelInfo
          s2s [xsi].SrchBeg, LOCATION ptr [xcx], xdx, xax
        .else
          ;Use the selection end
          mov xcx, [xdi].$Obj(Editor).SelectionRange.pEndSelInfo
          s2s [xsi].SrchBeg, LOCATION ptr [xcx], xdx, xax
        .endif
      .else
        ;No selection => Use the current caret location
        mov xcx, [xdi].$Obj(Editor).pFocusedView
        .if xcx != NULL
          s2s [xsi].SrchBeg, [xcx].$Obj(EditorView).CaretLocation, xdx, xax
        .else
          mov [xsi].SrchBeg.dLineIndex, 0
          mov [xsi].SrchBeg.dCharIndex, 0
        .endif
      .endif
    .endif
    mov xcx, [xdi].$Obj(Editor).pFocusedView
    .if xcx != NULL
      s2s [xcx].$Obj(EditorView).CaretLocation, [xsi].SrchBeg, xax, xdx
    .endif

    ;Set SrchEnd
    .if [xsi].Choices.dDirection == FDD_DOWN || [xsi].Choices.dDirection == FDD_ALL
      mov [xsi].SrchEnd.dLineIndex, -1
      mov [xsi].SrchEnd.dCharIndex, -1
    .else                                               ;FDD_UP
      mov [xsi].SrchEnd.dCharIndex, 0                   ;Get the first editor line
      mov [xsi].SrchEnd.dLineIndex, 0
    .endif
  .else
    ;Set SrchBeg
    mov [xsi].SrchBeg.dLineIndex, 0
    mov [xsi].SrchBeg.dCharIndex, 0
    ;Set SrchEnd
    mov [xsi].SrchEnd.dLineIndex, -1
    mov [xsi].SrchEnd.dCharIndex, -1
  .endif

  OCall xdi::Editor.FindStr, pFindStr, addr [xsi].SrchBeg, addr [xsi].SrchEnd, addr [xsi].Choices
  .if eax != FALSE
    OCall xsi.StoreCaret, xdi                           ;Remember where the match left the caret
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.FindNextMatch
; Purpose:    Perform successiv search.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> String to find.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FindDialog.FindNextMatch, uses xdi xsi, pEditor:$ObjPtr(Editor), pFindStr:PSTRING
  SetObject xsi
  mov xdi, pEditor
  ;If the user moved the caret since the last match, continue from the new caret position
  mov xcx, [xdi].$Obj(Editor).pFocusedView
  .if xcx != NULL
    mov eax, [xcx].$Obj(EditorView).CaretLocation.dLineIndex
    mov edx, [xcx].$Obj(EditorView).CaretLocation.dCharIndex
    .if eax != [xsi].LastCaret.dLineIndex || edx != [xsi].LastCaret.dCharIndex
      mov [xsi].SrchBeg.dLineIndex, eax
      mov [xsi].SrchBeg.dCharIndex, edx
    .endif
  .endif
  OCall xdi::Editor.FindStr, pFindStr, addr [xsi].SrchBeg, addr [xsi].SrchEnd, addr [xsi].Choices
  .if eax != FALSE
    OCall xsi.StoreCaret, xdi                           ;Remember where the match left the caret
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.SetScopeRadio
; Purpose:    Check the radio button of a file scope.
; Arguments:  Arg1: Scope (FDS_XXX).
; Return:     Nothing.
;             IDC_RBN_ALLFILES is not part of the consecutive IDs => handled separately.

Method FindDialog.SetScopeRadio, uses xsi, dScope:DWORD
  SetObject xsi
  mov eax, dScope
  .if eax == FDS_ALL_FILES
    ;IDC_RBN_ALLFILES is not consecutive to the other scope radio buttons
    invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_CURRFILE, IDC_RBN_SLNFILES, 0  ;Uncheck all
    invoke CheckDlgButton, [xsi].hWnd, IDC_RBN_ALLFILES, BST_CHECKED
  .else
    .if eax > FDS_SOLUTION_FILES
      mov eax, FDS_CURRENT_FILE
    .endif
    add eax, IDC_RBN_CURRFILE
    invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_CURRFILE, IDC_RBN_SLNFILES, eax
    invoke CheckDlgButton, [xsi].hWnd, IDC_RBN_ALLFILES, BST_UNCHECKED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.StoreCaret
; Purpose:    Store the current caret location of an Editor. FindNextMatch compares it with the
;             caret location to detect if the user moved the caret between two searches.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

Method FindDialog.StoreCaret, uses xsi, pEditor:$ObjPtr(Editor)
  SetObject xsi
  mov xax, pEditor
  mov xcx, [xax].$Obj(Editor).pFocusedView
  .if xcx != NULL
    s2s [xsi].LastCaret, [xcx].$Obj(EditorView).CaretLocation, xax, xdx
  .else
    mov [xsi].LastCaret.dLineIndex, -1
    mov [xsi].LastCaret.dCharIndex, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FindHelpProc
; Purpose:    Dialog procedure of the Find dialog help (IDD_DLG_FINDHELP). The text is an RCDATA
;             resource (Res\FindHelp_xx.txt): FINDHELP_BASE + language index, English if the
;             language has none. Windows-1252, or UTF-8 if it starts with a BOM (Russian, Chinese).
; Arguments:  Dialog procedure arguments.
; Return:     Depends on the message.

.data
hFindHelpFont       HFONT     0
.code

FindHelpProc proc uses xbx xdi hDlg:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local hRes:HRSRC, pData:POINTER, dSize:DWORD, dChars:DWORD, dHeight:DWORD
  local dCodePage:DWORD
  local ParRect:RECT, DlgRect:RECT, MonInfo:MONITORINFO

  ANNOTATION use:lParam

  .if uMsg == WM_INITDIALOG
    invoke AppTrDialog, hDlg
    ;Monospaced font: the tables are aligned with blanks
    mov dHeight, $32($invoke(AdeDpiOfWnd, hDlg))          ;DPI of the dialog's monitor
    invoke MulDiv, 9, dHeight, 72
    neg eax
    mov dHeight, eax
    mov hFindHelpFont, $invoke(CreateFont, dHeight, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, \
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                                FIXED_PITCH or FF_MODERN, $OfsCStr("Consolas"))
    invoke SendDlgItemMessage, hDlg, IDC_EDT_FINDHELP, WM_SETFONT, hFindHelpFont, FALSE

    ;Help text of the current language (RCDATA = 10)
    mov eax, $ObjTmpl(Application).dLangID
    xor edx, edx
    mov ecx, LANGUAGE_STEP
    div ecx
    add eax, FINDHELP_BASE
    mov hRes, $invoke(FindResource, hInstance, xax, 10)
    .if xax == 0
      mov hRes, $invoke(FindResource, hInstance, FINDHELP_BASE, 10)
    .endif
    .if hRes != 0
      mov dSize, $32($invoke(SizeofResource, hInstance, hRes))
      invoke LoadResource, hInstance, hRes
      mov pData, $invoke(LockResource, xax)
      .if pData != NULL && dSize != 0
        mov dCodePage, 1252                             ;Windows-1252
        mov xax, pData
        .if dSize >= 3 && BYTE ptr [xax] == 0EFh && BYTE ptr [xax + 1] == 0BBh && \
            BYTE ptr [xax + 2] == 0BFh
          mov dCodePage, CP_UTF8                        ;UTF-8 BOM => skip it
          add pData, 3
          sub dSize, 3
        .endif
        mov dChars, $32($invoke(MultiByteToWideChar, dCodePage, 0, pData, dSize, NULL, 0))
        mov eax, dChars
        inc eax
        shl eax, 1
        MemAlloc eax
        .if xax != NULL
          mov xdi, xax
          invoke MultiByteToWideChar, dCodePage, 0, pData, dSize, xdi, dChars
          mov ecx, dChars
          mov WORD ptr [xdi + 2*xcx], 0
          invoke SetDlgItemTextW, hDlg, IDC_EDT_FINDHELP, xdi
          MemFree xdi
        .endif
      .endif
    .endif

    ;Centered on the Find dialog, kept on the work area of the monitor of the Find dialog
    invoke GetParent, hDlg
    .if xax != 0
      mov xbx, xax
      invoke GetWindowRect, xbx, addr ParRect
      invoke GetWindowRect, hDlg, addr DlgRect
      mov eax, DlgRect.right
      sub eax, DlgRect.left
      mov DlgRect.right, eax                            ;Width
      mov eax, DlgRect.bottom
      sub eax, DlgRect.top
      mov DlgRect.bottom, eax                           ;Height
      mov eax, ParRect.right
      add eax, ParRect.left
      sub eax, DlgRect.right
      sar eax, 1
      mov DlgRect.left, eax                             ;New left
      mov eax, ParRect.bottom
      add eax, ParRect.top
      sub eax, DlgRect.bottom
      sar eax, 1
      mov DlgRect.top, eax                              ;New top

      mov MonInfo.cbSize, sizeof(MONITORINFO)
      invoke MonitorFromWindow, xbx, MONITOR_DEFAULTTONEAREST
      mov xcx, xax
      invoke GetMonitorInfo, xcx, addr MonInfo
      .if eax != FALSE
        mov eax, MonInfo.rcWork.right
        sub eax, DlgRect.right
        .if SDWORD ptr DlgRect.left > eax
          mov DlgRect.left, eax                         ;Right edge
        .endif
        mov eax, MonInfo.rcWork.left
        .if SDWORD ptr DlgRect.left < eax
          mov DlgRect.left, eax                         ;Left edge wins if it is too wide
        .endif
        mov eax, MonInfo.rcWork.bottom
        sub eax, DlgRect.bottom
        .if SDWORD ptr DlgRect.top > eax
          mov DlgRect.top, eax                          ;Bottom edge
        .endif
        mov eax, MonInfo.rcWork.top
        .if SDWORD ptr DlgRect.top < eax
          mov DlgRect.top, eax                          ;Top edge wins: caption stays reachable
        .endif
      .endif
      invoke SetWindowPos, hDlg, 0, DlgRect.left, DlgRect.top, 0, 0, \
                           SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
    .endif
    invoke GetDlgItem, hDlg, IDOK
    invoke SetFocus, xax                                ;Not the text: no selection shown
    xor eax, eax                                        ;Focus set here

  .elseif uMsg == WM_COMMAND
    mov xax, wParam
    .if ax == IDOK || ax == IDCANCEL
      invoke EndDialog, hDlg, IDOK
    .endif
    xor eax, eax

  .elseif uMsg == WM_DESTROY
    .if hFindHelpFont != 0
      invoke DeleteObject, hFindHelpFont
      mov hFindHelpFont, 0
    .endif
    xor eax, eax

  .else
    xor eax, eax                                        ;Not handled
  .endif
  ret
FindHelpProc endp

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.Help
; Purpose:    Provide help for this dialog.
; Arguments:  None.
; Return:     Nothing.

Method FindDialog.Help, uses xsi
  SetObject xsi
  invoke DialogBoxParam, hInstance, IDD_DLG_FINDHELP, [xsi].hWnd, offset FindHelpProc, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.Init
; Purpose:    Initialaize a FindDialog object.
; Arguments:  Arg1: -> Owner object (Application).
; Return:     Nothing.

.data
align ALIGN_DATA
FindDlgChildrenInfo label DL_HEADER
DL_HEADER     {DLF_LOAD_MINMAX or DLF_LIMIT_MIN or DLF_LIMIT_MAX_Y} ;NeoGripper: see NdtFrameAttach
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Search Label
DL_CHILD_INFO {{000, 000, 100, 000}}                    ;Search Combo
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Replace Label
DL_CHILD_INFO {{000, 000, 100, 000}}                    ;Replace Combo
DL_CHILD_INFO {{000, 000, 000, 100}}                    ;Group Scope
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Curr File
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Open Files
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Proj Files
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Solution Files
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button All Files
DL_CHILD_INFO {{000, 000, 000, 100}}                    ;Group Options
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Checkbox Match Case
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Checkbox Whole Word
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Checkbox Use RegEx
DL_CHILD_INFO {{000, 000, 000, 100}}                    ;Group Direction
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Down
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button Up
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Radio button All
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;Search button
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;Replace button
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;Replace All button
DL_CHILD_INFO {{100, 100, 000, 000}}                    ;Help button
DL_CHILD_INFO {{100, 100, 000, 000}}                    ;Cancel button

.code
Method FindDialog.Init, uses xbx xsi, pOwner:POINTER
  SetObject xsi
  mov xbx, pOwner
  ACall xsi.Init, pOwner, [xbx].$Obj(Application).hWnd, IDD_DLG_FIND, addr [xbx].$Obj(Application).hActiveMlsDlg

  c2m [xsi].pDynamicLayout, offset FindDlgChildrenInfo, xcx

  OCall [xsi].FindStrings::%StrCollection.Init, xsi, 20, 20, COL_MAX_CAPACITY
  OCall [xsi].ReplStrings::%StrCollection.Init, xsi, 20, 20, COL_MAX_CAPACITY
  OCall [xsi].EditorWndHandles::XWCollection.Init, xsi, 20, 20, COL_MAX_CAPACITY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FindFitGroups
; Purpose:    Make the groups "Scope", "Options" and "Direction" of the Find dialog as wide as their
;             texts in the ADE language, so that no check box covers the border of its group.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.
; Note:       The positions are changed in FindDlgChildrenInfo, the dynamic layout then moves the
;             controls. Call it after AppTrDialog.

.const
align 4
FindFitIds          DWORD     IDC_GRP_SCOPE             ;Entries 4 to 17 of FindDlgChildrenInfo
                    DWORD     IDC_RBN_CURRFILE, IDC_RBN_OPENFILES, IDC_RBN_PROJFILES
                    DWORD     IDC_RBN_SLNFILES, IDC_RBN_ALLFILES
                    DWORD     IDC_GRP_OPTIONS
                    DWORD     IDC_CHK_MATCHCASE, IDC_CHK_WHOLEWORD, IDC_CHK_USEREGEX
                    DWORD     IDC_GRP_DIRECTION
                    DWORD     IDC_RBN_DOWN, IDC_RBN_UP, IDC_RBN_ALL
FIND_FIT_FIRST      equ       4
FIND_FIT_LAST       equ       17
FIND_FIT_COMBO1     equ       1
FIND_FIT_COMBO2     equ       3
FIND_FIT_BUTTON     equ       18                        ;First and last button on the right side
FIND_FIT_LASTBTN    equ       22

.code
FindFitGroups proc uses xbx xdi xsi hDlg:HWND
  local pGroup:POINTER, sdGroupWidth:SDWORD, sdShift:SDWORD, TextSize:POINT, WRect:RECT

  m2z sdShift                                           ;Sum of the changes of the groups at the left side
  m2z pGroup
  m2z sdGroupWidth
  lea xdi, FindDlgChildrenInfo
  add xdi, sizeof(DL_HEADER) + FIND_FIT_FIRST*sizeof(DL_CHILD_INFO)
  mov ebx, FIND_FIT_FIRST
  .while ebx <= FIND_FIT_LAST + 1
    m2z TextSize.x
    .if ebx <= FIND_FIT_LAST
      lea xcx, FindFitIds
      mov eax, DWORD ptr [xcx + sizeof(DWORD)*xbx - FIND_FIT_FIRST*sizeof(DWORD)]
      invoke GetDlgItem, hDlg, eax
      .if xax != 0
        invoke GetWindowLongPtr, xax, GWLP_USERDATA
      .endif
      mov xsi, xax                                      ;xsi -> Neo control
    .endif

    .if ebx == FIND_FIT_FIRST || ebx == 10 || ebx == 14 || ebx == FIND_FIT_LAST + 1
      ;The previous group is complete
      mov xdx, pGroup
      .if xdx != NULL
        mov eax, sdGroupWidth
        mov ecx, eax
        sub ecx, [xdx].DL_CHILD_INFO.PositionInfo.right ;Width
        mov [xdx].DL_CHILD_INFO.PositionInfo.right, eax
        add sdShift, ecx
      .endif
      .break .if ebx == FIND_FIT_LAST + 1
      mov pGroup, xdi
      mov eax, sdShift
      add [xdi].DL_CHILD_INFO.PositionInfo.left, eax
      .if xsi != NULL
        OCall xsi::NeoControl.GetLabelSize, addr TextSize
      .endif
      invoke AdeScale, 18                               ;Space around the title
      add eax, TextSize.x
      mov sdGroupWidth, eax
    .else
      mov eax, sdShift
      add [xdi].DL_CHILD_INFO.PositionInfo.left, eax
      .if xsi != NULL
        OCall xsi::NeoControl.GetIdealSize, addr TextSize
        m2m [xdi].DL_CHILD_INFO.PositionInfo.right, TextSize.x, eax
      .endif
      invoke AdeScale, 6                                ;Space to the border of the group
      add eax, [xdi].DL_CHILD_INFO.PositionInfo.right
      add eax, [xdi].DL_CHILD_INFO.PositionInfo.left
      mov xdx, pGroup
      sub eax, [xdx].DL_CHILD_INFO.PositionInfo.left
      .if SDWORD ptr eax > sdGroupWidth
        mov sdGroupWidth, eax
      .endif
    .endif
    add xdi, sizeof(DL_CHILD_INFO)
    inc ebx
  .endw

  ;Comboboxes, buttons and dialog
  lea xdi, FindDlgChildrenInfo
  mov eax, sdShift
  add [xdi].DL_HEADER.IniSize.x, eax
  add [xdi].DL_HEADER.MinSize.x, eax
  add [xdi].DL_HEADER.MaxSize.x, eax
  add xdi, sizeof(DL_HEADER)
  add [xdi + FIND_FIT_COMBO1*sizeof(DL_CHILD_INFO)].DL_CHILD_INFO.PositionInfo.right, eax
  add [xdi + FIND_FIT_COMBO2*sizeof(DL_CHILD_INFO)].DL_CHILD_INFO.PositionInfo.right, eax
  add xdi, FIND_FIT_BUTTON*sizeof(DL_CHILD_INFO)
  mov ebx, FIND_FIT_BUTTON
  .while ebx <= FIND_FIT_LASTBTN
    mov eax, sdShift
    add [xdi].DL_CHILD_INFO.PositionInfo.left, eax
    add xdi, sizeof(DL_CHILD_INFO)
    inc ebx
  .endw
  invoke GetWindowRect, hDlg, addr WRect
  mov eax, WRect.right
  sub eax, WRect.left
  add eax, sdShift
  mov WRect.right, eax                                  ;Width
  mov eax, WRect.bottom
  sub eax, WRect.top
  mov WRect.bottom, eax                                 ;Height
  invoke SetWindowPos, hDlg, NULL, 0, 0, WRect.right, WRect.bottom, \
                       SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  invoke GetClientRect, hDlg, addr WRect                ;Also if the width is the same as before
  mov eax, WRect.bottom
  shl eax, 16
  or eax, WRect.right
  invoke SendMessage, hDlg, WM_SIZE, SIZE_RESTORED, xax
  invoke InvalidateRect, hDlg, NULL, TRUE
  ret
FindFitGroups endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FindTrimRows
; Purpose:    Same space around the marks in the dynamic layout as NdtFitProc gives the check boxes.
; Arguments:  None.
; Return:     Nothing.
; Note:       Call it once after InitWindow.

FindTrimRows proc uses xbx xdi
  lea xdi, FindDlgChildrenInfo
  add xdi, sizeof(DL_HEADER) + FIND_FIT_FIRST*sizeof(DL_CHILD_INFO)
  mov ebx, FIND_FIT_FIRST
  .while ebx <= FIND_FIT_LAST
    .if ebx != FIND_FIT_FIRST && ebx != 10 && ebx != 14 ;Not the groups
      invoke AdeScale, 1
      add [xdi].DL_CHILD_INFO.PositionInfo.top, eax
      shl eax, 1
      sub [xdi].DL_CHILD_INFO.PositionInfo.bottom, eax  ;Height
    .endif
    add xdi, sizeof(DL_CHILD_INFO)
    inc ebx
  .endw
  ret
FindTrimRows endp

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnActivate
; Purpose:    Event procedure for WM_ACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method FindDialog.OnActivate, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cBuffer[2024]:CHR, hComboBox:HWND

  ANNOTATION use:wParam lParam

  SetObject xsi
  ACall xsi.OnActivate, wParam, lParam
  .if dFindBusy != FALSE                                ;Focus moved by Find, not by the user
    xor eax, eax
    ExitMethod
  .endif
  ;The dialog is created hidden at startup (Application.Init). The default focus of
  ;  WM_INITDIALOG activates it there; the posted WM_NEXTDLGCTL below would then activate the
  ;  invisible dialog again after the main window was shown: ADE inactive, keys lost.
  ;  The main window is shown only at the end of Application.Init, so its visibility tells the
  ;  startup activation apart. The dialog itself can not be checked: on Ctrl+F the hidden dialog
  ;  receives WM_ACTIVATE inside ShowWindow, before WS_VISIBLE is set, and the selection would
  ;  never be taken over.
  mov xax, [xsi].pOwner
  invoke IsWindowVisible, [xax].$Obj(Application).hWnd
  .if eax == FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov xax, wParam
  .if ax != WA_INACTIVE                                 ;If any form of activation

    invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
    invoke EnableWindow, xax, [xsi].dContinue

    mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_FIND)

    ;Find the active editor
    mov xax, [xsi].pOwner
    mov xcx, [xax].$Obj(Application).pClientWnd
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      ;While a search is running, the selection is its last match: writing it to the ComboBox would
      ;  replace the pattern (regular expression) and restart the search (CBN_EDITCHANGE)
      .if eax == ADE_EditorID && [xsi].dContinue != FALSE
        mov xcx, [xbx].$Obj(Editor).hWnd
        .if xcx == [xsi].hEditor
          mov xcx, [xbx].$Obj(Editor).pFocusedView
          .if xcx != NULL
            mov edx, [xcx].$Obj(EditorView).CaretLocation.dLineIndex
            mov ecx, [xcx].$Obj(EditorView).CaretLocation.dCharIndex
            .if edx == [xsi].LastCaret.dLineIndex && ecx == [xsi].LastCaret.dCharIndex
              xor eax, eax
            .endif
          .endif
        .endif
      .endif
      .if eax == ADE_EditorID
        ;If something is selected, write it to the ComboBox
        mov xax, [xbx].$Obj(Editor).SelectionRange.SELRANGE.pBegSelInfo
        mov xcx, [xbx].$Obj(Editor).SelectionRange.SELRANGE.pEndSelInfo
        .if xax != NULL && xcx != NULL
          mov edx, [xax].LOCATION.dLineIndex
          ;Only if the selection is on the same line!
          .if edx == [xcx].LOCATION.dLineIndex
            .if edx < [xbx].$Obj(Editor).Lines.dCount
              OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edx
              mov xdx, [xax].$Obj(EditorLine).pBuffer
              mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
              mov edi, [xcx].LOCATION.dCharIndex
              lea xdx, [xdx + xdi*sizeof(CHR)]          ;xdx -> Selection begin
              mov xcx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
              mov ebx, [xax].$Obj(EditorLine).dLength
              mov eax, [xcx].LOCATION.dCharIndex
              .if eax == -1
                mov eax, ebx
              .endif
              sub eax, edi                              ;eax = char count
              .if SDWORD ptr eax > 0
                .if eax > lengthof(cBuffer) - 1
                  mov eax, lengthof(cBuffer) - 1        ;Don't overflow the buffer
                .endif
                invoke StrCCopy, addr cBuffer, xdx, eax
                invoke SendMessage, hComboBox, WM_SETTEXT, 0, addr cBuffer
              .endif
            .endif
          .endif
        .endif
      .endif
    .endif
    invoke SendMessage, hComboBox, CB_SETEDITSEL, 0, 0FFFF0000h   ;Select complete content
    ;Always focus on the ComboBox. A direct SetFocus is undone by the dialog manager, which restores
    ;  the control that had the focus when the dialog was deactivated (e.g. the Cancel button).
    ;  Posted, WM_NEXTDLGCTL is processed after the default activation processing.
    ;  Not on a mouse activation: the clicked control already has the focus and the mouse capture;
    ;  moving the focus away before WM_LBUTTONUP cancels the click (e.g. the Find button would
    ;  need a second click).
    mov xax, wParam
    .if ax != WA_CLICKACTIVE
      invoke PostMessage, [xsi].hWnd, WM_NEXTDLGCTL, hComboBox, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method FindDialog.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cMessage[1024]:CHR

  ANNOTATION use:wParam lParam

  SetObject xsi
  LoWord(wParam)
  .if ax == IDC_BTN_HELP
    OCall xsi.Help
  .elseif ax == IDCANCEL
    mov [xsi].dContinue, FALSE
    invoke ShowWindow, [xsi].hWnd, SW_HIDE
  .elseif ax != IDOK && ax != IDC_BTN_REPLACE && ax != IDC_BTN_REPLACEALL
    ;Any change on dialog controls will prevent further processing.
    .if ax == IDC_CBO_FIND || ax == IDC_CBO_REPLACE
      mov xax, wParam
      shr eax, 16
      .if ax != CBN_SELCHANGE && ax != CBN_EDITCHANGE   ;Only this ComboBox messages will reset the search
        ExitMethod
      .endif
    .endif

    ;Manage the Direction radiobuttons according to the file Scope
    .if ax == IDC_RBN_CURRFILE || ax == IDC_RBN_OPENFILES || \
        ax == IDC_RBN_PROJFILES || ax == IDC_RBN_SLNFILES || ax == IDC_RBN_ALLFILES
      mov [xsi].dSavedScope, -1                         ;The user has chosen => no auto restore
      OCall xsi.UpdateDirectionCtls
    .endif

    mov [xsi].dContinue, FALSE                          ;Set initial condition
    invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
    invoke EnableWindow, xax, FALSE

  .else
      LoWord(wParam)
      .if ax == IDOK                                    ;Find Button
        OCall xsi.Find
        .if dFindAbort != FALSE
          invoke AppMsgBox, [xsi].hWnd, MSG_FIND_ABORTED, NULL, MB_OK or MB_ICONWARNING
        .elseif eax == FALSE
          invoke AppMsgBox, [xsi].hWnd, MSG_NO_MORE_FOUND, NULL, MB_OK or MB_ICONINFORMATION
        .endif

      .elseif ax == IDC_BTN_REPLACE
        OCall xsi.Replace
        .if eax == FALSE
          invoke AppMsgBox, [xsi].hWnd, MSG_NO_MORE_REPLACED, NULL, MB_OK or MB_ICONINFORMATION
        .endif

      .elseif ax == IDC_BTN_REPLACEALL
        OCall xsi.ReplaceAll
        .if dFindAbort != FALSE
          lea xbx, cMessage
          WriteF xbx, "¦UD", eax                  ;Number for %1
          invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONWARNING, MSG_REPL_ABORTED, addr cMessage, NULL, NULL
        .elseif eax == 0
          invoke AppMsgBox, [xsi].hWnd, MSG_NO_MORE_REPLACED, NULL, MB_OK or MB_ICONINFORMATION
        .else
          lea xbx, cMessage
          WriteF xbx, "¦UD", eax                  ;Number for %1
          invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONINFORMATION, MSG_N_REPLACED, addr cMessage, NULL, NULL
        .endif
      .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method FindDialog.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, DWLP_USER, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnUpdateScope
; Purpose:    Event procedure for WM_FDLG_UPDATESCOPE message.
;             "Current file" and "Open files" are only enabled if at least one Editor is open.
;             If one of them was selected when the last Editor was closed, "Project files" is
;             selected and the previous choice is restored as soon as an Editor is opened again.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method FindDialog.OnUpdateScope, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dEditorCount:DWORD

  ANNOTATION use:wParam lParam

  SetObject xsi
  .if [xsi].hWnd != 0
    ;Count the open Editors
    mov dEditorCount, 0
    mov xax, [xsi].pOwner
    mov xcx, [xax].$Obj(Application).pClientWnd
    invoke EnumChildWindows, [xcx].$Obj(ClientWnd).hWnd, offset CountEditorWnd, addr dEditorCount
    xor ebx, ebx
    .if dEditorCount != 0
      inc ebx                                           ;ebx = TRUE if Editors are open
    .endif

    invoke GetDlgItem, [xsi].hWnd, IDC_RBN_CURRFILE
    invoke EnableWindow, xax, ebx
    invoke GetDlgItem, [xsi].hWnd, IDC_RBN_OPENFILES
    invoke EnableWindow, xax, ebx

    .if ebx == FALSE
      ;No Editor => leave a scope that needs one
      invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_CURRFILE
      mov ecx, FDS_CURRENT_FILE
      .if eax != BST_CHECKED
        invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_OPENFILES
        mov ecx, FDS_OPEN_FILES
      .endif
      .if eax == BST_CHECKED
        mov [xsi].dSavedScope, ecx                      ;Remember it for the restore
        mov [xsi].Choices.dScope, FDS_PROJECT_FILES
        OCall xsi.SetScopeRadio, FDS_PROJECT_FILES
        OCall xsi.UpdateDirectionCtls
        mov [xsi].dContinue, FALSE                      ;A running search is no longer valid
        invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
        invoke EnableWindow, xax, FALSE
      .endif
    .else
      ;Editors open again => restore the automatically changed scope,
      ;but not while a search is running (a project search opens Editors itself)
      .if [xsi].dSavedScope != -1 && [xsi].dContinue == FALSE
        invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_PROJFILES
        .if eax == BST_CHECKED
          mov eax, [xsi].dSavedScope
          mov [xsi].Choices.dScope, eax
          OCall xsi.SetScopeRadio, eax
          OCall xsi.UpdateDirectionCtls
          mov [xsi].dContinue, FALSE
        .endif
        mov [xsi].dSavedScope, -1
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.UpdateDirectionCtls
; Purpose:    Enable the direction radio buttons only for the "Current file" scope. Otherwise the
;             whole file is searched ("All").
; Arguments:  None.
; Return:     Nothing.

Method FindDialog.UpdateDirectionCtls, uses xbx xsi
  SetObject xsi
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_CURRFILE
  xor ebx, ebx
  .if eax == BST_CHECKED
    inc ebx
  .else
    invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_DOWN, IDC_RBN_ALL, IDC_RBN_ALL
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_RBN_DOWN
  invoke EnableWindow, xax, ebx
  invoke GetDlgItem, [xsi].hWnd, IDC_RBN_UP
  invoke EnableWindow, xax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE to direct the system to set the keyboard focus to the control specified by
;             wParam. Otherwise, it should return FALSE to prevent the system from setting the
;             default keyboard focus.

Method FindDialog.OnInitDialog, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "FindDialog.OnInitDialog"
  SetObject xsi
  OCall xsi.InitWindow
  invoke FindTrimRows
  OCall xsi.CtlsSet
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.Replace
; Purpose:    Replace the editor selection with the content of the replace combobox.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FindDialog.Replace, uses xbx xsi
  local cReplStr[2024]:CHR, hComboBox:HWND, dRetValue:DWORD, dNeedRedrawing:DWORD, dActionGroup:DWORD

  SetObject xsi
  mov dRetValue, FALSE

  OCall xsi.CtlsGet
  mov [xsi].dSavedScope, -1                             ;Scope used for a search => keep it
  ;Read the "Replace" combobox
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_REPLACE)
  lea xbx, cReplStr
  invoke SendMessage, hComboBox, WM_GETTEXT, lengthof(cReplStr), xbx
  invoke SendMessage, hComboBox, CB_FINDSTRINGEXACT, -1, xbx
  .if eax == CB_ERR
    invoke SendMessage, hComboBox, CB_INSERTSTRING, 0, xbx
  .endif

  .if [xsi].dContinue != FALSE && [xsi].hEditor != 0    ;Only after a successful Find
    invoke SendMessage, [xsi].hEditor, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .if eax == ADE_EditorID
        mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
        OCall xbx::Editor.CreateSelAction, dActionGroup
        OCall xsi.ReplaceSelection, xbx, addr cReplStr, dActionGroup
        mov dNeedRedrawing, eax
        .if eax == FALSE
          invoke AppMsgBox, [xsi].hWnd, MSG_NOTHING_SELECTED, NULL, MB_OK or MB_ICONINFORMATION
        .endif
        OCall xsi.Find                                  ;Select the next match
        mov dRetValue, eax
        .if dNeedRedrawing != FALSE
          invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
        .endif
      .endif
    .endif
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.ReplaceSelection
; Purpose:    Replace the selection (a match) and continue the search after the inserted text.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> Replacement string.
;             Arg3: Action group.
; Return:     eax = TRUE if replaced, otherwise FALSE.
; Note:       Without the adjustment of SrchBeg, the next search starts at the old end of the match.
;             If the replacement has a different length, matches are skipped or found inside the
;             inserted text (e.g. "a" => "aa" never ends with Replace All).

Method FindDialog.ReplaceSelection, uses xbx xdi xsi, pEditor:$ObjPtr(Editor), pReplStr:PSTRING, \
                                                      dActionGroup:DWORD
  local BegLoc:LOCATION, pRepl:PSTRING

  SetObject xsi
  mov xbx, pEditor
  xor edi, edi
  m2m pRepl, pReplStr, xax
  mov xax, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
  .if xax != NULL && [xbx].$Obj(Editor).SelectionRange.pEndSelInfo != NULL
    s2s BegLoc, LOCATION ptr [xax], xcx, xdx            ;Begin of the replaced text
    .ifBitSet [xsi].Choices.dOptions, FDO_USE_REGEX
      ;$1, \1 ... => groups of the match (its line is still unchanged)
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, BegLoc.dLineIndex
      .if xax != NULL
        invoke RxExpand, offset cRxRepl, lengthof cRxRepl, pReplStr, [xax].$Obj(EditorLine).pBuffer
        mov xax, offset cRxRepl
        mov pRepl, xax
      .endif
    .endif
    OCall xbx::Editor.SelectionReplace, pRepl, dActionGroup
    .if eax != FALSE
      mov edi, TRUE
      m2m [xsi].SrchBeg.dLineIndex, BegLoc.dLineIndex, eax
      .if [xsi].Choices.dDirection == FDD_UP
        mov eax, BegLoc.dCharIndex                      ;Continue before the inserted text
      .else
        invoke StrLength, pRepl
        add eax, BegLoc.dCharIndex                      ;Continue after the inserted text
      .endif
      mov [xsi].SrchBeg.dCharIndex, eax
      OCall xsi.StoreCaret, xbx                         ;Caret moved by the replacement, not the user
    .endif
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.ReplaceAll
; Purpose:    Replace all occurrences with the content of the replace combobox.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FindDialog.ReplaceAll, uses xbx xdi xsi
  local cFindStr[2024]:CHR, cReplStr[2024]:CHR, hComboBox:HWND
  local dTotalReplCounter:DWORD, hFileItem:HTREEITEM, dWasOpen:DWORD
  local hScope:HTREEITEM, pItemFile:PSTRING

  SetObject xsi
  mov dTotalReplCounter, 0
  invoke FindAbortStart                                 ;Esc aborts a long operation

  ;Read the Find combobox
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_FIND)
  lea xbx, cFindStr
  invoke SendMessage, hComboBox, WM_GETTEXT, lengthof(cFindStr), xbx
  invoke SendMessage, hComboBox, CB_FINDSTRINGEXACT, -1, xbx
  .if eax == CB_ERR && cFindStr != 0
    invoke SendMessage, hComboBox, CB_INSERTSTRING, 0, xbx
  .endif

  ;Read the Replace combobox
  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_REPLACE)
  lea xbx, cReplStr
  invoke SendMessage, hComboBox, WM_GETTEXT, lengthof(cReplStr), xbx
  invoke SendMessage, hComboBox, CB_FINDSTRINGEXACT, -1, xbx
  .if eax == CB_ERR
    invoke SendMessage, hComboBox, CB_INSERTSTRING, 0, xbx
  .endif

  OCall xsi.CtlsGet
  mov [xsi].dSavedScope, -1                             ;Scope used for a search => keep it
  mov [xsi].dContinue, FALSE                            ;A running Find sequence is no longer valid
  .if cFindStr == 0
    jmp @@Exit                                          ;Nothing to search for
  .endif

  .if [xsi].Choices.dScope == FDS_CURRENT_FILE
    mov xax, [xsi].pOwner
    mov xcx, [xax].$Obj(Application).pClientWnd
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xbx, xax
        invoke GetObjectID, xbx
        .if eax == ADE_EditorID
          OCall xsi.ReplaceAllIn, xbx, addr cFindStr, addr cReplStr
          mov dTotalReplCounter, eax
          .if eax != 0
            invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
          .endif
        .endif
      .endif
    .endif

  .endif

  .if [xsi].Choices.dScope == FDS_OPEN_FILES || [xsi].Choices.dScope == FDS_ALL_FILES
    mov xax, [xsi].pOwner
    mov xbx, [xax].$Obj(Application).pClientWnd
    OCall [xsi].EditorWndHandles::XWCollection.DisposeAll
    invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, offset CaptureEditorWndHandle, xsi

    .while [xsi].EditorWndHandles.dCount != 0
      invoke FindAbortCheck
      .break .if eax != FALSE                           ;Aborted
      OCall [xsi].EditorWndHandles::XWCollection.ItemAt, 0   ;Get the first Editor in the collection
      invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xbx, xax
        invoke GetObjectID, xbx
        .if eax == ADE_EditorID
          OCall xsi.ReplaceAllIn, xbx, addr cFindStr, addr cReplStr
          .if eax != 0
            add dTotalReplCounter, eax
            invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
          .endif
        .endif
      .endif
      OCall [xsi].EditorWndHandles::XWCollection.DeleteAt, 0
    .endw
  .endif

  .if ([xsi].Choices.dScope == FDS_PROJECT_FILES || [xsi].Choices.dScope == FDS_SOLUTION_FILES || \
      [xsi].Choices.dScope == FDS_ALL_FILES) && dFindAbort == FALSE
    ;Open every file of the current project or of the solution (hidden), replace and keep the
    ;  changed files open for saving. "All files": open editors were already processed above.
    mov xbx, [xsi].pOwner                               ;xbx -> Application
    .if [xsi].Choices.dScope == FDS_PROJECT_FILES
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetCaretProject
    .else
      invoke SendMessage, [xbx].$Obj(Application).SlnMgr.TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .endif
    mov hScope, xax
    .if xax != 0
      invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_SETREDRAW, FALSE, 0
      OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, hScope, hScope
      .while xax != 0
        mov hFileItem, xax
        invoke FindAbortCheck
        .break .if eax != FALSE                         ;Aborted
        OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetItemFullFileName, hFileItem
        mov pItemFile, xax
        invoke FindSkipFile, xbx, pItemFile
        .if eax != FALSE                                ;Binary file => continue with the next file
          xor edi, edi
          mov dWasOpen, FALSE
        .else
          OCall xbx::Application.LaunchEditor, pItemFile, SW_HIDE
          mov xdi, xax                                  ;xdi -> Editor
          mov dWasOpen, ecx                             ;TRUE if the Editor was already open
        .endif
        .if pItemFile != NULL
          invoke StrDispose, pItemFile
        .endif
        .if dWasOpen != FALSE && [xsi].Choices.dScope == FDS_ALL_FILES
          xor edi, edi                                  ;Already processed as an open file
        .endif
        .if xdi != NULL
          OCall xsi.ReplaceAllIn, xdi, addr cFindStr, addr cReplStr
          .if eax != 0
            add dTotalReplCounter, eax
            invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
          .elseif dWasOpen == FALSE
            invoke SendMessage, [xdi].$Obj(Editor).hWnd, WM_CLOSE, 0, 0   ;Unchanged => close
          .endif
        .endif
        OCall [xbx].$Obj(Application).SlnMgr::SolutionManager.GetNextFileItem, hFileItem, hScope
      .endw
      invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_SETREDRAW, TRUE, 0
      invoke RedrawWindow, [xbx].$Obj(Application).hWnd, NULL, 0, \
                           RDW_ERASE or RDW_FRAME or RDW_INVALIDATE or RDW_ALLCHILDREN
    .endif
  .endif

@@Exit:
  invoke GetDlgItem, [xsi].hWnd, IDC_BTN_REPLACE
  invoke EnableWindow, xax, FALSE
  mov eax, dTotalReplCounter
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.ReplaceAllIn
; Purpose:    Replace all matches in an Editor (one Undo step).
; Arguments:  Arg1: -> Editor.
;             Arg2: -> String to find.
;             Arg3: -> Replacement string.
; Return:     eax = Number of replacements.

Method FindDialog.ReplaceAllIn, uses xbx xsi, pEditor:$ObjPtr(Editor), pFindStr:PSTRING, pReplStr:PSTRING
  local dCount:DWORD, dActionGroup:DWORD

  SetObject xsi
  mov xbx, pEditor
  mov dCount, 0
  OCall xsi.FindFirstMatch, xbx, pFindStr
  .if eax != FALSE
    mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
    OCall xbx::Editor.CreateSelAction, dActionGroup
    .repeat
      OCall xsi.ReplaceSelection, xbx, pReplStr, dActionGroup
      .break .if eax == FALSE
      inc dCount
      OCall xsi.FindNextMatch, xbx, pFindStr
    .until eax == FALSE
  .endif
  mov eax, dCount
MethodEnd
