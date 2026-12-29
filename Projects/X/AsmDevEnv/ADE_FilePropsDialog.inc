; ==================================================================================================
; Title:      ADE_FilePropsDialog.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm file properties dialog implementation (file, command and script items of the
;             SolutionManager).
; ==================================================================================================


IDD_DLG_FILEPROPS               equ 4000
IDC_STC_DISPNAME                equ 1001
IDC_EDT_DISPNAME                equ 1002
IDC_STC_FILENAME                equ 1003
IDC_EDT_FILENAME                equ 1004
IDC_BTN_SEARCHFILE              equ 1005
IDC_STC_ACTION                  equ 1006
IDC_CBO_ACTION                  equ 1007
IDC_STC_KEY                     equ 1008
IDC_HKY_KEY                     equ 1009                  ;Key that launches the item (ADE_Keys.inc)
IDC_BTN_OK                      equ 1
IDC_BTN_CANCEL                  equ 2

; ==================================================================================================
; FilePropsDialog implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     FilePropsDialog.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method FilePropsDialog.CtlsGet, uses xbx xdi xsi
  local cBuffer[4096]:CHR, Item:TVITEM

  SetObject xsi
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).SlnMgr               ;xbx -> SolutionManager
  m2m Item.hItem, [xsi].hItem, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
  mov Item.lParam, 0
  invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
  mov xdi, Item.lParam
  .if xdi == NULL
    ExitMethod                                          ;Item no longer exists
  .endif

  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_DISPNAME, addr cBuffer, lengthof cBuffer
  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDispName, addr cBuffer

  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_FILENAME, addr cBuffer, lengthof cBuffer
  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pFileName, addr cBuffer
  mov xcx, [xbx].$Obj(SolutionManager).pOwner
  OCall xcx::Application.RequestOpenMarks              ;The file may be open now

  mov Item.mask_, TVIF_HANDLE or TVIF_TEXT or TVIF_IMAGE or TVIF_SELECTEDIMAGE or TVIF_PARAM
  invoke StrLength, [xdi].PROJECTITEM.pDispName
  mov Item.cchTextMax, eax
  m2m Item.pszText, [xdi].PROJECTITEM.pDispName, xdx
  invoke GetDlgItem, [xsi].hWnd, IDC_CBO_ACTION
  invoke SendMessage, xax, CB_GETCURSEL, 0, 0
  .if eax == 1
    mov [xdi].PROJECTITEM.dType, PIT_COMMAND
    mov Item.iImage, ICON_INDEX_CMD
    mov Item.iSelectedImage, ICON_INDEX_CMD
  .elseif eax == 2
    mov [xdi].PROJECTITEM.dType, PIT_SCRIPT
    mov Item.iImage, ICON_INDEX_SCP
    mov Item.iSelectedImage, ICON_INDEX_SCP
  .else
    mov [xdi].PROJECTITEM.dType, PIT_FILE
    mov Item.iImage, ICON_INDEX_FILE
    mov Item.iSelectedImage, ICON_INDEX_FILE
  .endif

  invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
  .if [xdi].PROJECTITEM.dType == PIT_COMMAND
    invoke SlnCmdIcon, xbx, [xsi].hItem                 ;Associated icon of the (new) file
  .endif

  ;Key (checked by OnCommand before)
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_HKY_KEY, HKM_GETHOTKEY, 0, 0
  invoke KeyItemFromHotKey, eax
  mov [xdi].PROJECTITEM.dItemKey, eax
  invoke KeyItemsUpdate                                 ;Accelerators

  ;The item belongs to a project => that project is changed, not the solution
  OCall xbx::SolutionManager.MarkDirty, [xsi].hItem
  OCall xbx::SolutionManager.UpdateGui                 ;Enables Project > Save
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FilePropsDialog.CtlsSet
; Purpose:    Set the controls of the setup dialog.
; Arguments:  None.
; Return:     eax = This procedure should return TRUE to direct Windows to set the keyboard focus to
;                   the control specified by hwndFocus. Otherwise, it should return FALSE to prevent
;                   Windows from setting the default keyboard focus.

Method FilePropsDialog.CtlsSet, uses xbx xdi xsi
  local Item:TVITEM, hComboBox:HWND

  SetObject xsi
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).SlnMgr              ;xbx -> SolutionManager
  m2m Item.hItem, [xsi].hItem, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
  mov Item.lParam, 0
  invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
  mov xdi, Item.lParam
  .if xdi == NULL
    xor eax, eax                                        ;Item no longer exists
    ExitMethod
  .endif

  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_DISPNAME, [xdi].PROJECTITEM.pDispName
  invoke AppTrStr, $OfsCStrW("Enter a new display name")
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_EDT_DISPNAME, EM_SETCUEBANNER, FALSE, xax

  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_FILENAME, [xdi].PROJECTITEM.pFileName
  invoke AppTrStr, $OfsCStrW("Enter a file name or use the button on the right")
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_EDT_FILENAME, EM_SETCUEBANNER, FALSE, xax

  mov hComboBox, $invoke(GetDlgItem, [xsi].hWnd, IDC_CBO_ACTION)
  invoke SendMessage, hComboBox, CB_RESETCONTENT, 0, 0
  invoke AppTrStr, $OfsCStr("Open file in Editor")
  invoke SendMessage, hComboBox, CB_ADDSTRING, 0, xax
  invoke AppTrStr, $OfsCStr("Shell execute")
  invoke SendMessage, hComboBox, CB_ADDSTRING, 0, xax
  invoke AppTrStr, $OfsCStr("Execute script")
  invoke SendMessage, hComboBox, CB_ADDSTRING, 0, xax
  .if [xdi].PROJECTITEM.dType == PIT_FILE
    xor eax, eax
  .elseif [xdi].PROJECTITEM.dType == PIT_COMMAND
    mov eax, 1
  .elseif [xdi].PROJECTITEM.dType == PIT_SCRIPT
    mov eax, 2
  .else
    mov eax, -1
  .endif
  invoke SendMessage, hComboBox, CB_SETCURSEL, eax, 0

  invoke KeyItemToHotKey, [xdi].PROJECTITEM.dItemKey
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_HKY_KEY, HKM_SETHOTKEY, eax, 0
  invoke AppTrDialog, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FilePropsDialog.GetFileName
; Purpose:    Show a file open dialog and set the IDC_EDT_FILENAME control.
; Arguments:  None.
; Return:     Nothing.
; Note:       The dialog starts in the directory of the project the item belongs to. The selected
;             file is stored relative to that directory if possible (same rule as SolutionManager.FileAdd).

Method FilePropsDialog.GetFileName, uses xbx xsi
  local pIFODlg:POINTER, pISIArr:POINTER, dCount:DWORD, pIShellItem:POINTER, pFileName:POINTER
  local hProject:HTREEITEM, pShownName:PSTRING
  local cProjDir[ADE_PATH_CHARS]:CHR, cRelName[MAX_PATH]:CHR

  SetObject xsi
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).SlnMgr               ;xbx -> SolutionManager

  ;Directory of the project that holds the item
  mov cProjDir, 0
  invoke SlnScopeOf, xbx, [xsi].hItem                   ;Project or solution
  .if xax != 0
    mov hProject, xax
    OCall xbx::SolutionManager.GetProjectBaseDir, hProject, addr cProjDir
  .endif

  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ;Setup dialog functionality
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_SHAREAWARE or FOS_FILEMUSTEXIST or FOS_FORCEFILESYSTEM
    invoke AppFileDlgTexts, pIFODlg, MSG_FD_OPEN_FILE, MSG_FD_OPEN, MSG_FD_SEL_FILE

    ;Start in the project directory
    .if cProjDir != 0
      m2z pIShellItem
      invoke SHCreateItemFromParsingName, addr cProjDir, NULL, offset IID_IShellItem, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIFODlg::IFileOpenDialog.SetDefaultFolder, pIShellItem
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif

    ;Call the dialog
    ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      ;Get result and store it
      m2z pISIArr
      ICall pIFODlg::IFileOpenDialog.GetResults, addr pISIArr
      .if SUCCEEDED(eax) && pISIArr != NULL
        mov dCount, 0
        ICall pISIArr::IShellItemArray.GetCount, addr dCount
        .if dCount > 0
          m2z pIShellItem
          ICall pISIArr::IShellItemArray.GetItemAt, 0, addr pIShellItem
          .if SUCCEEDED(eax) && pIShellItem != NULL
            ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pFileName
            .if SUCCEEDED(eax)
              m2m pShownName, pFileName, xax
              .if cProjDir != 0
                invoke AdePathRelative, addr cRelName, addr cProjDir, FILE_ATTRIBUTE_DIRECTORY, \
                                           pFileName, FILE_ATTRIBUTE_NORMAL
                .if eax != FALSE
                  lea xax, cRelName                     ;E.g. ".\Src\File.asm"
                  mov pShownName, xax
                .endif                                  ;Different drive => full path
              .endif
              invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_FILENAME, pShownName
              invoke CoTaskMemFree, pFileName
            .endif
            ICall pIShellItem::IShellItem.Release
          .endif
        .endif
        ICall pISIArr::IShellItemArray.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release              ;Was missing
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FilePropsDialog.Init
; Purpose:    Initialaize a FilePropsDialog object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Parent window HANDLE.
; Return:     Nothing.

.data
align ALIGN_DATA
FilePropDlgChildrenInfo label DL_HEADER
DL_HEADER     {DLF_LOAD_MINMAX or DLF_LIMIT_MIN or DLF_LIMIT_MAX_Y} ;NeoGripper: see NdtFrameAttach
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;OK Buttom
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Disp name Label
DL_CHILD_INFO {{000, 000, 100, 000}}                    ;Disp name Edit
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;File name Label
DL_CHILD_INFO {{000, 000, 100, 000}}                    ;File name Edit
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;File Search Button
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Action Label
DL_CHILD_INFO {{000, 000, 100, 000}}                    ;Action ComboBox
DL_CHILD_INFO {{100, 000, 000, 000}}                    ;Cancel Button
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Key Label
DL_CHILD_INFO {{000, 000, 000, 000}}                    ;Key HotKey

Method FilePropsDialog.Init, uses xsi, pOwner:POINTER, hParent:HWND, hItem:HTREEITEM
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_DLG_FILEPROPS
  c2m [xsi].pDynamicLayout, offset FilePropDlgChildrenInfo, xcx
  m2m [xsi].hItem, hItem, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FilePropsDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method FilePropsDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use: lParam

  SetObject xsi
  LoWord(wParam)
  .if ax == IDOK
    ;The key must not be used by a command, another item loses it if the user agrees
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_HKY_KEY, HKM_GETHOTKEY, 0, 0
    invoke KeyItemFromHotKey, eax
    invoke KeyItemCheck, [xsi].hWnd, [xsi].hItem, eax
    .if eax == FALSE
      invoke GetDlgItem, [xsi].hWnd, IDC_HKY_KEY
      invoke SetFocus, xax
      xor eax, eax
      ExitMethod                                        ;The dialog stays open
    .endif
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, wParam
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, wParam
  .elseif ax == IDC_BTN_SEARCHFILE
    OCall xsi.GetFileName
  .endif
MethodEnd
