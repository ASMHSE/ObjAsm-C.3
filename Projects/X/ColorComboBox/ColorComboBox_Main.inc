; ==================================================================================================
; Title:      ColorComboBox_Main.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm ColorComboBox control demo.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


CLSSTYLE equ CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT or CS_VREDRAW or CS_HREDRAW

CStr szApplication, "Application"                       ;Creates szApplication string in .const


Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  RedefineMethod    Done
  RedefineMethod    Init                                ;Init method redefinition
  VirtualMethod     Layout
  StaticMethod      Startup

  VirtualEvent      OnCommand,  WM_COMMAND
  VirtualEvent      OnDpiChanged, WM_DPICHANGED
  VirtualEvent      OnPaint,    WM_PAINT

  Embed ComboBack, ColorComboBox                        ;Background color
  Embed ComboText, ColorComboBox                        ;Text color

  DefineVariable    hSampleFont,  HFONT,  0
  DefineVariable    hLabelFont,   HFONT,  0
  DefineVariable    dDpi,         DWORD,  96              ;DPI of the monitor the window is on
ObjectEnd                                               ;Ends object definition


.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the Application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].ComboBack::ColorComboBox.Done
  OCall [xsi].ComboText::ColorComboBox.Done
  .if [xsi].hSampleFont != 0
    invoke DeleteObject, [xsi].hSampleFont
  .endif
  .if [xsi].hLabelFont != 0
    invoke DeleteObject, [xsi].hLabelFont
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
  local DefCombo:DEF_COLORCOMBOBOX

  SetObject xsi
  ACall xsi.Init
  mov dWndWidth, 520                                    ;Default creation width
  mov dWndHeight, 360                                   ;Default creation height

  mov dWndPosX, $32($invoke(CenterForm, dWndWidth,  $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))

  invoke CreateWindowEx, WS_EX_LEFT or WS_EX_APPWINDOW, \
                         offset szApplication, offset szAppTitle, WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf

  ;Both controls share the custom colors of the ChooseColor dialog (default behaviour).
  ;Use CCBM_SETCUSTCOLORS to give them an array owned by the application instead.

  ;Background color combo box
  mov [xsi].ComboBack.Color, $RGB(255,255,192)
  mov DefCombo.xCtlID, IDC_COLORCOMBO_BACK
  mov DefCombo.dStyle, 0
  mov DefCombo.dExStyle, 0
  c2m DefCombo.pTitle, $OfsCStr("More colors..."), xax
  mov DefCombo.sdPosX, 110
  mov DefCombo.sdPosY, 20
  mov DefCombo.dWidth, 80
  mov DefCombo.dHeight, 24
  OCall [xsi].ComboBack::ColorComboBox.Init, xsi, [xsi].hWnd, addr DefCombo

  ;Text color combo box, with a translated button text
  mov [xsi].ComboText.Color, $RGB(000,000,128)
  or [xsi].ComboText.dDialogFlags, CC_FULLOPEN
  mov DefCombo.xCtlID, IDC_COLORCOMBO_TEXT
  m2z DefCombo.pTitle                                   ;The button text is set below
  mov DefCombo.sdPosX, 110
  mov DefCombo.sdPosY, 56
  OCall [xsi].ComboText::ColorComboBox.Init, xsi, [xsi].hWnd, addr DefCombo

  ;Translate the button text of the second control (German). It is copied, so a buffer filled with
  ;LoadString can be used too. For controls of a dialog resource, send CCBM_SETLABEL instead.
  OCall [xsi].ComboText::ColorComboBox.SetLabel, CCB_LABEL_MORE, $OfsCStr("Weitere Farben...")

  ;Scale the window to the DPI of its monitor (positions above are 96 DPI values)
  OCall [xsi].ComboBack::ColorComboBox.GetDpi
  mov [xsi].dDpi, eax
  invoke MulDiv, dWndWidth, [xsi].dDpi, 96
  mov dWndWidth, eax
  invoke MulDiv, dWndHeight, [xsi].dDpi, 96
  mov dWndHeight, eax
  invoke SetWindowPos, [xsi].hWnd, NULL, 0, 0, dWndWidth, dWndHeight, \
                       SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  OCall xsi.Layout

  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL          ;Show the window
  invoke UpdateWindow, [xsi].hWnd                       ;Update if necessary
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
  mov xax, wParam
  .if (ax == IDC_COLORCOMBO_BACK) || (ax == IDC_COLORCOMBO_TEXT)
    shr eax, 16
    .if eax == CCBN_SELCHANGE
      invoke InvalidateRect, [xsi].hWnd, NULL, TRUE     ;Repaint with the new colors
    .endif
    xor eax, eax

  .elseif ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif ax == IDM_ABOUT
    New Dlg::DialogAbout
    invoke LoadIcon, hInstance, offset szIcoName
    OCall Dlg::DialogAbout.Init, xsi, [xsi].hWnd, xax, offset szAboutText
    OCall Dlg::DialogAbout.Show
    OCall Dlg::DialogAbout.Done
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
; Method:     Application.Layout
; Purpose:    Place the controls and create the fonts for the current DPI.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xsi
  local sdPosX:SDWORD, sdPosY:SDWORD, dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  mov dWidth, $32($invoke(MulDiv, 80, [xsi].dDpi, 96))
  mov dHeight, $32($invoke(MulDiv, 24, [xsi].dDpi, 96))
  mov sdPosX, $32($invoke(MulDiv, 110, [xsi].dDpi, 96))
  mov sdPosY, $32($invoke(MulDiv, 20, [xsi].dDpi, 96))
  invoke MoveWindow, [xsi].ComboBack.hWnd, sdPosX, sdPosY, dWidth, dHeight, TRUE
  mov sdPosY, $32($invoke(MulDiv, 56, [xsi].dDpi, 96))
  invoke MoveWindow, [xsi].ComboText.hWnd, sdPosX, sdPosY, dWidth, dHeight, TRUE

  .if [xsi].hSampleFont != 0
    invoke DeleteObject, [xsi].hSampleFont
  .endif
  invoke MulDiv, -40, [xsi].dDpi, 96
  invoke CreateFont, eax, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                     DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
  mov [xsi].hSampleFont, xax

  .if [xsi].hLabelFont != 0
    invoke DeleteObject, [xsi].hLabelFont
  .endif
  invoke MulDiv, -12, [xsi].dDpi, 96
  invoke CreateFont, eax, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                     DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
  mov [xsi].hLabelFont, xax
  invoke InvalidateRect, [xsi].hWnd, NULL, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message. The window moved to a monitor with another
;             DPI or the display scale was changed.
; Arguments:  Arg1: First message parameter: LOWORD = new DPI.
;             Arg2: Second message parameter: -> suggested window RECT.
; Return:     eax = Zero.

Method Application.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dWidth:DWORD, dHeight:DWORD

  SetObject xsi
  mov xax, wParam
  movzx eax, ax
  mov [xsi].dDpi, eax
  mov xbx, lParam
  assume xbx:ptr RECT
  mov eax, [xbx].right
  sub eax, [xbx].left
  mov dWidth, eax
  mov eax, [xbx].bottom
  sub eax, [xbx].top
  mov dHeight, eax
  invoke SetWindowPos, [xsi].hWnd, NULL, [xbx].left, [xbx].top, dWidth, dHeight, \
                       SWP_NOZORDER or SWP_NOACTIVATE
  assume xbx:NOTHING
  OCall xsi.Layout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnPaint, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, hDC:HDC, Rct:RECT, hPrevFont:HFONT

  SetObject xsi
  mov hDC, $invoke(BeginPaint, [xsi].hWnd, addr PS)

  ;Background with the picked color
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke SetDCBrushColor, hDC, [xsi].ComboBack.Color
  invoke GetStockObject, DC_BRUSH
  invoke FillRect, hDC, addr Rct, xax

  ;Labels
  invoke SetBkMode, hDC, TRANSPARENT
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hLabelFont)
  invoke SetTextColor, hDC, $RGB(000,000,000)
  mov ebx, $32($invoke(MulDiv, 20, [xsi].dDpi, 96))
  invoke MulDiv, 25, [xsi].dDpi, 96
  invoke TextOut, hDC, ebx, eax, $OfsCStr("Background:"), 11
  invoke MulDiv, 61, [xsi].dDpi, 96
  invoke TextOut, hDC, ebx, eax, $OfsCStr("Text:"), 5

  ;Sample text with the picked text color
  invoke SelectObject, hDC, [xsi].hSampleFont
  invoke SetTextColor, hDC, [xsi].ComboText.Color
  mov Rct.top, $32($invoke(MulDiv, 100, [xsi].dDpi, 96))
  invoke DrawTextEx, hDC, $OfsCStr("ObjAsm ColorComboBox"), -1, addr Rct, \
                     DT_CENTER or DT_VCENTER or DT_SINGLELINE, NULL
  invoke SelectObject, hDC, hPrevFont

  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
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
  m2z WC.hbrBackground                                  ;OnPaint draws the whole client area
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szApplication, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, offset szIcoName)
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd
