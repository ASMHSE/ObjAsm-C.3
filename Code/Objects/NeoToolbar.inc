; ==================================================================================================
; Title:      NeoToolbar.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm support of NeoToolbar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Customize: TB_CUSTOMIZE, double click on the background and moving buttons with the
;                 mouse (CCS_ADJUSTABLE). See NeoToolDialog.
;             Version C.1.2, December 2026
;               - NTBS_EX_MORE: a button More shows the buttons that have no space.
;               - Vertical bar (CCS_VERT): Down goes to the next button and Right opens the menu,
;                 TBSTYLE_EX_HIDECLIPPEDBUTTONS works at the bottom, tooltips are beside the bar.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoToolbarClass, "OAC_NeoToolbar"
  CStr szNeoToolbarMore, "More"
else
  externdef szNeoToolbarMore:CHR
  externdef szNeoToolbarClass:CHR                           ;Defined in the object library
endif

DEF_NEOTOOLBAR        textequ <DEF_NEOCONTROL>

NEO_TOOL_TEXT         equ   260                         ;Longest text of a button, with the zero
NEO_TOOL_DROP         equ   10000h                      ;Bit of a part: arrow of the button
NEO_TOOL_MOUSE        equ   28                          ;Smallest size of a button at 96 DPI

NEO_TOOL_MORE         equ   0FFFEh                      ;Index of the button More, its part is 0FFFFh
NEO_TOOL_MENU_ID      equ   0F000h                      ;First ID of the buttons in the menu of More

NTBS_EX_MORE          equ   10000h                      ;TB_SETEXTENDEDSTYLE: see the notes of the object
NTBN_GETMENU          equ   -2820                       ;WM_NOTIFY, NEO_TOOL_MENU: put the entries of a
                                                        ;  button with a drop-down into hMenu
NEO_TOOL_MENU struct
  Hdr         NMHDR     {}
  dCommand    DWORD     ?                               ;Command ID of the button
  hMenu       HMENU     ?                               ;Empty popup menu
  xData       XWORD     ?                               ;Value of the application
NEO_TOOL_MENU ends

NEO_TOOL_BUTTON struct
  xData       XWORD     ?                               ;Value of the application
  xString     XWORD     ?                               ;TBBUTTON.iString
  pText       PSTRING   ?                               ;NULL, copy or LPSTR_TEXTCALLBACK
  dCommand    DWORD     ?
  sdImage     SDWORD    ?
  dState      DWORD     ?                               ;TBSTATE_xxx
  dStyle      DWORD     ?                               ;BTNS_xxx
  dWidth      DWORD     ?                               ;Width set with TBIF_SIZE, 0 = automatic
  sdContent   SDWORD    ?                               ;Measured width without the arrow
  dRow        DWORD     ?
  Bounds      RECT      {}                              ;Client coordinates, empty if it is hidden
NEO_TOOL_BUTTON ends
PNEO_TOOL_BUTTON typedef ptr NEO_TOOL_BUTTON

; --------------------------------------------------------------------------------------------------
; Object:     NeoToolbar
; Purpose:    Implement a toolbar.
; Notes:      - Messages, notifications and styles like the toolbar of Windows, ToolbarWindow32: TB_xxx, TBN_xxx,
;               TBSTYLE_xxx, BTNS_xxx, TBSTATE_xxx, NM_CUSTOMDRAW.
;             - Buttons: separator, check, group, drop-down with or without own arrow, text below the image or
;               beside it (TBSTYLE_LIST), rows (TBSTYLE_WRAPABLE, TBSTATE_WRAP).
;             - Images come from image lists or bitmaps. Without a list for disabled buttons they are gray like
;               in a NeoMenu.
;             - Tooltips: TBSTYLE_TOOLTIPS asks the parent with TBN_GETINFOTIP, then with TTN_GETDISPINFO.
;             - With WS_TABSTOP the bar takes the keyboard focus. Arrows, Home, End, Enter, Space, Down. Down
;               opens the menu of a button, in a vertical bar (CCS_VERT) Right does it.
;             - Extended style NTBS_EX_MORE: if the buttons don't fit into the width of the bar (height with
;               CCS_VERT), the last ones are hidden and the button More at the end shows them as a menu with
;               image, text, shortcut (a word in parentheses at the end of the tooltip), gray and checked
;               state. The command comes as usual. For a button with a drop-down the parent gets
;               NTBN_GETMENU and can fill a submenu, its commands come as WM_COMMAND with lParam = 0, their
;               IDs must be smaller than NEO_TOOL_MENU_ID. If the submenu stays empty, the parent gets
;               TBN_DROPDOWN with the place of More. pMoreText is the name of the button More.
;             - Customize: TB_CUSTOMIZE shows a dialog, if the program has the object NeoToolDialog. With
;               CCS_ADJUSTABLE a double click beside the buttons or on a separator shows it too, and buttons are
;               moved with the mouse while Shift is down (Alt with TBSTYLE_ALTDRAG), or removed by dropping them
;               outside. The parent gets TBN_QUERYDELETE before and TBN_TOOLBARCHANGE after a change.
;             - Not supported: TB_SAVERESTORE, several image lists for one state, TB_SETCOLORSCHEME,
;               TB_SETMETRICS.
;             - Part n of the control is button n - 1.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoToolbar", TBSTYLE_LIST, x, y, w, h

Object NeoToolbar, NeoToolbarID, NeoBar
  VirtualMethod     GetButton,        DWORD
  VirtualMethod     FindCommand,      DWORD
  VirtualMethod     GetCommand,       DWORD
  VirtualMethod     SetButtonText,    PNEO_TOOL_BUTTON, XWORD
  VirtualMethod     GetButtonText,    PNEO_TOOL_BUTTON, PSTRING
  VirtualMethod     GetImage,         PNEO_TOOL_BUTTON
  VirtualMethod     ShowsText,        PNEO_TOOL_BUTTON
  VirtualMethod     GetArrow,         PNEO_TOOL_BUTTON
  VirtualMethod     Changed
  RedefineMethod    Arrange
  VirtualMethod     Update
  VirtualMethod     Measure
  VirtualMethod     PlaceButtons,     DWORD
  RedefineMethod    GetBarSize,       PPOINT
  RedefineMethod    GetIdealSize,     PPOINT
  VirtualMethod     ButtonAt,         SDWORD, SDWORD
  VirtualMethod     IsClipped,        DWORD
  VirtualMethod     FitButtons,       SDWORD
  VirtualMethod     PlaceMore,        PRECT
  VirtualMethod     IsOverMore,       SDWORD, SDWORD
  VirtualMethod     OpenMore
  VirtualMethod     AskMenu,          DWORD
  VirtualMethod     GetMenuText,      PNEO_TOOL_BUTTON, PSTRING
  VirtualMethod     GetMenuImage,     PNEO_TOOL_BUTTON
  VirtualMethod     GetTipText,       PNEO_TOOL_BUTTON, PSTRING
  VirtualMethod     PlaceTip,         DWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     NotifyButton,     DWORD, DWORD
  VirtualMethod     Drop,             DWORD
  VirtualMethod     Click,            DWORD
  VirtualMethod     SetFlag,          DWORD, DWORD, DWORD
  VirtualMethod     ClearGroup,       DWORD
  VirtualMethod     IsDropPart,       DWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    RightClick,       LPARAM
  VirtualMethod     SendButtonMouse,  DWORD, DWORD, DWORD
  VirtualMethod     SetHot,           DWORD, DWORD
  VirtualMethod     SyncHot
  VirtualMethod     MoveHot,          SDWORD, DWORD
  RedefineMethod    OnMouseMove,      WPARAM, LPARAM
  RedefineMethod    OnMouseLeave,     WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  VirtualMethod     GetNotifyWnd
  RedefineMethod    SendNotify,       POINTER, DWORD
  VirtualMethod     AskTip,           DWORD, POINTER
  RedefineMethod    OnNotify,         WPARAM, LPARAM
  RedefineMethod    OnNeoAccess,      WPARAM, LPARAM
  VirtualMethod     ReadButton,       PNEO_TOOL_BUTTON, POINTER
  VirtualMethod     InsertButton,     DWORD, POINTER
  VirtualMethod     RemoveButton,     DWORD, DWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  StaticMethod      CutPrefix,        PSTRING
  RedefineMethod    DoAccess,         DWORD, SDWORD
  VirtualMethod     CustomDraw,       POINTER, DWORD, DWORD
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintSeparator,   PNEO_TOOL_BUTTON
  VirtualMethod     PaintButtonBox,   DWORD, COLORREF
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  VirtualMethod     GetInfoButton,    DWORD, POINTER
  VirtualMethod     AddImages,        HINSTANCE, DWORD_PTR
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  VirtualEvent      OnStructSize,   TB_BUTTONSTRUCTSIZE
  VirtualEvent      OnAddButtons,   TB_ADDBUTTONS
  VirtualEvent      OnInsertButton, TB_INSERTBUTTON
  VirtualEvent      OnDeleteButton, TB_DELETEBUTTON
  VirtualEvent      OnGetButton,    TB_GETBUTTON
  VirtualEvent      OnButtonCount,  TB_BUTTONCOUNT
  VirtualEvent      OnCommandToIndex,TB_COMMANDTOINDEX
  VirtualEvent      OnMoveButton,   TB_MOVEBUTTON
  VirtualEvent      OnGetState,     TB_GETSTATE
  VirtualEvent      OnSetState,     TB_SETSTATE
  VirtualEvent      OnGetItemRect,  TB_GETITEMRECT
  VirtualEvent      OnGetRect,      TB_GETRECT
  VirtualEvent      OnGetDropRect,  TB_GETITEMDROPDOWNRECT
  VirtualEvent      OnHitTest,      TB_HITTEST
  VirtualEvent      OnAutoSize,     TB_AUTOSIZE
  VirtualEvent      OnGetButtonSize,TB_GETBUTTONSIZE
  VirtualEvent      OnSetButtonSize,TB_SETBUTTONSIZE
  VirtualEvent      OnSetButtonWidth,TB_SETBUTTONWIDTH
  VirtualEvent      OnSetBitmapSize,TB_SETBITMAPSIZE
  VirtualEvent      OnGetMaxSize,   TB_GETMAXSIZE
  VirtualEvent      OnGetIdealSize, TB_GETIDEALSIZE
  VirtualEvent      OnSetIndent,    TB_SETINDENT
  VirtualEvent      OnGetRows,      TB_GETROWS
  VirtualEvent      OnSetRows,      TB_SETROWS
  VirtualEvent      OnSetCmdID,     TB_SETCMDID
  VirtualEvent      OnChangeBitmap, TB_CHANGEBITMAP
  VirtualEvent      OnGetBitmap,    TB_GETBITMAP
  VirtualEvent      OnGetBtnText,   TB_GETBUTTONTEXT
  VirtualEvent      OnGetInfo,      TB_GETBUTTONINFO
  VirtualEvent      OnSetInfo,      TB_SETBUTTONINFO
  VirtualEvent      OnAddString,    TB_ADDSTRING
  VirtualEvent      OnGetString,    TB_GETSTRING
  VirtualEvent      OnAddBitmap,    TB_ADDBITMAP
  VirtualEvent      OnLoadImages,   TB_LOADIMAGES
  VirtualEvent      OnSetExtStyle,  TB_SETEXTENDEDSTYLE
  VirtualEvent      OnGetExtStyle,  TB_GETEXTENDEDSTYLE
  VirtualEvent      OnSetToolStyle, TB_SETSTYLE
  VirtualEvent      OnGetToolStyle, TB_GETSTYLE
  VirtualEvent      OnSetTextRows,  TB_SETMAXTEXTROWS
  VirtualEvent      OnGetTextRows,  TB_GETTEXTROWS
  VirtualEvent      OnSetTextFlags, TB_SETDRAWTEXTFLAGS
  VirtualEvent      OnGetPadding,   TB_GETPADDING
  VirtualEvent      OnSetPadding,   TB_SETPADDING
  VirtualEvent      OnSetListGap,   TB_SETLISTGAP
  VirtualEvent      OnSetParent,    TB_SETPARENT
  VirtualEvent      OnGetTip,       TB_GETTOOLTIPS
  VirtualEvent      OnGetHotItem,   TB_GETHOTITEM
  VirtualEvent      OnSetHotItem,   TB_SETHOTITEM
  VirtualEvent      OnSetAnchor,    TB_SETANCHORHIGHLIGHT
  VirtualEvent      OnGetAnchor,    TB_GETANCHORHIGHLIGHT
  VirtualEvent      OnSetMark,      TB_SETINSERTMARK
  VirtualEvent      OnGetMark,      TB_GETINSERTMARK
  VirtualEvent      OnMarkHitTest,  TB_INSERTMARKHITTEST
  VirtualEvent      OnSetMarkColor, TB_SETINSERTMARKCOLOR
  VirtualEvent      OnGetMarkColor, TB_GETINSERTMARKCOLOR
  VirtualEvent      OnMapAccel,     TB_MAPACCELERATOR
  VirtualEvent      OnBtnEnable,    TB_ENABLEBUTTON
  VirtualEvent      OnBtnCheck,     TB_CHECKBUTTON
  VirtualEvent      OnBtnPress,     TB_PRESSBUTTON
  VirtualEvent      OnBtnHide,      TB_HIDEBUTTON
  VirtualEvent      OnBtnGrayed,    TB_INDETERMINATE
  VirtualEvent      OnBtnMarked,    TB_MARKBUTTON
  VirtualEvent      OnBtnIsEnabled, TB_ISBUTTONENABLED
  VirtualEvent      OnBtnIsChecked, TB_ISBUTTONCHECKED
  VirtualEvent      OnBtnIsPressed, TB_ISBUTTONPRESSED
  VirtualEvent      OnBtnIsHidden,  TB_ISBUTTONHIDDEN
  VirtualEvent      OnBtnIsGrayed,  TB_ISBUTTONINDETERMINATE
  VirtualEvent      OnBtnIsMarked,  TB_ISBUTTONHIGHLIGHTED
  VirtualEvent      OnSetImages,    TB_SETIMAGELIST
  VirtualEvent      OnGetImages,    TB_GETIMAGELIST
  VirtualEvent      OnSetHotImages, TB_SETHOTIMAGELIST
  VirtualEvent      OnGetHotImages, TB_GETHOTIMAGELIST
  VirtualEvent      OnSetDisImages, TB_SETDISABLEDIMAGELIST
  VirtualEvent      OnGetDisImages, TB_GETDISABLEDIMAGELIST
  VirtualEvent      OnSetPreImages, TB_SETPRESSEDIMAGELIST
  VirtualEvent      OnGetPreImages, TB_GETPRESSEDIMAGELIST
  VirtualEvent      OnCustomize,    TB_CUSTOMIZE
  RedefineMethod    OnCaptureChanged, WPARAM, LPARAM
  RedefineMethod    OnLButtonDown,  WPARAM, LPARAM
  RedefineMethod    OnLButtonUp,    WPARAM, LPARAM
  VirtualMethod     AskChange,      DWORD, DWORD
  VirtualMethod     EndMove,        SDWORD, SDWORD

  Embed             Buttons,        DataCollection      ;NEO_TOOL_BUTTON
  Embed             Strings,        DataCollection      ;Texts of TB_ADDSTRING
  DefineVariable    hImages,        HIMAGELIST, 0
  DefineVariable    hHotImages,     HIMAGELIST, 0
  DefineVariable    hDisabledImages,HIMAGELIST, 0
  DefineVariable    hPressedImages, HIMAGELIST, 0
  DefineVariable    hOwnImages,     HIMAGELIST, 0       ;TB_ADDBITMAP
  DefineVariable    hNotifyWnd,     HWND,       0       ;TB_SETPARENT
  DefineVariable    dToolStyle,     DWORD,      0       ;TBSTYLE_EX_xxx
  DefineVariable    BitmapSize,     POINT,      {}      ;TB_SETBITMAPSIZE, for TB_ADDBITMAP
  DefineVariable    ImageSize,      POINT,      {}
  DefineVariable    BtnSize,        POINT,      {}      ;TB_SETBUTTONSIZE
  DefineVariable    Padding,        POINT,      {7, 5}  ;Space around the content at 96 DPI
  DefineVariable    dMinSize,       DWORD,      NEO_TOOL_MOUSE  ;Smallest button at 96 DPI, not for touch
  DefineVariable    dListGap,       DWORD,      6       ;Between image and text
  DefineVariable    dMinWidth,      DWORD,      0       ;TB_SETBUTTONWIDTH
  DefineVariable    dMaxWidth,      DWORD,      0
  DefineVariable    dIndent,        DWORD,      0
  DefineVariable    dTextRows,      DWORD,      1       ;0 = no texts
  DefineVariable    dTextFlags,     DWORD,      0       ;TB_SETDRAWTEXTFLAGS
  DefineVariable    dCommonWidth,   DWORD,      0       ;Of buttons without BTNS_AUTOSIZE
  DefineVariable    dRowHeight,     DWORD,      0
  DefineVariable    dTextHeight,    DWORD,      0
  DefineVariable    dRows,          DWORD,      1
  DefineVariable    Extent,         POINT,      {}      ;Size of all buttons
  DefineVariable    dDirty,         DWORD,      TRUE    ;See Update
  DefineVariable    dTouch,         DWORD,      0       ;NTS_TOUCH when the buttons were arranged
  DefineVariable    dHotButton,     DWORD,      -1      ;Button under the mouse or with the keyboard
  DefineVariable    dDropItem,      DWORD,      -1      ;Its menu is open
  DefineVariable    dAnchor,        DWORD,      0
  DefineVariable    dPressPos,      DWORD,      0       ;Position of the last click
  DefineVariable    Mark,           TBINSERTMARK,{-1, 0}
  DefineVariable    dMarkColor,     COLORREF,   CLR_NONE
  DefineVariable    cTip,           CHR,        NEO_TOOL_TEXT dup(0)
  DefineVariable    dMoving,        DWORD,      -1      ;Button that is moved with the mouse
  DefineVariable    dMoreFirst,     DWORD,      -1      ;First button in the menu of More, -1 = no More
  DefineVariable    More,           NEO_TOOL_BUTTON, {} ;See PlaceMore
  DefineVariable    pMoreText,      PSTRING,    offset szNeoToolbarMore

  RedefineVariable  pClassName,     offset szNeoToolbarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_TOOL_MARGIN       equ   3                           ;Space around the buttons
NEO_TOOL_ARROW        equ   16                          ;Width of the arrow
NEO_TOOL_SEPARATOR    equ   9

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.AddImages
; Purpose:    Add a bitmap to the own image list. Its background is light gray.
; Arguments:  Arg1: Module HANDLE, HINST_COMMCTRL or zero = Arg2 is a bitmap HANDLE.
;             Arg2: Resource ID or bitmap HANDLE.
; Return:     eax = Index of the first new image or -1.

Method NeoToolbar.AddImages, uses xbx xdi xsi, hModule:HINSTANCE, xBitmap:DWORD_PTR
  local hBitmap:HBITMAP

  SetObject xsi
  m2m hBitmap, xBitmap, xax
  .if hModule != 0
    .if hModule == HINST_COMMCTRL
      mov hModule, $invoke(GetModuleHandle, $OfsCStr("Comctl32.dll"))
      add xBitmap, 120                                  ;IDB_STD_SMALL_COLOR = 0
    .endif
    mov hBitmap, $invoke(LoadImage, hModule, xBitmap, IMAGE_BITMAP, 0, 0, 0)
  .endif
  mov xbx, -1
  .if hBitmap != 0
    .if [xsi].hOwnImages == 0
      .if [xsi].BitmapSize.x == 0
        mov [xsi].BitmapSize.x, 16
        mov [xsi].BitmapSize.y, 15
      .endif
      mov [xsi].hOwnImages, $invoke(ImageList_Create, [xsi].BitmapSize.x, [xsi].BitmapSize.y, \
                                    ILC_COLOR32 or ILC_MASK, 16, 16)
    .endif
    invoke ImageList_AddMasked, [xsi].hOwnImages, hBitmap, $RGB(192,192,192)
    if TARGET_BITNESS eq 64
      cdqe
    endif
    mov xbx, xax
    .if [xsi].hImages == 0
      m2m [xsi].hImages, [xsi].hOwnImages, xax
    .endif
    .if hModule != 0
      invoke DeleteObject, hBitmap
    .endif
    OCall xsi.Changed
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Arrange
; Purpose:    The size of the bar has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Arrange
  SetObject xcx
  OCall xcx.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.AskChange
; Purpose:    Ask the parent if a button can be inserted or deleted, or tell it that this is done.
; Arguments:  Arg1: TBN_QUERYINSERT, TBN_QUERYDELETE or TBN_TOOLBARCHANGE.
;             Arg2: Index of the button.
; Return:     eax = Result of the parent.

Method NeoToolbar.AskChange, uses xsi, dCode:DWORD, dIndex:DWORD
  local Info:NMTOOLBAR

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMTOOLBAR)
  m2m Info.iItem, dIndex, eax
  OCall xsi.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.AskMenu
; Purpose:    Ask the parent for the drop-down menu of a button, for the menu of More.
; Arguments:  Arg1: Index of the button.
; Return:     xax = Menu HANDLE or zero if the parent has no menu.

Method NeoToolbar.AskMenu, uses xbx xdi xsi, dIndex:DWORD
  local Ask:NEO_TOOL_MENU, cText[NEO_TOOL_TEXT]:CHR, dState:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.GetButton, dIndex)
  invoke MemZero, addr Ask, sizeof(NEO_TOOL_MENU)
  mov Ask.hMenu, $invoke(CreatePopupMenu)
  m2m Ask.dCommand, [xbx].NEO_TOOL_BUTTON.dCommand, eax
  m2m Ask.xData, [xbx].NEO_TOOL_BUTTON.xData, xax
  OCall xsi.SendNotify, addr Ask, NTBN_GETMENU
  invoke GetMenuItemCount, Ask.hMenu
  .if SDWORD ptr eax <= 0
    invoke DestroyMenu, Ask.hMenu
    xor eax, eax
  .else
    ;The button does something without its arrow: this becomes the first item
    mov eax, dIndex
    inc eax
    OCall xsi.IsDropPart, eax
    .if eax == FALSE
      OCall xsi.GetMenuText, xbx, addr cText
      mov dState, MF_BYPOSITION or MF_STRING
      .if [xbx].NEO_TOOL_BUTTON.dState & TBSTATE_CHECKED
        or dState, MF_CHECKED
      .endif
      invoke InsertMenu, Ask.hMenu, 0, MF_BYPOSITION or MF_SEPARATOR, 0, NULL
      mov edi, dIndex
      add edi, NEO_TOOL_MENU_ID
      invoke InsertMenu, Ask.hMenu, 0, dState, xdi, addr cText
    .endif
    mov xax, Ask.hMenu
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.AskTip
; Purpose:    Ask the parent for the tooltip of a button.
; Arguments:  Arg1: Command ID.
;             Arg2: -> NMTTDISPINFO.
; Return:     Nothing. The text is in lpszText.

Method NeoToolbar.AskTip, uses xbx xdi xsi, dCommand:DWORD, pInfo:POINTER
  local Tip:NMTBGETINFOTIP

  SetObject xsi
  mov xdi, pInfo
  mov eax, dCommand
  .if eax == [xsi].More.dCommand && [xsi].dMoreFirst != -1
    m2m [xdi].NMTTDISPINFO.lpszText, [xsi].pMoreText, xax
    ExitMethod
  .endif
  mov xbx, $OCall(xsi.GetCommand, dCommand)
  .if xbx != NULL
    mov [xsi].cTip, 0
    lea xax, [xsi].cTip
    mov Tip.pszText, xax
    mov Tip.cchTextMax, NEO_TOOL_TEXT
    m2m Tip.iItem, dCommand, eax
    m2m Tip.lParam, [xbx].NEO_TOOL_BUTTON.xData, xax
    OCall xsi.SendNotify, addr Tip, TBN_GETINFOTIP
    mov xax, Tip.pszText
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov [xdi].NMTTDISPINFO.lpszText, xax
        ExitMethod
      .endif
    .endif
    OCall xsi.GetNotifyWnd
    mov xcx, xax
    invoke SendMessage, xcx, WM_NOTIFY, [xdi].NMHDR.idFrom, xdi
    mov xax, [xdi].NMTTDISPINFO.lpszText
    .if xax != NULL
      .if xax >= 10000h
        .if CHR ptr [xax] == 0
          xor eax, eax
        .endif
      .endif
    .endif
    .if xax == NULL
      ;The text that has no space on the button
      OCall xsi.ShowsText, xbx
      .if eax == FALSE
        OCall xsi.GetButtonText, xbx, addr [xsi].cTip
        lea xax, [xsi].cTip
        mov [xdi].NMTTDISPINFO.lpszText, xax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.ButtonAt
; Purpose:    Return the button at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Index or -1.

Method NeoToolbar.ButtonAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.Update
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.IsClipped, ebx
    .if eax == FALSE
      OCall xsi.GetButton, ebx
      mov ecx, sdX
      mov edx, sdY
      .if SDWORD ptr ecx >= [xax].NEO_TOOL_BUTTON.Bounds.left && \
          SDWORD ptr ecx < [xax].NEO_TOOL_BUTTON.Bounds.right && \
          SDWORD ptr edx >= [xax].NEO_TOOL_BUTTON.Bounds.top && \
          SDWORD ptr edx < [xax].NEO_TOOL_BUTTON.Bounds.bottom
        mov eax, ebx
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Changed
; Purpose:    Something has changed. The buttons are arranged before the next painting.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Changed
  SetObject xcx
  mov [xcx].dDirty, TRUE
  OCall xcx.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.ClearGroup
; Purpose:    Uncheck a button of a group.
; Arguments:  Arg1: Index of the button.
; Return:     eax = TRUE if the button belongs to a group.

Method NeoToolbar.ClearGroup,, dIndex:DWORD
  SetObject xcx
  OCall xcx.GetButton, dIndex
  .if xax != NULL
    .if ([xax].NEO_TOOL_BUTTON.dStyle & BTNS_GROUP) && !([xax].NEO_TOOL_BUTTON.dStyle & BTNS_SEP)
      BitClr [xax].NEO_TOOL_BUTTON.dState, TBSTATE_CHECKED
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Click
; Purpose:    The user has used a button.
; Arguments:  Arg1: Index of the button.
; Return:     Nothing.

Method NeoToolbar.Click, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.GetButton, dIndex
  .if xax != NULL
    mov xbx, xax
    .ifBitSet [xbx].NEO_TOOL_BUTTON.dStyle, BTNS_CHECK
      .ifBitSet [xbx].NEO_TOOL_BUTTON.dStyle, BTNS_GROUP
        OCall xsi.SetFlag, dIndex, TBSTATE_CHECKED, TRUE
      .else
        mov edi, [xbx].NEO_TOOL_BUTTON.dState
        and edi, TBSTATE_CHECKED
        xor edi, TBSTATE_CHECKED
        OCall xsi.SetFlag, dIndex, TBSTATE_CHECKED, edi
      .endif
    .endif
    mov edi, [xbx].NEO_TOOL_BUTTON.dCommand
    and edi, 0FFFFh
    OCall xsi.GetNotifyWnd
    mov xcx, xax
    mov xbx, [xsi].hWnd
    mov xsi, xcx
    invoke SendMessage, xsi, WM_COMMAND, xdi, xbx       ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.CustomDraw
; Purpose:    Send NM_CUSTOMDRAW to the parent.
; Arguments:  Arg1: -> NMTBCUSTOMDRAW.
;             Arg2: CDDS_xxx.
;             Arg3: Index of the button, for CDDS_ITEM.
; Return:     eax = CDRF_xxx.

Method NeoToolbar.CustomDraw, uses xbx xsi, pDraw:POINTER, dStage:DWORD, dIndex:DWORD
  SetObject xsi
  mov xbx, pDraw
  m2m [xbx].NMTBCUSTOMDRAW.nmcd.dwDrawStage, dStage, eax
  m2m [xbx].NMTBCUSTOMDRAW.nmcd.hdc, [xsi].Canvas.hDC, xax
  .if dStage & CDDS_ITEM
    OCall xsi.GetButton, dIndex
    mov ecx, [xax].NEO_TOOL_BUTTON.dCommand
    mov [xbx].NMTBCUSTOMDRAW.nmcd.dwItemSpec, xcx
    m2m [xbx].NMTBCUSTOMDRAW.nmcd.lItemlParam, [xax].NEO_TOOL_BUTTON.xData, xcx
    CloneRect [xbx].NMTBCUSTOMDRAW.nmcd.rc, [xax].NEO_TOOL_BUTTON.Bounds, xcx
    xor ecx, ecx
    .ifBitClr [xax].NEO_TOOL_BUTTON.dState, TBSTATE_ENABLED
      or ecx, CDIS_DISABLED
    .endif
    .ifBitSet [xax].NEO_TOOL_BUTTON.dState, TBSTATE_CHECKED
      or ecx, CDIS_CHECKED
    .endif
    mov eax, dIndex
    .if eax == [xsi].dHotButton
      or ecx, CDIS_HOT
      inc eax
      .if eax == [xsi].dPressedPart
        or ecx, CDIS_SELECTED
      .endif
    .endif
    mov [xbx].NMTBCUSTOMDRAW.nmcd.uItemState, ecx
  .endif
  invoke GdiFlush
  OCall xsi.SendNotify, xbx, NM_CUSTOMDRAW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.CutPrefix
; Purpose:    Remove the & of an access key. pSelf is not used.
; Arguments:  Arg1: -> Text.
; Return:     eax = Access key or zero.

Method NeoToolbar.CutPrefix, uses xbx xdi, pText:PSTRING
  local dKey:DWORD

  mov xbx, pText
  mov xdi, xbx
  m2z dKey
  .repeat
    movzx eax, CHR ptr [xbx]
    add xbx, sizeof(CHR)
    .if eax == '&'
      movzx eax, CHR ptr [xbx]
      add xbx, sizeof(CHR)
      .if eax != '&'
        mov dKey, eax
      .endif
    .endif
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov [xdi], ax
    else
      mov [xdi], al
    endif
    add xdi, sizeof(CHR)
  .until eax == 0
  mov eax, dKey
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoToolbar.DoAccess, uses xbx xdi xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov ebx, sdValue
  dec ebx
  .if ebx == [xsi].Buttons.dCount
    mov ebx, NEO_TOOL_MORE
  .endif
  OCall xsi.GetButton, ebx
  .if xax == NULL
    mov eax, NAR_INVALID
  .elseif !([xax].NEO_TOOL_BUTTON.dState & TBSTATE_ENABLED)
    mov eax, NAR_DISABLED
  .elseif dAction == NAX_EXPAND
    OCall xsi.Drop, ebx                                 ;Last call, it can destroy the object
    mov eax, NAR_OK
  .elseif dAction == NAX_INVOKE || dAction == NAX_TOGGLE
    .ifBitSet [xax].NEO_TOOL_BUTTON.dStyle, BTNS_WHOLEDROPDOWN
      OCall xsi.Drop, ebx                               ;Last call, it can destroy the object
    .else
      OCall xsi.Click, ebx                              ;Last call, it can destroy the object
    .endif
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Done, uses xsi
  SetObject xsi
  .while [xsi].Buttons.dCount != 0
    OCall xsi.RemoveButton, 0, FALSE
  .endw
  OCall [xsi].Buttons::DataCollection.Done
  OCall [xsi].Strings::DataCollection.Done
  .if [xsi].hOwnImages != 0
    invoke ImageList_Destroy, [xsi].hOwnImages
    m2z [xsi].hOwnImages
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Drop
; Purpose:    Tell the parent to open the menu of a button.
; Arguments:  Arg1: Index of the button.
; Return:     Nothing.

Method NeoToolbar.Drop, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  mov xdi, [xsi].hWnd
  m2m [xsi].dDropItem, dIndex, eax
  invoke RedrawWindow, xdi, NULL, NULL, RDW_INVALIDATE or RDW_UPDATENOW
  .if [xsi].dPressedPart != NEO_PART_NONE
    m2z [xsi].dPressedPart                              ;The menu takes the mouse
    invoke ReleaseCapture
  .endif
  .if dIndex == NEO_TOOL_MORE
    mov ebx, $32($OCall(xsi.OpenMore))
  .else
    mov ebx, $32($OCall(xsi.NotifyButton, TBN_DROPDOWN, dIndex))
  .endif
  invoke IsWindow, xdi
  .if eax != FALSE
    mov [xsi].dDropItem, -1
    OCall xsi.SyncHot
    OCall xsi.Invalidate
    .if dIndex == NEO_TOOL_MORE
      .if ebx >= NEO_TOOL_MENU_ID
        sub ebx, NEO_TOOL_MENU_ID
        lea eax, [ebx + 1]
        OCall xsi.IsDropPart, eax
        .if eax != FALSE
          OCall xsi.Drop, ebx                           ;Last call, it can destroy the object
        .else
          OCall xsi.Click, ebx                          ;Last call, it can destroy the object
        .endif
      .elseif ebx != 0
        OCall xsi.GetNotifyWnd
        mov xdi, xax
        invoke SendMessage, xdi, WM_COMMAND, xbx, 0     ;Last call, it can destroy the object
      .endif
    .elseif ebx == TBDDRET_NODEFAULT || ebx == TBDDRET_TREATPRESSED
      OCall xsi.Click, dIndex                           ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.EndMove
; Purpose:    The mouse button was released while a button was moved. Outside of the toolbar the button is
;             removed.
; Arguments:  Arg1: Horizontal position.
;             Arg2: Vertical position.
; Return:     Nothing.

Method NeoToolbar.EndMove, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Client:RECT, NewMark:TBINSERTMARK, Pnt:POINT, dDone:DWORD

  SetObject xsi
  mov ebx, [xsi].dMoving
  mov [xsi].dMoving, -1                                 ;First, so that it is not a lost capture
  mov [xsi].Mark.iButton, -1
  invoke ReleaseCapture
  OCall xsi.Invalidate

  m2z dDone
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke GetClientRect, [xsi].hWnd, addr Client
  invoke PtInRect, addr Client, Pnt
  mov edi, eax
  .if edi != FALSE
    invoke SendMessage, [xsi].hWnd, TB_INSERTMARKHITTEST, addr Pnt, addr NewMark
    mov edi, NewMark.iButton
    .if edi == -1
      mov edi, [xsi].Buttons.dCount                     ;Behind the last one
    .elseif NewMark.dwFlags & TBIMHT_AFTER
      inc edi
    .endif
    .if edi > ebx
      dec edi                                           ;The button itself is taken out first
    .endif
    .if edi != ebx
      OCall xsi.AskChange, TBN_QUERYDELETE, ebx
      .if eax != FALSE
        invoke SendMessage, [xsi].hWnd, TB_MOVEBUTTON, xbx, xdi
        mov dDone, TRUE
      .endif
    .endif
  .else
    OCall xsi.AskChange, TBN_QUERYDELETE, ebx
    .if eax != FALSE
      invoke SendMessage, [xsi].hWnd, TB_DELETEBUTTON, xbx, 0
      mov dDone, TRUE
    .endif
  .endif
  .if dDone != FALSE
    invoke SendMessage, [xsi].hWnd, TB_AUTOSIZE, 0, 0
    OCall xsi.AskChange, TBN_TOOLBARCHANGE, 0           ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.FindCommand
; Purpose:    Return the index of a button.
; Arguments:  Arg1: Command ID of the button.
; Return:     eax = Index or -1.

Method NeoToolbar.FindCommand, uses xbx xsi, dCommand:DWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.GetButton, ebx
    mov ecx, [xax].NEO_TOOL_BUTTON.dCommand
    .if ecx == dCommand                                 ;A separator can have a command ID too
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.FitButtons
; Purpose:    Find the buttons that have space.
; Arguments:  Arg1: Right side of the space, lower side with CCS_VERT, client coordinates.
; Return:     eax = Index of the first button without space, separators in front of it have no space too.
;                   -1 = all buttons have space.

Method NeoToolbar.FitButtons, uses xbx xdi xsi, sdLimit:SDWORD
  SetObject xsi
  xor ebx, ebx
  xor edi, edi                                          ;Behind the last button that has space
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.GetButton, ebx
    .if !([xax].NEO_TOOL_BUTTON.dStyle & BTNS_SEP) && !([xax].NEO_TOOL_BUTTON.dState & TBSTATE_HIDDEN)
      mov ecx, [xax].NEO_TOOL_BUTTON.Bounds.right
      .ifBitSet [xsi].dStyle, CCS_VERT
        mov ecx, [xax].NEO_TOOL_BUTTON.Bounds.bottom
      .endif
      .if SDWORD ptr ecx > sdLimit
        mov eax, edi
        ExitMethod
      .endif
      lea edi, [ebx + 1]
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetAccess
; Purpose:    Describe the control or a button for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoToolbar.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[NEO_TOOL_TEXT]:CHR, dStyle:DWORD, dState:DWORD, dHidden:DWORD

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  OCall xsi.Update
  ACall xsi.GetAccess, xbx
  mov eax, [xsi].Buttons.dCount
  .if [xsi].dMoreFirst != -1
    inc eax                                             ;The last part is the button More
  .endif
  mov [xbx].dParts, eax
  .if [xbx].dPart == 0
    mov [xbx].dType, UIA_ToolBarControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_HORIZONTAL
    .if ([xsi].dCtlState & NEOS_FOCUSED) && [xsi].dHotButton != -1
      mov eax, [xsi].dHotButton
      .if eax == NEO_TOOL_MORE
        mov eax, [xsi].Buttons.dCount
      .endif
      inc eax
      mov [xbx].sdValue, eax
      and [xbx].dFlags, not NAF_FOCUSED                 ;The button has it
    .endif
  .else
    mov edi, [xbx].dPart
    dec edi
    .if edi == [xsi].Buttons.dCount
      mov edi, NEO_TOOL_MORE
    .endif
    .if edi != [xsi].dHotButton
      and [xbx].dFlags, not NAF_FOCUSED
    .endif
    mov dHidden, $32($OCall(xsi.IsClipped, edi))
    OCall xsi.GetButton, edi
    .if xax != NULL
      mov xdi, xax
      assume xdi:ptr NEO_TOOL_BUTTON
      CloneRect [xbx].Bounds, [xdi].Bounds, xax
      m2m dStyle, [xdi].dStyle, eax
      m2m dState, [xdi].dState, eax
      .if (dState & TBSTATE_HIDDEN) || dHidden != FALSE
        or [xbx].dFlags, NAF_OFFSCREEN
      .endif
      .if dStyle & BTNS_SEP
        mov [xbx].dType, UIA_SeparatorControlTypeId
        and [xbx].dFlags, not (NAF_ENABLED or NAF_FOCUSABLE)
      .else
        .if !(dState & TBSTATE_ENABLED)
          and [xbx].dFlags, not (NAF_ENABLED or NAF_FOCUSABLE)
        .endif
        mov [xbx].dType, UIA_ButtonControlTypeId
        mov [xbx].dPatterns, NAP_INVOKE
        .if dStyle & BTNS_CHECK
          mov [xbx].dType, UIA_CheckBoxControlTypeId
          mov [xbx].dPatterns, NAP_TOGGLE
          .if dState & TBSTATE_INDETERMINATE
            mov [xbx].sdValue, BST_INDETERMINATE
          .elseif dState & TBSTATE_CHECKED
            mov [xbx].sdValue, BST_CHECKED
          .endif
        .elseif dStyle & (BTNS_DROPDOWN or BTNS_WHOLEDROPDOWN)
          mov [xbx].dType, UIA_SplitButtonControlTypeId
          or [xbx].dPatterns, NAP_EXPAND
        .endif
        .if [xbx].pName != NULL
          OCall xsi.GetButtonText, xdi, addr cText
          movzx eax, cText[0]
          .if eax == 0 && ([xsi].dStyle & TBSTYLE_TOOLTIPS)
            OCall xsi.GetTipText, xdi, addr cText
          .elseif !(dStyle & BTNS_NOPREFIX)
            DCall NULL::NeoToolbar.CutPrefix, addr cText
          .endif
          DCall NULL::NeoControl.CopyAccessText, [xbx].pName, addr cText
        .endif
      .endif
      assume xdi:NOTHING
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetArrow
; Purpose:    Return the width of the arrow of a button.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
; Return:     eax = Width in pixels, zero = no arrow.

Method NeoToolbar.GetArrow,, pButton:PNEO_TOOL_BUTTON
  SetObject xcx
  mov xdx, pButton
  mov eax, [xdx].NEO_TOOL_BUTTON.dStyle
  .if (eax & BTNS_WHOLEDROPDOWN) || ((eax & BTNS_DROPDOWN) && \
      ([xcx].dToolStyle & TBSTYLE_EX_DRAWDDARROWS))
    OCall xcx.Scale, NEO_TOOL_ARROW
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetBarSize
; Purpose:    Compute the size of the bar.
; Arguments:  Arg1: -> POINT, in: space of the parent, out: size.
; Return:     Nothing.

Method NeoToolbar.GetBarSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov eax, [xbx].POINT.x
  .ifBitSet [xsi].dStyle, CCS_VERT
    mov eax, 7FFFh
  .endif
  mov edx, eax
  OCall xsi.PlaceButtons, edx
  .ifBitClr [xsi].dStyle, CCS_NODIVIDER
    OCall xsi.Scale, 1
    add eax, [xsi].Extent.y
  .endif
  mov [xbx].POINT.y, eax
  m2m [xbx].POINT.x, [xsi].Extent.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetButton
; Purpose:    Return a button.
; Arguments:  Arg1: Index of the button or NEO_TOOL_MORE.
; Return:     xax -> NEO_TOOL_BUTTON or NULL.

Method NeoToolbar.GetButton,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  xor eax, eax
  .if edx < [xcx].Buttons.dCount
    OCall [xcx].Buttons::DataCollection.ItemAt, edx
  .elseif edx == NEO_TOOL_MORE && [xcx].dMoreFirst != -1
    lea xax, [xcx].More
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetButtonText
; Purpose:    Return the text of a button.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
;             Arg2: -> CHR[NEO_TOOL_TEXT].
; Return:     Nothing.

Method NeoToolbar.GetButtonText, uses xbx xdi xsi, pButton:PNEO_TOOL_BUTTON, pBuffer:PSTRING
  local Info:NMTBDISPINFO

  SetObject xsi
  mov xbx, pButton
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  .if [xbx].NEO_TOOL_BUTTON.pText == LPSTR_TEXTCALLBACK
    invoke MemZero, addr Info, sizeof(NMTBDISPINFO)
    mov Info.dwMask, TBNF_TEXT
    m2m Info.idCommand, [xbx].NEO_TOOL_BUTTON.dCommand, eax
    m2m Info.lParam, [xbx].NEO_TOOL_BUTTON.xData, xax
    mov Info.pszText, xdi
    mov Info.cchText, NEO_TOOL_TEXT
    OCall xsi.SendNotify, addr Info, TBN_GETDISPINFO
    mov xax, Info.pszText
    .if xax != xdi && xax != NULL
      invoke StrCCopy, xdi, xax, NEO_TOOL_TEXT - 1
    .endif
    .if Info.dwMask & TBNF_DI_SETITEM
      OCall xsi.SetButtonText, xbx, xdi
    .endif
  .elseif [xbx].NEO_TOOL_BUTTON.pText != NULL
    invoke StrCCopy, xdi, [xbx].NEO_TOOL_BUTTON.pText, NEO_TOOL_TEXT - 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetCommand
; Purpose:    Return a button.
; Arguments:  Arg1: Command ID of the button.
; Return:     xax -> NEO_TOOL_BUTTON or NULL.

Method NeoToolbar.GetCommand, uses xsi, dCommand:DWORD
  SetObject xsi
  OCall xsi.FindCommand, dCommand
  OCall xsi.GetButton, eax                              ;NULL for -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetIdealSize
; Purpose:    Return the size of all buttons.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoToolbar.GetIdealSize, uses xsi, pSize:PPOINT
  SetObject xsi
  mov xcx, pSize
  mov [xcx].POINT.x, 7FFFh
  OCall xsi.GetBarSize, pSize
  mov [xsi].dDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetImage
; Purpose:    Return the image of a button.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
; Return:     eax = Index in the image list, negative = no image.

Method NeoToolbar.GetImage, uses xbx xsi, pButton:PNEO_TOOL_BUTTON
  local Info:NMTBDISPINFO

  SetObject xsi
  mov xbx, pButton
  mov eax, [xbx].NEO_TOOL_BUTTON.sdImage
  .if eax == I_IMAGECALLBACK
    invoke MemZero, addr Info, sizeof(NMTBDISPINFO)
    mov Info.dwMask, TBNF_IMAGE
    m2m Info.idCommand, [xbx].NEO_TOOL_BUTTON.dCommand, eax
    m2m Info.lParam, [xbx].NEO_TOOL_BUTTON.xData, xax
    mov Info.iImage, I_IMAGENONE
    OCall xsi.SendNotify, addr Info, TBN_GETDISPINFO
    mov eax, Info.iImage
    .if Info.dwMask & TBNF_DI_SETITEM
      mov [xbx].NEO_TOOL_BUTTON.sdImage, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetInfoButton
; Purpose:    Return the button of a TBBUTTONINFO.
; Arguments:  Arg1: Command ID or index.
;             Arg2: -> TBBUTTONINFO.
; Return:     eax = Index or -1.

Method NeoToolbar.GetInfoButton,, dIndex:DWORD, pInfo:POINTER
  SetObject xcx
  mov xdx, pInfo
  mov eax, dIndex
  .if [xdx].TBBUTTONINFO.dwMask & TBIF_BYINDEX
    .if eax >= [xcx].Buttons.dCount
      mov eax, -1
    .endif
  .else
    OCall xcx.FindCommand, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetMenuImage
; Purpose:    Create a bitmap with the image of a button, for the menu of More.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
; Return:     xax = Bitmap HANDLE or zero if there is no image.
; Note:       The canvas is used to paint it, the bar must be painted again.

Method NeoToolbar.GetMenuImage, uses xbx xdi xsi, pButton:PNEO_TOOL_BUTTON
  local BmpInfo:BITMAPINFO, Rct:RECT, hList:HIMAGELIST, sdImage:SDWORD, dPale:DWORD, Dim:POINT
  local pBlack:POINTER, pWhite:POINTER, pBits:POINTER, hBitmap:HBITMAP

  SetObject xsi
  m2z hBitmap
  m2z pWhite
  m2z dPale
  mov xbx, pButton
  mov sdImage, $32($OCall(xsi.GetImage, xbx))
  mov xax, [xsi].hImages
  .ifBitClr [xbx].NEO_TOOL_BUTTON.dState, TBSTATE_ENABLED
    .if [xsi].hDisabledImages != 0
      mov xax, [xsi].hDisabledImages
    .else
      mov dPale, TRUE
    .endif
  .endif
  mov hList, xax
  .if xax != 0 && sdImage >= 0
    OCall xsi.GetImageSize, hList, addr Dim
    m2z Rct.left
    m2z Rct.top
    m2m Rct.right, Dim.x, eax
    m2m Rct.bottom, Dim.y, eax
    ;Painted on black and on white, the difference is the opacity
    OCall xsi.FillBox, addr Rct, 0, 0
    OCall xsi.PaintImage, hList, sdImage, 0, 0, dPale
    invoke GdiFlush
    OCall xsi.SaveArea, 0, 0, Dim.x, Dim.y
    mov pBlack, xax
    .if xax != NULL
      OCall xsi.FillBox, addr Rct, 0, 0FFFFFFh
      OCall xsi.PaintImage, hList, sdImage, 0, 0, dPale
      invoke GdiFlush
      OCall xsi.SaveArea, 0, 0, Dim.x, Dim.y
      mov pWhite, xax
      .if xax != NULL
        mov eax, Dim.x
        mul Dim.y
        mov ebx, eax
        OCall xsi.MergeImages, pBlack, pWhite, ebx
        invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
        mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
        m2m BmpInfo.bmiHeader.biWidth, Dim.x, eax
        mov eax, Dim.y
        neg eax                                         ;Top-down
        mov BmpInfo.bmiHeader.biHeight, eax
        mov BmpInfo.bmiHeader.biPlanes, 1
        mov BmpInfo.bmiHeader.biBitCount, 32
        mov hBitmap, $invoke(CreateDIBSection, 0, addr BmpInfo, DIB_RGB_COLORS, addr pBits, 0, 0)
        .if xax != 0
          shl ebx, 2
          invoke MemClone, pBits, pBlack, ebx
        .endif
      .endif
    .endif
    MemFree pWhite, MEM_SAFE_FREE
    MemFree pBlack, MEM_SAFE_FREE
  .endif
  mov xax, hBitmap
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetMenuText
; Purpose:    Return the text of a button for the menu of More.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
;             Arg2: -> CHR[NEO_TOOL_TEXT]. If the last word of the tooltip is in parentheses, it follows
;                   after a tab character, e.g. "Copy (Ctrl+C)".
; Return:     Nothing.

Method NeoToolbar.GetMenuText, uses xbx xdi xsi, pButton:PNEO_TOOL_BUTTON, pBuffer:PSTRING
  local cName[NEO_TOOL_TEXT]:CHR, cTipText[NEO_TOOL_TEXT]:CHR, pKey:PSTRING, dPrefix:DWORD

  SetObject xsi
  mov xbx, pButton
  m2z pKey
  mov cTipText[0], 0
  .if ([xsi].dStyle & TBSTYLE_TOOLTIPS) || [xsi].dTipReady != FALSE
    OCall xsi.GetTipText, xbx, addr cTipText
    lea xdi, cTipText
    invoke StrLength, xdi
    .if eax > 3
      dec eax
      .if CHR ptr [xdi + sizeof(CHR)*xax] == ")"
        mov edx, eax
        .while edx != 0
          dec edx
          movzx ecx, CHR ptr [xdi + sizeof(CHR)*xdx]
          .break .if ecx == " "
          .if ecx == "("
            .if edx != 0 && CHR ptr [xdi + sizeof(CHR)*xdx - sizeof(CHR)] == " "
              mov CHR ptr [xdi + sizeof(CHR)*xax], 0
              mov CHR ptr [xdi + sizeof(CHR)*xdx - sizeof(CHR)], 0
              lea xcx, [xdi + sizeof(CHR)*xdx + sizeof(CHR)]
              mov pKey, xcx
            .endif
            .break
          .endif
        .endw
      .endif
    .endif
  .endif

  ;The tooltip replaces a missing text. Its & is no access key
  OCall xsi.GetButtonText, xbx, addr cName
  mov eax, [xbx].NEO_TOOL_BUTTON.dStyle
  and eax, BTNS_NOPREFIX
  xor eax, BTNS_NOPREFIX
  mov dPrefix, eax
  lea xcx, cName
  .if CHR ptr [xcx] == 0
    lea xcx, cTipText
    m2z dPrefix
  .endif
  mov xdi, pBuffer
  mov edx, NEO_PMENU_TEXT - 30                          ;Space for the shortcut
  .while edx != 0
    movzx eax, CHR ptr [xcx]
    .break .if eax < " "                                ;One line only
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov [xdi], ax
    else
      mov [xdi], al
    endif
    add xdi, sizeof(CHR)
    .if eax == "&" && dPrefix == FALSE
      mov CHR ptr [xdi], "&"
      add xdi, sizeof(CHR)
    .endif
    add xcx, sizeof(CHR)
    dec edx
  .endw
  mov CHR ptr [xdi], 0
  .if pKey != NULL
    mov CHR ptr [xdi], 9
    add xdi, sizeof(CHR)
    invoke StrCCopy, xdi, pKey, 24
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetNotifyWnd
; Purpose:    Return the window that gets the messages, see TB_SETPARENT.
; Arguments:  None.
; Return:     xax = Window HANDLE.

Method NeoToolbar.GetNotifyWnd
  SetObject xcx
  mov xax, [xcx].hNotifyWnd
  .if xax == 0
    invoke GetParent, [xcx].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.GetTipText
; Purpose:    Return the text of the tooltip of a button.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
;             Arg2: -> CHR[NEO_TOOL_TEXT].
; Return:     Nothing.

Method NeoToolbar.GetTipText, uses xbx xdi xsi, pButton:PNEO_TOOL_BUTTON, pBuffer:PSTRING
  local Info:NMTTDISPINFO

  SetObject xsi
  mov xbx, pButton
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  invoke MemZero, addr Info, sizeof(NMTTDISPINFO)
  mov eax, [xbx].NEO_TOOL_BUTTON.dCommand
  mov Info.hdr.idFrom, xax
  mov Info.hdr.code, TTN_GETDISPINFO
  m2m Info.hdr.hwndFrom, [xsi].Tip.hWnd, xax
  lea xax, Info.szText
  mov Info.lpszText, xax
  OCall xsi.AskTip, [xbx].NEO_TOOL_BUTTON.dCommand, addr Info
  mov xax, Info.lpszText
  .if xax != NULL && xax < 10000h
    mov edx, eax
    invoke LoadString, Info.hinst, edx, xdi, NEO_TOOL_TEXT
  .elseif xax != NULL
    invoke StrCCopy, xdi, xax, NEO_TOOL_TEXT - 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.InsertButton
; Purpose:    Insert a button.
; Arguments:  Arg1: Index.
;             Arg2: -> TBBUTTON.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.InsertButton, uses xbx xdi xsi, dIndex:DWORD, pSource:POINTER
  SetObject xsi
  MemAlloc sizeof(NEO_TOOL_BUTTON), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    mov xdi, pSource
    assume xbx:ptr NEO_TOOL_BUTTON, xdi:ptr TBBUTTON
    m2m [xbx].sdImage, [xdi].iBitmap, eax
    m2m [xbx].dCommand, [xdi].idCommand, eax
    movzx eax, [xdi].fsState
    mov [xbx].dState, eax
    movzx eax, [xdi].fsStyle
    mov [xbx].dStyle, eax
    m2m [xbx].xData, [xdi].dwData, xax
    .ifBitClr [xbx].dStyle, BTNS_SEP
      OCall xsi.SetButtonText, xbx, [xdi].iString
    .else
      m2m [xbx].xString, [xdi].iString, xax
    .endif
    assume xbx:NOTHING, xdi:NOTHING
    uMin dIndex, [xsi].Buttons.dCount, edi
    OCall [xsi].Buttons::DataCollection.InsertAt, edi, xbx
    .if edi <= [xsi].dHotButton && [xsi].dHotButton < NEO_TOOL_MORE
      inc [xsi].dHotButton
    .endif
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.IsClipped
; Purpose:    Find out if a button is not painted, see NTBS_EX_MORE and TBSTYLE_EX_HIDECLIPPEDBUTTONS.
; Arguments:  Arg1: Index of the button.
; Return:     eax = TRUE if it is not painted.

Method NeoToolbar.IsClipped, uses xsi, dIndex:DWORD
  local Rct:RECT

  SetObject xsi
  mov eax, dIndex
  .if eax == NEO_TOOL_MORE
    xor eax, eax
    ExitMethod
  .elseif eax >= [xsi].dMoreFirst                       ;-1 = there is no button More
    mov eax, TRUE
    ExitMethod
  .endif
  .ifBitSet [xsi].dToolStyle, TBSTYLE_EX_HIDECLIPPEDBUTTONS
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.GetButton, dIndex
    .if xax != NULL
      mov ecx, [xax].NEO_TOOL_BUTTON.Bounds.right
      .if SDWORD ptr ecx > Rct.right
        mov eax, TRUE
        ExitMethod
      .endif
      mov ecx, [xax].NEO_TOOL_BUTTON.Bounds.bottom
      .if ([xsi].dStyle & CCS_VERT) && SDWORD ptr ecx > Rct.bottom
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.IsDropPart
; Purpose:    Find out if a part opens a menu.
; Arguments:  Arg1: Part.
; Return:     eax = TRUE if it opens a menu.

Method NeoToolbar.IsDropPart, uses xsi, dPart:DWORD
  SetObject xsi
  mov eax, dPart
  .if eax & NEO_TOOL_DROP
    mov eax, TRUE
  .else
    dec eax
    OCall xsi.GetButton, eax
    .if xax != NULL
      mov ecx, [xax].NEO_TOOL_BUTTON.dStyle
      xor eax, eax
      .if (ecx & BTNS_WHOLEDROPDOWN) || ((ecx & BTNS_DROPDOWN) && \
          !([xsi].dToolStyle & TBSTYLE_EX_DRAWDDARROWS))
        inc eax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.IsOverMore
; Purpose:    Find out if a position is on the button More.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = TRUE if it is on the button.

Method NeoToolbar.IsOverMore, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.Update
  xor eax, eax
  .if [xsi].dMoreFirst != -1
    mov ecx, sdX
    mov edx, sdY
    .if SDWORD ptr ecx >= [xsi].More.Bounds.left && SDWORD ptr ecx < [xsi].More.Bounds.right && \
        SDWORD ptr edx >= [xsi].More.Bounds.top && SDWORD ptr edx < [xsi].More.Bounds.bottom
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Measure
; Purpose:    Compute the size of the buttons.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Measure, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC, Rct:RECT, cText[NEO_TOOL_TEXT]:CHR
  local dPadX:DWORD, dPadY:DWORD, dMin:DWORD, dHasText:DWORD, dGap:DWORD

  SetObject xsi
  ;Size of the images
  .if [xsi].hImages != 0
    OCall xsi.GetImageSize, [xsi].hImages, addr [xsi].ImageSize
  .endif
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  m2m [xsi].dTextHeight, TM.tmHeight, eax
  mov dPadX, $32($OCall(xsi.Scale, [xsi].Padding.x))
  mov dPadY, $32($OCall(xsi.Scale, [xsi].Padding.y))
  mov dGap, $32($OCall(xsi.Scale, [xsi].dListGap))
  mov ebx, [xsi].dMinSize
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_TARGET_TOUCH
  .endif
  mov dMin, $32($OCall(xsi.Scale, ebx))
  m2z dHasText
  m2z [xsi].dCommonWidth
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    mov xdi, $OCall(xsi.GetButton, ebx)
    assume xdi:ptr NEO_TOOL_BUTTON
    .ifBitClr [xdi].dStyle, BTNS_SEP
      m2z [xdi].sdContent
      .if [xdi].sdImage != I_IMAGENONE
        m2m [xdi].sdContent, [xsi].ImageSize.x, eax
      .endif
      OCall xsi.ShowsText, xdi
      .if eax != FALSE
        OCall xsi.GetButtonText, xdi, addr cText
        invoke MemZero, addr Rct, sizeof(RECT)
        mov eax, DT_CALCRECT or DT_SINGLELINE
        .ifBitSet [xdi].dStyle, BTNS_NOPREFIX
          or eax, DT_NOPREFIX
        .endif
        invoke DrawText, hDC, addr cText, -1, addr Rct, eax
        .if [xdi].dState & TBSTATE_HIDDEN
          ;Its text doesn't make the bar higher
        .else
          mov dHasText, TRUE
        .endif
        mov eax, Rct.right
        .ifBitSet [xsi].dStyle, TBSTYLE_LIST
          .if [xdi].sdContent != 0
            add eax, dGap
          .endif
          add [xdi].sdContent, eax
        .else
          sMax eax, [xdi].sdContent, eax
          mov [xdi].sdContent, eax
        .endif
      .endif
      mov eax, [xdi].sdContent
      add eax, dPadX
      add eax, dPadX
      uMax eax, dMin, eax
      uMax eax, [xsi].dMinWidth, eax
      .if [xsi].dMaxWidth != 0
        uMin eax, [xsi].dMaxWidth, eax
      .endif
      mov [xdi].sdContent, eax
      mov ecx, [xdi].dStyle
      .if !(ecx & BTNS_AUTOSIZE) && [xdi].dWidth == 0 && !([xdi].dState & TBSTATE_HIDDEN)
        uMax eax, [xsi].dCommonWidth, eax
        mov [xsi].dCommonWidth, eax
      .endif
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  uMax [xsi].dCommonWidth, [xsi].BtnSize.x, eax
  mov [xsi].dCommonWidth, eax

  ;Height
  mov eax, [xsi].ImageSize.y
  .if dHasText != FALSE
    .ifBitSet [xsi].dStyle, TBSTYLE_LIST
      uMax eax, TM.tmHeight, eax
    .else
      add eax, TM.tmHeight
    .endif
  .endif
  add eax, dPadY
  add eax, dPadY
  uMax eax, dMin, eax
  uMax eax, [xsi].BtnSize.y, eax
  mov [xsi].dRowHeight, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.MoveHot
; Purpose:    Move the hot item with the keyboard.
; Arguments:  Arg1: 1 = forward, -1 = back.
;             Arg2: Start, this button is not used.
; Return:     Nothing.

Method NeoToolbar.MoveHot, uses xbx xdi xsi, sdStep:SDWORD, dStart:DWORD
  local dTotal:DWORD

  SetObject xsi
  ;The button More is behind the last one
  mov eax, [xsi].Buttons.dCount
  .if [xsi].dMoreFirst != -1
    inc eax
  .endif
  mov dTotal, eax
  mov edi, eax
  mov ebx, dStart
  .if ebx == NEO_TOOL_MORE
    mov ebx, [xsi].Buttons.dCount
  .endif
  .while edi != 0
    add ebx, sdStep
    .if SDWORD ptr ebx < 0
      mov ebx, dTotal
      dec ebx
    .elseif ebx >= dTotal
      xor ebx, ebx
    .endif
    .if ebx == [xsi].Buttons.dCount
      OCall xsi.SetHot, NEO_TOOL_MORE, HICF_ARROWKEYS
      .break
    .endif
    OCall xsi.IsClipped, ebx
    .if eax == FALSE
      OCall xsi.GetButton, ebx
      mov ecx, [xax].NEO_TOOL_BUTTON.dState
      and ecx, TBSTATE_ENABLED or TBSTATE_HIDDEN
      .if ecx == TBSTATE_ENABLED && !([xax].NEO_TOOL_BUTTON.dStyle & BTNS_SEP)
        OCall xsi.SetHot, ebx, HICF_ARROWKEYS
        .break
      .endif
    .endif
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.NotifyButton
; Purpose:    Send WM_NOTIFY with NMTOOLBAR to the parent.
; Arguments:  Arg1: TBN_xxx.
;             Arg2: Index of the button.
; Return:     eax = Result of the parent.

Method NeoToolbar.NotifyButton, uses xbx xsi, dCode:DWORD, dIndex:DWORD
  local Info:NMTOOLBAR

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMTOOLBAR)
  OCall xsi.GetButton, dIndex
  .if xax != NULL
    mov xbx, xax
    m2m Info.iItem, [xbx].NEO_TOOL_BUTTON.dCommand, eax
    mov eax, dIndex
    .if eax >= [xsi].dMoreFirst                         ;It is in the menu of More
      CloneRect Info.rcButton, [xsi].More.Bounds, xax
    .else
      CloneRect Info.rcButton, [xbx].NEO_TOOL_BUTTON.Bounds, xax
    .endif
    OCall xsi.ReadButton, xbx, addr Info.tbButton
    mov xax, [xbx].NEO_TOOL_BUTTON.pText
    .if xax != NULL && xax != LPSTR_TEXTCALLBACK
      mov Info.pszText, xax
      invoke StrLength, xax
      mov Info.cchText, eax
    .endif
  .endif
  OCall xsi.SendNotify, addr Info, dCode                ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnAddBitmap
; Purpose:    Event procedure for TB_ADDBITMAP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the first new image or -1.

Method NeoToolbar.OnAddBitmap,, wParam:WPARAM, lParam:LPARAM
  local hModule:HINSTANCE

  SetObject xcx
  mov xdx, lParam
  mov xax, [xdx].TBADDBITMAP.hInst
  mov hModule, xax
  mov xax, [xdx].TBADDBITMAP.nID
  OCall xcx.AddImages, hModule, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnAddButtons
; Purpose:    Event procedure for TB_ADDBUTTONS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnAddButtons, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov edi, DWORD ptr wParam
  .while edi != 0
    OCall xsi.InsertButton, -1, xbx
    add xbx, sizeof(TBBUTTON)
    dec edi
  .endw
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnAddString
; Purpose:    Event procedure for TB_ADDSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the first text.

Method NeoToolbar.OnAddString, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dFirst:DWORD, pCopy:POINTER, cText[1024]:CHR

  SetObject xsi
  m2m dFirst, [xsi].Strings.dCount, eax
  mov xbx, lParam
  .if wParam != 0
    ;Resource: the first character separates the texts
    invoke LoadString, wParam, DWORD ptr lParam, addr cText, lengthof cText - 1
    .if eax == 0
      mov xax, -1
      ExitMethod
    .endif
    lea xbx, cText
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      lea xax, [xbx + 2*xax]
    else
      add xax, xbx
    endif
    mov CHR ptr [xax + sizeof(CHR)], 0                  ;Two zeros at the end
    movzx edi, CHR ptr [xbx]
    add xbx, sizeof(CHR)
    mov xdx, xbx
    .while TRUE
      movzx eax, CHR ptr [xdx]
      .break .if eax == 0
      .if eax == edi
        mov CHR ptr [xdx], 0
      .endif
      add xdx, sizeof(CHR)
    .endw
  .endif
  .while CHR ptr [xbx] != 0
    invoke StrLength, xbx
    inc eax
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      shl eax, 1
    endif
    mov edi, eax                                        ;Size with the zero
    MemAlloc edi
    .break .if xax == NULL
    mov pCopy, xax
    invoke MemClone, xax, xbx, edi
    OCall [xsi].Strings::DataCollection.Insert, pCopy
    add xbx, xdi
  .endw
  mov eax, dFirst
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnAutoSize
; Purpose:    Event procedure for TB_AUTOSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnAutoSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnCheck
; Purpose:    Event procedure for TB_CHECKBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnCheck, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_CHECKED, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnEnable
; Purpose:    Event procedure for TB_ENABLEBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnEnable, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_ENABLED, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnGrayed
; Purpose:    Event procedure for TB_INDETERMINATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnGrayed, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_INDETERMINATE, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnHide
; Purpose:    Event procedure for TB_HIDEBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnHide, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_HIDDEN, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsChecked
; Purpose:    Event procedure for TB_ISBUTTONCHECKED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsChecked,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_CHECKED
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsEnabled
; Purpose:    Event procedure for TB_ISBUTTONENABLED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsEnabled,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_ENABLED
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsGrayed
; Purpose:    Event procedure for TB_ISBUTTONINDETERMINATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsGrayed,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_INDETERMINATE
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsHidden
; Purpose:    Event procedure for TB_ISBUTTONHIDDEN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsHidden,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_HIDDEN
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsMarked
; Purpose:    Event procedure for TB_ISBUTTONHIGHLIGHTED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsMarked,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_MARKED
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnIsPressed
; Purpose:    Event procedure for TB_ISBUTTONPRESSED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE, FALSE or -1 if there is no such button.

Method NeoToolbar.OnBtnIsPressed,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    xor eax, eax
    .if ecx & TBSTATE_PRESSED
      inc eax
    .endif
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnMarked
; Purpose:    Event procedure for TB_MARKBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnMarked, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_MARKED, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnBtnPress
; Purpose:    Event procedure for TB_PRESSBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnBtnPress, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  movzx ecx, WORD ptr lParam
  mov ebx, ecx
  OCall xsi.SetFlag, eax, TBSTATE_PRESSED, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnButtonCount
; Purpose:    Event procedure for TB_BUTTONCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of buttons.

Method NeoToolbar.OnButtonCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Buttons.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnCaptureChanged
; Purpose:    Event procedure for WM_CAPTURECHANGED message. Moving a button is cancelled.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnCaptureChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dMoving != -1
    mov [xsi].dMoving, -1
    mov [xsi].Mark.iButton, -1
    OCall xsi.Invalidate
  .endif
  ACall xsi.OnCaptureChanged, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnChangeBitmap
; Purpose:    Event procedure for TB_CHANGEBITMAP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnChangeBitmap, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetCommand, DWORD ptr wParam
  .if xax != NULL
    m2m [xax].NEO_TOOL_BUTTON.sdImage, DWORD ptr lParam, ecx
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnCommandToIndex
; Purpose:    Event procedure for TB_COMMANDTOINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoToolbar.OnCommandToIndex,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindCommand, DWORD ptr wParam
  if TARGET_BITNESS eq 64
    cdqe                                                ;-1 for the application
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Buttons::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  OCall [xsi].Strings::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnCustomize
; Purpose:    Event procedure for TB_CUSTOMIZE message. Shows the dialog NeoToolDialog until it is closed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnCustomize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam
  SetObject xsi
  ;The window class exists only if the program uses MakeObjects NeoToolDialog
  invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoToolDialog"), NULL, WS_POPUP, 0, 0, 0, 0, 0, 0, hInstance, NULL
  .if xax != 0
    mov xbx, xax
    invoke SendMessage, xbx, WM_USER + 1, [xsi].hWnd, 0 ;WM_NEO_CUSTOMIZE
    invoke DestroyWindow, xbx
  .else
    invoke MessageBeep, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnDeleteButton
; Purpose:    Event procedure for TB_DELETEBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnDeleteButton, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.RemoveButton, DWORD ptr wParam, TRUE))
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetAnchor
; Purpose:    Event procedure for TB_GETANCHORHIGHLIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoToolbar.OnGetAnchor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dAnchor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetBitmap
; Purpose:    Event procedure for TB_GETBITMAP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the image.

Method NeoToolbar.OnGetBitmap,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov eax, [xax].NEO_TOOL_BUTTON.sdImage
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetBtnText
; Purpose:    Event procedure for TB_GETBUTTONTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters or -1.

Method NeoToolbar.OnGetBtnText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cText[NEO_TOOL_TEXT]:CHR

  SetObject xsi
  mov xbx, lParam
  OCall xsi.GetCommand, DWORD ptr wParam
  .if xax == NULL
    mov xax, -1
  .elseif [xax].NEO_TOOL_BUTTON.pText == NULL
    mov xax, -1
  .else
    mov xdx, xax
    OCall xsi.GetButtonText, xdx, addr cText
    .if xbx != NULL
      invoke StrCopy, xbx, addr cText
    .endif
    invoke StrLength, addr cText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetButton
; Purpose:    Event procedure for TB_GETBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnGetButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetButton, DWORD ptr wParam
  .if xax != NULL
    OCall xsi.ReadButton, xax, lParam
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetButtonSize
; Purpose:    Event procedure for TB_GETBUTTONSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width and height.

Method NeoToolbar.OnGetButtonSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov eax, [xsi].dRowHeight
  shl eax, 16
  or eax, [xsi].dCommonWidth
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetDisImages
; Purpose:    Event procedure for TB_GETDISABLEDIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoToolbar.OnGetDisImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hDisabledImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Enter presses the button with the keyboard focus.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoToolbar.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov xcx, lParam
  .if xcx != NULL
    .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_RETURN
      mov eax, DLGC_WANTMESSAGE
      ExitMethod
    .endif
  .endif
  mov eax, DLGC_WANTARROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetDropRect
; Purpose:    Event procedure for TB_GETITEMDROPDOWNRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnGetDropRect, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.OnGetItemRect, wParam, lParam
  .if eax != FALSE
    OCall xsi.GetButton, DWORD ptr wParam
    OCall xsi.GetArrow, xax
    mov xcx, lParam
    mov edx, [xcx].RECT.right
    sub edx, eax
    mov [xcx].RECT.left, edx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetExtStyle
; Purpose:    Event procedure for TB_GETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoToolbar.OnGetExtStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dToolStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetHotImages
; Purpose:    Event procedure for TB_GETHOTIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoToolbar.OnGetHotImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hHotImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetHotItem
; Purpose:    Event procedure for TB_GETHOTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoToolbar.OnGetHotItem,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dHotButton
  .if eax == NEO_TOOL_MORE
    mov eax, -1
  .endif
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetIdealSize
; Purpose:    Event procedure for TB_GETIDEALSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnGetIdealSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Ideal:POINT

  SetObject xsi
  OCall xsi.GetIdealSize, addr Ideal
  mov xcx, lParam
  .if wParam == FALSE
    m2m [xcx].POINT.x, Ideal.x, eax
  .else
    m2m [xcx].POINT.y, Ideal.y, eax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetImages
; Purpose:    Event procedure for TB_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoToolbar.OnGetImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetInfo
; Purpose:    Event procedure for TB_GETBUTTONINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoToolbar.OnGetInfo, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD, dLength:DWORD, cText[NEO_TOOL_TEXT]:CHR

  SetObject xsi
  mov xdi, lParam
  mov dIndex, $32($OCall(xsi.GetInfoButton, DWORD ptr wParam, xdi))
  .if eax != -1
    OCall xsi.Update
    mov xbx, $OCall(xsi.GetButton, dIndex)
    assume xbx:ptr NEO_TOOL_BUTTON, xdi:ptr TBBUTTONINFO
    .if [xdi].dwMask & TBIF_COMMAND
      m2m [xdi].idCommand, [xbx].dCommand, eax
    .endif
    .if [xdi].dwMask & TBIF_IMAGE
      m2m [xdi].iImage, [xbx].sdImage, eax
    .endif
    .if [xdi].dwMask & TBIF_LPARAM
      m2m [xdi].lParam, [xbx].xData, xax
    .endif
    .if [xdi].dwMask & TBIF_SIZE
      mov eax, [xbx].Bounds.right
      sub eax, [xbx].Bounds.left
      mov [xdi].cx_, ax
    .endif
    .if [xdi].dwMask & TBIF_STATE
      mov eax, [xbx].dState
      mov [xdi].fsState, al
    .endif
    .if [xdi].dwMask & TBIF_STYLE
      mov eax, [xbx].dStyle
      mov [xdi].fsStyle, al
    .endif
    .if ([xdi].dwMask & TBIF_TEXT) && [xdi].pszText != NULL && [xdi].cchText > 0
      OCall xsi.GetButtonText, xbx, addr cText
      mov eax, [xdi].cchText
      dec eax
      mov dLength, eax
      invoke StrCCopy, [xdi].pszText, addr cText, dLength
    .endif
    assume xbx:NOTHING, xdi:NOTHING
    mov eax, dIndex
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetItemRect
; Purpose:    Event procedure for TB_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnGetItemRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov xbx, lParam
  OCall xsi.GetButton, DWORD ptr wParam
  .if xax != NULL
    .ifBitSet [xax].NEO_TOOL_BUTTON.dState, TBSTATE_HIDDEN
      xor eax, eax
    .else
      CloneRect RECT ptr [xbx], [xax].NEO_TOOL_BUTTON.Bounds, xcx
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetMark
; Purpose:    Event procedure for TB_GETINSERTMARK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnGetMark, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, lParam
  m2m [xcx].TBINSERTMARK.iButton, [xsi].Mark.iButton, eax
  m2m [xcx].TBINSERTMARK.dwFlags, [xsi].Mark.dwFlags, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetMarkColor
; Purpose:    Event procedure for TB_GETINSERTMARKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoToolbar.OnGetMarkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMarkColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetMaxSize
; Purpose:    Event procedure for TB_GETMAXSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnGetMaxSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov xcx, lParam
  m2m [xcx].POINT.x, [xsi].Extent.x, eax
  m2m [xcx].POINT.y, [xsi].Extent.y, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetPadding
; Purpose:    Event procedure for TB_GETPADDING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Horizontal and vertical space.

Method NeoToolbar.OnGetPadding,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Padding.y
  shl eax, 16
  or eax, [xcx].Padding.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetPreImages
; Purpose:    Event procedure for TB_GETPRESSEDIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoToolbar.OnGetPreImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hPressedImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetRect
; Purpose:    Event procedure for TB_GETRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnGetRect, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindCommand, DWORD ptr wParam
  mov edx, eax
  OCall xsi.OnGetItemRect, xdx, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetRows
; Purpose:    Event procedure for TB_GETROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of rows.

Method NeoToolbar.OnGetRows, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov eax, [xsi].dRows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetState
; Purpose:    Event procedure for TB_GETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TBSTATE_xxx or -1.

Method NeoToolbar.OnGetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetCommand, DWORD ptr wParam
  .if xax != NULL
    mov eax, [xax].NEO_TOOL_BUTTON.dState
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetString
; Purpose:    Event procedure for TB_GETSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters or -1.

Method NeoToolbar.OnGetString, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xsi
  movzx edx, wParam.DOUBLEWORD.HiWrd
  mov xax, -1
  .if edx < [xsi].Strings.dCount
    mov xbx, $OCall([xsi].Strings::DataCollection.ItemAt, edx)
    .if lParam != NULL
      movzx eax, wParam.DOUBLEWORD.LoWrd
      .if eax != 0
        dec eax
        mov dLength, eax
        invoke StrCCopy, lParam, xbx, dLength
      .endif
    .endif
    invoke StrLength, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetTextRows
; Purpose:    Event procedure for TB_GETTEXTROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoToolbar.OnGetTextRows,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dTextRows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetTip
; Purpose:    Event procedure for TB_GETTOOLTIPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE of the tooltip.

Method NeoToolbar.OnGetTip, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if ([xsi].dStyle & TBSTYLE_TOOLTIPS) || [xsi].dTipReady != FALSE
    OCall xsi.GetTip
    mov xax, [xsi].Tip.hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnGetToolStyle
; Purpose:    Event procedure for TB_GETSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoToolbar.OnGetToolStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnHitTest
; Purpose:    Event procedure for TB_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index, negative for a separator or outside of the buttons.

Method NeoToolbar.OnHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.ButtonAt, [xbx].POINT.x, [xbx].POINT.y
  .if eax != -1
    mov edi, eax
    OCall xsi.GetButton, edi
    mov ecx, [xax].NEO_TOOL_BUTTON.dStyle
    mov eax, edi
    .if ecx & BTNS_SEP
      neg eax
    .endif
  .else
    ;The next button on the right side, or behind the last one
    xor edi, edi
    .while edi < [xsi].Buttons.dCount
      OCall xsi.GetButton, edi
      mov ecx, [xbx].POINT.x
      .break .if SDWORD ptr ecx < [xax].NEO_TOOL_BUTTON.Bounds.left
      inc edi
    .endw
    mov eax, edi
    neg eax
  .endif
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnInsertButton
; Purpose:    Event procedure for TB_INSERTBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnInsertButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.InsertButton, DWORD ptr wParam, lParam
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dHotButton
  mov eax, DWORD ptr wParam
  .ifBitSet [xsi].dStyle, CCS_VERT
    ;Vertical bar: Down goes to the next button, Right opens the menu
    .if eax == VK_DOWN
      mov eax, VK_RIGHT
    .elseif eax == VK_UP
      mov eax, VK_LEFT
    .elseif eax == VK_RIGHT
      OCall xsi.GetButton, ebx
      .if xax != NULL
        .if [xax].NEO_TOOL_BUTTON.dStyle & (BTNS_DROPDOWN or BTNS_WHOLEDROPDOWN)
          OCall xsi.Drop, ebx                           ;Last call, it can destroy the object
          xor eax, eax
          ExitMethod
        .endif
      .endif
      mov eax, VK_RIGHT
    .endif
  .endif
  .if eax == VK_RIGHT
    OCall xsi.MoveHot, 1, ebx
  .elseif eax == VK_LEFT
    OCall xsi.MoveHot, -1, ebx
  .elseif eax == VK_HOME
    OCall xsi.MoveHot, 1, -1
  .elseif eax == VK_END
    OCall xsi.MoveHot, -1, 0
  .elseif eax == VK_DOWN || eax == VK_UP
    OCall xsi.GetButton, ebx
    .if xax != NULL
      .if ([xax].NEO_TOOL_BUTTON.dStyle & (BTNS_DROPDOWN or BTNS_WHOLEDROPDOWN)) && wParam == VK_DOWN
        OCall xsi.Drop, ebx                             ;Last call, it can destroy the object
      .elseif wParam == VK_DOWN
        OCall xsi.MoveHot, 1, ebx
      .else
        OCall xsi.MoveHot, -1, ebx
      .endif
    .endif
  .elseif (eax == VK_SPACE || eax == VK_RETURN) && ebx != -1
    lea eax, [ebx + 1]
    OCall xsi.IsDropPart, eax
    .if eax != FALSE
      OCall xsi.Drop, ebx                               ;Last call, it can destroy the object
    .else
      OCall xsi.Click, ebx                              ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnKillFocus, wParam, lParam
  OCall xsi.SetHot, -1, HICF_OTHER
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message. With CCS_ADJUSTABLE, a button can be moved while
;             the Shift key is down (Alt key with TBSTYLE_ALTDRAG), and a double click beside the buttons
;             shows the dialog.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnLButtonDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.IsOverMore, Pnt.x, Pnt.y
  .if eax == FALSE && ([xsi].dStyle & CCS_ADJUSTABLE)
    mov eax, VK_SHIFT
    .ifBitSet [xsi].dStyle, TBSTYLE_ALTDRAG
      mov eax, VK_MENU
    .endif
    invoke GetKeyState, eax
    .if ax & 8000h
      OCall xsi.ButtonAt, Pnt.x, Pnt.y
      .if eax != -1
        mov [xsi].dMoving, eax
        invoke SetCapture, [xsi].hWnd
        invoke LoadCursor, 0, IDC_SIZEALL
        invoke SetCursor, xax
        xor eax, eax
        ExitMethod
      .endif
    .else
      OCall xsi.ButtonAt, Pnt.x, Pnt.y
      mov ebx, eax
      .if ebx != -1
        OCall xsi.GetButton, ebx
        .ifBitClr [xax].NEO_TOOL_BUTTON.dStyle, BTNS_SEP
          xor ebx, ebx
        .else
          mov ebx, -1
        .endif
      .endif
      .if ebx == -1
        OCall xsi.IsDoubleClick, 0FFFEh                 ;Not a button
        .if eax != FALSE
          invoke PostMessage, [xsi].hWnd, TB_CUSTOMIZE, 0, 0
        .endif
      .endif
    .endif
  .endif
  ACall xsi.OnLButtonDown, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].dMoving != -1
    PntS2Pnt Pnt, lParam
    OCall xsi.EndMove, Pnt.x, Pnt.y
    xor eax, eax
  .else
    ACall xsi.OnLButtonUp, wParam, lParam               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnLoadImages
; Purpose:    Event procedure for TB_LOADIMAGES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnLoadImages, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.AddImages, lParam, wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnMapAccel
; Purpose:    Event procedure for TB_MAPACCELERATOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if a button has this access key.

Method NeoToolbar.OnMapAccel, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cText[NEO_TOOL_TEXT]:CHR

  SetObject xsi
  invoke CharUpper, wParam
  movzx edi, ax
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.GetButton, ebx
    mov ecx, [xax].NEO_TOOL_BUTTON.dState
    and ecx, TBSTATE_ENABLED or TBSTATE_HIDDEN
    .if ecx == TBSTATE_ENABLED && !([xax].NEO_TOOL_BUTTON.dStyle & (BTNS_NOPREFIX or BTNS_SEP))
      mov xdx, xax
    OCall xsi.GetButtonText, xdx, addr cText
      DCall NULL::NeoToolbar.CutPrefix, addr cText
      .if eax != 0
        invoke CharUpper, xax
        movzx eax, ax
        .if eax == edi
          OCall xsi.GetButton, ebx
          mov ecx, [xax].NEO_TOOL_BUTTON.dCommand
          mov xax, lParam
          mov [xax], ecx
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnMarkHitTest
; Purpose:    Event procedure for TB_INSERTMARKHITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the position is on a button.

Method NeoToolbar.OnMarkHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, wParam
  mov xdi, lParam
  OCall xsi.ButtonAt, [xbx].POINT.x, [xbx].POINT.y
  mov [xdi].TBINSERTMARK.iButton, eax
  mov [xdi].TBINSERTMARK.dwFlags, TBIMHT_BACKGROUND
  .if eax != -1
    m2z [xdi].TBINSERTMARK.dwFlags
    OCall xsi.GetButton, eax
    mov ecx, [xax].NEO_TOOL_BUTTON.Bounds.left
    add ecx, [xax].NEO_TOOL_BUTTON.Bounds.right
    sar ecx, 1
    .if SDWORD ptr ecx < [xbx].POINT.x
      mov [xdi].TBINSERTMARK.dwFlags, TBIMHT_AFTER
    .endif
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnMouseLeave, wParam, lParam
  OCall xsi.SyncHot
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, NewMark:TBINSERTMARK

  SetObject xsi
  .if [xsi].dMoving != -1
    ;Show where the button goes
    PntS2Pnt Pnt, lParam
    invoke SendMessage, [xsi].hWnd, TB_INSERTMARKHITTEST, addr Pnt, addr NewMark
    mov eax, NewMark.iButton
    mov ecx, NewMark.dwFlags
    .if eax != [xsi].Mark.iButton || ecx != [xsi].Mark.dwFlags
      invoke SendMessage, [xsi].hWnd, TB_SETINSERTMARK, 0, addr NewMark
    .endif
    invoke LoadCursor, 0, IDC_SIZEALL
    invoke SetCursor, xax
    xor eax, eax
    ExitMethod
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
  OCall xsi.SyncHot
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnMoveButton
; Purpose:    Event procedure for TB_MOVEBUTTON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnMoveButton, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetButton, DWORD ptr wParam
  .if xax != NULL
    mov xbx, xax
    OCall [xsi].Buttons::DataCollection.DeleteAt, DWORD ptr wParam
    mov eax, DWORD ptr lParam
    uMin eax, [xsi].Buttons.dCount, edi
    OCall [xsi].Buttons::DataCollection.InsertAt, edi, xbx
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnNeoAccess
; Purpose:    Event procedure for WM_NEO_ACCESS message. For screen readers the button More is the part behind
;             the last button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = NAR_xxx.

Method NeoToolbar.OnNeoAccess, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  .if wParam == NAX_PARTAT
    SetObject xsi
    ACall xsi.OnNeoAccess, wParam, lParam
    mov xbx, lParam
    mov ecx, [xbx].POINT.x
    and ecx, 0FFFFh                                     ;The arrow belongs to the button
    .if ecx == NEO_TOOL_MORE + 1
      mov ecx, [xsi].Buttons.dCount
      inc ecx
    .endif
    mov [xbx].POINT.x, ecx
  .else
    SetObject xsi
    ACall xsi.OnNeoAccess, wParam, lParam               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result.

Method NeoToolbar.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, lParam
  .if [xsi].dTipReady != FALSE
    mov xax, [xcx].NMHDR.hwndFrom
    .if xax == [xsi].Tip.hWnd
      .if [xcx].NMHDR.code == TTN_GETDISPINFO
        mov xax, [xcx].NMHDR.idFrom
        OCall xsi.AskTip, eax, lParam
        xor eax, eax
      .else
        .if [xcx].NMHDR.code == TTN_SHOW && ([xsi].dStyle & CCS_VERT)
          mov xax, [xcx].NMHDR.idFrom
          OCall xsi.PlaceTip, eax                       ;The parent can move it again
        .endif
        OCall xsi.GetNotifyWnd
        mov xcx, xax
        invoke SendMessage, xcx, WM_NOTIFY, wParam, lParam
      .endif
      ExitMethod
    .endif
  .endif
  ACall xsi.OnNotify, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetAnchor
; Purpose:    Event procedure for TB_SETANCHORHIGHLIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoToolbar.OnSetAnchor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dAnchor
  m2m [xcx].dAnchor, DWORD ptr wParam, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetBitmapSize
; Purpose:    Event procedure for TB_SETBITMAPSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnSetBitmapSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov [xsi].BitmapSize.x, eax
  mov [xsi].ImageSize.x, eax
  movzx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].BitmapSize.y, eax
  mov [xsi].ImageSize.y, eax
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetButtonSize
; Purpose:    Event procedure for TB_SETBUTTONSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnSetButtonSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov [xsi].BtnSize.x, eax
  movzx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].BtnSize.y, eax
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetButtonWidth
; Purpose:    Event procedure for TB_SETBUTTONWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnSetButtonWidth, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov [xsi].dMinWidth, eax
  movzx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].dMaxWidth, eax
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetCmdID
; Purpose:    Event procedure for TB_SETCMDID message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnSetCmdID, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetButton, DWORD ptr wParam
  .if xax != NULL
    m2m [xax].NEO_TOOL_BUTTON.dCommand, DWORD ptr lParam, ecx
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetDisImages
; Purpose:    Event procedure for TB_SETDISABLEDIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoToolbar.OnSetDisImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hDisabledImages
  m2m [xsi].hDisabledImages, lParam, xax
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetExtStyle
; Purpose:    Event procedure for TB_SETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous style.

Method NeoToolbar.OnSetExtStyle, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dToolStyle
  mov eax, DWORD ptr lParam
  mov ecx, DWORD ptr wParam                             ;Mask, zero = all
  .if ecx != 0
    and eax, ecx
    not ecx
    and ecx, ebx
    or eax, ecx
  .endif
  mov [xsi].dToolStyle, eax
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  .if [xsi].dHotButton == -1
    OCall xsi.MoveHot, 1, -1
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetHotImages
; Purpose:    Event procedure for TB_SETHOTIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoToolbar.OnSetHotImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hHotImages
  m2m [xsi].hHotImages, lParam, xax
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetHotItem
; Purpose:    Event procedure for TB_SETHOTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous index or -1.

Method NeoToolbar.OnSetHotItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dHotButton
  mov eax, DWORD ptr wParam
  .if eax >= [xsi].Buttons.dCount
    mov eax, -1
  .endif
  OCall xsi.SetHot, eax, HICF_OTHER
  mov eax, ebx
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetImages
; Purpose:    Event procedure for TB_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoToolbar.OnSetImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hImages
  m2m [xsi].hImages, lParam, xax
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetIndent
; Purpose:    Event procedure for TB_SETINDENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnSetIndent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dIndent, DWORD ptr wParam, eax
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetInfo
; Purpose:    Event procedure for TB_SETBUTTONINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnSetInfo, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  SetObject xsi
  mov xdi, lParam
  mov ebx, $32($OCall(xsi.GetInfoButton, DWORD ptr wParam, xdi))
  .if ebx != -1
    mov dIndex, ebx
    mov xbx, $OCall(xsi.GetButton, ebx)
    assume xbx:ptr NEO_TOOL_BUTTON, xdi:ptr TBBUTTONINFO
    .if [xdi].dwMask & TBIF_COMMAND
      m2m [xbx].dCommand, [xdi].idCommand, eax
    .endif
    .if [xdi].dwMask & TBIF_IMAGE
      m2m [xbx].sdImage, [xdi].iImage, eax
    .endif
    .if [xdi].dwMask & TBIF_LPARAM
      m2m [xbx].xData, [xdi].lParam, xax
    .endif
    .if [xdi].dwMask & TBIF_SIZE
      movzx eax, [xdi].cx_
      mov [xbx].dWidth, eax
    .endif
    .if [xdi].dwMask & TBIF_STATE
      movzx eax, [xdi].fsState
      mov [xbx].dState, eax
    .endif
    .if [xdi].dwMask & TBIF_STYLE
      movzx eax, [xdi].fsStyle
      mov [xbx].dStyle, eax
    .endif
    .if [xdi].dwMask & TBIF_TEXT
      OCall xsi.SetButtonText, xbx, [xdi].pszText
    .endif
    assume xbx:NOTHING, xdi:NOTHING
    OCall xsi.Changed
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetListGap
; Purpose:    Event procedure for TB_SETLISTGAP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnSetListGap, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dListGap, DWORD ptr wParam, eax
  OCall xsi.Changed
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetMark
; Purpose:    Event procedure for TB_SETINSERTMARK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnSetMark, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, lParam
  m2m [xsi].Mark.iButton, [xcx].TBINSERTMARK.iButton, eax
  m2m [xsi].Mark.dwFlags, [xcx].TBINSERTMARK.dwFlags, eax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetMarkColor
; Purpose:    Event procedure for TB_SETINSERTMARKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoToolbar.OnSetMarkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMarkColor
  m2m [xcx].dMarkColor, DWORD ptr lParam, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetPadding
; Purpose:    Event procedure for TB_SETPADDING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous space.

Method NeoToolbar.OnSetPadding, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.OnGetPadding, 0, 0))
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov [xsi].Padding.x, eax
  movzx eax, lParam.DOUBLEWORD.HiWrd
  mov [xsi].Padding.y, eax
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetParent
; Purpose:    Event procedure for TB_SETPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous window HANDLE.

Method NeoToolbar.OnSetParent, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.GetNotifyWnd)
  m2m [xsi].hNotifyWnd, wParam, xax
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetPreImages
; Purpose:    Event procedure for TB_SETPRESSEDIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoToolbar.OnSetPreImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hPressedImages
  m2m [xsi].hPressedImages, lParam, xax
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetRows
; Purpose:    Event procedure for TB_SETROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnSetRows, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dRows:DWORD, dNumber:DWORD, Ideal:POINT

  SetObject xsi
  movzx ecx, wParam.DOUBLEWORD.LoWrd
  sMax ecx, 1, ecx
  mov dRows, ecx
  m2z dNumber
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.GetButton, ebx
    BitClr [xax].NEO_TOOL_BUTTON.dState, TBSTATE_WRAP
    .if !([xax].NEO_TOOL_BUTTON.dStyle & BTNS_SEP) && !([xax].NEO_TOOL_BUTTON.dState & TBSTATE_HIDDEN)
      inc dNumber
    .endif
    inc ebx
  .endw
  ;Buttons for each row, rounded up
  mov eax, dNumber
  add eax, dRows
  dec eax
  xor edx, edx
  div dRows
  uMax eax, 1, eax
  mov dNumber, eax
  xor ebx, ebx
  xor edi, edi
  .while ebx < [xsi].Buttons.dCount
    OCall xsi.GetButton, ebx
    .if !([xax].NEO_TOOL_BUTTON.dStyle & BTNS_SEP) && !([xax].NEO_TOOL_BUTTON.dState & TBSTATE_HIDDEN)
      inc edi
      .if edi == dNumber
        BitSet [xax].NEO_TOOL_BUTTON.dState, TBSTATE_WRAP
        xor edi, edi
      .endif
    .endif
    inc ebx
  .endw
  OCall xsi.GetIdealSize, addr Ideal
  mov xcx, lParam
  .if xcx != NULL
    m2z [xcx].RECT.left
    m2z [xcx].RECT.top
    m2m [xcx].RECT.right, Ideal.x, eax
    m2m [xcx].RECT.bottom, Ideal.y, eax
  .endif
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetState
; Purpose:    Event procedure for TB_SETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.OnSetState, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetCommand, DWORD ptr wParam
  .if xax != NULL
    movzx ecx, WORD ptr lParam
    mov edx, [xax].NEO_TOOL_BUTTON.dState
    mov [xax].NEO_TOOL_BUTTON.dState, ecx
    xor edx, ecx
    .if edx & (TBSTATE_HIDDEN or TBSTATE_WRAP)
      OCall xsi.Changed
    .else
      OCall xsi.Invalidate
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetTextFlags
; Purpose:    Event procedure for TB_SETDRAWTEXTFLAGS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous flags.

Method NeoToolbar.OnSetTextFlags, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dTextFlags
  mov eax, DWORD ptr lParam
  and eax, DWORD ptr wParam
  mov [xsi].dTextFlags, eax
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetTextRows
; Purpose:    Event procedure for TB_SETMAXTEXTROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoToolbar.OnSetTextRows, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dTextRows, DWORD ptr wParam, eax
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnSetToolStyle
; Purpose:    Event procedure for TB_SETSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnSetToolStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SetWindowLongPtr, [xcx].hWnd, GWL_STYLE, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnStructSize
; Purpose:    Event procedure for TB_BUTTONSTRUCTSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnStructSize,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolbar.OnStyleChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if DWORD ptr wParam == GWL_STYLE
    mov xcx, lParam
    m2m [xsi].dStyle, [xcx].STYLESTRUCT.styleNew, eax
    OCall xsi.Changed
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.OpenMore
; Purpose:    Show the buttons that have no space as a menu.
; Arguments:  None.
; Return:     eax = NEO_TOOL_MENU_ID + index of a button, ID of an item of a submenu or zero = canceled.

Method NeoToolbar.OpenMore, uses xbx xdi xsi
  local hMenu:HMENU, Info:MENUITEMINFO, cText[NEO_TOOL_TEXT]:CHR, dSeparator:DWORD, dResult:DWORD
  local Rct:RECT, hTool:HWND, Msg:MSG, Pnt:POINT

  SetObject xsi
  OCall xsi.Update
  m2m hTool, [xsi].hWnd, xax
  mov hMenu, $invoke(CreatePopupMenu)
  m2z dSeparator
  mov ebx, [xsi].dMoreFirst
  .while ebx < [xsi].Buttons.dCount
    mov xdi, $OCall(xsi.GetButton, ebx)
    assume xdi:ptr NEO_TOOL_BUTTON
    .if [xdi].dState & TBSTATE_HIDDEN
    .elseif [xdi].dStyle & BTNS_SEP
      mov dSeparator, TRUE
    .else
      invoke GetMenuItemCount, hMenu
      .if eax != 0 && dSeparator != FALSE               ;Only between two items
        invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
      .endif
      m2z dSeparator
      OCall xsi.GetMenuText, xdi, addr cText
      invoke MemZero, addr Info, sizeof(MENUITEMINFO)
      mov Info.cbSize, sizeof(MENUITEMINFO)
      mov Info.fMask, MIIM_STRING or MIIM_STATE or MIIM_ID or MIIM_FTYPE or MIIM_BITMAP
      lea eax, [ebx + NEO_TOOL_MENU_ID]
      mov Info.wID, eax
      lea xax, cText
      mov Info.dwTypeData, xax
      .if [xdi].dState & (TBSTATE_CHECKED or TBSTATE_INDETERMINATE)
        mov Info.fState, MFS_CHECKED
        .if [xdi].dStyle & BTNS_GROUP
          mov Info.fType, MFT_RADIOCHECK
        .endif
      .endif
      .if !([xdi].dState & TBSTATE_ENABLED)
        or Info.fState, MFS_GRAYED
      .elseif [xdi].dStyle & (BTNS_DROPDOWN or BTNS_WHOLEDROPDOWN)
        OCall xsi.AskMenu, ebx
        mov Info.hSubMenu, xax
        .if xax != 0
          or Info.fMask, MIIM_SUBMENU
        .endif
      .endif
      mov Info.hbmpItem, $OCall(xsi.GetMenuImage, xdi)
      invoke InsertMenuItem, hMenu, -1, TRUE, addr Info
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw

  ;Below the button, beside it in a vertical bar
  OCall xsi.Invalidate                                  ;GetMenuImage has used the canvas
  CloneRect Rct, [xsi].More.Bounds, xax
  invoke MapWindowPoints, hTool, 0, addr Rct, 2
  mov eax, Rct.left
  mov ecx, Rct.bottom
  .ifBitSet [xsi].dStyle, CCS_VERT
    mov eax, Rct.right
    mov ecx, Rct.top
  .endif
  mov Rct.left, eax
  mov Rct.top, ecx
  mov dResult, $32($DCall(hTool::NeoPopupMenu.Track, [xsi].pTheme, hMenu, Rct.left, Rct.top))

  xor ebx, ebx
  mov edi, $32($invoke(GetMenuItemCount, hMenu))
  .while ebx < edi
    invoke MemZero, addr Info, sizeof(MENUITEMINFO)
    mov Info.cbSize, sizeof(MENUITEMINFO)
    mov Info.fMask, MIIM_BITMAP
    invoke GetMenuItemInfo, hMenu, ebx, TRUE, addr Info
    .if eax != FALSE && Info.hbmpItem != 0
      invoke DeleteObject, Info.hbmpItem
    .endif
    inc ebx
  .endw
  invoke DestroyMenu, hMenu                             ;The submenus too

  ;A click on the button closes its menu and doesn't open it again
  .if dResult == 0
    invoke IsWindow, hTool
    .if eax != FALSE
      invoke PeekMessage, addr Msg, hTool, WM_LBUTTONDOWN, WM_LBUTTONDOWN, PM_NOREMOVE
      .if eax != FALSE
        PntS2Pnt Pnt, Msg.lParam
        OCall xsi.IsOverMore, Pnt.x, Pnt.y
        .if eax != FALSE
          invoke PeekMessage, addr Msg, hTool, WM_LBUTTONDOWN, WM_LBUTTONDOWN, PM_REMOVE
        .endif
      .endif
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoToolbar.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, Draw:NMTBCUSTOMDRAW, dResult:DWORD, dItem:DWORD, dClrText:DWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.Update
  .ifBitClr [xsi].dStyle, CCS_NODIVIDER                 ;Line to the content
    CloneRect Rct, RECT ptr [xbx], xax
    OCall xsi.Scale, 1
    .ifBitSet [xsi].dStyle, CCS_VERT
      mov ecx, Rct.right
      sub ecx, eax
      mov Rct.left, ecx
    .else
      mov ecx, Rct.bottom
      sub ecx, eax
      mov Rct.top, ecx
    .endif
    OCall xsi.GetColor, NTC_BORDER_DISABLED
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT

  invoke MemZero, addr Draw, sizeof(NMTBCUSTOMDRAW)
  CloneRect Draw.nmcd.rc, RECT ptr [xbx], xax
  mov dResult, $32($OCall(xsi.CustomDraw, addr Draw, CDDS_PREPAINT, 0))
  .ifBitClr dResult, CDRF_SKIPDEFAULT
    xor edi, edi
    .while edi < [xsi].Buttons.dCount
      mov xbx, $OCall(xsi.GetButton, edi)
      OCall xsi.IsClipped, edi
      .if eax == FALSE && !([xbx].NEO_TOOL_BUTTON.dState & TBSTATE_HIDDEN)
        .ifBitSet [xbx].NEO_TOOL_BUTTON.dStyle, BTNS_SEP
          OCall xsi.PaintSeparator, xbx
        .else
          m2z dItem
          mov dClrText, CLR_NONE
          .ifBitSet dResult, CDRF_NOTIFYITEMDRAW
            mov Draw.clrText, CLR_NONE
            mov dItem, $32($OCall(xsi.CustomDraw, addr Draw, CDDS_ITEMPREPAINT, edi))
            m2m dClrText, Draw.clrText, eax
          .endif
          .ifBitClr dItem, CDRF_SKIPDEFAULT
            OCall xsi.PaintButtonBox, edi, dClrText
          .endif
          .ifBitSet dItem, CDRF_NOTIFYPOSTPAINT
            OCall xsi.CustomDraw, addr Draw, CDDS_ITEMPOSTPAINT, edi
          .endif
        .endif
      .endif
      inc edi
    .endw
    .if [xsi].dMoreFirst != -1
      OCall xsi.PaintButtonBox, NEO_TOOL_MORE, CLR_NONE
    .endif
    .ifBitSet dResult, CDRF_NOTIFYPOSTPAINT
      OCall xsi.CustomDraw, addr Draw, CDDS_POSTPAINT, 0
    .endif
  .endif
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush

  ;Insertion mark
  .if [xsi].Mark.iButton != -1
    OCall xsi.GetButton, [xsi].Mark.iButton
    .if xax != NULL
      CloneRect Rct, [xax].NEO_TOOL_BUTTON.Bounds, xcx
      mov ebx, $32($OCall(xsi.Scale, 1))
      mov eax, Rct.left
      .if [xsi].Mark.dwFlags & TBIMHT_AFTER
        mov eax, Rct.right
      .endif
      mov ecx, eax
      sub eax, ebx
      add ecx, ebx
      mov Rct.left, eax
      mov Rct.right, ecx
      mov eax, [xsi].dMarkColor
      .if eax == CLR_NONE
        OCall xsi.GetColor, NTC_ACCENT
      .endif
      mov ecx, eax
      mov dClrText, ecx
      OCall xsi.FillBox, addr Rct, 0, dClrText
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PaintButtonBox
; Purpose:    Paint a button.
; Arguments:  Arg1: Index of the button.
;             Arg2: Color of the text or CLR_NONE.
; Return:     Nothing.

Method NeoToolbar.PaintButtonBox, uses xbx xdi xsi, dIndex:DWORD, dTextColor:COLORREF
  local Rct:RECT, Box:RECT, cText[NEO_TOOL_TEXT]:CHR, dFace:DWORD, dClrText:DWORD, dPressed:DWORD
  local dRadius:DWORD, sdPixel:SDWORD, sdX:SDWORD, sdY:SDWORD, sdImage:SDWORD, dShow:DWORD
  local dFlags:DWORD, hList:HIMAGELIST, dHot:DWORD, dDisabled:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.GetButton, dIndex)
  assume xbx:ptr NEO_TOOL_BUTTON
  CloneRect Rct, [xbx].Bounds, xax
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))

  ;State
  m2z dPressed
  m2z dHot
  m2z dDisabled
  mov eax, dIndex
  .if ([xsi].dCtlState & NEOS_DISABLED) || !([xbx].dState & TBSTATE_ENABLED)
    mov dDisabled, TRUE
  .elseif eax == [xsi].dDropItem
    mov dPressed, TRUE
  .else
    .if eax == [xsi].dHotButton
      mov dHot, TRUE
    .endif
    inc eax
    mov ecx, [xsi].dPressedPart
    .if (eax == ecx && ecx == [xsi].dHotPart) || ([xbx].dState & TBSTATE_PRESSED)
      mov dPressed, TRUE
    .endif
  .endif

  ;Background
  mov dFace, -1
  mov dClrText, NTC_TEXT
  .if dPressed != FALSE
    mov dFace, NTC_FACE_PRESSED
    mov dClrText, NTC_TEXT_PRESSED
  .elseif dHot != FALSE || ([xbx].dState & TBSTATE_MARKED)
    mov dFace, NTC_FACE_HOT
    mov dClrText, NTC_TEXT_HOT
  .elseif [xbx].dState & (TBSTATE_CHECKED or TBSTATE_INDETERMINATE)
    mov dFace, NTC_SELECTION
    mov dClrText, NTC_TEXT_PRESSED
  .endif
  .if dDisabled != FALSE
    mov dClrText, NTC_TEXT_DISABLED
  .endif
  invoke GdiFlush
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if eax == NEOS_FOCUSED && dHot != FALSE
    OCall xsi.PaintFocus, addr Rct
  .endif
  .if dFace != -1
    CloneRect Box, Rct, xax
    mov eax, sdPixel
    neg eax
    mov ecx, [xsi].dCtlState
    and ecx, NEOS_FOCUSED or NEOS_HIDEFOCUS
    .if ecx == NEOS_FOCUSED && dHot != FALSE
      lea eax, [eax + 2*eax]
    .endif
    mov edi, eax
    GrowRect Box, edi
    .if [xbx].dState & TBSTATE_CHECKED
      mov eax, NTC_ACCENT
      .if dDisabled != FALSE
        mov eax, NTC_BORDER_DISABLED
      .endif
      mov edi, $32($OCall(xsi.GetColor, eax))
      OCall xsi.FillBox, addr Box, dRadius, edi
      mov edi, sdPixel
      neg edi
      GrowRect Box, edi
      add dRadius, edi
    .endif
    mov edi, $32($OCall(xsi.GetColor, dFace))
    OCall xsi.FillBox, addr Box, dRadius, edi
  .endif
  mov eax, dTextColor
  .if eax == CLR_NONE || dDisabled != FALSE
    OCall xsi.GetColor, dClrText
  .endif
  mov dClrText, eax
  invoke SetTextColor, [xsi].Canvas.hDC, dClrText

  .if dIndex == NEO_TOOL_MORE
    ;Three dots
    mov dRadius, $32($OCall(xsi.Scale, 1))
    mov edi, dRadius
    shl edi, 1                                          ;Size of a dot
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, edi
    sar eax, 1
    mov Box.top, eax
    add eax, edi
    mov Box.bottom, eax
    lea ecx, [4*edi + edi]
    add ecx, edi                                        ;3 dots with 1.5 times their size between them
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, ecx
    sar eax, 1
    mov Box.left, eax
    mov sdX, 3
    .while sdX != 0
      mov eax, Box.left
      add eax, edi
      mov Box.right, eax
      OCall xsi.FillBox, addr Box, dRadius, dClrText
      mov eax, dRadius
      lea ecx, [2*edi]
      add ecx, eax
      add Box.left, ecx
      dec sdX
    .endw
    assume xbx:NOTHING
    ExitMethod
    assume xbx:ptr NEO_TOOL_BUTTON
  .endif

  ;Arrow
  mov edi, $32($OCall(xsi.GetArrow, xbx))
  .if edi != 0
    CloneRect Box, Rct, xax
    mov eax, Rct.right
    sub eax, edi
    mov Box.left, eax
    mov Rct.right, eax
    .ifBitSet [xbx].dStyle, BTNS_WHOLEDROPDOWN
      mov eax, sdPixel
      shl eax, 2
      sub Box.left, eax                                 ;Nearer to the text
      sub Box.right, eax
    .endif
    .if dFace != -1 && !([xbx].dStyle & BTNS_WHOLEDROPDOWN)
      ;Line between the button and its arrow
      mov eax, Box.left
      mov ecx, Box.right
      mov sdX, ecx
      add eax, sdPixel
      mov Box.right, eax
      mov eax, sdPixel
      lea eax, [4*eax + eax]
      add Box.top, eax
      sub Box.bottom, eax
      mov edi, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
      OCall xsi.FillBox, addr Box, 0, edi
      m2m Box.right, sdX, eax
      m2m Box.top, Rct.top, eax
      m2m Box.bottom, Rct.bottom, eax
    .endif
    mov edi, NEO_ARROW_DOWN
    .ifBitSet [xsi].dStyle, CCS_VERT
      mov edi, NEO_ARROW_RIGHT                          ;The menu is beside a vertical bar
    .endif
    OCall xsi.DrawArrow, addr Box, edi, dClrText
  .endif

  mov dShow, $32($OCall(xsi.ShowsText, xbx))
  .if eax != FALSE
    OCall xsi.GetButtonText, xbx, addr cText
  .endif
  mov sdImage, $32($OCall(xsi.GetImage, xbx))

  ;Place of image and text
  mov dFlags, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS
  .ifBitSet [xbx].dStyle, BTNS_NOPREFIX
    or dFlags, DT_NOPREFIX
  .elseif [xsi].dCtlState & NEOS_HIDEACCEL
    or dFlags, DT_HIDEPREFIX
  .endif
  mov eax, [xsi].dTextFlags
  or dFlags, eax
  mov edi, [xsi].ImageSize.x
  .if sdImage == I_IMAGENONE
    xor edi, edi
  .endif
  .if ([xsi].dStyle & TBSTYLE_LIST) && dShow != FALSE
    ;Image on the left side of the text
    OCall xsi.Scale, [xsi].Padding.x
    add eax, Rct.left
    mov sdX, eax
    .if edi != 0
      add eax, edi
      mov edi, eax
      OCall xsi.Scale, [xsi].dListGap
      add eax, edi
    .else
      or dFlags, DT_CENTER                              ;Text only
      mov eax, Rct.left
    .endif
    mov Box.left, eax
    mov eax, Rct.right
    mov Box.right, eax
    m2m Box.top, Rct.top, eax
    m2m Box.bottom, Rct.bottom, eax
  .else
    ;Image above the text
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, edi
    sar eax, 1
    mov sdX, eax
    CloneRect Box, Rct, xax
    or dFlags, DT_CENTER
  .endif
  mov eax, Rct.top
  add eax, Rct.bottom
  sub eax, [xsi].ImageSize.y
  .if dShow != FALSE && !([xsi].dStyle & TBSTYLE_LIST)
    sub eax, [xsi].dTextHeight
    mov ecx, eax
    sar ecx, 1
    add ecx, [xsi].ImageSize.y
    mov Box.top, ecx
    add ecx, [xsi].dTextHeight
    mov Box.bottom, ecx
  .endif
  sar eax, 1
  mov sdY, eax

  ;Image list for the state
  mov xax, [xsi].hImages
  .if dDisabled != FALSE
    .if [xsi].hDisabledImages != 0
      mov xax, [xsi].hDisabledImages
      m2z dDisabled
    .endif
  .elseif dPressed != FALSE && [xsi].hPressedImages != 0
    mov xax, [xsi].hPressedImages
  .elseif (dHot != FALSE || dPressed != FALSE) && [xsi].hHotImages != 0
    mov xax, [xsi].hHotImages
  .endif
  mov hList, xax
  OCall xsi.PaintImage, hList, sdImage, sdX, sdY, dDisabled
  .if dShow != FALSE
    invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Box, dFlags
  .endif
  invoke GdiFlush
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PaintSeparator
; Purpose:    Paint a separator.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
; Return:     Nothing.

Method NeoToolbar.PaintSeparator, uses xbx xdi xsi, pButton:PNEO_TOOL_BUTTON
  local Rct:RECT

  SetObject xsi
  mov xbx, pButton
  CloneRect Rct, [xbx].NEO_TOOL_BUTTON.Bounds, xax
  mov edi, $32($OCall(xsi.Scale, 4))
  OCall xsi.Scale, 1
  .if ([xsi].dStyle & CCS_VERT) && ([xbx].NEO_TOOL_BUTTON.dState & TBSTATE_WRAP)
    add Rct.left, edi
    sub Rct.right, edi
    mov ecx, Rct.top
    add ecx, Rct.bottom
    sub ecx, eax
    sar ecx, 1
    mov Rct.top, ecx
    add ecx, eax
    mov Rct.bottom, ecx
  .else
    add Rct.top, edi
    sub Rct.bottom, edi
    mov ecx, Rct.left
    add ecx, Rct.right
    sub ecx, eax
    sar ecx, 1
    mov Rct.left, ecx
    add ecx, eax
    mov Rct.right, ecx
  .endif
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoToolbar.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsOverMore, sdX, sdY
  .if eax != FALSE
    mov eax, NEO_TOOL_MORE + 1
    ExitMethod
  .endif
  mov ebx, $32($OCall(xsi.ButtonAt, sdX, sdY))
  .if ebx == -1
    xor eax, eax
  .else
    mov xdi, $OCall(xsi.GetButton, ebx)
    xor eax, eax
    .if !([xdi].NEO_TOOL_BUTTON.dStyle & BTNS_SEP) && \
        ([xdi].NEO_TOOL_BUTTON.dState & TBSTATE_ENABLED)
      inc ebx
      .ifBitClr [xdi].NEO_TOOL_BUTTON.dStyle, BTNS_WHOLEDROPDOWN
        OCall xsi.GetArrow, xdi
        .if eax != 0
          mov ecx, [xdi].NEO_TOOL_BUTTON.Bounds.right
          sub ecx, eax
          .if SDWORD ptr ecx <= sdX
            or ebx, NEO_TOOL_DROP
          .endif
        .endif
      .endif
      mov eax, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PartPress
; Purpose:    The mouse button was pressed on a part.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoToolbar.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov eax, sdY
  shl eax, 16
  movzx ecx, WORD ptr sdX
  or eax, ecx
  mov [xsi].dPressPos, eax
  mov ebx, dPart
  and ebx, 0FFFFh
  dec ebx
  OCall xsi.SetHot, ebx, HICF_MOUSE or HICF_LMOUSE
  .if ebx != NEO_TOOL_MORE
    mov eax, [xsi].dPressPos
    OCall xsi.SendButtonMouse, NM_LDOWN, ebx, eax
  .endif
  OCall xsi.IsDropPart, dPart
  .if eax != FALSE
    OCall xsi.Drop, ebx                                 ;Last call, it can destroy the object
  .else
    OCall xsi.NotifyButton, TBN_BEGINDRAG, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoToolbar.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local xData:XWORD, dCommand:DWORD, dDouble:DWORD

  SetObject xsi
  mov ebx, dPart
  dec ebx
  mov xdi, [xsi].hWnd
  OCall xsi.NotifyButton, TBN_ENDDRAG, ebx
  OCall xsi.SyncHot
  .if dInside != FALSE
    OCall xsi.GetButton, ebx
    .if xax != NULL
      m2m xData, [xax].NEO_TOOL_BUTTON.xData, xcx
      m2m dCommand, [xax].NEO_TOOL_BUTTON.dCommand, ecx
      mov dDouble, $32($OCall(xsi.IsDoubleClick, dPart))
      OCall xsi.Click, ebx
      invoke IsWindow, xdi
      .if eax != FALSE
        mov ebx, NM_CLICK
        .if dDouble != FALSE
          mov ebx, NM_DBLCLK
        .endif
        mov eax, [xsi].dPressPos
        mov xdi, xax
        mov eax, dCommand
        OCall xsi.SendMouse, ebx, xax, xData, xdi       ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PlaceButtons
; Purpose:    Compute the places of the buttons.
; Arguments:  Arg1: Width of the bar in pixels.
; Return:     eax = Height of the bar.

Method NeoToolbar.PlaceButtons, uses xbx xdi xsi, dBarWidth:DWORD
  local sdX:SDWORD, sdY:SDWORD, dWidth:DWORD, dMargin:DWORD, dRow:DWORD, dUniform:DWORD
  local dEndRow:DWORD, dSpace:DWORD

  SetObject xsi
  OCall xsi.Measure
  mov dMargin, $32($OCall(xsi.Scale, NEO_TOOL_MARGIN))
  mov sdY, eax
  add eax, [xsi].dIndent
  mov sdX, eax
  m2z dRow
  m2z [xsi].Extent.x
  m2z dEndRow
  mov dUniform, TRUE
  .if ([xsi].dStyle & TBSTYLE_LIST) && ([xsi].dToolStyle & TBSTYLE_EX_MIXEDBUTTONS)
    m2z dUniform
  .endif
  xor ebx, ebx
  .while ebx < [xsi].Buttons.dCount
    mov xdi, $OCall(xsi.GetButton, ebx)
    assume xdi:ptr NEO_TOOL_BUTTON
    m2z [xdi].Bounds.left
    m2z [xdi].Bounds.top
    m2z [xdi].Bounds.right
    m2z [xdi].Bounds.bottom
    .ifBitClr [xdi].dState, TBSTATE_HIDDEN
      mov dEndRow, FALSE
      m2z dSpace
      .ifBitSet [xdi].dStyle, BTNS_SEP
        mov eax, [xdi].dWidth
        .if eax == 0
          mov eax, [xdi].sdImage                        ;Width of a separator
          .if SDWORD ptr eax <= 0
            OCall xsi.Scale, NEO_TOOL_SEPARATOR
          .endif
        .endif
        mov dWidth, eax
        .ifBitSet [xdi].dState, TBSTATE_WRAP            ;It separates two rows
          mov dSpace, eax
          .ifBitSet [xsi].dStyle, CCS_VERT
            m2m dWidth, [xsi].dCommonWidth, eax
          .endif
        .endif
      .else
        mov eax, [xdi].dWidth
        .if eax == 0
          mov eax, [xdi].sdContent
          .if dUniform != FALSE && !([xdi].dStyle & BTNS_AUTOSIZE)
            mov eax, [xsi].dCommonWidth
          .endif
          mov dWidth, eax
          OCall xsi.GetArrow, xdi
          add eax, dWidth
        .endif
        mov dWidth, eax
      .endif

      ;TBSTYLE_WRAPABLE: next row if there is no space. A row doesn't start with a separator
      mov eax, sdX
      add eax, dWidth
      add eax, dMargin
      .if ([xsi].dStyle & TBSTYLE_WRAPABLE) && SDWORD ptr eax > dBarWidth && dSpace == 0
        mov eax, dMargin
        add eax, [xsi].dIndent
        .if eax != sdX
          mov sdX, eax
          mov eax, [xsi].dRowHeight
          add eax, dMargin
          add sdY, eax
          inc dRow
          .ifBitSet [xdi].dStyle, BTNS_SEP
            inc ebx
            .continue
          .endif
        .endif
      .endif

      m2m [xdi].dRow, dRow, eax
      mov eax, sdX
      mov [xdi].Bounds.left, eax
      add eax, dWidth
      mov [xdi].Bounds.right, eax
      mov sdX, eax
      sMax eax, [xsi].Extent.x, eax
      mov [xsi].Extent.x, eax
      mov eax, sdY
      mov ecx, eax
      add ecx, [xsi].dRowHeight
      .if dSpace != 0                                   ;Horizontal line below the row
        .ifBitSet [xsi].dStyle, CCS_VERT
          mov ecx, eax
          add ecx, dSpace
        .endif
      .endif
      mov [xdi].Bounds.top, eax
      mov [xdi].Bounds.bottom, ecx

      .ifBitSet [xdi].dState, TBSTATE_WRAP
        mov eax, dMargin
        add eax, [xsi].dIndent
        mov sdX, eax
        mov eax, dSpace
        .if !([xsi].dStyle & CCS_VERT) || dSpace == 0
          add eax, [xsi].dRowHeight
        .endif
        add eax, dMargin
        add sdY, eax
        inc dRow
        mov dEndRow, TRUE
      .endif
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw
  mov eax, sdY
  .if dEndRow == FALSE || [xsi].Buttons.dCount == 0
    inc dRow
    add eax, [xsi].dRowHeight
    add eax, dMargin
  .endif
  mov [xsi].Extent.y, eax
  mov ecx, dMargin
  add [xsi].Extent.x, ecx
  m2m [xsi].dRows, dRow, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PlaceMore
; Purpose:    Hide the buttons that have no space and place the button More, see NTBS_EX_MORE.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoToolbar.PlaceMore, uses xbx xdi xsi, pRect:PRECT
  local sdMargin:SDWORD, sdSize:SDWORD, sdEnd:SDWORD

  SetObject xsi
  mov [xsi].dMoreFirst, -1
  .ifBitSet [xsi].dToolStyle, NTBS_EX_MORE
    mov xbx, pRect
    mov eax, [xbx].RECT.right
    .ifBitSet [xsi].dStyle, CCS_VERT
      mov eax, [xbx].RECT.bottom
    .endif
    mov sdEnd, eax
    OCall xsi.FitButtons, eax
    .if eax != -1
      ;Size of the button in the direction of the bar
      mov edi, [xsi].dMinSize
      .if [xsi].dTouch != 0
        mov edi, NEO_TARGET_TOUCH
      .endif
      mov sdSize, $32($OCall(xsi.Scale, edi))
      mov sdMargin, $32($OCall(xsi.Scale, NEO_TOOL_MARGIN))
      sub sdEnd, eax
      mov ecx, sdEnd
      sub ecx, sdSize
      mov edi, ecx                                      ;Begin of the button
      .ifBitSet [xsi].dStyle, CCS_VERT
        sub ecx, eax
      .endif
      mov eax, ecx
      OCall xsi.FitButtons, eax
      mov ebx, eax

      invoke MemZero, addr [xsi].More, sizeof(NEO_TOOL_BUTTON)
      mov [xsi].More.dCommand, -2                       ;Not a command, ID for the tooltip
      mov [xsi].More.sdImage, I_IMAGENONE
      mov [xsi].More.dState, TBSTATE_ENABLED
      mov [xsi].More.dStyle, BTNS_WHOLEDROPDOWN or BTNS_AUTOSIZE or BTNS_NOPREFIX
      m2m [xsi].More.pText, [xsi].pMoreText, xax
      mov eax, sdMargin
      .ifBitSet [xsi].dStyle, CCS_VERT
        mov [xsi].More.Bounds.top, edi
        m2m [xsi].More.Bounds.bottom, sdEnd, ecx
        add eax, [xsi].dIndent
        mov [xsi].More.Bounds.left, eax
        mov eax, [xsi].Extent.x                         ;As wide as all columns
        sub eax, sdMargin
        mov [xsi].More.Bounds.right, eax
      .else
        mov [xsi].More.Bounds.left, edi
        m2m [xsi].More.Bounds.right, sdEnd, ecx
        ;The row can be in the middle, see Update
        mov [xsi].More.Bounds.top, eax
        xor edi, edi
        .while edi < [xsi].Buttons.dCount
          OCall xsi.GetButton, edi
          .ifBitClr [xax].NEO_TOOL_BUTTON.dState, TBSTATE_HIDDEN
            m2m [xsi].More.Bounds.top, [xax].NEO_TOOL_BUTTON.Bounds.top, ecx
            .break
          .endif
          inc edi
        .endw
        mov eax, [xsi].More.Bounds.top
        add eax, [xsi].dRowHeight
        mov [xsi].More.Bounds.bottom, eax
      .endif
      mov [xsi].dMoreFirst, ebx
    .endif
  .endif

  ;The hot button can be in the menu now
  mov eax, [xsi].dHotButton
  .if eax == NEO_TOOL_MORE
    .if [xsi].dMoreFirst == -1
      mov [xsi].dHotButton, -1
    .endif
  .elseif eax != -1 && eax >= [xsi].dMoreFirst
    mov [xsi].dHotButton, NEO_TOOL_MORE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.PlaceTip
; Purpose:    Move the tooltip beside a vertical bar, so that it doesn't cover the next buttons.
; Arguments:  Arg1: Command ID of the button.
; Return:     Nothing.

Method NeoToolbar.PlaceTip, uses xbx xdi xsi, dCommand:DWORD
  local Bar:RECT, Rct:RECT, Tip:RECT, MonInfo:MONITORINFO, sdGap:SDWORD

  SetObject xsi
  mov eax, dCommand
  .if eax == [xsi].More.dCommand && [xsi].dMoreFirst != -1
    mov eax, NEO_TOOL_MORE
  .else
    OCall xsi.FindCommand, dCommand
  .endif
  OCall xsi.GetButton, eax
  .if xax != NULL
    CloneRect Rct, [xax].NEO_TOOL_BUTTON.Bounds, xcx
    invoke MapWindowPoints, [xsi].hWnd, 0, addr Rct, 2
    invoke GetWindowRect, [xsi].hWnd, addr Bar
    invoke GetWindowRect, [xsi].Tip.hWnd, addr Tip
    mov ebx, Tip.right
    sub ebx, Tip.left                                   ;Width
    mov eax, Tip.top
    sub Tip.bottom, eax                                 ;Height
    mov sdGap, $32($OCall(xsi.Scale, 4))
    mov MonInfo.cbSize, sizeof(MONITORINFO)
    invoke MonitorFromRect, addr Rct, MONITOR_DEFAULTTONEAREST
    mov xcx, xax
    invoke GetMonitorInfo, xcx, addr MonInfo

    mov edi, Bar.right
    add edi, sdGap
    mov eax, Bar.left
    sub eax, sdGap
    sub eax, ebx                                        ;Place on the left side
    mov ecx, edi
    add ecx, ebx
    mov edx, [xsi].dStyle
    and edx, CCS_RIGHT
    .if (SDWORD ptr ecx > MonInfo.rcWork.right || edx == CCS_RIGHT) && \
        SDWORD ptr eax >= MonInfo.rcWork.left
      mov edi, eax
    .endif
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, Tip.bottom
    sar eax, 1
    mov ecx, MonInfo.rcWork.bottom
    sub ecx, Tip.bottom
    .if SDWORD ptr eax > ecx
      mov eax, ecx
    .endif
    .if SDWORD ptr eax < MonInfo.rcWork.top
      mov eax, MonInfo.rcWork.top
    .endif
    mov ebx, eax
    invoke SetWindowPos, [xsi].Tip.hWnd, 0, edi, ebx, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.ReadButton
; Purpose:    Copy a button to the structure of Windows.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
;             Arg2: -> TBBUTTON.
; Return:     Nothing.

Method NeoToolbar.ReadButton, uses xbx xdi, pButton:PNEO_TOOL_BUTTON, pTarget:POINTER
  mov xbx, pButton
  mov xdi, pTarget
  assume xbx:ptr NEO_TOOL_BUTTON, xdi:ptr TBBUTTON
  invoke MemZero, xdi, sizeof(TBBUTTON)
  m2m [xdi].iBitmap, [xbx].sdImage, eax
  m2m [xdi].idCommand, [xbx].dCommand, eax
  mov eax, [xbx].dState
  mov [xdi].fsState, al
  mov eax, [xbx].dStyle
  mov [xdi].fsStyle, al
  m2m [xdi].dwData, [xbx].xData, xax
  mov xax, [xbx].xString
  .if xax >= 10000h && xax != LPSTR_TEXTCALLBACK
    mov xax, [xbx].pText
  .endif
  mov [xdi].iString, xax
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.RemoveButton
; Purpose:    Delete a button.
; Arguments:  Arg1: Index of the button.
;             Arg2: TRUE = tell it the parent with TBN_DELETINGBUTTON.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.RemoveButton, uses xbx xsi, dIndex:DWORD, dTell:DWORD
  SetObject xsi
  OCall xsi.GetButton, dIndex
  .if xax != NULL
    .if dTell != FALSE
      OCall xsi.NotifyButton, TBN_DELETINGBUTTON, dIndex
    .endif
    OCall xsi.GetButton, dIndex
    mov xbx, xax
    .if [xbx].NEO_TOOL_BUTTON.pText != LPSTR_TEXTCALLBACK
      invoke StrDispose, [xbx].NEO_TOOL_BUTTON.pText
    .endif
    OCall [xsi].Buttons::DataCollection.DisposeAt, dIndex
    mov [xsi].dHotButton, -1
    .if dTell != FALSE
      OCall xsi.Changed
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.RightClick
; Purpose:    Tell the parent that the right mouse button was used.
; Arguments:  Arg1: Position, lParam of the mouse message.
; Return:     eax = TRUE if the parent has done everything.

Method NeoToolbar.RightClick, uses xbx xsi, lParam:LPARAM
  local Pnt:POINT, xData:XWORD

  SetObject xsi
  PntS2Pnt Pnt, lParam
  m2z xData
  mov xbx, -1
  OCall xsi.ButtonAt, Pnt.x, Pnt.y
  .if eax != -1
    OCall xsi.GetButton, eax
    m2m xData, [xax].NEO_TOOL_BUTTON.xData, xcx
    mov ebx, [xax].NEO_TOOL_BUTTON.dCommand
  .endif
  OCall xsi.SendMouse, NM_RCLICK, xbx, xData, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SendButtonMouse
; Purpose:    Send WM_NOTIFY with NMMOUSE for a button to the parent.
; Arguments:  Arg1: NM_xxx.
;             Arg2: Index of the button.
;             Arg3: Position, lParam of the mouse message.
; Return:     eax = Result of the parent.

Method NeoToolbar.SendButtonMouse, uses xbx xdi xsi, dCode:DWORD, dIndex:DWORD, dPosition:DWORD
  SetObject xsi
  OCall xsi.GetButton, dIndex
  .if xax != NULL
    mov xbx, xax
    mov eax, [xbx].NEO_TOOL_BUTTON.dCommand
    mov xdi, xax
    mov eax, dPosition
    OCall xsi.SendMouse, dCode, xdi, [xbx].NEO_TOOL_BUTTON.xData, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SendNotify
; Purpose:    Send WM_NOTIFY to the parent.
; Arguments:  Arg1: -> NMHDR or structure that starts with it, or NULL.
;             Arg2: Notification.
; Return:     xax = Result.

Method NeoToolbar.SendNotify, uses xbx xdi xsi, pHeader:POINTER, dCode:DWORD
  SetObject xsi
  .if [xsi].hNotifyWnd == 0 || pHeader == NULL
    ACall xsi.SendNotify, pHeader, dCode
  .else
    mov xbx, pHeader
    mov xdi, [xsi].hNotifyWnd
    m2m [xbx].NMHDR.hwndFrom, [xsi].hWnd, xax
    m2m [xbx].NMHDR.code, dCode, eax
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_ID
    mov [xbx].NMHDR.idFrom, xax
    invoke SendMessage, xdi, WM_NOTIFY, [xbx].NMHDR.idFrom, xbx ;Last call
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SetButtonText
; Purpose:    Set the text of a button.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
;             Arg2: -> Text, LPSTR_TEXTCALLBACK or index of a text of TB_ADDSTRING.
; Return:     Nothing.

Method NeoToolbar.SetButtonText, uses xbx xsi, pButton:PNEO_TOOL_BUTTON, xText:XWORD
  SetObject xsi
  mov xbx, pButton
  .if [xbx].NEO_TOOL_BUTTON.pText != LPSTR_TEXTCALLBACK
    invoke StrDispose, [xbx].NEO_TOOL_BUTTON.pText
  .endif
  m2z [xbx].NEO_TOOL_BUTTON.pText
  mov xax, xText
  mov [xbx].NEO_TOOL_BUTTON.xString, xax
  .if xax == LPSTR_TEXTCALLBACK
    mov [xbx].NEO_TOOL_BUTTON.pText, xax
  .else
    .if xax < 10000h
      .if eax < [xsi].Strings.dCount
        mov edx, eax
        OCall [xsi].Strings::DataCollection.ItemAt, edx
      .else
        xor eax, eax
      .endif
    .endif
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov [xbx].NEO_TOOL_BUTTON.pText, $invoke(StrNew, xax)
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SetFlag
; Purpose:    Change the state of a button. In a group only one button is checked.
; Arguments:  Arg1: Index of the button.
;             Arg2: TBSTATE_xxx.
;             Arg3: TRUE = set, FALSE = clear.
; Return:     eax = TRUE if succeeded.

Method NeoToolbar.SetFlag, uses xbx xdi xsi, dIndex:DWORD, dFlag:DWORD, dSet:DWORD
  SetObject xsi
  OCall xsi.GetButton, dIndex
  .if xax != NULL
    mov xdi, xax
    mov ecx, dFlag
    mov eax, [xdi].NEO_TOOL_BUTTON.dState
    .if dSet != FALSE
      or eax, ecx
    .else
      not ecx
      and eax, ecx
    .endif
    .if eax != [xdi].NEO_TOOL_BUTTON.dState
      mov [xdi].NEO_TOOL_BUTTON.dState, eax
      mov eax, [xdi].NEO_TOOL_BUTTON.dStyle
      and eax, BTNS_GROUP or BTNS_CHECK
      .if dFlag == TBSTATE_CHECKED && dSet != FALSE && eax == BTNS_GROUP or BTNS_CHECK
        ;Neighbors on the left, then on the right side
        mov ebx, dIndex
        .while ebx != 0
          dec ebx
          OCall xsi.ClearGroup, ebx
          .break .if eax == FALSE
        .endw
        mov ebx, dIndex
        .repeat
          inc ebx
          OCall xsi.ClearGroup, ebx
        .until eax == FALSE
      .endif
      .if dFlag & (TBSTATE_HIDDEN or TBSTATE_WRAP)
        OCall xsi.Changed
      .else
        OCall xsi.Invalidate
      .endif
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SetHot
; Purpose:    Change the hot button.
; Arguments:  Arg1: Index of the button or -1.
;             Arg2: HICF_xxx.
; Return:     Nothing.

Method NeoToolbar.SetHot, uses xbx xdi xsi, dIndex:DWORD, dReason:DWORD
  local Info:NMTBHOTITEM

  SetObject xsi
  mov ebx, dIndex
  mov edi, [xsi].dHotButton
  .if ebx != edi
    invoke MemZero, addr Info, sizeof(NMTBHOTITEM)
    m2m Info.dwFlags, dReason, eax
    OCall xsi.GetButton, edi
    .if xax != NULL
      m2m Info.idOld, [xax].NEO_TOOL_BUTTON.dCommand, ecx
    .else
      or Info.dwFlags, HICF_ENTERING
    .endif
    OCall xsi.GetButton, ebx
    .if xax != NULL
      m2m Info.idNew, [xax].NEO_TOOL_BUTTON.dCommand, ecx
    .else
      or Info.dwFlags, HICF_LEAVING
    .endif
    OCall xsi.SendNotify, addr Info, TBN_HOTITEMCHANGE
    .if eax == 0
      mov [xsi].dHotButton, ebx
      OCall xsi.Invalidate
      .if [xsi].dCtlState & NEOS_FOCUSED
        .if ebx == NEO_TOOL_MORE
          mov ebx, [xsi].Buttons.dCount
        .endif
        inc ebx
        DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, TRUE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.ShowsText
; Purpose:    Find out if the text of a button is visible.
; Arguments:  Arg1: -> NEO_TOOL_BUTTON.
; Return:     eax = TRUE if it is visible.

Method NeoToolbar.ShowsText,, pButton:PNEO_TOOL_BUTTON
  SetObject xcx
  mov xdx, pButton
  lea xax, [xcx].More
  .if xax == xdx                                        ;It shows three dots
    xor eax, eax
    ExitMethod
  .endif
  xor eax, eax
  .if [xdx].NEO_TOOL_BUTTON.pText != NULL && [xcx].dTextRows != 0
    inc eax
    .if ([xcx].dStyle & TBSTYLE_LIST) && ([xcx].dToolStyle & TBSTYLE_EX_MIXEDBUTTONS)
      .ifBitClr [xdx].NEO_TOOL_BUTTON.dStyle, BTNS_SHOWTEXT
        xor eax, eax
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.SyncHot
; Purpose:    The mouse has moved: its button is the hot one.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.SyncHot, uses xsi
  SetObject xsi
  .if [xsi].dPressedPart == NEO_PART_NONE
    mov eax, [xsi].dHotPart
    and eax, 0FFFFh
    .if eax != 0 || !([xsi].dCtlState & NEOS_FOCUSED)
      dec eax
      OCall xsi.SetHot, eax, HICF_MOUSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Update
; Purpose:    Arrange the buttons now if it is necessary.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Update, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  mov xax, [xsi].pTheme
  mov eax, [xax].$Obj(NeoTheme).dState
  and eax, NTS_TOUCH
  .if eax != [xsi].dTouch                               ;The theme only repaints
    mov [xsi].dTouch, eax
    mov [xsi].dDirty, TRUE
  .endif
  .if [xsi].dDirty != FALSE
    m2z [xsi].dDirty
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.PlaceButtons, Rct.right
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    mov ecx, Rct.bottom
    sub ecx, [xsi].Extent.y
    .if (eax & CCS_NORESIZE) && [xsi].dRows == 1 && SDWORD ptr ecx > 1
      ;The parent, e.g. a pager, gives it more height than necessary: the row goes to the middle
      sar ecx, 1
      mov edi, ecx
      xor ebx, ebx
      .while ebx < [xsi].Buttons.dCount
        OCall xsi.GetButton, ebx
        .ifBitClr [xax].NEO_TOOL_BUTTON.dState, TBSTATE_HIDDEN
          add [xax].NEO_TOOL_BUTTON.Bounds.top, edi
          add [xax].NEO_TOOL_BUTTON.Bounds.bottom, edi
        .endif
        inc ebx
      .endw
      invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .endif
    mov ebx, eax
    OCall xsi.PlaceMore, addr Rct
    .if (ebx & TBSTYLE_TOOLTIPS) || [xsi].dTipReady != FALSE
      OCall xsi.GetTip
      .while [xsi].Tip.Tools.dCount != 0
        OCall [xsi].Tip::NeoTooltip.RemoveTool, 0
      .endw
      .ifBitSet ebx, TBSTYLE_TOOLTIPS
        .if [xsi].dMoreFirst != -1
          OCall [xsi].Tip::NeoTooltip.AddRectTip, [xsi].hWnd, addr [xsi].More.Bounds, \
                                                  [xsi].More.dCommand, LPSTR_TEXTCALLBACK
        .endif
        xor ebx, ebx
        .while ebx < [xsi].Buttons.dCount
          .break .if ebx >= [xsi].dMoreFirst            ;The others are in the menu of More
          mov xdi, $OCall(xsi.GetButton, ebx)
          mov eax, [xdi].NEO_TOOL_BUTTON.Bounds.right
          .if !([xdi].NEO_TOOL_BUTTON.dStyle & BTNS_SEP) && eax != [xdi].NEO_TOOL_BUTTON.Bounds.left
            OCall [xsi].Tip::NeoTooltip.AddRectTip, [xsi].hWnd, \
                                                    addr [xdi].NEO_TOOL_BUTTON.Bounds, \
                                                    [xdi].NEO_TOOL_BUTTON.dCommand, \
                                                    LPSTR_TEXTCALLBACK
          .endif
          inc ebx
        .endw
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolbar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoToolbarClass, $MethodAddr(NeoToolbar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolbar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoToolbar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoToolbarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
