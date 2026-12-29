; ==================================================================================================
; Title:      DiskAtlas_Main.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    ObjAsm DiskAtlas Application: main window with the panes, the disk and the settings.
; ==================================================================================================


CLSSTYLE            equ   CS_DBLCLKS
WND_WIDTH           equ   1280                          ;Sizes at 96 DPI
WND_HEIGHT          equ   800
LEFT_SHARE          equ   26                            ;[%] First sizes of the panes
RIGHT_SHARE         equ   30
LARGEST_SHARE       equ   42
TYPES_SHARE         equ   50
PANES_MAX           equ   512                           ;Characters of a saved arrangement
TYPE_WAIT           equ   250                           ;Search after the last key [ms]
SIZE_WAIT           equ   3000                          ;Only sizes have changed [ms]
PROGRESS_NONE       equ   0                             ;Nothing is read
PROGRESS_PART       equ   1                             ;Whole drive: with a percentage
PROGRESS_RUN        equ   2                             ;Folder: only a running block
VOLUME_NAME_CHARS   equ   50                            ;"\\?\Volume{GUID}\" and the zero at the end
PROGRESS_WAIT       equ   200                           ;Between two estimates [ms]
PROGRESS_NODES      equ   5000                          ;Fewer files do not give a good estimate
BUILD_WAIT          equ   700                           ;Between two layouts while the disk is read [ms]
TOOL_COUNT          equ   5
COL_NAME            equ   0                             ;Columns of the lists
COL_SIZE            equ   1
COL_SHARE           equ   2
SHOW_START          equ   0                             ;dScreen
SHOW_DISK           equ   1

CStr szApplication, "Application"                       ;Creates szApplication string in .const
CStr szIniSection,  "Window"
CStr szIniDrives,   "Drives"                            ;Number of the files and folders of each drive
CStr szIniPanes,    "Panes"
CStr cIniNone,      0

Object Application, ApplicationID, NeoApp
  RedefineMethod    Done
  RedefineMethod    Init
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    Run
  StaticMethod      AddButton,      DWORD, DWORD, PSTRING
  StaticMethod      AddColumns,     HWND
  StaticMethod      AddPane,        HWND, HWND, PSTRING, DWORD, DWORD
  StaticMethod      AskFolder
  StaticMethod      DoIdle
  StaticMethod      DrawShare,      POINTER
  StaticMethod      FillContents
  StaticMethod      FindIn,         DWORD
  StaticMethod      FindPath,       POINTER
  StaticMethod      FitColumns,     HWND
  StaticMethod      GetIniName,     PSTRING
  StaticMethod      Go,             DWORD
  StaticMethod      GoPath
  StaticMethod      GoTop
  StaticMethod      GoUp
  StaticMethod      ListNode,       HWND, DWORD
  StaticMethod      LoadSettings
  StaticMethod      NextPane
  StaticMethod      OpenFolder,     POINTER
  StaticMethod      ReadSums
  StaticMethod      Refresh,        DWORD
  StaticMethod      SaveSettings
  StaticMethod      SetColors,      DWORD
  StaticMethod      SetImages
  StaticMethod      ShowDetails
  StaticMethod      ShowInFolder,   DWORD
  StaticMethod      ShowMenu,       DWORD, SDWORD, SDWORD, DWORD
  StaticMethod      ShowPath
  StaticMethod      ShowProgress
  StaticMethod      ShowScreen,     DWORD
  StaticMethod      ShowStatus
  StaticMethod      Startup
  StaticMethod      SyncLists
  StaticMethod      UpdateDisk
  StaticMethod      UseLine,        HWND, DWORD
  StaticMethod      UseNode,        DWORD, DWORD

  VirtualEvent      OnClose,        WM_CLOSE
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnDropFiles,    WM_DROPFILES
  VirtualEvent      OnInitMenuPopup, WM_INITMENUPOPUP
  VirtualEvent      OnNotify,       WM_NOTIFY

  Embed             Menu,           NeoMenu
  Embed             Tree,           DiskTree
  Embed             Updates,        DiskUpdate
  Embed             View,           AtlasView
  Embed             Start_,         AtlasStart
  Embed             Details,        AtlasDetails
  Embed             Types,          AtlasTypes

  DefineVariable    hToolbar,       HWND,     0
  DefineVariable    hPath,          HWND,     0
  DefineVariable    hSearch,        HWND,     0
  DefineVariable    hColors,        HWND,     0
  DefineVariable    hDock,          HWND,     0
  DefineVariable    hContents,      HWND,     0
  DefineVariable    hLargest,       HWND,     0
  DefineVariable    hStatus,        HWND,     0
  DefineVariable    hProgress,      HWND,     0         ;Child of the status bar
  DefineVariable    hImages,        HIMAGELIST, 0       ;Toolbar
  DefineVariable    ToolRow,        RECT,     {}        ;Row with the tools
  DefineVariable    dArranging,     DWORD,    FALSE
  DefineVariable    bReady,         DWORD,    FALSE
  DefineVariable    dScreen,        DWORD,    SHOW_START
  DefineVariable    dLookBack,      DWORD,    -1        ;Colors that were used, to notice a change
  DefineVariable    dLookAccent,    DWORD,    -1
  DefineVariable    dLookDpi,       DWORD,    0

  DefineVariable    pItems,         POINTER,  NULL      ;CITYITEM: content of the folder, largest first
  DefineVariable    dMaxItems,      DWORD,    0
  DefineVariable    dItems,         DWORD,    0
  DefineVariable    bSync,          DWORD,    FALSE     ;The program selects, not the user
  DefineVariable    dSort,          DWORD,    0

  DefineVariable    cRoot,          CHR,      ROOT_CHARS dup(0) ;Folder that is read
  DefineVariable    cFind,          CHR,      DISK_FIND_CHARS + 2 dup(0)
  DefineVariable    cFirstPanes,    CHR,      PANES_MAX dup(0)
  DefineVariable    bFindLater,     DWORD,    FALSE
  DefineVariable    dFindTick,      DWORD,    0
  DefineVariable    dBuildTick,     DWORD,    0
  DefineVariable    dBuildWait,     DWORD,    0
  DefineVariable    dStatusTick,    DWORD,    0
  DefineVariable    bWasReading,    DWORD,    FALSE
  DefineVariable    bWholeDrive,    DWORD,    FALSE
  DefineVariable    cVolume,        CHR,      VOLUME_NAME_CHARS dup(0) ;Whole drive: its key in the settings
  DefineVariable    dLastNodes,     DWORD,    0         ;Files and folders of the drive the last time
  DefineVariable    dProgress,      DWORD,    PROGRESS_NONE
  DefineVariable    dPermille,      DWORD,    0         ;Position of the progress bar
  DefineVariable    dProgressTick,  DWORD,    0
  DefineVariable    bRootGone,      DWORD,    FALSE
  DefineVariable    dChanges,       DWORD,    0
  DefineVariable    bWatch,         DWORD,    TRUE
ObjectEnd

.const
CStr szHelp1, "Mouse", 13, 10
CStr szHelp2, "Click: choose a file or folder. Double click: go into a folder or open a file.", 13, 10
CStr szHelp3, "Drag with the left button: move. With the right button: turn. Wheel: zoom.", 13, 10
CStr szHelp4, "Click a file type to see only this type.", 13, 10, 13, 10
CStr szHelp5, "Keys in the 3D view", 13, 10
CStr szHelp6, "Arrows: move. Ctrl + arrows: turn. Page Up, Page Down: zoom.", 13, 10
CStr szHelp7, "Home: see everything. Enter: go into the folder. Backspace: folder above.", 13, 10, 13, 10
CStr szHelp8, "Everywhere", 13, 10
CStr szHelp9, "Ctrl+O: folder, Ctrl+D: drives, Ctrl+F: search, F5: read again, F6: next pane."
HelpLines       POINTER   offset szHelp1, offset szHelp2, offset szHelp3, offset szHelp4, offset szHelp5
                POINTER   offset szHelp6, offset szHelp7, offset szHelp8, offset szHelp9
HELP_LINES      equ       9

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  DiskNodeMoved
; Purpose:    A file or folder has another number or was deleted. Called by DiskTree.
; Arguments:  Arg1: -> DiskTree.
;             Arg2: Old number.
;             Arg3: New number. Deleted: folder that contained it.
;             Arg4: TRUE = deleted.
; Return:     Nothing.
; Note:       The blocks are used until the next layout. What was deleted belongs to the small files
;             of the folder until then.

DiskNodeMoved proc uses xbx xdi xsi, pTree:POINTER, dOld:DWORD, dNew:DWORD, bGone:DWORD
  local dFlags:DWORD, dBlock:DWORD

  mov xcx, pTree
  mov xsi, [xcx].$Obj(DiskTree).pOwner                  ;-> Application
  mov eax, dOld
  .if bGone == FALSE
    mov eax, dNew                                       ;The content is already there
  .endif
  mov dBlock, eax
  OCall [xsi].$Obj(Application).Tree::DiskTree.GetNode, dBlock
  m2m dFlags, [xax].DISKNODE.dFlags, ecx
  m2m dBlock, [xax].DISKNODE.dBlock, ecx

  ;Folders that are read at the moment, and the queue
  xor ecx, ecx
  .while ecx < [xsi].$Obj(Application).Updates.dBatch
    mov eax, [xsi + sizeof(DWORD)*xcx].$Obj(Application).Updates.Batch
    .if eax == dOld
      mov eax, dNew
      .if bGone != FALSE
        mov eax, -1
      .endif
      mov [xsi + sizeof(DWORD)*xcx].$Obj(Application).Updates.Batch, eax
      .break
    .endif
    inc ecx
  .endw
  .if bGone == FALSE && dFlags & NODE_DIRTY
    OCall [xsi].$Obj(Application).Updates::DiskUpdate.Push, dNew
  .endif

  ;Block
  mov eax, dBlock
  .if eax < [xsi].$Obj(Application).View.City.dBlocks
    imul eax, eax, sizeof CITYBLOCK
    mov xbx, [xsi].$Obj(Application).View.City.pBlocks
    add xbx, xax
    mov eax, [xbx].CITYBLOCK.dNode
    .if eax == dOld && [xbx].CITYBLOCK.dKind != KIND_REST
      m2m [xbx].CITYBLOCK.dNode, dNew, eax
      .if bGone != FALSE && dBlock != 0
        mov [xbx].CITYBLOCK.dKind, KIND_REST
      .endif
      .if dFlags & NODE_FOLDER
        ;The small files of the folder
        mov edx, [xsi].$Obj(Application).View.City.dBlocks
        mov xbx, [xsi].$Obj(Application).View.City.pBlocks
        .while edx != 0
          mov eax, [xbx].CITYBLOCK.dNode
          .if eax == dOld && [xbx].CITYBLOCK.dKind == KIND_REST
            m2m [xbx].CITYBLOCK.dNode, dNew, eax
          .endif
          add xbx, sizeof CITYBLOCK
          dec edx
        .endw
      .endif
    .endif
  .endif

  ;Folder that is shown, selected and clicked things
  mov eax, dOld
  mov ecx, dNew
  .if eax == [xsi].$Obj(Application).View.City.dRoot
    mov [xsi].$Obj(Application).View.City.dRoot, ecx
    .if bGone != FALSE
      mov [xsi].$Obj(Application).bRootGone, TRUE
    .endif
  .endif
  .if bGone != FALSE
    mov ecx, -1
  .endif
  .if eax == [xsi].$Obj(Application).View.City.dSelected
    mov [xsi].$Obj(Application).View.City.dSelected, ecx
  .endif
  .if eax == [xsi].$Obj(Application).View.dClicked
    mov [xsi].$Obj(Application).View.dClicked, ecx
  .endif

  ;List of the largest files
  mov ecx, [xsi].$Obj(Application).Tree.dTop
  lea xbx, [xsi].$Obj(Application).Tree.Top_
  .while ecx != 0
    mov eax, [xbx].DISKTOP.dNode
    .if eax == dOld
      m2m [xbx].DISKTOP.dNode, dNew, eax
      .if bGone != FALSE
        .while ecx > 1                                  ;The others move up
          m2m [xbx].DISKTOP.dNode, [xbx + sizeof DISKTOP].DISKTOP.dNode, eax
          QCopy [xbx].DISKTOP.qSize, [xbx + sizeof DISKTOP].DISKTOP.qSize
          add xbx, sizeof DISKTOP
          dec ecx
        .endw
        dec [xsi].$Obj(Application).Tree.dTop
      .endif
      .break
    .endif
    add xbx, sizeof DISKTOP
    dec ecx
  .endw
  ret
DiskNodeMoved endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.AddButton
; Purpose:    Add a button to the toolbar.
; Arguments:  Arg1: Image or -1 = space.
;             Arg2: Command.
;             Arg3: -> Text of the tooltip.
; Return:     Nothing.

Method Application.AddButton, uses xsi, dImage:DWORD, dCommand:DWORD, pTip:PSTRING
  local Button:TBBUTTON

  SetObject xsi
  invoke MemZero, addr Button, sizeof(TBBUTTON)
  mov Button.fsStyle, BTNS_SEP
  .if dImage != -1
    mov Button.fsStyle, BTNS_BUTTON
    m2m Button.iBitmap, dImage, eax
    mov Button.fsState, TBSTATE_ENABLED
    m2m Button.idCommand, dCommand, eax
    mov xax, pTip
    mov Button.iString, xax
  .endif
  invoke SendMessage, [xsi].hToolbar, TB_ADDBUTTONS, 1, addr Button
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.AddColumns
; Purpose:    Prepare a list of files.
; Arguments:  Arg1: HANDLE of the list.
; Return:     Nothing.

Method Application.AddColumns, uses xsi, hList:HWND
  local Column:LVCOLUMN, Info:SHFILEINFO

  SetObject xsi
  invoke SendMessage, hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT
  invoke MemZero, addr Column, sizeof Column
  mov Column.mask_, LVCF_TEXT or LVCF_WIDTH or LVCF_FMT
  mov Column.fmt, LVCFMT_LEFT
  mov Column.cx_, 100                                   ;See FitColumns
  c2m Column.pszText, $OfsCStr("Name"), xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, COL_NAME, addr Column
  mov Column.fmt, LVCFMT_RIGHT
  c2m Column.pszText, $OfsCStr("Size"), xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, COL_SIZE, addr Column
  mov Column.fmt, LVCFMT_LEFT
  c2m Column.pszText, $OfsCStr("Share"), xax
  invoke SendMessage, hList, LVM_INSERTCOLUMN, COL_SHARE, addr Column
  ;Images of Windows
  invoke SHGetFileInfo, $OfsCStr("file"), FILE_ATTRIBUTE_NORMAL, addr Info, sizeof Info, \
                        SHGFI_SYSICONINDEX or SHGFI_SMALLICON or SHGFI_USEFILEATTRIBUTES
  invoke SendMessage, hList, LVM_SETIMAGELIST, LVSIL_SMALL, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.AddPane
; Purpose:    Add a window to the dock.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: A window in the pane beside it, 0 = whole dock.
;             Arg3: -> Title.
;             Arg4: NDKW_xxx.
;             Arg5: Share of the space [%].
; Return:     Nothing.

Method Application.AddPane, uses xsi, hPane:HWND, hTarget:HWND, pTitle:PSTRING, dWhere:DWORD, dShare:DWORD
  local Place:NEO_DOCK_PLACE

  SetObject xsi
  invoke MemZero, addr Place, sizeof(NEO_DOCK_PLACE)
  m2m Place.pText, pTitle, xax
  m2m Place.hTarget, hTarget, xax
  m2m Place.dWhere, dWhere, eax
  m2m Place.dShare, dShare, eax
  mov Place.dState, NDTI_NOCLOSE
  invoke SendMessage, [xsi].hDock, NDKM_ADD, hPane, addr Place
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.AskFolder
; Purpose:    Let the user choose a folder and read it.
; Arguments:  None.
; Return:     Nothing.

Method Application.AskFolder, uses xbx xsi
  local pDialog:POINTER, pItem:POINTER, pName:POINTER, cPath[ROOT_CHARS]:CHR

  SetObject xsi
  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_ALL, offset IID_IFileOpenDialog, addr pDialog
  .if SUCCEEDED(eax)
    mov cPath[0], 0
    ICall pDialog::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_FORCEFILESYSTEM or FOS_PATHMUSTEXIST
    ICall pDialog::IFileOpenDialog.SetTitle, $OfsCStrW("Choose the folder to look at")
    ICall pDialog::IFileOpenDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      m2z pItem
      ICall pDialog::IFileOpenDialog.GetResult, addr pItem
      .if pItem != NULL
        m2z pName
        ICall pItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pName
        .if pName != NULL
          invoke lstrcpynW, addr cPath, pName, ROOT_CHARS
          invoke CoTaskMemFree, pName
        .endif
        ICall pItem::IShellItem.Release
      .endif
    .endif
    ICall pDialog::IFileOpenDialog.Release
    .if cPath[0] != 0
      OCall xsi.OpenFolder, addr cPath
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].Updates::DiskUpdate.Done                  ;Ends the threads first
  OCall [xsi].View::AtlasView.Done
  OCall [xsi].Start_::AtlasStart.Done
  OCall [xsi].Details::AtlasDetails.Done
  OCall [xsi].Types::AtlasTypes.Done
  OCall [xsi].Tree::DiskTree.Done
  OCall [xsi].Menu::NeoMenu.Done
  .if [xsi].hImages != 0
    invoke ImageList_Destroy, [xsi].hImages
    m2z [xsi].hImages
  .endif
  .if [xsi].pItems != NULL
    MemFree [xsi].pItems
    m2z [xsi].pItems
  .endif
  invoke OleUninitialize
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawShare
; Purpose:    Paint a cell of the column "Share": a bar and the percentage.
; Arguments:  Arg1: -> NMLVCUSTOMDRAW.
; Return:     Nothing.

Method Application.DrawShare, uses xbx xdi xsi, pDraw:POINTER
  local Rct:RECT, Bar:RECT, cShare[16]:CHR, dShare:DWORD, dColor:DWORD, dNode:DWORD, qPart:QWORD, qWhole:QWORD
  local dBack:DWORD, dBarColor:DWORD, dText:DWORD

  SetObject xsi
  mov xbx, pDraw
  mov dNode, $32($OCall(xsi.ListNode, [xbx].NMLVCUSTOMDRAW.nmcd.hdr.hwndFrom, \
                                      DWORD ptr [xbx].NMLVCUSTOMDRAW.nmcd.dwItemSpec))
  .if eax == -1
    ExitMethod
  .endif
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov xcx, xax                                          ;QCopy uses eax
  QCopy qPart, [xcx].DISKNODE.qSize
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].View.City.dRoot
  mov xcx, xax                                          ;QCopy uses eax
  QCopy qWhole, [xcx].DISKNODE.qSize
  mov dShare, $32($invoke(FormatShare, addr qPart, addr qWhole, addr cShare))
  CloneRect Rct, [xbx].NMLVCUSTOMDRAW.nmcd.rc, xax
  mov edi, $32($OCall(xsi.Scale, 6))
  add Rct.left, edi
  sub Rct.right, edi
  mov dText, $32($OCall(xsi.Scale, 50))
  mov eax, Rct.right
  sub eax, Rct.left
  sub eax, dText
  .if SDWORD ptr eax > edi                              ;Enough space for a bar
    m2m Bar.left, Rct.left, ecx
    add ecx, eax
    mov Bar.right, ecx
    mov edi, $32($OCall(xsi.Scale, 6))                  ;Height of the bar
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, edi
    sar eax, 1
    mov Bar.top, eax
    add eax, edi
    mov Bar.bottom, eax
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_TRACK
    mov dBack, eax
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_ACCENT
    mov dBarColor, eax
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_ACCENT_TEXT
    mov edi, eax
    invoke GetTextColor, [xbx].NMLVCUSTOMDRAW.nmcd.hdc
    .if eax == edi && [xbx].NMLVCUSTOMDRAW.nmcd.uItemState & CDIS_SELECTED
      mov dBack, $32($invoke(AtlasBlend, dBarColor, edi, 70)) ;27 % text color on the selected line
      mov dBarColor, edi
    .endif
    invoke SetDCBrushColor, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, dBack
    mov xdi, $invoke(GetStockObject, DC_BRUSH)
    invoke FillRect, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, addr Bar, xdi
    mov eax, Bar.right
    sub eax, Bar.left
    mul dShare
    mov ecx, 1000                                       ;See FormatShare
    div ecx
    add eax, Bar.left
    mov Bar.right, eax
    invoke SetDCBrushColor, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, dBarColor
    invoke FillRect, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, addr Bar, xdi
  .endif
  invoke GetTextColor, [xbx].NMLVCUSTOMDRAW.nmcd.hdc
  mov dColor, eax
  invoke SetBkMode, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, TRANSPARENT
  invoke WriteLine, [xbx].NMLVCUSTOMDRAW.nmcd.hdc, addr cShare, addr Rct, DT_RIGHT, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FillContents
; Purpose:    Read the content of the folder that is shown, largest first.
; Arguments:  None.
; Return:     Nothing.

Method Application.FillContents, uses xbx xdi xsi
  local dNode:DWORD, dCount:DWORD, r4Size:REAL4

  SetObject xsi
  mov [xsi].dItems, 0
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].View.City.dRoot
  m2m dNode, [xax].DISKNODE.dChild, ecx
  m2m dCount, [xax].DISKNODE.dChildren, ecx
  mov eax, dCount
  .if eax > [xsi].dMaxItems
    .if [xsi].pItems != NULL
      MemFree [xsi].pItems
      m2z [xsi].pItems
      mov [xsi].dMaxItems, 0
    .endif
    mov eax, dCount
    mov ecx, eax
    shr ecx, 2                                          ;Some reserve
    lea ebx, [eax + ecx + 64]
    imul edi, ebx, sizeof CITYITEM
    MemAlloc edi
    .if xax != NULL
      mov [xsi].pItems, xax
      mov [xsi].dMaxItems, ebx
    .else
      mov dCount, 0
    .endif
  .endif
  mov xdi, [xsi].pItems
  .while dCount != 0
    OCall [xsi].Tree::DiskTree.GetNode, dNode
    mov ecx, [xax].DISKNODE.dFlags
    .if !(ecx & NODE_FREE)
      .if [xsi].cFind[0] == 0 || ecx & (NODE_MATCH or NODE_HAS_MATCH)
        fild [xax].DISKNODE.qSize
        fstp r4Size
        m2m [xdi].CITYITEM.r4Weight, r4Size, eax
        m2m [xdi].CITYITEM.dIndex, dNode, eax
        add xdi, sizeof CITYITEM
        inc [xsi].dItems
      .endif
    .endif
    inc dNode
    dec dCount
  .endw
  .if [xsi].dItems > 1
    invoke CitySort, [xsi].pItems, [xsi].dItems
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindIn
; Purpose:    Search in a folder and mark everything that belongs to it, see ReadSums.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method Application.FindIn, uses xbx xsi, dNode:DWORD
  SetObject xsi
  .if dNode != 0                                        ;Marks of a larger folder
    OCall [xsi].Tree::DiskTree.Enter
    mov xbx, [xsi].Tree.pNodes
    mov ecx, [xsi].Tree.dNodes
    .while ecx != 0
      and [xbx].DISKNODE.dFlags, not NODE_INSIDE
      add xbx, sizeof DISKNODE
      dec ecx
    .endw
    OCall [xsi].Tree::DiskTree.Leave_
  .endif
  OCall [xsi].Tree::DiskTree.Find, dNode, addr [xsi].cFind
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindPath
; Purpose:    Find a folder of the tree.
; Arguments:  Arg1: -> Path.
; Return:     eax = number of the node or -1.

Method Application.FindPath, uses xbx xdi xsi, pPath:POINTER
  local cPart[MAX_PATH]:CHR, dNode:DWORD, dChild:DWORD, dCount:DWORD, dChars:DWORD

  SetObject xsi
  .if [xsi].cRoot[0] == 0 || [xsi].dScreen != SHOW_DISK
    mov eax, -1
    ExitMethod
  .endif
  mov dChars, $32($invoke(lstrlenW, addr [xsi].cRoot))
  mov ebx, eax
  invoke StrCmpNIW, pPath, addr [xsi].cRoot, dChars
  .if eax != 0
    mov eax, -1
    ExitMethod
  .endif
  mov xdi, pPath
  lea xdi, [xdi + sizeof(CHR)*xbx]
  .if ebx != 0
    lea xcx, [xsi].cRoot
    .if CHR ptr [xcx + sizeof(CHR)*xbx - sizeof(CHR)] != "\" && CHR ptr [xdi] != "\" && CHR ptr [xdi] != 0
      mov eax, -1                                       ;"C:\Data2" is not in "C:\Data"
      ExitMethod
    .endif
  .endif

  mov dNode, 0
  .while TRUE
    .while CHR ptr [xdi] == "\"
      add xdi, sizeof CHR
    .endw
    .break .if CHR ptr [xdi] == 0
    xor ecx, ecx
    .while ecx < MAX_PATH - 1
      mov ax, CHR ptr [xdi]
      .break .if ax == 0 || ax == "\"
      mov cPart[sizeof(CHR)*xcx], ax
      add xdi, sizeof CHR
      inc ecx
    .endw
    mov cPart[sizeof(CHR)*xcx], 0
    OCall [xsi].Tree::DiskTree.GetNode, dNode
    m2m dChild, [xax].DISKNODE.dChild, ecx
    m2m dCount, [xax].DISKNODE.dChildren, ecx
    mov dNode, -1
    .while dCount != 0
      OCall [xsi].Tree::DiskTree.GetNode, dChild
      .if [xax].DISKNODE.dFlags & NODE_FOLDER && !([xax].DISKNODE.dFlags & NODE_FREE)
        OCall [xsi].Tree::DiskTree.GetNodeName, dChild
        mov xbx, xax
        invoke lstrcmpiW, xbx, addr cPart
        .if eax == 0
          m2m dNode, dChild, eax
          .break
        .endif
      .endif
      inc dChild
      dec dCount
    .endw
    .break .if dNode == -1
  .endw
  mov eax, dNode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FitColumns
; Purpose:    The columns of a list use the whole width.
; Arguments:  Arg1: HANDLE of the list.
; Return:     Nothing.

Method Application.FitColumns, uses xbx xdi xsi, hList:HWND
  local dWide:DWORD, dSize:DWORD, dShare:DWORD

  SetObject xsi
  invoke GetWindowLongPtr, hList, GWLP_USERDATA         ;-> Object, see NeoWindow
  .if xax == NULL
    ExitMethod
  .endif
  mov ecx, [xax].$Obj(NeoListView).View.right           ;Without the border and the scroll bar
  sub ecx, [xax].$Obj(NeoListView).View.left
  mov dWide, ecx
  mov dSize, $32($OCall(xsi.Scale, 78))
  mov dShare, $32($OCall(xsi.Scale, 104))
  mov ebx, dWide
  sub ebx, dSize
  sub ebx, dShare
  mov edi, $32($OCall(xsi.Scale, 130))
  .if SDWORD ptr ebx < edi                              ;Narrow: only the percentage without a bar
    mov dShare, $32($OCall(xsi.Scale, 60))
    mov ebx, dWide
    sub ebx, dSize
    sub ebx, dShare
    mov edi, $32($OCall(xsi.Scale, 90))
    sMax ebx, edi, ebx
  .endif
  invoke SendMessage, hList, LVM_GETCOLUMNWIDTH, COL_NAME, 0
  .if eax != ebx
    invoke SendMessage, hList, LVM_SETCOLUMNWIDTH, COL_NAME, xbx
    invoke SendMessage, hList, LVM_SETCOLUMNWIDTH, COL_SIZE, dSize
    invoke SendMessage, hList, LVM_SETCOLUMNWIDTH, COL_SHARE, dShare
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetIniName
; Purpose:    Get the path of the file with the settings.
; Arguments:  Arg1: -> Buffer, MAX_PATH characters.
; Return:     eax = TRUE if succeeded.

Method Application.GetIniName,, pBuffer:PSTRING
  invoke GetEnvironmentVariable, $OfsCStr("APPDATA"), pBuffer, MAX_PATH - 20
  .if eax != 0 && eax < MAX_PATH - 20
    invoke StrCat, pBuffer, $OfsCStr("\DiskAtlas.ini")
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Go
; Purpose:    Show another folder of the tree.
; Arguments:  Arg1: Number of the node.
; Return:     eax = TRUE if succeeded.

Method Application.Go, uses xsi, dNode:DWORD
  local Item:LVITEM

  SetObject xsi
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov ecx, [xax].DISKNODE.dFlags
  .if ecx & NODE_LINK
    OCall [xsi].View::AtlasView.Say, $OfsCStr("This is only a link to another place")
  .elseif ecx & NODE_LOCKED
    OCall [xsi].View::AtlasView.Say, $OfsCStr("Windows does not allow reading this folder")
  .elseif ecx & NODE_FOLDER
    mov edx, [xax].DISKNODE.dChildren
    .if edx == 0 && ecx & NODE_READ
      OCall [xsi].View::AtlasView.Say, $OfsCStr("This folder is empty")
    .else
      OCall xsi.FindIn, dNode
      mov [xsi].View.City.dSelected, -1
      OCall [xsi].View::AtlasView.ShowFolder, dNode
      OCall xsi.ShowPath
      OCall xsi.FillContents
      OCall xsi.ReadSums
      OCall xsi.SyncLists
      invoke SendMessage, [xsi].hContents, LVM_ENSUREVISIBLE, 0, FALSE
      mov Item.stateMask, LVIS_FOCUSED                  ;The keyboard begins with the first line
      mov Item.state, LVIS_FOCUSED
      invoke SendMessage, [xsi].hContents, LVM_SETITEMSTATE, 0, addr Item
      OCall xsi.ShowDetails
      OCall xsi.ShowStatus
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  OCall xsi.ShowPath                                    ;The path bar can show something else
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GoPath
; Purpose:    The user has chosen another folder in the path bar.
; Arguments:  None.
; Return:     Nothing.

Method Application.GoPath, uses xsi
  local cPath[MAX_PATH]:CHR

  SetObject xsi
  invoke GetWindowText, [xsi].hPath, addr cPath, MAX_PATH
  .if eax == 0
    OCall xsi.ShowScreen, SHOW_START
  .else
    OCall xsi.FindPath, addr cPath
    .if eax != -1
      OCall xsi.Go, eax
    .else
      OCall xsi.OpenFolder, addr cPath
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GoTop
; Purpose:    Show the folder that was opened first.
; Arguments:  None.
; Return:     Nothing.

Method Application.GoTop, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].View.City.dRoot
  .if ebx == 0
    OCall [xsi].View::AtlasView.Overview, FALSE
  .else
    .while TRUE                                         ;In which folder of the first level was I?
      OCall [xsi].Tree::DiskTree.GetNode, ebx
      mov eax, [xax].DISKNODE.dParent
      .break .if eax == 0
      mov ebx, eax
    .endw
    OCall xsi.Go, 0
    OCall [xsi].View::AtlasView.Select, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GoUp
; Purpose:    Show the folder above, or the start page.
; Arguments:  None.
; Return:     Nothing.

Method Application.GoUp, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].View.City.dRoot
  .if ebx == 0
    OCall xsi.ShowScreen, SHOW_START
  .else
    OCall [xsi].Tree::DiskTree.GetNode, ebx
    mov eax, [xax].DISKNODE.dParent
    OCall xsi.Go, eax
    OCall [xsi].View::AtlasView.Select, ebx             ;Where was I?
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the object and create the window.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  local Def:DEF_NEOCONTROL, dWidth:DWORD, dHeight:DWORD, Work:RECT, dCount:DWORD, pArgs:POINTER

  SetObject xsi
  invoke OleInitialize, NULL                            ;For the dialog to choose a folder
  invoke SetErrorMode, SEM_FAILCRITICALERRORS           ;No message for a drive without a disk
  ACall xsi.Init
  OCall [xsi].Tree::DiskTree.Init, xsi
  OCall [xsi].Updates::DiskUpdate.Init, xsi, addr [xsi].Tree
  .if [xsi].Tree.pNodes == NULL
    invoke MessageBox, 0, $OfsCStr("There is not enough memory."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif

  invoke CreateWindowEx, WS_EX_APPWINDOW, offset szApplication, offset szAppTitle, \
                         WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
                         CW_USEDEFAULT, CW_USEDEFAULT, WND_WIDTH, WND_HEIGHT, \
                         NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  mov [xsi].hAccelerators, $invoke(LoadAccelerators, hInstance, $OfsCStr("ACCEL_APP"))
  OCall xsi.AddCaptionButton, IDM_SWITCHMODE, NWG_THEME, $OfsCStr("Light or dark")
  OCall xsi.AddCaptionButton, IDM_ABOUT, NWG_HELP, $OfsCStr("About")

  ;Row with the tools
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoToolbar"), NULL, \
                         WS_CHILD or WS_VISIBLE or TBSTYLE_FLAT or TBSTYLE_LIST or TBSTYLE_TOOLTIPS \
                         or CCS_NODIVIDER or CCS_NORESIZE or CCS_NOPARENTALIGN, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_TOOLBAR, hInstance, NULL
  mov [xsi].hToolbar, xax
  invoke SendMessage, [xsi].hToolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0
  invoke SendMessage, [xsi].hToolbar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS
  OCall xsi.SetImages
  OCall xsi.AddButton, 0, IDM_START, $OfsCStr("List of drives (Ctrl+D)")
  OCall xsi.AddButton, 1, IDM_CHOOSE, $OfsCStr("Choose a folder (Ctrl+O)")
  OCall xsi.AddButton, -1, 0, NULL
  OCall xsi.AddButton, 2, IDM_UP, $OfsCStr("Folder above (Alt+Up)")
  OCall xsi.AddButton, 3, IDM_OVERVIEW, $OfsCStr("See everything (Home)")
  OCall xsi.AddButton, 4, IDM_LEVEL, $OfsCStr("Read this folder again (F5)")
  invoke SendMessage, [xsi].hToolbar, TB_AUTOSIZE, 0, 0
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoPathBar"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or NPBS_FOLDERS, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_PATH, hInstance, NULL
  mov [xsi].hPath, xax
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoEdit"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or ES_AUTOHSCROLL, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_SEARCH, hInstance, NULL
  mov [xsi].hSearch, xax
  invoke SendMessage, [xsi].hSearch, EM_SETCUEBANNER, TRUE, $OfsCStrW("Search names (Ctrl+F)")
  invoke SendMessage, [xsi].hSearch, EM_LIMITTEXT, DISK_FIND_CHARS - 1, 0
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoSegments"), $OfsCStr("Type|Age"), \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_COLORS, hInstance, NULL
  mov [xsi].hColors, xax
  for Item, <hPath, hSearch, hColors>                   ;They stand on the row with the tools, see Paint
    invoke GetWindowLongPtr, [xsi].Item, GWLP_USERDATA
    mov [xax].$Obj(NeoControl).dBackColor, NTC_FACE
  endm

  ;Areas
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, WS_TABSTOP or WS_CLIPCHILDREN
  mov Def.xCtlID, IDC_VIEW
  lea xax, [xsi].Tree
  mov [xsi].View.pTree, xax
  OCall [xsi].View::AtlasView.Init, xsi, [xsi].hWnd, addr Def
  mov Def.xCtlID, IDC_START
  OCall [xsi].Start_::AtlasStart.Init, xsi, [xsi].hWnd, addr Def
  mov Def.xCtlID, IDC_TYPES
  OCall [xsi].Types::AtlasTypes.Init, xsi, [xsi].hWnd, addr Def
  mov Def.dStyle, WS_CLIPCHILDREN
  mov Def.xCtlID, IDC_DETAILS
  OCall [xsi].Details::AtlasDetails.Init, xsi, [xsi].hWnd, addr Def
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoListView"), $OfsCStr("Contents"), \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or LVS_REPORT or LVS_OWNERDATA or LVS_SINGLESEL or \
                         LVS_SHOWSELALWAYS or LVS_SHAREIMAGELISTS or LVS_NOSORTHEADER, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_CONTENTS, hInstance, NULL
  mov [xsi].hContents, xax
  OCall xsi.AddColumns, [xsi].hContents
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoListView"), $OfsCStr("Largest files"), \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or LVS_REPORT or LVS_OWNERDATA or LVS_SINGLESEL or \
                         LVS_SHOWSELALWAYS or LVS_SHAREIMAGELISTS or LVS_NOSORTHEADER, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_LARGEST, hInstance, NULL
  mov [xsi].hLargest, xax
  OCall xsi.AddColumns, [xsi].hLargest
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoStatusBar"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or SBARS_SIZEGRIP, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_STATUS, hInstance, NULL
  mov [xsi].hStatus, xax
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoProgress"), $OfsCStr("Reading the folders"), WS_CHILD, \
                         0, 0, 0, 0, [xsi].hStatus, IDC_PROGRESS, hInstance, NULL
  mov [xsi].hProgress, xax
  invoke SendMessage, [xsi].hProgress, PBM_SETRANGE32, 0, 1000
  invoke CreateWindowEx, WS_EX_CONTROLPARENT, $OfsCStr("OAC_NeoDock"), NULL, \
                         WS_CHILD or WS_CLIPCHILDREN, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_DOCK, hInstance, NULL
  mov [xsi].hDock, xax
  .if [xsi].View.bReady == FALSE
    invoke MessageBox, 0, $OfsCStr("There is not enough memory."), offset szAppTitle, MB_OK or MB_ICONERROR
    invoke DestroyWindow, [xsi].hWnd
    ExitMethod
  .endif

  ;Size
  mov dWidth, $32($invoke(MulDiv, WND_WIDTH, [xsi].dDpi, 96))
  mov dHeight, $32($invoke(MulDiv, WND_HEIGHT, [xsi].dDpi, 96))
  invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr Work, 0
  mov eax, Work.right
  sub eax, Work.left
  .if eax < dWidth
    mov dWidth, eax
  .endif
  sub eax, dWidth
  shr eax, 1
  add Work.left, eax
  mov eax, Work.bottom
  sub eax, Work.top
  .if eax < dHeight
    mov dHeight, eax
  .endif
  sub eax, dHeight
  shr eax, 1
  add Work.top, eax
  invoke SetWindowPos, [xsi].hWnd, NULL, Work.left, Work.top, dWidth, dHeight, SWP_NOZORDER or SWP_NOACTIVATE
  OCall xsi.Layout

  ;Panes
  mov xdi, [xsi].View.hWnd
  OCall xsi.AddPane, xdi, 0, $OfsCStr("Map"), NDKW_TAB, 0
  mov xdi, [xsi].Details.hWnd
  OCall xsi.AddPane, xdi, 0, $OfsCStr("Details"), NDKW_RIGHT, RIGHT_SHARE
  mov xbx, [xsi].Types.hWnd
  OCall xsi.AddPane, xbx, xdi, $OfsCStr("File types"), NDKW_BOTTOM, TYPES_SHARE
  OCall xsi.AddPane, [xsi].hContents, 0, $OfsCStr("Contents"), NDKW_LEFT, LEFT_SHARE
  OCall xsi.AddPane, [xsi].hLargest, [xsi].hContents, $OfsCStr("Largest files"), NDKW_BOTTOM, LARGEST_SHARE
  invoke SendMessage, [xsi].hDock, NDKM_SAVE, PANES_MAX, addr [xsi].cFirstPanes
  mov [xsi].bReady, TRUE
  OCall xsi.LoadSettings
  OCall xsi.ShowScreen, SHOW_START

  invoke DragAcceptFiles, [xsi].hWnd, TRUE
  invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  invoke UpdateWindow, [xsi].hWnd

  ;Folder of the command line
  mov xbx, $invoke(GetCommandLineW)
  invoke CommandLineToArgvW, xbx, addr dCount
  .if xax != NULL
    mov pArgs, xax
    .if dCount > 1
      mov xbx, POINTER ptr [xax + sizeof POINTER]
      OCall xsi.OpenFolder, xbx
    .endif
    invoke LocalFree, pArgs
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Layout
; Purpose:    Place the controls.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xbx xdi xsi
  local Work:RECT, Rct:RECT, BarSize:POINT, Parts[4]:DWORD, dPad:DWORD, dHigh:DWORD, dRow:DWORD, dLeft:DWORD
  local dSearch:DWORD, dColors:DWORD, dRight:DWORD, dTop:DWORD

  SetObject xsi
  .if [xsi].hDock != 0 && [xsi].dArranging == FALSE     ;WM_SIZE comes before the controls exist
    mov [xsi].dArranging, TRUE
    OCall xsi.SetImages
    OCall xsi.GetWorkRect, addr Work
    mov dPad, $32($OCall(xsi.Scale, 8))
    invoke SendMessage, [xsi].hToolbar, TB_GETMAXSIZE, 0, addr BarSize
    mov eax, 30                                         ;Height of the controls at 96 DPI
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
      mov eax, NEO_TARGET_TOUCH
    .endif
    mov dHigh, $32($OCall(xsi.Scale, eax))
    sMax dHigh, BarSize.y, eax
    add eax, dPad
    add eax, dPad
    mov dRow, eax
    m2m [xsi].ToolRow.left, Work.left, ecx
    m2m [xsi].ToolRow.right, Work.right, ecx
    m2m [xsi].ToolRow.top, Work.top, ecx
    add ecx, eax
    mov [xsi].ToolRow.bottom, ecx

    ;Toolbar, path, search, colors
    mov eax, dRow
    sub eax, BarSize.y
    shr eax, 1
    add eax, Work.top
    mov dTop, eax
    mov eax, Work.left
    add eax, dPad
    mov dLeft, eax
    invoke SetWindowPos, [xsi].hToolbar, NULL, dLeft, dTop, BarSize.x, BarSize.y, SWP_NOZORDER or SWP_NOACTIVATE
    mov eax, BarSize.x
    add eax, dPad
    add dLeft, eax
    mov eax, dRow
    sub eax, dHigh
    shr eax, 1
    add eax, Work.top
    mov dTop, eax
    mov dColors, $32($OCall(xsi.Scale, 130))
    mov eax, Work.right
    sub eax, dPad
    sub eax, dColors
    mov dRight, eax
    invoke SetWindowPos, [xsi].hColors, NULL, dRight, dTop, dColors, dHigh, SWP_NOZORDER or SWP_NOACTIVATE
    mov eax, Work.right
    sub eax, Work.left
    shr eax, 2
    mov dSearch, eax
    mov ebx, $32($OCall(xsi.Scale, 260))
    sMin dSearch, ebx, eax
    mov dSearch, eax
    add eax, dPad
    sub dRight, eax
    invoke SetWindowPos, [xsi].hSearch, NULL, dRight, dTop, dSearch, dHigh, SWP_NOZORDER or SWP_NOACTIVATE
    mov ebx, dRight
    sub ebx, dPad
    sub ebx, dLeft
    .if SDWORD ptr ebx < 0
      xor ebx, ebx
    .endif
    invoke SetWindowPos, [xsi].hPath, NULL, dLeft, dTop, ebx, dHigh, SWP_NOZORDER or SWP_NOACTIVATE
    mov eax, dRow
    add Work.top, eax

    ;Status bar
    invoke SendMessage, [xsi].hStatus, WM_SIZE, 0, 0    ;It goes to the bottom
    invoke GetClientRect, [xsi].hStatus, addr Rct
    mov eax, Rct.bottom
    sub Work.bottom, eax
    mov edi, $32($OCall(xsi.Scale, 20))
    mov ecx, Work.right
    imul edx, edi, 28
    sub ecx, edx
    imul eax, edi, 10
    sMax ecx, eax, ecx
    mov Parts[0*sizeof(DWORD)], ecx
    imul edx, edi, 7
    add ecx, edx
    mov Parts[1*sizeof(DWORD)], ecx
    add ecx, edx
    mov Parts[2*sizeof(DWORD)], ecx
    mov Parts[3*sizeof(DWORD)], -1
    invoke SendMessage, [xsi].hStatus, SB_SETPARTS, 4, addr Parts

    ;Progress bar at the right side of the first part, behind the text
    mov dSearch, $32($OCall(xsi.Scale, 280))
    mov dPad, $32($OCall(xsi.Scale, 200))               ;Place for the text
    mov ecx, Parts[0*sizeof(DWORD)]
    sub ecx, dPad
    sMin dSearch, ecx, eax
    sMax eax, 0, eax
    mov dSearch, eax
    mov dHigh, $32($OCall(xsi.Scale, 8))
    mov dPad, $32($OCall(xsi.Scale, 12))
    mov eax, Parts[0*sizeof(DWORD)]
    sub eax, dSearch
    sub eax, dPad
    mov dLeft, eax
    mov eax, Rct.bottom
    sub eax, dHigh
    shr eax, 1
    mov dTop, eax
    invoke SetWindowPos, [xsi].hProgress, NULL, dLeft, dTop, dSearch, dHigh, SWP_NOZORDER or SWP_NOACTIVATE

    mov eax, Work.top
    .if SDWORD ptr eax > Work.bottom
      mov Work.bottom, eax
    .endif
    mov ebx, Work.right
    sub ebx, Work.left
    mov edi, Work.bottom
    sub edi, Work.top
    invoke SetWindowPos, [xsi].hDock, NULL, Work.left, Work.top, ebx, edi, SWP_NOZORDER or SWP_NOACTIVATE
    invoke SetWindowPos, [xsi].Start_.hWnd, NULL, Work.left, Work.top, ebx, edi, SWP_NOZORDER or SWP_NOACTIVATE
    m2z [xsi].dArranging
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListNode
; Purpose:    Return the file or folder of a line.
; Arguments:  Arg1: HANDLE of the list.
;             Arg2: Index of the line.
; Return:     eax = number of the node or -1.

Method Application.ListNode,, hList:HWND, dIndex:DWORD
  SetObject xcx
  mov xdx, hList
  .if xdx == [xcx].hContents
    mov edx, dIndex
    mov eax, -1
    .if edx < [xcx].dItems
      imul edx, edx, sizeof CITYITEM
      add xdx, [xcx].pItems
      mov eax, [xdx].CITYITEM.dIndex
    .endif
  .else
    mov edx, dIndex
    mov eax, -1
    .if edx < [xcx].Tree.dTop
      imul edx, edx, sizeof DISKTOP
      lea xax, [xcx].Tree.Top_
      mov eax, [xax + xdx].DISKTOP.dNode
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LoadSettings
; Purpose:    Read the settings and show the window.
; Arguments:  None.
; Return:     Nothing.

Method Application.LoadSettings, uses xbx xdi xsi
  local cPath[MAX_PATH]:CHR, cPanes[PANES_MAX]:CHR, Place:WINDOWPLACEMENT

  SetObject xsi
  OCall xsi.GetIniName, addr cPath
  .if eax != FALSE
    mov ebx, $32($invoke(GetPrivateProfileInt, offset szIniSection, $OfsCStr("Mode"), 0, addr cPath))
    .if ebx != 0 && ebx <= IDM_DARK - IDM_AUTO
      OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, ebx
    .endif
    invoke GetPrivateProfileInt, offset szIniSection, $OfsCStr("Touch"), 0, addr cPath
    .if eax == 1
      OCall $ObjTmpl(NeoTheme)::NeoTheme.SetTouchMode, NTT_ON
    .endif
    invoke GetPrivateProfileInt, offset szIniSection, $OfsCStr("Watch"), 1, addr cPath
    .if eax == 0
      mov [xsi].bWatch, FALSE
    .endif
    invoke GetPrivateProfileInt, offset szIniSection, $OfsCStr("Age"), 0, addr cPath
    .if eax == 1
      mov [xsi].View.City.dColorMode, COLOR_AGE
    .endif
    invoke GetPrivateProfileString, offset szIniSection, offset szIniPanes, offset cIniNone, \
                                    addr cPanes, PANES_MAX, addr cPath
    .if cPanes[0] != 0
      invoke SendMessage, [xsi].hDock, NDKM_LOAD, 0, addr cPanes
    .endif
  .endif
  OCall xsi.SetColors, [xsi].View.City.dColorMode

  ;Windows moves the window if the screen is not there any more
  mov Place.length_, sizeof Place
  invoke GetPrivateProfileStruct, offset szIniSection, $OfsCStr("Place"), addr Place, sizeof Place, addr cPath
  .if eax != FALSE && Place.length_ == sizeof Place
    .if Place.showCmd != SW_SHOWMAXIMIZED
      mov Place.showCmd, SW_SHOWNORMAL
    .endif
    invoke SetWindowPlacement, [xsi].hWnd, addr Place
  .else
    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextPane
; Purpose:    Set the focus to the next pane.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextPane, uses xbx xdi xsi
  local Panes[4]:HWND, hNow:HWND

  SetObject xsi
  .if [xsi].dScreen == SHOW_DISK
    m2m Panes[0*sizeof(HWND)], [xsi].View.hWnd, xax
    m2m Panes[1*sizeof(HWND)], [xsi].Types.hWnd, xax
    m2m Panes[2*sizeof(HWND)], [xsi].hContents, xax
    m2m Panes[3*sizeof(HWND)], [xsi].hLargest, xax
    mov hNow, $invoke(GetFocus)
    xor ebx, ebx
    .while ebx < 4
      mov xax, Panes[sizeof(HWND)*xbx]
      .break .if xax == hNow
      inc ebx
    .endw
    inc ebx
    .if ebx >= 4
      xor ebx, ebx
    .endif
    mov xdi, Panes[sizeof(HWND)*xbx]
    invoke SendMessage, [xsi].hDock, NDKM_SHOW, xdi, 0
    invoke SetFocus, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Not used.
; Return:     eax = Zero.

Method Application.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SaveSettings
  OCall [xsi].Updates::DiskUpdate.Cancel
  invoke DestroyWindow, [xsi].hWnd
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: HIWORD = notification, LOWORD = ID.
;             Arg2: Control HANDLE.
; Return:     eax = Zero.

Method Application.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(NeoAbout), cText[1024]:CHR, cPath[MAX_PATH]:CHR, hIcon:HICON

  SetObject xsi
  mov xax, wParam
  movzx ebx, ax
  shr eax, 16
  movzx edi, ax

  .if ebx == IDC_VIEW
    .if edi == AVN_SELECT
      OCall xsi.ShowDetails
      OCall xsi.SyncLists
    .elseif edi == AVN_ENTER
      OCall [xsi].Tree::DiskTree.GetNode, [xsi].View.dActNode
      .if [xax].DISKNODE.dFlags & NODE_FOLDER
        OCall xsi.Go, [xsi].View.dActNode
      .else
        OCall xsi.UseNode, [xsi].View.dActNode, IDP_OPEN
      .endif
    .elseif edi == AVN_MENU
      OCall xsi.ShowMenu, [xsi].View.dActNode, [xsi].View.MenuPoint.x, [xsi].View.MenuPoint.y, FALSE
    .elseif edi == AVN_UP
      OCall xsi.GoUp
    .endif
  .elseif ebx == IDC_START
    mov eax, [xsi].Start_.dChosen
    .if eax >= [xsi].Start_.dDrives
      OCall xsi.AskFolder
    .else
      OCall [xsi].Start_::AtlasStart.GetDrive, eax
      mov xdi, xax
      .if [xdi].DRIVEINFO.dState == DST_KNOWN           ;Otherwise the window would wait for the drive
        invoke StrCopy, addr cPath, addr [xdi].DRIVEINFO.cRoot
        OCall xsi.OpenFolder, addr cPath
      .endif
    .endif
  .elseif ebx == IDC_DETAILS
    mov ecx, IDP_OPEN
    .if edi == ADN_EXPLORER
      mov ecx, IDP_EXPLORER
    .elseif edi == ADN_COPY
      mov ecx, IDP_COPY
    .endif
    mov eax, [xsi].View.City.dSelected
    .if eax == -1
      mov eax, [xsi].View.City.dRoot
    .endif
    mov ebx, eax
    .if ecx == IDP_OPEN
      mov edi, ecx
      OCall [xsi].Tree::DiskTree.GetNode, ebx
      .if [xax].DISKNODE.dFlags & NODE_FOLDER
        OCall xsi.Go, ebx
      .else
        OCall xsi.UseNode, ebx, IDP_OPEN
      .endif
    .else
      mov edi, ecx
      OCall xsi.UseNode, ebx, edi
    .endif
  .elseif ebx == IDC_TYPES
    m2m [xsi].View.City.dOnly, [xsi].Types.dOnly, eax
    OCall [xsi].View.City::AtlasCity.Recolor
    mov [xsi].View.bDirty, TRUE
  .elseif ebx == IDC_PATH
    .if edi == NPBN_CHANGE
      OCall xsi.GoPath
    .endif
  .elseif ebx == IDC_COLORS
    .if edi == NSGN_SELCHANGE
      invoke SendMessage, [xsi].hColors, NSGM_GETCURSEL, 0, 0
      OCall xsi.SetColors, eax
    .endif
  .elseif ebx == IDC_SEARCH
    .if edi == EN_CHANGE
      mov [xsi].bFindLater, TRUE                        ;A short time after the last key
      mov [xsi].dFindTick, $32($invoke(GetTickCount))
    .endif

  .elseif ebx == IDM_CHOOSE
    OCall xsi.AskFolder
  .elseif ebx == IDM_START
    OCall xsi.ShowScreen, SHOW_START
  .elseif ebx == IDM_EXIT
    invoke PostMessage, [xsi].hWnd, WM_CLOSE, 0, 0
  .elseif ebx == IDM_READ || ebx == IDM_LEVEL
    .if [xsi].dScreen == SHOW_START
      OCall [xsi].Start_::AtlasStart.ReadDrives
      OCall [xsi].Start_::AtlasStart.Invalidate
    .elseif ebx == IDM_READ
      invoke StrCopy, addr cText, addr [xsi].cRoot
      OCall xsi.OpenFolder, addr cText
    .else
      OCall xsi.UseNode, [xsi].View.City.dRoot, IDP_READ
    .endif
  .elseif ebx == IDM_WATCH
    xor [xsi].bWatch, TRUE
    .if [xsi].dScreen == SHOW_DISK
      .if [xsi].bWatch != FALSE
        OCall [xsi].Updates::DiskUpdate.Watch, addr [xsi].cRoot
      .else
        OCall [xsi].Updates::DiskUpdate.CloseWatch
      .endif
      OCall xsi.ShowStatus
    .endif

  .elseif ebx == IDM_UP || ebx == IDM_TOP || ebx == IDM_OVERVIEW
    .if [xsi].dScreen == SHOW_DISK
      .if ebx == IDM_UP
        OCall xsi.GoUp
      .elseif ebx == IDM_TOP
        OCall xsi.GoTop
      .else
        OCall [xsi].View::AtlasView.Overview, FALSE
      .endif
    .endif
  .elseif ebx == IDM_FIND
    .if [xsi].dScreen == SHOW_DISK
      invoke SetFocus, [xsi].hSearch
      invoke SendMessage, [xsi].hSearch, EM_SETSEL, 0, -1
    .endif
  .elseif ebx == IDM_NEXTPANE
    OCall xsi.NextPane

  .elseif ebx == IDM_TYPE
    OCall xsi.SetColors, FALSE
  .elseif ebx == IDM_AGE
    OCall xsi.SetColors, TRUE
  .elseif ebx >= IDM_AUTO && ebx <= IDM_DARK
    sub ebx, IDM_AUTO                                   ;NTM_xxx
    OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, ebx
  .elseif ebx == IDM_SWITCHMODE
    mov ebx, IDM_DARK - IDM_AUTO
    .ifBitSet $ObjTmpl(NeoTheme).dState, NTS_DARK
      mov ebx, IDM_LIGHT - IDM_AUTO
    .endif
    OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, ebx
  .elseif ebx == IDM_TOUCH
    mov ebx, NTT_ON
    .ifBitSet $ObjTmpl(NeoTheme).dState, NTS_TOUCH
      mov ebx, NTT_OFF
    .endif
    OCall $ObjTmpl(NeoTheme)::NeoTheme.SetTouchMode, ebx
    invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  .elseif ebx == IDM_FIRSTPANES
    invoke SendMessage, [xsi].hDock, NDKM_LOAD, 0, addr [xsi].cFirstPanes
  .elseif ebx == IDM_KEYS
    mov cText[0], 0
    xor ebx, ebx
    .while ebx < HELP_LINES
      lea xcx, HelpLines
      mov xdi, [xcx + sizeof(POINTER)*xbx]
      invoke StrCat, addr cText, xdi
      inc ebx
    .endw
    DCall NULL::NeoMessageBox.Ask, [xsi].hWnd, addr cText, $OfsCStr("Keys and mouse"), MB_OK
  .elseif ebx == IDM_ABOUT
    New Dlg::NeoAbout
    mov hIcon, $invoke(LoadIcon, hInstance, offset szIcoName)
    OCall Dlg::NeoAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall Dlg::NeoAbout.Show
    OCall Dlg::NeoAbout.Done
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDropFiles
; Purpose:    Event procedure for WM_DROPFILES message: read the folder.
; Arguments:  Arg1: HDROP.
;             Arg2: Not used.
; Return:     eax = Zero.

Method Application.OnDropFiles, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cPath[ROOT_CHARS]:CHR

  SetObject xsi
  invoke DragQueryFile, wParam, 0, addr cPath, ROOT_CHARS
  mov ebx, eax
  invoke DragFinish, wParam
  .if ebx != 0
    OCall xsi.OpenFolder, addr cPath
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DoIdle
; Purpose:    Do everything that is not caused by a message, then wait for the next one.
; Arguments:  None.
; Return:     Nothing.

Method Application.DoIdle, uses xbx xsi
  local dWait:DWORD, hWaits[2]:HANDLE, dWaits:DWORD

  SetObject xsi
  OCall xsi.UpdateDisk
  ;Lists with another width?
  .if [xsi].dScreen == SHOW_DISK
    OCall xsi.FitColumns, [xsi].hContents
    OCall xsi.FitColumns, [xsi].hLargest
  .endif
  ;Other colors?
  OCall [xsi].pTheme::NeoTheme.GetColor, NTC_WINDOW
  mov ebx, eax
  OCall [xsi].pTheme::NeoTheme.GetColor, NTC_ACCENT
  .if ebx != [xsi].dLookBack || eax != [xsi].dLookAccent
    mov [xsi].dLookBack, ebx
    mov [xsi].dLookAccent, eax
    OCall xsi.SetImages
    .if [xsi].View.City.dBlocks != 0
      OCall [xsi].View.City::AtlasCity.Recolor
    .endif
    OCall xsi.ShowDetails
    mov [xsi].View.bDirty, TRUE
  .endif

  mov dWait, 200                                        ;[ms]
  .if [xsi].dScreen == SHOW_DISK && $invoke(IsIconic, [xsi].hWnd) == FALSE
    .if [xsi].bFindLater != FALSE || [xsi].bWasReading != FALSE
      mov dWait, 40
    .endif
    OCall [xsi].View::AtlasView.Tick
    .if eax != FALSE
      mov eax, [xsi].View.r4RenderMs                    ;Positive: compare like integers
      .if eax < $CReal4(14.0)                           ;Otherwise too slow for each refresh [ms]
        invoke DwmFlush                                 ;Wait for the screen refresh
        .if eax != S_OK
          invoke Sleep, 10                              ;No desktop composition
        .endif
      .endif
      ExitMethod
    .endif
  .endif
  ;Changes on the disk and the thread that reads them
  mov dWaits, 0
  .if [xsi].dScreen == SHOW_DISK && [xsi].Tree.bReading == FALSE
    .if [xsi].Updates.hThread != 0
      m2m hWaits[0], [xsi].Updates.hThread, xax
      inc dWaits
    .endif
    .if [xsi].Updates.hFolder != 0
      mov eax, dWaits
      mov xcx, [xsi].Updates.hEvent
      mov hWaits[sizeof(HANDLE)*xax], xcx
      inc dWaits
    .endif
  .endif
  invoke MsgWaitForMultipleObjects, dWaits, addr hWaits, FALSE, dWait, QS_ALLINPUT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP message: check marks and disabled items.
; Arguments:  Arg1: Menu HANDLE.
;             Arg2: Not used.
; Return:     eax = Zero.

MenuCheck macro Id:req, Condition:vararg                ;;Check an item if the condition is true
  mov eax, MF_BYCOMMAND or MF_UNCHECKED
  .if Condition
    mov eax, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, wParam, Id, eax
endm

Method Application.OnInitMenuPopup, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MenuCheck IDM_AUTO, $ObjTmpl(NeoTheme).dMode == IDM_AUTO - IDM_AUTO
  MenuCheck IDM_LIGHT, $ObjTmpl(NeoTheme).dMode == IDM_LIGHT - IDM_AUTO
  MenuCheck IDM_DARK, $ObjTmpl(NeoTheme).dMode == IDM_DARK - IDM_AUTO
  mov ebx, $ObjTmpl(NeoTheme).dState
  and ebx, NTS_TOUCH
  MenuCheck IDM_TOUCH, ebx !!= 0
  MenuCheck IDM_WATCH, [xsi].bWatch !!= FALSE
  MenuCheck IDM_TYPE, [xsi].View.City.dColorMode == COLOR_TYPE
  MenuCheck IDM_AGE, [xsi].View.City.dColorMode == COLOR_AGE
  mov ebx, MF_BYCOMMAND or MF_ENABLED
  .if [xsi].dScreen != SHOW_DISK
    mov ebx, MF_BYCOMMAND or MF_GRAYED
  .endif
  for Item, <IDM_READ, IDM_UP, IDM_OVERVIEW, IDM_TOP, IDM_FIND, IDM_NEXTPANE>
    invoke EnableMenuItem, wParam, Item, ebx
  endm
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: Control ID.
;             Arg2: -> NMHDR.
; Return:     xax = Depends on the notification.

Method Application.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:SHFILEINFO, dNode:DWORD, cSize[32]:CHR, Pnt:POINT, dAttributes:DWORD, pName:POINTER

  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if [xsi].bReady == FALSE
    xor eax, eax
    ExitMethod
  .endif
  .if xax == [xsi].hContents || xax == [xsi].hLargest
    .if [xbx].NMHDR.code == LVN_GETDISPINFO
      mov dNode, $32($OCall(xsi.ListNode, [xbx].NMHDR.hwndFrom, [xbx].NMLVDISPINFO.item.iItem))
      .if eax != -1
        OCall [xsi].Tree::DiskTree.GetNode, dNode
        mov xdi, xax
        OCall [xsi].Tree::DiskTree.GetNodeName, dNode
        mov pName, xax
        .if [xbx].NMLVDISPINFO.item.mask_ & LVIF_TEXT && [xbx].NMLVDISPINFO.item.cchTextMax != 0
          .if [xbx].NMLVDISPINFO.item.iSubItem == COL_NAME
            invoke lstrcpyn, [xbx].NMLVDISPINFO.item.pszText, pName, [xbx].NMLVDISPINFO.item.cchTextMax
          .elseif [xbx].NMLVDISPINFO.item.iSubItem == COL_SIZE
            invoke FormatSize, addr [xdi].DISKNODE.qSize, addr cSize
            invoke lstrcpyn, [xbx].NMLVDISPINFO.item.pszText, addr cSize, [xbx].NMLVDISPINFO.item.cchTextMax
          .else
            mov xcx, [xbx].NMLVDISPINFO.item.pszText
            mov CHR ptr [xcx], 0                        ;See DrawShare
          .endif
        .endif
        .if [xbx].NMLVDISPINFO.item.mask_ & LVIF_IMAGE
          mov dAttributes, FILE_ATTRIBUTE_NORMAL
          .if [xdi].DISKNODE.dFlags & NODE_FOLDER
            mov dAttributes, FILE_ATTRIBUTE_DIRECTORY
          .endif
          invoke SHGetFileInfo, pName, dAttributes, addr Info, sizeof Info, \
                                SHGFI_SYSICONINDEX or SHGFI_SMALLICON or SHGFI_USEFILEATTRIBUTES
          m2m [xbx].NMLVDISPINFO.item.iImage, Info.iIcon, eax
        .endif
      .endif
    .elseif [xbx].NMHDR.code == NM_CUSTOMDRAW
      mov eax, [xbx].NMLVCUSTOMDRAW.nmcd.dwDrawStage
      .if eax == CDDS_PREPAINT
        mov eax, CDRF_NOTIFYITEMDRAW
        ExitMethod
      .elseif eax == CDDS_ITEMPREPAINT
        mov eax, CDRF_NOTIFYSUBITEMDRAW
        ExitMethod
      .elseif eax == (CDDS_ITEMPREPAINT or CDDS_SUBITEM) && [xbx].NMLVCUSTOMDRAW.iSubItem == COL_SHARE
        OCall xsi.DrawShare, xbx
        mov eax, CDRF_SKIPDEFAULT
        ExitMethod
      .endif
    .elseif [xbx].NMHDR.code == LVN_ITEMCHANGED
      .if [xsi].bSync == FALSE && [xbx].NMLISTVIEW.iItem != -1 && \
          [xbx].NMLISTVIEW.uNewState & LVIS_SELECTED && !([xbx].NMLISTVIEW.uOldState & LVIS_SELECTED)
        mov dNode, $32($OCall(xsi.ListNode, [xbx].NMHDR.hwndFrom, [xbx].NMLISTVIEW.iItem))
        .if eax != -1
          OCall [xsi].View::AtlasView.Select, dNode
          OCall [xsi].View::AtlasView.FlyTo, dNode
        .endif
      .endif
    .elseif [xbx].NMHDR.code == LVN_ITEMACTIVATE
      OCall xsi.UseLine, [xbx].NMHDR.hwndFrom, [xbx].NMITEMACTIVATE.iItem
    .elseif [xbx].NMHDR.code == NM_RCLICK
      mov dNode, $32($OCall(xsi.ListNode, [xbx].NMHDR.hwndFrom, [xbx].NMITEMACTIVATE.iItem))
      .if eax != -1
        mov xdi, [xbx].NMHDR.hwndFrom
        invoke GetCursorPos, addr Pnt
        xor ebx, ebx
        .if xdi == [xsi].hLargest
          inc ebx
        .endif
        OCall xsi.ShowMenu, dNode, Pnt.x, Pnt.y, ebx
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenFolder
; Purpose:    Read a folder and show it.
; Arguments:  Arg1: -> Path, can be changed. The path of a file shows its folder.
; Return:     Nothing.

Method Application.OpenFolder, uses xbx xdi xsi, pFolder:POINTER
  local cPath[ROOT_CHARS + 4]:CHR, pFile:POINTER, cIni[ROOT_CHARS]:CHR

  SetObject xsi
  ;"D:\" in the command line arrives as D:" because \" is a quotation mark
  mov xbx, pFolder
  xor ecx, ecx
  .while CHR ptr [xbx + sizeof(CHR)*xcx] != 0
    .if CHR ptr [xbx + sizeof(CHR)*xcx] == 34           ;Quotation mark
      mov CHR ptr [xbx + sizeof(CHR)*xcx], 0
      .break
    .endif
    inc ecx
  .endw
  .if CHR ptr [xbx + sizeof CHR] == ":" && CHR ptr [xbx + 2*sizeof CHR] == 0
    mov ax, CHR ptr [xbx]                               ;"D:" would be the current folder of D:
    mov cPath[0], ax
    mov cPath[sizeof CHR], ":"
    mov cPath[2*sizeof CHR], "\"
    mov cPath[3*sizeof CHR], 0
    mov eax, 3
  .else
    invoke GetFullPathNameW, xbx, ROOT_CHARS, addr cPath, addr pFile
  .endif
  .if eax != 0 && eax < ROOT_CHARS
    mov ebx, eax
    invoke GetFileAttributesW, addr cPath
    .if eax != INVALID_FILE_ATTRIBUTES && !(eax & FILE_ATTRIBUTE_DIRECTORY)
      invoke PathRemoveFileSpecW, addr cPath
      mov ebx, $32($invoke(lstrlenW, addr cPath))
      mov eax, FILE_ATTRIBUTE_DIRECTORY
    .endif
    .if eax != INVALID_FILE_ATTRIBUTES
      .if ebx > 3 && cPath[sizeof(CHR)*xbx - sizeof(CHR)] == "\"
        mov cPath[sizeof(CHR)*xbx - sizeof(CHR)], 0
      .endif
      OCall [xsi].Updates::DiskUpdate.Cancel
      mov [xsi].dChanges, 0
      mov [xsi].bRootGone, FALSE
      .if [xsi].bWatch != FALSE                         ;First, so that no change is missed
        OCall [xsi].Updates::DiskUpdate.Watch, addr cPath
      .endif
      OCall [xsi].Tree::DiskTree.Start, addr cPath
      .if eax != FALSE
        invoke lstrcpynW, addr [xsi].cRoot, addr cPath, ROOT_CHARS
        ;Progress bar: the number of the files of the last time shows how much there is to read
        mov [xsi].bWholeDrive, FALSE
        mov [xsi].cVolume[0], 0
        mov [xsi].dLastNodes, 0
        .if ebx <= 3 && [xsi].cRoot[0] != "\"
          mov [xsi].bWholeDrive, TRUE
          invoke GetVolumeNameForVolumeMountPointW, addr [xsi].cRoot, addr [xsi].cVolume, VOLUME_NAME_CHARS
          .if eax == 0
            mov [xsi].cVolume[0], 0                     ;Network, or a folder with a drive letter
          .else
            OCall xsi.GetIniName, addr cIni
            .if eax != FALSE
              invoke GetPrivateProfileInt, offset szIniDrives, addr [xsi].cVolume, 0, addr cIni
              mov [xsi].dLastNodes, eax
            .endif
          .endif
        .endif
        mov [xsi].dPermille, 0
        invoke SendMessage, [xsi].hProgress, PBM_SETPOS, 0, 0
        mov [xsi].cFind[0], 0
        mov [xsi].bSync, TRUE
        invoke SetWindowText, [xsi].hSearch, offset cIniNone
        mov [xsi].bSync, FALSE
        mov [xsi].bFindLater, FALSE
        mov [xsi].View.City.dSelected, -1
        mov [xsi].View.dClicked, -1
        mov [xsi].Types.dOnly, -1
        mov [xsi].View.City.dOnly, -1
        mov [xsi].bWasReading, TRUE
        m2z [xsi].View.r4Message
        m2z [xsi].View.City.dRoot
        OCall xsi.ShowScreen, SHOW_DISK
        OCall xsi.Refresh, FALSE
        mov [xsi].dBuildWait, 150                       ;The first blocks come soon
        OCall [xsi].View::AtlasView.Overview, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  OCall xsi.ShowPath
  DCall NULL::NeoMessageBox.Ask, [xsi].hWnd, $OfsCStr("This folder can't be found."), offset szAppTitle, \
                                 MB_OK or MB_ICONWARNING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadSums
; Purpose:    Add the sizes of the files of each type or age.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadSums, uses xbx xdi xsi
  local qNow:QWORD, dCount:DWORD, bFound:DWORD, dMask:DWORD, dHue:DWORD

  SetObject xsi
  invoke GetSystemTimeAsFileTime, addr qNow
  invoke MemZero, addr [xsi].Types.Sums, HUE_COUNT*sizeof ATLASSUM
  m2z DWORD ptr [xsi].Types.qTotal[0]
  m2z DWORD ptr [xsi].Types.qTotal[4]
  mov dMask, NODE_INSIDE
  .if [xsi].cFind[0] != 0
    mov dMask, NODE_INSIDE or NODE_MATCH
  .endif
  OCall [xsi].Tree::DiskTree.Enter
  m2m dCount, [xsi].Tree.dNodes, eax
  mov xbx, [xsi].Tree.pNodes
  .while dCount != 0
    mov eax, [xbx].DISKNODE.dFlags
    mov ecx, eax
    and ecx, dMask
    .if ecx == dMask && !(eax & (NODE_FREE or NODE_FOLDER))
      shr eax, 8                                        ;TYPE_xxx
      and eax, 0FFh
      .if [xsi].View.City.dColorMode == COLOR_AGE
        invoke AtlasAge, addr qNow, addr [xbx].DISKNODE.qTime
        add eax, HUE_AGE
      .endif
      imul eax, eax, sizeof ATLASSUM
      lea xdi, [xsi].Types.Sums
      add xdi, xax
      inc [xdi].ATLASSUM.dFiles
      mov eax, DWORD ptr [xbx].DISKNODE.qSize[0]
      mov edx, DWORD ptr [xbx].DISKNODE.qSize[4]
      add DWORD ptr [xdi].ATLASSUM.qSize[0], eax
      adc DWORD ptr [xdi].ATLASSUM.qSize[4], edx
      add DWORD ptr [xsi].Types.qTotal[0], eax
      adc DWORD ptr [xsi].Types.qTotal[4], edx
    .endif
    add xbx, sizeof DISKNODE
    dec dCount
  .endw
  OCall [xsi].Tree::DiskTree.Leave_
  OCall [xsi].Types::AtlasTypes.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Paint
; Purpose:    Paint the background of the row with the tools and a line below it.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method Application.Paint, uses xbx xsi, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  ACall xsi.Paint, pRect
  CloneRect Rct, [xsi].ToolRow, xax
  mov ebx, $32($OCall(xsi.GetColor, NTC_FACE))
  OCall xsi.FillBox, addr Rct, 0, ebx
  mov ebx, $32($OCall(xsi.Scale, 1))
  mov eax, Rct.bottom
  sub eax, ebx
  mov Rct.top, eax
  mov ebx, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
  OCall xsi.FillBox, addr Rct, 0, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Refresh
; Purpose:    Show the current state of the folder.
; Arguments:  Arg1: TRUE = the blocks move to their new places.
; Return:     Nothing.

Method Application.Refresh, uses xbx xsi, bSmooth:DWORD
  local dBegin:DWORD

  SetObject xsi
  mov dBegin, $32($invoke(GetTickCount))
  OCall xsi.FindIn, [xsi].View.City.dRoot
  xor eax, eax
  .if [xsi].cFind[0] != 0
    inc eax
  .endif
  mov [xsi].View.City.bSearch, eax
  mov [xsi].View.dSigns, 0                              ;They belong to the old blocks
  OCall [xsi].View.City::AtlasCity.Build, [xsi].View.City.dRoot, bSmooth
  OCall [xsi].View.City::AtlasCity.Recolor
  .if [xsi].View.bNear != FALSE && [xsi].View.City.dSelected != -1
    OCall [xsi].View::AtlasView.FlyTo, [xsi].View.City.dSelected ;It may have another place now
  .endif
  OCall xsi.FillContents
  OCall xsi.ReadSums
  OCall xsi.SyncLists
  OCall xsi.ShowDetails
  OCall xsi.ShowStatus
  mov ebx, $32($invoke(GetTickCount))
  mov [xsi].dBuildTick, ebx
  sub ebx, dBegin
  imul ebx, ebx, 12                                     ;Large disks: not more than 1/12 of the time
  .if ebx < BUILD_WAIT
    mov ebx, BUILD_WAIT
  .endif
  mov [xsi].dBuildWait, ebx
  mov [xsi].View.bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Run
; Purpose:    Message loop. Between the messages the 3D view moves and the disk is followed.
; Arguments:  None.
; Return:     Nothing.

Method Application.Run, uses xbx xsi
  local Msg:MSG, cClass[64]:CHR, hRoot:HWND

  SetObject xsi
  .if [xsi].hWnd == 0
    ExitMethod
  .endif
  .while TRUE
    lea xbx, Msg
    invoke PeekMessage, xbx, 0, 0, 0, PM_REMOVE
    .if eax == 0
      OCall xsi.DoIdle
      .continue
    .endif
    .break .if Msg.message == WM_QUIT
    invoke TranslateAccelerator, [xsi].hWnd, [xsi].hAccelerators, xbx
    .continue .if eax != 0
    .if Msg.message == WM_KEYDOWN
      mov xax, Msg.hwnd
      .if xax == [xsi].hSearch
        .if DWORD ptr Msg.wParam == VK_ESCAPE
          invoke SetWindowText, [xsi].hSearch, offset cIniNone
          mov xax, [xsi].View.hWnd
          invoke SetFocus, xax
          .continue
        .elseif DWORD ptr Msg.wParam == VK_RETURN || DWORD ptr Msg.wParam == VK_DOWN
          invoke SetFocus, [xsi].hContents
          .continue
        .endif
      .elseif DWORD ptr Msg.wParam == VK_RETURN && (xax == [xsi].hContents || xax == [xsi].hLargest)
        invoke SendMessage, Msg.hwnd, LVM_GETNEXTITEM, -1, LVNI_FOCUSED
        OCall xsi.UseLine, Msg.hwnd, eax
        .continue
      .elseif DWORD ptr Msg.wParam == VK_BACK && (xax == [xsi].hContents || xax == [xsi].hLargest)
        OCall xsi.GoUp
        .continue
      .endif
    .endif
    ;Tab and the access keys in a floating pane
    m2m hRoot, [xsi].hWnd, xax
    mov xbx, $invoke(GetAncestor, Msg.hwnd, GA_ROOT)
    .if xax != 0 && xax != [xsi].hWnd
      invoke GetClassName, xbx, addr cClass, lengthof(cClass)
      invoke StrComp, addr cClass, offset szNeoDockFrameClass
      .if eax == 0
        mov hRoot, xbx
      .endif
    .endif
    lea xbx, Msg
    invoke IsDialogMessage, hRoot, xbx
    .if eax == FALSE
      invoke TranslateMessage, xbx
      invoke DispatchMessage, xbx
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SaveSettings
; Purpose:    Write the settings.
; Arguments:  None.
; Return:     Nothing.

Method Application.SaveSettings, uses xbx xsi
  local cPath[MAX_PATH]:CHR, cPanes[PANES_MAX]:CHR, Place:WINDOWPLACEMENT, cValue[4]:CHR

  SetObject xsi
  OCall xsi.GetIniName, addr cPath
  .if eax != FALSE
    invoke SendMessage, [xsi].hDock, NDKM_SAVE, PANES_MAX, addr cPanes
    invoke WritePrivateProfileString, offset szIniSection, offset szIniPanes, addr cPanes, addr cPath
    mov Place.length_, sizeof Place
    invoke GetWindowPlacement, [xsi].hWnd, addr Place
    invoke WritePrivateProfileStruct, offset szIniSection, $OfsCStr("Place"), addr Place, sizeof Place, addr cPath
    mov cValue[sizeof CHR], 0
    mov eax, $ObjTmpl(NeoTheme).dMode
    add eax, "0"
    mov cValue[0], ax
    invoke WritePrivateProfileString, offset szIniSection, $OfsCStr("Mode"), addr cValue, addr cPath
    mov cValue[0], "0"
    .ifBitSet $ObjTmpl(NeoTheme).dState, NTS_TOUCH
      mov cValue[0], "1"
    .endif
    invoke WritePrivateProfileString, offset szIniSection, $OfsCStr("Touch"), addr cValue, addr cPath
    mov cValue[0], "0"
    .if [xsi].bWatch != FALSE
      mov cValue[0], "1"
    .endif
    invoke WritePrivateProfileString, offset szIniSection, $OfsCStr("Watch"), addr cValue, addr cPath
    mov cValue[0], "0"
    .if [xsi].View.City.dColorMode == COLOR_AGE
      mov cValue[0], "1"
    .endif
    invoke WritePrivateProfileString, offset szIniSection, $OfsCStr("Age"), addr cValue, addr cPath
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetColors
; Purpose:    The colors show the type or the age of the files.
; Arguments:  Arg1: TRUE = age.
; Return:     Nothing.

Method Application.SetColors, uses xbx xdi xsi, bAge:DWORD
  SetObject xsi
  m2m [xsi].View.City.dColorMode, bAge, eax
  mov xdi, $OfsCStr("File types")
  .if bAge != FALSE
    mov xdi, $OfsCStr("Age of the files")
  .endif
  mov xbx, [xsi].Types.hWnd
  invoke SendMessage, [xsi].hDock, NDKM_SETTEXT, xbx, xdi
  invoke SendMessage, [xsi].hColors, NSGM_SETCURSEL, bAge, 0
  mov [xsi].Types.dOnly, -1
  mov [xsi].View.City.dOnly, -1
  mov [xsi].Types.dCurrent, 0
  mov [xsi].Types.dFirst, 0
  mov [xsi].Types.dLines, TYPE_COUNT
  .if bAge != FALSE
    mov [xsi].Types.dFirst, HUE_AGE
    mov [xsi].Types.dLines, AGE_COUNT
  .endif
  .if [xsi].dScreen == SHOW_DISK
    OCall [xsi].View.City::AtlasCity.Recolor
    OCall xsi.ReadSums
    OCall xsi.ShowDetails
    mov [xsi].View.bDirty, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetImages
; Purpose:    Load the images of the toolbar for the colors and the size of the screen.
; Arguments:  None.
; Return:     Nothing.

Method Application.SetImages, uses xbx xdi xsi
  local dSize:DWORD, hOld:HIMAGELIST, dFirst:DWORD, hIcon:HICON

  SetObject xsi
  mov dFirst, IDI_TOOLS
  invoke AtlasDark, [xsi].pTheme
  .if eax != FALSE
    mov dFirst, IDI_TOOLS_LIGHT
  .endif
  mov eax, [xsi].dDpi
  shl eax, 16
  or eax, dFirst
  .if eax != [xsi].dLookDpi
    mov [xsi].dLookDpi, eax
    mov dSize, $32($OCall(xsi.Scale, 20))
    m2m hOld, [xsi].hImages, xax
    mov [xsi].hImages, $invoke(ImageList_Create, dSize, dSize, ILC_COLOR32, TOOL_COUNT, 0)
    xor ebx, ebx
    .while ebx < TOOL_COUNT
      mov edi, dFirst
      add edi, ebx
      mov hIcon, $invoke(LoadImage, hInstance, xdi, IMAGE_ICON, dSize, dSize, 0)
      invoke ImageList_ReplaceIcon, [xsi].hImages, -1, hIcon
      invoke DestroyIcon, hIcon
      inc ebx
    .endw
    invoke SendMessage, [xsi].hToolbar, TB_SETIMAGELIST, 0, [xsi].hImages
    .if hOld != 0
      invoke ImageList_Destroy, hOld
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowDetails
; Purpose:    Fill the pane "Details" with the selected file or folder.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowDetails, uses xbx xdi xsi
  local dNode:DWORD, pName:POINTER, dHue:DWORD, bDark:DWORD, qWhole:QWORD

  SetObject xsi
  .if [xsi].dScreen != SHOW_DISK
    ExitMethod
  .endif
  mov eax, [xsi].View.City.dSelected
  .if eax == -1
    mov eax, [xsi].View.City.dRoot
  .endif
  mov dNode, eax
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].View.City.dRoot
  mov xcx, xax                                          ;QCopy uses eax
  QCopy qWhole, [xcx].DISKNODE.qSize
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov xbx, xax
  OCall [xsi].Tree::DiskTree.GetNodeName, dNode
  mov pName, xax
  .if dNode == 0                                        ;Here the name is the whole path
    invoke PathFindFileName, pName
    mov pName, xax
  .endif
  lea xdi, [xsi].Details
  invoke lstrcpyn, addr [xdi].$Obj(AtlasDetails).cName, pName, DETAIL_CHARS
  mov dHue, $32($OCall([xsi].View.City::AtlasCity.GetHue, dNode))
  mov bDark, $32($invoke(AtlasDark, [xsi].pTheme))
  mov [xdi].$Obj(AtlasDetails).dHueColor, $32($invoke(AtlasHue, dHue, bDark))
  invoke MemZero, addr [xdi].$Obj(AtlasDetails).cRows, DETAIL_ROWS*64*sizeof(CHR)
  invoke FormatSize, addr [xbx].DISKNODE.qSize, addr [xdi].$Obj(AtlasDetails).cRows
  mov [xdi].$Obj(AtlasDetails).dShare, \
      $32($invoke(FormatShare, addr [xbx].DISKNODE.qSize, addr qWhole, addr [xdi].$Obj(AtlasDetails).cRows[64*sizeof(CHR)]))
  invoke FormatDate, addr [xbx].DISKNODE.qTime, addr [xdi].$Obj(AtlasDetails).cRows[3*64*sizeof(CHR)]
  mov eax, [xbx].DISKNODE.dFlags
  .if eax & NODE_LINK
    c2m pName, $OfsCStr("Link to another place, not counted"), xcx
  .elseif eax & NODE_LOCKED
    c2m pName, $OfsCStr("Windows does not allow reading this folder"), xcx
  .elseif eax & NODE_FOLDER
    c2m pName, $OfsCStr("Folder"), xcx
    invoke FormatCount, [xbx].DISKNODE.dFiles, addr [xdi].$Obj(AtlasDetails).cRows[2*64*sizeof(CHR)]
    invoke FormatCount, [xbx].DISKNODE.dChildren, addr [xdi].$Obj(AtlasDetails).cRows[4*64*sizeof(CHR)]
  .else
    shr eax, 8                                          ;TYPE_xxx
    and eax, 0FFh
    lea xcx, HueNames
    m2m pName, [xcx + sizeof(POINTER)*xax], xdx
  .endif
  invoke lstrcpyn, addr [xdi].$Obj(AtlasDetails).cKind, pName, 64
  OCall [xsi].Tree::DiskTree.GetPath, dNode, addr [xdi].$Obj(AtlasDetails).cPath, ROOT_CHARS
  xor eax, eax
  mov ecx, dNode
  .if ecx != [xsi].View.City.dRoot                      ;It is already open
    inc eax
  .endif
  mov [xdi].$Obj(AtlasDetails).bOpen, eax
  mov [xdi].$Obj(AtlasDetails).bButtons, TRUE
  OCall [xsi].Details::AtlasDetails.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowInFolder
; Purpose:    Go into the folder of a file and show the file there.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method Application.ShowInFolder, uses xsi, dNode:DWORD
  SetObject xsi
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov eax, [xax].DISKNODE.dParent
  OCall xsi.Go, eax
  OCall [xsi].View::AtlasView.Select, dNode
  OCall [xsi].View::AtlasView.FlyTo, dNode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowMenu
; Purpose:    Show the menu of a file or folder.
; Arguments:  Arg1: Number of the node.
;             Arg2: X position on the screen.
;             Arg3: Y position on the screen.
;             Arg4: TRUE for the list of the largest files, see UseLine.
; Return:     Nothing.
; Note:       The line in bold does the same as a double click.

Method Application.ShowMenu, uses xbx xdi xsi, dNode:DWORD, sdX:SDWORD, sdY:SDWORD, bLargest:DWORD
  local dDefault:DWORD, dParent:DWORD

  SetObject xsi
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov edi, [xax].DISKNODE.dFlags
  m2m dParent, [xax].DISKNODE.dParent, ecx
  mov xbx, $invoke(CreatePopupMenu)
  .if edi & NODE_FOLDER
    mov dDefault, IDP_ENTER
    invoke AppendMenu, xbx, MF_STRING, IDP_ENTER, $OfsCStr("&Go into this folder")
    invoke AppendMenu, xbx, MF_STRING, IDP_READ, $OfsCStr("&Read it again")
  .else
    mov dDefault, IDP_OPEN
    mov eax, dParent
    .if bLargest != FALSE && eax != [xsi].View.City.dRoot
      mov dDefault, IDP_FOLDER
      invoke AppendMenu, xbx, MF_STRING, IDP_FOLDER, $OfsCStr("Show in its &folder")
    .endif
    invoke AppendMenu, xbx, MF_STRING, IDP_OPEN, $OfsCStr("&Open")
  .endif
  invoke AppendMenu, xbx, MF_SEPARATOR, 0, NULL
  invoke AppendMenu, xbx, MF_STRING, IDP_EXPLORER, $OfsCStr("Show in &Explorer")
  invoke AppendMenu, xbx, MF_STRING, IDP_COPY, $OfsCStr("&Copy path")
  invoke SetMenuDefaultItem, xbx, dDefault, FALSE       ;In bold
  mov xax, [xsi].hWnd
  DCall xax::NeoPopupMenu.Track, [xsi].pTheme, xbx, sdX, sdY
  mov edi, eax
  invoke DestroyMenu, xbx
  .if edi == IDP_FOLDER
    OCall xsi.ShowInFolder, dNode
  .elseif edi != 0
    OCall xsi.UseNode, dNode, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowPath
; Purpose:    Show the current folder in the path bar and in the title.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowPath, uses xsi
  local cPath[ROOT_CHARS]:CHR, cTitle[ROOT_CHARS + 32]:CHR

  SetObject xsi
  mov cPath[0], 0
  .if [xsi].dScreen == SHOW_DISK
    OCall [xsi].Tree::DiskTree.GetPath, [xsi].View.City.dRoot, addr cPath, ROOT_CHARS
    invoke wsprintf, addr cTitle, $OfsCStr("%s - DiskAtlas"), addr cPath
    invoke SetWindowText, [xsi].hWnd, addr cTitle
  .else
    invoke SetWindowText, [xsi].hWnd, offset szAppTitle
  .endif
  invoke SetWindowText, [xsi].hPath, addr cPath
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowScreen
; Purpose:    Show the start page or the disk.
; Arguments:  Arg1: SHOW_xxx.
; Return:     Nothing.

Method Application.ShowScreen, uses xbx xdi xsi, dNew:DWORD
  SetObject xsi
  m2m [xsi].dScreen, dNew, eax
  mov ebx, TRUE
  .if dNew == SHOW_START
    xor ebx, ebx
    OCall [xsi].Updates::DiskUpdate.Cancel
    OCall [xsi].Tree::DiskTree.Stop
    mov [xsi].bWasReading, FALSE
    mov [xsi].bFindLater, FALSE
    OCall [xsi].Start_::AtlasStart.ReadDrives
    invoke ShowWindow, [xsi].hDock, SW_HIDE
    invoke ShowWindow, [xsi].Start_.hWnd, SW_SHOW
    mov xax, [xsi].Start_.hWnd
  .else
    invoke ShowWindow, [xsi].Start_.hWnd, SW_HIDE
    invoke ShowWindow, [xsi].hDock, SW_SHOW
    OCall xsi.FitColumns, [xsi].hContents
    OCall xsi.FitColumns, [xsi].hLargest
    mov xax, [xsi].View.hWnd
  .endif
  invoke SetFocus, xax
  invoke EnableWindow, [xsi].hSearch, ebx
  invoke EnableWindow, [xsi].hColors, ebx
  for Item, <IDM_UP, IDM_OVERVIEW, IDM_LEVEL>
    mov edi, ebx
    invoke SendMessage, [xsi].hToolbar, TB_ENABLEBUTTON, Item, xdi
  endm
  OCall xsi.ShowPath
  OCall xsi.ShowStatus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowProgress
; Purpose:    Show how much of the drive was read. For a folder a block runs, because its size is unknown.
;             The used space of the drive is not a good measure: Windows does not let us read all of it.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowProgress, uses xbx xdi xsi
  SetObject xsi
  mov edi, PROGRESS_NONE
  .if [xsi].dScreen == SHOW_DISK
    .if [xsi].Tree.bReading != FALSE
      mov edi, PROGRESS_RUN
      .if [xsi].bWholeDrive != FALSE
        mov edi, PROGRESS_PART
      .endif
    .elseif [xsi].Updates.bManual != FALSE              ;Read again
      mov edi, PROGRESS_RUN
    .endif
  .endif

  .if edi != [xsi].dProgress
    mov [xsi].dProgress, edi
    invoke GetWindowLongPtr, [xsi].hProgress, GWL_STYLE
    mov ebx, eax
    and ebx, not PBS_MARQUEE
    .if edi == PROGRESS_RUN
      or ebx, PBS_MARQUEE
    .endif
    invoke SetWindowLongPtr, [xsi].hProgress, GWL_STYLE, xbx
    xor ebx, ebx
    .if edi == PROGRESS_RUN
      inc ebx
    .endif
    invoke SendMessage, [xsi].hProgress, PBM_SETMARQUEE, xbx, 0
    mov ebx, SW_HIDE
    .if edi != PROGRESS_NONE
      mov ebx, SW_SHOWNA
    .endif
    invoke ShowWindow, [xsi].hProgress, ebx
  .endif

  .if edi == PROGRESS_PART
    mov ebx, [xsi].Tree.dNodes
    mov eax, [xsi].dLastNodes
    .if eax != 0
      sMax ebx, eax, ecx                                ;All files, known from the last time
      invoke MulDiv, [xsi].Tree.dNow, 1000, ebx
    .else
      ;Only the files found so far are known. The square is closer to the time that is needed.
      ;The list of the open folders can be short for a moment, so the bar follows slowly.
      invoke GetTickCount
      mov ecx, eax
      sub ecx, [xsi].dProgressTick
      .if ecx < PROGRESS_WAIT || [xsi].Tree.dWaiting != 0
        ExitMethod
      .endif
      mov [xsi].dProgressTick, eax
      sMax ebx, PROGRESS_NODES, ecx
      invoke MulDiv, [xsi].Tree.dNow, 1000, ebx
      imul eax, eax
      xor edx, edx
      mov ecx, 1000
      div ecx
      mov ecx, [xsi].dPermille
      .if eax > ecx
        sub eax, ecx
        shr eax, 4
        add eax, ecx
      .endif
    .endif
    .if eax > 990                                       ;100 % only at the end
      mov eax, 990
    .endif
    .if eax > [xsi].dPermille                           ;Never back
      mov [xsi].dPermille, eax
      mov ebx, eax
      invoke SendMessage, [xsi].hProgress, PBM_SETPOS, xbx, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowStatus
; Purpose:    Fill the status bar.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowStatus, uses xbx xdi xsi
  local cText[ROOT_CHARS + 64]:CHR, cCount[32]:CHR, qFree:QWORD, qTotal:QWORD, qAll:QWORD, cSize[32]:CHR

  SetObject xsi
  mov [xsi].dStatusTick, $32($invoke(GetTickCount))
  OCall xsi.ShowProgress
  .if [xsi].dScreen == SHOW_START
    invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 0, $OfsCStr("DiskAtlas only looks. It never changes a file.")
    for Part, <1, 2, 3>
      invoke SendMessage, [xsi].hStatus, SB_SETTEXT, Part, offset cIniNone
    endm
    ExitMethod
  .endif
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].View.City.dRoot
  mov xbx, xax
  mov xdi, $OfsCStr("Ready")
  .if [xsi].Tree.bReading != FALSE
    mov xdi, $OfsCStr("Reading the folders...")
  .elseif [xsi].Tree.bFull != FALSE
    mov xdi, $OfsCStr("Not complete: there are too many files for this version")
  .elseif [xsi].Updates.hFolder != 0
    mov xdi, $OfsCStr("Up to date, follows the changes on the disk")
  .endif
  invoke StrCopy, addr cText, xdi
  .if [xsi].dProgress == PROGRESS_PART
    mov eax, [xsi].dPermille
    xor edx, edx
    mov ecx, 10                                         ;0.1 % => %
    div ecx
    invoke wsprintf, addr cText, $OfsCStr("Reading the folders... %u %%"), eax
  .endif
  .if [xsi].cFind[0] != 0
    invoke FormatCount, [xsi].Tree.dFound, addr cCount
    invoke FormatSize, addr [xsi].Tree.qFoundSize, addr cSize
    invoke wsprintf, addr cText, $OfsCStr("%s found, %s"), addr cCount, addr cSize
  .elseif [xsi].Tree.dLocked != 0 && [xsi].Tree.bReading == FALSE
    invoke StrCat, addr cText, $OfsCStr(". Locked folders: ")
    invoke FormatCount, [xsi].Tree.dLocked, addr cCount
    invoke StrCat, addr cText, addr cCount
  .endif
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 0, addr cText
  invoke FormatCount, [xbx].DISKNODE.dFiles, addr cCount
  invoke wsprintf, addr cText, $OfsCStr("%s files"), addr cCount
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 1, addr cText
  invoke FormatSize, addr [xbx].DISKNODE.qSize, addr cText
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 2, addr cText
  mov cText[0], 0
  .if [xsi].cRoot[0] != "\"                             ;A network can be very slow
    invoke GetDiskFreeSpaceExW, addr [xsi].cRoot, addr qFree, addr qTotal, addr qAll
    .if eax != 0
      invoke FormatSize, addr qFree, addr cCount
      invoke FormatSize, addr qTotal, addr cSize
      invoke wsprintf, addr cText, $OfsCStr("%s free of %s"), addr cCount, addr cSize
    .endif
  .endif
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 3, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  m2z WC.hbrBackground                                  ;NeoWindow paints everything
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szApplication, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, offset szIcoName)
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SyncLists
; Purpose:    Number of lines and the selected line of both lists.
; Arguments:  None.
; Return:     Nothing.

Method Application.SyncLists, uses xbx xdi xsi
  local Item:LVITEM, dLine:DWORD, dCount:DWORD, dSelected:DWORD

  SetObject xsi
  mov [xsi].bSync, TRUE
  m2m dSelected, [xsi].View.City.dSelected, eax
  for List, <hContents, hLargest>
    mov xdi, [xsi].List
    invoke SendMessage, xdi, LVM_GETITEMCOUNT, 0, 0
    mov ebx, eax
  ifidn <List>, <hContents>
    m2m dCount, [xsi].dItems, eax
  else
    m2m dCount, [xsi].Tree.dTop, eax
  endif
    .if eax != ebx
      invoke SendMessage, xdi, LVM_SETITEMCOUNT, dCount, LVSICF_NOSCROLL
    .endif
    mov dLine, -1
    .if dSelected != -1
      xor ebx, ebx
      .while ebx < dCount
        OCall xsi.ListNode, xdi, ebx
        .if eax == dSelected
          mov dLine, ebx
          .break
        .endif
        inc ebx
      .endw
    .endif
    invoke SendMessage, xdi, LVM_GETNEXTITEM, -1, LVNI_SELECTED
    .if eax != dLine
      mov Item.stateMask, LVIS_SELECTED
      mov Item.state, 0
      invoke SendMessage, xdi, LVM_SETITEMSTATE, -1, addr Item
      .if dLine != -1
        mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
        mov Item.state, LVIS_SELECTED or LVIS_FOCUSED
        invoke SendMessage, xdi, LVM_SETITEMSTATE, dLine, addr Item
        invoke SendMessage, xdi, LVM_ENSUREVISIBLE, dLine, FALSE
      .endif
    .endif
    OCall xsi.FitColumns, xdi
    invoke InvalidateRect, xdi, NULL, FALSE
  endm
  mov [xsi].bSync, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateDisk
; Purpose:    Show what was read or has changed on the disk, and the result of a search.
; Arguments:  None.
; Return:     Nothing.

Method Application.UpdateDisk, uses xbx xsi
  local dTick:DWORD, cIni[ROOT_CHARS]:CHR, cNumber[16]:CHR

  SetObject xsi
  .if [xsi].dScreen != SHOW_DISK
    ExitMethod
  .endif
  mov dTick, $32($invoke(GetTickCount))
  .if [xsi].bFindLater != FALSE
    sub eax, [xsi].dFindTick
    .if eax >= TYPE_WAIT
      mov [xsi].bFindLater, FALSE
      invoke GetWindowText, [xsi].hSearch, addr [xsi].cFind, DISK_FIND_CHARS
      OCall xsi.Refresh, TRUE
    .endif
  .endif

  ;The picture grows while the disk is read
  .if [xsi].bWasReading != FALSE
    mov ebx, [xsi].Tree.bReading
    mov eax, dTick
    sub eax, [xsi].dBuildTick
    .if ebx == FALSE || eax >= [xsi].dBuildWait
      mov [xsi].bWasReading, ebx
      .if ebx == FALSE && [xsi].cVolume[0] != 0 && [xsi].Tree.bFull == FALSE
        OCall xsi.GetIniName, addr cIni                 ;For the progress bar of the next time
        .if eax != FALSE
          invoke wsprintf, addr cNumber, $OfsCStr("%u"), [xsi].Tree.dNodes
          invoke WritePrivateProfileString, offset szIniDrives, addr [xsi].cVolume, addr cNumber, addr cIni
        .endif
      .endif
      OCall xsi.Refresh, TRUE
      OCall [xsi].Tree::DiskTree.GetNode, 0
      .if [xax].DISKNODE.dFlags & NODE_LOCKED
        OCall [xsi].View::AtlasView.Say, $OfsCStr("Windows does not allow reading this folder")
      .endif
    .endif
    mov eax, dTick
    sub eax, [xsi].dStatusTick
    .if eax >= 200                                      ;Number of the files [ms]
      OCall xsi.ShowStatus
    .endif
  .endif

  OCall [xsi].Updates::DiskUpdate.Poll, [xsi].View.City.dRoot
  OCall [xsi].Updates::DiskUpdate.Step
  mov ebx, eax
  .if ebx & UPDATE_GONE
    OCall [xsi].View::AtlasView.Say, $OfsCStr("This folder does not exist any more")
    mov [xsi].Updates.bManual, FALSE
  .elseif ebx & UPDATE_READY
    OCall [xsi].View::AtlasView.Say, $OfsCStr("The folder was read again")
  .endif
  mov eax, ebx
  and eax, APPLY_NEW or APPLY_SIZE
  .if eax != 0
    or [xsi].dChanges, eax
    .if eax & APPLY_NEW                                 ;The files may have other numbers now
      OCall xsi.FillContents
      OCall xsi.SyncLists
    .endif
  .endif

  .if [xsi].dProgress != PROGRESS_NONE || [xsi].Updates.bManual != FALSE
    OCall xsi.ShowProgress
  .endif

  .if [xsi].dChanges != 0
    .if [xsi].bRootGone == FALSE && !(ebx & UPDATE_READY)
      ;Large disks: only a small part of the time, and not while something moves
      .if [xsi].View.bMoving != FALSE || [xsi].View.City.r4Moving != 0 || [xsi].View.bTurning != FALSE || \
          [xsi].View.dPressedPart != NEO_PART_NONE
        ExitMethod
      .endif
      mov eax, [xsi].dBuildWait
      lea ebx, [eax + 2*eax]
      .if !([xsi].dChanges & APPLY_NEW) && ebx < SIZE_WAIT
        mov ebx, SIZE_WAIT
      .endif
      invoke GetTickCount
      sub eax, [xsi].dBuildTick
      .if eax < ebx
        ExitMethod
      .endif
    .endif
    mov [xsi].dChanges, 0
    OCall xsi.Refresh, TRUE
    .if [xsi].bRootGone != FALSE
      mov [xsi].bRootGone, FALSE
      OCall xsi.ShowPath
      OCall [xsi].View::AtlasView.Overview, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UseLine
; Purpose:    Double click or Enter in a list: go into the folder or open the file. A file that is
;             deeper in the tree is shown in its folder first.
; Arguments:  Arg1: HANDLE of the list.
;             Arg2: Index of the line.
; Return:     Nothing.

Method Application.UseLine, uses xbx xsi, hList:HWND, dIndex:DWORD
  local dNode:DWORD

  SetObject xsi
  mov dNode, $32($OCall(xsi.ListNode, hList, dIndex))
  .if eax != -1
    OCall [xsi].Tree::DiskTree.GetNode, dNode
    mov ecx, [xax].DISKNODE.dFlags
    mov ebx, [xax].DISKNODE.dParent
    mov xdx, hList
    .if ecx & NODE_FOLDER
      OCall xsi.Go, dNode
    .elseif xdx == [xsi].hLargest && ebx != [xsi].View.City.dRoot
      OCall xsi.ShowInFolder, dNode
    .else
      OCall xsi.UseNode, dNode, IDP_OPEN
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UseNode
; Purpose:    Do something with a file or folder. Start screen: open the drive of the line.
; Arguments:  Arg1: Number of the node.
;             Arg2: IDP_xxx.
; Return:     Nothing.

Method Application.UseNode, uses xbx xdi xsi, dNode:DWORD, dAction:DWORD
  local Sei:SHELLEXECUTEINFOW, dChars:DWORD, hMem:HANDLE, bDone:DWORD, xBytes:XWORD

  SetObject xsi
  .if dAction == IDP_ENTER
    OCall xsi.Go, dNode
    ExitMethod
  .endif
  .if dAction == IDP_READ
    .if [xsi].Tree.bReading != FALSE
      OCall [xsi].View::AtlasView.Say, $OfsCStr("The first reading is not ready yet")
    .else
      mov [xsi].Updates.bManual, TRUE
      OCall [xsi].Updates::DiskUpdate.Mark, dNode, NODE_DEEP
      mov [xsi].View.bDirty, TRUE
    .endif
    ExitMethod
  .endif

  invoke VirtualAlloc, NULL, 2*DISK_PATH_CHARS, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  mov bDone, FALSE
  OCall [xsi].Tree::DiskTree.GetPath, dNode, xbx, DISK_PATH_CHARS
  mov dChars, eax
  .if eax != 0
    .if dAction == IDP_OPEN
      invoke MemZero, addr Sei, sizeof Sei
      mov Sei.cbSize, sizeof Sei
      m2m Sei.hwnd, [xsi].hWnd, xax
      mov Sei.lpFile, xbx
      mov Sei.nShow, SW_SHOWNORMAL
      invoke ShellExecuteExW, addr Sei                  ;Windows shows its own message after an error
      mov bDone, TRUE
    .elseif dAction == IDP_EXPLORER
      invoke ILCreateFromPathW, xbx
      .if xax != NULL
        mov xdi, xax
        invoke SHOpenFolderAndSelectItems, xdi, 0, NULL, 0
        .if eax == S_OK
          mov bDone, TRUE
        .endif
        invoke ILFree, xdi
      .endif
    .elseif dAction == IDP_COPY
      mov eax, dChars
      inc eax
      add eax, eax
      mov xBytes, xax
      mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, xBytes)
      .if xax != 0
        mov xdi, $invoke(GlobalLock, hMem)
        invoke MemClone, xdi, xbx, DWORD ptr xBytes
        invoke GlobalUnlock, hMem
        invoke OpenClipboard, [xsi].hWnd
        .if eax != 0
          invoke EmptyClipboard
          invoke SetClipboardData, CF_UNICODETEXT, hMem
          .if xax != 0
            mov bDone, TRUE
          .endif
          invoke CloseClipboard
        .endif
        .if bDone == FALSE
          invoke GlobalFree, hMem
        .else
          OCall [xsi].View::AtlasView.Say, $OfsCStr("The path is in the clipboard")
        .endif
      .endif
    .endif
  .endif
  .if bDone == FALSE
    OCall [xsi].View::AtlasView.Say, $OfsCStr("That did not work")
  .endif
  invoke VirtualFree, xbx, 0, MEM_RELEASE
MethodEnd
