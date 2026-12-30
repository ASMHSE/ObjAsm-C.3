; ==================================================================================================
; Title:      ADE_ItemPropsDialog.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - properties dialog of a project or of the
;             solution (Res\ADE_ItemPropsDlg.rc).
; Notes:      - dMode selects the use: IPD_PROJECT_NEW (empty fields), IPD_PROJECT, IPD_SOLUTION.
;             - The values are exchanged through the transfer buffers of the SolutionManager
;               (pProjName, pProjFileName, pProjDirPath, pProjDescription). ProjectCreateNew,
;               ProjectPropsGet/Set and SolutionPropsGet/Set fill or apply them.
;             - The solution has no directory path: the field is disabled.
;             - The file name field shows only the name with its extension. A name without a
;               folder stays in the folder of the file (a new project: in its directory path).
;               A missing extension (.adeprj, .adesln) is added when the dialog is closed with OK.
; ==================================================================================================


IDD_DLG_ITEMPROPS               equ 3000
IDC_STC_DISPNAME                equ 1001
IDC_EDT_DISPNAME                equ 1002
IDC_STC_FILENAME                equ 1003
IDC_EDT_FILENAME                equ 1004
IDC_STC_DIRPATH                 equ 1005
IDC_EDT_DIRPATH                 equ 1006
IDC_BTN_SEARCHDIR               equ 1007
IDC_STC_DESC                    equ 1008
IDC_EDT_DESC                    equ 1009
IDC_BTN_OK                      equ 1
IDC_BTN_CANCEL                  equ 2


; ==================================================================================================
; ItemPropsDialog implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     ItemPropsDialog.CtlsGet
; Purpose:    Read the controls into the transfer buffers of the SolutionManager.
; Arguments:  None.
; Return:     eax = TRUE.

Method ItemPropsDialog.CtlsGet, uses xbx xsi
  local cBuffer[4096]:CHR, pFileExt:PSTRING

  SetObject xsi
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).SlnMgr
  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_DISPNAME, addr cBuffer, lengthof cBuffer
  invoke StrReplaceWithCopy, addr [xbx].$Obj(SolutionManager).pProjName, addr cBuffer
  ;File name: only the name is shown (CtlsSet). Unchanged => the full name stays as it is.
  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_FILENAME, addr cBuffer, lengthof cBuffer
  mov eax, 1
  .if [xsi].dMode != IPD_PROJECT_NEW && [xbx].$Obj(SolutionManager).pProjFileName != NULL
    invoke PathFindFileName, [xbx].$Obj(SolutionManager).pProjFileName
    mov xcx, xax
    invoke StrComp, xcx, addr cBuffer
  .endif
  .if eax != 0
    invoke AdePathExpand, addr cBuffer, addr cBuffer, ADE_PATH_CHARS   ;$(ObjAsmDir), %Name%
    .if cBuffer != 0                                    ;Empty: ProjectCreateNew uses <name>.adeprj
      c2m pFileExt, $OfsCStr(".adeprj"), xax
      .if [xsi].dMode == IPD_SOLUTION
        c2m pFileExt, $OfsCStr(".adesln"), xax
      .endif
      invoke PrjAddExtension, addr cBuffer, pFileExt    ;"Test2" => "Test2.adeprj"
    .endif
    invoke StrReplaceWithCopy, addr [xbx].$Obj(SolutionManager).pProjFileName, addr cBuffer
  .endif
  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_DIRPATH, addr cBuffer, lengthof cBuffer
  invoke StrReplaceWithCopy, addr [xbx].$Obj(SolutionManager).pProjDirPath, addr cBuffer
  invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_DESC, addr cBuffer, lengthof cBuffer
  invoke StrReplaceWithCopy, addr [xbx].$Obj(SolutionManager).pProjDescription, addr cBuffer
  mov xbx, [xsi].pOwner
  mov xcx, [xbx].$Obj(Application).pClientWnd
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  OCall xbx::Application.ManageGuiCmds, xax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ItemPropsDialog.CtlsSet
; Purpose:    Set the controls of the dialog.
; Arguments:  None.
; Return:     eax = TRUE to set the keyboard focus to the default control.

Method ItemPropsDialog.CtlsSet, uses xbx xsi
  local pName:PSTRING, pFileName:PSTRING, pDirPath:PSTRING, pDesc:PSTRING
  local pTitle:POINTER, pCueName:POINTER, pCueFile:POINTER

  SetObject xsi
  mov xax, [xsi].pOwner
  lea xbx, [xax].$Obj(Application).SlnMgr
  .if [xsi].dMode == IPD_PROJECT_NEW
    ;A new project starts with empty fields. ProjectCreateNew applies the defaults.
    m2z pName
    m2z pFileName
    m2z pDirPath
    m2z pDesc
  .else
    m2m pName,     [xbx].$Obj(SolutionManager).pProjName, xax
    m2m pFileName, [xbx].$Obj(SolutionManager).pProjFileName, xax
    m2m pDirPath,  [xbx].$Obj(SolutionManager).pProjDirPath, xax
    m2m pDesc,     [xbx].$Obj(SolutionManager).pProjDescription, xax
    .if pFileName != NULL                               ;Only the name with its extension
      mov pFileName, $invoke(PathFindFileName, pFileName)
    .endif
  .endif

  .if [xsi].dMode == IPD_SOLUTION
    c2m pTitle,   $OfsCStr("Solution properties"), xax
    c2m pCueName, $OfsCStrW("Enter the solution name"), xax
    c2m pCueFile, $OfsCStrW("Enter a solution file name (.adesln)"), xax
  .elseif [xsi].dMode == IPD_PROJECT_NEW
    c2m pTitle,   $OfsCStr("New project"), xax
    c2m pCueName, $OfsCStrW("Enter a new project name"), xax
    c2m pCueFile, $OfsCStrW("Enter a file name or leave it empty for name.adeprj"), xax
  .else
    c2m pTitle,   $OfsCStr("Project properties"), xax
    c2m pCueName, $OfsCStrW("Enter the project name"), xax
    c2m pCueFile, $OfsCStrW("Enter a project file name (.adeprj)"), xax
  .endif
  mov pTitle, $invoke(AppTrStr, pTitle)
  mov pCueName, $invoke(AppTrStr, pCueName)
  mov pCueFile, $invoke(AppTrStr, pCueFile)
  invoke SetWindowText, [xsi].hWnd, pTitle

  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_DISPNAME, pName
  invoke GetDlgItem, [xsi].hWnd, IDC_EDT_DISPNAME
  invoke SendMessage, xax, EM_SETCUEBANNER, FALSE, pCueName

  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_FILENAME, pFileName
  invoke GetDlgItem, [xsi].hWnd, IDC_EDT_FILENAME
  invoke SendMessage, xax, EM_SETCUEBANNER, FALSE, pCueFile

  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_DIRPATH, pDirPath
  .if [xsi].dMode == IPD_SOLUTION
    ;The solution has no directory path
    invoke GetDlgItem, [xsi].hWnd, IDC_EDT_DIRPATH
    invoke EnableWindow, xax, FALSE
    invoke GetDlgItem, [xsi].hWnd, IDC_BTN_SEARCHDIR
    invoke EnableWindow, xax, FALSE
    invoke GetDlgItem, [xsi].hWnd, IDC_STC_DIRPATH
    invoke EnableWindow, xax, FALSE
  .else
    invoke AppTrStr, $OfsCStrW("Enter a directory path or use the button on the right")
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_EDT_DIRPATH, EM_SETCUEBANNER, FALSE, xax
  .endif

  ;Cuebanner doesn't work on multiline edit controls
  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_DESC, pDesc
  invoke AppTrDialog, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ItemPropsDialog.GetDirectoryName
; Purpose:    Show a OFN dialog and set the IDC_EDT_DIRPATH control.
; Arguments:  None.
; Return:     Nothing.

Method ItemPropsDialog.GetDirectoryName, uses xbx xdi xsi
  local pIFODlg: POINTER, pIShellItem:POINTER, pDirName:PSTRING
  local cDirPath[ADE_PATH_CHARS]:CHR, cFullPath[ADE_PATH_CHARS]:CHR

  SetObject xsi
  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    invoke AppFileDlgTexts, pIFODlg, MSG_DIR_SEL_TITLE, MSG_DIR_SEL_OK, MSG_DIR_SEL_LABEL

    ;Setup dialog functionality
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_PATHMUSTEXIST or FOS_SHAREAWARE
    ;Start in the directory of the edit control. Relative paths (e.g. ".\") must be resolved first.
    m2z pIShellItem
    invoke GetDlgItemText, [xsi].hWnd, IDC_EDT_DIRPATH, addr cDirPath, lengthof cDirPath
    .if eax != 0
      invoke GetFullPathName, addr cDirPath, lengthof cFullPath, addr cFullPath, NULL
      .if eax != 0 && eax < lengthof cFullPath
        invoke SHCreateItemFromParsingName, addr cFullPath, NULL, offset IID_IShellItem, addr pIShellItem
        .if FAILED(eax)
          m2z pIShellItem
        .endif
      .endif
    .endif
    .if pIShellItem != NULL
      ICall pIFODlg::IFileOpenDialog.SetDefaultFolder, pIShellItem
      ICall pIShellItem::IShellItem.Release
    .endif

    ;Call the dialog
    ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      ;Get result and store it. GetResult returns the picked folder (GetFolder the browsed one).
      m2z pIShellItem
      ICall pIFODlg::IFileOpenDialog.GetResult, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDirName
        invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_DIRPATH, pDirName
        invoke CoTaskMemFree, pDirName
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ItemPropsDialog.Init
; Purpose:    Initialize the ItemPropsDialog object. Set dMode before Show.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Parent window HANDLE.
; Return:     Nothing.

.data
align ALIGN_DATA
ItemPropDlgChildrenInfo label DL_HEADER
DL_HEADER     {DLF_LOAD_MINMAX or DLF_LIMIT_MIN or DLF_LIMIT_MAX_Y} ;NeoGripper: see NdtFrameAttach
DL_CHILD_INFO {{100, 000, 000, 000}}      ;OK Button
DL_CHILD_INFO {{000, 000, 000, 000}}      ;Display name Label
DL_CHILD_INFO {{000, 000, 100, 000}}      ;Display name Edit
DL_CHILD_INFO {{000, 000, 000, 000}}      ;File name Label
DL_CHILD_INFO {{000, 000, 100, 000}}      ;File name Edit
DL_CHILD_INFO {{000, 000, 000, 000}}      ;Dir path Label
DL_CHILD_INFO {{000, 000, 100, 100}}      ;Dir path Edit
DL_CHILD_INFO {{100, 000, 000, 000}}      ;Dir Search Button
DL_CHILD_INFO {{000, 000, 000, 000}}      ;Description Label
DL_CHILD_INFO {{000, 000, 100, 100}}      ;Description Edit
DL_CHILD_INFO {{100, 000, 000, 000}}      ;Cancel Button

.code
Method ItemPropsDialog.Init, uses xsi, pOwner:POINTER, hParent:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_DLG_ITEMPROPS
  c2m [xsi].pDynamicLayout, offset ItemPropDlgChildrenInfo, xcx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ItemPropsDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ItemPropsDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use: lParam

  SetObject xsi
  LoWord(wParam)
  .if ax == IDOK
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, wParam
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, wParam
  .elseif ax == IDC_BTN_SEARCHDIR
    OCall xsi.GetDirectoryName
  .endif
MethodEnd
