; ==================================================================================================
; Title:      ADE_NeoControls.inc
; Author:     G. Friedrich
; Version:    1.1.0
; Purpose:    ObjAsm Assembler Development Environment: bars of the main window, made of NeoUX controls.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             Version 1.1.0, December 2026
;               - The objects of the Windows controls (Toolbar, Rebar, Statusbar, TreeView, TabCtrl and
;                 ScrollBar) are not used any more. A toolbar can't be dragged out of the rebar.
;             - The Neo controls understand the messages of the Windows controls. The objects here add
;               what ADE needs in addition. Controls that need nothing are plain WinPrimer objects.
; ==================================================================================================


AdeControlID        equ   0

;Property name defined by Subclass. With LoadObjects it comes from the object library. The declaration
;  prevents Subclass from defining it again (LNK2005)
externdef OA_MdiClientWnd_Subclass_0:CHR

ADE_BAND_GRIP       equ   16                            ;Gripper and borders of a rebar band, 96 DPI
ADE_BAND_CHEVRON    equ   16                            ;Chevron button of a rebar band, 96 DPI
ADE_BAND_BUTTON     equ   18                            ;Same as NEO_REBAR_CHEVRONSIZE, 96 DPI
ADE_BAND_GAP        equ   4                             ;Same as NEO_REBAR_GAP, 96 DPI
ADE_SB_GRIP         equ   17                            ;Size grip of the statusbar
ADE_SB_SUBCLASS_ID  equ   1

SBT_SUNKEN          equ   0                             ;Default style of a statusbar part

DEF_TOOLBAR struc
  xCtlID        XWORD     ?   ;Control ID
  dStyle        DWORD     ?   ;Style
  dExStyle      DWORD     ?   ;Extended style
  pTitle        PSTRING   ?   ;-> Window caption
  union
    rect        RECT      {}
    struct
      sdPosX    SDWORD    ?   ;X position
      sdPosY    SDWORD    ?   ;Y position
      dWidth    DWORD     ?   ;Width
      dHeight   DWORD     ?   ;Height
    ends
  ends
  dCount        DWORD     ?   ;Button count
DEF_TOOLBAR ends
PDEF_TOOLBAR typedef ptr DEF_TOOLBAR

DEF_STATUSBAR struc
  xCtlID        XWORD     ?   ;Control ID
  dStyle        DWORD     ?   ;Style
  dExStyle      DWORD     ?   ;Extended style
  dCount        DWORD     ?   ;Part count
DEF_STATUSBAR ends
PDEF_STATUSBAR typedef ptr DEF_STATUSBAR

DEF_STATUSBAR_PART struc
  dMaxWidth     DWORD     ?   ;Maximal width of the part in pixel
  dMinWidth     DWORD     ?   ;-2 => disappears; +2 => minimal width
  dPriority     DWORD     ?   ;Shrink/Expansion order (0 is the first that shrinks)
  dStyle        DWORD     ?   ;SBT_SUNKEN, SBT_NOBORDERS, SBT_POPOUT, SBT_OWNERDRAW
  pTipText      PSTRING   ?   ;-> Tooltip string or NULL
DEF_STATUSBAR_PART ends
PDEF_STATUSBAR_PART typedef ptr DEF_STATUSBAR_PART

; --------------------------------------------------------------------------------------------------

Object AdeStatusbar, AdeControlID, WinPrimer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, PDEF_STATUSBAR
  StaticMethod      SetPartText,    DWORD, PSTRING, DWORD
  StaticMethod      SetPartWidths

  DefineVariable    pDefStruc,      PDEF_STATUSBAR, NULL
  DefineVariable    pDataArray,     POINTER,        NULL    ;Part widths and positions
ObjectEnd

Object AdeToolbar, AdeControlID, WinPrimer
  RedefineMethod    Done
  StaticMethod      HandleNotify,   POINTER                 ;-> NMHDR
  RedefineMethod    Init,           POINTER, HWND, PDEF_TOOLBAR, $ObjPtr(MaskedImageList)
  StaticMethod      ResetButtons
  StaticMethod      SetBtnText,     DWORD, PSTRING          ;Command ID, -> Text

  DefineVariable    pDefStruc,      PDEF_TOOLBAR,   NULL    ;-> Initial button definition
  DefineVariable    pBtnTexts,      POINTER,        NULL    ;-> Array of button text PSTRINGs
ObjectEnd

Object AdeRebar, AdeControlID, WinPrimer
  StaticMethod      ChevronMenu,    POINTER                 ;-> NMREBARCHEVRON
  StaticMethod      GetBandIndex,   HWND                    ;Child window
  StaticMethod      HandleNotify,   POINTER                 ;-> NMHDR
  RedefineMethod    Init,           POINTER, HWND
  StaticMethod      InsertBand,     HWND                    ;Toolbar
  StaticMethod      UpdateBand,     HWND                    ;Toolbar
ObjectEnd

Object AdeSplitter, AdeControlID, NeoSplitter
  RedefineMethod    GetThickness
  RedefineMethod    Paint,          PRECT

  ;Margin of a neighbour that looks like a part of the bar, in pixels
  DefineVariable    sdMargin,       SDWORD,   0
  DefineVariable    sdMarginLeft,   SDWORD,   0         ;The same if it is visible on this side now
  DefineVariable    sdMarginRight,  SDWORD,   0
ObjectEnd

;Bar between the panes of a split Editor (ADE_EditorSplit.inc)
ADSN_DRAGEND        equ   -3101                         ;WM_NOTIFY code: the bar was released

Object EditorSplitter, AdeControlID, AdeSplitter
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,    DWORD, DWORD
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     AdeMdiButtons
; Purpose:    Minimize, restore and close button of a maximized MDI child. Windows shows them in the
;             menu bar of the frame window, but the menu of ADE is in the caption. See MdiButtonsPlace.

ADE_MDIBTN_WIDTH    equ   40                            ;Width of a button, 96 DPI
ADE_MDIBTN_COUNT    equ   3                             ;Parts: 1 = minimize, 2 = restore, 3 = close

CStr szAdeMdiButtonsClass, "OAC_AdeMdiButtons"

Object AdeMdiButtons, AdeControlID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetPartRect,    DWORD, PRECT
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  VirtualMethod     PaintLine,      SDWORD, SDWORD, SDWORD, SDWORD, COLORREF
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  VirtualMethod     UpdateTips
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  Embed             Tip,            NeoTooltip

  RedefineVariable  pClassName,     offset szAdeMdiButtonsClass
ObjectEnd

AdeStatusbarProc    proto :HWND, :DWORD, :WPARAM, :LPARAM, :UINT_PTR, :DWORD_PTR

.code
; ==================================================================================================
;    Statusbar
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     AdeStatusbar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method AdeStatusbar.Done, uses xsi
  SetObject xsi
  .if [xsi].pDataArray != NULL
    invoke RemoveWindowSubclass, [xsi].hWnd, offset AdeStatusbarProc, ADE_SB_SUBCLASS_ID
    MemFree [xsi].pDataArray
    mov [xsi].pDataArray, NULL
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeStatusbar.Init
; Purpose:    Create the statusbar and its parts.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_STATUSBAR, followed by the DEF_STATUSBAR_PART structures.
; Return:     Nothing.

Method AdeStatusbar.Init, uses xbx xdi xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_STATUSBAR
  local dPartCount:DWORD

  SetObject xsi
  mrm [xsi].pDefStruc, pDefStruc, xbx
  invoke CreateWindowEx, [xbx].DEF_STATUSBAR.dExStyle, offset szNeoStatusBarClass, NULL, \
                         [xbx].DEF_STATUSBAR.dStyle, 0, 0, 0, 0, hParent, \
                         [xbx].DEF_STATUSBAR.xCtlID, hInstance, 0
  ACall xsi.Init, pOwner, xax
  mrm dPartCount, [xbx].DEF_STATUSBAR.dCount, eax
  shl eax, $Log2(sizeof(DWORD))
  mov [xsi].pDataArray, $MemAlloc(eax)
  invoke SetWindowSubclass, [xsi].hWnd, offset AdeStatusbarProc, ADE_SB_SUBCLASS_ID, xsi
  invoke SendMessage, [xsi].hWnd, WM_SIZE, 0, 0         ;Sets the part widths too

  add xbx, sizeof(DEF_STATUSBAR)
  xor edi, edi
  .while edi != dPartCount
    OCall xsi.SetPartText, edi, NULL, [xbx].DEF_STATUSBAR_PART.dStyle
    .if [xbx].DEF_STATUSBAR_PART.pTipText != NULL
      invoke SendMessage, [xsi].hWnd, SB_SETTIPTEXT, edi, [xbx].DEF_STATUSBAR_PART.pTipText
    .endif
    add xbx, sizeof(DEF_STATUSBAR_PART)
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeStatusbar.SetPartText
; Purpose:    Set the text and the style of a part.
; Arguments:  Arg1: Part index.
;             Arg2: -> Text or NULL.
;             Arg3: Style, SBT_xxx.
; Return:     Nothing.

Method AdeStatusbar.SetPartText,, dIndex:DWORD, pText:PSTRING, dStyle:DWORD
  SetObject xcx
  mov eax, dStyle                                       ;SBT_xxx are already in the right position
  or eax, dIndex
  invoke SendMessage, [xcx].hWnd, SB_SETTEXT, eax, pText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeStatusbar.SetPartWidths
; Purpose:    Divide the width of the statusbar between the parts. If there is not enough space, the parts
;             shrink in the order of their priority.
; Arguments:  None.
; Return:     Nothing.

Method AdeStatusbar.SetPartWidths, uses xbx xdi xsi

  SB_WIDTH struc
    dHorzBorder   DWORD   ?
    dVertBorder   DWORD   ?
    dVertDivider  DWORD   ?
  SB_WIDTH ends

  local SBW:SB_WIDTH, Rct:RECT, pPartData:PDEF_STATUSBAR_PART
  local dPartCount:DWORD, dAvailWidth:DWORD

  SetObject xsi

  .if [xsi].pDataArray == NULL || [xsi].pDefStruc == NULL
    jmp @@EOM                                           ;Not initialized yet
  .endif

  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov ebx, Rct.right                                    ;Skip if window width = 0
  .if ebx != 0

    ;Calculate dAvailWidth = effective available width incl. vertical dividers
    invoke SendMessage, [xsi].hWnd, SB_GETBORDERS, 0, addr SBW
    mov eax, SBW.dHorzBorder
    add eax, eax
    sub ebx, eax                                        ;Subtract 2x horizontal borders
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .if eax & SBARS_SIZEGRIP
      invoke GetParent, [xsi].hWnd
      invoke IsZoomed, xax                              ;On maximized main windows
      .if eax == FALSE                                  ;  the GripSize is not shown
        sub ebx, ADE_SB_GRIP                           ;ebx = Grip width
      .endif
    .endif
    mov dAvailWidth, ebx
    test ebx, ebx                                       ;Skip if there is no space left
    jle @@EOM

    mov xbx, [xsi].pDataArray
    mov xdi, [xsi].pDefStruc
    mrm dPartCount, [xdi].DEF_STATUSBAR.dCount, ecx
    add xdi, sizeof(DEF_STATUSBAR)                      ;Skip DEF_STATUSBAR and go to
    mov pPartData, xdi                                  ;  the 1st DEF_STATUSBAR_PART

    ;Fill CurPartWidth structure with dMaxWidth
    test ecx, ecx
    .while !ZERO?
      m2m [xbx], [xdi].DEF_STATUSBAR_PART.dMaxWidth, eax
      add xdi, sizeof(DEF_STATUSBAR_PART)
      add xbx, sizeof(DWORD)
      dec ecx
    .endw

    xor ebx, ebx                                        ;ebx = Priority
    .while ebx != dPartCount
      mov xcx, pPartData
      xor eax, eax
      .while eax != dPartCount                          ;Find part with priority = ebx
        cmp ebx, [xcx].DEF_STATUSBAR_PART.dPriority
        jz @F                                           ;eax = found part index
        add xcx, sizeof(DEF_STATUSBAR_PART)
        inc eax
      .endw
      jmp @@EOM                                         ;Something went wrong with the
    @@:                                                 ;  definitions => exit
      mov xdx, [xsi].pDataArray
      lea xdi, [xdx + sizeof(DWORD)*xax]
      m2m [xdi], [xcx].DEF_STATUSBAR_PART.dMinWidth, eax

      ;Add all widths & Dividers = eax
      mov ecx, dPartCount
      mov xdx, [xsi].pDataArray                         ;xdx -> current part widths
      xor eax, eax
      .if ecx != 0
        .repeat
          add eax, [xdx]                                ;Get part width
          add eax, SBW.dVertDivider                     ;Add a vertical divider
          add xdx, sizeof(DWORD)                        ;Goto next part
          dec ecx
        .until ZERO?
        sub eax, SBW.dVertDivider                       ;Last part has no vertical divider
      .endif

      .if eax < dAvailWidth
        mov edx, dAvailWidth                            ;Calc width for this priority level
        sub edx, eax
        add [xdi], edx
        .break
      .endif
      inc ebx
    .endw

    ;Convert the widths array to a position array
    mov eax, dAvailWidth
    mov xdx, [xsi].pDataArray                           ;xdx -> part width array
    mov ecx, dPartCount
    lea xdi, [xdx + sizeof(DWORD)*xcx]                  ;Go to last part + 1
    mov edx, -1                                         ;-1 => extend to the border of the window
    test ecx, ecx
    .while !ZERO?
      sub xdi, sizeof(DWORD)
      sub eax, DWORD ptr [xdi]                          ;Subtract width before we overwrite it
      mov [xdi], edx                                    ;Store position
      sub eax, SBW.dVertDivider                         ;Calculate new position
      mov edx, eax
      dec ecx
    .endw

    invoke SendMessage, [xsi].hWnd, SB_SETPARTS, dPartCount, [xsi].pDataArray
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeStatusbarProc
; Purpose:    Subclass procedure of the statusbar: new part widths if its size changes.
; Arguments:  See SUBCLASSPROC. dwRefData -> AdeStatusbar.
; Return:     xax = Result of the message.

AdeStatusbarProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                      uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  local xResult:XWORD

  ANNOTATION use:uIdSubclass
  mov xResult, $invoke(DefSubclassProc, hWnd, uMsg, wParam, lParam)
  .if uMsg == WM_SIZE
    OCall dwRefData::AdeStatusbar.SetPartWidths
  .elseif uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset AdeStatusbarProc, ADE_SB_SUBCLASS_ID
  .endif
  mov xax, xResult
  ret
AdeStatusbarProc endp

; ==================================================================================================
;    Splitters
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     AdeSplitter.GetThickness
; Purpose:    Return the thickness of the bar. The touch mode is the one of ADE.ini. Together with the
;             margin it has a thickness that lets the thin line be exactly in the middle.
; Arguments:  None.
; Return:     eax = Pixels.

Method AdeSplitter.GetThickness, uses xbx xsi
  SetObject xsi
  invoke TouchSplitterWidth                             ;ADE_Touch.inc
  mov ebx, eax
  add ebx, [xsi].sdMargin
  invoke AdeScale, 1
  OCall xsi.FitSize, ebx, eax
  sub eax, [xsi].sdMargin
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeSplitter.Paint
; Purpose:    Paint the line and the grip in the middle of the visible gap.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method AdeSplitter.Paint, uses xsi, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  mov xcx, pRect
  CloneRect Rct, RECT ptr [xcx], xax
  mov eax, [xsi].sdMarginLeft
  sub Rct.left, eax
  mov eax, [xsi].sdMarginRight
  add Rct.right, eax
  ACall xsi.Paint, addr Rct
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorSplitter.PartCancel
; Purpose:    The mouse capture was lost: the bar stays where it is, no pane is removed.
; Arguments:  None.
; Return:     Nothing.

Method EditorSplitter.PartCancel
  SetObject xcx
  m2z [xcx].dMoved
  OCall xcx.SendNotify, NULL, ADSN_DRAGEND              ;Last call
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorSplitter.PartRelease
; Purpose:    The mouse button was released. The Editor removes the panes behind a bar at the edge.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method EditorSplitter.PartRelease,, dPart:DWORD, dInside:DWORD
  ANNOTATION use:dPart dInside
  SetObject xcx
  OCall xcx.SendNotify, NULL, ADSN_DRAGEND              ;Last call
MethodEnd

; ==================================================================================================
;    Tree view
; ==================================================================================================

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

; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method AdeToolbar.Done, uses xbx xsi
  SetObject xsi
  .if [xsi].pBtnTexts != NULL
    mov xax, [xsi].pDefStruc
    mov ebx, [xax].DEF_TOOLBAR.dCount
    .while ebx > 0
      dec ebx
      mov xax, [xsi].pBtnTexts
      invoke StrDispose, POINTER ptr [xax + sizeof(POINTER)*xbx]
    .endw
    mov xax, [xsi].pBtnTexts
    MemFree xax
    mov [xsi].pBtnTexts, NULL
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.HandleNotify
; Purpose:    Notifications of the customization dialog.
; Arguments:  Arg1: -> NMHDR.
; Return:     eax = Return value of the notification.

Method AdeToolbar.HandleNotify, uses xbx xdi xsi, pNMHDR:POINTER
  local dMaxChars:DWORD

  SetObject xsi
  mov xdi, pNMHDR
  mov xax, [xdi].NMHDR.hwndFrom
  .if xax != [xsi].hWnd
    xor eax, eax                                        ;Not from this toolbar
    ExitMethod
  .endif

  mov edx, [xdi].NMHDR.code
  .if (edx == TBN_QUERYINSERT) || (edx == TBN_QUERYDELETE)
    mov eax, TRUE                                       ;Every button can be inserted or deleted

  .elseif edx == TBN_INITCUSTOMIZE
    mov eax, TBNRF_HIDEHELP                             ;No help button

  .elseif edx == TBN_GETBUTTONINFO
    ;Return the iItem-th button of the definition. Separators are provided by the dialog itself.
    mov xbx, [xsi].pDefStruc
    .if xbx != NULL
      mov ecx, [xdi].NMTOOLBAR.iItem
      lea xdx, [xbx + sizeof(DEF_TOOLBAR)]              ;xdx -> first TBBUTTON
      xor eax, eax                                      ;eax = Button index
      .while eax < [xbx].DEF_TOOLBAR.dCount
        .ifBitClr [xdx].TBBUTTON.fsStyle, BTNS_SEP
          test ecx, ecx
          jz @@Found
          dec ecx
        .endif
        inc eax
        add xdx, sizeof(TBBUTTON)
      .endw
    .endif
    xor eax, eax                                        ;No more buttons
    ExitMethod

  @@Found:
    mov ebx, eax                                        ;ebx = Button index
    invoke MemClone, addr [xdi].NMTOOLBAR.tbButton, xdx, sizeof(TBBUTTON)
    mov xcx, [xsi].pBtnTexts
    .if xcx != NULL
      mov xax, [xcx + sizeof(POINTER)*xbx]
      .if xax != NULL
        mov [xdi].NMTOOLBAR.tbButton.iString, xax       ;Text of an inserted button
        mov ecx, [xdi].NMTOOLBAR.cchText
        .if ([xdi].NMTOOLBAR.pszText != NULL) && (SDWORD ptr ecx > 1)
          dec ecx                                       ;Room for the ZTC
          mov dMaxChars, ecx                            ;ecx would be overwritten by invoke (x64)
          invoke StrCCopy, [xdi].NMTOOLBAR.pszText, xax, dMaxChars
        .endif
      .endif
    .endif
    mov eax, TRUE

  .elseif edx == TBN_RESET
    OCall xsi.ResetButtons
    xor eax, eax

  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.Init
; Purpose:    Create the toolbar and its buttons.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_TOOLBAR, followed by the TBBUTTON structures.
;             Arg4: -> MaskedImageList.
; Return:     Nothing.

Method AdeToolbar.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_TOOLBAR, \
                                      pImages:$ObjPtr(MaskedImageList)
  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_TOOLBAR
  invoke CreateWindowEx, 0, offset szNeoToolbarClass, [xbx].pTitle, [xbx].dStyle, \
                         [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, hParent, \
                         [xbx].xCtlID, hInstance, NULL
  ACall xsi.Init, pOwner, xax
  mov [xsi].pDefStruc, xbx                              ;Needed by the customization dialog
  ;All toolbars fit in one row, like those of Windows. Touch keeps the larger buttons
  invoke GetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA
  .if xax != 0
    mov [xax].$Obj(NeoToolbar).dMinSize, 24
    mov [xax].$Obj(NeoToolbar).Padding.x, 4
  .endif
  invoke SendMessage, [xsi].hWnd, TB_SETEXTENDEDSTYLE, 0, [xbx].dExStyle
  mov xax, pImages
  invoke SendMessage, [xsi].hWnd, TB_SETIMAGELIST, 0, [xax].$Obj(MaskedImageList).hImageList
  invoke SendMessage, [xsi].hWnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0
  mov eax, [xbx].dCount
  imul eax, eax, sizeof(POINTER)
  MemAlloc xax, MEM_INIT_ZERO
  mov [xsi].pBtnTexts, xax                              ;One text PSTRING per button
  assume xbx:NOTHING
  OCall xsi.ResetButtons
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.ResetButtons
; Purpose:    Set the initial buttons with their texts.
; Arguments:  None.
; Return:     Nothing.

Method AdeToolbar.ResetButtons, uses xbx xdi xsi
  local tbbi:TBBUTTONINFO, dCmdID:DWORD

  SetObject xsi
  ;Remove all buttons
  invoke SendMessage, [xsi].hWnd, TB_BUTTONCOUNT, 0, 0
  mov ebx, eax
  .while ebx > 0
    dec ebx
    invoke SendMessage, [xsi].hWnd, TB_DELETEBUTTON, ebx, 0
  .endw

  ;Add the initial buttons and their texts
  mov xdi, [xsi].pDefStruc
  .if xdi != NULL
    .if [xdi].DEF_TOOLBAR.dCount > 0
      lea xax, [xdi + sizeof(DEF_TOOLBAR)]
      invoke SendMessage, [xsi].hWnd, TB_ADDBUTTONS, [xdi].DEF_TOOLBAR.dCount, xax
      .if [xsi].pBtnTexts != NULL
        mov tbbi.cbSize, sizeof(TBBUTTONINFO)
        mov tbbi.dwMask, TBIF_TEXT
        xor ebx, ebx
        .while ebx < [xdi].DEF_TOOLBAR.dCount
          mov xax, [xsi].pBtnTexts
          mov xax, [xax + sizeof(POINTER)*xbx]
          .if xax != NULL
            mov tbbi.pszText, xax
            imul eax, ebx, sizeof(TBBUTTON)
            mov eax, [xdi + xax + sizeof(DEF_TOOLBAR)].TBBUTTON.idCommand
            mov dCmdID, eax
            invoke SendMessage, [xsi].hWnd, TB_SETBUTTONINFO, dCmdID, addr tbbi
          .endif
          inc ebx
        .endw
      .endif
    .endif
  .endif
  invoke SendMessage, [xsi].hWnd, TB_AUTOSIZE, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeToolbar.SetBtnText
; Purpose:    Set the text of a button. It is kept for the case that the button is removed and
;             inserted again.
; Arguments:  Arg1: Command ID.
;             Arg2: -> Text.
; Return:     Nothing.

Method AdeToolbar.SetBtnText, uses xbx xdi xsi, dCmdID:DWORD, pText:PSTRING
  local tbbi:TBBUTTONINFO

  SetObject xsi
  mov xdi, [xsi].pDefStruc
  .if (xdi != NULL) && ([xsi].pBtnTexts != NULL)
    xor ebx, ebx
    .while ebx < [xdi].DEF_TOOLBAR.dCount
      imul eax, ebx, sizeof(TBBUTTON)
      mov eax, [xdi + xax + sizeof(DEF_TOOLBAR)].TBBUTTON.idCommand
      .if eax == dCmdID
        mov xax, [xsi].pBtnTexts
        lea xax, [xax + sizeof(POINTER)*xbx]
        invoke StrReplaceWithCopy, xax, pText
        .break
      .endif
      inc ebx
    .endw
  .endif

  mov tbbi.cbSize, sizeof(TBBUTTONINFO)
  mov tbbi.dwMask, TBIF_TEXT
  m2m tbbi.pszText, pText, xax
  invoke SendMessage, [xsi].hWnd, TB_SETBUTTONINFO, dCmdID, addr tbbi   ;Fails if not present
MethodEnd

; ==================================================================================================
;    Rebar
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeBandSize
; Purpose:    Set the size members of a REBARBANDINFO structure for a toolbar.
; Arguments:  Arg1: -> REBARBANDINFO.
;             Arg2: Toolbar HANDLE.
; Return:     Nothing.
; Note:       The smallest band shows its gripper and the complete chevron, no button. The rebar adds
;             the gripper and a gap to cxMinChild. With 0 the chevrons of a narrow window were drawn
;             over the next gripper. If the minima of all bands don't fit, the rebar starts a new row.

AdeBandSize proc uses xbx pInfo:POINTER, hToolbar:HWND
  local TbSize:POINT, dGrip:DWORD, dChevron:DWORD, dMinimum:DWORD

  invoke SendMessage, hToolbar, TB_GETMAXSIZE, 0, addr TbSize
  mov dGrip, $32($invoke(AdeScale, ADE_BAND_GRIP))
  mov dChevron, $32($invoke(AdeScale, ADE_BAND_CHEVRON))
  mov dMinimum, $32($invoke(AdeScale, ADE_BAND_BUTTON))
  invoke AdeScale, ADE_BAND_GAP
  sub dMinimum, eax
  mov xbx, pInfo
  assume xbx:ptr REBARBANDINFO
  mov eax, TbSize.x
  mov [xbx].lParam, xax                                 ;Child width
  add eax, dGrip
  mov [xbx].cx_, eax                                    ;Complete band width
  m2m [xbx].cxMinChild, dMinimum, edx
  sub eax, dChevron
  mov [xbx].cxIdeal, eax
  m2m [xbx].cyChild, TbSize.y, edx
  m2m [xbx].cyMinChild, TbSize.y, edx
  mov [xbx].cyMaxChild, 0FFFFFFFFh                      ;No limit
  assume xbx:NOTHING
  ret
AdeBandSize endp

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.GetBandIndex
; Purpose:    Find the band of a child window.
; Arguments:  Arg1: Child window HANDLE.
; Return:     eax = Band index or -1 if not found.

Method AdeRebar.GetBandIndex, uses xbx xsi, hBandWnd:HWND
  local RbInfo:REBARBANDINFO

  SetObject xsi
  invoke SendMessage, [xsi].hWnd, RB_GETBANDCOUNT, NULL, NULL
  mov ebx, eax

  mov RbInfo.cbSize, sizeof(REBARBANDINFO)
  mov RbInfo.fMask, RBBIM_CHILD
  .while ebx
    dec ebx
    invoke SendMessage, [xsi].hWnd, RB_GETBANDINFO, ebx, addr RbInfo
    mov xax, RbInfo.hwndChild
    .if xax == hBandWnd
      mov eax, ebx                                      ;Return window index
      ExitMethod
    .endif
  .endw
  mov eax, -1                                           ;No window found => return -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.HandleNotify
; Purpose:    Notifications of the rebar.
; Arguments:  Arg1: -> NMHDR.
; Return:     eax = TRUE if handled. The return value of the notification is zero then.

Method AdeRebar.HandleNotify, uses xbx xsi, pNMHDR:POINTER
  local hParent:HWND, Rct:RECT

  SetObject xsi
  mov xbx, pNMHDR
  .if [xbx].NMHDR.code == NM_RCLICK
    xor eax, eax                                        ;Toolbars menu, see TouchBarClick
    ExitMethod
  .elseif [xbx].NMHDR.code == RBN_HEIGHTCHANGE
    ;New layout of the main window
    mov hParent, $invoke(GetParent, [xsi].hWnd)
    invoke GetClientRect, hParent, addr Rct
    mov eax, Rct.bottom
    shl eax, 16
    or eax, Rct.right
    invoke SendMessage, hParent, WM_SIZE, SIZE_RESTORED, xax
  .elseif [xbx].NMHDR.code == RBN_CHEVRONPUSHED
    OCall xsi.ChevronMenu, xbx
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.Init
; Purpose:    Create the rebar.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method AdeRebar.Init, uses xsi, pOwner:POINTER, hParent:HWND
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, hParent, addr Rct
  invoke CreateWindowEx, 0, offset szNeoRebarClass, NULL, \
                         WS_VISIBLE or WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS or CCS_NODIVIDER or \
                         CCS_NOPARENTALIGN or RBS_VARHEIGHT or RBS_BANDBORDERS, \
                         0, 0, Rct.right, 20, hParent, NULL, hInstance, NULL
  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.InsertBand
; Purpose:    Insert a band with a toolbar before the other bands.
; Arguments:  Arg1: Toolbar HANDLE.
; Return:     Nothing.

Method AdeRebar.InsertBand, uses xsi, hToolbar:HWND
  local RbInfo:REBARBANDINFO

  SetObject xsi
  mov RbInfo.cbSize, sizeof(REBARBANDINFO)
  mov RbInfo.fMask, RBBIM_STYLE or RBBIM_IDEALSIZE or RBBIM_SIZE or \
                    RBBIM_CHILD or RBBIM_CHILDSIZE or RBBIM_LPARAM
  mov RbInfo.fStyle, RBBS_CHILDEDGE or RBBS_GRIPPERALWAYS or RBBS_USECHEVRON
  m2m RbInfo.hwndChild, hToolbar, xdx
  invoke AdeBandSize, addr RbInfo, hToolbar
  invoke SendMessage, [xsi].hWnd, RB_INSERTBAND, 0, addr RbInfo
  ;Only complete buttons, the others are in the menu of the chevron
  invoke SendMessage, hToolbar, TB_SETEXTENDEDSTYLE, TBSTYLE_EX_HIDECLIPPEDBUTTONS, TBSTYLE_EX_HIDECLIPPEDBUTTONS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.UpdateBand
; Purpose:    Adapt a band to the present size of its toolbar.
; Arguments:  Arg1: Toolbar HANDLE.
; Return:     Nothing.

Method AdeRebar.UpdateBand, uses xbx xsi, hToolbar:HWND
  local RbInfo:REBARBANDINFO

  SetObject xsi
  OCall xsi.GetBandIndex, hToolbar
  .if eax != -1
    mov ebx, eax
    invoke SendMessage, hToolbar, TB_AUTOSIZE, 0, 0
    mov RbInfo.cbSize, sizeof(REBARBANDINFO)
    mov RbInfo.fMask, RBBIM_IDEALSIZE or RBBIM_SIZE or RBBIM_CHILDSIZE or RBBIM_LPARAM
    invoke AdeBandSize, addr RbInfo, hToolbar
    invoke SendMessage, [xsi].hWnd, RB_SETBANDINFO, ebx, addr RbInfo
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeRebar.ChevronMenu
; Purpose:    Show the buttons of a toolbar that have no space in its band in a menu. The menu is drawn
;             by the menu object of the main window.
; Arguments:  Arg1: -> NMREBARCHEVRON.
; Return:     Nothing.

Method AdeRebar.ChevronMenu, uses xbx xdi xsi, pNMREBARCHEVRON:POINTER
  local Info:TBBUTTONINFO, BandInfo:REBARBANDINFO, BtnRect:RECT, BarRect:RECT, Pnt:POINT
  local cText[256]:CHR, cItem[280]:CHR, hMenu:HMENU, dCount:DWORD, dItems:DWORD, dFlags:DWORD
  local xItemID:XWORD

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
          mov xItemID, xax
          invoke AppendMenu, hMenu, dFlags, xItemID, addr cItem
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

; ==================================================================================================
;    Buttons of a maximized MDI child
; ==================================================================================================

CStr szMdiBtnMin,     "Minimize"
CStr szMdiBtnRestore, "Restore"
CStr szMdiBtnClose,   "Close"

.const
align ALIGN_DATA
AdeMdiButtonNames   POINTER   offset szMdiBtnMin, offset szMdiBtnRestore, offset szMdiBtnClose
AdeMdiButtonCmds    DWORD     SC_MINIMIZE, SC_RESTORE, SC_CLOSE

.code

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.DoAccess
; Purpose:    A screen reader presses a button.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method AdeMdiButtons.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_INVOKE && sdValue >= 1 && sdValue <= ADE_MDIBTN_COUNT
    OCall xsi.PartRelease, sdValue, TRUE
    mov eax, NAR_OK
  .else
    ACall xsi.DoAccess, dAction, sdValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method AdeMdiButtons.Done, uses xsi
  SetObject xsi
  OCall [xsi].Tip::NeoTooltip.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.GetAccess
; Purpose:    Describe the control and its buttons for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method AdeMdiButtons.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dParts, ADE_MDIBTN_COUNT
  mov edi, [xbx].NEO_ACCESS_INFO.dPart
  .if edi != 0 && edi <= ADE_MDIBTN_COUNT
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ButtonControlTypeId
    mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_INVOKE
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NAME
    OCall xsi.GetPartRect, edi, addr [xbx].NEO_ACCESS_INFO.Bounds
    lea xcx, AdeMdiButtonNames
    mov xdi, [xcx + sizeof(POINTER)*xdi - sizeof(POINTER)]
    OCall xsi.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.GetPartRect
; Purpose:    Return the place of a button. The buttons are at the right side of the control.
; Arguments:  Arg1: Part, 1..ADE_MDIBTN_COUNT.
;             Arg2: -> RECT.
; Return:     Nothing.

Method AdeMdiButtons.GetPartRect, uses xbx xdi xsi, dPart:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov edi, $32($invoke(AdeScale, ADE_MDIBTN_WIDTH))
  mov ecx, ADE_MDIBTN_COUNT
  sub ecx, dPart
  imul ecx, edi
  mov eax, [xbx].RECT.right
  sub eax, ecx
  mov [xbx].RECT.right, eax
  sub eax, edi
  mov [xbx].RECT.left, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.Init
; Purpose:    Create the control, hidden.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_NEOCONTROL.
; Return:     Nothing.

Method AdeMdiButtons.Init, uses xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_NEOCONTROL
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, pDefStruc
  invoke ShowWindow, [xsi].hWnd, SW_HIDE
  OCall [xsi].Tip::NeoTooltip.Init, xsi, [xsi].hWnd, TTS_ALWAYSTIP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.PaintLine
; Purpose:    Fill a RECT.
; Arguments:  Arg1: Left side.
;             Arg2: Top.
;             Arg3: Right side.
;             Arg4: Bottom.
;             Arg5: Color.
; Return:     Nothing.

Method AdeMdiButtons.PaintLine, uses xsi, sdLeft:SDWORD, sdTop:SDWORD, sdRight:SDWORD, sdBottom:SDWORD, dColor:COLORREF
  local Rct:RECT

  SetObject xsi
  m2m Rct.left, sdLeft, eax
  m2m Rct.top, sdTop, eax
  m2m Rct.right, sdRight, eax
  m2m Rct.bottom, sdBottom, eax
  OCall xsi.FillBox, addr Rct, 0, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.Paint
; Purpose:    Paint the buttons like those of a caption.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method AdeMdiButtons.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dColor:COLORREF, dBack:COLORREF, dLine:DWORD, dShift:DWORD
  local sdX1:SDWORD, sdY1:SDWORD, sdX2:SDWORD, sdY2:SDWORD, sdA:SDWORD, sdB:SDWORD

  ANNOTATION use:pRect

  SetObject xsi
  mov dLine, $32($invoke(AdeScale, 1))
  .if [xsi].dBackColor == NTC_WINDOW                    ;Continue the line below the document tabs
    invoke GetClientRect, [xsi].hWnd, addr Rct
    mov eax, Rct.bottom
    sub eax, dLine
    mov Rct.top, eax
    OCall xsi.GetColor, NTC_BORDER_DISABLED
    mov dBack, eax
    OCall xsi.FillBox, addr Rct, 0, dBack
  .endif
  mov dShift, $32($invoke(AdeScale, 2))
  mov ebx, 1
  .while ebx <= ADE_MDIBTN_COUNT
    OCall xsi.GetPartRect, ebx, addr Rct
    mov edi, NTC_WINDOWTEXT
    .if ebx == [xsi].dHotPart && ([xsi].dPressedPart == NEO_PART_NONE || ebx == [xsi].dPressedPart)
      mov eax, NTC_FACE_HOT
      mov edi, NTC_TEXT_HOT
      .if ebx == [xsi].dPressedPart
        mov eax, NTC_FACE_PRESSED
        mov edi, NTC_TEXT_PRESSED
      .endif
      OCall xsi.GetColor, eax
      mov dBack, eax
      OCall xsi.GetColor, edi
      mov dColor, eax
      mov xdx, [xsi].pTheme
      .if ebx == 3 && !([xdx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
        mov dBack, $RGB(196,043,028)
        mov dColor, $RGB(255,255,255)
      .endif
      OCall xsi.FillBox, addr Rct, 0, dBack
    .else
      OCall xsi.GetColor, edi
      mov dColor, eax
    .endif

    ;Symbol: 10 x 10 pixels at 96 DPI in the center
    .if ebx == 3
      OCall xsi.DrawSymbol, addr Rct, NEO_SYM_CLOSE, dColor
    .else
      mov edi, $32($invoke(AdeScale, 10))
      mov eax, Rct.left
      add eax, Rct.right
      sub eax, edi
      sar eax, 1
      mov sdX1, eax
      add eax, edi
      mov sdX2, eax
      mov eax, Rct.top
      add eax, Rct.bottom
      sub eax, edi
      sar eax, 1
      mov sdY1, eax
      add eax, edi
      mov sdY2, eax
      .if ebx == 1
        shr edi, 1
        add edi, sdY1
        mov eax, edi
        add eax, dLine
        mov sdA, eax
        OCall xsi.PaintLine, sdX1, edi, sdX2, sdA, dColor
      .else
        ;The rear box is visible at the top and at the right side
        mov eax, sdX1
        add eax, dShift
        mov sdA, eax
        mov eax, sdY1
        add eax, dLine
        mov sdB, eax
        OCall xsi.PaintLine, sdA, sdY1, sdX2, sdB, dColor
        mov eax, sdX2
        sub eax, dLine
        mov sdA, eax
        mov eax, sdY2
        sub eax, dShift
        mov sdB, eax
        OCall xsi.PaintLine, sdA, sdY1, sdX2, sdB, dColor
        ;Front box
        mov eax, dShift
        add sdY1, eax
        sub sdX2, eax
        mov eax, sdY1
        add eax, dLine
        mov sdA, eax
        OCall xsi.PaintLine, sdX1, sdY1, sdX2, sdA, dColor
        mov eax, sdY2
        sub eax, dLine
        mov sdA, eax
        OCall xsi.PaintLine, sdX1, sdA, sdX2, sdY2, dColor
        mov eax, sdX1
        add eax, dLine
        mov sdA, eax
        OCall xsi.PaintLine, sdX1, sdY1, sdA, sdY2, dColor
        mov eax, sdX2
        sub eax, dLine
        mov sdA, eax
        OCall xsi.PaintLine, sdA, sdY1, sdX2, sdY2, dColor
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.PartAt
; Purpose:    Return the button at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method AdeMdiButtons.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, Pnt:POINT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov ebx, ADE_MDIBTN_COUNT
  .while ebx != 0
    OCall xsi.GetPartRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .break .if eax != FALSE
    dec ebx
  .endw
  mov eax, ebx                                          ;0 = NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.PartRelease
; Purpose:    A button was released: send its command to the active MDI child.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method AdeMdiButtons.PartRelease, uses xbx, dPart:DWORD, dInside:DWORD
  mov xcx, $ObjTmpl(Application).pClientWnd
  .if dInside != FALSE && xcx != NULL
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      mov ecx, dPart
      lea xdx, AdeMdiButtonCmds
      mov ebx, [xdx + sizeof(DWORD)*xcx - sizeof(DWORD)]
      invoke PostMessage, xax, WM_SYSCOMMAND, xbx, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method AdeMdiButtons.Startup
  DCall NULL::NeoControl.RegisterClass, offset szAdeMdiButtonsClass, $MethodAddr(AdeMdiButtons.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.UpdateTips
; Purpose:    Set the tooltips again after the size has changed.
; Arguments:  None.
; Return:     Nothing.

Method AdeMdiButtons.UpdateTips, uses xbx xsi
  local Rct:RECT, pText:PSTRING

  SetObject xsi
  .while [xsi].Tip.Tools.dCount != 0
    OCall [xsi].Tip::NeoTooltip.RemoveTool, 0
  .endw
  mov ebx, 1
  .while ebx <= ADE_MDIBTN_COUNT
    OCall xsi.GetPartRect, ebx, addr Rct
    lea xcx, AdeMdiButtonNames
    m2m pText, [xcx + sizeof(POINTER)*xbx - sizeof(POINTER)], xax
    OCall [xsi].Tip::NeoTooltip.AddRectTip, [xsi].hWnd, addr Rct, ebx, pText
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMdiButtons.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method AdeMdiButtons.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, AdeControlID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  MdiButtonsWidth
; Purpose:    Return the space that the buttons need.
; Arguments:  Arg1: Available width.
; Return:     eax = Width in pixels, 0 if no MDI child is maximized.

MdiButtonsWidth proc dRoom:DWORD
  local dNeed:DWORD

  mov dNeed, 0
  .if $ObjTmpl(Application).dMdiButtons != FALSE
    invoke AdeScale, ADE_MDIBTN_WIDTH
    imul eax, eax, ADE_MDIBTN_COUNT
    .if SDWORD ptr eax > dRoom
      mov eax, dRoom
    .endif
    mov dNeed, eax
  .endif
  mov eax, dNeed
  ret
MdiButtonsWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MdiButtonsPlace
; Purpose:    Place the buttons, called by Application.Layout. They are at the right end of the
;             document tabs. If the tabs are hidden, they are at the right end of the toolbars, and
;             without toolbars they get a row of their own.
; Arguments:  Arg1: Left side.
;             Arg2: Top.
;             Arg3: Width, 0 = hide the buttons.
;             Arg4: Height.
;             Arg5: Background, NTC_FACE beside the toolbars, otherwise NTC_WINDOW.
; Return:     Nothing.

MdiButtonsPlace proc uses xsi dLeft:DWORD, dTop:DWORD, dWidth:DWORD, dHeight:DWORD, dBack:DWORD
  lea xsi, $ObjTmpl(Application).MdiButtons
  .if [xsi].$Obj(AdeMdiButtons).hWnd != 0
    .if dWidth == 0
      invoke ShowWindow, [xsi].$Obj(AdeMdiButtons).hWnd, SW_HIDE
    .else
      mov eax, dBack
      .if eax != [xsi].$Obj(AdeMdiButtons).dBackColor
        mov [xsi].$Obj(AdeMdiButtons).dBackColor, eax
        OCall xsi::AdeMdiButtons.Invalidate
      .endif
      invoke SetWindowPos, [xsi].$Obj(AdeMdiButtons).hWnd, 0, dLeft, dTop, dWidth, dHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      OCall xsi::AdeMdiButtons.UpdateTips
    .endif
  .endif
  ret
MdiButtonsPlace endp
