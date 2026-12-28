; ==================================================================================================
; Title:      NeoPages.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPages objects: one of several pages is visible.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPagesClass, "OAC_NeoPages"
else
  externdef szNeoPagesClass:CHR                         ;Defined in the object library
endif

DEF_NEOPAGES          textequ <DEF_NEOCONTROL>

;Messages
NPM_ADDPAGE           equ   WM_USER + 210               ;lParam -> Resource name. Returns index or -1
NPM_GETCOUNT          equ   WM_USER + 211
NPM_GETCURSEL         equ   WM_USER + 212               ;Returns index or -1
NPM_SETCURSEL         equ   WM_USER + 213               ;wParam = index. Returns TRUE or FALSE
NPM_GETPAGE           equ   WM_USER + 214               ;wParam = index. Returns HWND

;Notifications, WM_NOTIFY with NMNEOPAGES
NPN_CHANGING          equ   -2101                       ;Return TRUE to keep the old page
NPN_CHANGED           equ   -2102

;Style
NPS_SLIDE             equ   0001h                       ;The pages slide to the side

NMNEOPAGES struct
  hdr         NMHDR     {}
  sdOld       SDWORD    ?                               ;Index, -1 = none
  sdNew       SDWORD    ?
NMNEOPAGES ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoPages
; Purpose:    Implement an area that shows one of several pages, e.g. for a settings window, a wizard or
;             the pages below a NeoTab.
; Notes:      - Each page is an own dialog resource, any resource editor can edit it. Only size and controls
;               of the resource are used, see NeoPage. Give it the size of the area.
;             - AddPage adds a page, the first one is shown at once. All pages exist from then on, so the
;               values of their controls can be read and set at any time.
;             - Select shows a page, StepPage the next or the previous one. Before a change the parent gets
;               NPN_CHANGING and can refuse it, e.g. if a value is wrong, then NPN_CHANGED.
;             - WM_COMMAND, WM_NOTIFY, WM_HSCROLL and WM_VSCROLL of the controls go to the parent of
;               NeoPages. The control IDs of all pages should be different.
;             - NPS_SLIDE: the new page moves in from the right side if it is behind the old one, otherwise from
;               the left side, in 200 ms. Not if animations are switched off in Windows.
;             - GetControl returns the object of a control on any page, GetCtlWnd its window HANDLE.
;             - With a NeoTab: call Select with TCM_GETCURSEL when TCN_SELCHANGE comes. With NeoButton as
;               navigation: BS_AUTORADIOBUTTON, BS_PUSHLIKE, BS_FLAT and BS_LEFT, call Select when
;               WM_COMMAND comes.
;             - Tab, arrow keys and access keys work in the visible page if the message loop calls
;               IsDialogMessage, like in NeoDialog.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoPages", 0, x, y, w, h

Object NeoPages, NeoPagesID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Layout
  RedefineMethod    PartAt,         SDWORD, SDWORD
  VirtualMethod     AddPage,        PSTRING
  VirtualMethod     GetControl,     DWORD
  VirtualMethod     GetCtlWnd,      DWORD
  VirtualMethod     GetPage,        DWORD
  VirtualMethod     Select,         DWORD
  VirtualMethod     StepPage,       SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineMethod    OnCreate,       WPARAM, LPARAM
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnHScroll,      WM_HSCROLL
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnVScroll,      WM_VSCROLL
  VirtualEvent      OnPageAdd,      NPM_ADDPAGE
  VirtualEvent      OnPageCount,    NPM_GETCOUNT
  VirtualEvent      OnPageGet,      NPM_GETPAGE
  VirtualEvent      OnPageGetSel,   NPM_GETCURSEL
  VirtualEvent      OnPageSetSel,   NPM_SETCURSEL
  VirtualEvent      OnPageTimer,    WM_TIMER

  Private
  StaticMethod      EndSlide
  PrivateEnd

  DefineVariable    pPages,         $ObjPtr(Collection), NULL ;NeoPage objects
  DefineVariable    sdSelected,     SDWORD,     -1
  DefineVariable    hSlideOld,      HWND,       0       ;Page that leaves, 0 = nothing moves
  DefineVariable    hSlideNew,      HWND,       0
  DefineVariable    dSlideStart,    DWORD,      0       ;[ms]
  DefineVariable    sdSlideDir,     SDWORD,     1       ;1 = to the left, -1 = to the right

  RedefineVariable  pClassName,     offset szNeoPagesClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_PAGES_TIMER       equ   1
NEO_PAGES_TIME        equ   200                         ;[ms]

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.AddPage
; Purpose:    Add a page.
; Arguments:  Arg1: -> Name of a dialog resource or MAKEINTRESOURCE value.
; Return:     eax = Index or -1 if it failed.

Method NeoPages.AddPage, uses xbx xdi xsi, pResName:PSTRING
  SetObject xsi
  mov ebx, -1
  .if [xsi].pPages == NULL
    mov xdi, $New(Collection)
    .if xax != NULL
      OCall xdi::Collection.Init, xsi, 8, 8, COL_MAX_CAPACITY
      mov [xsi].pPages, xdi
    .endif
  .endif
  .if [xsi].pPages != NULL
    mov xdi, $New(NeoPage)
    .if xax != NULL
      OCall xdi::NeoPage.InitRes, xsi, [xsi].hWnd, pResName
      .if eax != FALSE
        OCall [xsi].pPages::Collection.Insert, xdi
        mov xcx, [xsi].pPages
        mov ebx, [xcx].$Obj(Collection).dCount
        dec ebx
        OCall xsi.Layout
        .if ebx == 0
          OCall xsi.Select, 0
        .endif
      .else
        Destroy xdi
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.Done
; Purpose:    Finalize the pages.
; Arguments:  None.
; Return:     Nothing.

Method NeoPages.Done, uses xsi
  SetObject xsi
  .if [xsi].pPages != NULL
    Destroy [xsi].pPages
    m2z [xsi].pPages
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.EndSlide
; Purpose:    Put the pages to their final place.
; Arguments:  None.
; Return:     Nothing.

Method NeoPages.EndSlide, uses xbx xsi
  SetObject xsi
  .if [xsi].hSlideOld != 0
    mov xbx, [xsi].hSlideOld
    m2z [xsi].hSlideOld
    invoke KillTimer, [xsi].hWnd, NEO_PAGES_TIMER
    invoke SetWindowPos, [xsi].hSlideNew, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOACTIVATE
    invoke ShowWindow, xbx, SW_HIDE
    invoke SetWindowPos, xbx, NULL, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOZORDER
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoPages.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_PaneControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.GetControl
; Purpose:    Return the object of a Neo control on any page.
; Arguments:  Arg1: Control ID.
; Return:     xax -> Object or NULL.

Method NeoPages.GetControl,, dCtlID:DWORD
  SetObject xcx
  OCall xcx.GetCtlWnd, dCtlID
  .if xax != 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.GetCtlWnd
; Purpose:    Return the window of a control on any page.
; Arguments:  Arg1: Control ID.
; Return:     xax = Window HANDLE or 0.

Method NeoPages.GetCtlWnd, uses xbx xsi, dCtlID:DWORD
  SetObject xsi
  xor ebx, ebx
  .while TRUE
    OCall xsi.GetPage, ebx
    .break .if xax == NULL
    invoke GetDlgItem, [xax].$Obj(NeoPage).hWnd, dCtlID
    .break .if xax != 0
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.GetIdealSize
; Purpose:    Return the size of the biggest page.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoPages.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local PageSize:POINT

  SetObject xsi
  mov xdi, pSize
  m2z [xdi].POINT.x
  m2z [xdi].POINT.y
  xor ebx, ebx
  .while TRUE
    OCall xsi.GetPage, ebx
    .break .if xax == NULL
    OCall xax::NeoPage.GetIdealSize, addr PageSize
    mov eax, PageSize.x
    .if SDWORD ptr eax > [xdi].POINT.x
      mov [xdi].POINT.x, eax
    .endif
    mov eax, PageSize.y
    .if SDWORD ptr eax > [xdi].POINT.y
      mov [xdi].POINT.y, eax
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.GetPage
; Purpose:    Return the object of a page.
; Arguments:  Arg1: Index.
; Return:     xax -> NeoPage or NULL.

Method NeoPages.GetPage,, dIndex:DWORD
  SetObject xcx
  mov xdx, [xcx].pPages
  xor eax, eax
  .if xdx != NULL
    mov ecx, dIndex
    .if ecx < [xdx].$Obj(Collection).dCount
      mov eax, ecx
      OCall xdx::Collection.ItemAt, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.Layout
; Purpose:    Give all pages the size of the area.
; Arguments:  None.
; Return:     Nothing.

Method NeoPages.Layout, uses xbx xsi
  local Rct:RECT

  SetObject xsi
  OCall xsi.EndSlide
  invoke GetClientRect, [xsi].hWnd, addr Rct
  xor ebx, ebx
  .while TRUE
    OCall xsi.GetPage, ebx
    .break .if xax == NULL
    invoke SetWindowPos, [xax].$Obj(NeoPage).hWnd, NULL, 0, 0, Rct.right, Rct.bottom, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    OCall xsi.GetPage, ebx
    OCall xax::NeoPage.Fit                              ;Touch mode or DPI without a new size
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPages.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_COMMAND, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPages.OnHScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_HSCROLL, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPages.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_NOTIFY, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPages.OnVScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_VSCROLL, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnCreate
; Purpose:    Event procedure for WM_CREATE message. IsDialogMessage has to look into the pages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPages.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE
  or eax, WS_EX_CONTROLPARENT
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE, xax
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  or eax, WS_CLIPCHILDREN
  and eax, not WS_TABSTOP
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageAdd
; Purpose:    Event procedure for NPM_ADDPAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Index or -1.

Method NeoPages.OnPageAdd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.AddPage, lParam
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageCount
; Purpose:    Event procedure for NPM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of pages.

Method NeoPages.OnPageCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, [xcx].pPages
  xor eax, eax
  .if xdx != NULL
    mov eax, [xdx].$Obj(Collection).dCount
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageGet
; Purpose:    Event procedure for NPM_GETPAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE or 0.

Method NeoPages.OnPageGet,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetPage, DWORD ptr wParam
  .if xax != NULL
    mov xax, [xax].$Obj(NeoPage).hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageGetSel
; Purpose:    Event procedure for NPM_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Index or -1.

Method NeoPages.OnPageGetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdSelected
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageSetSel
; Purpose:    Event procedure for NPM_SETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the page is shown.

Method NeoPages.OnPageSetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Select, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.OnPageTimer
; Purpose:    Event procedure for WM_TIMER message. The pages are moving.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPages.OnPageTimer, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, dRest:DWORD

  SetObject xsi
  .if [xsi].hSlideOld != 0 && wParam == NEO_PAGES_TIMER
    invoke GetTickCount
    sub eax, [xsi].dSlideStart
    .if eax >= NEO_PAGES_TIME
      OCall xsi.EndSlide
    .else
      ;Fast at the beginning, slow at the end: rest = width*(1 - t)^2
      mov ecx, NEO_PAGES_TIME
      sub ecx, eax
      mov dRest, ecx
      invoke GetClientRect, [xsi].hWnd, addr Rct
      invoke MulDiv, Rct.right, dRest, NEO_PAGES_TIME
      invoke MulDiv, eax, dRest, NEO_PAGES_TIME
      mov ebx, eax
      sub eax, Rct.right
      mov edi, eax                                      ;edi = place of the old page
      .if [xsi].sdSlideDir < 0
        neg ebx
        neg edi
      .endif
      invoke BeginDeferWindowPos, 2
      .if xax != 0
        invoke DeferWindowPos, xax, [xsi].hSlideNew, NULL, ebx, 0, 0, 0, \
                               SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOZORDER
      .endif
      .if xax != 0
        invoke DeferWindowPos, xax, [xsi].hSlideOld, NULL, edi, 0, 0, 0, \
                               SWP_NOSIZE or SWP_NOACTIVATE or SWP_NOZORDER
      .endif
      .if xax != 0
        invoke EndDeferWindowPos, xax
      .endif
      invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.PartAt
; Purpose:    The area itself does not react to the mouse.
; Arguments:  Arg1: X position.
;             Arg2: Y position.
; Return:     eax = NEO_PART_NONE.

Method NeoPages.PartAt,, sdX:SDWORD, sdY:SDWORD
  mov eax, NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.Select
; Purpose:    Show a page.
; Arguments:  Arg1: Index.
; Return:     eax = TRUE if the page is shown, FALSE if the parent has refused it or it does not exist.

Method NeoPages.Select, uses xbx xdi xsi, dIndex:DWORD
  local Info:NMNEOPAGES, hOld:HWND, hNew:HWND, dMoveFocus:DWORD
  local dAnimate:DWORD, Rct:RECT

  SetObject xsi
  OCall xsi.GetPage, dIndex
  .if xax == NULL
    ExitMethod
  .endif
  m2m hNew, [xax].$Obj(NeoPage).hWnd, xcx
  mov eax, dIndex
  .if eax != [xsi].sdSelected
    OCall xsi.EndSlide
    mov eax, dIndex
    mov Info.sdNew, eax
    m2m Info.sdOld, [xsi].sdSelected, eax
    m2z hOld
    .if Info.sdOld != -1
      OCall xsi.GetPage, Info.sdOld
      m2m hOld, [xax].$Obj(NeoPage).hWnd, xcx
      OCall xsi.SendNotify, addr Info, NPN_CHANGING
      .if eax != FALSE
        xor eax, eax
        ExitMethod
      .endif
    .endif

    m2z dMoveFocus
    .if hOld != 0
      mov xbx, $invoke(GetFocus)
      .if xbx != 0
        mov dMoveFocus, $32($invoke(IsChild, hOld, xbx))
      .endif
    .endif
    m2m [xsi].sdSelected, dIndex, eax
    m2z dAnimate
    .if hOld != 0 && ([xsi].dStyle & NPS_SLIDE)
      invoke IsWindowVisible, [xsi].hWnd
      .if eax != FALSE
        invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
      .endif
    .endif
    xor ebx, ebx                                        ;Place of the new page
    .if dAnimate != FALSE
      invoke GetClientRect, [xsi].hWnd, addr Rct
      mov ebx, Rct.right
      mov [xsi].sdSlideDir, 1
      mov eax, Info.sdNew
      .if SDWORD ptr eax < Info.sdOld
        neg ebx
        mov [xsi].sdSlideDir, -1
      .endif
    .endif
    ;The new page covers the old one before that is hidden, so the background is never visible
    invoke SetWindowPos, hNew, HWND_TOP, ebx, 0, 0, 0, \
                         SWP_NOSIZE or SWP_NOACTIVATE or SWP_SHOWWINDOW
    invoke RedrawWindow, hNew, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
    .if dMoveFocus != FALSE
      invoke GetNextDlgTabItem, hNew, 0, FALSE
      .if xax != 0
        invoke SendMessage, hNew, WM_NEXTDLGCTL, xax, TRUE
      .endif
    .endif
    .if dAnimate != FALSE
      m2m [xsi].hSlideOld, hOld, xax
      m2m [xsi].hSlideNew, hNew, xax
      mov [xsi].dSlideStart, $32($invoke(GetTickCount))
      invoke SetTimer, [xsi].hWnd, NEO_PAGES_TIMER, 10, NULL
    .elseif hOld != 0
      invoke ShowWindow, hOld, SW_HIDE
    .endif
    OCall xsi.NotifyAccess
    OCall xsi.SendNotify, addr Info, NPN_CHANGED        ;Last call, it can destroy the object
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPages.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoPagesClass, $MethodAddr(NeoPages.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.StepPage
; Purpose:    Show the next or the previous page.
; Arguments:  Arg1: 1 = next, -1 = previous page.
; Return:     eax = TRUE if another page is shown, FALSE at the end or if the parent has refused it.

Method NeoPages.StepPage,, sdStep:SDWORD
  SetObject xcx
  mov eax, [xcx].sdSelected
  add eax, sdStep
  OCall xcx.Select, eax                                 ;-1 and the number of pages don't exist
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPages.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPages.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoPagesID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
