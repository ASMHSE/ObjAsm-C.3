; ==================================================================================================
; Title:      ChartXYDecimation_Main.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm XY chart decimation demonstration program.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Each chart window holds a 1,000,000 point line series and a 100,000 point
;                 scatter series. View/Decimation (Ctrl+D) switches the active window between
;                 decimated drawing and drawing every point (CHT_SERIES_NO_DECIMATION).
;               - Antialiasing (CHT_WND_ANTIALIAS) is on. View/Antialiasing (Ctrl+A) toggles it.
;                 GDI+ antialiasing is only used when a line is not decimated and few enough
;                 points are visible (CHT_AA_MAX_POINTS); otherwise plain GDI draws the line.
;               - The window title shows the drawing mode and the duration of the last drawing.
;               - At startup, a decimated and a non-decimated window are opened side by side.
;                 Pan, zoom and resize them to compare speed and appearance.
; ==================================================================================================



TB_STYLE    equ   WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or TBSTYLE_TOOLTIPS or \
                  CCS_NORESIZE or CCS_NODIVIDER or CCS_ADJUSTABLE or TBSTYLE_FLAT or TBSTYLE_LIST

SB_STYLE    equ   WS_CHILD or WS_VISIBLE or SBARS_TOOLTIPS or SBARS_SIZEGRIP

.const
ToolbarFile DEF_TOOLBAR {IDC_TOOLBARFILE, TB_STYLE, TBSTYLE_EX_MIXEDBUTTONS, $OfsTStr("File operations"), {<0,0,0,0>}, 2}
  TBBUTTON {IDB_FILE_NEW,   IDM_FILE_NEW,   TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("New")}
  TBBUTTON {IDB_FILE_CLOSE, IDM_FILE_CLOSE, TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Close")}

ToolbarWindow DEF_TOOLBAR {IDC_TOOLBARWINDOW, TB_STYLE, TBSTYLE_EX_MIXEDBUTTONS, $OfsTStr("Window operations"), {<0,0,0,0>}, 6}
  TBBUTTON {IDB_WINDOW_CASCADE,  IDM_WINDOW_CASCADE,  TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Cascade")}
  TBBUTTON {IDB_WINDOW_TILE_HOR, IDM_WINDOW_TILE_HOR, TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Tile horizontal")}
  TBBUTTON {IDB_WINDOW_TILE_VER, IDM_WINDOW_TILE_VER, TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Tile vertical")}
  TBBUTTON {IDB_WINDOW_ARRANGE,  IDM_WINDOW_ARRANGE,  TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Arrange")}
  TBBUTTON {IDB_WINDOW_ARRANGE,  -1                ,  TBSTATE_ENABLED, TBSTYLE_SEP}
  TBBUTTON {IDB_WINDOW_CLOSEALL, IDM_WINDOW_CLOSEALL, TBSTATE_ENABLED, TBSTYLE_BUTTON,, 0, $OfsTStr("Close all")}

AppStatusbar DEF_STATUSBAR {IDC_STATUSBAR, SB_STYLE, 0, 4}
  DEF_STATUSBAR_PART {220, 100, 3, SBT_NOBORDERS, NULL}
  DEF_STATUSBAR_PART {120,  20, 1, SBT_SUNKEN,    NULL}
  DEF_STATUSBAR_PART {120,  -2, 0, SBT_SUNKEN,    NULL} ;Spring
  DEF_STATUSBAR_PART {120, 100, 2, SBT_SUNKEN,    NULL}

CloseEnumProc    proto :HWND, :LPARAM

CStr szApplication,   "OAC_Application"                 ;Used by Startup and Shutdown
CStr szChildWnd,      "OAC_Child"                       ;Used by Startup and Shutdown

; --------------------------------------------------------------------------------------------------
; Macro:      RndSt0
; Purpose:    Load a pseudo random number in [-1, 1) into st(0) (LCG). Uses eax.

RndSt0 macro
  imul eax, dRndSeed, 1664525
  add eax, 1013904223
  mov dRndSeed, eax
  shr eax, 1
  mov dRndTmp, eax
  fild dRndTmp                                          ;[0, 2^31)
  fmul r8Rnd                                            ;[0, 2)
  fld1
  fsubp st(1), st(0)                                    ;[-1, 1)
endm

; --------------------------------------------------------------------------------------------------

Object TimedChart, , ChartWnd                           ;ChartWnd that measures its drawing time
  RedefineMethod    Show,               HDC, PRECT
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object ChildWnd, ChildWndID, MdiChildWnd                ;MDI child window.
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, PSTRING  ;-> Owner, -> Caption
  RedefineMethod    OnGetMinMaxInfo,    WPARAM, LPARAM
  RedefineMethod    OnSize,             WPARAM, LPARAM
  StaticMethod      Startup
  StaticMethod      ToggleDecimation

  VirtualEvent      OnCreate,           WM_CREATE
  VirtualEvent      OnMouseWheel,       WM_MOUSEWHEEL

  DefineVariable    pBaseTitle,         PSTRING,    NULL  ;-> Window title without mode and timing
  DefineVariable    pLine,              $ObjPtr(ChartXYSeries), NULL  ;Owned by Chart.Data
  DefineVariable    pScatter,           $ObjPtr(ChartXYSeries), NULL  ;Owned by Chart.Data
  DefineVariable    dAllPoints,         DWORD,      FALSE ;TRUE = decimation switched off

  Embed     Chart,    TimedChart
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object ClientWnd, ClientWndID, MdiClientWnd             ;MDI client window.
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER         ;-> Owner

  VirtualEvent      OnPaint,            WM_PAINT

  DefineVariable    hBGBrush,           HBRUSH,     0   ;Background brush
  DefineVariable    dChildCount,        DWORD,      0
ObjectEnd

; --------------------------------------------------------------------------------------------------

Object Application, ApplicationID, MdiApp               ;MDI application = Frame window.
  RedefineMethod    Done
  VirtualMethod     EnableActions,      DWORD           ;TRUE/FALSE
  RedefineMethod    Init
  RedefineMethod    OnSize,             WPARAM, LPARAM
  StaticMethod      StatusbarHelp,      POINTER         ;-> Help string
  StaticMethod      Startup

;  VirtualEvent      OnClose,            WM_CLOSE, WM_QUERYENDSESSION
  VirtualEvent      OnCommand,          WM_COMMAND
  VirtualEvent      OnCreate,           WM_CREATE
  VirtualEvent      OnDestroy,          WM_DESTROY
  VirtualEvent      OnDpiChanged,       WM_DPICHANGED
  VirtualEvent      OnKeyUp,            WM_KEYUP

  DefineVariable    pRebar,             $ObjPtr(Rebar),            NULL
  DefineVariable    pStatusbar,         $ObjPtr(Statusbar),        NULL
  DefineVariable    pToolbarFile,       $ObjPtr(Toolbar),          NULL
  DefineVariable    pToolbarWindow,     $ObjPtr(Toolbar),          NULL
  DefineVariable    pIconImageList,     $ObjPtr(MaskedImageList),  NULL
  DefineVariable    pXMenu,             $ObjPtr(XMenu),            NULL

  DefineVariable    hMenuInit,          HMENU,      0
  DefineVariable    hMenuChild,         HMENU,      0
  DefineVariable    hMenuChildWnd,      HMENU,      0
  DefineVariable    dChildNumber,       DWORD,      0
  DefineVariable    dLanguage,          DWORD,      IDLANG_ENGLISH
  DefineVariable    dDpi,               DWORD,      CHT_DPI_DEFAULT ;DPI of the frame window
ObjectEnd



; ==================================================================================================
;    Application implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  Destroy [xsi].pRebar
  Destroy [xsi].pStatusbar
  Destroy [xsi].pToolbarFile
  Destroy [xsi].pToolbarWindow
  Destroy [xsi].pIconImageList
  Destroy [xsi].pXMenu
  Destroy [xsi].pClientWnd
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.EnableActions
; Purpose:    Enable or disable MDI child actions.
; Arguments:  Enable TRUE/FALSE.
; Return:     Nothing.

Method Application.EnableActions, uses xsi, dAction:DWORD
  SetObject xsi
  OCall [xsi].pToolbarFile::Toolbar.BtnEnable, IDM_FILE_CLOSE, dAction

  OCall [xsi].pToolbarWindow::Toolbar.BtnEnable, IDM_WINDOW_CASCADE,  dAction
  OCall [xsi].pToolbarWindow::Toolbar.BtnEnable, IDM_WINDOW_TILE_HOR, dAction
  OCall [xsi].pToolbarWindow::Toolbar.BtnEnable, IDM_WINDOW_TILE_VER, dAction
  OCall [xsi].pToolbarWindow::Toolbar.BtnEnable, IDM_WINDOW_ARRANGE,  dAction
  OCall [xsi].pToolbarWindow::Toolbar.BtnEnable, IDM_WINDOW_CLOSEALL, dAction
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.Init
; Purpose:   Initialize the SDI application object.
; Arguments: None.
; Return:    Nothing.

Method Application.Init, uses xbx xdi xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD

  SetObject xsi
  ACall xsi.Init

  ;Startup
  mov [xsi].pCommandLine, $invoke(GetCommandLine)
  invoke LoadCommonControls, ICC_COOL_CLASSES or ICC_BAR_CLASSES  ;Rebar + Statusbar

  ;Load application & menu icons
  mov xbx, $New(MaskedImageList)
  OCall xbx::MaskedImageList.Init, xsi, 16, 16, 1
  mov [xsi].pIconImageList, xbx
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_APP")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_APP_CHILD")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_NEW")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_CLOSE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_EXIT")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_WINDOW_CASCADE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_WINDOW_TILE_HOR")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_WINDOW_TILE_VER")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_WINDOW_ARRANGE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_WINDOW_CLOSEALL")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_HELP_HELP")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_HELP_ABOUT")

  mov [xsi].hAccelerators, $invoke(LoadAccelerators, hInstance, $OfsCStr("MDIACCEL"))

  ;Obtain handles for possible menus and submenus
  mov [xsi].hMenuInit, $invoke(LoadMenu, hInstance, $OfsCStr("MDIMENUINIT"))

  mov [xsi].hMenuChild, $invoke(LoadMenu, hInstance, $OfsCStr("MDIMENUCHILD"))
  mov [xsi].hMenuChildWnd, $invoke(GetSubMenu, [xsi].hMenuChild, 1)

  ;Create the MDI Frame window
  ;Frame size: 1000 x 650 pixels at 96 DPI, scaled to the system DPI
  invoke ChtGetDpi, 0
  mov [xsi].dDpi, eax
  invoke MulDiv, 1000, [xsi].dDpi, CHT_DPI_DEFAULT
  mov dWndWidth, eax
  invoke MulDiv, 650, [xsi].dDpi, CHT_DPI_DEFAULT
  mov dWndHeight, eax
  mov dWndPosX, $32($invoke(CenterForm, dWndWidth, $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))

  invoke CreateWindowEx, WS_EX_APPWINDOW or WS_EX_WINDOWEDGE,
         offset szApplication, offset szAppTitle, WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
         dWndPosX, dWndPosY, dWndWidth, dWndHeight, 0, [xsi].hMenuInit, hInstance, pSelf
  .if xax != 0
    invoke ChtGetDpi, [xsi].hWnd                        ;DPI of the monitor of the frame
    mov [xsi].dDpi, eax

    ;Create Client window (subclass MDICLIENT)
    mov [xsi].pClientWnd, $New(ClientWnd)
    OCall xax::ClientWnd.Init, xsi

    ;Create XMenu
    mov [xsi].pXMenu, $New(XMenu)
    mov xdi, [xsi].pClientWnd
    OCall [xsi].pXMenu::XMenu.Init, xsi, [xsi].hWnd, [xdi].$Obj(ClientWnd).hWnd, \
                                    [xsi].hMenuChildWnd, xbx, \
                                    $MethodAddr(Application.StatusbarHelp), IDLANG_ENGLISH
    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
    invoke UpdateWindow, [xsi].hWnd

    ;Open a decimated and a non-decimated window side by side
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_FILE_NEW, 0
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_FILE_NEW, 0
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_VIEW_DECIMATION, 0
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_WINDOW_TILE_VER, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE and WM_QUERYENDSESSION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnClose, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dMsg:DWORD

  SetObject xsi
  mov dMsg, eax
  mov xbx, [xsi].pClientWnd
  .if [xbx].$Obj(ClientWnd).dChildCount == 0            ;Ask only if a child window is open
    invoke DefFrameProc, [xsi].hWnd, [xbx].$Obj(ClientWnd).hWnd, dMsg, wParam, lParam
  .else
    invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                       MB_YESNO + MB_ICONQUESTION
    .if eax == IDNO
      xor eax, eax
    .else
      invoke DefFrameProc, [xsi].hWnd, [xbx].$Obj(ClientWnd).hWnd, dMsg, wParam, lParam
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local hChildWnd:HWND, Dlg:$Obj(DialogAbout)
  local cBuffer[MAX_PATH]:CHR, cNumber[20]:CHR, hIcon:HICON

  SetObject xsi
  mov xax, wParam
  mov xbx, [xsi].pClientWnd
  .if ax == IDM_FILE_NEW                                ;Create a child window
    inc [xsi].dChildNumber
    invoke MemClone, addr cBuffer, $OfsCStr("Child "), 7*sizeof CHR
    invoke dword2dec, addr cNumber, [xsi].dChildNumber
    invoke StrLRTrim, addr cNumber, addr cNumber
    invoke StrCCat, addr cBuffer, addr cNumber, lengthof cBuffer
    New ChildWnd
    mov xcx, xax
    OCall xcx::ChildWnd.Init, xbx, addr cBuffer
    xor eax, eax

  .elseif ax == IDM_VIEW_DECIMATION                     ;Toggle decimation in the active chart
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    .if hChildWnd != 0
      invoke SendMessage, hChildWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL                                   ;xax -> active ChildWnd
        OCall xax::ChildWnd.ToggleDecimation
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_VIEW_ANTIALIAS                      ;Toggle antialiasing in the active chart
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    .if hChildWnd != 0
      invoke SendMessage, hChildWnd, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL                                   ;xax -> active ChildWnd
        lea xcx, [xax].$Obj(ChildWnd).Chart
        xor [xcx].$Obj(TimedChart).dFlags, CHT_WND_ANTIALIAS
        OCall xcx::TimedChart.Refresh
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_HELP_HELP
    invoke ExpandEnvironmentStrings, $OfsCStr("%OBJASM_PATH%\Help\ObjAsm_Reference_Volume-I.pdf"), \
                                     addr cBuffer, lengthof(cBuffer)
    invoke PdfView, [xsi].hWnd, addr cBuffer, $OfsCStr("Introduction")
    xor eax, eax

  .elseif ax == IDM_HELP_ABOUT
    New Dlg::DialogAbout
    mov hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
    OCall Dlg::DialogAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall Dlg::DialogAbout.Show
    OCall Dlg::DialogAbout.Done
    invoke DestroyIcon, hIcon
    xor eax, eax

  .elseif (ax == IDM_FILE_CLOSE) || (ax == SC_CLOSE)    ;Close the active window
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    invoke SendMessage, hChildWnd, WM_CLOSE, 0, 0

  .elseif ax == SC_RESTORE                              ;Restore the active window
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIRESTORE, hChildWnd, 0

  .elseif ax == SC_MINIMIZE                             ;Minimize the active window
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    invoke ShowWindow, xax, SW_MINIMIZE
    xor eax, eax

  .elseif ax == IDM_FILE_EXIT
    invoke SendMessage, [xsi].hWnd, WM_CLOSE, 0, 0

  ;Messages for arranging windows
  .elseif ax == IDM_WINDOW_TILE_HOR
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDITILE, MDITILE_HORIZONTAL, 0
  .elseif ax == IDM_WINDOW_TILE_VER
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDITILE, MDITILE_VERTICAL, 0
  .elseif ax == IDM_WINDOW_CASCADE
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDICASCADE, 0, 0
  .elseif ax == IDM_WINDOW_ARRANGE
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIICONARRANGE, 0, 0
  .elseif ax == IDM_WINDOW_CLOSEALL                     ;Attempt to close all windows
    invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, addr CloseEnumProc, \
                             [xbx].$Obj(ClientWnd).hWnd
    xor eax, eax

  ;Pass to active child
  .else
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    invoke SendMessage, xax, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue creation of the window, otherwise -1 to abort.

Method Application.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi

  mov [xsi].pStatusbar, $New(Statusbar)
  OCall xax::Statusbar.Init, xsi, [xsi].hWnd, offset AppStatusbar

  mov [xsi].pRebar, $New(Rebar)
  OCall xax::Rebar.Init, xsi, [xsi].hWnd

  mov [xsi].pToolbarWindow, $New(Toolbar)
  OCall [xsi].pToolbarWindow::Toolbar.Init, xsi, [xsi].hWnd, offset ToolbarWindow, \
                                            [xsi].pIconImageList, NULL, NULL
  mov ebx, $32($OCall([xsi].pToolbarWindow::Toolbar.GetHeight))
  OCall [xsi].pToolbarWindow::Toolbar.GetWidth
  mov xdx, [xsi].pToolbarWindow
  OCall [xsi].pRebar::Rebar.InsertBand, [xdx].$Obj(Toolbar).hWnd, eax, ebx

  mov [xsi].pToolbarFile, $New(Toolbar)
  OCall [xsi].pToolbarFile::Toolbar.Init, xsi, [xsi].hWnd, offset ToolbarFile, \
                                          [xsi].pIconImageList, NULL, NULL
  mov ebx, $32($OCall([xsi].pToolbarFile::Toolbar.GetHeight))
  OCall [xsi].pToolbarFile::Toolbar.GetWidth
  mov xdx, [xsi].pToolbarFile
  OCall [xsi].pRebar::Rebar.InsertBand, [xdx].$Obj(Toolbar).hWnd, eax, ebx

  OCall xsi.EnableActions, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DestroyMenu, [xsi].hMenuInit
  invoke DestroyMenu, [xsi].hMenuChild
  invoke DestroyAcceleratorTable, [xsi].hAccelerators
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message (frame moved to a monitor with another DPI,
;             or the scaling was changed). The frame takes the size suggested by Windows and the
;             MDI children are scaled, since Windows does not resize child windows. The charts get
;             WM_DPICHANGED_AFTERPARENT and rescale themselves.
; Arguments:  Arg1: First message parameter. LOWORD = new DPI.
;             Arg2: Second message parameter. -> Suggested window RECT.
; Return:     eax = Zero.

Method Application.OnDpiChanged, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dOldDpi:DWORD, hClient:HWND, ChildRect:RECT, sdNewWidth:SDWORD, sdNewHeight:SDWORD

  SetObject xsi
  m2m dOldDpi, [xsi].dDpi, eax
  mov xax, wParam
  movzx eax, ax
  mov [xsi].dDpi, eax

  ;Frame: suggested rectangle. The resulting WM_SIZE lays out rebar, statusbar and MDI client.
  mov xbx, lParam
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdNewWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov sdNewHeight, eax
  invoke SetWindowPos, [xsi].hWnd, NULL, [xbx].RECT.left, [xbx].RECT.top, \
                       sdNewWidth, sdNewHeight, SWP_NOZORDER or SWP_NOACTIVATE

  ;MDI children: scale position and size. Maximized ones follow the MDI client.
  mov eax, dOldDpi
  .if (eax != 0) && (eax != [xsi].dDpi) && ([xsi].pClientWnd != NULL)
    mov xax, [xsi].pClientWnd
    mov xcx, [xax].$Obj(ClientWnd).hWnd
    mov hClient, xcx
    mov xdi, $invoke(GetWindow, hClient, GW_CHILD)
    .while xdi != 0
      invoke IsZoomed, xdi
      .if eax == FALSE
        invoke IsIconic, xdi
      .endif
      .if eax == FALSE
        invoke GetWindowRect, xdi, addr ChildRect
        invoke MapWindowPoints, NULL, hClient, addr ChildRect, 2
        mov eax, ChildRect.right
        sub eax, ChildRect.left
        mov sdNewWidth, eax
        mov eax, ChildRect.bottom
        sub eax, ChildRect.top
        mov sdNewHeight, eax
        invoke MulDiv, ChildRect.left, [xsi].dDpi, dOldDpi
        mov ChildRect.left, eax
        invoke MulDiv, ChildRect.top, [xsi].dDpi, dOldDpi
        mov ChildRect.top, eax
        invoke MulDiv, sdNewWidth, [xsi].dDpi, dOldDpi
        mov sdNewWidth, eax
        invoke MulDiv, sdNewHeight, [xsi].dDpi, dOldDpi
        mov sdNewHeight, eax
        invoke SetWindowPos, xdi, NULL, ChildRect.left, ChildRect.top, sdNewWidth, sdNewHeight, \
                             SWP_NOZORDER or SWP_NOACTIVATE
      .endif
      mov xdi, $invoke(GetWindow, xdi, GW_HWNDNEXT)
    .endw
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnKeyUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].pClientWnd
  .if wParam == VK_F6
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd ,WM_MDINEXT, NULL, 0
  .endif
  invoke DefFrameProc, [xsi].hWnd, [xbx].$Obj(ClientWnd).hWnd, WM_KEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dHeight:DWORD, dWidth:DWORD, dTop:DWORD
  local SbRect:RECT, RbRect:RECT, CRect:RECT

  .if wParam != SIZE_MINIMIZED
    SetObject xsi
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mrm dHeight, CRect.bottom, eax
    mrm dWidth, CRect.right, ecx

    mov xbx, [xsi].pRebar
    invoke GetWindowRect, [xbx].$Obj(Rebar).hWnd, addr RbRect
    mov eax, RbRect.bottom
    sub eax, RbRect.top
    mov dTop, eax
    invoke MoveWindow, [xbx].$Obj(Rebar).hWnd, 0, 0, dWidth, eax, TRUE

    mov xbx, [xsi].pStatusbar
    invoke GetWindowRect, [xbx].$Obj(Statusbar).hWnd, addr SbRect
    mov eax, SbRect.bottom
    sub eax, SbRect.top
    sub dHeight, eax
    invoke MoveWindow, [xbx].$Obj(Statusbar).hWnd, 0, dHeight, dWidth, eax, TRUE

    mov xbx, [xsi].pClientWnd
    .if xbx != NULL
      mov ecx, dTop
      sub dHeight, ecx
      invoke InvalidateRect, [xbx].$Obj(ClientWnd).hWnd, NULL, FALSE
      invoke MoveWindow, [xbx].$Obj(ClientWnd).hWnd, 0, dTop, dWidth, dHeight, TRUE
    .endif
  .endif

  xor eax, eax                                          ;Return zero
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  CloseEnumProc (Callback)
; Purpose:    Close all open child windows.
; Arguments:  Arg1: Child window handle.
;             Arg2: Parameter passed to the enumeration procedure.
; Return:     eax = Exit code passed to PostQuitMessage.

CloseEnumProc proc hWnd:HWND, lParam:LPARAM
  invoke GetParent, hWnd
  .if xax == lParam
    invoke SendMessage, hWnd, WM_CLOSE, 0, 0
  .endif
  mov eax, TRUE                                         ;TRUE => next window
  ret
CloseEnumProc endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.StatusbarHelp
; Purpose:    Display a help string on panel 0 of the statusbar.
; Arguments:  Arg1: -> Help string.
; Return:     Nothing.

Method Application.StatusbarHelp,, pHelpStr:POINTER
  SetObject xax
  OCall [xax].pStatusbar::Statusbar.SetPartText, 0, pHelpStr, SBT_NOBORDERS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, 0
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xdx
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szApplication, xdx
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd



; ==================================================================================================
;    ClientWnd implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Done
; Purpose:    Finalize the ClientWnd object.
; Arguments:  None.
; Return:     Nothing.

Method ClientWnd.Done, uses xsi
  SetObject xsi
  invoke DeleteObject, [xsi].hBGBrush
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.Init
; Purpose:    Initialize the MdiClientWnd object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method ClientWnd.Init, uses xsi, pOwner:POINTER
  local hBmp:HBITMAP

  SetObject xsi
  ACall xsi.Init, pOwner
  mov hBmp, $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_BACKGROUND"))
  mov [xsi].hBGBrush, $invoke(CreatePatternBrush, hBmp)
  invoke DeleteObject, hBmp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ClientWnd.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, Rct:RECT

  SetObject xsi
  invoke BeginPaint, [xsi].hWnd, addr PS
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke FillRect, PS.hdc, addr Rct, [xsi].hBGBrush
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
  invoke CallWindowProc, [xsi].$Obj(ClientWnd).pPrevWndProc, \
                         [xsi].$Obj(ClientWnd).hWnd, \
                         WM_PAINT, wParam, lParam
MethodEnd



; ==================================================================================================
;    TimedChart implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     TimedChart.Show
; Purpose:    Draw the chart and show the drawing mode and duration in the title of the owner
;             ChildWnd.
; Arguments:  Arg1: DC handle.
;             Arg2: -> RECT structure that indicates where to draw.
; Return:     Nothing.

Method TimedChart.Show, uses xsi, hDC:HDC, pRect:PRECT
  local qStart:QWORD, qEnd:QWORD, qFreq:QWORD, dMicro:DWORD, dMs:DWORD, dRem:DWORD
  local pText:PSTRING, hChild:HWND, dAll:DWORD, pFormat:PSTRING
  local cBuffer[MAX_PATH + 60]:CHR

  SetObject xsi
  invoke QueryPerformanceCounter, addr qStart
  ACall xsi.Show, hDC, pRect
  invoke QueryPerformanceCounter, addr qEnd
  invoke QueryPerformanceFrequency, addr qFreq

  fild qEnd
  fild qStart
  fsubp st(1), st(0)
  fmul r8Million
  fild qFreq
  fdivp st(1), st(0)
  fistp dMicro                                          ;Microseconds

  mov eax, dMicro
  xor edx, edx
  mov ecx, 1000
  div ecx
  mov dMs, eax
  mov dRem, edx

  mov xcx, [xsi].pOwner                                 ;xcx -> ChildWnd
  m2m pText, [xcx].$Obj(ChildWnd).pBaseTitle, xax
  m2m hChild, [xcx].$Obj(ChildWnd).hWnd, xax
  m2m dAll, [xcx].$Obj(ChildWnd).dAllPoints, eax
  .if dAll == FALSE
    c2m pFormat, $OfsCStr("%s - decimated - draw %u.%03u ms"), xax
  .else
    c2m pFormat, $OfsCStr("%s - all points - draw %u.%03u ms"), xax
  .endif
  .ifBitSet [xsi].dFlags, CHT_WND_ANTIALIAS
    .if dAll == FALSE
      c2m pFormat, $OfsCStr("%s - decimated, AA on - draw %u.%03u ms"), xax
    .else
      c2m pFormat, $OfsCStr("%s - all points, AA on - draw %u.%03u ms"), xax
    .endif
  .endif
  .if pText != NULL && hChild != 0
    invoke wsprintf, addr cBuffer, pFormat, pText, dMs, dRem
    invoke SetWindowText, hChild, addr cBuffer
  .endif
MethodEnd



; ==================================================================================================
;    ChildWnd implementation
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.Done
; Purpose:    Finalize the ChildWnd object.
; Arguments:  None.
; Return:     Nothing.

Method ChildWnd.Done, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pOwner
  dec [xdi].$Obj(ClientWnd).dChildCount

  .if ZERO?
    mov xbx, [xdi].$Obj(ClientWnd).pOwner
    OCall xbx::Application.EnableActions, FALSE
    invoke SendMessage, [xdi].$Obj(ClientWnd).hWnd, WM_MDISETMENU, \
                        [xbx].$Obj(Application).hMenuInit, NULL
    invoke DrawMenuBar, [xbx].$Obj(Application).hWnd    ;Redraw the new menu bar
  .endif

  OCall [xsi].Chart::ChartWnd.Done                      ;Disposes the series
  invoke StrDispose, [xsi].pBaseTitle
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.Init
; Purpose:    Initialize the ChildWnd object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Title string.
; Return:     Nothing.

Method ChildWnd.Init, uses xbx xdi xsi, pOwner:POINTER, pTitle:PSTRING
  SetObject xsi
  ACall xsi.Init, pOwner, NULL                          ;hWnd is set in WndProc
  mov [xsi].pBaseTitle, $invoke(StrNew, pTitle)         ;Used by TimedChart.Show

  mov xdi, pOwner
  inc [xdi].$Obj(ClientWnd).dChildCount

  invoke CreateMDIWindow, offset szChildWnd, pTitle, \
                          0 , CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                          [xdi].$Obj(ClientWnd).hWnd, hInstance, pSelf
  mov xbx, [xdi].$Obj(ClientWnd).pOwner
  .if xax != NULL
    ;Manage the main Menu
    .if [xdi].$Obj(ClientWnd).dChildCount == 1          ;First child window ?
      OCall xbx::Application.EnableActions, TRUE
      invoke SendMessage, [xdi].$Obj(ClientWnd).hWnd, WM_MDISETMENU, \
                          [xbx].$Obj(Application).hMenuChild, \
                          [xbx].$Obj(Application).hMenuChildWnd
      invoke DrawMenuBar, [xbx].$Obj(Application).hWnd  ;Redraw the new menu bar
    .endif

    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  .else
    invoke MessageBox, [xbx].$Obj(Application).hWnd, \
                       $OfsCStr("Window creation error"), offset szError, MB_OK or MB_ICONERROR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.
; Note:       Line:    t = i/10000 s, v = 5*sin(2*pi*0.2*t) + sin(2*pi*3*t) + noise, plus a single
;                      point spike every SPIKE_PERIOD points. The 3 Hz part draws as a band that
;                      resolves into a wave when zoomed in. The spikes are single points that a
;                      plain "every n-th point" reduction would lose; decimation keeps them.
;             Scatter: random t in [0, 100) s around the slow trend, wider noise.

Method ChildWnd.OnCreate, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local ChartDef:DEF_CHART, dIdx:DWORD

  SetObject xsi

  mov ChartDef.xCtlID, 123456
  mov ChartDef.dStyle, WS_BORDER or WS_CHILD
  mov ChartDef.dExStyle, 0
  invoke GetClientRect, [xsi].hWnd, addr ChartDef.rect

  OCall [xsi].Chart::ChartWnd.Init, xsi, [xsi].hWnd, addr ChartDef
  BitSet [xsi].Chart.dFlags, CHT_WND_ANTIALIAS          ;Only used if a line is not decimated

  ;Set paddings
  mov [xsi].Chart.Padding.left, 20
  mov [xsi].Chart.Padding.top, 20
  mov [xsi].Chart.Padding.right, 20
  mov [xsi].Chart.Padding.bottom, 20

  ;Scales. Range and divisions are calculated automatically
  mov [xsi].Chart.ScaleX.pDescription, $invoke(StrNew, $OfsCStr("Time"))
  mov [xsi].Chart.ScaleX.pUnit, $invoke(StrNew, $OfsCStr("s"))
  mov [xsi].Chart.ScaleY1.pDescription, $invoke(StrNew, $OfsCStr("Vibration"))
  mov [xsi].Chart.ScaleY1.pUnit, $invoke(StrNew, $OfsCStr("mm/s"))
  BitClr [xsi].Chart.ScaleY2.dFlags, CHT_SCALE_SHOW_MJR_GRID or CHT_SCALE_SHOW_MNR_GRID

  ;Scatter series first, so that the line is drawn on top of it
  mov xdi, $New(ChartXYSeries)
  mov [xsi].pScatter, xdi
  OCall xdi::ChartXYSeries.Init, addr [xsi].Chart.Data, SCATTER_POINTS  ;Inserts itself
  mov [xdi].$Obj(ChartXYSeries).dDataFrom, 0
  mov [xdi].$Obj(ChartXYSeries).dDataCount, SCATTER_POINTS
  mov [xdi].$Obj(ChartXYSeries).pName, $invoke(StrNew, $OfsCStr("Spot checks"))
  mov [xdi].$Obj(ChartXYSeries).pDescription, $invoke(StrNew, $OfsCStr("100,000 random readings"))
  mov [xdi].$Obj(ChartXYSeries).Setup.MarkerFillColor, $RGB(255,192,128)
  mov [xdi].$Obj(ChartXYSeries).Setup.MarkerBorderColor, $RGB(208,096,000)
  mov [xdi].$Obj(ChartXYSeries).Setup.dMarkerSize, 4
  mov [xdi].$Obj(ChartXYSeries).Setup.dMarkerBorderWidth, 1
  mov [xdi].$Obj(ChartXYSeries).Setup.dMarkerShape, CHTXY_MARKER_CIRCLE
  mov [xdi].$Obj(ChartXYSeries).dFlags, CHT_SERIES_SHOW_MARKER or CHT_SERIES_SHOW_TAB

  OCall xdi::ChartXYSeries.ItemAt, 0, 0                 ;-> first CHT_FLOAT pair (X, Y)
  mov xbx, xax
  mov dIdx, 0
  .while dIdx < SCATTER_POINTS
    RndSt0
    fld1
    faddp st(1), st(0)                                  ;[0, 2)
    fmul r8ScatterHalfT                                 ;t in [0, 100)
    fst CHT_FLOAT ptr [xbx]                             ;X
    fmul r8SlowFreq
    fsin
    fmul r8SlowAmp                                      ;Trend
    RndSt0
    RndSt0
    faddp st(1), st(0)
    RndSt0
    faddp st(1), st(0)                                  ;Sum of 3 => bell shaped in [-3, 3)
    fmul r8ScatterNoise
    faddp st(1), st(0)
    fstp CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]        ;Y
    add xbx, 2*sizeof(CHT_FLOAT)
    inc dIdx
  .endw

  ;Line series: ascending X => only the visible range is searched and decimated
  mov xdi, $New(ChartXYSeries)
  mov [xsi].pLine, xdi
  OCall xdi::ChartXYSeries.Init, addr [xsi].Chart.Data, LINE_POINTS     ;Inserts itself
  mov [xdi].$Obj(ChartXYSeries).dDataFrom, 0
  mov [xdi].$Obj(ChartXYSeries).dDataCount, LINE_POINTS
  mov [xdi].$Obj(ChartXYSeries).pName, $invoke(StrNew, $OfsCStr("Sensor"))
  mov [xdi].$Obj(ChartXYSeries).pDescription, $invoke(StrNew, $OfsCStr("1,000,000 samples at 10 kHz"))
  mov [xdi].$Obj(ChartXYSeries).Setup.LineColor, $RGB(000,064,160)
  mov [xdi].$Obj(ChartXYSeries).Setup.dLineWidth, 1
  mov [xdi].$Obj(ChartXYSeries).dFlags, CHT_SERIES_SHOW_DEPICTION or CHT_SERIES_SHOW_TAB

  OCall xdi::ChartXYSeries.ItemAt, 0, 0                 ;-> first CHT_FLOAT pair (X, Y)
  mov xbx, xax
  mov dIdx, 0
  .while dIdx < LINE_POINTS
    fild dIdx
    fmul r8LineStep                                     ;t
    fst CHT_FLOAT ptr [xbx]                             ;X
    fld st(0)                                           ;t | t
    fmul r8SlowFreq
    fsin
    fmul r8SlowAmp                                      ;Slow | t
    fxch st(1)                                          ;t | Slow
    fmul r8FastFreq
    fsin
    fmul r8FastAmp                                      ;Fast | Slow
    faddp st(1), st(0)
    RndSt0
    fmul r8LineNoise
    faddp st(1), st(0)                                  ;v

    ;Single point spikes, alternating up and down
    mov eax, dIdx
    xor edx, edx
    mov ecx, SPIKE_PERIOD
    div ecx
    .if edx == SPIKE_OFFSET
      test eax, 1
      .if ZERO?
        fadd r8Spike
      .else
        fsub r8Spike
      .endif
    .endif

    fstp CHT_FLOAT ptr [xbx + sizeof(CHT_FLOAT)]        ;Y
    add xbx, 2*sizeof(CHT_FLOAT)
    inc dIdx
  .endw

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnGetMinMaxInfo
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChildWnd.OnGetMinMaxInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dCurDpi:DWORD

  SetObject xsi
  invoke DefMDIChildProc, [xsi].hWnd, WM_GETMINMAXINFO, wParam, lParam
  invoke ChtGetDpi, [xsi].hWnd                          ;Minimum: 150 x 120 pixels at 96 DPI
  mov dCurDpi, eax
  invoke MulDiv, 150, dCurDpi, CHT_DPI_DEFAULT
  mov xcx, lParam
  mov [xcx].MINMAXINFO.ptMinTrackSize.x, eax
  invoke MulDiv, 120, dCurDpi, CHT_DPI_DEFAULT
  mov xcx, lParam
  mov [xcx].MINMAXINFO.ptMinTrackSize.y, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChildWnd.OnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSize, wParam, lParam
  .if wParam != SIZE_MINIMIZED
    LoWord lParam, xax
    HiWord lParam, xbx
    invoke MoveWindow, [xsi].Chart.hWnd, 0, 0, eax, ebx, TRUE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChildWnd.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].Chart.hWnd, WM_MOUSEWHEEL, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method ChildWnd.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CS_DBLCLKS
  mrm WC.lpfnWndProc, $MethodAddr(ChildWnd.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  mrm WC.hInstance, hInstance, xdx
  mov WC.hbrBackground, 0                               ;No background drawing to avoid flickering
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szChildWnd, xdx
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP_CHILD"))
  m2z WC.hIconSm
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.ToggleDecimation
; Purpose:    Switch both series between decimated drawing and drawing every point.
; Arguments:  None.
; Return:     Nothing.

Method ChildWnd.ToggleDecimation, uses xsi
  SetObject xsi
  xor [xsi].dAllPoints, TRUE
  mov xcx, [xsi].pLine
  .if xcx != NULL
    xor [xcx].$Obj(ChartXYSeries).dFlags, CHT_SERIES_NO_DECIMATION
  .endif
  mov xcx, [xsi].pScatter
  .if xcx != NULL
    xor [xcx].$Obj(ChartXYSeries).dFlags, CHT_SERIES_NO_DECIMATION
  .endif
  OCall [xsi].Chart::TimedChart.Refresh
MethodEnd
