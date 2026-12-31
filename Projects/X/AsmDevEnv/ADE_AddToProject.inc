; ==================================================================================================
; Title:      ADE_AddToProject.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - "Add to project" submenu of the context
;             menus of the Editor and of the Explorer.
; Notes:      - AtpBuildMenu fills the submenu: one popup per project of the solution, containing its
;               groups. Each group has the command IDM_ATP_FIRST + n, the group HTREEITEMs are kept in
;               AtpGroups.
;             - The submenu of the Editor (IDM_ATP_POPUP) is rebuilt on WM_INITMENUPOPUP, the one of the
;               Explorer each time its context menu is created (ExpContextMenu).
;             - If the solution has only one project, its groups are listed directly in the submenu
;               (no project popup). Solution groups stay in their own popup, above a separator.
;             - The command adds the file of the active Editor (AtpCommand) or the file selected in the
;               Explorer (AtpAddFile) to the group, like "Add active file" of the Solution Manager.
; ==================================================================================================


ATP_MAX_GROUPS      equ   IDM_ATP_LAST - IDM_ATP_FIRST + 1
ATP_NAME_CHARS      equ   128                           ;Max. chars of a name in the menu

.data?
AtpGroups           HTREEITEM   ATP_MAX_GROUPS dup(?)   ;Group of each command
dAtpCount           DWORD       ?                       ;Used entries of AtpGroups

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpItemData
; Purpose:    Get the PROJECTITEM of a TreeView item.
; Arguments:  Arg1: TreeView HANDLE.
;             Arg2: Item HTREEITEM.
; Return:     xax -> PROJECTITEM or NULL.

AtpItemData proc hTView:HWND, hItem:HTREEITEM
  local Item:TVITEM

  m2m Item.hItem, hItem, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
  mov Item.lParam, 0
  invoke SendMessage, hTView, TVM_GETITEM, 0, addr Item
  mov xax, Item.lParam                                  ;Stays 0 if failed
  ret
AtpItemData endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpMenuText
; Purpose:    Build an NeoMenu item text "|Name" (NeoMenu control chars are replaced, "&" is doubled).
; Arguments:  Arg1: -> Destination (at least 2*ATP_NAME_CHARS + 2 chars).
;             Arg2: -> Name or NULL.
; Return:     Nothing.

AtpMenuText proc uses xdi pDest:PSTRING, pName:PSTRING
  local cName[ATP_NAME_CHARS]:CHR

  mov xdi, pDest
  mov CHR ptr [xdi], "|"
  add xdi, sizeof(CHR)
  mov cName, 0
  .if pName != NULL
    invoke StrCCopy, addr cName, pName, ATP_NAME_CHARS - 1
  .endif
  invoke BmMenuCopy, xdi, addr cName, TRUE
  ret
AtpMenuText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpMenuClear
; Purpose:    Remove all items of a popup and their XMenuItems, nested popups included.
; Arguments:  Arg1: -> NeoMenu.
;             Arg2: Popup menu HANDLE.
; Return:     Nothing.

AtpMenuClear proc uses xbx pXMenu:POINTER, hPopup:HMENU
  local MII:MENUITEMINFO, dIndex:DWORD

  invoke GetMenuItemCount, hPopup
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dIndex, eax
  .while dIndex != 0
    dec dIndex
    mov MII.cbSize, sizeof(MENUITEMINFO)
    mov MII.fMask, MIIM_DATA or MIIM_SUBMENU
    mov MII.dwItemData, 0
    mov MII.hSubMenu, 0
    invoke GetMenuItemInfo, hPopup, dIndex, TRUE, addr MII
    .if eax != FALSE
      .if MII.hSubMenu != 0
        invoke AtpMenuClear, pXMenu, MII.hSubMenu       ;Items of the project popup
      .endif
      .if MII.dwItemData != 0
        mov xbx, pXMenu
        OCall [xbx].$Obj(NeoMenu).MenuItemColl::Collection.Dispose, MII.dwItemData
      .endif
    .endif
    invoke DeleteMenu, hPopup, dIndex, MF_BYPOSITION   ;Destroys a nested popup too
  .endw
  ret
AtpMenuClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpAppendGroups
; Purpose:    Append the groups of a project or of the solution to a popup and register their commands.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: TreeView HANDLE.
;             Arg3: Project or solution HTREEITEM.
; Return:     eax = Number of appended groups.

AtpAppendGroups proc hPopup:HMENU, hTView:HWND, hScope:HTREEITEM
  local hItem:HTREEITEM, dGroups:DWORD, xCmdID:XWORD
  local cText[2*ATP_NAME_CHARS + 8]:CHR

  mov dGroups, 0
  invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_CHILD, hScope
  .while xax != 0
    mov hItem, xax
    invoke AtpItemData, hTView, hItem
    .if xax != NULL && [xax].PROJECTITEM.dType == PIT_GROUP && dAtpCount < ATP_MAX_GROUPS
      invoke AtpMenuText, addr cText, [xax].PROJECTITEM.pDispName
      mov ecx, dAtpCount
      lea xdx, AtpGroups
      mov xax, hItem
      mov [xdx + sizeof(HTREEITEM)*xcx], xax
      lea eax, [ecx + IDM_ATP_FIRST]
      mov xCmdID, xax
      inc dAtpCount
      inc dGroups
      invoke AppendMenu, hPopup, MF_STRING, xCmdID, addr cText
    .endif
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, hItem
  .endw
  mov eax, dGroups
  ret
AtpAppendGroups endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpAppendScope
; Purpose:    Append a popup "Name" with the groups of a project or of the solution.
; Arguments:  Arg1: -> NeoMenu.
;             Arg2: Popup menu HANDLE.
;             Arg3: TreeView HANDLE.
;             Arg4: Project or solution HTREEITEM.
;             Arg5: -> Name.
;             Arg6: TRUE to omit the popup if there is no group (solution).
; Return:     Nothing.

AtpAppendScope proc uses xbx pXMenu:POINTER, hPopup:HMENU, hTView:HWND, hScope:HTREEITEM, \
                    pName:PSTRING, dOmitEmpty:DWORD
  local hScopeMenu:HMENU
  local cText[2*ATP_NAME_CHARS + 8]:CHR

  mov hScopeMenu, $invoke(CreatePopupMenu)
  .if xax == 0
    ret
  .endif
  invoke AtpAppendGroups, hScopeMenu, hTView, hScope
  .if eax == 0
    .if dOmitEmpty != FALSE
      invoke DestroyMenu, hScopeMenu
      ret
    .endif
    invoke AppendMenu, hScopeMenu, MF_STRING or MF_GRAYED, 0, $OfsCStr("$186")   ;No groups
  .endif
  invoke AtpMenuText, addr cText, pName
  invoke AppendMenu, hPopup, MF_POPUP or MF_STRING, hScopeMenu, addr cText
  mov xbx, pXMenu
  OCall xbx::NeoMenu.Convert, hScopeMenu, FALSE
  ret
AtpAppendScope endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpInitMenuPopup
; Purpose:    Rebuild the "Add to project" submenu of the Editor context menu.
; Arguments:  Arg1: -> Application.
;             Arg2: Popup menu HANDLE (WM_INITMENUPOPUP wParam).
; Return:     Nothing.

AtpInitMenuPopup proc uses xsi pApp:POINTER, hPopup:HMENU
  local MII:MENUITEMINFO

  mov xsi, pApp
  .if [xsi].$Obj(Application).hMenuContextEditor == 0
    ret
  .endif
  mov MII.cbSize, sizeof(MENUITEMINFO)
  mov MII.fMask, MIIM_SUBMENU
  mov MII.hSubMenu, 0
  invoke GetMenuItemInfo, [xsi].$Obj(Application).hMenuContextEditor, IDM_ATP_POPUP, FALSE, addr MII
  .if eax == FALSE
    ret
  .endif
  mov xax, MII.hSubMenu
  .if xax != 0 && xax == hPopup
    invoke AtpBuildMenu, xsi, hPopup
  .endif
  ret
AtpInitMenuPopup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpBuildMenu
; Purpose:    Fill an "Add to project" submenu with the groups of the solution and of the projects.
; Arguments:  Arg1: -> Application.
;             Arg2: Popup menu HANDLE. Its old items are removed.
; Return:     Nothing.

AtpBuildMenu proc uses xdi xsi pApp:POINTER, hPopup:HMENU
  local hTView:HWND, hProject:HTREEITEM, pScopeName:PSTRING
  local hSolution:HTREEITEM, hSingle:HTREEITEM, dProjects:DWORD

  mov xsi, pApp
  lea xdi, [xsi].$Obj(Application).Menu                 ;xdi -> NeoMenu
  invoke AtpMenuClear, xdi, hPopup
  mov dAtpCount, 0

  ;The groups of the solution, then the projects and their groups
  m2m hTView, [xsi].$Obj(Application).SlnMgr.TView.hWnd, xax
  .ifBitClr [xsi].$Obj(Application).SlnMgr.dFlags, SMF_EMPTY
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_ROOT, 0
    mov hSolution, xax
    invoke AtpItemData, hTView, hSolution
    .if xax != NULL
      m2m pScopeName, [xax].PROJECTITEM.pDispName, xcx
      invoke AtpAppendScope, xdi, hPopup, hTView, hSolution, pScopeName, TRUE
    .endif

    ;Count the projects
    mov dProjects, 0
    invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_CHILD, hSolution
    .while xax != 0
      mov hProject, xax
      invoke AtpItemData, hTView, hProject
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_PROJECT
        m2m hSingle, hProject, xax
        inc dProjects
      .endif
      invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, hProject
    .endw

    .if dProjects == 1
      ;Only one project: its groups directly, no project selection
      invoke GetMenuItemCount, hPopup
      .if eax != 0                                      ;Popup of the solution groups
        invoke AppendMenu, hPopup, MF_STRING or MF_DISABLED, 0, $OfsCStr("-|")
      .endif
      invoke AtpAppendGroups, hPopup, hTView, hSingle
      .if eax == 0
        invoke AppendMenu, hPopup, MF_STRING or MF_GRAYED, 0, $OfsCStr("$186") ;No groups
      .endif
    .else
      invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_CHILD, hSolution
      .while xax != 0
        mov hProject, xax
        invoke AtpItemData, hTView, hProject
        .if xax != NULL && [xax].PROJECTITEM.dType == PIT_PROJECT
          m2m pScopeName, [xax].PROJECTITEM.pDispName, xcx
          invoke AtpAppendScope, xdi, hPopup, hTView, hProject, pScopeName, FALSE
        .endif
        invoke SendMessage, hTView, TVM_GETNEXTITEM, TVGN_NEXT, hProject
      .endw
    .endif
  .endif

  invoke GetMenuItemCount, hPopup
  .if eax == 0
    invoke AppendMenu, hPopup, MF_STRING or MF_GRAYED, 0, $OfsCStr("$185")     ;No projects
  .endif
  OCall xdi::NeoMenu.Convert, hPopup, FALSE               ;Owner drawn like all other items
  ret
AtpBuildMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpCommand
; Purpose:    Add the file of the active Editor to the group of a menu command.
; Arguments:  Arg1: -> Application.
;             Arg2: Command ID (IDM_ATP_FIRST..IDM_ATP_LAST).
; Return:     Nothing.

AtpCommand proc uses xdi xsi pApp:POINTER, dCmdID:DWORD
  mov xsi, pApp
  OCall xsi::Application.GetActiveEditor
  .if xax == NULL
    ret
  .endif
  mov xdi, xax                                          ;xdi -> Editor
  .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_NEW_FILE
    invoke AppMsgBox, [xsi].$Obj(Application).hWnd, MSG_SAVE_BEFORE_ADD, NULL, MB_OK or MB_ICONWARNING
    ret
  .endif
  invoke AtpAddFile, xsi, dCmdID, [xdi].$Obj(Editor).pFullFileName, [xdi].$Obj(Editor).hWnd
  ret
AtpCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtpAddFile
; Purpose:    Add a file to the group of a menu command.
; Arguments:  Arg1: -> Application.
;             Arg2: Command ID (IDM_ATP_FIRST..IDM_ATP_LAST).
;             Arg3: -> Full file name.
;             Arg4: Window HANDLE of the Editor of the file or 0 if it is not open.
; Return:     Nothing.

AtpAddFile proc uses xbx xsi pApp:POINTER, dCmdID:DWORD, pFileName:PSTRING, hEditor:HWND
  local hGroup:HTREEITEM, hNewItem:HTREEITEM, Item:TVITEM

  mov xsi, pApp
  mov eax, dCmdID
  sub eax, IDM_ATP_FIRST
  .if eax >= dAtpCount
    ret
  .endif
  lea xcx, AtpGroups
  mov xax, [xcx + sizeof(HTREEITEM)*xax]
  mov hGroup, xax
  lea xbx, [xsi].$Obj(Application).SlnMgr               ;xbx -> SolutionManager

  OCall xbx::SolutionManager.FileAdd, hGroup, pFileName
  .if xax != 0
    mov hNewItem, xax
    ;Link the new item to the open Editor
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
    mov Item.lParam, 0
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
    mov xcx, Item.lParam
    .if xcx != NULL
      m2m [xcx].PROJECTITEM.hEditor, hEditor, xax
    .endif
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_EXPAND, TVE_EXPAND, hGroup
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hNewItem
    OCall xbx::SolutionManager.Changed
    .if hEditor != 0
      OCall xsi::Application.RequestOpenMarks           ;Bold: the file is open
    .endif
  .else
    invoke AppMsgBox, [xsi].$Obj(Application).hWnd, MSG_FILE_IN_PROJECT, NULL, MB_OK or MB_ICONINFORMATION
  .endif
  ret
AtpAddFile endp
