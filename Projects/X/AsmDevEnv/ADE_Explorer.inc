; ==================================================================================================
; Title:      ADE_Explorer.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: Explorer view in the panel of the Solution
;             Manager.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             - The row of tabs above the tree (hExpTab) switches between the solution (TView) and the
;               folders of the PC (hExpTree).
;             - The tree is created when it is shown for the first time. The entries of a folder are read
;               when it is opened. A timer reads the open folders of local drives again if their time of
;               the last change is different.
;             - Hidden files and folders are not shown.
;             - ADE.ini [Application] LeftView (0 = solution, 1 = Explorer) and ExplorerPath.
; ==================================================================================================


EXPV_SOLUTION       equ   0
EXPV_EXPLORER       equ   1
EXPV_GITHUB         equ   2                             ;ADE_GitHub.inc
IDC_EXP_TREE        equ   102
IDC_EXP_TAB         equ   103
IDT_EXP_REFRESH     equ   104
EXP_REFRESH         equ   2000                          ;ms
EXP_TAB_HEIGHT      equ   26                            ;At 96 DPI
EXP_SUBCLASS_ID     equ   1

;Context menu
EXPM_OPEN           equ   1
EXPM_SHELL          equ   3
EXPM_COPY           equ   4
EXPM_ACTIVE         equ   5
EXPM_REFRESH        equ   6

EXP_ITEM struct
  dAttr             DWORD     ?                         ;FILE_ATTRIBUTE_xxx
  dLoaded           DWORD     ?                         ;Folder: the entries are in the tree
  Time              FILETIME  <>                        ;Folder: last change when it was read
  sdIcon            SDWORD    ?                         ;System image list, -1 = not known yet
  dDrive            DWORD     ?                         ;DRIVE_xxx or 0 = no drive
  cName             CHR       2 dup(?)                  ;Drive: "C:\"
EXP_ITEM ends

.const
CStr szExpKeyView,  "LeftView"
CStr szExpKeyPath,  "ExplorerPath"
CStr szExpSelect,  "/select,", 22h
CStr szExpQuote,   22h
CStr szExpTabSln,   "Solution"
CStr szExpTabExp,   "Explorer"
CStr szExpTabGit,   "GitHub"
CStr szExpOpen,     "&Open"
CStr szExpShell,    "Show in &Windows Explorer"
CStr szExpCopy,     "&Copy path"
CStr szExpActive,   "Show the ac&tive file"
CStr szExpRefresh,  "&Refresh"

.data
align ALIGN_DATA
hExpTree            HWND      0
hExpTab             HWND      0
dExpView            DWORD     EXPV_SOLUTION
dExpDrives          DWORD     0                         ;GetLogicalDrives of the shown roots
dExpBusy            DWORD     FALSE                     ;The entries are being read
cExpLast            CHR       ADE_PATH_CHARS dup(0)     ;Selected entry, stored by ExpDone

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ExpNext
; Purpose:    Neighbour of an item.
; Arguments:  Arg1: Item HANDLE or 0.
;             Arg2: TVGN_xxx.
; Return:     xax = Item HANDLE or 0.

ExpNext proc hItem:HTREEITEM, dRelation:DWORD
  invoke SendMessage, hExpTree, TVM_GETNEXTITEM, dRelation, hItem
  ret
ExpNext endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpData
; Purpose:    Data of an item.
; Arguments:  Arg1: Item HANDLE.
; Return:     xax -> EXP_ITEM or NULL.

ExpData proc hItem:HTREEITEM
  local Item:TVITEM

  mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
  m2m Item.hItem, hItem, xax
  mov Item.lParam, 0
  invoke SendMessage, hExpTree, TVM_GETITEM, 0, addr Item
  mov xax, Item.lParam
  ret
ExpData endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpPath
; Purpose:    Full name of an item.
; Arguments:  Arg1: Item HANDLE.
;             Arg2: -> Buffer of ADE_PATH_CHARS characters.
; Return:     eax = TRUE or FALSE.

ExpPath proc uses xbx xdi hItem:HTREEITEM, pBuffer:PSTRING
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  .if hItem == 0
    xor eax, eax
    ret
  .endif
  mov xbx, $invoke(ExpData, hItem)
  .if xax == NULL
    ret
  .endif
  .if [xbx].EXP_ITEM.dDrive != 0
    invoke StrCopy, xdi, addr [xbx].EXP_ITEM.cName
  .else
    invoke ExpNext, hItem, TVGN_PARENT
    invoke ExpPath, xax, xdi
    .if eax == FALSE
      ret
    .endif
    invoke StrEnd, xdi
    .if CHR ptr [xax - sizeof(CHR)] != "\"
      mov CHR ptr [xax], "\"
      mov CHR ptr [xax + sizeof(CHR)], 0
    .endif
    invoke StrCCat, xdi, addr [xbx].EXP_ITEM.cName, ADE_PATH_CHARS - 1
  .endif
  mov eax, TRUE
  ret
ExpPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpCompare
; Purpose:    Order of two entries: folders first, then like the Windows Explorer.
; Arguments:  Arg1: -> EXP_ITEM.
;             Arg2: -> EXP_ITEM.
; Return:     eax < 0, = 0 or > 0. Only the same name of the same kind is 0.

ExpCompare proc uses xbx xdi pItemA:POINTER, pItemB:POINTER
  mov xbx, pItemA
  mov xdi, pItemB
  mov eax, [xbx].EXP_ITEM.dAttr
  mov ecx, [xdi].EXP_ITEM.dAttr
  and eax, FILE_ATTRIBUTE_DIRECTORY
  and ecx, FILE_ATTRIBUTE_DIRECTORY
  .if eax != ecx
    .if eax != 0
      mov eax, -1
    .else
      mov eax, 1
    .endif
    ret
  .endif
  invoke StrCmpLogicalW, addr [xbx].EXP_ITEM.cName, addr [xdi].EXP_ITEM.cName
  .if eax == 0
    invoke StrComp, addr [xbx].EXP_ITEM.cName, addr [xdi].EXP_ITEM.cName
  .endif
  ret
ExpCompare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpInsert
; Purpose:    Insert an entry.
; Arguments:  Arg1: Parent item.
;             Arg2: Previous item or TVI_FIRST.
;             Arg3: -> EXP_ITEM.
;             Arg4: -> Text.
; Return:     xax = Item HANDLE.

ExpInsert proc uses xbx hParent:HTREEITEM, hAfter:HTREEITEM, pItem:POINTER, pText:PSTRING
  local TVI:TVINSERTSTRUCT

  mov xbx, pItem
  invoke MemZero, addr TVI, sizeof(TVI)
  m2m TVI.hParent, hParent, xax
  m2m TVI.hInsertAfter, hAfter, xax
  mov TVI.item.mask_, TVIF_TEXT or TVIF_PARAM or TVIF_IMAGE or TVIF_SELECTEDIMAGE or TVIF_CHILDREN
  m2m TVI.item.pszText, pText, xax
  mov TVI.item.lParam, xbx
  mov TVI.item.iImage, I_IMAGECALLBACK                  ;Only the visible ones are asked for
  mov TVI.item.iSelectedImage, I_IMAGECALLBACK
  mov eax, [xbx].EXP_ITEM.dAttr
  .if eax & FILE_ATTRIBUTE_DIRECTORY
    mov TVI.item.cChildren, 1
  .endif
  invoke SendMessage, hExpTree, TVM_INSERTITEM, 0, addr TVI
  ret
ExpInsert endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpNewItem
; Purpose:    Create the data of an entry. TVN_DELETEITEM frees it.
; Arguments:  Arg1: -> Name.
;             Arg2: Attributes.
; Return:     xax -> EXP_ITEM or NULL.

ExpNewItem proc uses xbx pName:PSTRING, dAttr:DWORD
  invoke StrSize, pName
  add eax, sizeof(EXP_ITEM)
  MemAlloc eax, MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].EXP_ITEM.dAttr, dAttr, eax
    mov [xbx].EXP_ITEM.sdIcon, -1
    invoke StrCopy, addr [xbx].EXP_ITEM.cName, pName
    mov xax, xbx
  .endif
  ret
ExpNewItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpFolderTime
; Purpose:    Time of the last change of a folder.
; Arguments:  Arg1: -> Folder name.
;             Arg2: -> FILETIME.
; Return:     eax = TRUE or FALSE.

ExpFolderTime proc pFolder:PSTRING, pTime:POINTER
  local Data:WIN32_FILE_ATTRIBUTE_DATA

  invoke GetFileAttributesEx, pFolder, GetFileExInfoStandard, addr Data
  .if eax != FALSE
    mov xcx, pTime
    m2m [xcx].FILETIME.dwLowDateTime, Data.ftLastWriteTime.dwLowDateTime, eax
    m2m [xcx].FILETIME.dwHighDateTime, Data.ftLastWriteTime.dwHighDateTime, eax
    mov eax, TRUE
  .endif
  ret
ExpFolderTime endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpSort
; Purpose:    Sort the entries of a folder (Shell sort).
; Arguments:  Arg1: -> Array of -> EXP_ITEM.
;             Arg2: Number of entries.
; Return:     Nothing.

ExpSort proc uses xbx xdi xsi pArray:POINTER, dCount:DWORD
  local dGap:DWORD, pItem:POINTER, dPos:DWORD

  mov xsi, pArray
  mov eax, dCount
  shr eax, 1
  mov dGap, eax
  .while dGap != 0
    mov ebx, dGap
    .while ebx < dCount
      m2m pItem, POINTER ptr [xsi + sizeof(POINTER)*xbx], xax
      mov dPos, ebx
      .while TRUE
        mov edi, dPos
        .break .if edi < dGap
        sub edi, dGap
        invoke ExpCompare, POINTER ptr [xsi + sizeof(POINTER)*xdi], pItem
        .break .if SDWORD ptr eax <= 0
        mov xax, [xsi + sizeof(POINTER)*xdi]
        mov ecx, dPos
        mov [xsi + sizeof(POINTER)*xcx], xax
        mov dPos, edi
      .endw
      mov xax, pItem
      mov ecx, dPos
      mov [xsi + sizeof(POINTER)*xcx], xax
      inc ebx
    .endw
    shr dGap, 1
  .endw
  ret
ExpSort endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewFreeze
; Purpose:    Stop drawing a view of the Solution Manager window (tree, Explorer). A hidden view must
;             not be frozen: WM_SETREDRAW TRUE would make it visible, below or above the active view.
; Arguments:  Arg1: Window HANDLE or zero.
; Return:     eax = TRUE if it was frozen. Only then WM_SETREDRAW TRUE is allowed.
; Note:       The style is used, not IsWindowVisible: the parents can be frozen or hidden.

ViewFreeze proc hView:HWND
  xor eax, eax
  .if hView != 0
    invoke GetWindowLongPtr, hView, GWL_STYLE
    and eax, WS_VISIBLE
    .if eax != 0
      invoke SendMessage, hView, WM_SETREDRAW, FALSE, 0
      mov eax, TRUE
    .endif
  .endif
  ret
ViewFreeze endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpRead
; Purpose:    Read the entries of a folder. Entries that are already in the tree stay with their open
;             branches, so it is also used to refresh.
; Arguments:  Arg1: Item HANDLE of the folder.
; Return:     eax = TRUE or FALSE (no access, no disk).

ExpRead proc uses xbx xdi xsi hFolder:HTREEITEM
  local dFrozen:DWORD
  local Find:WIN32_FIND_DATA, hFind:HANDLE, dCount:DWORD, dSize:DWORD, pArray:POINTER, pFolder:POINTER
  local hChild:HTREEITEM, hPrev:HTREEITEM, hNext:HTREEITEM, sdOrder:SDWORD, dErrMode:DWORD, Item:TVITEM
  local cPath[ADE_PATH_CHARS + 8]:CHR

  invoke ExpPath, hFolder, addr cPath
  .if eax == FALSE
    ret
  .endif
  mov pFolder, $invoke(ExpData, hFolder)
  mov xbx, xax
  invoke ExpFolderTime, addr cPath, addr [xbx].EXP_ITEM.Time
  invoke StrEnd, addr cPath
  .if CHR ptr [xax - sizeof(CHR)] != "\"
    mov CHR ptr [xax], "\"
    add xax, sizeof(CHR)
  .endif
  mov CHR ptr [xax], "*"
  mov CHR ptr [xax + sizeof(CHR)], 0

  invoke SetErrorMode, SEM_FAILCRITICALERRORS           ;No question for a disk
  mov dErrMode, eax
  mov hFind, $invoke(FindFirstFile, addr cPath, addr Find)
  .if xax == INVALID_HANDLE_VALUE
    invoke GetLastError
    mov edi, eax
    invoke SetErrorMode, dErrMode
    xor eax, eax
    .if edi == ERROR_FILE_NOT_FOUND                     ;Empty root of a drive
      inc eax
    .endif
    ret
  .endif

  mov dCount, 0
  mov dSize, 256
  mov pArray, $invoke(HeapAlloc, hProcessHeap, 0, 256*sizeof(POINTER))
  .repeat
    ;Not "." and ".."
    lea xax, Find.cFileName
    .if CHR ptr [xax] == "."
      add xax, sizeof(CHR)
      .if CHR ptr [xax] == "."
        add xax, sizeof(CHR)
      .endif
    .endif
    .if CHR ptr [xax] != 0 && !(Find.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)
      mov eax, dCount
      .if eax == dSize
        shl dSize, 1
        mov eax, dSize
        shl eax, $Log2(sizeof(POINTER))
        mov edi, eax
        invoke HeapReAlloc, hProcessHeap, 0, pArray, xdi
        .break .if xax == NULL
        mov pArray, xax
      .endif
      invoke ExpNewItem, addr Find.cFileName, Find.dwFileAttributes
      .if xax != NULL
        mov xcx, pArray
        mov edx, dCount
        mov [xcx + sizeof(POINTER)*xdx], xax
        inc dCount
      .endif
    .endif
    invoke FindNextFile, hFind, addr Find
  .until eax == FALSE
  invoke FindClose, hFind
  invoke SetErrorMode, dErrMode
  invoke ExpSort, pArray, dCount

  ;Compare with the entries of the tree, both are in the same order
  mov dExpBusy, TRUE
  mov dFrozen, $32($invoke(ViewFreeze, hExpTree))
  mov hPrev, TVI_FIRST
  mov hChild, $invoke(ExpNext, hFolder, TVGN_CHILD)
  xor esi, esi
  .while TRUE
    .break .if hChild == 0 && esi >= dCount
    mov xdi, NULL
    .if esi < dCount
      mov xcx, pArray
      mov xdi, [xcx + sizeof(POINTER)*xsi]
    .endif
    .if hChild == 0
      mov sdOrder, 1
    .elseif xdi == NULL
      mov sdOrder, -1
    .else
      invoke ExpData, hChild
      invoke ExpCompare, xax, xdi
      mov sdOrder, eax
    .endif
    .if sdOrder == 0
      MemFree xdi
      m2m hPrev, hChild, xax
      mov hChild, $invoke(ExpNext, hChild, TVGN_NEXT)
      inc esi
    .elseif sdOrder < 0                                 ;It doesn't exist any more
      mov hNext, $invoke(ExpNext, hChild, TVGN_NEXT)
      invoke SendMessage, hExpTree, TVM_DELETEITEM, 0, hChild
      m2m hChild, hNext, xax
    .else
      invoke ExpInsert, hFolder, hPrev, xdi, addr [xdi].EXP_ITEM.cName
      mov hPrev, xax
      inc esi
    .endif
  .endw
  invoke HeapFree, hProcessHeap, 0, pArray

  mov xbx, pFolder
  mov [xbx].EXP_ITEM.dLoaded, TRUE
  mov Item.mask_, TVIF_HANDLE or TVIF_CHILDREN
  m2m Item.hItem, hFolder, xax
  xor eax, eax
  .if dCount != 0
    inc eax
  .endif
  mov Item.cChildren, eax
  invoke SendMessage, hExpTree, TVM_SETITEM, 0, addr Item
  .if dFrozen != FALSE
    invoke SendMessage, hExpTree, WM_SETREDRAW, TRUE, 0
  .endif
  invoke InvalidateRect, hExpTree, NULL, TRUE
  mov dExpBusy, FALSE
  mov eax, TRUE
  ret
ExpRead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpDrives
; Purpose:    Show the drives of the PC.
; Arguments:  None.
; Return:     Nothing.

ExpDrives proc uses xbx xdi xsi
  local dMask:DWORD, cRoot[4]:CHR, cLabel[64]:CHR, cText[80]:CHR, hItem:HTREEITEM, hNext:HTREEITEM
  local hPrev:HTREEITEM, dType:DWORD, dBit:DWORD

  mov dMask, $32($invoke(GetLogicalDrives))
  .if eax == dExpDrives
    ret
  .endif
  mov dExpBusy, TRUE
  mov hItem, $invoke(ExpNext, 0, TVGN_ROOT)
  mov hPrev, TVI_FIRST
  xor ebx, ebx
  .while ebx < 26
    mov dBit, 0
    bt dMask, ebx
    adc dBit, 0
    ;Is it in the tree?
    xor esi, esi
    .if hItem != 0
      mov xdi, $invoke(ExpData, hItem)
      movzx eax, CHR ptr [xdi].EXP_ITEM.cName
      sub eax, "A"
      .if eax == ebx
        inc esi
      .endif
    .endif
    .if esi != 0
      mov hNext, $invoke(ExpNext, hItem, TVGN_NEXT)
      .if dBit == 0
        invoke SendMessage, hExpTree, TVM_DELETEITEM, 0, hItem
      .else
        m2m hPrev, hItem, xax
      .endif
      m2m hItem, hNext, xax
    .elseif dBit != 0
      lea eax, [ebx + "A"]
      mov cRoot[0], ax
      mov cRoot[2], ":"
      mov cRoot[4], "\"
      mov cRoot[6], 0
      invoke GetDriveType, addr cRoot
      mov dType, eax
      mov cLabel[0], 0
      .if eax == DRIVE_FIXED                            ;Others can be slow or need a disk
        invoke GetVolumeInformation, addr cRoot, addr cLabel, lengthof cLabel, NULL, NULL, NULL, NULL, 0
      .endif
      .if cLabel[0] != 0
        invoke StrCopy, addr cText, addr cLabel
        invoke StrCat, addr cText, $OfsCStr(" (")
      .else
        mov cText[0], 0
      .endif
      invoke StrCCat, addr cText, addr cRoot, 70
      invoke StrEnd, addr cText                         ;Without "\"
      sub xax, sizeof(CHR)
      mov CHR ptr [xax], 0
      .if cLabel[0] != 0
        mov CHR ptr [xax], ")"
        mov CHR ptr [xax + sizeof(CHR)], 0
      .endif
      invoke ExpNewItem, addr cRoot, FILE_ATTRIBUTE_DIRECTORY
      .if xax != NULL
        mov xdi, xax
        m2m [xdi].EXP_ITEM.dDrive, dType, eax
        .if eax == 0
          mov [xdi].EXP_ITEM.dDrive, DRIVE_NO_ROOT_DIR
        .endif
        invoke ExpInsert, TVI_ROOT, hPrev, xdi, addr cText
        mov hPrev, xax
      .endif
    .endif
    inc ebx
  .endw
  m2m dExpDrives, dMask, eax
  mov dExpBusy, FALSE
  ret
ExpDrives endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpSync
; Purpose:    Read the open folders of a branch again if they have changed.
; Arguments:  Arg1: Item HANDLE of a folder.
;             Arg2: TRUE = read them in any case.
; Return:     Nothing.

ExpSync proc uses xbx xdi hFolder:HTREEITEM, dForce:DWORD
  local Time:FILETIME, cPath[ADE_PATH_CHARS]:CHR

  invoke SendMessage, hExpTree, TVM_GETITEMSTATE, hFolder, TVIS_EXPANDED
  .if !(eax & TVIS_EXPANDED)
    ;Closed: read when it is opened again. Closed branches inside stay closed
    mov xbx, $invoke(ExpData, hFolder)
    .if xax != NULL && dForce != FALSE && [xbx].EXP_ITEM.dLoaded != FALSE
      invoke ExpRead, hFolder
    .endif
    ret
  .endif
  mov xbx, $invoke(ExpData, hFolder)
  .if xax == NULL
    ret
  .endif
  invoke ExpPath, hFolder, addr cPath
  invoke ExpFolderTime, addr cPath, addr Time
  .if eax == FALSE
    ret                                                 ;Its parent removes it
  .endif
  mov eax, Time.dwLowDateTime
  mov ecx, Time.dwHighDateTime
  .if dForce != FALSE || eax != [xbx].EXP_ITEM.Time.dwLowDateTime || ecx != [xbx].EXP_ITEM.Time.dwHighDateTime
    invoke ExpRead, hFolder
  .endif

  mov xdi, $invoke(ExpNext, hFolder, TVGN_CHILD)
  .while xdi != 0
    mov xbx, $invoke(ExpData, xdi)
    .break .if xax == NULL
    .break .if !([xbx].EXP_ITEM.dAttr & FILE_ATTRIBUTE_DIRECTORY) ;The folders come first
    .if [xbx].EXP_ITEM.dLoaded != FALSE
      invoke ExpSync, xdi, dForce
    .endif
    mov xdi, $invoke(ExpNext, xdi, TVGN_NEXT)
  .endw
  ret
ExpSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpTimer
; Purpose:    Show changes of the drives and of the open folders.

ExpTimer proc uses xbx xdi hWnd:HWND, uMsg:DWORD, xIDEvent:XWORD, dTime:DWORD
  .if dExpBusy != FALSE || hExpTree == 0
    ret
  .endif
  invoke IsWindowVisible, hExpTree
  .if eax == FALSE
    ret
  .endif
  invoke GetForegroundWindow
  .if xax != $ObjTmpl(Application).hWnd
    ret
  .endif
  invoke ExpDrives
  mov xbx, $invoke(ExpNext, 0, TVGN_ROOT)
  .while xbx != 0
    mov xdi, $invoke(ExpData, xbx)
    .break .if xax == NULL
    .if [xdi].EXP_ITEM.dDrive == DRIVE_FIXED
      invoke ExpSync, xbx, FALSE
    .endif
    mov xbx, $invoke(ExpNext, xbx, TVGN_NEXT)
  .endw
  ret
ExpTimer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpReveal
; Purpose:    Open the folders of a file and select it.
; Arguments:  Arg1: -> Full file or folder name.
; Return:     eax = TRUE if it was found.

ExpReveal proc uses xbx xdi xsi pPath:PSTRING
  local hItem:HTREEITEM, cPart[MAX_PATH]:CHR, dFound:DWORD

  mov xsi, pPath
  .if hExpTree == 0 || CHR ptr [xsi] == 0 || CHR ptr [xsi + sizeof(CHR)] != ":"
    xor eax, eax                                        ;Not on a drive
    ret
  .endif
  mov hItem, $invoke(ExpNext, 0, TVGN_ROOT)
  .while hItem != 0
    mov xbx, $invoke(ExpData, hItem)
    mov ax, CHR ptr [xbx].EXP_ITEM.cName
    mov cx, CHR ptr [xsi]
    and ecx, 0FFDFh                                     ;Upper case
    .break .if ax == cx
    mov hItem, $invoke(ExpNext, hItem, TVGN_NEXT)
  .endw
  .if hItem == 0
    xor eax, eax
    ret
  .endif
  add xsi, 2*sizeof(CHR)
  mov dFound, TRUE
  .while TRUE
    .while CHR ptr [xsi] == "\"
      add xsi, sizeof(CHR)
    .endw
    .break .if CHR ptr [xsi] == 0
    lea xdi, cPart
    xor ecx, ecx
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "\" && ecx < MAX_PATH - 1
      mov ax, [xsi]
      mov [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      inc ecx
    .endw
    mov CHR ptr [xdi], 0

    mov xbx, $invoke(ExpData, hItem)
    .if [xbx].EXP_ITEM.dLoaded == FALSE
      invoke ExpRead, hItem
    .endif
    invoke SendMessage, hExpTree, TVM_EXPAND, TVE_EXPAND, hItem
    mov xdi, $invoke(ExpNext, hItem, TVGN_CHILD)
    .while xdi != 0
      mov xbx, $invoke(ExpData, xdi)
      invoke lstrcmpi, addr [xbx].EXP_ITEM.cName, addr cPart
      .break .if eax == 0
      mov xdi, $invoke(ExpNext, xdi, TVGN_NEXT)
    .endw
    .if xdi == 0
      mov dFound, FALSE                                 ;Deleted or hidden: the folder is shown
      .break
    .endif
    mov hItem, xdi
  .endw
  invoke SendMessage, hExpTree, TVM_SELECTITEM, TVGN_CARET, hItem
  invoke SendMessage, hExpTree, TVM_ENSUREVISIBLE, 0, hItem
  mov eax, dFound
  ret
ExpReveal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpRevealActive
; Purpose:    Show the file of the active editor.
; Arguments:  None.
; Return:     eax = TRUE if it was found.

ExpRevealActive proc
  OCall $ObjTmpl(Application)::Application.GetActiveEditor
  .if xax != NULL
    .ifBitClr [xax].$Obj(Editor).dFlags, EDF_NEW_FILE
      mov xax, [xax].$Obj(Editor).pFullFileName
      .if xax != NULL
        invoke ExpReveal, xax
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
ExpRevealActive endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpImages
; Purpose:    Set the icons of the system and the height of the rows (zoom, DPI).
; Arguments:  None.
; Return:     Nothing.

ExpImages proc uses xbx
  local pIL:POINTER, dList:DWORD, LogFont:LOGFONT

  .if hExpTree != 0
    lea xbx, $ObjTmpl(Application).SlnMgr
    mov dList, SHIL_SMALL
    invoke GetSystemMetrics, SM_CXSMICON
    add eax, 6
    .if eax < [xbx].$Obj(SolutionManager).dIconSize
      mov dList, SHIL_LARGE
    .endif
    mov pIL, NULL
    invoke SHGetImageList, dList, offset IID_ADE_IImageList, addr pIL
    .if pIL != NULL
      invoke SendMessage, hExpTree, TVM_SETIMAGELIST, TVSIL_NORMAL, pIL   ;Not destroyed: of the system
    .endif
    .if [xbx].$Obj(SolutionManager).hZoomFont != 0
      invoke SendMessage, hExpTree, WM_SETFONT, [xbx].$Obj(SolutionManager).hZoomFont, TRUE
    .endif
    invoke SlnRowHeight, hExpTree
  .endif
  ret
ExpImages endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpColors
; Purpose:    Same colors as the tree of the solution.
; Arguments:  None.
; Return:     Nothing.

ExpColors proc uses xbx
  .if hExpTree != 0
    lea xbx, $ObjTmpl(Application).SlnMgr
    invoke SendMessage, hExpTree, TVM_SETTEXTCOLOR, 0, [xbx].$Obj(SolutionManager).ForeColor
    invoke SendMessage, hExpTree, TVM_SETBKCOLOR,   0, [xbx].$Obj(SolutionManager).BackColor
    invoke SendMessage, hExpTree, TVM_SETLINECOLOR, 0, [xbx].$Obj(SolutionManager).LineColor
    invoke InvalidateRect, hExpTree, NULL, TRUE
  .endif
  ret
ExpColors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpTexts
; Purpose:    Texts of the tabs in the language of ADE.
; Arguments:  None.
; Return:     Nothing.

ExpTexts proc
  local Item:TCITEM

  .if hExpTab != 0
    mov Item.mask_, TCIF_TEXT
    mov Item.pszText, $invoke(AppTrStr, addr szExpTabSln)
    invoke SendMessage, hExpTab, TCM_SETITEM, 0, addr Item
    mov Item.pszText, $invoke(AppTrStr, addr szExpTabExp)
    invoke SendMessage, hExpTab, TCM_SETITEM, 1, addr Item
    mov Item.pszText, $invoke(AppTrStr, addr szExpTabGit)
    invoke SendMessage, hExpTab, TCM_SETITEM, 2, addr Item
  .endif
  ret
ExpTexts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpCreateTab
; Purpose:    Create the row of tabs (SolutionManager.Init).
; Arguments:  Arg1: Parent window HANDLE.
; Return:     Nothing.

ExpCreateTab proc hParent:HWND
  local Item:TCITEM

  invoke CreateWindowEx, 0, offset szNeoTabClass, NULL, WS_CHILD or WS_VISIBLE, 0, 0, 0, 0, \
                         hParent, IDC_EXP_TAB, hInstance, 0
  mov hExpTab, xax
  mov Item.mask_, TCIF_TEXT
  c2m Item.pszText, offset szExpTabSln, xax
  invoke SendMessage, hExpTab, TCM_INSERTITEM, 0, addr Item
  c2m Item.pszText, offset szExpTabExp, xax
  invoke SendMessage, hExpTab, TCM_INSERTITEM, 1, addr Item
  c2m Item.pszText, offset szExpTabGit, xax
  invoke SendMessage, hExpTab, TCM_INSERTITEM, 2, addr Item
  ret
ExpCreateTab endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpTreeProc
; Purpose:    Subclass of the tree: <CTRL> + wheel zooms both trees.

ExpTreeProc proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  .if uMsg == WM_MOUSEWHEEL
    mov xax, wParam
    .ifBitSet eax, MK_CONTROL
      lea xbx, $ObjTmpl(Application).SlnMgr
      shr eax, 16
      movsx ecx, ax
      .if SDWORD ptr ecx > 0
        invoke MulDiv, [xbx].$Obj(SolutionManager).dZoomFactor, 11, 10
        OCall xbx::SolutionManager.Zoom, eax, TRUE
      .elseif SDWORD ptr ecx < 0
        invoke MulDiv, [xbx].$Obj(SolutionManager).dZoomFactor, 10, 11
        OCall xbx::SolutionManager.Zoom, eax, TRUE
      .endif
      xor eax, eax
      ret
    .endif
  .elseif uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset ExpTreeProc, EXP_SUBCLASS_ID
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
ExpTreeProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpShow
; Purpose:    Switch the panel to the solution or to the Explorer.
; Arguments:  Arg1: EXPV_SOLUTION or EXPV_EXPLORER.
; Return:     Nothing.

ExpShow proc uses xbx dView:DWORD
  local dNew:DWORD, cPath[ADE_PATH_CHARS]:CHR

  lea xbx, $ObjTmpl(Application).SlnMgr
  m2m dExpView, dView, eax
  mov dNew, FALSE
  .if eax == EXPV_EXPLORER && hExpTree == 0
    invoke CreateWindowEx, 0, offset szNeoTreeViewClass, NULL, \
                           WS_CHILD or WS_TABSTOP or TVS_HASBUTTONS or TVS_LINESATROOT or TVS_SHOWSELALWAYS, \
                           0, 0, 0, 0, \
                           [xbx].$Obj(SolutionManager).hWnd, IDC_EXP_TREE, hInstance, 0
    mov hExpTree, xax
    invoke SetWindowSubclass, hExpTree, offset ExpTreeProc, EXP_SUBCLASS_ID, 0
    invoke ExpImages
    invoke ExpColors
    invoke ExpDrives
    invoke SetTimer, [xbx].$Obj(SolutionManager).hWnd, IDT_EXP_REFRESH, EXP_REFRESH, offset ExpTimer
    mov dNew, TRUE
  .endif
  .if dView == EXPV_GITHUB
    invoke GitPanelCreate, [xbx].$Obj(SolutionManager).hWnd
  .endif
  invoke SendMessage, hExpTab, TCM_SETCURSEL, dView, 0
  invoke SendMessage, [xbx].$Obj(SolutionManager).hWnd, WM_SIZE, 0, 0
  .if dView == EXPV_EXPLORER
    invoke ShowWindow, hExpTree, SW_SHOWNA
    invoke ShowWindow, [xbx].$Obj(SolutionManager).TView.hWnd, SW_HIDE
    .if hGitPanel != 0
      invoke ShowWindow, hGitPanel, SW_HIDE
    .endif
    .if dNew != FALSE
      ;First time: the active file, else the last place
      invoke ExpRevealActive
      .if eax == FALSE
        invoke GetPrivateProfileString, addr szAppSection, addr szExpKeyPath, $OfsCStr(" "), \
                                        addr cPath, lengthof cPath, $ObjTmpl(Application).pIniFile
        invoke ExpReveal, addr cPath
      .endif
    .endif
  .elseif dView == EXPV_GITHUB
    invoke ShowWindow, hGitPanel, SW_SHOWNA
    invoke ShowWindow, [xbx].$Obj(SolutionManager).TView.hWnd, SW_HIDE
    .if hExpTree != 0
      invoke ShowWindow, hExpTree, SW_HIDE
    .endif
    invoke GitPanelShow
  .else
    .if hGitPanel != 0
      invoke ShowWindow, hGitPanel, SW_HIDE
    .endif
    invoke ShowWindow, [xbx].$Obj(SolutionManager).TView.hWnd, SW_SHOWNA
    .if hExpTree != 0
      invoke ShowWindow, hExpTree, SW_HIDE
    .endif
  .endif
  ret
ExpShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpSetView
; Purpose:    ExpShow by the user: the view is stored and gets the focus.
; Arguments:  Arg1: EXPV_xxx.
; Return:     Nothing.

ExpSetView proc dView:DWORD
  invoke ExpShow, dView
  .if dView == EXPV_EXPLORER
    invoke SetFocus, hExpTree
    invoke WritePrivateProfileString, addr szAppSection, addr szExpKeyView, $OfsCStr("1"), $ObjTmpl(Application).pIniFile
  .elseif dView == EXPV_GITHUB
    invoke SetFocus, hGitPanel
    invoke WritePrivateProfileString, addr szAppSection, addr szExpKeyView, $OfsCStr("2"), $ObjTmpl(Application).pIniFile
  .else
    invoke SetFocus, $ObjTmpl(Application).SlnMgr.TView.hWnd
    invoke WritePrivateProfileString, addr szAppSection, addr szExpKeyView, $OfsCStr("0"), $ObjTmpl(Application).pIniFile
  .endif
  ret
ExpSetView endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpStart
; Purpose:    Show the view of the last time (start of ADE).
; Arguments:  None.
; Return:     Nothing.

ExpStart proc
  invoke SlnRowHeight, $ObjTmpl(Application).SlnMgr.TView.hWnd
  invoke GetPrivateProfileInt, addr szAppSection, addr szExpKeyView, 0, $ObjTmpl(Application).pIniFile
  .if eax == EXPV_EXPLORER
    invoke ExpShow, EXPV_EXPLORER
  .elseif eax == EXPV_GITHUB
    invoke ExpShow, EXPV_GITHUB
  .endif
  ret
ExpStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpDone
; Purpose:    Store the selected place (Application.Done).
; Arguments:  None.
; Return:     Nothing.

ExpDone proc
  invoke GitStop                                        ;ADE_Git.inc
  ;The windows no longer exist
  mov hExpTree, 0
  mov hExpTab, 0
  .if cExpLast[0] != 0 && $ObjTmpl(Application).pIniFile != NULL
    invoke WritePrivateProfileString, addr szAppSection, addr szExpKeyPath, addr cExpLast, $ObjTmpl(Application).pIniFile
  .endif
  ret
ExpDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpOpen
; Purpose:    Open the selected file like an argument of ADE.exe: editor, project, solution or workspace.
; Arguments:  Arg1: Item HANDLE.
; Return:     Nothing.

ExpOpen proc uses xbx hItem:HTREEITEM
  local cPath[ADE_PATH_CHARS]:CHR

  .if hItem != 0
    mov xbx, $invoke(ExpData, hItem)
    .if xax != NULL
      .if [xbx].EXP_ITEM.dAttr & FILE_ATTRIBUTE_DIRECTORY
        invoke SendMessage, hExpTree, TVM_EXPAND, TVE_TOGGLE, hItem
      .else
        invoke ExpPath, hItem, addr cPath
        OCall $ObjTmpl(Application)::Application.OpenArgument, addr cPath
      .endif
    .endif
  .endif
  ret
ExpOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpIcon
; Purpose:    Icon of an entry in the system image list. Files: by the type, without reading them.
; Arguments:  Arg1: -> EXP_ITEM.
; Return:     eax = Index.

ExpIcon proc uses xbx pItem:POINTER
  local SFI:SHFILEINFO, SII:SHSTOCKICONINFO, dID:DWORD

  mov xbx, pItem
  .if [xbx].EXP_ITEM.sdIcon == -1
    mov [xbx].EXP_ITEM.sdIcon, 0
    mov ecx, [xbx].EXP_ITEM.dDrive
    .if ecx != 0
      mov dID, SIID_DRIVEFIXED
      .if ecx == DRIVE_REMOVABLE
        mov dID, SIID_DRIVEREMOVE
      .elseif ecx == DRIVE_REMOTE
        mov dID, SIID_DRIVENET
      .elseif ecx == DRIVE_CDROM
        mov dID, SIID_DRIVECD
      .endif
      invoke MemZero, addr SII, sizeof(SII)
      mov SII.cbSize, sizeof(SHSTOCKICONINFO)
      invoke SHGetStockIconInfo, dID, SHGSI_SYSICONINDEX, addr SII
      .if eax == S_OK
        m2m [xbx].EXP_ITEM.sdIcon, SII.iSysImageIndex, eax
      .endif
    .endif
    .if SDWORD ptr [xbx].EXP_ITEM.sdIcon <= 0
      mov ecx, [xbx].EXP_ITEM.dAttr
      and ecx, FILE_ATTRIBUTE_DIRECTORY
      .if ecx == 0
        mov ecx, FILE_ATTRIBUTE_NORMAL
      .endif
      mov dID, ecx
      invoke SHGetFileInfo, addr [xbx].EXP_ITEM.cName, dID, addr SFI, sizeof(SHFILEINFO), \
                            SHGFI_USEFILEATTRIBUTES or SHGFI_SYSICONINDEX
      .if eax != 0
        m2m [xbx].EXP_ITEM.sdIcon, SFI.iIcon, eax
      .endif
    .endif
  .endif
  mov eax, [xbx].EXP_ITEM.sdIcon
  ret
ExpIcon endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpNotify
; Purpose:    WM_NOTIFY of the tabs and of the Explorer tree.
; Arguments:  Arg1: -> NMHDR.
; Return:     xax = Result of the message.

ExpNotify proc uses xbx xdi pHdr:POINTER
  mov xbx, pHdr
  mov edi, [xbx].NMHDR.code
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax == hExpTab
    .if edi == TCN_SELCHANGE
      invoke SendMessage, hExpTab, TCM_GETCURSEL, 0, 0
      .if eax != dExpView
        invoke ExpSetView, eax
      .endif
    .endif
    xor eax, eax
    ret
  .endif

  .if edi == TVN_GETDISPINFO
    mov xax, [xbx].NMTVDISPINFO.item.lParam
    .if xax != NULL
      invoke ExpIcon, xax
      mov [xbx].NMTVDISPINFO.item.iImage, eax
      mov [xbx].NMTVDISPINFO.item.iSelectedImage, eax
    .endif

  .elseif edi == TVN_ITEMEXPANDING
    .if [xbx].NMTREEVIEW.action & TVE_EXPAND
      mov xdi, [xbx].NMTREEVIEW.itemNew.lParam
      .if xdi != NULL && [xdi].EXP_ITEM.dLoaded == FALSE
        invoke ExpRead, [xbx].NMTREEVIEW.itemNew.hItem
        .if eax == FALSE
          invoke MessageBeep, MB_ICONWARNING            ;No access or no disk
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif

  .elseif edi == TVN_ITEMEXPANDED
    ;It may have changed while it was closed
    .if ([xbx].NMTREEVIEW.action & TVE_EXPAND) && dExpBusy == FALSE
      invoke ExpSync, [xbx].NMTREEVIEW.itemNew.hItem, FALSE
    .endif

  .elseif edi == TVN_SELCHANGED
    .if [xbx].NMTREEVIEW.itemNew.hItem != 0
      invoke ExpPath, [xbx].NMTREEVIEW.itemNew.hItem, addr cExpLast
    .endif

  .elseif edi == TVN_DELETEITEM
    mov xdi, [xbx].NMTREEVIEW.itemOld.lParam
    .if xdi != NULL
      MemFree xdi
    .endif

  .elseif edi == NM_DBLCLK || edi == NM_RETURN
    invoke ExpNext, 0, TVGN_CARET
    invoke ExpOpen, xax
    mov eax, TRUE                                       ;Done, no default action
    ret
  .endif
  xor eax, eax
  ret
ExpNotify endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpShellShow
; Purpose:    Show a file or folder in the Windows Explorer. If it does not exist any more, the nearest
;             existing folder is opened.
; Arguments:  Arg1: -> Path.
; Return:     Nothing.

ExpShellShow proc pPath:PSTRING
  local cPath[ADE_PATH_CHARS]:CHR, cParams[ADE_PATH_CHARS + 16]:CHR, dGone:DWORD

  mov dGone, FALSE
  invoke StrCCopy, addr cPath, pPath, ADE_PATH_CHARS - 1
  .while TRUE
    invoke PathFileExists, addr cPath
    .break .if eax != FALSE
    mov dGone, TRUE
    invoke PathRemoveFileSpec, addr cPath
    .break .if eax == FALSE
  .endw
  .if dGone == FALSE
    invoke StrCopy, addr cParams, addr szExpSelect
  .else
    invoke StrCopy, addr cParams, addr szExpQuote
  .endif
  invoke StrCat, addr cParams, addr cPath
  invoke StrCat, addr cParams, addr szExpQuote
  invoke ShellExecute, $ObjTmpl(Application).hWnd, NULL, $OfsCStr("explorer.exe"), addr cParams, NULL, SW_SHOWNORMAL
  ret
ExpShellShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpContextMenu
; Purpose:    WM_CONTEXTMENU of the Explorer tree.
; Arguments:  Arg1: lParam of the message.
; Return:     Nothing.

ExpContextMenu proc uses xbx xdi lParam:LPARAM
  local Pnt:POINT, Hit:TVHITTESTINFO, hItem:HTREEITEM, hMenu:HMENU, hGroupMenu:HMENU
  local dFlags:DWORD, dIsFile:DWORD, dCommand:DWORD, hEditor:HWND, Rct:RECT
  local cPath[ADE_PATH_CHARS]:CHR, hMem:HANDLE

  .if DWORD ptr lParam == -1                            ;Keyboard: at the selected item
    mov hItem, $invoke(ExpNext, 0, TVGN_CARET)
    m2m HTREEITEM ptr Rct.left, hItem, xax
    invoke SendMessage, hExpTree, TVM_GETITEMRECT, TRUE, addr Rct
    m2m Pnt.x, Rct.left, eax
    m2m Pnt.y, Rct.bottom, eax
    invoke ClientToScreen, hExpTree, addr Pnt
  .else
    movsx eax, WORD ptr lParam
    mov Pnt.x, eax
    mov Hit.pt.x, eax
    movsx eax, WORD ptr lParam[2]
    mov Pnt.y, eax
    mov Hit.pt.y, eax
    invoke ScreenToClient, hExpTree, addr Hit.pt
    invoke SendMessage, hExpTree, TVM_HITTEST, 0, addr Hit
    mov hItem, xax
    .if xax != 0
      invoke SendMessage, hExpTree, TVM_SELECTITEM, TVGN_CARET, hItem
    .endif
  .endif

  mov dIsFile, FALSE
  invoke ExpPath, hItem, addr cPath
  .if eax != FALSE
    mov xbx, $invoke(ExpData, hItem)
    .if !([xbx].EXP_ITEM.dAttr & FILE_ATTRIBUTE_DIRECTORY)
      mov dIsFile, TRUE
    .endif
  .endif

  mov hMenu, $invoke(CreatePopupMenu)
  .if hItem != 0
    invoke EdModeItem, hMenu, MF_STRING, EXPM_OPEN, 0, addr szExpOpen
    .if dIsFile != FALSE
      mov hGroupMenu, $invoke(CreatePopupMenu)
      .if xax != 0
        invoke AtpBuildMenu, addr $ObjTmpl(Application), hGroupMenu
        invoke AppendMenu, hMenu, MF_POPUP or MF_STRING, hGroupMenu, $OfsCStr("$184")   ;Add to project
      .endif
    .endif
    invoke EdModeItem, hMenu, MF_STRING, 100, "-", NULL
    invoke EdModeItem, hMenu, MF_STRING, EXPM_SHELL, 0, addr szExpShell
    invoke EdModeItem, hMenu, MF_STRING, EXPM_COPY, 0, addr szExpCopy
    invoke EdModeItem, hMenu, MF_STRING, 101, "-", NULL
  .endif
  mov dFlags, MF_STRING or MF_GRAYED
  OCall $ObjTmpl(Application)::Application.GetActiveEditor
  .if xax != NULL
    .ifBitClr [xax].$Obj(Editor).dFlags, EDF_NEW_FILE
      mov dFlags, MF_STRING
    .endif
  .endif
  invoke EdModeItem, hMenu, dFlags, EXPM_ACTIVE, 0, addr szExpActive
  invoke EdModeItem, hMenu, MF_STRING, EXPM_REFRESH, 0, addr szExpRefresh
  invoke BmMenuTrack, addr $ObjTmpl(Application).SlnMgr, hMenu, Pnt.x, Pnt.y
  mov dCommand, eax

  ;The tree can have changed meanwhile: only the name is used
  .if eax == EXPM_OPEN
    invoke ExpReveal, addr cPath
    .if eax != FALSE
      invoke ExpNext, 0, TVGN_CARET
      invoke ExpOpen, xax
    .endif
  .elseif eax >= IDM_ATP_FIRST && eax <= IDM_ATP_LAST
    OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
    mov hEditor, xcx
    invoke AtpAddFile, addr $ObjTmpl(Application), dCommand, addr cPath, hEditor
  .elseif eax == EXPM_SHELL
    invoke ExpShellShow, addr cPath
  .elseif eax == EXPM_COPY
    invoke OpenClipboard, $ObjTmpl(Application).hWnd
    .if eax != FALSE
      invoke EmptyClipboard
      invoke StrSize, addr cPath
      mov edi, eax
      mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, xdi)
      .if xax != 0
        invoke GlobalLock, hMem
        mov xcx, xax
        invoke StrCopy, xcx, addr cPath
        invoke GlobalUnlock, hMem
        invoke SetClipboardData, CF_UNICODETEXT, hMem
      .endif
      invoke CloseClipboard
    .endif
  .elseif eax == EXPM_ACTIVE
    invoke ExpRevealActive
  .elseif eax == EXPM_REFRESH
    mov dExpDrives, 0
    invoke ExpDrives
    mov xbx, $invoke(ExpNext, 0, TVGN_ROOT)
    .while xbx != 0
      invoke ExpSync, xbx, TRUE
      mov xbx, $invoke(ExpNext, xbx, TVGN_NEXT)
    .endw
  .endif
  ret
ExpContextMenu endp
