; ==================================================================================================
; Title:      NeoDock.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDock objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDockClass, "OAC_NeoDock"
else
  externdef szNeoDockClass:CHR                          ;Defined in the object library
endif

DEF_NEODOCK           textequ <DEF_NEOCONTROL>

;Styles
NDKS_FIXED            equ   BIT00                       ;The user can't move windows, only the splitters
NDKS_NOFLOAT          equ   BIT01                       ;No floating windows
NDKS_NOHIDE           equ   BIT02                       ;No automatic hiding

NEO_DOCK_PLACE struct
  pText       PSTRING   ?                               ;Text of the tab, only used by NDKM_ADD
  hTarget     HWND      ?                               ;A window in the pane, 0 = the whole dock
  dWhere      DWORD     ?                               ;NDKW_xxx, see NeoDockMark
  dShare      DWORD     ?                               ;[%] of the space for the new pane, 0 = default
                                                        ;NDKW_TAB: not 0 = before the tab of hTarget
  dState      DWORD     ?                               ;NDTI_xxx of NeoDocTab, only used by NDKM_ADD
NEO_DOCK_PLACE ends
PNEO_DOCK_PLACE typedef ptr NEO_DOCK_PLACE

;Messages. hWindow is a window that was added
NDKM_ADD              equ   WM_USER + 1                 ;wParam = hWindow, lParam -> NEO_DOCK_PLACE
NDKM_REMOVE           equ   WM_USER + 2                 ;wParam = hWindow. It gets hidden, not destroyed
NDKM_MOVE             equ   WM_USER + 3                 ;wParam = hWindow, lParam -> NEO_DOCK_PLACE
NDKM_SHOW             equ   WM_USER + 4                 ;wParam = hWindow, select its tab
NDKM_SETTEXT          equ   WM_USER + 5                 ;wParam = hWindow, lParam -> text
NDKM_SETSTATE         equ   WM_USER + 6                 ;wParam = hWindow, lParam = NDTI_xxx
NDKM_ISVISIBLE        equ   WM_USER + 7                 ;wParam = hWindow, TRUE if its tab is selected
NDKM_SAVE             equ   WM_USER + 8                 ;wParam = characters in the buffer, lParam -> buffer
NDKM_LOAD             equ   WM_USER + 9                 ;lParam -> text of NDKM_SAVE
NDKM_COUNT            equ   WM_USER + 10                ;Number of panes
NDKM_AUTOHIDE         equ   WM_USER + 11                ;wParam = hWindow, lParam = TRUE: hide its pane at a side

;Notifications, lParam -> NEO_DOCK_NOTIFY
NDKN_FIRST            equ   -2770
NDKN_CLOSE            equ   NDKN_FIRST - 0              ;The user closes a window. TRUE = keep it
NDKN_SELECT           equ   NDKN_FIRST - 1              ;The user has selected a window
NDKN_DROP             equ   NDKN_FIRST - 2              ;Can it go to hTarget, dWhere? TRUE = no
NDKN_CHANGED          equ   NDKN_FIRST - 3              ;The user has changed the layout

NEO_DOCK_NOTIFY struct
  hdr         NMHDR     <>
  hWindow     HWND      ?
  hTarget     HWND      ?
  dWhere      DWORD     ?
NEO_DOCK_NOTIFY ends
PNEO_DOCK_NOTIFY typedef ptr NEO_DOCK_NOTIFY

;Kinds of panes
NPK_TABS              equ   0                           ;Row of tabs with the selected window below it
NPK_HORZ              equ   1                           ;Two panes side by side
NPK_VERT              equ   2                           ;Two panes, one above the other

NEO_PANE struct
  pParent     POINTER   ?                               ;NULL = all
  pFirst      POINTER   ?                               ;Left or upper pane
  pSecond     POINTER   ?
  hTabs       HWND      ?                               ;NeoDocTab of NPK_TABS, xData = window HANDLE
  dKind       DWORD     ?                               ;NPK_xxx
  dShare      DWORD     ?                               ;Size of the first pane, 0 to NDK_WHOLE
  dOld        DWORD     ?                               ;Used while a layout is loaded
  hFrame      HWND      ?                               ;NeoDockFrame of a pane outside of the arrangement
  dSide       DWORD     ?                               ;NDKW_xxx where it is hidden, 0 = floating window
  sdExtent    SDWORD    ?                               ;Width or height of a hidden pane at 96 DPI
  hBack       HWND      ?                               ;Where it was: beside this window, 0 = whole dock
  dBack       DWORD     ?                               ;NDKW_xxx
  dBackShare  DWORD     ?                               ;[%]
  Rct         RECT      <>
NEO_PANE ends
PNEO_PANE typedef ptr NEO_PANE

NDK_WHOLE             equ   10000


; --------------------------------------------------------------------------------------------------
; Object:     NeoDock
; Purpose:    Implement an area that is divided into panes with tabs, like the main window of a
;             development
;             environment. The user moves the windows by dragging their tabs and sizes the panes.
; Notes:      - Any window can be added with NDKM_ADD. It becomes a child of the dock. The first
;             one fills
;               everything, the next ones say where they go: as a tab beside another window, or
;             into a new pane
;               beside it. With hTarget = 0 the new pane is at the side of the whole dock.
;             - Dragging a tab out of its row shows a cross with 5 markers in the pane under the
;             mouse and the area
;               that the window would get. The row of tabs of another pane and the sides of the
;             dock are targets
;               too. Esc or any other place cancels it.
;             - Shift+F10 or a right click on the tabs shows a menu that does the same with the
;             keyboard,
;               including the size: arrow keys, Enter to finish.
;             - A double click on a splitter gives both sides the same size.
;             - NDKM_SAVE writes the layout as a short text, e.g. for an ini file. The windows are
;             stored
;               with their control IDs. NDKM_LOAD arranges the windows that were added before.
;             Unknown IDs are
;               ignored, windows that are not in the text become tabs of the first pane.
;             - A tab that is dropped anywhere else, also outside of the program, becomes a
;             floating window. Its
;               caption moves it, over the dock the markers appear again. A double click on the
;             caption or
;               "Dock again" in its system menu (Alt+Space) puts it back. Several tabs can be in
;             one floating
;               window. Its close button closes the windows that have a close button, others are
;             docked.
;             - "Hide automatically" in the menu of a tab reduces its pane to labels in a bar at
;             the side of
;               the dock. A click on a label opens the pane above the others, until something else
;             gets the
;               focus. Its inner edge changes the size.
;             - The message loop of the program calls IsDialogMessage normally for its main window.
;             For the
;               Tab key in floating windows use the root window of the message (GetAncestor,
;             GA_ROOT).
;             - The windows get the style WS_CLIPSIBLINGS. In a floating window their parent is the
;             frame.
;             - The dock sends WM_COMMAND, WM_NOTIFY and WM_CTLCOLORxxx of its windows to its
;             parent.
;             - The idea and the rules for dropping come from MultiPaneCtrl by Aleh Baradzenka
;             (public domain).
;             - The program needs NeoTab, NeoDocTab, NeoDockMark, NeoDockFrame and NeoDockBar.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoDock", WS_CLIPCHILDREN, x, y, w, h

Object NeoDock, NeoDockID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  RedefineMethod    InitRes,        HWND
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddWindow,      HWND, PNEO_DOCK_PLACE
  VirtualMethod     AutoHide,       HWND, DWORD
  VirtualMethod     LoadLayout,     PSTRING
  VirtualMethod     MoveWindow,     HWND, PNEO_DOCK_PLACE
  VirtualMethod     RemoveWindow,   HWND
  VirtualMethod     SaveLayout,     PSTRING, DWORD
  VirtualMethod     ShowMenu,       HWND, SDWORD, SDWORD
  VirtualMethod     ShowWindow,     HWND

  RedefineMethod    OnContextMenu,  WPARAM, LPARAM
  VirtualEvent      OnDockAdd,      NDKM_ADD
  VirtualEvent      OnBarMenu,      NDBM_MENU
  VirtualEvent      OnBarOpen,      NDBM_OPEN
  VirtualEvent      OnDockAutoHide, NDKM_AUTOHIDE
  VirtualEvent      OnDockCount,    NDKM_COUNT
  VirtualEvent      OnDockIsVisible, NDKM_ISVISIBLE
  VirtualEvent      OnDockLoad,     NDKM_LOAD
  VirtualEvent      OnDockMove,     NDKM_MOVE
  VirtualEvent      OnDockRemove,   NDKM_REMOVE
  VirtualEvent      OnDockSave,     NDKM_SAVE
  VirtualEvent      OnDockSetState, NDKM_SETSTATE
  VirtualEvent      OnDockSetText,  NDKM_SETTEXT
  VirtualEvent      OnDockShow,     NDKM_SHOW
  VirtualEvent      OnFrameClose,   NDFM_CLOSE
  VirtualEvent      OnFrameDock,    NDFM_DOCK
  VirtualEvent      OnFrameGone,    NDFM_GONE
  VirtualEvent      OnFrameLayout,  NDFM_LAYOUT
  VirtualEvent      OnFrameMove,    NDFM_MOVE
  VirtualEvent      OnFrameSize,    NDFM_SIZE
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnParentNotify, WM_PARENTNOTIFY
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnTimer,        WM_TIMER
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM

  Private
  StaticMethod      DeletePane,     PNEO_PANE
  StaticMethod      DockPane,       PNEO_PANE
  StaticMethod      DragTab,        PNEO_PANE, PNEO_DTAB_NOTIFY
  StaticMethod      FindChild,      HWND, ptr DWORD
  StaticMethod      FindFrame,      HWND
  StaticMethod      FindID,         DWORD, ptr DWORD
  StaticMethod      FindSplit,      PNEO_PANE, DWORD
  StaticMethod      FindTarget,     SDWORD, SDWORD
  StaticMethod      GetContainer,   PNEO_PANE
  StaticMethod      GetFirstTabs
  StaticMethod      GetFloatRect,   PNEO_PANE, PRECT
  StaticMethod      GetGap
  StaticMethod      GetGapRect,     PNEO_PANE, PRECT
  StaticMethod      GetRowHeight,   PNEO_PANE
  StaticMethod      GetSelected,    PNEO_PANE
  StaticMethod      GetSide,        PNEO_PANE
  StaticMethod      GetTabText,     PNEO_PANE, DWORD, PSTRING, DWORD
  StaticMethod      GetTargetRect,  PRECT
  StaticMethod      GetWindowAt,    PNEO_PANE, DWORD
  StaticMethod      HideMarks
  StaticMethod      Loosen,         PNEO_PANE, DWORD, DWORD, PRECT
  StaticMethod      MakeFrame,      PNEO_PANE, DWORD, PRECT
  StaticMethod      MakeRoom,       PNEO_PANE, DWORD, DWORD
  StaticMethod      MoveAll,        PNEO_PANE, PNEO_PANE
  StaticMethod      MoveSplit,      PNEO_PANE, SDWORD
  StaticMethod      MoveTab,        PNEO_PANE, DWORD, PNEO_PANE
  StaticMethod      NewMark,        DWORD, DWORD
  StaticMethod      NewPane,        DWORD
  StaticMethod      OpenPane,       PNEO_PANE, DWORD
  StaticMethod      PaneOfTabs,     HWND
  StaticMethod      PlaceCross
  StaticMethod      PlaceOpen
  StaticMethod      PlacePane,      PNEO_PANE, PRECT
  StaticMethod      ReadLoose,      POINTER
  StaticMethod      ReadPane,       POINTER, DWORD
  StaticMethod      SavePane,       PNEO_PANE, POINTER
  StaticMethod      Select,         PNEO_PANE, DWORD
  StaticMethod      SendDockNotify, DWORD, HWND, HWND, DWORD
  StaticMethod      ShowMarks,      PNEO_PANE, DWORD
  StaticMethod      Update
  StaticMethod      UpdateBars
  StaticMethod      UpdateMarks,    SDWORD, SDWORD
  PrivateEnd

  Embed             Panes,          DataCollection      ;NEO_PANE, in any order
  DefineVariable    pRoot,          PNEO_PANE,  NULL
  DefineVariable    dClosing,       DWORD,      FALSE
  DefineVariable    dLocked,        DWORD,      0       ;Layout does nothing
  DefineVariable    sdGrab,         SDWORD,     0       ;Mouse - splitter
  DefineVariable    dStartShare,    DWORD,      0       ;Share before the splitter was moved
  DefineVariable    pSizePane,      PNEO_PANE,  NULL    ;Pane that is sized with the keyboard

  DefineVariable    hBars,          HWND,       5 dup(0) ;NeoDockBar of a side, NDKW_LEFT to NDKW_BOTTOM
  DefineVariable    DockRect,       RECT,       {}      ;Area between the bars
  DefineVariable    pOpen,          PNEO_PANE,  NULL    ;Hidden pane that is open now
  DefineVariable    dHadFocus,      DWORD,      FALSE   ;It had the focus
  DefineVariable    dIdle,          DWORD,      0       ;Ticks without focus and mouse
  DefineVariable    dGone,          DWORD,      FALSE   ;The window that is removed is destroyed
  DefineVariable    dWhole,         DWORD,      FALSE   ;A floating window is moved, not a tab
  DefineVariable    MousePnt,       POINT,      {}      ;Last position while dragging, on the screen

  DefineVariable    pMarkArea,      POINTER,    NULL    ;NeoDockMark objects, only while dragging
  DefineVariable    pMarkCross,     POINTER,    NULL
  DefineVariable    pMarkLabel,     POINTER,    NULL
  DefineVariable    pSource,        PNEO_PANE,  NULL    ;Pane of the dragged tab
  DefineVariable    pHover,         PNEO_PANE,  NULL    ;Pane under the mouse
  DefineVariable    pTarget,        PNEO_PANE,  NULL    ;NULL = whole dock
  DefineVariable    dTarget,        DWORD,      -1      ;NDKW_xxx or -1 = no target
  DefineVariable    dAsked,         DWORD,      -1      ;Last target the parent was asked for
  DefineVariable    pAsked,         PNEO_PANE,  NULL
  DefineVariable    dRefused,       DWORD,      FALSE

  RedefineVariable  pClassName,     offset szNeoDockClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NDK_GAP               equ   7                           ;Splitter at 96 DPI
NDK_GAP_TOUCH         equ   14
NDK_SMALL             equ   48                          ;Smallest size of a pane
NDK_STEP              equ   16                          ;Arrow keys
NDK_EDGE              equ   14                          ;Target at the side of the dock
NDK_SIDE_SHARE        equ   25                          ;[%] Default for the whole dock
NDK_LEVELS            equ   32                          ;Limit for a loaded layout
NDK_ALPHA             equ   96                          ;Visibility of the target area

;Commands of the menu
NDKC_CLOSE            equ   1
NDKC_MOVE             equ   10                          ;+ NDKW_xxx
NDKC_NEXT             equ   20
NDKC_SIZE             equ   21
NDKC_FLOAT            equ   22
NDKC_DOCK             equ   23
NDKC_HIDE             equ   24

NDK_TIMER             equ   1
NDK_TICK              equ   150                         ;[ms] Looks if an open pane has lost the focus
NDK_IDLE              equ   20                          ;Ticks until a pane closes that never had it
NDK_FLOAT_WIDTH       equ   420                         ;Largest first size of a floating window
NDK_FLOAT_HEIGHT      equ   340
NDK_FLOAT_SMALL       equ   180
NDK_REST              equ   40                          ;An open pane leaves so much of the dock

NEO_DOCK_OUT struct                                     ;Output of SavePane
  pPos        PSTRING   ?
  dRoom       DWORD     ?                               ;Characters without the zero
  dCount      DWORD     ?                               ;Needed characters
NEO_DOCK_OUT ends

.const
NeoDockSides          CHR   " ", "L", "T", "R", "B"            ;NDKW_xxx in a saved layout

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NeoDockWrite
; Purpose:    Append a text to a NEO_DOCK_OUT.
; Arguments:  Arg1: -> NEO_DOCK_OUT.
;             Arg2: -> Text.
; Return:     Nothing.

NeoDockWrite proc private uses xbx xdi pOut:POINTER, pString:PSTRING
  mov xbx, pOut
  mov xdi, pString
  .while CHR ptr [xdi] != 0
    mov eax, [xbx].NEO_DOCK_OUT.dCount
    .if eax < [xbx].NEO_DOCK_OUT.dRoom
      mov xcx, [xbx].NEO_DOCK_OUT.pPos
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        mov ax, [xdi]
        mov [xcx], ax
      else
        mov al, [xdi]
        mov [xcx], al
      endif
      add xcx, sizeof(CHR)
      mov CHR ptr [xcx], 0
      mov [xbx].NEO_DOCK_OUT.pPos, xcx
    .endif
    inc [xbx].NEO_DOCK_OUT.dCount
    add xdi, sizeof(CHR)
  .endw
  ret
NeoDockWrite endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.AddWindow
; Purpose:    Add a window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> NEO_DOCK_PLACE.
; Return:     eax = TRUE if succeeded.

Method NeoDock.AddWindow, uses xbx xdi xsi, hWindow:HWND, pPlace:PNEO_DOCK_PLACE
  local Rct:RECT, hParent:HWND, pPane:PNEO_PANE, Item:TCITEM, dIndex:DWORD, dSide:DWORD

  SetObject xsi
  mov xbx, pPlace
  assume xbx:PNEO_DOCK_PLACE
  OCall xsi.FindChild, hWindow, addr dIndex
  .if xax != NULL || hWindow == 0
    xor eax, eax                                        ;It is here already
    ExitMethod
  .endif
  m2z pPane
  .if [xbx].hTarget != 0
    mov pPane, $OCall(xsi.FindChild, [xbx].hTarget, addr dIndex)
  .endif
  m2m dSide, [xbx].dWhere, eax
  .if eax == NDKW_FLOAT
    mov xdi, $OCall(xsi.NewPane, NPK_TABS)
    .if xax != NULL
      OCall xsi.GetFloatRect, NULL, addr Rct
      OCall xsi.MakeFrame, xdi, 0, addr Rct
    .endif
    mov xax, xdi
  .else
    OCall xsi.MakeRoom, pPane, dSide, [xbx].dShare
  .endif
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax
  mov hParent, $OCall(xsi.GetContainer, xdi)
  invoke GetParent, hWindow
  .if xax != hParent
    invoke ShowWindow, hWindow, SW_HIDE
    invoke SetParent, hWindow, hParent
  .endif
  invoke GetWindowLongPtr, hWindow, GWL_STYLE
  or eax, WS_CLIPSIBLINGS                               ;An open hidden pane is above it
  invoke SetWindowLongPtr, hWindow, GWL_STYLE, xax
  mov Item.mask_, TCIF_TEXT or TCIF_PARAM
  m2m Item.pszText, [xbx].pText, xax
  m2m Item.lParam, hWindow, xax
  .if pPane == NULL || dSide != NDKW_TAB || [xbx].dShare == 0
    mov dIndex, 7FFFFFFFh                               ;The last one
  .endif
  mov dIndex, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_INSERTITEM, dIndex, addr Item))
  .if [xbx].dState != 0
    mov ebx, [xbx].dState
    assume xbx:NOTHING
    invoke SendMessage, [xdi].NEO_PANE.hTabs, NDTM_SETSTATE, dIndex, xbx
  .endif
  assume xbx:NOTHING
  OCall xsi.Select, xdi, dIndex
  OCall xsi.Update
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.AutoHide
; Purpose:    Hide the pane of a window at the side of the dock, or put it back.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: TRUE = hide it.
; Return:     eax = TRUE if succeeded.


Method NeoDock.AutoHide, uses xbx xsi, hWindow:HWND, dHide:DWORD
  local dIndex:DWORD, dSide:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.FindChild, hWindow, addr dIndex)
  .if xbx == NULL
    xor eax, eax
    ExitMethod
  .endif
  .if dHide == FALSE
    .if [xbx].NEO_PANE.dSide != 0
      OCall xsi.DockPane, xbx
    .endif
  .elseif [xbx].NEO_PANE.dSide == 0
    mov dSide, $32($OCall(xsi.GetSide, xbx))
    OCall xsi.Loosen, xbx, -1, dSide, NULL
    OCall xsi.Update
  .endif
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.DeletePane
; Purpose:    Delete a pane with tabs. The other one of the same splitter takes its place.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     Nothing.

Method NeoDock.DeletePane, uses xbx xdi xsi, pPane:PNEO_PANE
  local hFrame:HWND

  SetObject xsi
  mov xbx, pPane
  assume xbx:PNEO_PANE
  .if xbx == [xsi].pSizePane
    m2z [xsi].pSizePane
  .endif
  .if xbx == [xsi].pOpen
    OCall xsi.OpenPane, NULL, FALSE
  .endif
  mov xdi, [xbx].pParent
  .if xdi == NULL
    .if xbx == [xsi].pRoot
      m2z [xsi].pRoot
    .endif
  .else
    mov xcx, [xdi].NEO_PANE.pFirst
    .if xcx == xbx
      mov xcx, [xdi].NEO_PANE.pSecond
    .endif
    mov xdx, [xdi].NEO_PANE.pParent
    mov [xcx].NEO_PANE.pParent, xdx
    .if xdx == NULL
      mov [xsi].pRoot, xcx
    .elseif xdi == [xdx].NEO_PANE.pFirst
      mov [xdx].NEO_PANE.pFirst, xcx
    .else
      mov [xdx].NEO_PANE.pSecond, xcx
    .endif
    OCall [xsi].Panes::DataCollection.Dispose, xdi
  .endif
  .if [xbx].hTabs != 0
    invoke DestroyWindow, [xbx].hTabs
  .endif
  m2m hFrame, [xbx].hFrame, xax
  assume xbx:NOTHING
  OCall [xsi].Panes::DataCollection.Dispose, xbx
  .if hFrame != 0
    invoke DestroyWindow, hFrame                        ;OnFrameGone finds nothing any more
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.DockPane
; Purpose:    Put the windows of a floating or hidden pane back to where they were.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     Nothing. The object can be destroyed.


Method NeoDock.DockPane, uses xbx xdi xsi, pPane:PNEO_PANE
  local pGoal:PNEO_PANE, dIndex:DWORD, dWhere:DWORD, dPercent:DWORD, hWindow:HWND

  SetObject xsi
  mov xbx, pPane
  .if [xbx].NEO_PANE.hFrame == 0
    ExitMethod
  .endif
  mov hWindow, $OCall(xsi.GetSelected, xbx)
  .if xbx == [xsi].pOpen
    OCall xsi.OpenPane, NULL, FALSE
  .endif
  m2z pGoal
  m2m dWhere, [xbx].NEO_PANE.dBack, eax
  m2m dPercent, [xbx].NEO_PANE.dBackShare, eax
  .if [xbx].NEO_PANE.hBack != 0
    OCall xsi.FindChild, [xbx].NEO_PANE.hBack, addr dIndex
    .if xax != NULL && xax != xbx && [xax].NEO_PANE.hFrame == 0
      mov pGoal, xax
    .endif
  .endif
  .if pGoal == NULL && ([xbx].NEO_PANE.hBack != 0 || dWhere == NDKW_TAB)
    ;Its neighbour is not there any more
    mov eax, [xbx].NEO_PANE.dSide
    .if eax == 0
      mov eax, NDKW_RIGHT
    .endif
    mov dWhere, eax
    m2z dPercent
  .endif
  inc [xsi].dLocked
  mov xdi, $OCall(xsi.MakeRoom, pGoal, dWhere, dPercent)
  .if xdi != NULL
    OCall xsi.MoveAll, xbx, xdi
  .endif
  dec [xsi].dLocked
  OCall xsi.Update
  invoke SetFocus, hWindow
  OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, dWhere ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.Done, uses xsi
  SetObject xsi
  OCall xsi.HideMarks
  OCall [xsi].Panes::DataCollection.Done
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.DragTab
; Purpose:    A tab is dragged outside of its row.
; Arguments:  Arg1: -> NEO_PANE of the tab.
;             Arg2: -> NEO_DTAB_NOTIFY.
; Return:     Nothing.

Method NeoDock.DragTab, uses xbx xdi xsi, pPane:PNEO_PANE, pNotify:PNEO_DTAB_NOTIFY
  local hWindow:HWND, Pnt:POINT, dSide:DWORD, pGoal:PNEO_PANE, dIndex:DWORD, Rct:RECT

  SetObject xsi
  mov xbx, pNotify
  .ifBitSet [xsi].dStyle, NDKS_FIXED
    ExitMethod
  .endif
  m2m dIndex, [xbx].NEO_DTAB_NOTIFY.dIndex, eax
  m2m Pnt.x, [xbx].NEO_DTAB_NOTIFY.Pnt.x, eax
  m2m Pnt.y, [xbx].NEO_DTAB_NOTIFY.Pnt.y, eax

  .if [xbx].NEO_DTAB_NOTIFY.dAction == NDTD_LEAVE
    OCall xsi.HideMarks
    ExitMethod
  .endif

  m2m [xsi].pSource, pPane, xax
  mov hWindow, $OCall(xsi.GetWindowAt, pPane, dIndex)
  OCall xsi.ShowMarks, pPane, dIndex
  .if eax == FALSE
    ExitMethod
  .endif

  OCall xsi.FindTarget, Pnt.x, Pnt.y
  .if [xbx].NEO_DTAB_NOTIFY.dAction == NDTD_MOVE
    OCall xsi.UpdateMarks, Pnt.x, Pnt.y
  .else
    m2m dSide, [xsi].dTarget, eax
    m2m pGoal, [xsi].pTarget, xax
    .if dSide == NDKW_FLOAT
      OCall xsi.GetTargetRect, addr Rct
    .endif
    OCall xsi.HideMarks
    .if dSide == NDKW_FLOAT
      OCall xsi.Loosen, pPane, dIndex, 0, addr Rct
      OCall xsi.Update
      invoke SetFocus, hWindow
      OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, dSide ;Last call, it can destroy the object
    .elseif dSide != -1
      ;The new pane is made first, so the target exists in any case
      inc [xsi].dLocked
      .if pGoal != NULL && dSide == NDKW_TAB
        mov xdi, pGoal
      .else
        mov xdi, $OCall(xsi.MakeRoom, pGoal, dSide, 0)
      .endif
      .if xdi != NULL
        OCall xsi.MoveTab, pPane, dIndex, xdi
      .endif
      dec [xsi].dLocked
      OCall xsi.Update
      invoke SetFocus, hWindow
      OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, dSide ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.FindChild
; Purpose:    Find the pane of a window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> Variable for the index of its tab.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.FindChild, uses xbx xdi xsi, hWindow:HWND, pIndex:ptr DWORD
  local dPane:DWORD, dCount:DWORD

  SetObject xsi
  m2z dPane
  .while TRUE
    mov eax, dPane
    .break .if eax >= [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, eax)
    .if [xdi].NEO_PANE.hTabs != 0
      mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
      xor ebx, ebx
      .while ebx < dCount
        OCall xsi.GetWindowAt, xdi, ebx
        .if xax == hWindow
          mov xcx, pIndex
          mov [xcx], ebx
          mov xax, xdi
          ExitMethod
        .endif
        inc ebx
      .endw
    .endif
    inc dPane
  .endw
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.FindFrame
; Purpose:    Find the pane of a frame.
; Arguments:  Arg1: Window HANDLE of the frame.
; Return:     xax -> NEO_PANE or NULL.


Method NeoDock.FindFrame, uses xbx xdi xsi, hFrame:HWND
  SetObject xsi
  mov xdi, hFrame
  .if xdi != 0
    xor ebx, ebx
    .while ebx < [xsi].Panes.dCount
      OCall [xsi].Panes::DataCollection.ItemAt, ebx
      .if xdi == [xax].NEO_PANE.hFrame
        ExitMethod
      .endif
      inc ebx
    .endw
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.FindID
; Purpose:    Find a window with its control ID, among the panes that were there before a layout is
;             loaded.
; Arguments:  Arg1: Control ID.
;             Arg2: -> Variable for the index of its tab.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.FindID, uses xbx xdi xsi, dID:DWORD, pIndex:ptr DWORD
  local dPane:DWORD, dCount:DWORD

  SetObject xsi
  m2z dPane
  .while TRUE
    mov eax, dPane
    .break .if eax >= [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, eax)
    .if [xdi].NEO_PANE.hTabs != 0 && [xdi].NEO_PANE.dOld != FALSE
      mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
      xor ebx, ebx
      .while ebx < dCount
        OCall xsi.GetWindowAt, xdi, ebx
        invoke GetDlgCtrlID, xax
        .if eax == dID
          mov xcx, pIndex
          mov [xcx], ebx
          mov xax, xdi
          ExitMethod
        .endif
        inc ebx
      .endw
    .endif
    inc dPane
  .endw
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.FindSplit
; Purpose:    Find the next splitter of a direction around a pane.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: NPK_HORZ or NPK_VERT.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.FindSplit,, pPane:PNEO_PANE, dKind:DWORD
  mov xax, pPane
  mov edx, dKind
  .while xax != NULL
    mov xax, [xax].NEO_PANE.pParent
    .break .if xax != NULL && [xax].NEO_PANE.dKind == edx
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.FindTarget
; Purpose:    Find out where the dragged tab would go: pHover, pTarget and dTarget.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position in screen coordinates.
; Return:     Nothing.

Method NeoDock.FindTarget, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, CRect:RECT, sdEdge:SDWORD, dCount:DWORD, hWindow:HWND, hGoal:HWND
  local Rct:RECT, dStay:DWORD

  SetObject xsi
  m2z [xsi].pHover
  m2z [xsi].pTarget
  mov [xsi].dTarget, -1
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov [xsi].MousePnt.y, eax
  m2m [xsi].MousePnt.x, sdX, eax
  m2z dStay                                             ;TRUE = no floating window here
  mov xcx, [xsi].pSource
  mov dCount, $32($invoke(SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))

  ;1. A floating window
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
    .if [xdi].NEO_PANE.hFrame != 0 && [xdi].NEO_PANE.dSide == 0 && \
        (xdi != [xsi].pSource || [xsi].dWhole == FALSE)
      invoke GetWindowRect, [xdi].NEO_PANE.hFrame, addr Rct
      DCall NULL::NeoDockMark.IsInside, addr Rct, sdX, sdY
      .if eax != FALSE
        mov [xsi].pHover, xdi
        mov [xsi].pTarget, xdi
        .break
      .endif
    .endif
    inc ebx
  .endw
  mov ebx, NDKW_TAB
  .if [xsi].pHover == NULL
    mov ebx, -1
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    invoke GetClientRect, [xsi].hWnd, addr CRect
    DCall NULL::NeoDockMark.IsInside, addr CRect, Pnt.x, Pnt.y
    .if eax != FALSE
      .if [xsi].pRoot == NULL
        mov ebx, NDKW_TAB                                 ;The dock is empty
      .else
      xor ebx, ebx
      .while ebx < [xsi].Panes.dCount
        mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
        .if [xdi].NEO_PANE.dKind == NPK_TABS && [xdi].NEO_PANE.hFrame == 0
          DCall NULL::NeoDockMark.IsInside, addr [xdi].NEO_PANE.Rct, Pnt.x, Pnt.y
          .if eax != FALSE
            mov [xsi].pHover, xdi
            .break
          .endif
        .endif
        inc ebx
      .endw

      ;2. A marker
      mov ebx, -1
      .if [xsi].pHover != NULL
        OCall xsi.PlaceCross
        mov xcx, [xsi].pMarkCross
        OCall xcx::NeoDockMark.HitTest5, sdX, sdY
        mov ebx, eax
        m2m [xsi].pTarget, [xsi].pHover, xax
      .endif

      ;3. The side of the dock
      .if ebx == -1
        mov sdEdge, $32($OCall(xsi.Scale, NDK_EDGE))
        mov ecx, sdEdge
        mov eax, CRect.right
        sub eax, ecx
        mov edx, CRect.bottom
        sub edx, ecx
        .if SDWORD ptr ecx > Pnt.x
          mov ebx, NDKW_LEFT
        .elseif SDWORD ptr eax <= Pnt.x
          mov ebx, NDKW_RIGHT
        .elseif SDWORD ptr edx <= Pnt.y
          mov ebx, NDKW_BOTTOM
        .elseif SDWORD ptr Pnt.y < 4
          mov ebx, NDKW_TOP
        .endif
        .if ebx != -1
          m2z [xsi].pTarget
        .endif
      .endif

      ;4. The tabs of another pane
      .if ebx == -1 && [xsi].pHover != NULL
        mov xdi, [xsi].pHover
        OCall xsi.GetRowHeight, xdi
        add eax, [xdi].NEO_PANE.Rct.top
        .if SDWORD ptr eax > Pnt.y
          mov ebx, NDKW_TAB
          mov [xsi].pTarget, xdi
        .endif
      .endif
      .endif
    .endif
  .endif

  ;Would it change anything?
  .if ebx != -1
    mov xax, [xsi].pTarget
    .if xax == [xsi].pSource && (ebx == NDKW_TAB || dCount == 1)
      mov ebx, -1
      mov dStay, TRUE
    .elseif xax == NULL && dCount == 1
      mov xcx, [xsi].pSource
      .if xcx == [xsi].pRoot
        mov ebx, -1
      .endif
    .endif
  .endif

  .if ebx == -1 && dStay == FALSE && [xsi].dWhole == FALSE && !([xsi].dStyle & NDKS_NOFLOAT)
    mov ebx, NDKW_FLOAT
    m2z [xsi].pTarget
  .endif

  ;The parent can refuse it
  .if ebx != -1
    mov xax, [xsi].pTarget
    .if ebx != [xsi].dAsked || xax != [xsi].pAsked
      mov [xsi].dAsked, ebx
      mov [xsi].pAsked, xax
      m2z hGoal
      .if xax != NULL
        mov hGoal, $OCall(xsi.GetSelected, xax)
      .endif
      mov hWindow, $OCall(xsi.GetSelected, [xsi].pSource)
      OCall xsi.SendDockNotify, NDKN_DROP, hWindow, hGoal, ebx
      mov [xsi].dRefused, eax
    .endif
    .if [xsi].dRefused != FALSE
      mov ebx, -1
    .endif
  .endif
  mov [xsi].dTarget, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoDock.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_PaneControlTypeId
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetContainer
; Purpose:    Return the parent window of a pane.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     xax = Window HANDLE of its frame or of the dock.


Method NeoDock.GetContainer,, pPane:PNEO_PANE
  SetObject xcx
  mov xdx, pPane
  mov xax, [xdx].NEO_PANE.hFrame
  .if xax == 0
    mov xax, [xcx].hWnd
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetFirstTabs
; Purpose:    Return the first pane with tabs, from left to right and from top to bottom.
; Arguments:  None.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.GetFirstTabs
  SetObject xcx
  mov xax, [xcx].pRoot
  .while xax != NULL && [xax].NEO_PANE.dKind != NPK_TABS
    mov xax, [xax].NEO_PANE.pFirst
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetFloatRect
; Purpose:    Return size and position for a new floating window: the size of the pane, over the
;             dock.
; Arguments:  Arg1: -> NEO_PANE or NULL.
;             Arg2: -> RECT, screen coordinates.
; Return:     Nothing.


Method NeoDock.GetFloatRect, uses xbx xdi xsi, pPane:PNEO_PANE, pRect:PRECT
  local sdSmall:SDWORD, DRect:RECT

  SetObject xsi
  mov xbx, pRect
  mov xdi, pPane
  .if xdi != NULL && [xdi].NEO_PANE.hFrame != 0 && [xdi].NEO_PANE.dSide == 0
    invoke GetWindowRect, [xdi].NEO_PANE.hFrame, xbx
    ExitMethod
  .endif
  mov [xbx].RECT.right, $32($OCall(xsi.Scale, NDK_FLOAT_WIDTH))
  mov [xbx].RECT.bottom, $32($OCall(xsi.Scale, NDK_FLOAT_HEIGHT))
  mov sdSmall, $32($OCall(xsi.Scale, NDK_FLOAT_SMALL))
  .if xdi != NULL
    mov eax, [xdi].NEO_PANE.Rct.right
    sub eax, [xdi].NEO_PANE.Rct.left
    .if SDWORD ptr eax < sdSmall
      mov eax, sdSmall
    .endif
    .if SDWORD ptr eax < [xbx].RECT.right
      mov [xbx].RECT.right, eax
    .endif
    mov eax, [xdi].NEO_PANE.Rct.bottom
    sub eax, [xdi].NEO_PANE.Rct.top
    .if SDWORD ptr eax < sdSmall
      mov eax, sdSmall
    .endif
    .if SDWORD ptr eax < [xbx].RECT.bottom
      mov [xbx].RECT.bottom, eax
    .endif
  .endif
  invoke GetWindowRect, [xsi].hWnd, addr DRect
  mov eax, DRect.left
  add eax, DRect.right
  sub eax, [xbx].RECT.right
  sar eax, 1
  mov [xbx].RECT.left, eax
  add [xbx].RECT.right, eax
  mov eax, DRect.top
  add eax, DRect.bottom
  sub eax, [xbx].RECT.bottom
  sar eax, 1
  mov [xbx].RECT.top, eax
  add [xbx].RECT.bottom, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetGap
; Purpose:    Return the width of a splitter.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoDock.GetGap
  SetObject xcx
  mov eax, NDK_GAP
  mov xdx, [xcx].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NDK_GAP_TOUCH
  .endif
  OCall xcx.Scale, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetGapRect
; Purpose:    Return the area of a splitter.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoDock.GetGapRect, uses xbx xdi, pPane:PNEO_PANE, pRect:PRECT
  mov xbx, pPane
  mov xdi, pRect
  CloneRect RECT ptr [xdi], [xbx].NEO_PANE.Rct, xax
  mov xcx, [xbx].NEO_PANE.pFirst
  mov xdx, [xbx].NEO_PANE.pSecond
  .if [xbx].NEO_PANE.dKind == NPK_HORZ
    m2m [xdi].RECT.left, [xcx].NEO_PANE.Rct.right, eax
    m2m [xdi].RECT.right, [xdx].NEO_PANE.Rct.left, eax
  .else
    m2m [xdi].RECT.top, [xcx].NEO_PANE.Rct.bottom, eax
    m2m [xdi].RECT.bottom, [xdx].NEO_PANE.Rct.top, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetRowHeight
; Purpose:    Return the height of the tabs.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     eax = Pixels.

Method NeoDock.GetRowHeight, uses xbx xsi, pPane:PNEO_PANE
  local TabSize:POINT

  SetObject xsi
  m2z TabSize.y
  mov xax, pPane
  .if xax != NULL
    invoke GetWindowLongPtr, [xax].NEO_PANE.hTabs, GWLP_USERDATA
    .if xax != NULL
      mov xbx, xax
      OCall xbx::NeoControl.GetIdealSize, addr TabSize
    .endif
  .endif
  mov eax, TabSize.y
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetSelected
; Purpose:    Return the visible window of a pane.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     xax = Window HANDLE or zero.

Method NeoDock.GetSelected, uses xsi, pPane:PNEO_PANE
  local dIndex:DWORD

  SetObject xsi
  mov xcx, pPane
  mov dIndex, $32($invoke(SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0))
  .if eax == -1
    xor eax, eax
  .else
    OCall xsi.GetWindowAt, pPane, dIndex
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetSide
; Purpose:    Return the side where a pane is hidden.
; Arguments:  Arg1: -> NEO_PANE.
; Return:     eax = NDKW_LEFT to NDKW_BOTTOM.


Method NeoDock.GetSide, uses xbx xdi, pPane:PNEO_PANE
  SetObject xcx
  mov xdx, pPane
  assume xdx:PNEO_PANE
  mov eax, NDKW_LEFT
  .if [xdx].hFrame == 0
    ;A flat pane goes to the top or bottom, if it is there
    mov ebx, [xdx].Rct.right
    sub ebx, [xdx].Rct.left
    mov edi, [xdx].Rct.bottom
    sub edi, [xdx].Rct.top
    .if SDWORD ptr ebx > edi
      mov ebx, [xdx].Rct.bottom
      mov edi, [xdx].Rct.top
      .if ebx == [xcx].DockRect.bottom
        mov eax, NDKW_BOTTOM
        ExitMethod
      .elseif edi == [xcx].DockRect.top
        mov eax, NDKW_TOP
        ExitMethod
      .endif
    .endif
    mov ebx, [xdx].Rct.left
    mov edi, [xdx].Rct.right
    .if ebx != [xcx].DockRect.left
      mov eax, NDKW_RIGHT
      .if edi != [xcx].DockRect.right
        mov eax, NDKW_BOTTOM
      .endif
    .endif
  .endif
  assume xdx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetTabText
; Purpose:    Return the text of a tab.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Index of the tab.
;             Arg3: -> Buffer.
;             Arg4: Characters in the buffer.
; Return:     Nothing.


Method NeoDock.GetTabText,, pPane:PNEO_PANE, dIndex:DWORD, pBuffer:PSTRING, dChars:DWORD
  local Item:TCITEM

  mov Item.mask_, TCIF_TEXT
  mov xax, pBuffer
  mov CHR ptr [xax], 0
  mov Item.pszText, xax
  m2m Item.cchTextMax, dChars, eax
  mov xcx, pPane
  invoke SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETITEM, dIndex, addr Item
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetTargetRect
; Purpose:    Return the area that the dragged window would get.
; Arguments:  Arg1: -> RECT, screen coordinates.
; Return:     Nothing.

Method NeoDock.GetTargetRect, uses xbx xdi xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  mov xcx, [xsi].pTarget
  .if [xsi].dTarget == NDKW_FLOAT
    OCall xsi.GetFloatRect, [xsi].pSource, xbx
    ;The caption is below the mouse
    mov eax, [xsi].MousePnt.x
    sub eax, [xbx].RECT.left
    mov edi, eax
    OCall xsi.Scale, 40
    sub edi, eax
    mov ecx, [xsi].MousePnt.y
    sub ecx, [xbx].RECT.top
    shr eax, 2
    sub ecx, eax
    add [xbx].RECT.left, edi
    add [xbx].RECT.right, edi
    add [xbx].RECT.top, ecx
    add [xbx].RECT.bottom, ecx
    ExitMethod
  .elseif xcx == NULL
    CloneRect RECT ptr [xbx], [xsi].DockRect, xax
    mov ecx, 2                                          ;1/4
  .else
    CloneRect RECT ptr [xbx], [xcx].NEO_PANE.Rct, xax
    mov ecx, 1                                          ;1/2
  .endif
  .if [xsi].dTarget == NDKW_LEFT || [xsi].dTarget == NDKW_RIGHT
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    sar eax, cl
    .if [xsi].dTarget == NDKW_LEFT
      add eax, [xbx].RECT.left
      mov [xbx].RECT.right, eax
    .else
      neg eax
      add eax, [xbx].RECT.right
      mov [xbx].RECT.left, eax
    .endif
  .elseif [xsi].dTarget == NDKW_TOP || [xsi].dTarget == NDKW_BOTTOM
    mov eax, [xbx].RECT.bottom
    sub eax, [xbx].RECT.top
    sar eax, cl
    .if [xsi].dTarget == NDKW_TOP
      add eax, [xbx].RECT.top
      mov [xbx].RECT.bottom, eax
    .else
      neg eax
      add eax, [xbx].RECT.bottom
      mov [xbx].RECT.top, eax
    .endif
  .endif
  mov xdi, [xsi].hWnd
  .if [xsi].pTarget != NULL
    mov xdi, $OCall(xsi.GetContainer, [xsi].pTarget)
  .endif
  invoke MapWindowPoints, xdi, 0, xbx, 2
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.GetWindowAt
; Purpose:    Return the window of a tab.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Index of the tab.
; Return:     xax = Window HANDLE or zero.

Method NeoDock.GetWindowAt,, pPane:PNEO_PANE, dIndex:DWORD
  local Item:TCITEM

  mov Item.mask_, TCIF_PARAM
  m2z Item.lParam
  mov xcx, pPane
  invoke SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETITEM, dIndex, addr Item
  mov xax, Item.lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.HideMarks
; Purpose:    Destroy the marks of a dragged tab.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.HideMarks, uses xsi
  SetObject xsi
  .if [xsi].pMarkArea != NULL
    mov xcx, [xsi].pMarkArea
    m2z [xsi].pMarkArea
    invoke DestroyWindow, [xcx].$Obj(NeoDockMark).hWnd
  .endif
  .if [xsi].pMarkCross != NULL
    mov xcx, [xsi].pMarkCross
    m2z [xsi].pMarkCross
    invoke DestroyWindow, [xcx].$Obj(NeoDockMark).hWnd
  .endif
  .if [xsi].pMarkLabel != NULL
    mov xcx, [xsi].pMarkLabel
    m2z [xsi].pMarkLabel
    invoke DestroyWindow, [xcx].$Obj(NeoDockMark).hWnd
  .endif
  m2z [xsi].dWhole
  m2z [xsi].pSource
  m2z [xsi].pHover
  m2z [xsi].pTarget
  m2z [xsi].pAsked
  mov [xsi].dTarget, -1
  mov [xsi].dAsked, -1
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Init
; Purpose:    Create the control.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_NEODOCK.
; Return:     Nothing.

Method NeoDock.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDef:PDEF_NEOCONTROL
  SetObject xsi
  OCall [xsi].Panes::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  mov xbx, pDef
  or [xbx].DEF_NEOCONTROL.dStyle, WS_CLIPCHILDREN
  or [xbx].DEF_NEOCONTROL.dExStyle, WS_EX_CONTROLPARENT
  ACall xsi.Init, pOwner, hParent, pDef
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.InitRes
; Purpose:    Initialize the object of a window that is created by a dialog resource or
;             CreateWindowEx.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

Method NeoDock.InitRes, uses xsi, hWindow:HWND
  SetObject xsi
  OCall [xsi].Panes::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  ACall xsi.InitRes, hWindow
  invoke GetWindowLongPtr, hWindow, GWL_STYLE
  or eax, WS_CLIPCHILDREN
  invoke SetWindowLongPtr, hWindow, GWL_STYLE, xax
  invoke GetWindowLongPtr, hWindow, GWL_EXSTYLE
  or eax, WS_EX_CONTROLPARENT
  invoke SetWindowLongPtr, hWindow, GWL_EXSTYLE, xax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Layout
; Purpose:    Arrange all panes.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.Layout, uses xbx xdi xsi
  local CRect:RECT, Bar:RECT, BarSize:POINT, dSide:DWORD

  SetObject xsi
  .if [xsi].dLocked == 0 && [xsi].dClosing == FALSE
    invoke GetClientRect, [xsi].hWnd, addr CRect
    .if CRect.right != 0 && CRect.bottom != 0           ;Minimized
      ;The bars at top and bottom have the full width
      mov dSide, NDKW_BOTTOM
      .while dSide != 0
        mov eax, dSide
        .if eax == NDKW_TOP
          mov eax, NDKW_RIGHT
        .elseif eax == NDKW_RIGHT
          mov eax, NDKW_TOP
        .endif
        mov edi, eax                                    ;Bottom, top, right, left
        mov xbx, [xsi].hBars[sizeof(HWND)*xax]
        .if xbx != 0
          invoke GetWindowLongPtr, xbx, GWL_STYLE
          .ifBitSet eax, WS_VISIBLE
            invoke GetWindowLongPtr, xbx, GWLP_USERDATA
            mov xcx, xax
            OCall xcx::NeoDockBar.GetIdealSize, addr BarSize
            CloneRect Bar, CRect, xax
            mov ecx, BarSize.x
            .if edi == NDKW_LEFT
              add CRect.left, ecx
              m2m Bar.right, CRect.left, eax
            .elseif edi == NDKW_RIGHT
              sub CRect.right, ecx
              m2m Bar.left, CRect.right, eax
            .elseif edi == NDKW_TOP
              add CRect.top, ecx
              m2m Bar.bottom, CRect.top, eax
            .else
              sub CRect.bottom, ecx
              m2m Bar.top, CRect.bottom, eax
            .endif
            mov eax, Bar.left
            sub Bar.right, eax
            mov eax, Bar.top
            sub Bar.bottom, eax
            invoke SetWindowPos, xbx, NULL, Bar.left, Bar.top, Bar.right, Bar.bottom, \
                                 SWP_NOZORDER or SWP_NOACTIVATE
          .endif
        .endif
        dec dSide
      .endw
      CloneRect [xsi].DockRect, CRect, xax
      .if [xsi].pRoot != NULL
        OCall xsi.PlacePane, [xsi].pRoot, addr CRect
      .endif
      OCall xsi.PlaceOpen
      ;Floating windows and the open hidden pane. Their number of tabs can be different now
      xor ebx, ebx
      .while ebx < [xsi].Panes.dCount
        OCall [xsi].Panes::DataCollection.ItemAt, ebx
        .if [xax].NEO_PANE.hFrame != 0
          mov xdi, [xax].NEO_PANE.hFrame
          invoke SendMessage, [xsi].hWnd, NDFM_LAYOUT, xdi, 0
        .endif
        inc ebx
      .endw
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.LoadLayout
; Purpose:    Arrange the windows as in a text of SaveLayout.
; Arguments:  Arg1: -> Text.
; Return:     eax = TRUE if the text was usable.

Method NeoDock.LoadLayout, uses xbx xdi xsi, pLayout:PSTRING
  local pPos:PSTRING, dResult:DWORD, pFirstPane:PNEO_PANE, hFocusWnd:HWND, dCount:DWORD, dSelected:DWORD, pNewRoot:PNEO_PANE, dLoose:DWORD, hFrame:HWND

  SetObject xsi
  mov xcx, pLayout
  .if xcx == NULL || [xsi].Panes.dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  m2m pPos, pLayout, xax
  OCall xsi.OpenPane, NULL, FALSE
  inc [xsi].dLocked
  mov hFocusWnd, $invoke(GetFocus)
  m2z [xsi].pSizePane
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    OCall [xsi].Panes::DataCollection.ItemAt, ebx
    mov [xax].NEO_PANE.dOld, TRUE
    inc ebx
  .endw

  mov dResult, FALSE
  mov pNewRoot, $OCall(xsi.ReadPane, addr pPos, 0)
  ;Floating windows and hidden panes
  m2z dLoose
  .while TRUE
    OCall xsi.ReadLoose, addr pPos
    .break .if eax == FALSE
    .if eax == 1
      inc dLoose
    .endif
  .endw
  .if pNewRoot != NULL || dLoose != 0                   ;Otherwise nothing was moved
    mov dResult, TRUE
    m2m [xsi].pRoot, pNewRoot, xax
    mov pFirstPane, $OCall(xsi.GetFirstTabs)
    ;Windows that are not in the text
    xor ebx, ebx
    .while ebx < [xsi].Panes.dCount
      mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
      .if [xdi].NEO_PANE.dOld != FALSE
        .if [xdi].NEO_PANE.hTabs != 0
          mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
          .while dCount != 0
            .if pFirstPane == NULL
              mov pFirstPane, $OCall(xsi.NewPane, NPK_TABS)
              mov [xsi].pRoot, xax
            .endif
            mov xax, pFirstPane
            invoke SendMessage, [xax].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0
            .if eax == -1                               ;A new pane, it is empty
              xor eax, eax
            .endif
            mov dSelected, eax
            OCall xsi.MoveTab, xdi, 0, pFirstPane
            OCall xsi.Select, pFirstPane, dSelected
            dec dCount
          .endw
          invoke DestroyWindow, [xdi].NEO_PANE.hTabs
        .endif
        m2m hFrame, [xdi].NEO_PANE.hFrame, xax
        OCall [xsi].Panes::DataCollection.Dispose, xdi
        .if hFrame != 0
          invoke DestroyWindow, hFrame
        .endif
      .else
        inc ebx
      .endif
    .endw
  .else
    xor ebx, ebx
    .while ebx < [xsi].Panes.dCount
      OCall [xsi].Panes::DataCollection.ItemAt, ebx
      m2z [xax].NEO_PANE.dOld
      inc ebx
    .endw
  .endif
  dec [xsi].dLocked
  OCall xsi.Update
  .if hFocusWnd != 0
    invoke IsWindow, hFocusWnd
    .if eax != FALSE
      invoke SetFocus, hFocusWnd
    .endif
  .endif
  mov eax, dResult
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Loosen
; Purpose:    Take a tab or a whole pane out of the arrangement.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Index of the tab, -1 = all tabs.
;             Arg3: Side where it is hidden, 0 = floating window.
;             Arg4: -> RECT of a floating window, screen coordinates.
; Return:     xax -> NEO_PANE of the frame or NULL. Call Update after it.


Method NeoDock.Loosen, uses xbx xdi xsi, pPane:PNEO_PANE, dIndex:DWORD, dSide:DWORD, pRect:PRECT
  local dCount:DWORD, hBack:HWND, dBack:DWORD, dPart:DWORD, sdExtent:SDWORD

  SetObject xsi
  mov xbx, pPane
  assume xbx:PNEO_PANE
  mov dCount, $32($invoke(SendMessage, [xbx].hTabs, TCM_GETITEMCOUNT, 0, 0))
  .if dCount == 1
    mov dIndex, -1
  .endif
  .if dSide == 0 && [xbx].hFrame != 0 && [xbx].dSide == 0 && dIndex == -1
    ;It floats already
    mov xdi, pRect
    mov ecx, [xdi].RECT.right
    sub ecx, [xdi].RECT.left
    mov edx, [xdi].RECT.bottom
    sub edx, [xdi].RECT.top
    mov dBack, ecx
    mov dPart, edx
    invoke SetWindowPos, [xbx].hFrame, NULL, [xdi].RECT.left, [xdi].RECT.top, dBack, dPart, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    mov xax, xbx
    ExitMethod
  .endif

  ;Remember where it was
  m2z hBack
  m2z dBack
  m2z dPart
  .if [xbx].hFrame != 0
    m2m hBack, [xbx].hBack, xax
    m2m dBack, [xbx].dBack, eax
    m2m dPart, [xbx].dBackShare, eax
  .elseif dIndex != -1
    xor eax, eax
    .if dIndex == 0
      inc eax
    .endif
    mov hBack, $OCall(xsi.GetWindowAt, xbx, eax)
  .elseif [xbx].pParent != NULL
    mov xdi, [xbx].pParent
    mov ecx, NDKW_LEFT
    .if [xdi].NEO_PANE.dKind == NPK_VERT
      mov ecx, NDKW_TOP
    .endif
    mov eax, [xdi].NEO_PANE.dShare
    mov xdx, [xdi].NEO_PANE.pSecond
    .if xdx == xbx
      add ecx, NDKW_RIGHT - NDKW_LEFT
      neg eax
      add eax, NDK_WHOLE
      mov xdx, [xdi].NEO_PANE.pFirst
    .endif
    mov dBack, ecx
    push xdx
    xor edx, edx
    mov ecx, NDK_WHOLE/100
    div ecx
    pop xdx
    .if eax == 0
      inc eax
    .endif
    mov dPart, eax
    .if [xdi].NEO_PANE.pParent != NULL                  ;Otherwise beside everything
      .while [xdx].NEO_PANE.dKind != NPK_TABS
        mov xdx, [xdx].NEO_PANE.pFirst
      .endw
      mov hBack, $OCall(xsi.GetSelected, xdx)
    .endif
  .endif
  ;Size of a hidden pane
  mov eax, [xbx].Rct.right
  sub eax, [xbx].Rct.left
  .if dSide == NDKW_TOP || dSide == NDKW_BOTTOM
    mov eax, [xbx].Rct.bottom
    sub eax, [xbx].Rct.top
  .endif
  invoke MulDiv, eax, 96, [xsi].dDpi
  .if SDWORD ptr eax < NDK_SMALL
    mov eax, 200
  .endif
  mov sdExtent, eax
  assume xbx:NOTHING

  mov xdi, $OCall(xsi.NewPane, NPK_TABS)
  .if xdi != NULL
    assume xdi:PNEO_PANE
    m2m [xdi].hBack, hBack, xax
    m2m [xdi].dBack, dBack, eax
    m2m [xdi].dBackShare, dPart, eax
    m2m [xdi].sdExtent, sdExtent, eax
    assume xdi:NOTHING
    inc [xsi].dLocked
    OCall xsi.MakeFrame, xdi, dSide, pRect
    .if dIndex == -1
      OCall xsi.MoveAll, xbx, xdi
    .else
      OCall xsi.MoveTab, xbx, dIndex, xdi
    .endif
    dec [xsi].dLocked
    .if dSide == 0
      mov xbx, [xdi].NEO_PANE.hFrame
      invoke SendMessage, [xsi].hWnd, NDFM_LAYOUT, xbx, 0
      invoke ShowWindow, xbx, SW_SHOWNA
    .endif
  .endif
  mov xax, xdi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MakeFrame
; Purpose:    Give a pane its own window. Its tabs and windows become children of it.
; Arguments:  Arg1: -> NEO_PANE without a frame.
;             Arg2: Side where it is hidden, 0 = floating window.
;             Arg3: -> RECT of a floating window, screen coordinates.
; Return:     Nothing. A floating window is not shown yet.


Method NeoDock.MakeFrame, uses xbx xdi xsi, pPane:PNEO_PANE, dSide:DWORD, pRect:PRECT
  local dCount:DWORD, hOwner:HWND, sdWidth:SDWORD, sdHeight:SDWORD, hContent:HWND

  SetObject xsi
  .if dSide == 0
    mov hOwner, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT)
    mov xbx, pRect
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    mov sdWidth, eax
    mov eax, [xbx].RECT.bottom
    sub eax, [xbx].RECT.top
    mov sdHeight, eax
    invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_CONTROLPARENT, offset szNeoDockFrameClass, NULL, \
                           WS_POPUP or WS_CAPTION or WS_SYSMENU or WS_THICKFRAME or WS_CLIPCHILDREN, \
                           [xbx].RECT.left, [xbx].RECT.top, sdWidth, sdHeight, hOwner, 0, hInstance, NULL
  .else
    invoke CreateWindowEx, WS_EX_CONTROLPARENT, offset szNeoDockFrameClass, NULL, \
                           WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS, \
                           0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
  .endif
  .if xax != 0
    mov xdi, xax
    mov xbx, pPane
    mov [xbx].NEO_PANE.hFrame, xdi
    m2m [xbx].NEO_PANE.dSide, dSide, eax
    m2z [xbx].NEO_PANE.Rct.right
    invoke SetParent, [xbx].NEO_PANE.hTabs, xdi
    mov dCount, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
    xor ebx, ebx
    .while ebx < dCount
      mov hContent, $OCall(xsi.GetWindowAt, pPane, ebx)
      invoke SetParent, hContent, xdi
      inc ebx
    .endw
    mov xbx, $invoke(GetWindowLongPtr, xdi, GWLP_USERDATA)
    OCall xbx::NeoDockFrame.SetTheme, [xsi].pTheme
    OCall xbx::NeoDockFrame.Attach, [xsi].hWnd, dSide
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MakeRoom
; Purpose:    Return the pane for a window. If it goes beside another pane, a new one is made.
; Arguments:  Arg1: -> NEO_PANE, NULL = whole dock.
;             Arg2: NDKW_xxx.
;             Arg3: [%] Share of the new pane, 0 = default.
; Return:     xax -> NEO_PANE with tabs or NULL.

Method NeoDock.MakeRoom, uses xbx xdi xsi, pPane:PNEO_PANE, dWhere:DWORD, dPercent:DWORD
  local pSplit:PNEO_PANE, dPart:DWORD

  SetObject xsi
  mov xbx, pPane
  .if xbx != NULL && [xbx].NEO_PANE.hFrame != 0
    mov xax, xbx                                        ;It can't be divided
    ExitMethod
  .endif
  .if [xsi].pRoot == NULL
    OCall xsi.NewPane, NPK_TABS
    mov [xsi].pRoot, xax
    ExitMethod
  .endif
  .if dWhere == NDKW_TAB || dWhere > NDKW_BOTTOM
    mov xax, xbx
    .if xbx == NULL
      OCall xsi.GetFirstTabs
    .endif
    ExitMethod
  .endif

  mov eax, dPercent
  .if eax == 0 || eax > 95
    mov eax, 50
    .if xbx == NULL
      mov eax, NDK_SIDE_SHARE
    .endif
  .endif
  imul eax, eax, NDK_WHOLE/100
  mov dPart, eax
  .if xbx == NULL
    mov xbx, [xsi].pRoot
  .endif

  mov edi, NPK_HORZ
  .if dWhere == NDKW_TOP || dWhere == NDKW_BOTTOM
    mov edi, NPK_VERT
  .endif
  OCall xsi.NewPane, edi
  .if xax == NULL
    ExitMethod
  .endif
  mov pSplit, xax
  mov xdi, $OCall(xsi.NewPane, NPK_TABS)
  .if xax == NULL
    OCall [xsi].Panes::DataCollection.Dispose, pSplit
    xor eax, eax
    ExitMethod
  .endif

  ;The new splitter takes the place of the pane
  mov xcx, pSplit
  assume xcx:PNEO_PANE
  mov xdx, [xbx].NEO_PANE.pParent
  mov [xcx].pParent, xdx
  .if xdx == NULL
    mov [xsi].pRoot, xcx
  .elseif xbx == [xdx].NEO_PANE.pFirst
    mov [xdx].NEO_PANE.pFirst, xcx
  .else
    mov [xdx].NEO_PANE.pSecond, xcx
  .endif
  mov [xbx].NEO_PANE.pParent, xcx
  mov [xdi].NEO_PANE.pParent, xcx
  mov eax, dPart
  .if dWhere == NDKW_LEFT || dWhere == NDKW_TOP
    mov [xcx].pFirst, xdi
    mov [xcx].pSecond, xbx
  .else
    mov [xcx].pFirst, xbx
    mov [xcx].pSecond, xdi
    neg eax
    add eax, NDK_WHOLE
  .endif
  mov [xcx].dShare, eax
  assume xcx:NOTHING
  mov xax, xdi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MoveAll
; Purpose:    Move all tabs of a pane to another one. The pane is deleted.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: -> Target NEO_PANE.
; Return:     Nothing.


Method NeoDock.MoveAll, uses xbx xsi, pFrom:PNEO_PANE, pTo:PNEO_PANE
  local dSelected:DWORD

  SetObject xsi
  mov xcx, pFrom
  mov ebx, $32($invoke(SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0))
  mov xcx, pTo
  invoke SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0
  add eax, ebx
  mov dSelected, eax
  mov xcx, pFrom
  mov ebx, $32($invoke(SendMessage, [xcx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
  .while ebx != 0
    OCall xsi.MoveTab, pFrom, 0, pTo                    ;The last one deletes the pane
    dec ebx
  .endw
  OCall xsi.Select, pTo, dSelected
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MoveSplit
; Purpose:    Give the first pane of a splitter another size.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Size in pixels.
; Return:     Nothing.

Method NeoDock.MoveSplit, uses xbx xdi xsi, pPane:PNEO_PANE, sdSize:SDWORD
  local sdSpace:SDWORD, sdSmall:SDWORD, Rct:RECT

  SetObject xsi
  mov xbx, pPane
  mov eax, [xbx].NEO_PANE.Rct.right
  sub eax, [xbx].NEO_PANE.Rct.left
  .if [xbx].NEO_PANE.dKind == NPK_VERT
    mov eax, [xbx].NEO_PANE.Rct.bottom
    sub eax, [xbx].NEO_PANE.Rct.top
  .endif
  mov sdSpace, eax
  OCall xsi.GetGap
  sub sdSpace, eax
  mov sdSmall, $32($OCall(xsi.Scale, NDK_SMALL))
  mov edi, sdSize
  mov eax, sdSpace
  sub eax, sdSmall
  .if SDWORD ptr edi > eax
    mov edi, eax
  .endif
  .if SDWORD ptr edi < sdSmall
    mov edi, sdSmall
  .endif
  .if sdSpace > 0
    invoke MulDiv, edi, NDK_WHOLE, sdSpace
    .if eax > NDK_WHOLE
      mov eax, NDK_WHOLE
    .endif
    .if eax != [xbx].NEO_PANE.dShare
      mov [xbx].NEO_PANE.dShare, eax
      CloneRect Rct, [xbx].NEO_PANE.Rct, xax
      OCall xsi.PlacePane, xbx, addr Rct
      OCall xsi.Invalidate
      invoke UpdateWindow, [xsi].hWnd
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MoveTab
; Purpose:    Move a tab to the end of another pane and select it. An empty pane is deleted, except
;             while a layout is loaded.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Index of the tab.
;             Arg3: -> Target NEO_PANE.
; Return:     Nothing.

Method NeoDock.MoveTab, uses xbx xdi xsi, pFrom:PNEO_PANE, dIndex:DWORD, pTo:PNEO_PANE
  local Item:TCITEM, cText[260]:CHR, dState:DWORD, dNew:DWORD, dCount:DWORD, hContent:HWND, hParent:HWND

  SetObject xsi
  mov xbx, pFrom
  mov xdi, pTo
  mov Item.mask_, TCIF_TEXT or TCIF_PARAM
  lea xax, cText
  mov Item.pszText, xax
  mov Item.cchTextMax, lengthof cText
  mov cText, 0
  invoke SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEM, dIndex, addr Item
  mov dState, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, NDTM_GETSTATE, dIndex, 0))
  invoke SendMessage, [xbx].NEO_PANE.hTabs, TCM_DELETEITEM, dIndex, 0
  mov dNew, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_INSERTITEM, 7FFFFFFFh, addr Item))
  invoke SendMessage, [xdi].NEO_PANE.hTabs, NDTM_SETSTATE, dNew, dState
  m2m hContent, Item.lParam, xax
  mov hParent, $OCall(xsi.GetContainer, xdi)
  invoke GetParent, hContent
  .if xax != hParent
    invoke ShowWindow, hContent, SW_HIDE
    invoke SetParent, hContent, hParent
  .endif
  OCall xsi.Select, xdi, dNew

  .if [xbx].NEO_PANE.dOld == FALSE
    mov dCount, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
    .if eax == 0
      OCall xsi.DeletePane, xbx
    .else
      dec dCount
      mov eax, dIndex
      .if eax > dCount
        mov eax, dCount
      .endif
      mov dNew, eax
      OCall xsi.Select, xbx, dNew
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.MoveWindow
; Purpose:    Move a window to another place.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> NEO_DOCK_PLACE.
; Return:     eax = TRUE if succeeded.

Method NeoDock.MoveWindow, uses xbx xdi xsi, hWindow:HWND, pPlace:PNEO_DOCK_PLACE
  local dIndex:DWORD, dOther:DWORD, dCount:DWORD, pGoal:PNEO_PANE, dDone:DWORD, dSide:DWORD, dPercent:DWORD, Rct:RECT

  SetObject xsi
  m2z dDone
  mov xbx, $OCall(xsi.FindChild, hWindow, addr dIndex)
  .if xbx != NULL
    mov xdi, pPlace
    m2m dSide, [xdi].NEO_DOCK_PLACE.dWhere, eax
    m2m dPercent, [xdi].NEO_DOCK_PLACE.dShare, eax
    .if dSide == NDKW_FLOAT
      OCall xsi.GetFloatRect, xbx, addr Rct
      OCall xsi.Loosen, xbx, dIndex, 0, addr Rct
      OCall xsi.Update
      mov eax, TRUE
      ExitMethod
    .endif
    m2z pGoal
    .if [xdi].NEO_DOCK_PLACE.hTarget != 0
      mov pGoal, $OCall(xsi.FindChild, [xdi].NEO_DOCK_PLACE.hTarget, addr dOther)
    .endif
    mov dCount, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
    .if pGoal == NULL && dSide == NDKW_TAB
      mov pGoal, $OCall(xsi.GetFirstTabs)
    .endif
    mov eax, TRUE
    .if xbx == pGoal
      .if dSide == NDKW_TAB || dCount == 1
        xor eax, eax                                    ;It is there already
      .endif
    .elseif pGoal == NULL && dCount == 1 && xbx == [xsi].pRoot
      xor eax, eax
    .endif
    .if eax != FALSE
      inc [xsi].dLocked
      mov xdi, $OCall(xsi.MakeRoom, pGoal, dSide, dPercent)
      .if xdi != NULL
        OCall xsi.MoveTab, xbx, dIndex, xdi
        mov dDone, TRUE
      .endif
      dec [xsi].dLocked
      OCall xsi.Update
    .endif
  .endif
  mov eax, dDone
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.NewMark
; Purpose:    Create a mark for dragging.
; Arguments:  Arg1: NDMK_xxx.
;             Arg2: Visibility, 0 to 255.
; Return:     xax -> NeoDockMark or NULL.

Method NeoDock.NewMark, uses xbx xdi xsi, dKind:DWORD, dAlpha:DWORD
  SetObject xsi
  mov xdi, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT)
  invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE or WS_EX_LAYERED or WS_EX_TRANSPARENT, \
                         offset szNeoDockMarkClass, NULL, WS_POPUP, 0, 0, 0, 0, xdi, 0, hInstance, NULL
  .if xax != 0
    mov xbx, xax
    invoke SetLayeredWindowAttributes, xbx, 0, BYTE ptr dAlpha, LWA_ALPHA
    invoke GetWindowLongPtr, xbx, GWLP_USERDATA
    .if xax != NULL
      mov ecx, dKind
      mov [xax].$Obj(NeoDockMark).dKind, ecx
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.NewPane
; Purpose:    Create a pane that has no place yet.
; Arguments:  Arg1: NPK_xxx.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.NewPane, uses xbx xdi xsi, dKind:DWORD
  SetObject xsi
  MemAlloc sizeof(NEO_PANE), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].NEO_PANE.dKind, dKind, eax
    mov [xbx].NEO_PANE.dShare, NDK_WHOLE/2
    .if dKind == NPK_TABS
      mov edi, WS_CHILD or WS_VISIBLE or WS_TABSTOP or WS_CLIPSIBLINGS
      .ifBitSet [xsi].dStyle, NDKS_FIXED
        or edi, NDTS_FIXED
      .endif
      invoke CreateWindowEx, 0, $OfsCStr("OAC_NeoDocTab"), NULL, edi, 0, 0, 0, 0, [xsi].hWnd, 0, \
                             hInstance, NULL
      mov [xbx].NEO_PANE.hTabs, xax
      .if xax == 0
        MemFree xbx
        xor eax, eax
        ExitMethod
      .endif
    .endif
    OCall [xsi].Panes::DataCollection.Insert, xbx
    mov xax, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnBarMenu
; Purpose:    Event procedure for NDBM_MENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnBarMenu, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx ebx, SWORD ptr lParam
  mov edi, DWORD ptr lParam
  sar edi, 16
  OCall xsi.ShowMenu, wParam, ebx, edi                  ;Last call, it can destroy the object
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnBarOpen
; Purpose:    Event procedure for NDBM_OPEN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnBarOpen, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.FindChild, wParam, addr dIndex)
  .if xbx != NULL
    OCall xsi.GetSelected, xbx
    .if xbx == [xsi].pOpen && xax == wParam
      OCall xsi.OpenPane, NULL, FALSE                   ;The second click closes it
    .else
      OCall xsi.Select, xbx, dIndex
      OCall xsi.OpenPane, xbx, TRUE
      OCall xsi.SendDockNotify, NDKN_SELECT, wParam, 0, 0 ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDock.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT, dIndex:DWORD, Hit:TCHITTESTINFO

  SetObject xsi
  mov xbx, $OCall(xsi.PaneOfTabs, wParam)
  .if xbx == NULL
    invoke GetParent, [xsi].hWnd
    mov xcx, xax
    invoke SendMessage, xcx, WM_CONTEXTMENU, wParam, lParam
    ExitMethod
  .endif
  mov dIndex, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0))
  .if DWORD ptr lParam == -1                            ;Keyboard: below the selected tab
    invoke SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEMRECT, dIndex, addr Rct
    m2m Pnt.x, Rct.left, eax
    m2m Pnt.y, Rct.bottom, eax
    invoke ClientToScreen, [xbx].NEO_PANE.hTabs, addr Pnt
  .else
    movsx eax, SWORD ptr lParam
    mov Pnt.x, eax
    mov eax, DWORD ptr lParam
    sar eax, 16
    mov Pnt.y, eax
    ;The tab under the mouse
    m2m Hit.pt.x, Pnt.x, eax
    m2m Hit.pt.y, Pnt.y, eax
    invoke ScreenToClient, [xbx].NEO_PANE.hTabs, addr Hit.pt
    invoke SendMessage, [xbx].NEO_PANE.hTabs, TCM_HITTEST, 0, addr Hit
    .if eax != -1
      mov dIndex, eax
      OCall xsi.Select, xbx, dIndex
      OCall xsi.Update
    .endif
  .endif
  .if dIndex != -1
    OCall xsi.GetWindowAt, xbx, dIndex
    mov xbx, xax
    OCall xsi.ShowMenu, xbx, Pnt.x, Pnt.y               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDock.OnDestroy, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dClosing, TRUE
  OCall xsi.HideMarks
  invoke KillTimer, [xsi].hWnd, NDK_TIMER
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    OCall [xsi].Panes::DataCollection.ItemAt, ebx
    .if [xax].NEO_PANE.hFrame != 0 && [xax].NEO_PANE.dSide == 0
      mov xdi, [xax].NEO_PANE.hFrame
      invoke DestroyWindow, xdi                         ;OnFrameGone deletes the pane
      xor ebx, ebx
    .else
      inc ebx
    .endif
  .endw
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockAdd
; Purpose:    Event procedure for NDKM_ADD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockAdd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.AddWindow, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockAutoHide
; Purpose:    Event procedure for NDKM_AUTOHIDE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoDock.OnDockAutoHide,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.AutoHide, wParam, DWORD ptr lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockCount
; Purpose:    Event procedure for NDKM_COUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of panes with tabs.

Method NeoDock.OnDockCount, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  xor edi, edi
  .while ebx < [xsi].Panes.dCount
    OCall [xsi].Panes::DataCollection.ItemAt, ebx
    .if [xax].NEO_PANE.dKind == NPK_TABS
      inc edi
    .endif
    inc ebx
  .endw
  mov eax, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockIsVisible
; Purpose:    Event procedure for NDKM_ISVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tab of the window is selected.

Method NeoDock.OnDockIsVisible, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  SetObject xsi
  xor ebx, ebx
  OCall xsi.FindChild, wParam, addr dIndex
  .if xax != NULL && ([xax].NEO_PANE.dSide == 0 || xax == [xsi].pOpen)
    OCall xsi.GetSelected, xax
    .if xax == wParam
      inc ebx
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockLoad
; Purpose:    Event procedure for NDKM_LOAD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the text was usable.

Method NeoDock.OnDockLoad,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.LoadLayout, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockMove
; Purpose:    Event procedure for NDKM_MOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockMove,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.MoveWindow, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockRemove
; Purpose:    Event procedure for NDKM_REMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockRemove,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.RemoveWindow, wParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockSave
; Purpose:    Event procedure for NDKM_SAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters without the zero.

Method NeoDock.OnDockSave,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SaveLayout, lParam, DWORD ptr wParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockSetState
; Purpose:    Event procedure for NDKM_SETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockSetState, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  SetObject xsi
  OCall xsi.FindChild, wParam, addr dIndex
  .if xax != NULL
    invoke SendMessage, [xax].NEO_PANE.hTabs, NDTM_SETSTATE, dIndex, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockSetText
; Purpose:    Event procedure for NDKM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD, Item:TCITEM

  SetObject xsi
  OCall xsi.FindChild, wParam, addr dIndex
  .if xax != NULL
    mov xbx, xax
    mov Item.mask_, TCIF_TEXT
    m2m Item.pszText, lParam, xcx
    invoke SendMessage, [xbx].NEO_PANE.hTabs, TCM_SETITEM, dIndex, addr Item
    OCall xsi.UpdateBars
    OCall xsi.GetSelected, xbx
    .if xax == wParam && [xbx].NEO_PANE.hFrame != 0
      invoke SetWindowText, [xbx].NEO_PANE.hFrame, lParam
    .endif
    mov eax, TRUE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnDockShow
; Purpose:    Event procedure for NDKM_SHOW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDock.OnDockShow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ShowWindow, wParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameClose
; Purpose:    Event procedure for NDFM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. Windows that can't be closed are docked again.


Method NeoDock.OnFrameClose, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hControl:HWND

  SetObject xsi
  m2m hControl, [xsi].hWnd, xax
  mov xbx, $OCall(xsi.FindFrame, wParam)
  .if xbx != NULL
    mov edi, $32($invoke(SendMessage, [xbx].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
    .while edi != 0
      dec edi
      invoke SendMessage, [xbx].NEO_PANE.hTabs, NDTM_GETSTATE, edi, 0
      .ifBitClr eax, NDTI_NOCLOSE
        invoke SendMessage, [xbx].NEO_PANE.hTabs, NDTM_CLOSETAB, edi, 0
        ;The program can do everything while it is asked
        invoke IsWindow, hControl
        .if eax == FALSE
          ExitMethod
        .endif
        OCall xsi.FindFrame, wParam
        .if xax == NULL
          xor eax, eax
          ExitMethod
        .endif
      .endif
    .endw
    OCall xsi.DockPane, xbx                             ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameDock
; Purpose:    Event procedure for NDFM_DOCK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnFrameDock, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.FindFrame, wParam
  .if xax != NULL && !([xsi].dStyle & NDKS_FIXED)
    OCall xsi.DockPane, xax                             ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameGone
; Purpose:    Event procedure for NDFM_GONE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. Windows destroys the frame and everything in it.


Method NeoDock.OnFrameGone, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindFrame, wParam)
  .if xbx != NULL
    .if xbx == [xsi].pOpen
      m2z [xsi].pOpen
    .endif
    .if xbx == [xsi].pSource || xbx == [xsi].pHover || xbx == [xsi].pTarget
      OCall xsi.HideMarks
    .endif
    OCall [xsi].Panes::DataCollection.Dispose, xbx
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameLayout
; Purpose:    Event procedure for NDFM_LAYOUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnFrameLayout, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  mov xbx, $OCall(xsi.FindFrame, wParam)
  .if xbx != NULL
    mov xdi, $invoke(GetWindowLongPtr, wParam, GWLP_USERDATA)
    OCall xdi::NeoDockFrame.GetWorkRect, addr Rct
    .if [xbx].NEO_PANE.dSide != 0
      ;The inner edge stays free
      mov edi, NDK_GAP
      mov xcx, [xsi].pTheme
      .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
        mov edi, NDK_GAP_TOUCH
      .endif
      OCall xsi.Scale, edi
      .if [xbx].NEO_PANE.dSide == NDKW_LEFT
        sub Rct.right, eax
      .elseif [xbx].NEO_PANE.dSide == NDKW_RIGHT
        add Rct.left, eax
      .elseif [xbx].NEO_PANE.dSide == NDKW_TOP
        sub Rct.bottom, eax
      .else
        add Rct.top, eax
      .endif
    .endif
    .if Rct.right != 0
      OCall xsi.PlacePane, xbx, addr Rct
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameMove
; Purpose:    Event procedure for NDFM_MOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnFrameMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, dSide:DWORD, pGoal:PNEO_PANE, hWindow:HWND

  SetObject xsi
  mov xbx, $OCall(xsi.FindFrame, wParam)
  .if xbx != NULL && [xbx].NEO_PANE.dSide == 0 && !([xsi].dStyle & NDKS_FIXED)
    .if lParam == NDFA_MOVE
      invoke GetAsyncKeyState, VK_CONTROL               ;With Ctrl it only moves
      .ifBitSet eax, 8000h
        OCall xsi.HideMarks
      .else
        mov [xsi].dWhole, TRUE
        OCall xsi.ShowMarks, xbx, 0
        .if eax != FALSE
          invoke GetCursorPos, addr Pnt
          OCall xsi.FindTarget, Pnt.x, Pnt.y
          OCall xsi.UpdateMarks, Pnt.x, Pnt.y
        .endif
      .endif
    .else
      m2m dSide, [xsi].dTarget, eax
      m2m pGoal, [xsi].pTarget, xax
      OCall xsi.HideMarks
      .if lParam == NDFA_DROP && dSide != -1
        mov hWindow, $OCall(xsi.GetSelected, xbx)
        inc [xsi].dLocked
        mov xdi, $OCall(xsi.MakeRoom, pGoal, dSide, 0)
        .if xdi != NULL
          OCall xsi.MoveAll, xbx, xdi
        .endif
        dec [xsi].dLocked
        OCall xsi.Update
        .if [xdi].NEO_PANE.hFrame != 0
          invoke SendMessage, [xsi].hWnd, NDFM_LAYOUT, [xdi].NEO_PANE.hFrame, 0
        .endif
        invoke SetFocus, hWindow
        OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, dSide ;Last call, it can destroy the object
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnFrameSize
; Purpose:    Event procedure for NDFM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDock.OnFrameSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindFrame, wParam)
  .if xbx != NULL
    invoke MulDiv, DWORD ptr lParam, 96, [xsi].dDpi
    .if SDWORD ptr eax < NDK_SMALL
      mov eax, NDK_SMALL
    .endif
    mov [xbx].NEO_PANE.sdExtent, eax
    OCall xsi.PlaceOpen
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Keys that the control wants.

Method NeoDock.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].pSizePane != NULL
    mov eax, DLGC_WANTALLKEYS or DLGC_WANTARROWS
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDock.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdStep:SDWORD, hTabs:HWND

  SetObject xsi
  mov xdi, [xsi].pSizePane
  .if xdi != NULL
    mov sdStep, $32($OCall(xsi.Scale, NDK_STEP))
    mov eax, DWORD ptr wParam
    xor ebx, ebx
    .if eax == VK_LEFT || eax == VK_RIGHT
      mov ebx, NPK_HORZ
    .elseif eax == VK_UP || eax == VK_DOWN
      mov ebx, NPK_VERT
    .elseif eax == VK_RETURN || eax == VK_ESCAPE || eax == VK_TAB
      m2m hTabs, [xdi].NEO_PANE.hTabs, xax
      invoke SetFocus, hTabs                            ;OnKillFocus ends it
    .endif
    .if ebx != 0
      .if eax == VK_LEFT || eax == VK_UP
        neg sdStep
      .endif
      OCall xsi.FindSplit, xdi, ebx
      .if xax != NULL
        mov xbx, xax
        mov xcx, [xbx].NEO_PANE.pFirst
        mov eax, [xcx].NEO_PANE.Rct.right
        sub eax, [xcx].NEO_PANE.Rct.left
        .if [xbx].NEO_PANE.dKind == NPK_VERT
          mov eax, [xcx].NEO_PANE.Rct.bottom
          sub eax, [xcx].NEO_PANE.Rct.top
        .endif
        add sdStep, eax
        OCall xsi.MoveSplit, xbx, sdStep
        OCall xsi.SendDockNotify, NDKN_CHANGED, 0, 0, 0
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDock.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].pSizePane
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result.

Method NeoDock.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hWindow:HWND

  SetObject xsi
  mov xbx, lParam
  mov xdi, $OCall(xsi.PaneOfTabs, [xbx].NMHDR.hwndFrom)
  .if xdi == NULL                                       ;From one of the windows
    invoke GetParent, [xsi].hWnd
    mov xcx, xax
    invoke SendMessage, xcx, WM_NOTIFY, wParam, lParam
    ExitMethod
  .endif

  .if [xbx].NMHDR.code == TCN_SELCHANGE
    invoke SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0
    mov ebx, eax
    .if ebx != -1
      OCall xsi.Select, xdi, ebx
      mov hWindow, $OCall(xsi.GetWindowAt, xdi, ebx)
      OCall xsi.SendDockNotify, NDKN_SELECT, hWindow, 0, 0 ;Last call, it can destroy the object
    .endif
  .elseif [xbx].NMHDR.code == NM_CLICK
    ;A click on a tab: its window gets the keyboard
    mov xbx, $OCall(xsi.GetSelected, xdi)
    .if xbx != 0
      invoke SetFocus, xbx
    .endif
  .elseif [xbx].NMHDR.code == NDTN_CLOSE
    mov hWindow, $OCall(xsi.GetWindowAt, xdi, [xbx].NEO_DTAB_NOTIFY.dIndex)
    m2m xbx, [xsi].hWnd, xax
    OCall xsi.SendDockNotify, NDKN_CLOSE, hWindow, 0, 0
    .if eax != FALSE
      mov eax, TRUE                                     ;The parent wants to keep it
      ExitMethod
    .endif
    invoke IsWindow, xbx
    .if eax != FALSE
      OCall xsi.RemoveWindow, hWindow
      .if eax != FALSE
        OCall xsi.SendDockNotify, NDKN_CHANGED, 0, 0, 0 ;Last call, it can destroy the object
      .endif
    .endif
  .elseif [xbx].NMHDR.code == NDTN_MOVED
    OCall xsi.SendDockNotify, NDKN_CHANGED, 0, 0, 0     ;Last call, it can destroy the object
  .elseif [xbx].NMHDR.code == NDTN_DRAG
    OCall xsi.DragTab, xdi, xbx                         ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnParentNotify
; Purpose:    Event procedure for WM_PARENTNOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDock.OnParentNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if WORD ptr wParam == WM_DESTROY && [xsi].dClosing == FALSE
    mov [xsi].dGone, TRUE
    OCall xsi.RemoveWindow, lParam                      ;The program has destroyed one of the windows
    m2z [xsi].dGone
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoDock.OnSetCursor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hWnd
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    mov ebx, [xsi].dPressedPart
    .if ebx == NEO_PART_NONE
      mov ebx, $32($OCall(xsi.PartAt, Pnt.x, Pnt.y))
    .endif
    .if ebx != NEO_PART_NONE
      dec ebx
      OCall [xsi].Panes::DataCollection.ItemAt, ebx
      .if [xax].NEO_PANE.dKind == NPK_HORZ
        invoke LoadCursor, 0, IDC_SIZEWE
      .else
        invoke LoadCursor, 0, IDC_SIZENS
      .endif
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SETCURSOR, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OnTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. An open hidden pane closes when something else has the focus.


Method NeoDock.OnTimer, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT

  SetObject xsi
  mov xbx, [xsi].pOpen
  .if xbx != NULL
    mov xbx, [xbx].NEO_PANE.hFrame
    mov xdi, $invoke(GetFocus)
    .if xdi != 0                                        ;Otherwise another program is active
      invoke IsChild, xbx, xdi
      .if eax != FALSE
        mov [xsi].dHadFocus, TRUE
        m2z [xsi].dIdle
      .else
        invoke GetCapture
        .if xax == 0
          .if [xsi].dHadFocus != FALSE
            OCall xsi.OpenPane, NULL, FALSE
          .else
            invoke GetCursorPos, addr Pnt
            invoke GetWindowRect, xbx, addr Rct
            DCall NULL::NeoDockMark.IsInside, addr Rct, Pnt.x, Pnt.y
            .if eax != FALSE
              m2z [xsi].dIdle
            .else
              inc [xsi].dIdle
              .if [xsi].dIdle > NDK_IDLE
                OCall xsi.OpenPane, NULL, FALSE
              .endif
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.OpenPane
; Purpose:    Open a hidden pane above the others, or close the one that is open.
; Arguments:  Arg1: -> NEO_PANE, NULL = only close.
;             Arg2: TRUE = give it the focus.
; Return:     Nothing.


Method NeoDock.OpenPane, uses xbx xdi xsi, pPane:PNEO_PANE, dFocus:DWORD
  local hWindow:HWND

  SetObject xsi
  mov xbx, [xsi].pOpen
  .if xbx != NULL && xbx != pPane
    m2z [xsi].pOpen
    invoke KillTimer, [xsi].hWnd, NDK_TIMER
    mov xdi, [xbx].NEO_PANE.hFrame
    mov eax, [xbx].NEO_PANE.dSide
    mov xbx, [xsi].hBars[sizeof(HWND)*xax]
    ;A hidden window can't keep the focus
    invoke GetFocus
    invoke IsChild, xdi, xax
    .if eax != FALSE && xbx != 0
      invoke SetFocus, xbx
    .endif
    invoke ShowWindow, xdi, SW_HIDE
    .if xbx != 0
      invoke GetWindowLongPtr, xbx, GWLP_USERDATA
      .if xax != NULL
        OCall xax::NeoDockBar.SetOpen, 0
      .endif
    .endif
  .endif
  mov xbx, pPane
  .if xbx != NULL
    mov [xsi].pOpen, xbx
    m2z [xsi].dHadFocus
    m2z [xsi].dIdle
    OCall xsi.PlaceOpen
    mov hWindow, $OCall(xsi.GetSelected, xbx)
    mov eax, [xbx].NEO_PANE.dSide
    mov xdi, [xsi].hBars[sizeof(HWND)*xax]
    .if xdi != 0
      invoke GetWindowLongPtr, xdi, GWLP_USERDATA
      OCall xax::NeoDockBar.SetOpen, hWindow
    .endif
    invoke SetTimer, [xsi].hWnd, NDK_TIMER, NDK_TICK, NULL
    .if dFocus != FALSE
      invoke SetFocus, hWindow
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Paint
; Purpose:    Paint the splitters.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoDock.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, sdThick:SDWORD, dClr:COLORREF, pHorz:PNEO_PANE, pVert:PNEO_PANE, dMarked:DWORD

  SetObject xsi
  m2z pHorz
  m2z pVert
  .if [xsi].pSizePane != NULL
    mov pHorz, $OCall(xsi.FindSplit, [xsi].pSizePane, NPK_HORZ)
    mov pVert, $OCall(xsi.FindSplit, [xsi].pSizePane, NPK_VERT)
  .endif
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
    inc ebx
    .if [xdi].NEO_PANE.dKind != NPK_TABS
      ;Under the mouse the line is thicker and has the accent color
      m2z dMarked
      .if ebx == [xsi].dHotPart || ebx == [xsi].dPressedPart || xdi == pHorz || xdi == pVert
        mov dMarked, TRUE
      .endif
      mov eax, 1
      .if dMarked != FALSE
        mov eax, 3
      .endif
      mov sdThick, $32($OCall(xsi.Scale, eax))
      mov eax, NTC_BORDER_DISABLED
      .if dMarked != FALSE
        mov eax, NTC_ACCENT
      .endif
      mov dClr, $32($OCall(xsi.GetColor, eax))
      OCall xsi.GetGapRect, xdi, addr Rct
      .if [xdi].NEO_PANE.dKind == NPK_HORZ
        mov eax, Rct.left
        add eax, Rct.right
        sub eax, sdThick
        sar eax, 1
        mov Rct.left, eax
        add eax, sdThick
        mov Rct.right, eax
      .else
        mov eax, Rct.top
        add eax, Rct.bottom
        sub eax, sdThick
        sar eax, 1
        mov Rct.top, eax
        add eax, sdThick
        mov Rct.bottom, eax
      .endif
      OCall xsi.FillBox, addr Rct, 0, dClr
    .endif
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PaneOfTabs
; Purpose:    Find the pane of a row of tabs.
; Arguments:  Arg1: Window HANDLE of the tabs.
; Return:     xax -> NEO_PANE or NULL.

Method NeoDock.PaneOfTabs, uses xbx xdi xsi, hTabs:HWND
  SetObject xsi
  mov xdi, hTabs
  .if xdi != 0
    xor ebx, ebx
    .while ebx < [xsi].Panes.dCount
      OCall [xsi].Panes::DataCollection.ItemAt, ebx
      .if xdi == [xax].NEO_PANE.hTabs
        ExitMethod
      .endif
      inc ebx
    .endw
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PartAt
; Purpose:    Return the splitter at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoDock.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
    inc ebx
    .if [xdi].NEO_PANE.dKind != NPK_TABS
      OCall xsi.GetGapRect, xdi, addr Rct
      DCall NULL::NeoDockMark.IsInside, addr Rct, sdX, sdY
      .if eax != FALSE
        mov eax, ebx
        ExitMethod
      .endif
    .endif
  .endw
  mov eax, NEO_PART_NONE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PartCancel
; Purpose:    The capture was lost, or Esc was pressed.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.PartCancel
  SetObject xcx
  OCall xcx.Invalidate                                  ;The splitter stays where it is
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PartDrag
; Purpose:    The mouse was moved while a splitter is pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoDock.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, [xsi].dPressedPart
  dec ebx
  mov xbx, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
  mov eax, sdX
  sub eax, [xbx].NEO_PANE.Rct.left
  .if [xbx].NEO_PANE.dKind == NPK_VERT
    mov eax, sdY
    sub eax, [xbx].NEO_PANE.Rct.top
  .endif
  sub eax, [xsi].sdGrab
  OCall xsi.MoveSplit, xbx, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PartPress
; Purpose:    A splitter was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoDock.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, dPart
  dec ebx
  mov xbx, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
  mov xcx, [xbx].NEO_PANE.pFirst
  mov eax, sdX
  sub eax, [xcx].NEO_PANE.Rct.right
  .if [xbx].NEO_PANE.dKind == NPK_VERT
    mov eax, sdY
    sub eax, [xcx].NEO_PANE.Rct.bottom
  .endif
  mov [xsi].sdGrab, eax
  m2m [xsi].dStartShare, [xbx].NEO_PANE.dShare, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PartRelease
; Purpose:    A splitter was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over it.
; Return:     Nothing. The object can be destroyed.

Method NeoDock.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  mov ebx, dPart
  dec ebx
  mov xbx, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
  mov edi, [xsi].dStartShare
  .if edi == [xbx].NEO_PANE.dShare
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      mov [xbx].NEO_PANE.dShare, NDK_WHOLE/2
      OCall xsi.Update
    .endif
  .endif
  .if edi != [xbx].NEO_PANE.dShare
    OCall xsi.SendDockNotify, NDKN_CHANGED, 0, 0, 0     ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PlaceCross
; Purpose:    Show the markers in the middle of pHover.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.PlaceCross, uses xbx xsi
  local Rct:RECT, MarkSize:POINT

  SetObject xsi
  mov xbx, [xsi].pMarkCross
  mov xcx, [xsi].pHover
  .if xcx != NULL && [xcx].NEO_PANE.hFrame == 0
    CloneRect Rct, [xcx].NEO_PANE.Rct, xax
    invoke MapWindowPoints, [xsi].hWnd, 0, addr Rct, 2
    OCall xbx::NeoDockMark.GetIdealSize, addr MarkSize
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, MarkSize.x
    sar eax, 1
    mov Rct.left, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, MarkSize.y
    sar eax, 1
    mov Rct.top, eax
    OCall xbx::NeoDockMark.Place, Rct.left, Rct.top, MarkSize.x, MarkSize.y
  .else
    invoke ShowWindow, [xbx].$Obj(NeoDockMark).hWnd, SW_HIDE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PlaceOpen
; Purpose:    Arrange the open hidden pane above the others.
; Arguments:  None.
; Return:     Nothing.


Method NeoDock.PlaceOpen, uses xbx xdi xsi
  local Rct:RECT, sdRoom:SDWORD

  SetObject xsi
  mov xbx, [xsi].pOpen
  .if xbx != NULL
    CloneRect Rct, [xsi].DockRect, xax
    mov edi, $32($OCall(xsi.Scale, [xbx].NEO_PANE.sdExtent))
    mov eax, Rct.right
    sub eax, Rct.left
    .if [xbx].NEO_PANE.dSide == NDKW_TOP || [xbx].NEO_PANE.dSide == NDKW_BOTTOM
      mov eax, Rct.bottom
      sub eax, Rct.top
    .endif
    mov sdRoom, eax
    OCall xsi.Scale, NDK_REST
    sub sdRoom, eax
    .if SDWORD ptr edi > sdRoom
      mov edi, sdRoom
    .endif
    .if SDWORD ptr edi < 0
      xor edi, edi
    .endif
    .if [xbx].NEO_PANE.dSide == NDKW_LEFT
      add edi, Rct.left
      mov Rct.right, edi
    .elseif [xbx].NEO_PANE.dSide == NDKW_RIGHT
      neg edi
      add edi, Rct.right
      mov Rct.left, edi
    .elseif [xbx].NEO_PANE.dSide == NDKW_TOP
      add edi, Rct.top
      mov Rct.bottom, edi
    .else
      neg edi
      add edi, Rct.bottom
      mov Rct.top, edi
    .endif
    mov eax, Rct.left
    sub Rct.right, eax
    mov eax, Rct.top
    sub Rct.bottom, eax
    invoke SetWindowPos, [xbx].NEO_PANE.hFrame, HWND_TOP, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                         SWP_NOACTIVATE or SWP_SHOWWINDOW
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.PlacePane
; Purpose:    Arrange a pane and everything in it.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: -> RECT in client coordinates.
; Return:     Nothing.

Method NeoDock.PlacePane, uses xbx xdi xsi, pPane:PNEO_PANE, pRect:PRECT
  local Part:RECT, sdSpace:SDWORD, sdFirst:SDWORD, sdGap:SDWORD, sdSmall:SDWORD, sdRow:SDWORD
  local sdWidth:SDWORD, sdHeight:SDWORD, hWindow:HWND

  SetObject xsi
  mov xbx, pPane
  mov xdi, pRect
  assume xbx:PNEO_PANE
  CloneRect [xbx].Rct, RECT ptr [xdi], xax
  CloneRect Part, RECT ptr [xdi], xax
  mov eax, Part.right
  sub eax, Part.left
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov sdWidth, eax
  mov eax, Part.bottom
  sub eax, Part.top
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov sdHeight, eax

  .if [xbx].dKind == NPK_TABS
    mov sdRow, $32($OCall(xsi.GetRowHeight, xbx))
    .if SDWORD ptr eax > sdHeight
      m2m sdRow, sdHeight, eax
    .endif
    mov edi, SWP_SHOWWINDOW
    .if [xbx].hFrame != 0 && [xbx].dSide == 0
      invoke SendMessage, [xbx].hTabs, TCM_GETITEMCOUNT, 0, 0
      .if eax < 2                                       ;The caption shows the text
        m2z sdRow
        mov edi, SWP_HIDEWINDOW
      .endif
    .endif
    or edi, SWP_NOZORDER or SWP_NOACTIVATE
    invoke SetWindowPos, [xbx].hTabs, NULL, Part.left, Part.top, sdWidth, sdRow, edi
    mov hWindow, $OCall(xsi.GetSelected, xbx)
    .if xax != 0
      mov eax, sdRow
      add Part.top, eax
      sub sdHeight, eax
      invoke SetWindowPos, hWindow, NULL, Part.left, Part.top, sdWidth, sdHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
    .endif
  .else
    mov sdGap, $32($OCall(xsi.GetGap))
    mov sdSmall, $32($OCall(xsi.Scale, NDK_SMALL))
    m2m sdSpace, sdWidth, eax
    .if [xbx].dKind == NPK_VERT
      m2m sdSpace, sdHeight, eax
    .endif
    mov eax, sdSpace
    sub eax, sdGap
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdSpace, eax
    mov sdFirst, $32($invoke(MulDiv, sdSpace, [xbx].dShare, NDK_WHOLE))
    ;Not too small, as long as there is space for both
    mov ecx, sdSmall
    add ecx, ecx
    .if SDWORD ptr ecx <= sdSpace
      mov eax, sdFirst
      .if SDWORD ptr eax < sdSmall
        mov eax, sdSmall
      .endif
      mov ecx, sdSpace
      sub ecx, sdSmall
      .if SDWORD ptr eax > ecx
        mov eax, ecx
      .endif
      mov sdFirst, eax
    .endif
    .if [xbx].dKind == NPK_HORZ
      mov eax, Part.left
      add eax, sdFirst
      mov Part.right, eax
      OCall xsi.PlacePane, [xbx].pFirst, addr Part
      mov eax, Part.right
      add eax, sdGap
      mov Part.left, eax
      m2m Part.right, [xbx].Rct.right, eax
    .else
      mov eax, Part.top
      add eax, sdFirst
      mov Part.bottom, eax
      OCall xsi.PlacePane, [xbx].pFirst, addr Part
      mov eax, Part.bottom
      add eax, sdGap
      mov Part.top, eax
      m2m Part.bottom, [xbx].Rct.bottom, eax
    .endif
    OCall xsi.PlacePane, [xbx].pSecond, addr Part
  .endif
  assume xbx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.ReadLoose
; Purpose:    Read a floating window (F, x, y, width, height) or a hidden pane (L, T, R or B, size)
;             of a layout.
; Arguments:  Arg1: -> Variable with the position in the text, it is changed.
; Return:     eax = 1 if it was made, 2 if none of its windows is there, 0 at the end.


Method NeoDock.ReadLoose, uses xbx xdi xsi, pPosition:POINTER
  local sdValues[4]:SDWORD, dSide:DWORD, Rct:RECT, hWindow:HWND

  SetObject xsi
  mov xbx, pPosition
  mov xdi, [xbx]
  mov dSide, NDKW_LEFT
  movzx eax, CHR ptr [xdi]
  .while dSide <= NDKW_BOTTOM
    lea xcx, NeoDockSides
    mov edx, dSide
    movzx edx, CHR ptr [xcx + sizeof(CHR)*xdx]
    .break .if eax == edx
    inc dSide
  .endw
  .if dSide > NDKW_BOTTOM
    .if eax != "F"
      xor eax, eax
      ExitMethod
    .endif
    m2z dSide
  .endif
  add xdi, sizeof(CHR)
  invoke MemZero, addr sdValues, sizeof sdValues
  xor ebx, ebx
  .while ebx < 4
    xor ecx, ecx
    xor edx, edx
    .if CHR ptr [xdi] == "-"
      inc edx
      add xdi, sizeof(CHR)
    .endif
    .while CHR ptr [xdi] >= "0" && CHR ptr [xdi] <= "9"
      imul ecx, ecx, 10
      movzx eax, CHR ptr [xdi]
      lea ecx, [ecx + eax - "0"]
      add xdi, sizeof(CHR)
    .endw
    .if edx != 0
      neg ecx
    .endif
    mov sdValues[4*xbx], ecx
    inc ebx
    .break .if CHR ptr [xdi] != ","
    add xdi, sizeof(CHR)
  .endw
  mov xbx, pPosition
  mov [xbx], xdi
  .if CHR ptr [xdi] != "["
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, $OCall(xsi.ReadPane, xbx, 0)
  .if xdi == NULL
    mov eax, 2
    ExitMethod
  .endif

  .if dSide != 0
    mov eax, sdValues[0]
    .if SDWORD ptr eax < NDK_SMALL
      mov eax, NDK_SMALL
    .endif
    mov [xdi].NEO_PANE.sdExtent, eax
    OCall xsi.MakeFrame, xdi, dSide, NULL
  .else
    mov eax, sdValues[0]
    mov ecx, sdValues[4]
    mov Rct.left, eax
    mov Rct.top, ecx
    add eax, sdValues[8]
    add ecx, sdValues[12]
    mov Rct.right, eax
    mov Rct.bottom, ecx
    ;The monitor can be missing now, or the numbers are wrong
    invoke MonitorFromRect, addr Rct, MONITOR_DEFAULTTONULL
    .if xax == 0 || SDWORD ptr sdValues[8] <= 0 || SDWORD ptr sdValues[12] <= 0
      OCall xsi.GetFloatRect, NULL, addr Rct
    .endif
    OCall xsi.MakeFrame, xdi, 0, addr Rct
    mov hWindow, $OCall(xsi.GetSelected, xdi)
    invoke SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0
    OCall xsi.Select, xdi, eax                          ;Title of the window
    invoke SendMessage, [xsi].hWnd, NDFM_LAYOUT, [xdi].NEO_PANE.hFrame, 0
    invoke ShowWindow, [xdi].NEO_PANE.hFrame, SW_SHOWNA
  .endif
  mov eax, 1
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.ReadPane
; Purpose:    Read a pane of a layout: H or V, share, two panes, or [ID,*ID]. The windows are moved
;             from their old panes.
; Arguments:  Arg1: -> Variable with the position in the text, it is changed.
;             Arg2: Level.
; Return:     xax -> NEO_PANE or NULL if there is no known window in it.

Method NeoDock.ReadPane, uses xbx xdi xsi, pPosition:POINTER, dLevel:DWORD
  local dKind:DWORD, dNumber:DWORD, pOne:PNEO_PANE, pTwo:PNEO_PANE, dSelected:DWORD, dMark:DWORD
  local dIndex:DWORD, dNext:DWORD, dDigits:DWORD

  SetObject xsi
  mov xbx, pPosition
  mov xdi, [xbx]
  .if dLevel >= NDK_LEVELS
    xor eax, eax
    ExitMethod
  .endif
  m2z pOne
  .if CHR ptr [xdi] == "H" || CHR ptr [xdi] == "V"
    mov dKind, NPK_HORZ
    .if CHR ptr [xdi] == "V"
      mov dKind, NPK_VERT
    .endif
    add xdi, sizeof(CHR)
    xor ecx, ecx
    .while CHR ptr [xdi] >= "0" && CHR ptr [xdi] <= "9"
      imul ecx, ecx, 10
      movzx eax, CHR ptr [xdi]
      sub eax, "0"
      add ecx, eax
      add xdi, sizeof(CHR)
      .if ecx > NDK_WHOLE
        mov ecx, NDK_WHOLE
      .endif
    .endw
    mov dNumber, ecx
    mov [xbx], xdi
    inc dLevel
    mov pOne, $OCall(xsi.ReadPane, xbx, dLevel)
    mov pTwo, $OCall(xsi.ReadPane, xbx, dLevel)
    .if pOne != NULL && pTwo != NULL
      OCall xsi.NewPane, dKind
      .if xax != NULL
        m2m [xax].NEO_PANE.dShare, dNumber, ecx
        mov xcx, pOne
        mov xdx, pTwo
        mov [xax].NEO_PANE.pFirst, xcx
        mov [xax].NEO_PANE.pSecond, xdx
        mov [xcx].NEO_PANE.pParent, xax
        mov [xdx].NEO_PANE.pParent, xax
      .endif
      ExitMethod
    .elseif pOne == NULL
      m2m pOne, pTwo, xax
    .endif

  .elseif CHR ptr [xdi] == "["
    add xdi, sizeof(CHR)
    m2z dSelected
    m2z dNext
    .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != "]"
      m2z dMark
      .if CHR ptr [xdi] == "*"
        mov dMark, TRUE
        add xdi, sizeof(CHR)
      .endif
      xor ecx, ecx
      m2z dDigits
      .while CHR ptr [xdi] >= "0" && CHR ptr [xdi] <= "9"
        imul ecx, ecx, 10
        movzx eax, CHR ptr [xdi]
        sub eax, "0"
        add ecx, eax
        add xdi, sizeof(CHR)
        inc dDigits
      .endw
      .if dDigits != 0
        mov dNumber, ecx
        OCall xsi.FindID, dNumber, addr dIndex
        .if xax != NULL
          mov xbx, xax
          .if pOne == NULL
            mov pOne, $OCall(xsi.NewPane, NPK_TABS)
          .endif
          .if pOne != NULL
            OCall xsi.MoveTab, xbx, dIndex, pOne
            .if dMark != FALSE
              m2m dSelected, dNext, eax
            .endif
            inc dNext
          .endif
        .endif
      .else
        .break .if CHR ptr [xdi] != ","                 ;Not a layout
      .endif
      .if CHR ptr [xdi] == ","
        add xdi, sizeof(CHR)
      .endif
    .endw
    .if CHR ptr [xdi] == "]"
      add xdi, sizeof(CHR)
    .endif
    mov xbx, pPosition
    mov [xbx], xdi
    .if pOne != NULL
      OCall xsi.Select, pOne, dSelected
    .endif
  .endif
  mov xax, pOne
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.RemoveWindow
; Purpose:    Remove a window. It gets hidden and stays a child of the dock.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = TRUE if succeeded.

Method NeoDock.RemoveWindow, uses xbx xdi xsi, hWindow:HWND
  local dIndex:DWORD, dCount:DWORD, dSelected:DWORD

  SetObject xsi
  mov xdi, $OCall(xsi.FindChild, hWindow, addr dIndex)
  .if xdi == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov dSelected, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0))
  .if [xsi].dGone == FALSE
    invoke ShowWindow, hWindow, SW_HIDE
    invoke GetParent, hWindow
    .if xax != [xsi].hWnd
      invoke SetParent, hWindow, [xsi].hWnd             ;The frame can be destroyed
    .endif
  .endif
  invoke SendMessage, [xdi].NEO_PANE.hTabs, TCM_DELETEITEM, dIndex, 0
  mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
  .if eax == 0
    OCall xsi.DeletePane, xdi
  .else
    mov ebx, dSelected
    .if ebx > dIndex || ebx == dCount
      dec ebx
    .endif
    OCall xsi.Select, xdi, ebx
  .endif
  OCall xsi.Update
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.SaveLayout
; Purpose:    Write the layout as a text: a splitter is H or V, the share of the first pane and
;             both panes; a pane is [ID,*ID], the star is the selected one.
; Arguments:  Arg1: -> Buffer or NULL.
;             Arg2: Number of characters in the buffer.
; Return:     eax = Number of characters without the zero.

Method NeoDock.SaveLayout, uses xbx xdi xsi, pBuffer:PSTRING, dChars:DWORD
  local Output:NEO_DOCK_OUT, cText[64]:CHR, Rct:RECT, dSide:DWORD

  SetObject xsi
  m2m Output.pPos, pBuffer, xax
  m2z Output.dCount
  mov ecx, dChars
  .if xax == NULL
    xor ecx, ecx
  .endif
  .if ecx != 0
    mov CHR ptr [xax], 0
    dec ecx
  .endif
  mov Output.dRoom, ecx
  .if [xsi].pRoot != NULL
    OCall xsi.SavePane, [xsi].pRoot, addr Output
  .endif
  ;Floating windows and hidden panes
  xor ebx, ebx
  .while ebx < [xsi].Panes.dCount
    mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, ebx)
    .if [xdi].NEO_PANE.hFrame != 0
      .if [xdi].NEO_PANE.dSide == 0
        invoke GetWindowRect, [xdi].NEO_PANE.hFrame, addr Rct
        mov eax, Rct.left
        sub Rct.right, eax
        mov eax, Rct.top
        sub Rct.bottom, eax
        invoke wsprintf, addr cText, $OfsCStr("F%i,%i,%i,%i"), Rct.left, Rct.top, Rct.right, Rct.bottom
      .else
        mov eax, [xdi].NEO_PANE.dSide
        lea xcx, NeoDockSides
        movzx eax, CHR ptr [xcx + sizeof(CHR)*xax]
        mov dSide, eax
        invoke wsprintf, addr cText, $OfsCStr("%c%i"), dSide, [xdi].NEO_PANE.sdExtent
      .endif
      invoke NeoDockWrite, addr Output, addr cText
      OCall xsi.SavePane, xdi, addr Output
    .endif
    inc ebx
  .endw
  mov eax, Output.dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.SavePane
; Purpose:    Write a pane.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: -> NEO_DOCK_OUT.
; Return:     Nothing.

Method NeoDock.SavePane, uses xbx xdi xsi, pPane:PNEO_PANE, pOut:POINTER
  local cText[32]:CHR, dCount:DWORD, dSelected:DWORD, dID:DWORD

  SetObject xsi
  mov xdi, pPane
  .if [xdi].NEO_PANE.dKind == NPK_TABS
    invoke NeoDockWrite, pOut, $OfsCStr("[")
    mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
    mov dSelected, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETCURSEL, 0, 0))
    xor ebx, ebx
    .while ebx < dCount
      .if ebx != 0
        invoke NeoDockWrite, pOut, $OfsCStr(",")
      .endif
      .if ebx == dSelected
        invoke NeoDockWrite, pOut, $OfsCStr("*")
      .endif
      OCall xsi.GetWindowAt, xdi, ebx
      mov dID, $32($invoke(GetDlgCtrlID, xax))
      invoke wsprintf, addr cText, $OfsCStr("%u"), dID
      invoke NeoDockWrite, pOut, addr cText
      inc ebx
    .endw
    invoke NeoDockWrite, pOut, $OfsCStr("]")
  .else
    .if [xdi].NEO_PANE.dKind == NPK_HORZ
      invoke NeoDockWrite, pOut, $OfsCStr("H")
    .else
      invoke NeoDockWrite, pOut, $OfsCStr("V")
    .endif
    invoke wsprintf, addr cText, $OfsCStr("%u"), [xdi].NEO_PANE.dShare
    invoke NeoDockWrite, pOut, addr cText
    OCall xsi.SavePane, [xdi].NEO_PANE.pFirst, pOut
    OCall xsi.SavePane, [xdi].NEO_PANE.pSecond, pOut
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Select
; Purpose:    Select a tab and show its window. The others of the pane are hidden.
; Arguments:  Arg1: -> NEO_PANE.
;             Arg2: Index of the tab.
; Return:     Nothing.

Method NeoDock.Select, uses xbx xdi xsi, pPane:PNEO_PANE, dIndex:DWORD
  local dCount:DWORD, hNew:HWND, hOther:HWND, hFocusWnd:HWND, dFocus:DWORD, Rct:RECT, cText[260]:CHR

  SetObject xsi
  mov xdi, pPane
  invoke SendMessage, [xdi].NEO_PANE.hTabs, TCM_SETCURSEL, dIndex, 0
  mov hNew, $OCall(xsi.GetWindowAt, xdi, dIndex)
  .if [xsi].dLocked == 0
    CloneRect Rct, [xdi].NEO_PANE.Rct, xax
    .if Rct.right != 0
      OCall xsi.PlacePane, xdi, addr Rct                ;Shows the new one
    .endif
  .endif
  .if [xdi].NEO_PANE.hFrame != 0
    OCall xsi.GetTabText, xdi, dIndex, addr cText, lengthof cText
    invoke SetWindowText, [xdi].NEO_PANE.hFrame, addr cText
  .endif
  mov hFocusWnd, $invoke(GetFocus)
  m2z dFocus
  mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
  xor ebx, ebx
  .while ebx < dCount
    .if ebx != dIndex
      mov hOther, $OCall(xsi.GetWindowAt, xdi, ebx)
      .if xax == hFocusWnd
        mov dFocus, TRUE
      .elseif hFocusWnd != 0
        invoke IsChild, hOther, hFocusWnd
        or dFocus, eax
      .endif
      invoke ShowWindow, hOther, SW_HIDE
    .endif
    inc ebx
  .endw
  .if dFocus != FALSE && [xsi].dLocked == 0
    invoke SetFocus, hNew
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.SendDockNotify
; Purpose:    Send a notification to the parent.
; Arguments:  Arg1: NDKN_xxx.
;             Arg2: Window HANDLE.
;             Arg3: Window HANDLE of the target.
;             Arg4: NDKW_xxx.
; Return:     eax = Result of the parent. The object can be destroyed.

Method NeoDock.SendDockNotify,, dCode:DWORD, hWindow:HWND, hGoal:HWND, dWhere:DWORD
  local Info:NEO_DOCK_NOTIFY

  m2m Info.hWindow, hWindow, xax
  m2m Info.hTarget, hGoal, xax
  m2m Info.dWhere, dWhere, eax
  SetObject xcx
  OCall xcx.SendNotify, addr Info, dCode
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.ShowMarks
; Purpose:    Create the marks for dragging, if they are not there yet.
; Arguments:  Arg1: -> NEO_PANE that is dragged.
;             Arg2: Index of the tab.
; Return:     eax = TRUE if they are there.


Method NeoDock.ShowMarks, uses xdi xsi, pPane:PNEO_PANE, dIndex:DWORD
  local cText[128]:CHR

  SetObject xsi
  m2m [xsi].pSource, pPane, xax
  .if [xsi].pMarkArea == NULL
    mov [xsi].pMarkArea, $OCall(xsi.NewMark, NDMK_AREA, NDK_ALPHA)
    mov [xsi].pMarkCross, $OCall(xsi.NewMark, NDMK_MARKERS, 255)
    mov [xsi].pMarkLabel, $OCall(xsi.NewMark, NDMK_LABEL, 230)
    .if xax != NULL
      mov xdi, xax
      OCall xsi.GetTabText, pPane, dIndex, addr cText, lengthof cText
      invoke SetWindowText, [xdi].$Obj(NeoDockMark).hWnd, addr cText
    .endif
  .endif
  .if [xsi].pMarkArea == NULL || [xsi].pMarkCross == NULL || [xsi].pMarkLabel == NULL
    OCall xsi.HideMarks
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.ShowMenu
; Purpose:    Show the menu of a tab and do what is chosen.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: X position in screen coordinates.
;             Arg3: Y position in screen coordinates.
; Return:     Nothing. The object can be destroyed.

Method NeoDock.ShowMenu, uses xbx xdi xsi, hWindow:HWND, sdX:SDWORD, sdY:SDWORD
  local hList:HMENU, Place:NEO_DOCK_PLACE, dIndex:DWORD, dCount:DWORD, hControl:HWND, dFlags:DWORD, dState:DWORD
  local hNext:HWND, dSizeFlags:DWORD, dNextFlags:DWORD

  SetObject xsi
  mov xdi, $OCall(xsi.FindChild, hWindow, addr dIndex)
  .if xdi == NULL
    ExitMethod
  .endif
  m2m hControl, [xsi].hWnd, xax
  mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
  mov dState, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, NDTM_GETSTATE, dIndex, 0))
  mov hList, $invoke(CreatePopupMenu)
  mov dSizeFlags, MF_STRING
  .if [xdi].NEO_PANE.pParent == NULL                    ;Alone, floating or hidden
    or dSizeFlags, MF_GRAYED
  .endif
  mov dNextFlags, MF_STRING
  .if [xsi].Panes.dCount == 1
    or dNextFlags, MF_GRAYED
  .endif
  .ifBitClr [xsi].dStyle, NDKS_FIXED
    mov dFlags, MF_STRING
    .if dCount == 1 && xdi == [xsi].pRoot
      or dFlags, MF_GRAYED
    .endif
    invoke AppendMenu, hList, dFlags, NDKC_MOVE + NDKW_LEFT, $OfsCStr("Move to the &left")
    invoke AppendMenu, hList, dFlags, NDKC_MOVE + NDKW_RIGHT, $OfsCStr("Move to the &right")
    invoke AppendMenu, hList, dFlags, NDKC_MOVE + NDKW_TOP, $OfsCStr("Move to the &top")
    invoke AppendMenu, hList, dFlags, NDKC_MOVE + NDKW_BOTTOM, $OfsCStr("Move to the &bottom")
    invoke AppendMenu, hList, dNextFlags, NDKC_NEXT, $OfsCStr("Move to the &next pane")
    .if [xdi].NEO_PANE.hFrame != 0
      invoke AppendMenu, hList, MF_STRING, NDKC_DOCK, $OfsCStr("&Dock again")
    .endif
    .if !([xsi].dStyle & NDKS_NOFLOAT) && ([xdi].NEO_PANE.hFrame == 0 || [xdi].NEO_PANE.dSide != 0)
      invoke AppendMenu, hList, MF_STRING, NDKC_FLOAT, $OfsCStr("&Floating window")
    .endif
    .if !([xsi].dStyle & NDKS_NOHIDE)
      mov eax, MF_STRING
      .if [xdi].NEO_PANE.dSide != 0
        or eax, MF_CHECKED
      .endif
      invoke AppendMenu, hList, eax, NDKC_HIDE, $OfsCStr("Hide &automatically")
    .endif
    invoke AppendMenu, hList, MF_SEPARATOR, 0, NULL
  .endif
  invoke AppendMenu, hList, dSizeFlags, NDKC_SIZE, $OfsCStr("&Size with the arrow keys")
  mov dFlags, MF_STRING
  .ifBitSet dState, NDTI_NOCLOSE
    or dFlags, MF_GRAYED
  .endif
  invoke AppendMenu, hList, dFlags, NDKC_CLOSE, $OfsCStr("&Close")
  DCall hControl::NeoPopupMenu.Track, [xsi].pTheme, hList, sdX, sdY
  mov ebx, eax
  and ebx, 0FFFFh
  invoke DestroyMenu, hList
  invoke IsWindow, hControl
  .if eax == FALSE || ebx == 0
    ExitMethod
  .endif
  mov xdi, $OCall(xsi.FindChild, hWindow, addr dIndex)
  .if xdi == NULL
    ExitMethod
  .endif

  .if ebx == NDKC_CLOSE
    invoke SendMessage, [xdi].NEO_PANE.hTabs, NDTM_CLOSETAB, dIndex, 0
  .elseif ebx == NDKC_DOCK
    OCall xsi.DockPane, xdi                             ;Last call, it can destroy the object
  .elseif ebx == NDKC_HIDE
    xor eax, eax
    .if [xdi].NEO_PANE.dSide == 0
      inc eax
    .endif
    OCall xsi.AutoHide, hWindow, eax
    OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, 0 ;Last call, it can destroy the object
  .elseif ebx == NDKC_SIZE
    invoke SetFocus, [xsi].hWnd
    mov [xsi].pSizePane, xdi
    OCall xsi.Invalidate
  .else
    invoke MemZero, addr Place, sizeof(NEO_DOCK_PLACE)
    .if ebx == NDKC_NEXT
      ;The next pane with tabs in the collection
      m2z hNext
      mov ebx, $32($OCall([xsi].Panes::DataCollection.IndexOf, xdi))
      .while hNext == 0
        inc ebx
        .if ebx >= [xsi].Panes.dCount
          xor ebx, ebx
        .endif
        OCall [xsi].Panes::DataCollection.ItemAt, ebx
        .if [xax].NEO_PANE.dKind == NPK_TABS
          .break .if xax == xdi
          mov hNext, $OCall(xsi.GetSelected, xax)
        .endif
      .endw
      m2m Place.hTarget, hNext, xax
    .elseif ebx == NDKC_FLOAT
      mov Place.dWhere, NDKW_FLOAT
    .else
      sub ebx, NDKC_MOVE
      mov Place.dWhere, ebx
      ;Beside its own pane, if there are other tabs, otherwise beside everything
      .if dCount > 1 && [xdi].NEO_PANE.hFrame == 0
        m2m Place.hTarget, hWindow, xax
      .endif
    .endif
    OCall xsi.MoveWindow, hWindow, addr Place
    .if eax != FALSE
      invoke SetFocus, hWindow
      OCall xsi.SendDockNotify, NDKN_CHANGED, hWindow, 0, Place.dWhere ;Last call
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.ShowWindow
; Purpose:    Select the tab of a window.
; Arguments:  Arg1: Window HANDLE.
; Return:     eax = TRUE if succeeded.

Method NeoDock.ShowWindow, uses xbx xdi xsi, hWindow:HWND
  local dIndex:DWORD

  SetObject xsi
  xor ebx, ebx
  OCall xsi.FindChild, hWindow, addr dIndex
  .if xax != NULL
    mov xdi, xax
    OCall xsi.Select, xdi, dIndex
    .if [xdi].NEO_PANE.dSide != 0
      OCall xsi.OpenPane, xdi, FALSE
    .elseif [xdi].NEO_PANE.hFrame != 0
      invoke SetWindowPos, [xdi].NEO_PANE.hFrame, HWND_TOP, 0, 0, 0, 0, \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
    .endif
    inc ebx
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDockClass, $MethodAddr(NeoDock.WndProc)
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.Update
; Purpose:    Arrange and paint everything.
; Arguments:  None.
; Return:     Nothing.

Method NeoDock.Update, uses xsi
  SetObject xsi
  .if [xsi].dLocked == 0
    OCall xsi.UpdateBars
    OCall xsi.Layout
    OCall xsi.Invalidate
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.UpdateBars
; Purpose:    Show the labels of all hidden panes.
; Arguments:  None.
; Return:     Nothing.


Method NeoDock.UpdateBars, uses xbx xdi xsi
  local dSide:DWORD, dPane:DWORD, dCount:DWORD, pBar:$ObjPtr(NeoDockBar), pPane:PNEO_PANE, dLabels:DWORD
  local cText[NEO_DBAR_TEXT]:CHR, hWindow:HWND

  SetObject xsi
  mov dSide, NDKW_LEFT
  .while dSide <= NDKW_BOTTOM
    m2z pBar
    m2z dLabels
    mov eax, dSide
    mov xbx, [xsi].hBars[sizeof(HWND)*xax]
    .if xbx != 0
      mov pBar, $invoke(GetWindowLongPtr, xbx, GWLP_USERDATA)
      mov xcx, xax
      OCall xcx::NeoDockBar.Clear
    .endif
    m2z dPane
    .while TRUE
      mov eax, dPane
      .break .if eax >= [xsi].Panes.dCount
      mov xdi, $OCall([xsi].Panes::DataCollection.ItemAt, eax)
      mov eax, dSide
      .if [xdi].NEO_PANE.hFrame != 0 && [xdi].NEO_PANE.dSide == eax
        mov pPane, xdi
        .if pBar == NULL
          invoke CreateWindowEx, 0, offset szNeoDockBarClass, NULL, \
                                 WS_CHILD or WS_TABSTOP or WS_CLIPSIBLINGS, \
                                 0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
          .break .if xax == 0
          mov xbx, xax
          mov eax, dSide
          mov [xsi].hBars[sizeof(HWND)*xax], xbx
          mov pBar, $invoke(GetWindowLongPtr, xbx, GWLP_USERDATA)
          mov xcx, xax
          m2m [xcx].$Obj(NeoDockBar).dSide, dSide, eax
          OCall xcx::NeoDockBar.SetTheme, [xsi].pTheme
        .endif
        mov dCount, $32($invoke(SendMessage, [xdi].NEO_PANE.hTabs, TCM_GETITEMCOUNT, 0, 0))
        xor edi, edi
        .while edi < dCount
          OCall xsi.GetTabText, pPane, edi, addr cText, lengthof cText
          mov hWindow, $OCall(xsi.GetWindowAt, pPane, edi)
          mov xcx, pBar
          OCall xcx::NeoDockBar.AddLabel, hWindow, addr cText
          inc dLabels
          inc edi
        .endw
      .endif
      inc dPane
    .endw
    .if pBar != NULL
      mov xcx, pBar
      OCall xcx::NeoDockBar.Layout
      mov eax, SW_HIDE
      .if dLabels != 0
        mov eax, SW_SHOWNA
      .endif
      invoke ShowWindow, xbx, eax
    .endif
    inc dSide
  .endw
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.UpdateMarks
; Purpose:    Show the marks for pHover, pTarget and dTarget.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position in screen coordinates.
; Return:     Nothing.

Method NeoDock.UpdateMarks, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, MarkSize:POINT, sdOffset:SDWORD

  SetObject xsi
  ;Area
  mov xbx, [xsi].pMarkArea
  .if [xsi].dTarget != -1
    OCall xsi.GetTargetRect, addr Rct
    mov eax, Rct.left
    sub Rct.right, eax
    mov eax, Rct.top
    sub Rct.bottom, eax
    OCall xbx::NeoDockMark.Place, Rct.left, Rct.top, Rct.right, Rct.bottom
  .else
    invoke ShowWindow, [xbx].$Obj(NeoDockMark).hWnd, SW_HIDE
  .endif

  ;Cross
  OCall xsi.PlaceCross
  mov xbx, [xsi].pMarkCross
  mov eax, -1
  mov xcx, [xsi].pTarget
  .if xcx != NULL && xcx == [xsi].pHover
    mov eax, [xsi].dTarget
  .endif
  OCall xbx::NeoDockMark.SetHot, eax

  ;Label beside the mouse
  mov xbx, [xsi].pMarkLabel
  .if [xsi].dWhole != FALSE
    invoke ShowWindow, [xbx].$Obj(NeoDockMark).hWnd, SW_HIDE
    ExitMethod
  .endif
  OCall xbx::NeoDockMark.GetIdealSize, addr MarkSize
  mov sdOffset, $32($OCall(xsi.Scale, 14))
  add sdX, eax
  add sdY, eax
  OCall xbx::NeoDockMark.Place, sdX, sdY, MarkSize.x, MarkSize.y
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDock.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE. Messages of the windows go to the
;             parent.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDock.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov eax, uMsg
  .if eax == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDockID
  .elseif eax == WM_COMMAND || eax == WM_DRAWITEM || eax == WM_MEASUREITEM || eax == WM_COMPAREITEM || \
          eax == WM_DELETEITEM || eax == WM_HSCROLL || eax == WM_VSCROLL || \
          (eax >= WM_CTLCOLORMSGBOX && eax <= WM_CTLCOLORSTATIC)
    invoke GetParent, pSelf
    mov xcx, xax
    invoke SendMessage, xcx, uMsg, wParam, lParam
    ExitMethod
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
