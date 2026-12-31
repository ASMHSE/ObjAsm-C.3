; ==================================================================================================
; Title:      RibbonApp_Main.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application.
; ==================================================================================================


CLSSTYLE equ CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT      ;CS_xREDRAW makes the ribbon flicker

RECENT_COUNT                  equ   10                  ;Same as MaxCount in Ribbon.xml
RECENT_SIZE                   equ   RECENT_COUNT*MAX_PATH*sizeof(CHR)

GRID_MAX                      equ   4                   ;Shapes per row and column
COLOR_EMPTY                   equ   0FFFFFFFFh          ;No color
COLOR_AUTO                    equ   0FFFFFFFEh          ;Color of the window text

;All values of the drawing that can be changed in the ribbon
DRAW_STATE struct
  dShape        DWORD     0                             ;SHAPE_xxx
  dShapeSize    DWORD     2                             ;0 = small, 1 = medium, 2 = large
  dBorderStyle  DWORD     1                             ;BORDER_xxx
  dBorderSize   DWORD     3                             ;Pixels
  dGrid         DWORD     2                             ;Shapes per row and column
  dLineColor    DWORD     COLOR_AUTO
  dBackColor    DWORD     COLOR_EMPTY
  dFillColors   DWORD     GRID_MAX*GRID_MAX dup(COLOR_EMPTY)
DRAW_STATE ends

MARGIN_DEFAULT                equ   2000                ;Page margins, 20 mm

THEME_LIGHT                   equ   0                   ;Same order as IDM_THEMExxx
THEME_DARK                    equ   1
THEME_SYSTEM                  equ   2

CStr szRibbonApp, "OAC_RibbonApp"

.const
DefPalette  DWORD 000000C0h, 000000FFh, 0000C0FFh, 0000FFFFh
            DWORD 0050D092h, 0050B000h, 00F0B000h, 00C07000h
            DWORD 00602000h, 00A03070h, 00000000h, 00404040h
            DWORD 00808080h, 00C0C0C0h, 00E0E0E0h, 00FFFFFFh

;Start colors of the shapes, GRID_MAX columns per row
DefFills    DWORD 00C07000h, 0050B000h, 00A03070h, 0050D092h
            DWORD 0000C0FFh, 000000C0h, 00F0B000h, 000000FFh
            DWORD 0050D092h, 00602000h, 0000FFFFh, 00A03070h
            DWORD 000000FFh, 00F0B000h, 0050B000h, 0000C0FFh

Object Application, ApplicationID, SdiApp
  RedefineMethod    Init
  RedefineMethod    Done
  StaticMethod      Startup

  VirtualEvent      OnCommand,          WM_COMMAND
  VirtualEvent      OnClose,            WM_CLOSE
  VirtualEvent      OnContextMenu,      WM_CONTEXTMENU
  VirtualEvent      OnDestroy,          WM_DESTROY
  VirtualEvent      OnColorizationChanged, WM_DWMCOLORIZATIONCOLORCHANGED
  VirtualEvent      OnEndSession,       WM_ENDSESSION
  VirtualEvent      OnEraseBkgnd,       WM_ERASEBKGND
  VirtualEvent      OnLButtonDown,      WM_LBUTTONDOWN
  VirtualEvent      OnNotify,           WM_NOTIFY
  VirtualEvent      OnPaint,            WM_PAINT
  VirtualEvent      OnQueryEndSession,  WM_QUERYENDSESSION
  VirtualEvent      OnSetFocus,         WM_SETFOCUS
  RedefineMethod    OnIdle,             XWORD
  RedefineMethod    OnSettingChange,    WPARAM, LPARAM
  RedefineMethod    OnSize,             WPARAM, LPARAM

  ;Ribbon
  StaticMethod      GetViewRect,        PRECT                   ;-> RECT
  StaticMethod      Invalidate,         DWORD, DWORD, POINTER   ;Command ID, UI_INVALIDATIONS, -> Key
  StaticMethod      IsCommandEnabled,   DWORD                   ;Command ID
  StaticMethod      Layout
  StaticMethod      QueryClose
  StaticMethod      RibbonExecute,      DWORD, DWORD, POINTER, POINTER, POINTER
  StaticMethod      RibbonUpdate,       DWORD, POINTER, POINTER, POINTER
  StaticMethod      ShowDrawing,        DWORD                   ;TRUE = drawing, FALSE = text

  ;Colors, see RibbonApp_Theme.inc
  StaticMethod      ThemeApply
  StaticMethod      ThemeIsDark
  StaticMethod      ThemeLoad
  StaticMethod      ThemeSet,           DWORD                   ;THEME_xxx

  ;Keyboard shortcuts, see RibbonApp_Keys.inc
  StaticMethod      KeysCreate
  StaticMethod      KeysGetTitle,       DWORD                   ;Command ID
  StaticMethod      KeysShow

  ;Printing, see RibbonApp_Print.inc
  StaticMethod      PrintDocument,      DWORD                   ;TRUE = show the print dialog
  StaticMethod      PrintError
  StaticMethod      PrintFree
  StaticMethod      PrintLoad
  StaticMethod      PrintPages,         HDC, DWORD, DWORD, DWORD  ;DC, Selection, First, Last page
  StaticMethod      PrintPageSetup

  ;Text view, see RibbonApp_Text.inc
  StaticMethod      DocBrowse
  StaticMethod      DocError,           PSTRING, PSTRING        ;-> Text, -> File name
  StaticMethod      DocOpen,            PSTRING                 ;-> File name
  StaticMethod      DocQueryDiscard
  StaticMethod      DocSave,            PSTRING                 ;-> File name
  StaticMethod      DocSaveAs,          DWORD                   ;FILE_TYPE_xxx
  StaticMethod      DocSaveCurrent
  StaticMethod      FontExecute,        DWORD, POINTER          ;Verb, -> IUISimplePropertySet
  StaticMethod      FontFromStore,      POINTER                 ;-> IPropertyStore
  StaticMethod      FontToStore,        POINTER                 ;-> IPropertyStore
  StaticMethod      ParaExecute,        DWORD                   ;Command ID
  StaticMethod      ParaIsActive,       DWORD                   ;Command ID
  StaticMethod      RecentAdd,          PSTRING                 ;-> File name
  StaticMethod      RecentDelete,       DWORD                   ;Index
  StaticMethod      RecentFind,         PSTRING                 ;-> File name
  StaticMethod      RecentGetItems,     POINTER                 ;-> PROPVARIANT
  StaticMethod      RecentLoad
  StaticMethod      RecentPin,          POINTER                 ;-> PROPVARIANT
  StaticMethod      RecentRemove,       PSTRING                 ;-> File name
  StaticMethod      RecentSave
  StaticMethod      RecentSetPin,       PSTRINGW, DWORD         ;-> WIDE file name, Pin
  StaticMethod      RecentShow
  StaticMethod      TextClear
  StaticMethod      TextCreate
  StaticMethod      TextGetZoom
  StaticMethod      TextIsSelected
  StaticMethod      TextSetUnchanged
  StaticMethod      TextSetZoom,        SDWORD                  ;Percent
  StaticMethod      TextShowName
  StaticMethod      TextShowZoom
  StaticMethod      TextUpdateRibbon
  StaticMethod      ZoomExecute,        DWORD, POINTER, POINTER ;Verb, -> PROPVARIANT, -> Properties
  StaticMethod      ZoomUpdate,         DWORD, POINTER, POINTER

  ;Drawing view, see RibbonApp_Drawing.inc
  StaticMethod      DrawCommand,        DWORD                   ;Command ID
  StaticMethod      DrawExecute,        DWORD, DWORD, POINTER, POINTER, POINTER
  StaticMethod      DrawFillAll,        DWORD                   ;Color
  StaticMethod      DrawGetCell,        DWORD, DWORD, PRECT     ;Column, Row, -> RECT
  StaticMethod      DrawGetColor,       DWORD                   ;Command ID
  StaticMethod      DrawGetPalette,     POINTER                 ;-> PROPVARIANT
  StaticMethod      DrawInvalidate
  StaticMethod      DrawPaint,          HDC
  StaticMethod      DrawSelect,         DWORD, DWORD            ;Client area position X, Y
  StaticMethod      DrawSetValue,       DWORD, DWORD, POINTER   ;Command ID, Value, -> Properties
  StaticMethod      DrawShape,          HDC, PRECT              ;DC, -> Cell
  StaticMethod      DrawUpdate,         DWORD, DWORD, POINTER, POINTER
  StaticMethod      DrawUpdateColor,    DWORD                   ;Command ID

  DefineVariable    pUIApplication,     $ObjPtr(UIApplication), NULL  ;AppRibbon
  DefineVariable    fDrawing,           DWORD,      FALSE       ;TRUE = drawing view
  DefineVariable    dTheme,             DWORD,      THEME_SYSTEM

  DefineVariable    hText,              HWND,       0           ;RichEdit control
  DefineVariable    fTextColors,        DWORD,      FALSE       ;The control uses ThemeSysColor
  DefineVariable    dShownZoom,         DWORD,      100         ;Zoom value shown in the ribbon
  DefineVariable    fTextBom,           DWORD,      FALSE       ;Write a BOM in plain text files
  DefineVariable    fTextPreview,       DWORD,      FALSE       ;The selection shows a font preview
  DefineVariable    fTextWasModified,   DWORD,      FALSE       ;Modify state before the preview
  DefineVariable    cFileName,          CHR,        MAX_PATH dup(0)
  DefineVariable    cRecent,            CHR,        RECENT_COUNT*MAX_PATH dup(0)
  DefineVariable    dPinned,            DWORD,      RECENT_COUNT dup(FALSE)
  DefineVariable    Margins,            RECT,       {MARGIN_DEFAULT, MARGIN_DEFAULT, MARGIN_DEFAULT, MARGIN_DEFAULT}
  DefineVariable    hDevMode,           HANDLE,     0           ;Printer settings
  DefineVariable    hDevNames,          HANDLE,     0

  DefineVariable    Draw,               DRAW_STATE, {}
  DefineVariable    DrawBackup,         DRAW_STATE, {}          ;State before the preview
  DefineVariable    fDrawPreview,       DWORD,      FALSE
  DefineVariable    dSelected,          DWORD,      0           ;Index in Draw.dFillColors
  DefineVariable    dPalette,           DWORD,      GRID_MAX*GRID_MAX dup(COLOR_EMPTY)
ObjectEnd

include RibbonApp_Ribbon.inc                            ;Connection to the ribbon framework
include RibbonApp_Theme.inc                             ;Light and dark colors
include RibbonApp_Keys.inc                              ;Keyboard shortcuts
include RibbonApp_Drawing.inc                           ;Application methods of the drawing view
include RibbonApp_Text.inc                              ;Application methods of the text view
include RibbonApp_Print.inc                             ;Printing and page setup


; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalizes the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  .if [xsi].pUIApplication != NULL                      ;Normally already released in OnDestroy
    OCall [xsi].pUIApplication::AppRibbon.Release
    m2z [xsi].pUIApplication
  .endif
  OCall xsi.PrintFree
  .if [xsi].hAccelerators != 0
    invoke DestroyAcceleratorTable, [xsi].hAccelerators
    m2z [xsi].hAccelerators
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD

  SetObject xsi
  ACall xsi.Init
  mov dWndWidth, 1100                                   ;Default creation width
  mov dWndHeight, 700                                   ;Default creation height

  mov dWndPosX, $32($invoke(CenterForm, dWndWidth,  $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))

  invoke CreateWindowEx, WS_EX_LEFT or WS_EX_APPWINDOW, \
                         offset szRibbonApp, offset szAppTitle, \
                         WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf

  OCall xsi.TextCreate
  .if eax == FALSE
    invoke MessageBox, [xsi].hWnd, $OfsCStr("The RichEdit control could not be created."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
    .if [xsi].hWnd != 0
      invoke DestroyWindow, [xsi].hWnd
    .else
      invoke PostQuitMessage, 0
    .endif
    ExitMethod
  .endif
  OCall xsi.RecentLoad
  OCall xsi.PrintLoad
  OCall xsi.ThemeLoad
  OCall xsi.KeysCreate
  ;Example palette of the line color picker, until it is replaced by the colors of the shapes
  invoke MemClone, addr [xsi].dPalette, offset DefPalette, GRID_MAX*GRID_MAX*sizeof(DWORD)
  invoke MemClone, addr [xsi].Draw.dFillColors, offset DefFills, \
                   GRID_MAX*GRID_MAX*sizeof(DWORD)

  mov [xsi].pUIApplication, $New(AppRibbon)
  OCall xax::AppRibbon.Init, xsi, [xsi].hWnd, $OfsCStrW("APPLICATION_RIBBON")
  .if FAILED(eax)
    ;Without the ribbon, the application has no commands => inform and quit
    invoke MessageBox, [xsi].hWnd, $OfsCStr("The ribbon could not be loaded."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
    .if [xsi].hWnd != 0
      invoke DestroyWindow, [xsi].hWnd                  ;OnDestroy releases the UIApplication,
    .else                                               ;  WM_NCDESTROY ends the message loop
      OCall [xsi].pUIApplication::AppRibbon.Release
      m2z [xsi].pUIApplication
      invoke PostQuitMessage, 0
    .endif
  .else
    OCall [xsi].pUIApplication::AppRibbon.LoadSettings
    OCall xsi.KeysShow
    OCall xsi.ShowDrawing, FALSE
    OCall xsi.ThemeApply
    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL        ;Show the window
    invoke UpdateWindow, [xsi].hWnd                     ;Update if necessary
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetViewRect
; Purpose:    Return the part of the client area that is not covered by the ribbon.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method Application.GetViewRect, uses xsi, pRect:PRECT
  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, pRect
  mov xcx, [xsi].pUIApplication
  .if xcx != NULL
    mov xax, pRect
    m2m [xax].RECT.top, [xcx].$Obj(AppRibbon).dRibbonHeight, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Invalidate
; Purpose:    Let the ribbon ask for properties of a command again.
; Arguments:  See AppRibbon.Invalidate.
; Return:     Nothing.

Method Application.Invalidate, uses xsi, dCommandID:DWORD, dFlags:DWORD, pKey:POINTER
  SetObject xsi
  .if [xsi].pUIApplication != NULL
    OCall [xsi].pUIApplication::AppRibbon.Invalidate, dCommandID, dFlags, pKey
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.IsCommandEnabled
; Purpose:    Check if a command can be used now.
; Arguments:  Arg1: Command ID.
; Return:     eax = TRUE if enabled, otherwise FALSE.

Method Application.IsCommandEnabled, uses xsi, dCommandID:DWORD
  SetObject xsi
  mov ecx, dCommandID
  mov eax, TRUE
  .if ecx == IDM_BORDERSIZE
    .if [xsi].Draw.dBorderStyle != BORDER_SOLID         ;Dashed lines are always 1 pixel wide
      xor eax, eax
    .endif

  .elseif (ecx >= IDM_SAVE && ecx <= IDM_SAVEASTXT) || (ecx >= IDM_CUT && ecx <= IDM_SELECTALL) || \
          (ecx >= IDM_DELETE && ecx <= IDM_REDO) || (ecx >= IDM_BULLETS && ecx <= IDM_INDENT) || \
          (ecx >= IDM_PRINTMENU && ecx <= IDM_PAGESETUP) || ecx == IDM_ZOOMIN || \
          ecx == IDM_ZOOMOUT || ecx == IDM_ZOOM
    .if [xsi].fDrawing != FALSE                         ;Commands of the text
      xor eax, eax
    .elseif ecx == IDM_CUT || ecx == IDM_COPY || ecx == IDM_DELETE
      OCall xsi.TextIsSelected
    .elseif ecx == IDM_UNDO
      invoke SendMessage, [xsi].hText, EM_CANUNDO, 0, 0
    .elseif ecx == IDM_REDO
      invoke SendMessage, [xsi].hText, EM_CANREDO, 0, 0
    .endif
    .if eax != 0
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Layout
; Purpose:    Adapt the views to the size of the window and the ribbon.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xsi
  local Rct:RECT, dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  .if [xsi].hText != 0
    OCall xsi.GetViewRect, addr Rct
    mov ecx, Rct.right
    sub ecx, Rct.left
    mov dWidth, ecx
    mov eax, Rct.bottom
    sub eax, Rct.top
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov dHeight, eax
    invoke SetWindowPos, [xsi].hText, 0, Rct.left, Rct.top, dWidth, dHeight, \
                         SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  OCall xsi.DrawInvalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cBuffer[MAX_PATH]:CHR, Dlg:$Obj(DialogAbout)

  SetObject xsi
  mov eax, DWORD ptr wParam
  shr eax, 16
  .if eax == 1 && lParam == 0                           ;Shortcuts don't know the state of a command
    movzx eax, WORD ptr wParam
    OCall xsi.IsCommandEnabled, eax
    .if eax == FALSE
      ExitMethod
    .endif
  .endif
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif ax == IDM_ABOUT
    New Dlg::DialogAbout
    invoke LoadIcon, hInstance, $OfsCStr("ICON_APP")    ;Shared icon, must not be destroyed
    OCall Dlg::DialogAbout.Init, xsi, [xsi].hWnd, xax, offset szAboutText
    OCall Dlg::DialogAbout.Show
    OCall Dlg::DialogAbout.Done
    xor eax, eax

  .elseif ax == IDC_TEXT                                ;Notification of the RichEdit control
    shr eax, 16
    .if eax == EN_CHANGE && [xsi].fTextPreview == FALSE
      OCall xsi.TextShowName
      OCall xsi.Invalidate, IDM_UNDO, UI_INVALIDATIONS_STATE, NULL
      OCall xsi.Invalidate, IDM_REDO, UI_INVALIDATIONS_STATE, NULL
    .endif
    xor eax, eax

  .elseif ax == IDM_NEW
    .if $OCall(xsi.DocQueryDiscard) != FALSE
      OCall xsi.TextClear
      OCall xsi.ShowDrawing, FALSE
    .endif
    xor eax, eax

  .elseif ax == IDM_OPEN
    .if $OCall(xsi.DocQueryDiscard) != FALSE
      OCall xsi.DocBrowse
      .if eax != FALSE
        OCall xsi.ShowDrawing, FALSE
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_RECENT                              ;lParam = index
    .if lParam < RECENT_COUNT
      imul eax, DWORD ptr lParam, MAX_PATH*sizeof(CHR)
      invoke lstrcpyn, addr cBuffer, addr [xsi].cRecent[xax], MAX_PATH  ;The list will change
      .if cBuffer[0] != 0 && $OCall(xsi.DocQueryDiscard) != FALSE
        OCall xsi.DocOpen, addr cBuffer
        .if eax != FALSE
          OCall xsi.ShowDrawing, FALSE
        .else
          OCall xsi.RecentRemove, addr cBuffer
        .endif
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_SAVE || ax == IDM_SAVEALL           ;There is only one document
    OCall xsi.DocSaveCurrent
    xor eax, eax

  .elseif ax == IDM_SAVEAS || ax == IDM_SAVEASRTF
    OCall xsi.DocSaveAs, FILE_TYPE_RTF
    xor eax, eax

  .elseif ax == IDM_SAVEASTXT
    OCall xsi.DocSaveAs, FILE_TYPE_TXT
    xor eax, eax

  .elseif ax == IDM_CUT
    invoke SendMessage, [xsi].hText, WM_CUT, 0, 0
    xor eax, eax

  .elseif ax == IDM_COPY
    invoke SendMessage, [xsi].hText, WM_COPY, 0, 0
    xor eax, eax

  .elseif ax == IDM_PASTE
    invoke SendMessage, [xsi].hText, WM_PASTE, 0, 0
    xor eax, eax

  .elseif ax == IDM_SELECTALL
    invoke SendMessage, [xsi].hText, EM_SETSEL, 0, -1
    xor eax, eax

  .elseif ax == IDM_DELETE
    invoke SendMessage, [xsi].hText, WM_CLEAR, 0, 0
    xor eax, eax

  .elseif ax == IDM_UNDO
    invoke SendMessage, [xsi].hText, EM_UNDO, 0, 0
    xor eax, eax

  .elseif ax == IDM_REDO
    invoke SendMessage, [xsi].hText, EM_REDO, 0, 0
    xor eax, eax

  .elseif ax >= IDM_BULLETS && ax <= IDM_INDENT
    movzx eax, ax
    OCall xsi.ParaExecute, eax
    xor eax, eax

  .elseif ax == IDM_ZOOMIN
    OCall xsi.TextGetZoom
    add eax, ZOOM_STEP
    OCall xsi.TextSetZoom, eax
    xor eax, eax

  .elseif ax == IDM_ZOOMOUT
    OCall xsi.TextGetZoom
    sub eax, ZOOM_STEP
    OCall xsi.TextSetZoom, eax
    xor eax, eax

  .elseif ax == IDM_ZOOM                                ;Posted by ZoomExecute
    invoke MessageBox, [xsi].hWnd, $OfsCStr("The zoom value must be a number from 25 to 500."), \
                       offset szAppTitle, MB_OK or MB_ICONWARNING
    OCall xsi.TextShowZoom
    xor eax, eax

  .elseif ax == IDM_PRINT || ax == IDM_PRINTNOW
    xor edx, edx
    cmp ax, IDM_PRINT
    sete dl
    OCall xsi.PrintDocument, edx
    xor eax, eax

  .elseif ax == IDM_PAGESETUP
    OCall xsi.PrintPageSetup
    xor eax, eax

  .elseif ax >= IDM_THEMELIGHT && ax <= IDM_THEMESYSTEM
    movzx eax, ax
    sub eax, IDM_THEMELIGHT
    OCall xsi.ThemeSet, eax
    xor eax, eax

  .elseif ax == IDM_DRAWING
    xor eax, eax
    cmp [xsi].fDrawing, FALSE
    sete al
    OCall xsi.ShowDrawing, eax
    xor eax, eax

  .elseif ax >= IDM_SHAPES && ax <= IDM_CLEARCOLORS
    movzx eax, ax
    OCall xsi.DrawCommand, eax
    xor eax, eax

  .elseif ax == IDM_HELP || ax == IDM_HELPBUTTON
    invoke ExpandEnvironmentStrings, $OfsCStr("%OBJASM_PATH%\Help\ObjAsm_Reference_Volume-I.pdf"), \
                                     addr cBuffer, lengthof(cBuffer)
    invoke PdfView, [xsi].hWnd, addr cBuffer, NULL
    xor eax, eax

  .elseif ax == IDM_HOME
    invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), $OfsCStr("http://objasm.x10host.com"), \
                         NULL, NULL, SW_SHOWNORMAL
    xor eax, eax

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.QueryClose
  .if eax != FALSE
    invoke DefWindowProc, [xsi].hWnd, WM_CLOSE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnColorizationChanged
; Purpose:    Event procedure for WM_DWMCOLORIZATIONCOLORCHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnColorizationChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pUIApplication != NULL
    OCall xsi.ThemeApply
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnContextMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  mov xax, [xsi].hText
  .if wParam == xax && [xsi].fDrawing == FALSE
    movsx eax, WORD ptr lParam[0]
    mov Pnt.x, eax
    movsx eax, WORD ptr lParam[2]
    mov Pnt.y, eax
    .if DWORD ptr lParam == -1                          ;Keyboard => use the caret position
      invoke GetCaretPos, addr Pnt
      invoke ClientToScreen, [xsi].hText, addr Pnt
    .endif
    OCall [xsi].pUIApplication::AppRibbon.ShowContextMenu, IDM_CONTEXTMAP, Pnt.x, Pnt.y
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_CONTEXTMENU, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
;             The ribbon framework must be destroyed while the host window still exists.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pUIApplication != NULL
    OCall [xsi].pUIApplication::AppRibbon.SaveSettings
    OCall [xsi].pUIApplication::AppRibbon.Release   ;Destroys the ribbon and the UIApplication
    m2z [xsi].pUIApplication
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEndSession
; Purpose:    Event procedure for WM_ENDSESSION message. The process ends without WM_DESTROY.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnEndSession, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE && [xsi].pUIApplication != NULL
    OCall [xsi].pUIApplication::AppRibbon.SaveSettings
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Nonzero, the views paint their whole area.

Method Application.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnIdle
; Purpose:    Called when there are no more messages.
; Arguments:  Arg1: Number of times OnIdle was called since the last processed message.
; Return:     eax = Zero to stop getting more OnIdle calls.

Method Application.OnIdle, uses xsi, xCount:XWORD
  SetObject xsi
  .if [xsi].hText != 0
    OCall xsi.TextShowZoom                              ;The mouse wheel doesn't notify the parent
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnLButtonDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].fDrawing != FALSE
    mov eax, DWORD ptr lParam
    movsx ebx, ax
    sar eax, 16
    OCall xsi.DrawSelect, ebx, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, lParam
  mov xax, [xsi].hText
  .if xax != 0 && [xcx].NMHDR.hwndFrom == xax && [xcx].NMHDR.code == EN_SELCHANGE
    OCall xsi.TextUpdateRibbon
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT

  SetObject xsi
  invoke BeginPaint, [xsi].hWnd, addr PS
  .if [xsi].fDrawing != FALSE                           ;Otherwise covered by the RichEdit control
    OCall xsi.DrawPaint, PS.hdc
  .endif
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnQueryEndSession
; Purpose:    Event procedure for WM_QUERYENDSESSION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE to allow the session to end, FALSE to block it.

Method Application.OnQueryEndSession, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.QueryClose
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].fDrawing == FALSE && [xsi].hText != 0
    invoke SetFocus, [xsi].hText
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  local fApply:DWORD

  SetObject xsi
  m2z fApply
  .if wParam == SPI_SETHIGHCONTRAST
    mov fApply, TRUE
  .elseif lParam != 0
    invoke lstrcmpi, lParam, $OfsCStr("ImmersiveColorSet")
    .if eax == 0
      mov fApply, TRUE
    .endif
  .endif
  .if fApply != FALSE && [xsi].pUIApplication != NULL
    OCall xsi.ThemeApply
  .endif
  ACall xsi.OnSettingChange, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != SIZE_MINIMIZED
    OCall xsi.Layout
  .endif
  ACall xsi.OnSize, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.QueryClose
; Purpose:    Ask if the application may be closed.
; Arguments:  None.
; Return:     eax = TRUE if it may be closed, otherwise FALSE.

Method Application.QueryClose, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hText, EM_GETMODIFY, 0, 0
  .if eax != 0
    OCall xsi.DocQueryDiscard
  .else
    invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                       MB_YESNO or MB_ICONQUESTION
    .if eax == IDNO
      xor eax, eax
    .else
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RibbonExecute
; Purpose:    Handle a control of the ribbon that carries a value.
; Arguments:  Arg1: Command ID.
;             Arg2: UI_EXECUTIONVERB_xxx.
;             Arg3: -> Property key or NULL.
;             Arg4: -> PROPVARIANT or NULL.
;             Arg5: -> IUISimplePropertySet or NULL.
; Return:     eax = TRUE if handled, FALSE for simple commands.

Method Application.RibbonExecute, uses xsi, dCommandID:DWORD, dVerb:DWORD, pKey:POINTER, \
                                             pValue:POINTER, pProperties:POINTER
  SetObject xsi
  mov eax, dCommandID
  .if eax == IDM_FONT
    OCall xsi.FontExecute, dVerb, pProperties
    mov eax, TRUE

  .elseif eax == IDM_RECENT
    mov xcx, pKey
    mov xdx, pValue
    .if dVerb == UI_EXECUTIONVERB_EXECUTE && xcx != NULL && xdx != NULL
      .if DWORD ptr [xcx] == UIKEY_SELECTEDITEM && [xdx].VARIANT.vt == VT_UI4
        mov eax, DWORD ptr [xdx].VARIANT.lVal
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_RECENT, xax
      .elseif DWORD ptr [xcx] == UIKEY_RECENTITEMS      ;Pins changed
        OCall xsi.RecentPin, xdx
      .endif
    .endif
    mov eax, TRUE

  .elseif eax == IDM_ZOOM
    OCall xsi.ZoomExecute, dVerb, pValue, pProperties
    mov eax, TRUE

  .elseif eax == IDM_SHAPES || eax == IDM_BORDERSTYLE || eax == IDM_BORDERSIZE || \
          eax == IDM_GRID || (eax >= IDM_FILLCOLOR && eax <= IDM_BACKCOLOR)
    OCall xsi.DrawExecute, eax, dVerb, pKey, pValue, pProperties
    mov eax, TRUE

  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RibbonUpdate
; Purpose:    Return a property of a command.
; Arguments:  Arg1: Command ID.
;             Arg2: -> Property key.
;             Arg3: -> Current PROPVARIANT. Can be NULL.
;             Arg4: -> New PROPVARIANT.
; Return:     eax = HRESULT.

Method Application.RibbonUpdate, uses xbx xsi, dCommandID:DWORD, pKey:POINTER, pCurValue:POINTER, \
                                               pNewValue:POINTER
  local pStore:POINTER

  SetObject xsi
  mov xcx, pKey
  mov ebx, DWORD ptr [xcx]                              ;ebx = UIKEY_xxx
  mov eax, dCommandID
  .if ebx == UIKEY_ENABLED
    OCall xsi.IsCommandEnabled, eax
    invoke SetPropBool, pNewValue, eax

  .elseif ebx == UIKEY_BOOLEANVALUE && eax == IDM_DRAWING
    invoke SetPropBool, pNewValue, [xsi].fDrawing

  .elseif ebx == UIKEY_BOOLEANVALUE && eax >= IDM_BULLETS && eax <= IDM_RIGHT
    OCall xsi.ParaIsActive, eax
    invoke SetPropBool, pNewValue, eax

  .elseif ebx == UIKEY_BOOLEANVALUE && eax >= IDM_THEMELIGHT && eax <= IDM_THEMESYSTEM
    sub eax, IDM_THEMELIGHT
    xor edx, edx
    cmp eax, [xsi].dTheme
    sete dl
    invoke SetPropBool, pNewValue, edx

  .elseif ebx == UIKEY_TOOLTIPTITLE
    OCall xsi.KeysGetTitle, eax
    .if xax != NULL
      invoke SetPropString, pNewValue, xax
    .else
      mov eax, E_NOTIMPL
    .endif

  .elseif eax == IDM_ZOOM
    OCall xsi.ZoomUpdate, ebx, pCurValue, pNewValue

  .elseif ebx == UIKEY_RECENTITEMS
    OCall xsi.RecentGetItems, pNewValue

  .elseif ebx == UIKEY_FONTPROPERTIES
    mov eax, E_POINTER
    mov xcx, pCurValue
    .if xcx != NULL && POINTER ptr [xcx].VARIANT.lVal != NULL
      mov xcx, POINTER ptr [xcx].VARIANT.lVal
      ICall xcx::IUnknown.QueryInterface, offset IID_IPropertyStore, addr pStore
      .if SUCCEEDED(eax)
        OCall xsi.FontToStore, pStore
        invoke SetPropUnknown, pNewValue, pStore
        ICall pStore::IPropertyStore.Release
        xor eax, eax
      .endif
    .endif

  .elseif eax >= IDM_SHAPES && eax <= IDM_CLEARCOLORS
    OCall xsi.DrawUpdate, eax, ebx, pCurValue, pNewValue

  .else
    mov eax, E_NOTIMPL                                  ;Use the value of the markup
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowDrawing
; Purpose:    Switch between the text and the drawing.
; Arguments:  Arg1: TRUE = drawing, FALSE = text.
; Return:     Nothing.

Method Application.ShowDrawing, uses xsi, fDrawing:DWORD
  SetObject xsi
  m2m [xsi].fDrawing, fDrawing, eax
  .if eax != FALSE
    OCall [xsi].pUIApplication::AppRibbon.SetModes, UI_MODE_COMMON or UI_MODE_DRAWING
    invoke ShowWindow, [xsi].hText, SW_HIDE
    invoke SetFocus, [xsi].hWnd
  .else
    OCall [xsi].pUIApplication::AppRibbon.SetModes, UI_MODE_COMMON or UI_MODE_TEXT
    invoke ShowWindow, [xsi].hText, SW_SHOW
    invoke SetFocus, [xsi].hText
  .endif
  OCall xsi.Layout
  OCall xsi.Invalidate, UI_ALL_COMMANDS, UI_INVALIDATIONS_STATE, NULL
  OCall xsi.Invalidate, IDM_DRAWING, UI_INVALIDATIONS_VALUE, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the Application window class with the operating system.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup
  local WC:WNDCLASSEX, hBmp:HBITMAP

  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  mov hBmp, $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_BACKGROUND"))
  mov WC.hbrBackground, $invoke(CreatePatternBrush, hBmp)
  invoke DeleteObject, hBmp                             ;The brush keeps its own copy
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szRibbonApp, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd
