; ==================================================================================================
; Title:      TextViewControls_Main.inc
; Author:     G. Friedrich
; Version:    See TextViewControls.asm
; Purpose:    ObjAsm TextView Controls demo application.
; ==================================================================================================


CLSSTYLE equ CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT or CS_VREDRAW or CS_HREDRAW;or CS_DROPSHADOW

CStr szApplication, "OAC_Application"


Object Application, ApplicationID, SdiApp
  RedefineMethod    Init
  StaticMethod      Startup
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    OnGetMinMaxInfo,  WPARAM, LPARAM

  VirtualEvent      OnCommand,        WM_COMMAND
  VirtualEvent      OnClose,          WM_CLOSE
  VirtualEvent      OnQueryEndSession, WM_QUERYENDSESSION
  VirtualEvent      OnCtlColorStatic, WM_CTLCOLORSTATIC
  VirtualEvent      OnNotify,         WM_NOTIFY
  VirtualEvent      OnTimer,          WM_TIMER
  VirtualEvent      OnKeyDown,        WM_KEYDOWN

  StaticMethod      OnControlClick,   DWORD
  StaticMethod      RefreshView
  StaticMethod      SetControlText,   DWORD, POINTER
  StaticMethod      ShowDropDown

  DefineVariable    pTextView,  $ObjPtr(TextView)

  DefineVariable    dRadioBtn1,       DWORD,    TRUE
  DefineVariable    dRadioBtn2,       DWORD,    FALSE
  DefineVariable    dCheckBox1,       DWORD,    FALSE
  DefineVariable    dCheckBox2,       DWORD,    FALSE
  DefineVariable    dProgress,        DWORD,    0       ;0..100 %
  DefineVariable    dToggle,          DWORD,    TRUE    ;Toggle switch on/off
  DefineVariable    dRating,          DWORD,    3       ;0..5 stars
  DefineVariable    dSlider,          DWORD,    5       ;0..10
  DefineVariable    dTab,             DWORD,    0       ;Selected tab 0..2
  DefineVariable    dLed,             DWORD,    0       ;0 = online, 1 = busy, 2 = offline
  DefineVariable    dCrumb,           DWORD,    3       ;Last breadcrumb part shown 0..3
  DefineVariable    dFontSwitch,      DWORD,    TRUE    ;Font switch on/off
  DefineVariable    hSwitchFont,      HANDLE,   0       ;Embedded font "OA Controls"
  DefineVariable    dSwitchFont,      DWORD,    0       ;FONT_xxx
  DefineVariable    dFcComboEntry,    DWORD,    -1      ;TVENTRY index of the drop-down text
  ;States of the controls made of the embedded font, accessed by index (FCV_xxx): keep them
  ;together and in this order.
  DefineVariable    dFcSwitch2,       DWORD,    1       ;FCV_SWITCH2  0/1
  DefineVariable    dFcCheck,         DWORD,    1       ;FCV_CHECK    0 = unchecked, 1 = checked, 2 = mixed
  DefineVariable    dFcRadio,         DWORD,    0       ;FCV_RADIO    selected option 0/1
  DefineVariable    dFcRating,        DWORD,    7       ;FCV_RATING   0..10 half stars
  DefineVariable    dFcTree1,         DWORD,    0       ;FCV_TREE1    0 = closed, 1 = open
  DefineVariable    dFcTree2,         DWORD,    1       ;FCV_TREE2
  DefineVariable    dFcSpin,          DWORD,    5       ;FCV_SPIN     0..FC_SPIN_MAX
  DefineVariable    dFcPage,          DWORD,    3       ;FCV_PAGE     1..FC_PAGE_MAX
  DefineVariable    dFcCombo,         DWORD,    0       ;FCV_COMBO    0..3
  DefineVariable    dFcLed,           DWORD,    1       ;FCV_LED      0 = idle, 1 = ready, 2 = warning, 3 = error
  DefineVariable    dFcEye,           DWORD,    0       ;FCV_EYE      1 = password visible
  DefineVariable    dFcSort,          DWORD,    0       ;FCV_SORT     0 = ascending, 1 = descending
  DefineVariable    dFcPin,           DWORD,    1       ;FCV_PIN      1 = pinned
ObjectEnd


.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

VIEW_CTRL_ID    equ   165874
WND_DEF_WIDTH   equ   1000                          ;Creation size: fits a typical laptop screen
WND_DEF_HEIGHT  equ   700                           ;  (1366x768 or 1920x1080 at 125%, minus taskbar).
                                                    ;  Limited to the work area. The window can be
                                                    ;  resized and maximized freely.
WND_MIN_WIDTH   equ   400
WND_MIN_HEIGHT  equ   200

;Progress bar prototypes
TIMER_PROGRESS        equ   1                         ;Timer ID
TIMER_PROGRESS_MS     equ   50                        ;Timer period => 5 s from 0 to 100 %
TXT_PROGRESS_BAR      equ   10                        ;[TXT 10]: bar made of block characters
TXT_PROGRESS_PERCENT  equ   11                        ;[TXT 11]: percentage text
DRAW_PROGRESS_BAR     equ   20                        ;{DRAW 20}: bar drawn by OnNotify
PROGRESS_CELLS        equ   20                        ;Character cells of the text bar

;More controls: TXT (text callback) and APP (click) IDs
TXT_TOGGLE_ON         equ   30                        ;Green track, shown when on
TXT_TOGGLE_OFF        equ   32                        ;Grey track, shown when off
TXT_TOGGLE_STATE      equ   33                        ;" On" / " Off"
TXT_TOGGLE_KNOB_ON    equ   34                        ;Green knob, shown when on
TXT_TOGGLE_KNOB_OFF   equ   35                        ;Grey knob, shown when off
APP_TOGGLE            equ   30

TXT_RATING_FIRST      equ   41                        ;Stars 1..5 = TXT 41..45
TXT_RATING_LAST       equ   45
TXT_RATING_VALUE      equ   46                        ;" 3 / 5"
APP_RATING_FIRST      equ   41                        ;Stars 1..5 = APP 41..45
APP_RATING_LAST       equ   45
RATING_MAX            equ   5

TXT_SLIDER_FIRST      equ   50                        ;Positions 0..10 = TXT 50..60
TXT_SLIDER_LAST       equ   60
TXT_SLIDER_VALUE      equ   63
TXT_SLIDER_KNOB_FIRST equ   110                       ;Knob at positions 0..10 = TXT 110..120
TXT_SLIDER_KNOB_LAST  equ   120
APP_SLIDER_FIRST      equ   50                        ;Positions 0..10 = APP 50..60
APP_SLIDER_LAST       equ   60
APP_SLIDER_DEC        equ   61                        ;Left arrow
APP_SLIDER_INC        equ   62                        ;Right arrow
SLIDER_MAX            equ   10

TXT_TAB_FIRST         equ   70                        ;Tab n: TXT 70+2n selected look, 71+2n normal look
TXT_TAB_LAST          equ   75
TXT_TAB_CONTENT       equ   77
APP_TAB_FIRST         equ   70                        ;Tabs 0..2 = APP 70..72
APP_TAB_LAST          equ   72

TXT_LED_FIRST         equ   80                        ;Green, yellow, red LED = TXT 80..82
TXT_LED_LAST          equ   82
TXT_LED_STATE         equ   83
APP_LED               equ   80
LED_COUNT             equ   3

TXT_BOX_TOP           equ   90
TXT_BOX_TEXT_FIRST    equ   91                        ;Text lines = TXT 91..93
TXT_BOX_TEXT_LAST     equ   93
TXT_BOX_BOTTOM        equ   94
BOX_INNER             equ   24                        ;Characters between the vertical borders

TXT_CRUMB_FIRST       equ   100                       ;Part n: TXT 100+2n, separator before it 99+2n
TXT_CRUMB_LAST        equ   106
APP_CRUMB_FIRST       equ   100                       ;Parts 0..3 = APP 100..103
APP_CRUMB_LAST        equ   103
APP_CRUMB_RESET       equ   104
CRUMB_LAST            equ   3

;Switch made of glyphs of the embedded font "OA Controls" (Res\OAControls.ttf, resource FONT_CONTROLS)
TXT_FS_ON             equ   130                       ;Switch glyph, shown when on
TXT_FS_OFF            equ   131                       ;Switch glyph, shown when off
TXT_FS_STATE          equ   140                       ;" On" / " Off"
TXT_FS_FONT           equ   141                       ;Font status text
APP_FSWITCH           equ   130
FONT_NOT_LOADED       equ   0                         ;dSwitchFont values
FONT_GLYPH_MISSING    equ   1
FONT_GLYPH_OK         equ   2

;Controls made of glyphs of the embedded font "OA Controls"
FCV_SWITCH2           equ   0                         ;Indices of the state variables dFcXxx
FCV_CHECK             equ   1
FCV_RADIO             equ   2
FCV_RATING            equ   3
FCV_TREE1             equ   4
FCV_TREE2             equ   5
FCV_SPIN              equ   6
FCV_PAGE              equ   7
FCV_COMBO             equ   8
FCV_LED               equ   9
FCV_EYE               equ   10
FCV_SORT              equ   11
FCV_PIN               equ   12

FC_SPIN_MAX           equ   20
FC_PAGE_MAX           equ   10
FC_COMBO_COUNT        equ   4                         ;Items of the drop-down list
DD_TXT_FIRST          equ   300                       ;Drop-down popup: item n uses TXT 300+2n
DD_TXT_SPACER         equ   320                       ;  and its arrow spacer TXT 320+2n
                                                      ;  (highlighted) and TXT 301+2n (normal)
DD_VIEW_ID            equ   1                         ;Control ID of the TextView in the popup

OP_EQ                 equ   0                         ;Glyph shown if state = value
OP_NE                 equ   1                         ;Glyph shown if state <> value
OP_GE                 equ   2                         ;Glyph shown if state >= value
OP_LT                 equ   3                         ;Glyph shown if state < value

ACT_TOGGLE            equ   0                         ;state = state xor 1
ACT_SET               equ   1                         ;state = param
ACT_CYCLE             equ   2                         ;state = (state + 1) mod param
ACT_INC               equ   3                         ;state = state + 1, up to param
ACT_DEC               equ   4                         ;state = state - 1, down to param
ACT_STAR              equ   5                         ;param = star n: 2n - 1 (half), clicked again 2n
ACT_DROPDOWN          equ   6                         ;Show a popup menu with param items

TXT_FC_FIRST          equ   150                       ;Glyph looks, see GlyphLooks
TXT_FC_LAST           equ   187
TXT_FC_SPIN           equ   200                       ;Texts computed from the states
TXT_FC_PAGE           equ   201
TXT_FC_COMBO          equ   202
TXT_FC_LED            equ   203
TXT_FC_PWD            equ   204
TXT_FC_CHECK          equ   205
APP_FC_FIRST          equ   150                       ;Click areas, see GlyphActions
APP_FC_COMBO          equ   165                       ;Drop-down list
APP_FC_LAST           equ   169

GLOOK struct                                          ;One look (glyph) of a control
  xVar      POINTER   ?                               ;FCV_xxx
  xOp       POINTER   ?                               ;OP_xxx
  xValue    POINTER   ?                               ;Compared with the state
  pText     POINTER   ?                               ;-> WIDE glyph string
GLOOK ends

GACT struct                                           ;Click action of a control
  xVar      POINTER   ?                               ;FCV_xxx
  xAction   POINTER   ?                               ;ACT_xxx
  xParam    POINTER   ?
GACT ends

LoadEmbeddedFont proto :POINTER                       ;Defined below, used in Application.Init
GlyphAvailable proto :POINTER, :DWORD                 ;Defined below, used in Application.Init

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD
  local CRect:RECT, WorkArea:RECT

  SetObject xsi
  ACall xsi.Init

  ;Load the embedded fonts from the resources before the TextView creates its fonts. They are
  ;private to this process and released by Windows when the process ends. All fonts of the markup
  ;are either embedded or part of Windows (Segoe UI, Segoe UI Symbol, Lucida Sans Unicode, Webdings).
  invoke LoadEmbeddedFont, $OfsCStr("FONT_MONO")         ;"OA Mono": subset of Cascadia Mono
  invoke LoadEmbeddedFont, $OfsCStr("FONT_BLOCKS")       ;"OA Blocks": subset of DejaVu Sans Mono
  mov [xsi].dSwitchFont, FONT_NOT_LOADED
  mov [xsi].hSwitchFont, $invoke(LoadEmbeddedFont, $OfsCStr("FONT_CONTROLS"))
  .if xax != 0
    mov [xsi].dSwitchFont, FONT_GLYPH_MISSING
    .if $invoke(GlyphAvailable, offset wszFaceSwitch, 0F5D6h) != FALSE
      mov [xsi].dSwitchFont, FONT_GLYPH_OK
    .endif
  .endif

  ;Window size and position: limited to the work area (screen without the taskbar) and centered
  ;in it. CenterForm can't be used here: if the window is larger than the screen (e.g. a notebook
  ;with 768 pixels), its unsigned result places the window at y = 32767, outside of the screen.
  invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr WorkArea, 0
  mov eax, WorkArea.right
  sub eax, WorkArea.left                                ;eax = work area width
  mov ecx, WND_DEF_WIDTH                                ;Default creation width
  .if ecx > eax
    mov ecx, eax                                        ;Not wider than the work area
  .endif
  mov dWndWidth, ecx
  sub eax, ecx                                          ;Free space >= 0
  shr eax, 1
  add eax, WorkArea.left
  mov dWndPosX, eax

  mov eax, WorkArea.bottom
  sub eax, WorkArea.top                                 ;eax = work area height
  mov ecx, WND_DEF_HEIGHT                               ;Default creation height
  .if ecx > eax
    mov ecx, eax                                        ;Not higher than the work area
  .endif
  mov dWndHeight, ecx
  sub eax, ecx                                          ;Free space >= 0
  shr eax, 1
  add eax, WorkArea.top
  mov dWndPosY, eax

  invoke CreateWindowEx, WS_EX_LEFT or WS_EX_APPWINDOW, \
                         offset szApplication, offset szCaption, \
                         WS_OVERLAPPEDWINDOW, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, \
                         NULL, NULL, hInstance, pSelf
  invoke GetClientRect, [xsi].hWnd, addr CRect

  %invoke CreateWindowEx, 0, offset cTextViewClass&TARGET_STR_AFFIX, offset szMarkupText, \
                         WS_CHILD or WS_VISIBLE, \
                         CRect.left, CRect.top, CRect.right, CRect.bottom, \
                         [xsi].hWnd, VIEW_CTRL_ID, hInstance, 0
  .if xax != 0
    mov [xsi].pTextView, $invoke(SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0)
    mov [xax].$Obj(TextView).dZoomKeys, TVZK_CONTROL    ;Zoom with CONTROL + mouse wheel only
    invoke SetTimer, [xsi].hWnd, TIMER_PROGRESS, TIMER_PROGRESS_MS, NULL  ;Animate the bars
    invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL        ;Show the window
    invoke UpdateWindow, [xsi].hWnd                     ;Update if necessary
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cBuffer[MAX_PATH]:CHR, Dlg:$Obj(DialogAbout), hIcon:HICON

  SetObject xsi
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif ax == IDM_ABOUT
    New Dlg::DialogAbout
    mov hIcon, $invoke(LoadIcon, hInstance, offset szIcoName)
    OCall Dlg::DialogAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall Dlg::DialogAbout.Show
    OCall Dlg::DialogAbout.Done
    invoke DestroyIcon, hIcon
    xor eax, eax

  .elseif ax == IDM_HELP
    invoke ExpandEnvironmentStrings, $OfsCStr("%OBJASM_PATH%\Help\ObjAsm_Reference_Volume-I.pdf"), \
                                     addr cBuffer, lengthof(cBuffer)
    invoke PdfView, [xsi].hWnd, addr cBuffer, $OfsCStr("Introduction")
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
  invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                     MB_YESNO or MB_ICONQUESTION
  .if eax == IDNO
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_CLOSE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnQueryEndSession
; Purpose:    Event procedure for WM_QUERYENDSESSION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the session can end, otherwise FALSE.

Method Application.OnQueryEndSession, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                     MB_YESNO or MB_ICONQUESTION
  .if eax == IDNO
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCtlColorStatic
; Purpose:    Event procedure for WM_CTLCOLORSTATIC message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero brush HANDLE.

Method Application.OnCtlColorStatic, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetBkColor, wParam, $RGB(240,240,240)
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnGetMinMaxInfo
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnGetMinMaxInfo,, wParam:WPARAM, lParam:LPARAM
  ;Only a minimum size. A maximum track size blocked resizing beyond it, and a maximized window
  ;got the same size at 0,0 instead of filling the screen.
  mov xcx, lParam
  mov [xcx].MINMAXINFO.ptMinTrackSize.x, WND_MIN_WIDTH
  mov [xcx].MINMAXINFO.ptMinTrackSize.y, WND_MIN_HEIGHT
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

TVCHAR_RB_CHECKED   equ   025C9h
TVCHAR_RB_UNCHECKED equ   025CBh

;Check boxes: glyphs of the embedded font "OA Controls" (formerly Wingdings 2 U+F052/U+F0A3, which is
;not part of Windows). Note for symbol fonts like Wingdings: DrawText maps the range 00020-000FFh to
;0F020-0F0FFh, so their characters must be given as 0F0xxh.
;http://masm32.com/board/index.php?topic=8524.msg102726#msg102726
TVCHAR_CB_CHECKED   equ   0F26Dh                      ;check-square
TVCHAR_CB_UNCHECKED equ   0F584h                      ;square

CStrW TVRadioBtnChecked, TVCHAR_RB_CHECKED
CStrW TVRadioBtnUnChecked, TVCHAR_RB_UNCHECKED
CStrW TVCheckBoxChecked, TVCHAR_CB_CHECKED
CStrW TVCheckBoxUnChecked, TVCHAR_CB_UNCHECKED

SetRBTextFrom proc uses xbx xdi pVariable:POINTER, ppText:POINTER
  mov xbx, ppText
  mov xdi, pVariable
  invoke StrDispose, PSTRINGW ptr [xbx]
  .if DWORD ptr [xdi] == FALSE
    mov xcx, offset TVRadioBtnUnChecked
  .else
    mov xcx, offset TVRadioBtnChecked
  .endif
  mov PSTRINGW ptr [xbx], $invoke(StrNewW, xcx)
  ret
SetRBTextFrom endp

SetCBTextFrom proc uses xbx xdi pVariable:POINTER, ppText:POINTER
  mov xbx, ppText
  mov xdi, pVariable
  invoke StrDispose, PSTRINGW ptr [xbx]
  .if DWORD ptr [xdi] == FALSE
    mov xcx, offset TVCheckBoxUnChecked
  .else
    mov xcx, offset TVCheckBoxChecked
  .endif
  mov PSTRINGW ptr [xbx], $invoke(StrNewW, xcx)
  ret
SetCBTextFrom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetProgressBarText
; Purpose:    Replace a TVENTRY string with a progress bar made of block characters.
;             Full cells use U+2588, the last partial cell U+258F (1/8) .. U+2589 (7/8) and the
;             empty cells a blank. The light background comes from the BGCOLOR of the style, so
;             it also fills the rest of the partial cell. The bar always has PROGRESS_CELLS
;             characters, so its width doesn't change in a monospaced font and no Calc is
;             needed after an update.
;             The font must contain all these characters with the same width. Consolas, Courier
;             New and Lucida Console lack U+2589..U+258B and U+258D..U+258F.
;             DejaVu Sans Mono is used, since its block glyphs are slightly larger than the
;             character cell: they fill the full cell height (like the BGCOLOR background) and
;             overlap the neighbour cells, so no seams appear between them. In Cascadia Mono
;             the blocks are about 9% lower than the cell, the background shows above them.
;             The markup uses the embedded subset "OA Blocks" (Res\OABlocks.ttf).
; Arguments:  Arg1: Progress value 0..100.
;             Arg2: -> TVENTRY.pString (TVNM_TXT.ppText).
; Return:     Nothing.

SetProgressBarText proc uses xbx xdi dValue:DWORD, ppText:POINTER
  local cBuffer[PROGRESS_CELLS + 1]:CHRW, dFull:DWORD, dPart:DWORD

  mov eax, dValue                                       ;0..100
  .if eax > 100
    mov eax, 100
  .endif
  imul eax, PROGRESS_CELLS*8
  xor edx, edx
  mov ecx, 100
  div ecx                                               ;eax = filled eighths of a cell
  mov edx, eax
  and edx, 7
  mov dPart, edx                                        ;Eighths of the partial cell
  shr eax, 3
  mov dFull, eax                                        ;Full cells
  lea xdi, cBuffer
  mov ecx, eax
  mov ax, 2588h                                         ;Full block
  rep stosw
  mov ecx, PROGRESS_CELLS
  sub ecx, dFull
  .if dPart != 0
    mov eax, 2590h
    sub eax, dPart                                      ;258Fh = 1/8 .. 2589h = 7/8
    stosw
    dec ecx
  .endif
  mov ax, 20h                                           ;Blank = empty cell (BGCOLOR shows through)
  rep stosw
  xor eax, eax
  stosw                                                 ;ZTC

  mov xbx, ppText
  invoke StrDispose, PSTRINGW ptr [xbx]
  mov PSTRINGW ptr [xbx], $invoke(StrNewW, addr cBuffer)
  ret
SetProgressBarText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetProgressPercentText
; Purpose:    Replace a TVENTRY string with the progress value, e.g. " 42 %". The text always
;             has 5 characters (right aligned number), so its width doesn't change in a monospaced font.
; Arguments:  Arg1: Progress value 0..100.
;             Arg2: -> TVENTRY.pString (TVNM_TXT.ppText).
; Return:     Nothing.

SetProgressPercentText proc uses xbx xdi dValue:DWORD, ppText:POINTER
  local cBuffer[8]:CHRW

  lea xdi, cBuffer
  mov eax, dValue
  xor edx, edx
  mov ecx, 100
  div ecx                                               ;eax = hundreds, edx = rest
  mov ebx, edx
  .if eax == 0
    mov eax, " "
  .else
    add eax, "0"
  .endif
  mov [xdi], ax
  mov eax, ebx
  xor edx, edx
  mov ecx, 10
  div ecx                                               ;eax = tens, edx = units
  .if eax == 0 && CHRW ptr [xdi] == " "
    mov eax, " "                                        ;No leading zero
  .else
    add eax, "0"
  .endif
  mov [xdi + 2], ax
  add edx, "0"
  mov [xdi + 4], dx
  mov CHRW ptr [xdi + 6], " "
  mov CHRW ptr [xdi + 8], "%"
  mov CHRW ptr [xdi + 10], 0                            ;ZTC

  mov xbx, ppText
  invoke StrDispose, PSTRINGW ptr [xbx]
  mov PSTRINGW ptr [xbx], $invoke(StrNewW, addr cBuffer)
  ret
SetProgressPercentText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawProgressBar
; Purpose:    Draw a progress bar at the position of a {DRAW} command. The bar starts at the
;             command position and is PROGRESS_CELLS characters of the {DRAW} style font wide,
;             i.e. as wide as the character bar when both use the same font. The zoom is already
;             included in the font. The bar is vertically centered on the line, using half of
;             the line height.
; Arguments:  Arg1: -> TVNM_DRAW.
;             Arg2: Progress value 0..100.
; Return:     Nothing.

DrawProgressBar proc uses xdi pDraw:PTVNM_DRAW, dValue:DWORD
  local BarRect:RECT, DoneRect:RECT, hBrush:HBRUSH

  mov xdi, pDraw
  ;Geometry
  mov eax, [xdi].TVNM_DRAW.Position.x
  mov BarRect.left, eax
  mov DoneRect.left, eax
  mov xcx, [xdi].TVNM_DRAW.pStyle                       ;Style of the {DRAW} command
  mov eax, [xcx].TVSTYLE.TextMetric.tmAveCharWidth      ;Cell width of the monospaced font
  imul eax, PROGRESS_CELLS
  add eax, BarRect.left
  mov BarRect.right, eax
  mov eax, [xdi].TVNM_DRAW.Position.y                   ;Same height as the glyph bar: the
  mov BarRect.top, eax                                  ;  text height of the {DRAW} font
  mov DoneRect.top, eax
  mov xcx, [xdi].TVNM_DRAW.pStyle
  mov edx, [xcx].TVSTYLE.TextMetric.tmHeight
  .if edx > [xdi].TVNM_DRAW.dLineHeight
    mov edx, [xdi].TVNM_DRAW.dLineHeight
  .endif
  add eax, edx
  mov BarRect.bottom, eax
  mov DoneRect.bottom, eax
  mov eax, BarRect.right
  sub eax, BarRect.left
  invoke MulDiv, eax, dValue, 100
  add eax, BarRect.left
  mov DoneRect.right, eax

  ;Background, done part and frame
  mov hBrush, $invoke(CreateSolidBrush, $RGB(230,230,230))
  invoke FillRect, [xdi].TVNM_DRAW.hDC, addr BarRect, hBrush
  invoke DeleteObject, hBrush
  mov hBrush, $invoke(CreateSolidBrush, $RGB(6,176,37))
  invoke FillRect, [xdi].TVNM_DRAW.hDC, addr DoneRect, hBrush
  invoke DeleteObject, hBrush
  mov hBrush, $invoke(CreateSolidBrush, $RGB(188,188,188))
  invoke FrameRect, [xdi].TVNM_DRAW.hDC, addr BarRect, hBrush
  invoke DeleteObject, hBrush
  ret
DrawProgressBar endp

; --------------------------------------------------------------------------------------------------
; Texts of the simulated controls. The internal TextView strings are always WIDE.
; Toggle switch and slider use Cascadia Mono for the lines (U+2500, U+2501) and the triangles
; (U+25C0, U+25B6): they share the same vertical center (34.6% of the font height above the
; baseline). The markup uses the embedded subsets "OA Mono" (Cascadia Mono, Res\OAMono.ttf) for
; the lines and "OA Blocks" (Res\OABlocks.ttf) for the triangles, which were moved to the same
; center, since the open source Cascadia Mono subset has no triangles. The knobs come from Segoe UI Symbol, which has larger circles with the same center:
; U+2B24 (80% high, 34.5%) for the toggle switch and U+25CF (72% high, 35%) for the slider.
; The lines of Segoe UI Symbol itself are about 9% lower than its circles.
; A text that must disappear is replaced with an empty string. This way an element can have
; different styles (colors) depending on its state: one entry per look, only one is not empty.

CStrW wszEmpty,       0
CStrW wszTrack,       2501h, 2501h                    ;Toggle track "heavy line x2"
CStrW wszOn,          " On"
CStrW wszOff,         " Off"
CStrW wszStarOn,      2605h                           ;Black star
CStrW wszStarOff,     2606h                           ;White star
CStrW wszHeavy,       2501h                           ;Heavy line: slider, left of the knob
CStrW wszLight,       2500h                           ;Light line: slider, right of the knob
CStrW wszKnob,        25CFh                           ;Black circle: slider knob and LED
CStrW wszBigKnob,     2B24h                           ;Black large circle: toggle knob
CStrW wszTab0,        " General "
CStrW wszTab1,        " Advanced "
CStrW wszTab2,        " About "
CStrW wszTabText0,    "General settings of the application."
CStrW wszTabText1,    "Options for experienced users."
CStrW wszTabText2,    "TextView demo, controls made of Unicode characters."
CStrW wszLed0,        " Online"
CStrW wszLed1,        " Busy"
CStrW wszLed2,        " Offline"
CStrW wszBoxText0,    "Simple box drawn with"
CStrW wszBoxText1,    "Unicode box drawing"
CStrW wszBoxText2,    "characters."
CStrW wszCrumb0,      "Home"
CStrW wszCrumb1,      "Projects"
CStrW wszCrumb2,      "X"
CStrW wszCrumb3,      "TextView ProgressBar"
CStrW wszCrumbSep,    " ", 203Ah, " "                 ;" > " (single right angle quotation mark)

;Glyphs of the embedded font "OA Controls", a subset of Bootstrap Icons (MIT License)
CStrW wszSwitchOn,    0F5D6h                          ;toggle-on: filled pill, knob cut out
CStrW wszSwitchOff,   0F5D5h                          ;toggle-off: outlined pill and knob
CStrW wszFaceSwitch,  "OA Controls"
CStrW wszFontOk,      "embedded font OA Controls"
CStrW wszFcSw2On,     0F5D8h                          ;toggle2-on
CStrW wszFcSw2Off,    0F5D7h                          ;toggle2-off
CStrW wszFcChkOn,     0F26Ch                          ;check-square-fill
CStrW wszFcChkOff,    0F584h                          ;square
CStrW wszFcChkMix,    0F2E8h                          ;dash-square-fill
CStrW wszFcRadOn,     0F517h                          ;record-circle-fill
CStrW wszFcRadOff,    0F28Ah                          ;circle
CStrW wszFcStarFull,  0F586h                          ;star-fill
CStrW wszFcStarHalf,  0F587h                          ;star-half
CStrW wszFcStarEmpty, 0F588h                          ;star
CStrW wszFcCaretR,    0F231h                          ;caret-right-fill
CStrW wszFcCaretD,    0F229h                          ;caret-down-fill
CStrW wszFcPlusBox,   0F4FDh                          ;plus-square
CStrW wszFcMinusBox,  0F2E9h                          ;dash-square
CStrW wszFcLedIdle,   0F287h                          ;circle-fill
CStrW wszFcLedOk,     0F26Ah                          ;check-circle-fill
CStrW wszFcLedWarn,   0F33Ah                          ;exclamation-triangle-fill
CStrW wszFcLedErr,    0F622h                          ;x-circle-fill
CStrW wszFcEye,       0F341h                          ;eye
CStrW wszFcEyeSlash,  0F340h                          ;eye-slash
CStrW wszFcSortUp,    0F57Bh                          ;sort-up
CStrW wszFcSortDown,  0F575h                          ;sort-down
CStrW wszFcPin,       0F4EAh                          ;pin-angle-fill
CStrW wszFcArrow,     0F282h                          ;chevron-down: drop-down arrow
;Texts of the controls made of the embedded font
CStrW wszFcFmtSpin,   " %u "
CStrW wszFcFmtPage,   " Page %u / 10 "
;Drop-down texts in OA Mono, all with the same length, so the control keeps its width
CStrW wszFcCombo0,    " Red    "
CStrW wszFcCombo1,    " Green  "
CStrW wszFcCombo2,    " Blue   "
CStrW wszFcCombo3,    " Yellow "
CStrW wszFcLed0,      " Idle"
CStrW wszFcLed1,      " Ready"
CStrW wszFcLed2,      " Warning"
CStrW wszFcLed3,      " Error"
CStrW wszFcCheck0,    " Unchecked"
CStrW wszFcCheck1,    " Checked"
CStrW wszFcCheck2,    " Mixed"
CStrW wszFcPwdPlain,  " MySecret42 "
CStrW wszFcPwdHidden, " ", 2022h, 2022h, 2022h, 2022h, 2022h, 2022h, 2022h, 2022h, 2022h, 2022h, " "
CStrW wszFontNotLoaded, "embedded font not loaded"
CStrW wszGlyphMissing, "embedded font loaded, glyph missing"

.const
align @WordSize
TabNames    POINTER   offset wszTab0, offset wszTab1, offset wszTab2
TabTexts    POINTER   offset wszTabText0, offset wszTabText1, offset wszTabText2
LedTexts    POINTER   offset wszLed0, offset wszLed1, offset wszLed2
BoxTexts    POINTER   offset wszBoxText0, offset wszBoxText1, offset wszBoxText2
CrumbTexts  POINTER   offset wszCrumb0, offset wszCrumb1, offset wszCrumb2, offset wszCrumb3
FontStatusTexts POINTER offset wszFontNotLoaded, offset wszGlyphMissing, offset wszFontOk
FcComboTexts    POINTER offset wszFcCombo0, offset wszFcCombo1, offset wszFcCombo2, offset wszFcCombo3
FcLedTexts      POINTER offset wszFcLed0, offset wszFcLed1, offset wszFcLed2, offset wszFcLed3
FcCheckTexts    POINTER offset wszFcCheck0, offset wszFcCheck1, offset wszFcCheck2

;Looks of the controls made of the embedded font, indexed by TXT ID - TXT_FC_FIRST.
;A look shows its glyph when the state matches, otherwise its text is empty.
GlyphLooks \
  GLOOK <FCV_SWITCH2, OP_EQ, 1, offset wszFcSw2On>      ;150 Switch, 2nd style
  GLOOK <FCV_SWITCH2, OP_EQ, 0, offset wszFcSw2Off>     ;151
  GLOOK <FCV_CHECK,   OP_EQ, 1, offset wszFcChkOn>      ;152 Check box
  GLOOK <FCV_CHECK,   OP_EQ, 0, offset wszFcChkOff>     ;153
  GLOOK <FCV_CHECK,   OP_EQ, 2, offset wszFcChkMix>     ;154
  GLOOK <FCV_RADIO,   OP_EQ, 0, offset wszFcRadOn>      ;155 Radio button A
  GLOOK <FCV_RADIO,   OP_NE, 0, offset wszFcRadOff>     ;156
  GLOOK <FCV_RADIO,   OP_EQ, 1, offset wszFcRadOn>      ;157 Radio button B
  GLOOK <FCV_RADIO,   OP_NE, 1, offset wszFcRadOff>     ;158
  GLOOK <FCV_RATING,  OP_GE, 2, offset wszFcStarFull>   ;159 Star 1
  GLOOK <FCV_RATING,  OP_EQ, 1, offset wszFcStarHalf>   ;160
  GLOOK <FCV_RATING,  OP_LT, 1, offset wszFcStarEmpty>  ;161
  GLOOK <FCV_RATING,  OP_GE, 4, offset wszFcStarFull>   ;162 Star 2
  GLOOK <FCV_RATING,  OP_EQ, 3, offset wszFcStarHalf>   ;163
  GLOOK <FCV_RATING,  OP_LT, 3, offset wszFcStarEmpty>  ;164
  GLOOK <FCV_RATING,  OP_GE, 6, offset wszFcStarFull>   ;165 Star 3
  GLOOK <FCV_RATING,  OP_EQ, 5, offset wszFcStarHalf>   ;166
  GLOOK <FCV_RATING,  OP_LT, 5, offset wszFcStarEmpty>  ;167
  GLOOK <FCV_RATING,  OP_GE, 8, offset wszFcStarFull>   ;168 Star 4
  GLOOK <FCV_RATING,  OP_EQ, 7, offset wszFcStarHalf>   ;169
  GLOOK <FCV_RATING,  OP_LT, 7, offset wszFcStarEmpty>  ;170
  GLOOK <FCV_RATING,  OP_GE, 10, offset wszFcStarFull>  ;171 Star 5
  GLOOK <FCV_RATING,  OP_EQ, 9, offset wszFcStarHalf>   ;172
  GLOOK <FCV_RATING,  OP_LT, 9, offset wszFcStarEmpty>  ;173
  GLOOK <FCV_TREE1,   OP_EQ, 0, offset wszFcCaretR>     ;174 Tree node 1
  GLOOK <FCV_TREE1,   OP_EQ, 1, offset wszFcCaretD>     ;175
  GLOOK <FCV_TREE2,   OP_EQ, 0, offset wszFcPlusBox>    ;176 Tree node 2
  GLOOK <FCV_TREE2,   OP_EQ, 1, offset wszFcMinusBox>   ;177
  GLOOK <FCV_LED,     OP_EQ, 0, offset wszFcLedIdle>    ;178 Status
  GLOOK <FCV_LED,     OP_EQ, 1, offset wszFcLedOk>      ;179
  GLOOK <FCV_LED,     OP_EQ, 2, offset wszFcLedWarn>    ;180
  GLOOK <FCV_LED,     OP_EQ, 3, offset wszFcLedErr>     ;181
  GLOOK <FCV_EYE,     OP_EQ, 0, offset wszFcEye>        ;182 Password visibility
  GLOOK <FCV_EYE,     OP_EQ, 1, offset wszFcEyeSlash>   ;183
  GLOOK <FCV_SORT,    OP_EQ, 0, offset wszFcSortUp>     ;184 Sort direction
  GLOOK <FCV_SORT,    OP_EQ, 1, offset wszFcSortDown>   ;185
  GLOOK <FCV_PIN,     OP_EQ, 1, offset wszFcPin>        ;186 Pin (pinned look)
  GLOOK <FCV_PIN,     OP_EQ, 0, offset wszFcPin>        ;187 Pin (unpinned look)

;Click actions of the controls made of the embedded font, indexed by APP ID - APP_FC_FIRST
GlyphActions \
  GACT <FCV_SWITCH2,  ACT_TOGGLE, 0>                    ;150 Switch, 2nd style
  GACT <FCV_CHECK,    ACT_CYCLE,  3>                    ;151 Check box: unchecked, checked, mixed
  GACT <FCV_RADIO,    ACT_SET,    0>                    ;152 Radio button A
  GACT <FCV_RADIO,    ACT_SET,    1>                    ;153 Radio button B
  GACT <FCV_RATING,   ACT_STAR,   1>                    ;154 Star 1
  GACT <FCV_RATING,   ACT_STAR,   2>                    ;155 Star 2
  GACT <FCV_RATING,   ACT_STAR,   3>                    ;156 Star 3
  GACT <FCV_RATING,   ACT_STAR,   4>                    ;157 Star 4
  GACT <FCV_RATING,   ACT_STAR,   5>                    ;158 Star 5
  GACT <FCV_TREE1,    ACT_TOGGLE, 0>                    ;159 Tree node 1
  GACT <FCV_TREE2,    ACT_TOGGLE, 0>                    ;160 Tree node 2
  GACT <FCV_SPIN,     ACT_DEC,    0>                    ;161 Spin box -
  GACT <FCV_SPIN,     ACT_INC,    FC_SPIN_MAX>          ;162 Spin box +
  GACT <FCV_PAGE,     ACT_DEC,    1>                    ;163 Pager <
  GACT <FCV_PAGE,     ACT_INC,    FC_PAGE_MAX>          ;164 Pager >
  GACT <FCV_COMBO,    ACT_DROPDOWN, FC_COMBO_COUNT>     ;165 Drop-down list
  GACT <FCV_LED,      ACT_CYCLE,  4>                    ;166 Status
  GACT <FCV_EYE,      ACT_TOGGLE, 0>                    ;167 Password visibility
  GACT <FCV_SORT,     ACT_TOGGLE, 0>                    ;168 Sort direction
  GACT <FCV_PIN,      ACT_TOGGLE, 0>                    ;169 Pin
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadEmbeddedFont
; Purpose:    Make a font stored as RCDATA resource available to this process. The font is not
;             installed and not visible to other applications. Fonts added this way can't be
;             found with EnumFontFamiliesEx, but CreateFont(Indirect) selects them by name.
; Arguments:  Arg1: -> Resource name.
; Return:     xax = Font handle for RemoveFontMemResourceEx or zero if failed.

LoadEmbeddedFont proc uses xbx xdi pResName:POINTER
  local dFontCount:DWORD

  xor ebx, ebx
  .if $invoke(FindResource, hInstance, pResName, RT_RCDATA) != 0
    mov xdi, xax
    .if $invoke(LoadResource, hInstance, xdi) != 0
      .if $invoke(LockResource, xax) != 0
        mov xbx, xax
        invoke SizeofResource, hInstance, xdi
        mov dFontCount, 0
        invoke AddFontMemResourceEx, xbx, eax, NULL, addr dFontCount
        mov xbx, xax
      .endif
    .endif
  .endif
  mov xax, xbx
  ret
LoadEmbeddedFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GlyphAvailable
; Purpose:    Check if a font contains a character. Without it, GDI draws a square.
; Arguments:  Arg1: -> WIDE font face name.
;             Arg2: Character code (UTF-16, BMP only).
; Return:     eax = TRUE if the glyph is available, otherwise FALSE.

GlyphAvailable proc uses xbx pFaceName:POINTER, dChar:DWORD
  local LogFont:LOGFONTW, hDC:HDC, hFont:HFONT, hPrvFont:HFONT, wChar[2]:WORD, wIndex:WORD
  local cFaceName[LF_FACESIZE]:CHRW

  xor ebx, ebx
  invoke MemZero, addr LogFont, sizeof(LOGFONTW)
  mov LogFont.lfHeight, -16
  mov LogFont.lfCharSet, DEFAULT_CHARSET
  invoke StrCCopyW, addr LogFont.lfFaceName, pFaceName, LF_FACESIZE - 1
  mov hFont, $invoke(CreateFontIndirectW, addr LogFont)
  .if xax != 0
    mov hDC, $invoke(GetDC, NULL)
    mov hPrvFont, $invoke(SelectObject, hDC, hFont)
    ;Windows substitutes a missing font silently: check the face name that was really selected
    invoke GetTextFaceW, hDC, lengthof(cFaceName), addr cFaceName
    .if $invoke(StrICompW, addr cFaceName, pFaceName) == 0
      mov eax, dChar
      mov wChar[0], ax
      mov wChar[2], 0
      mov wIndex, 0FFFFh
      invoke GetGlyphIndicesW, hDC, addr wChar, 1, addr wIndex, GGI_MARK_NONEXISTING_GLYPHS
      .if eax != GDI_ERROR && wIndex != 0FFFFh
        mov ebx, TRUE
      .endif
    .endif
    invoke SelectObject, hDC, hPrvFont
    invoke ReleaseDC, NULL, hDC
    invoke DeleteObject, hFont
  .endif
  mov eax, ebx
  ret
GlyphAvailable endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BuildBoxLine
; Purpose:    Build one line of a box: left border, BOX_INNER characters, right border.
;             With a text, the inner part is a blank, the text and blanks up to BOX_INNER.
;             Without a text, the inner part is filled with dFill.
; Arguments:  Arg1: -> WIDE buffer, at least BOX_INNER + 3 characters.
;             Arg2: Left border character.
;             Arg3: Fill character.
;             Arg4: Right border character.
;             Arg5: -> WIDE text or NULL.
; Return:     Nothing.

BuildBoxLine proc uses xdi xsi pBuffer:POINTER, dLeft:DWORD, dFill:DWORD, dRight:DWORD, pText:POINTER
  mov xdi, pBuffer
  mov eax, dLeft
  stosw
  mov ecx, BOX_INNER
  mov xsi, pText
  .if xsi != NULL
    mov eax, " "
    stosw                                               ;Leading blank
    dec ecx
    .while ecx != 0
      mov ax, [xsi]
      .break .if ax == 0
      stosw
      add xsi, sizeof(CHRW)
      dec ecx
    .endw
  .endif
  mov eax, dFill
  rep stosw                                             ;Fill the rest of the inner part
  mov eax, dRight
  stosw
  xor eax, eax
  stosw                                                 ;ZTC
  ret
BuildBoxLine endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetControlText
; Purpose:    Answer a TVNMC_TXT notification of the simulated controls (TXT ID >= 30).
; Arguments:  Arg1: TXT ID.
;             Arg2: -> TVENTRY.pString (TVNM_TXT.ppText).
; Return:     Nothing.

Method Application.SetControlText, uses xbx xdi xsi, dTextID:DWORD, ppText:POINTER
  local cBuffer[64]:CHRW, pBoxText:POINTER

  SetObject xsi
  mov xbx, offset wszEmpty                              ;Default: no text
  mov ecx, dTextID

  ;Toggle switch
  .if ecx == TXT_TOGGLE_ON
    .if [xsi].dToggle != FALSE
      mov xbx, offset wszTrack
    .endif
  .elseif ecx == TXT_TOGGLE_OFF
    .if [xsi].dToggle == FALSE
      mov xbx, offset wszTrack
    .endif
  .elseif ecx == TXT_TOGGLE_STATE
    mov xbx, offset wszOff
    .if [xsi].dToggle != FALSE
      mov xbx, offset wszOn
    .endif
  .elseif ecx == TXT_TOGGLE_KNOB_ON
    .if [xsi].dToggle != FALSE
      mov xbx, offset wszBigKnob
    .endif
  .elseif ecx == TXT_TOGGLE_KNOB_OFF
    .if [xsi].dToggle == FALSE
      mov xbx, offset wszBigKnob
    .endif

  ;Rating
  .elseif ecx >= TXT_RATING_FIRST && ecx <= TXT_RATING_LAST
    sub ecx, TXT_RATING_FIRST - 1                       ;ecx = star number 1..5
    mov xbx, offset wszStarOff
    .if ecx <= [xsi].dRating
      mov xbx, offset wszStarOn
    .endif
  .elseif ecx == TXT_RATING_VALUE
    lea xbx, cBuffer                                    ;" 3 / 5"
    mov eax, [xsi].dRating
    add eax, "0"
    mov CHRW ptr [xbx], " "
    mov [xbx + 2], ax
    mov CHRW ptr [xbx + 4], " "
    mov CHRW ptr [xbx + 6], "/"
    mov CHRW ptr [xbx + 8], " "
    mov CHRW ptr [xbx + 10], "0" + RATING_MAX
    mov CHRW ptr [xbx + 12], 0

  ;Slider
  .elseif ecx >= TXT_SLIDER_FIRST && ecx <= TXT_SLIDER_LAST
    sub ecx, TXT_SLIDER_FIRST                           ;ecx = position 0..10
    .if ecx < [xsi].dSlider
      mov xbx, offset wszHeavy                          ;Left of the knob
    .elseif ecx > [xsi].dSlider
      mov xbx, offset wszLight                          ;Right of the knob
    .endif                                              ;At the knob: empty, the knob entry shows
  .elseif ecx >= TXT_SLIDER_KNOB_FIRST && ecx <= TXT_SLIDER_KNOB_LAST
    sub ecx, TXT_SLIDER_KNOB_FIRST                      ;ecx = position 0..10
    .if ecx == [xsi].dSlider
      mov xbx, offset wszKnob
    .endif
  .elseif ecx == TXT_SLIDER_VALUE
    lea xbx, cBuffer                                    ;"  5" / " 10"
    mov eax, [xsi].dSlider
    mov CHRW ptr [xbx], " "
    .if eax >= 10
      mov CHRW ptr [xbx + 2], "1"
      sub eax, 10
    .else
      mov CHRW ptr [xbx + 2], " "
    .endif
    add eax, "0"
    mov [xbx + 4], ax
    mov CHRW ptr [xbx + 6], 0

  ;Tabs
  .elseif ecx >= TXT_TAB_FIRST && ecx <= TXT_TAB_LAST
    sub ecx, TXT_TAB_FIRST                              ;0..5
    mov eax, ecx
    shr eax, 1                                          ;eax = tab index
    and ecx, 1                                          ;ecx = 0: selected look, 1: normal look
    xor edx, edx
    .if eax == [xsi].dTab
      inc edx                                           ;edx = 1: this tab is selected
    .endif
    xor edx, ecx                                        ;edx = 1: this look must be shown
    .if edx != 0
      lea xdx, TabNames
      mov xbx, [xdx + sizeof(POINTER)*xax]
    .endif
  .elseif ecx == TXT_TAB_CONTENT
    mov eax, [xsi].dTab
    lea xdx, TabTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]

  ;Status LED
  .elseif ecx >= TXT_LED_FIRST && ecx <= TXT_LED_LAST
    sub ecx, TXT_LED_FIRST                              ;ecx = 0: green, 1: yellow, 2: red
    .if ecx == [xsi].dLed
      mov xbx, offset wszKnob
    .endif
  .elseif ecx == TXT_LED_STATE
    mov eax, [xsi].dLed
    lea xdx, LedTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]

  ;Box
  .elseif ecx == TXT_BOX_TOP
    invoke BuildBoxLine, addr cBuffer, 250Ch, 2500h, 2510h, NULL  ;Top line
    lea xbx, cBuffer
  .elseif ecx >= TXT_BOX_TEXT_FIRST && ecx <= TXT_BOX_TEXT_LAST
    sub ecx, TXT_BOX_TEXT_FIRST
    lea xdx, BoxTexts
    m2m pBoxText, [xdx + sizeof(POINTER)*xcx], xax      ;Via memory: no register conflict in INVOKE
    invoke BuildBoxLine, addr cBuffer, 2502h, 20h, 2502h, pBoxText  ;Text line
    lea xbx, cBuffer
  .elseif ecx == TXT_BOX_BOTTOM
    invoke BuildBoxLine, addr cBuffer, 2514h, 2500h, 2518h, NULL  ;Bottom line
    lea xbx, cBuffer

  ;Breadcrumb
  .elseif ecx >= TXT_CRUMB_FIRST && ecx <= TXT_CRUMB_LAST
    sub ecx, TXT_CRUMB_FIRST                            ;0..6
    mov eax, ecx
    shr eax, 1
    test ecx, 1
    .if ZERO?                                           ;Even: part eax
      .if eax <= [xsi].dCrumb
        lea xdx, CrumbTexts
        mov xbx, [xdx + sizeof(POINTER)*xax]
      .endif
    .else                                               ;Odd: separator in front of part eax + 1
      inc eax
      .if eax <= [xsi].dCrumb
        mov xbx, offset wszCrumbSep
      .endif
    .endif

  ;Switch made of glyphs of the embedded font
  .elseif ecx == TXT_FS_ON
    .if [xsi].dFontSwitch != FALSE
      mov xbx, offset wszSwitchOn
    .endif
  .elseif ecx == TXT_FS_OFF
    .if [xsi].dFontSwitch == FALSE
      mov xbx, offset wszSwitchOff
    .endif
  .elseif ecx == TXT_FS_STATE
    mov xbx, offset wszOff
    .if [xsi].dFontSwitch != FALSE
      mov xbx, offset wszOn
    .endif
  .elseif ecx == TXT_FS_FONT
    mov eax, [xsi].dSwitchFont                          ;FONT_xxx
    lea xdx, FontStatusTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]

  ;Controls made of the embedded font: one glyph per look, shown when the state matches
  .elseif ecx >= TXT_FC_FIRST && ecx <= TXT_FC_LAST
    sub ecx, TXT_FC_FIRST
    imul ecx, sizeof(GLOOK)
    lea xdx, GlyphLooks
    add xdx, xcx                                        ;xdx -> GLOOK
    mov eax, DWORD ptr [xdx].GLOOK.xVar
    lea xcx, [xsi].dFcSwitch2                           ;First state variable
    mov eax, DWORD ptr [xcx + sizeof(DWORD)*xax]        ;eax = state
    mov ecx, DWORD ptr [xdx].GLOOK.xValue
    mov edi, DWORD ptr [xdx].GLOOK.xOp
    .if edi == OP_EQ
      .if eax == ecx
        mov xbx, [xdx].GLOOK.pText
      .endif
    .elseif edi == OP_NE
      .if eax != ecx
        mov xbx, [xdx].GLOOK.pText
      .endif
    .elseif edi == OP_GE
      .if eax >= ecx
        mov xbx, [xdx].GLOOK.pText
      .endif
    .else                                               ;OP_LT
      .if eax < ecx
        mov xbx, [xdx].GLOOK.pText
      .endif
    .endif
  .elseif ecx == TXT_FC_SPIN
    lea xbx, cBuffer
    invoke wsprintfW, xbx, offset wszFcFmtSpin, [xsi].dFcSpin
  .elseif ecx == TXT_FC_PAGE
    lea xbx, cBuffer
    invoke wsprintfW, xbx, offset wszFcFmtPage, [xsi].dFcPage
  .elseif ecx == TXT_FC_COMBO
    mov eax, [xsi].dFcCombo
    lea xdx, FcComboTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]
  .elseif ecx == TXT_FC_LED
    mov eax, [xsi].dFcLed
    lea xdx, FcLedTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]
  .elseif ecx == TXT_FC_CHECK
    mov eax, [xsi].dFcCheck
    lea xdx, FcCheckTexts
    mov xbx, [xdx + sizeof(POINTER)*xax]
  .elseif ecx == TXT_FC_PWD
    mov xbx, offset wszFcPwdHidden
    .if [xsi].dFcEye != FALSE
      mov xbx, offset wszFcPwdPlain
    .endif
  .endif

  mov xdi, ppText
  invoke StrDispose, PSTRINGW ptr [xdi]
  mov PSTRINGW ptr [xdi], $invoke(StrNewW, xbx)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnControlClick
; Purpose:    Change the state of a simulated control after a click (TVNMC_APP_MOUSEUP).
; Arguments:  Arg1: APP ID.
; Return:     Nothing.

Method Application.OnControlClick, uses xbx xsi, dID:DWORD
  SetObject xsi
  mov eax, dID
  .if eax == APP_TOGGLE
    xor [xsi].dToggle, TRUE
  .elseif eax == APP_FSWITCH
    xor [xsi].dFontSwitch, TRUE

  .elseif eax >= APP_RATING_FIRST && eax <= APP_RATING_LAST
    sub eax, APP_RATING_FIRST - 1                       ;eax = star number 1..5
    .if eax == [xsi].dRating
      dec eax                                           ;Clicking the last filled star removes it
    .endif
    mov [xsi].dRating, eax

  .elseif eax >= APP_SLIDER_FIRST && eax <= APP_SLIDER_LAST
    sub eax, APP_SLIDER_FIRST
    mov [xsi].dSlider, eax
  .elseif eax == APP_SLIDER_DEC
    .if [xsi].dSlider != 0
      dec [xsi].dSlider
    .endif
  .elseif eax == APP_SLIDER_INC
    .if [xsi].dSlider < SLIDER_MAX
      inc [xsi].dSlider
    .endif

  .elseif eax >= APP_TAB_FIRST && eax <= APP_TAB_LAST
    sub eax, APP_TAB_FIRST
    mov [xsi].dTab, eax

  .elseif eax == APP_LED
    mov eax, [xsi].dLed
    inc eax
    .if eax >= LED_COUNT
      xor eax, eax
    .endif
    mov [xsi].dLed, eax

  .elseif eax >= APP_CRUMB_FIRST && eax <= APP_CRUMB_LAST
    sub eax, APP_CRUMB_FIRST
    mov [xsi].dCrumb, eax
  .elseif eax == APP_CRUMB_RESET
    mov [xsi].dCrumb, CRUMB_LAST

  ;Drop-down list: a real popup list below the text part
  .elseif eax == APP_FC_COMBO
    OCall xsi.ShowDropDown
    .if SDWORD ptr eax < 0
      ExitMethod                                        ;Nothing selected
    .endif
    mov [xsi].dFcCombo, eax

  ;Controls made of the embedded font
  .elseif eax >= APP_FC_FIRST && eax <= APP_FC_LAST
    sub eax, APP_FC_FIRST
    imul eax, sizeof(GACT)
    lea xdx, GlyphActions
    add xdx, xax                                        ;xdx -> GACT
    mov eax, DWORD ptr [xdx].GACT.xVar
    lea xcx, [xsi].dFcSwitch2                           ;First state variable
    lea xcx, [xcx + sizeof(DWORD)*xax]                  ;xcx -> state variable
    mov ebx, DWORD ptr [xdx].GACT.xAction
    mov eax, DWORD ptr [xdx].GACT.xParam
    mov edx, DWORD ptr [xcx]                            ;edx = state
    .if ebx == ACT_TOGGLE
      xor edx, 1
    .elseif ebx == ACT_SET
      mov edx, eax
    .elseif ebx == ACT_CYCLE
      inc edx
      .if edx >= eax
        xor edx, edx
      .endif
    .elseif ebx == ACT_INC
      .if edx < eax
        inc edx
      .endif
    .elseif ebx == ACT_DEC
      .if edx > eax
        dec edx
      .endif
    .elseif ebx == ACT_STAR
      add eax, eax                                      ;Full star n = 2n half stars
      dec eax                                           ;First click: half star n = 2n - 1
      .if edx == eax
        inc eax                                         ;Clicked again: full star
      .endif
      mov edx, eax
    .endif
    mov DWORD ptr [xcx], edx

  .else
    ExitMethod                                          ;Not a simulated control
  .endif
  OCall xsi.RefreshView
MethodEnd

; --------------------------------------------------------------------------------------------------
; Drop-down list popup: a popup window with a TextView that shows the items with the same font and
; zoom as the main view. Only one popup exists at a time, so its state is kept in these variables.

.data?
DD_hWnd         HWND      ?                           ;Popup window
DD_hView        HWND      ?                           ;TextView in the popup
DD_pView        POINTER   ?                           ;  and its object instance
DD_dSel         DWORD     ?                           ;Highlighted item
DD_dResult      DWORD     ?                           ;Selected item or -1
DD_dDone        DWORD     ?                           ;TRUE => leave the modal loop
DD_dWaitUp      DWORD     ?                           ;Closed by a click outside: swallow its
                                                      ;  button up message, then leave the loop
.data
DD_dRegistered  DWORD     FALSE                       ;Window class registered
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  DropDownRedraw
; Purpose:    Redraw the popup TextView after the highlighted item changed. The texts of all looks
;             have the same length, but the hidden look of an item has an empty text, so the
;             entry widths change: Calc builds the new layout, Draw renders it.
; Arguments:  None.
; Return:     Nothing.

DropDownRedraw proc uses xbx
  mov xbx, DD_pView
  .if xbx != NULL
    OCall xbx::TextView.Calc
    OCall xbx::TextView.Draw
    invoke InvalidateRect, DD_hView, NULL, FALSE
  .endif
  ret
DropDownRedraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DropDownProc
; Purpose:    Window procedure of the drop-down popup.
;             The popup is never activated: the main window keeps the activation and the
;             keyboard focus. Keys and clicks outside the popup are handled by the modal loop
;             in Application.ShowDropDown (DropDownKey and DropDownFilter).
;             A click on an item selects it. The popup is closed with a posted WM_CLOSE, never
;             inside a TextView notification, because the TextView is still running its mouse
;             handler at that time.
; Arguments:  Standard window procedure arguments.
; Return:     Message dependent.

DropDownProc proc uses xbx xdi xsi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov eax, uMsg
  .if eax == WM_NOTIFY
    mov xdi, lParam
    .if [xdi].NMHDR.code == TVNMC_APP_MOUSEUP
      mov eax, [xdi].TVNM_APP.dID
      dec eax                                           ;App1..n => item 0..n-1
      mov DD_dResult, eax
      mov DD_dDone, TRUE
      invoke PostMessage, hWnd, WM_CLOSE, 0, 0
    .elseif [xdi].NMHDR.code == TVNMC_APP_MOUSEOVER     ;Hot tracking: highlight the item under
      mov eax, [xdi].TVNM_APP.dID                       ;  the mouse, like a menu
      dec eax                                           ;App1..n => item 0..n-1
      .if eax < FC_COMBO_COUNT && eax != DD_dSel
        mov DD_dSel, eax                                ;ENTER selects it, UP/DOWN start from it
        invoke DropDownRedraw
      .endif
    .elseif [xdi].NMHDR.code == TVNMC_TXT
      mov eax, [xdi].TVNM_TXT.dID
      lea xsi, FcComboTexts                             ;Item text
      .if eax >= DD_TXT_SPACER                          ;Arrow spacer: same item and look
        sub eax, DD_TXT_SPACER - DD_TXT_FIRST           ;  numbering, the arrow glyph as text
        xor esi, esi
      .endif
      sub eax, DD_TXT_FIRST
      mov ecx, eax
      shr eax, 1                                        ;eax = item
      and ecx, 1                                        ;ecx = 0: highlighted look, 1: normal look
      mov edx, 1
      .if eax == DD_dSel
        xor edx, edx
      .endif
      mov xbx, offset wszEmpty                          ;Hidden look
      .if eax < FC_COMBO_COUNT && ecx == edx
        .if xsi != NULL
          mov xbx, [xsi + sizeof(POINTER)*xax]
        .else
          mov xbx, offset wszFcArrow
        .endif
      .endif
      mov xdi, [xdi].TVNM_TXT.ppText
      invoke StrDispose, PSTRINGW ptr [xdi]
      mov PSTRINGW ptr [xdi], $invoke(StrNewW, xbx)
    .endif
    xor eax, eax

  .elseif eax == WM_MOUSEACTIVATE                       ;Also sent for clicks on the TextView
    mov eax, MA_NOACTIVATE                              ;The main window stays active

  .elseif eax == WM_SIZE
    .if DD_hView != 0
      mov xax, lParam
      movzx ebx, ax                                     ;Width; no register args (INVOKE)
      shr eax, 16
      mov esi, eax                                      ;Height
      invoke MoveWindow, DD_hView, 0, 0, ebx, esi, TRUE
    .endif
    xor eax, eax

  .elseif eax == WM_DESTROY
    mov DD_dDone, TRUE
    xor eax, eax

  .else
    invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
DropDownProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DropDownKey
; Purpose:    Keyboard of the drop-down popup. The main window keeps the focus, so the modal loop
;             passes the keys here.
;             - UP / DOWN: move the highlight.
;             - ENTER or SPACE: select the highlighted item and close.
;             - ESC: close without selection.
; Arguments:  Arg1: Virtual key code.
; Return:     eax = TRUE if the key was used, otherwise FALSE.

DropDownKey proc dKey:DWORD
  mov eax, dKey
  .if eax == VK_UP
    .if DD_dSel > 0
      dec DD_dSel
      invoke DropDownRedraw
    .endif
  .elseif eax == VK_DOWN
    .if DD_dSel < FC_COMBO_COUNT - 1
      inc DD_dSel
      invoke DropDownRedraw
    .endif
  .elseif eax == VK_RETURN || eax == VK_SPACE
    m2m DD_dResult, DD_dSel, eax
    mov DD_dDone, TRUE
  .elseif eax == VK_ESCAPE
    mov DD_dDone, TRUE
  .else
    xor eax, eax
    ret
  .endif
  mov eax, TRUE
  ret
DropDownKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DropDownFilter
; Purpose:    Check a message of the modal loop of the drop-down popup before it is dispatched.
;             - Keys go to DropDownKey.
;             - A mouse button pressed outside the popup closes it, like a combo box. The button
;               down and the following button up are swallowed, so that a click on the drop-down
;               itself only closes the list and doesn't open it again.
;             - The mouse wheel outside the popup closes it.
; Arguments:  Arg1: -> MSG.
; Return:     eax = TRUE if the message was used and must not be dispatched.

DropDownFilter proc uses xbx pMsg:ptr MSG
  mov xbx, pMsg
  mov eax, [xbx].MSG.message

  ;Waiting for the button up of the click that closed the popup
  .if DD_dWaitUp != FALSE
    .if eax == WM_LBUTTONUP || eax == WM_RBUTTONUP || eax == WM_MBUTTONUP || \
        eax == WM_NCLBUTTONUP || eax == WM_NCRBUTTONUP || eax == WM_NCMBUTTONUP
      mov DD_dDone, TRUE
      mov eax, TRUE
      ret
    .endif
    xor eax, eax
    ret
  .endif

  .if eax == WM_KEYDOWN || eax == WM_SYSKEYDOWN
    invoke DropDownKey, DWORD ptr [xbx].MSG.wParam
    ret
  .endif

  .if eax == WM_LBUTTONDOWN || eax == WM_RBUTTONDOWN || eax == WM_MBUTTONDOWN || \
      eax == WM_LBUTTONDBLCLK || eax == WM_NCLBUTTONDOWN || eax == WM_NCRBUTTONDOWN || \
      eax == WM_NCMBUTTONDOWN || eax == WM_MOUSEWHEEL
    mov xcx, [xbx].MSG.hwnd
    .if xcx != DD_hWnd
      .if $invoke(IsChild, DD_hWnd, [xbx].MSG.hwnd) == FALSE
        invoke ShowWindow, DD_hWnd, SW_HIDE               ;Outside the popup => close
        .if [xbx].MSG.message == WM_MOUSEWHEEL
          mov DD_dDone, TRUE
        .else
          mov DD_dWaitUp, TRUE
        .endif
        mov eax, TRUE
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
DropDownFilter endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowDropDown
; Purpose:    Show the items of the drop-down list in a popup below its text part and wait until
;             an item is selected or the popup is closed. The popup uses a TextView with the same
;             font and zoom as the main view, so it scales like the rest of the controls.
; Arguments:  None.
; Return:     eax = Selected item 0..FC_COMBO_COUNT-1 or -1 if nothing was selected.

Method Application.ShowDropDown, uses xbx xdi xsi
  local Pt:POINT, dItemWidth:DWORD, dItemHeight:DWORD, dWidth:DWORD, dHeight:DWORD
  local WndRect:RECT, MonInfo:MONITORINFO, Msg:MSG, WC:WNDCLASSEX

  SetObject xsi
  mov xbx, [xsi].pTextView
  .if xbx == NULL || [xsi].dFcComboEntry == -1
    mov eax, -1
    ExitMethod
  .endif

  ;Position and size of the text part. TVENTRY.Area is in drawing coordinates:
  ;client = Area - Origin + Padding
  lea xcx, [xbx].$Obj(TextView).Entries
  OCall xcx::DataCollection.ItemAt, [xsi].dFcComboEntry
  .if xax == NULL
    mov eax, -1
    ExitMethod
  .endif
  mov ecx, [xax].TVENTRY.Area.right
  sub ecx, [xax].TVENTRY.Area.left
  mov dItemWidth, ecx
  mov ecx, [xax].TVENTRY.Area.bottom
  sub ecx, [xax].TVENTRY.Area.top
  mov dItemHeight, ecx
  mov ecx, [xax].TVENTRY.Area.left
  sub ecx, [xbx].$Obj(TextView).Origin.x
  add ecx, [xbx].$Obj(TextView).Padding.left
  mov Pt.x, ecx
  mov ecx, [xax].TVENTRY.Area.bottom
  sub ecx, [xbx].$Obj(TextView).Origin.y
  add ecx, [xbx].$Obj(TextView).Padding.top
  mov Pt.y, ecx
  invoke ClientToScreen, [xbx].$Obj(TextView).hWnd, addr Pt
  ;The popup spans the text part and the drop-down arrow, the next entry ({#F282} character)
  lea xcx, [xbx].$Obj(TextView).Entries
  mov eax, [xsi].dFcComboEntry
  inc eax
  OCall xcx::DataCollection.ItemAt, eax
  .if xax != NULL
    .if [xax].TVENTRY.dType == TVET_TEXT
      mov ecx, [xax].TVENTRY.Area.right
      sub ecx, [xax].TVENTRY.Area.left
      add dItemWidth, ecx
    .endif
  .endif

  ;Register the popup window class once
  .if DD_dRegistered == FALSE
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof(WNDCLASSEX)
    mov WC.style, CS_DROPSHADOW
    mov xax, offset DropDownProc
    mov WC.lpfnWndProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    mov WC.hbrBackground, COLOR_WINDOW + 1
    mov xax, offset szDropDownClass
    mov WC.lpszClassName, xax
    invoke RegisterClassEx, addr WC
    mov DD_dRegistered, TRUE
  .endif

  ;Create the popup and its TextView, initially hidden
  m2m DD_dSel, [xsi].dFcCombo, eax
  mov DD_dResult, -1
  mov DD_dDone, FALSE
  mov DD_dWaitUp, FALSE
  m2z DD_hView
  m2z DD_pView
  invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE or WS_EX_TOPMOST, \
                         offset szDropDownClass, NULL, WS_POPUP or WS_BORDER, \
                         Pt.x, Pt.y, dItemWidth, dItemHeight, [xsi].hWnd, NULL, hInstance, NULL
  mov DD_hWnd, xax
  .if xax == 0
    mov eax, -1
    ExitMethod
  .endif
  %invoke CreateWindowEx, 0, offset cTextViewClass&TARGET_STR_AFFIX, offset szDropDownMarkup, \
                         WS_CHILD or WS_VISIBLE, 0, 0, dItemWidth, dItemHeight, \
                         DD_hWnd, DD_VIEW_ID, hInstance, 0
  mov DD_hView, xax
  .if xax == 0
    invoke DestroyWindow, DD_hWnd
    mov eax, -1
    ExitMethod
  .endif
  mov DD_pView, $invoke(SendMessage, DD_hView, WM_GETOBJECTINSTANCE, 0, 0)
  ;Same font size as the drop-down text and same zoom as the main view. EM_SETZOOM parses the
  ;markup again, so the new default font size is used by all styles of the popup.
  lea xcx, [xbx].$Obj(TextView).Entries
  OCall xcx::DataCollection.ItemAt, [xsi].dFcComboEntry
  mov xcx, [xax].TVENTRY.pStyle
  mov edx, [xcx].TVSTYLE.dFontSize
  mov xax, DD_pView
  mov [xax].$Obj(TextView).dDefaultFontSize, edx
  mov eax, [xbx].$Obj(TextView).dZoomFactor
  invoke SendMessage, DD_hView, EM_SETZOOM, xax, TVZOOM_BASE

  ;Size: the content of the popup TextView, at least as wide as the text part
  mov xcx, DD_pView
  mov eax, [xcx].$Obj(TextView).Extent.x
  .if eax < dItemWidth
    mov eax, dItemWidth
  .endif
  mov WndRect.right, eax
  mov eax, [xcx].$Obj(TextView).Extent.y
  mov WndRect.bottom, eax
  m2z WndRect.left
  m2z WndRect.top
  invoke AdjustWindowRectEx, addr WndRect, WS_POPUP or WS_BORDER, FALSE, \
                            WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE or WS_EX_TOPMOST
  mov eax, WndRect.right
  sub eax, WndRect.left
  mov dWidth, eax
  mov eax, WndRect.bottom
  sub eax, WndRect.top
  mov dHeight, eax

  ;Keep the popup on the monitor: above the control if there is no room below it
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST
  invoke GetMonitorInfo, xax, addr MonInfo
  mov eax, Pt.y
  add eax, dHeight
  .if SDWORD ptr eax > MonInfo.rcWork.bottom
    mov eax, Pt.y
    sub eax, dItemHeight
    sub eax, dHeight
    mov Pt.y, eax
  .endif
  mov eax, Pt.x
  add eax, dWidth
  .if SDWORD ptr eax > MonInfo.rcWork.right
    mov eax, MonInfo.rcWork.right
    sub eax, dWidth
    mov Pt.x, eax
  .endif
  invoke SetWindowPos, DD_hWnd, HWND_TOPMOST, Pt.x, Pt.y, dWidth, dHeight, \
                       SWP_SHOWWINDOW or SWP_NOACTIVATE

  ;Modal loop until an item is selected or the popup is closed
  .while DD_dDone == FALSE
    invoke GetMessage, addr Msg, 0, 0, 0
    .if eax == 0 || eax == -1
      invoke PostQuitMessage, DWORD ptr Msg.wParam      ;Keep WM_QUIT for the main loop
      .break
    .endif
    .if $invoke(DropDownFilter, addr Msg) == FALSE
      invoke TranslateMessage, addr Msg
      invoke DispatchMessage, addr Msg
    .endif
    ;Another application was activated (e.g. ALT+TAB) => close
    invoke GetForegroundWindow
    .if xax != [xsi].hWnd && DD_dWaitUp == FALSE
      mov DD_dDone, TRUE
    .endif
  .endw
  .if $invoke(IsWindow, DD_hWnd) != FALSE
    invoke DestroyWindow, DD_hWnd
  .endif
  m2z DD_hWnd
  m2z DD_hView
  m2z DD_pView
  mov eax, DD_dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RefreshView
; Purpose:    Recalculate and redraw the TextView after a state change. The texts can change their
;             width (e.g. " On" / " Off"), so a full Calc is required. Without AUTOLINEBREAK
;             (no wrapping, a narrow window gets a horizontal scrollbar), SetExtent does Calc, the
;             extent update and Draw. WM_SIZE then updates the scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method Application.RefreshView, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pTextView
  .if xbx != NULL
    OCall xbx::TextView.SetExtent
    invoke SendMessage, [xbx].$Obj(TextView).hWnd, WM_SIZE, SIZE_RESTORED, 0
    invoke InvalidateRect, [xbx].$Obj(TextView).hWnd, NULL, FALSE
  .endif
MethodEnd


Method Application.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Img:$Obj(Image), DstRect:RECT

  SetObject xsi
  mov xax, wParam
  .if xax == VIEW_CTRL_ID
    mov xdi, lParam
    .if [xdi].NMHDR.code == TVNMC_APP_MOUSEUP
      .if [xdi].TVNM_APP.dID == 0
        mov [xsi].dRadioBtn1, TRUE                      ;A radio button is selected, never toggled
        mov [xsi].dRadioBtn2, FALSE
        mov xbx, [xsi].pTextView
        OCall xbx::TextView.Draw
        invoke RedrawWindow, [xbx].$Obj(TextView).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW

      .elseif [xdi].TVNM_APP.dID == 1
        mov [xsi].dRadioBtn2, TRUE                      ;A radio button is selected, never toggled
        mov [xsi].dRadioBtn1, FALSE
        mov xbx, [xsi].pTextView
        OCall xbx::TextView.Draw
        invoke RedrawWindow, [xbx].$Obj(TextView).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW

      .elseif [xdi].TVNM_APP.dID == 2
        .if [xsi].dCheckBox1 == FALSE
          mov [xsi].dCheckBox1, TRUE
        .else
          mov [xsi].dCheckBox1, FALSE
        .endif
        mov xbx, [xsi].pTextView
        OCall xbx::TextView.Draw
        invoke RedrawWindow, [xbx].$Obj(TextView).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW

      .elseif [xdi].TVNM_APP.dID == 3
        .if [xsi].dCheckBox2 == FALSE
          mov [xsi].dCheckBox2, TRUE
        .else
          mov [xsi].dCheckBox2, FALSE
        .endif
        mov xbx, [xsi].pTextView
        OCall xbx::TextView.Draw
        invoke RedrawWindow, [xbx].$Obj(TextView).hWnd, NULL, 0, RDW_INVALIDATE or RDW_UPDATENOW

      .elseif [xdi].TVNM_APP.dID == APP_VISIT
        invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), \
                             $OfsCStr("http:/www.google.com"), \
                             NULL, NULL, SW_SHOW
      .elseif [xdi].TVNM_APP.dID == APP_CHECK
        invoke MessageBox, [xsi].hWnd, $OfsCStr("This is a notification message."), \
                                       $OfsCStr("Information"), \
                                       MB_ICONINFORMATION or MB_OK
      .else
        OCall xsi.OnControlClick, [xdi].TVNM_APP.dID
      .endif

    .elseif [xdi].NMHDR.code == TVNMC_TIP
      .if [xdi].TVNM_TIP.dID == 1
        c2m [xdi].TVNM_TIP.pText, $OfsCStr("Glyphs of the embedded font OA Controls (Bootstrap Icons, MIT License)"), xax
      .elseif [xdi].TVNM_TIP.dID == 2
        c2m [xdi].TVNM_TIP.pText, $OfsCStr("Click a control to change its state"), xax
      .endif

    .elseif [xdi].NMHDR.code == TVNMC_TXT
      .if [xdi].TVNM_TXT.dID == 0
        invoke SetRBTextFrom, addr [xsi].dRadioBtn1, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID == 1
        invoke SetRBTextFrom, addr [xsi].dRadioBtn2, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID == 2
        invoke SetCBTextFrom, addr [xsi].dCheckBox1, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID == 3
        invoke SetCBTextFrom, addr [xsi].dCheckBox2, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID == TXT_PROGRESS_BAR
        invoke SetProgressBarText, [xsi].dProgress, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID == TXT_PROGRESS_PERCENT
        invoke SetProgressPercentText, [xsi].dProgress, [xdi].TVNM_TXT.ppText
      .elseif [xdi].TVNM_TXT.dID >= TXT_TOGGLE_ON
        .if [xdi].TVNM_TXT.dID == TXT_FC_COMBO
          m2m [xsi].dFcComboEntry, [xdi].TVNM_TXT.dEntryIndex, eax  ;Position of the popup list
        .endif
        OCall xsi.SetControlText, [xdi].TVNM_TXT.dID, [xdi].TVNM_TXT.ppText
      .endif

    .elseif [xdi].NMHDR.code == TVNMC_DRAW
      .if [xdi].TVNM_DRAW.dID == DRAW_PROGRESS_BAR
        invoke DrawProgressBar, xdi, [xsi].dProgress
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CRect:RECT

  SetObject xsi
  .if wParam != SIZE_MINIMIZED
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov xbx, [xsi].pTextView
    .if xbx != NULL
      invoke SetWindowPos, [xbx].$Obj(TextView).hWnd, HWND_BOTTOM, \
                           CRect.left, CRect.top, CRect.right, CRect.bottom, SWP_NOZORDER
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message. CONTROL + 0 resets the zoom to 100 %.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled, otherwise the result of the default window procedure.

Method Application.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == '0' || wParam == VK_NUMPAD0
    invoke GetKeyState, VK_CONTROL
    .ifBitSet ax, 8000h                                 ;CONTROL pressed
      mov xcx, [xsi].pTextView
      .if xcx != NULL
        invoke SendMessage, [xcx].$Obj(TextView).hWnd, EM_SETZOOM, 0, 0 ;0/0 = 100 %
      .endif
      xor eax, eax
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_KEYDOWN, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTimer
; Purpose:    Event procedure for WM_TIMER message. Advances the progress value and redraws the
;             TextView. Draw requests the bar texts (TXT) and the drawn bar (DRAW) again.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == TIMER_PROGRESS
    mov eax, [xsi].dProgress
    inc eax
    .if eax > 100
      xor eax, eax                                      ;Restart
    .endif
    mov [xsi].dProgress, eax
    mov xbx, [xsi].pTextView
    .if xbx != NULL
      OCall xbx::TextView.Draw
      invoke InvalidateRect, [xbx].$Obj(TextView).hWnd, NULL, FALSE
    .endif
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_TIMER, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the Application window class with the operating system.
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
  m2z WC.hbrBackground
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szApplication, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, offset szIcoName)
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd
