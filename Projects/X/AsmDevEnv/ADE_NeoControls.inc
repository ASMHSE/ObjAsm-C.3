; ==================================================================================================
; Title:      ADE_NeoControls.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: NeoUX controls behind the ObjAsm objects.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             - The Neo controls understand the messages of the Windows controls. Each object here is the
;               ObjAsm object of a Windows control that creates the Neo control instead.
; ==================================================================================================


AdeControlID        equ   0

Object AdeScrollBar, AdeControlID, ScrollBar
  RedefineMethod    Init,           POINTER, HWND, PDEF_SCROLLBAR
ObjectEnd

Object AdeStatusbar, AdeControlID, Statusbar
  RedefineMethod    Init,           POINTER, HWND, PDEF_STATUSBAR
ObjectEnd

Object AdeTabCtrl, AdeControlID, TabCtrl
  RedefineMethod    Init,           POINTER, HWND, $ObjPtr(MaskedImageList), PDEF_TABCONTROL
ObjectEnd

Object AdeTreeView, AdeControlID, TreeView
  RedefineMethod    Init,           POINTER, HWND, $ObjPtr(MaskedImageList), PDEF_TREEVIEW
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     AdeScrollBar.Init
; Purpose:    Like ScrollBar.Init.

Method AdeScrollBar.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_SCROLLBAR
  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_SCROLLBAR
  mov eax, [xbx].dStyle
  or eax, WS_CHILD or WS_VISIBLE
  invoke CreateWindowEx, [xbx].dExStyle, offset szNeoScrollBarClass, [xbx].pTitle, eax, \
                         [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, 0
  assume xbx:NOTHING
  DCall xsi::WinControl.Init, pOwner, xax
  Subclass ScrollBar                                    ;Uses xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeStatusbar.Init
; Purpose:    Like Statusbar.Init.

Method AdeStatusbar.Init, uses xbx xdi xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_STATUSBAR
  local dPartCount:DWORD

  SetObject xsi
  mrm [xsi].pDefStruc, pDefStruc, xbx

  assume xbx:PDEF_STATUSBAR
  mov edi, [xbx].dStyle
  and edi, NOT SBARS_TOOLTIPS                           ;Tips are handled by our own tooltip control
  invoke CreateWindowEx, [xbx].dExStyle, offset szNeoStatusBarClass, NULL, \
                         edi, 0, 0, 0, 0, hParent, [xbx].xCtlID, hInstance, 0
  DCall xsi::WinControl.Init, pOwner, xax
  Subclass Statusbar                                    ;Uses xsi

  mrm dPartCount, [xbx].dCount, eax
  shl eax, $Log2(sizeof(DWORD))
  mov [xsi].pDataArray, $MemAlloc(eax)                  ;Part widths
  assume xbx:NOTHING

  invoke SendMessage, [xsi].hWnd, WM_SIZE, 0, 0
  OCall xsi.SetPartWidths

  add xbx, sizeof(DEF_STATUSBAR)
  xor edi, edi
  .while edi != dPartCount
    OCall xsi.SetPartText, edi, NULL, [xbx].DEF_STATUSBAR_PART.dStyle
    .if [xbx].DEF_STATUSBAR_PART.pTipText != NULL
      OCall xsi.SetPartTipText, edi, [xbx].DEF_STATUSBAR_PART.pTipText
    .endif
    add xbx, sizeof(DEF_STATUSBAR_PART)
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeTabCtrl.Init
; Purpose:    Like TabCtrl.Init.

Method AdeTabCtrl.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, \
                                      pImageList:$ObjPtr(MaskedImageList), pDefStruc:PDEF_TABCONTROL
  local dStyle:DWORD

  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_TABCONTROL
  mov eax, [xbx].dStyle
  or eax, WS_CLIPCHILDREN                               ;Hovering a tab must not paint the pages again
  mov dStyle, eax
  invoke CreateWindowEx, [xbx].dExStyle, offset szNeoTabClass, [xbx].pTitle, \
                         dStyle, [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, 0
  assume xbx:NOTHING
  DCall xsi::WinControl.Init, pOwner, xax

  .if pImageList != NULL
    mov xax, pImageList
    invoke SendMessage, [xsi].hWnd, TCM_SETIMAGELIST, 0, [xax].$Obj(MaskedImageList).hImageList
  .endif
  OCall [xsi].Iptor::TabIptor.Init, xsi, hParent, addr szTabCtlIptor
  Subclass TabCtrl                                      ;Uses xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeTreeView.Init
; Purpose:    Like TreeView.Init.

Method AdeTreeView.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, \
                                       pImgList:$ObjPtr(MaskedImageList), pDefStruc:PDEF_TREEVIEW
  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_TREEVIEW
  mov eax, [xbx].dStyle
  or eax, WS_CHILD or WS_VISIBLE or WS_TABSTOP          ;WS_TABSTOP: a click sets the focus
  invoke CreateWindowEx, [xbx].DEF_TREEVIEW.dExStyle, offset szNeoTreeViewClass, \
                         [xbx].pTitle, eax, \
                         [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, NULL
  assume xbx:NOTHING
  DCall xsi::WinControl.Init, pOwner, xax
  mov xbx, pImgList
  invoke SendMessage, [xsi].hWnd, TVM_SETIMAGELIST, 0, [xbx].$Obj(MaskedImageList).hImageList
  Subclass TreeView                                     ;Uses xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeTreeDragImage
; Purpose:    Image for dragging an item: its icon. NeoTreeView has no TVM_CREATEDRAGIMAGE.
; Arguments:  Arg1: Tree view HANDLE.
;             Arg2: Item HANDLE.
; Return:     xax = Image list HANDLE (ImageList_Destroy) or 0.

AdeTreeDragImage proc hTree:HWND, hItem:HTREEITEM
  local Item:TVITEM, hImages:HIMAGELIST

  mov hImages, $invoke(SendMessage, hTree, TVM_GETIMAGELIST, TVSIL_NORMAL, 0)
  .if xax != 0
    mov Item.mask_, TVIF_IMAGE or TVIF_HANDLE
    m2m Item.hItem, hItem, xax
    invoke SendMessage, hTree, TVM_GETITEM, 0, addr Item
    invoke ImageList_Merge, hImages, Item.iImage, hImages, Item.iImage, 0, 0
  .endif
  ret
AdeTreeDragImage endp

; ==================================================================================================
;    Toolbars
; ==================================================================================================

Object AdeToolbar, AdeControlID, Toolbar
  RedefineMethod    Init,           POINTER, HWND, PDEF_TOOLBAR, $ObjPtr(MaskedImageList), \
                                    $ObjPtr(MaskedImageList), $ObjPtr(MaskedImageList)
ObjectEnd

Object AdeRebar, AdeControlID, Rebar
  RedefineMethod    ChevronMenu,    PNMREBARCHEVRON
  RedefineMethod    Init,           POINTER, HWND
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.Init
; Purpose:    Like Toolbar.Init.

Method AdeToolbar.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_TOOLBAR, \
                                      pIlNormal:$ObjPtr(MaskedImageList), \
                                      pIlHot:$ObjPtr(MaskedImageList), \
                                      pIlDisabled:$ObjPtr(MaskedImageList)
  ANNOTATION use:pIlHot pIlDisabled

  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_TOOLBAR
  invoke CreateWindowEx, 0, offset szNeoToolbarClass, [xbx].pTitle, [xbx].dStyle, \
                         [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, hParent, \
                         [xbx].xCtlID, hInstance, NULL
  DCall xsi::WinControl.Init, pOwner, xax
  mov [xsi].pDefStruc, xbx                              ;Needed by the customization dialog
  .if [xbx].dCount > 0
    mov eax, [xbx].dCount
    imul eax, eax, sizeof(POINTER)
    MemAlloc xax, MEM_INIT_ZERO
    mov [xsi].pBtnTexts, xax                            ;One text PSTRING per button
  .endif
  ;All toolbars fit in one row, like those of Windows. Touch keeps the larger buttons
  invoke GetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA
  .if xax != 0
    mov [xax].$Obj(NeoToolbar).dMinSize, 24
    mov [xax].$Obj(NeoToolbar).Padding.x, 4
  .endif
  invoke SendMessage, [xsi].hWnd, TB_SETEXTENDEDSTYLE, 0, [xbx].dExStyle
  mov xax, pIlNormal
  .if xax != NULL
    invoke SendMessage, [xsi].hWnd, TB_SETIMAGELIST, 0, [xax].$Obj(MaskedImageList).hImageList
  .endif
  .if [xbx].dCount > 0
    invoke SendMessage, [xsi].hWnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0
    mov xax, xbx
    add xax, sizeof(DEF_TOOLBAR)                        ;xax -> buttons data
    invoke SendMessage, [xsi].hWnd, TB_ADDBUTTONS, [xbx].dCount, xax
    invoke SendMessage, [xsi].hWnd, TB_AUTOSIZE, 0, 0
  .endif
  assume xbx:NOTHING
  Subclass Toolbar                                      ;Uses xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.Init
; Purpose:    Like Rebar.Init.

Method AdeRebar.Init, uses xsi, pOwner:POINTER, hParent:HWND
  local Rct:RECT

  SetObject xsi
  m2m [xsi].hParent, hParent, xax
  mov [xsi].hCursorSize, $invoke(LoadCursor, 0, IDC_SIZEWE)
  mov [xsi].hCursorArrow, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke GetClientRect, hParent, addr Rct
  invoke CreateWindowEx, 0, offset szNeoRebarClass, NULL, \
                         WS_VISIBLE or WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS or CCS_NODIVIDER or \
                         CCS_NOPARENTALIGN or RBS_VARHEIGHT or RBS_BANDBORDERS, \
                         0, 0, Rct.right, 20, hParent, NULL, hInstance, NULL
  DCall xsi::WinControl.Init, pOwner, xax
  mov [xsi].dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  Subclass Rebar                                        ;Uses xsi

  ;WM_NOTIFY of the parent window
  mov [xsi].pMsgIptor, $New(RbIptor)
  OCall xax::RbIptor.Init, xsi, hParent, offset szRbMsgIptorProp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.ChevronMenu
; Purpose:    Show the buttons of a toolbar that have no space in its band in a menu. The menu is drawn
;             by the menu object of the main window.
; Arguments:  Arg1: -> NMREBARCHEVRON.
; Return:     Nothing.

Method AdeRebar.ChevronMenu, uses xbx xdi xsi, pNMREBARCHEVRON:PNMREBARCHEVRON
  local Info:TBBUTTONINFO, BandInfo:REBARBANDINFO, BtnRect:RECT, BarRect:RECT, Pnt:POINT
  local cText[256]:CHR, cItem[280]:CHR, hMenu:HMENU, dCount:DWORD, dItems:DWORD, dFlags:DWORD

  SetObject xsi
  mov xbx, pNMREBARCHEVRON
  m2m Pnt.x, [xbx].NMREBARCHEVRON.rc.left, eax
  m2m Pnt.y, [xbx].NMREBARCHEVRON.rc.bottom, eax
  invoke ClientToScreen, [xsi].hWnd, addr Pnt
  mov BandInfo.cbSize, sizeof(REBARBANDINFO)
  mov BandInfo.fMask, RBBIM_CHILD
  m2z BandInfo.hwndChild
  invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, [xbx].NMREBARCHEVRON.uBand, addr BandInfo
  mov xdi, BandInfo.hwndChild
  .if xdi != 0
    invoke GetClientRect, xdi, addr BarRect
    mov hMenu, $invoke(CreatePopupMenu)
    mov dCount, $32($invoke(SendMessage, xdi, TB_BUTTONCOUNT, 0, 0))
    m2z dItems
    xor ebx, ebx
    .while ebx < dCount
      invoke SendMessage, xdi, TB_GETITEMRECT, xbx, addr BtnRect
      mov ecx, BtnRect.right
      .if eax != FALSE && SDWORD ptr ecx > BarRect.right
        mov Info.cbSize, sizeof(TBBUTTONINFO)
        mov Info.dwMask, TBIF_BYINDEX or TBIF_IMAGE or TBIF_STATE or TBIF_TEXT or TBIF_COMMAND or TBIF_STYLE
        mov cText[0], 0
        lea xax, cText
        mov Info.pszText, xax
        mov Info.cchText, lengthof cText
        invoke SendMessage, xdi, TB_GETBUTTONINFO, xbx, addr Info
        .if Info.fsStyle & BTNS_SEP
          .if dItems != 0
            invoke StrCopy, addr cItem, $OfsCStr("-|")
            invoke AppendMenu, hMenu, MF_STRING, 0, addr cItem
          .endif
        .else
          .if Info.fsStyle & BTNS_CHECK
            invoke StrCopy, addr cItem, $OfsCStr("#|")
          .else
            invoke wsprintf, addr cItem, $OfsCStr("%d|"), Info.iImage
          .endif
          invoke StrCat, addr cItem, addr cText
          mov dFlags, MF_STRING
          .if !(Info.fsState & TBSTATE_ENABLED)
            or dFlags, MF_GRAYED
          .endif
          .if Info.fsState & TBSTATE_CHECKED
            or dFlags, MF_CHECKED
          .endif
          mov eax, Info.idCommand
          invoke AppendMenu, hMenu, dFlags, xax, addr cItem
          inc dItems
        .endif
      .endif
      inc ebx
    .endw
    .if dItems != 0
      invoke BmMenuTrack, addr $ObjTmpl(Application).SlnMgr, hMenu, Pnt.x, Pnt.y
      .if eax != 0
        invoke PostMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, xax, 0
      .endif
    .else
      invoke DestroyMenu, hMenu
    .endif
  .endif
MethodEnd
