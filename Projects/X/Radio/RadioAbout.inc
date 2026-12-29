; ==================================================================================================
; Title:      RadioAbout.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm about dialog of Radio.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Like the about dialogs of other ObjAsm projects, a DialogModal
;                 with a TextView. This one has the colors of RadioDisplay.
;             - The dialog takes the size of the text, so it needs no scroll bars. The text has no
;               automatic line breaks. Only if the monitor is too small, the text can be scrolled
;               with the mouse wheel and the keyboard.
;             - The version comes from Radio_Shared.inc.
;             - The ObjAsm icon is drawn with the {D 1} command of the TextView: it asks its parent to
;               draw. The no-break spaces (160) behind the command keep its place in the line.
; ==================================================================================================


RA_MAX_TEXT       equ   4096                            ;Markup text in characters
RA_TOUCH_ZOOM     equ   5*TVZOOM_BASE/4                 ;Touch mode

; --------------------------------------------------------------------------------------------------
; Object:     RadioAboutView
; Purpose:    TextView that can be scrolled with the keyboard.

Object RadioAboutView,, TextView
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     RadioAbout
; Purpose:    Modal about dialog. Usage: New, Init, set dHlsPlugin, Show, Done.

Object RadioAbout,, DialogModal
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  StaticMethod      Fit
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, parent window
  VirtualEvent      OnCtlColorDlg,  WM_CTLCOLORDLG, WM_CTLCOLORBTN
  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnNotify,       WM_NOTIFY

  DefineVariable    hBrush,         HBRUSH,     0
  DefineVariable    dHlsPlugin,     DWORD,      0               ;BASSHLS HANDLE or 0

  Embed             View,           RadioAboutView
ObjectEnd


.const
;Markup and names stay in the program, the texts are in Radio_Lang.rc
%CStr szRaName,     "&ABOUT_TEXT"
%CStr szRaVer,      "&VER_PRODUCTVERSION_STR"
%CStr szRaBuild,    "&BUILD_DATE_STR"
%CStr szRaCopy,     "&COPYRIGHT"
CStr szRaDate,      "December 2026"                     ;Last part of COPYRIGHT
CStr szRaHead,      "[N#1B2430,C#C8D2DC,H+1]{PA 14}[H+8,B,C#FFFFFF]Radio[~]{B}[C#46CDBE]"
CStr szRaIcon,      " {D 1}", 160, 160, 160, 160, 160, 160, "ObjAsm.{P}"
CStr szRaGap,       160, 160, 160, 160, 160, 160        ;As in szRaIcon, the place of the icon
CStr szRaLine,      "{B}"
CStr szRaPar,       "{P}"
CStr szRaBold,      "[B,C#46CDBE]"
CStr szRaEnd,       "[~]{B}"
CStr szRaBass,      "Audio library: BASS %s from Un4seen Developments"
CStr szRaHls,       "HLS stations: BASSHLS %s"
CStr szRaNoHls,     "HLS stations: basshls.dll is not loaded, these stations cannot be played"
CStr szRaNew1,      "New stations and new addresses come from the free directory Radio Browser,"
CStr szRaNew2,      "www.radio-browser.info. Only the name, the country and the style are sent."
CStr szRaKeys,      "Keyboard and mouse"
CStr szRaKey1,      "[C#FFFFFF]Enter[~] plays the selected station. Again: stops it"
CStr szRaKey2,      "[C#FFFFFF]Double click[~] plays a station"
CStr szRaKey3,      "[C#FFFFFF]A letter[~] in the list goes to the next name with it"
CStr szRaKey4,      "[C#FFFFFF]*[~] and [C#FFFFFF]?[~] in the station name: Antenne* finds names that begin with it"
CStr szRaKey5,      "[C#FFFFFF]Right click[~] on a station shows what you can do with it"
CStr szRaKey6,      "[C#FFFFFF]F11[~] or a double click on the dark area: small window. ", \
                    "[C#FFFFFF]Space[~] plays and stops there"
CStr szRaKey7,      "[C#FFFFFF]Ctrl + Up, Down[~] or the mouse wheel over the dark area: volume. ", \
                    "[C#FFFFFF]Ctrl + M[~]: mute"
CStr szRaKey8,      "[C#FFFFFF]Alt + Q[~] opens the equalizer, [C#FFFFFF]Alt + R[~] the recently played songs, ", \
                    "[C#FFFFFF]Ctrl + T[~] the stop timer"
CStr szRaKey9,      "[C#FFFFFF]Esc[~] closes the new stations, then clears the filter, then closes the program"
align @WordSize
RaKeys              POINTER szRaKey1, szRaKey2, szRaKey3, szRaKey4, szRaKey5, szRaKey6, szRaKey7, szRaKey8
                    POINTER szRaKey9, NULL

.code
; --------------------------------------------------------------------------------------------------
; Methods:    RadioAboutView.OnGetDlgCode, OnKeyDown
; Purpose:    Event procedures for WM_GETDLGCODE and WM_KEYDOWN: scroll with the keyboard.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result.

Method RadioAboutView.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS                              ;Enter, Esc and Tab belong to the dialog
MethodEnd

Method RadioAboutView.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == VK_UP
    invoke SendMessage, [xsi].hWnd, WM_VSCROLL, SB_LINEUP, 0
  .elseif eax == VK_DOWN
    invoke SendMessage, [xsi].hWnd, WM_VSCROLL, SB_LINEDOWN, 0
  .elseif eax == VK_PRIOR
    invoke SendMessage, [xsi].hWnd, WM_VSCROLL, SB_PAGEUP, 0
  .elseif eax == VK_NEXT || eax == VK_SPACE
    invoke SendMessage, [xsi].hWnd, WM_VSCROLL, SB_PAGEDOWN, 0
  .elseif eax == VK_HOME
    OCall xsi.ScrollByPixels, SB_VERT, -100000
  .elseif eax == VK_END
    OCall xsi.ScrollByPixels, SB_VERT, 100000
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RaVersion
; Purpose:    Append a sentence with a BASS version number to the text.
; Arguments:  Arg1: -> Text.
;             Arg2: -> English sentence with %s for the version.
;             Arg3: Version.
; Return:     Nothing.

RaVersion proc uses xbx xdi xsi pText:PSTRING, pFormat:PSTRING, dVersion:DWORD
  local cLine[256]:CHR, cVersion[32]:CHR, d3:DWORD, d4:DWORD

  mov eax, dVersion
  movzx ebx, al
  mov d4, ebx
  movzx ebx, ah
  mov d3, ebx
  shr eax, 16
  movzx edi, al
  movzx ebx, ah
  invoke wsprintf, addr cVersion, $OfsCStr("%u.%u.%u.%u"), ebx, edi, d3, d4
  mov pTrFormat, $invoke(AppTrStr, pFormat)
  invoke wsprintf, addr cLine, pTrFormat, addr cVersion
  invoke StrCat, pText, addr cLine
  ret
RaVersion endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RaAdd
; Purpose:    Append a translated text and some markup.
; Arguments:  Arg1: -> Text.
;             Arg2: -> English text.
;             Arg3: -> Markup.
; Return:     Nothing.

RaAdd proc pText:PSTRING, pEnglish:PSTRING, pMarkup:PSTRING
  invoke AppTrStr, pEnglish
  invoke StrCat, pText, xax
  invoke StrCat, pText, pMarkup
  ret
RaAdd endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.CtlsSet
; Purpose:    Compose the text, create the TextView and center the dialog on its parent.
; Arguments:  None.
; Return:     Nothing.

Method RadioAbout.CtlsSet, uses xbx xdi xsi
  local Rct:RECT, BRect:RECT, Def:DEF_TEXTVIEW, pText:PSTRING, cLine[256]:CHR

  SetObject xsi
  invoke DlgTouch, [xsi].hWnd, DT_ABOUT
  invoke AppTrDialog, [xsi].hWnd, NULL
  MemAlloc RA_MAX_TEXT*sizeof(CHR)
  mov pText, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  invoke StrCopy, xbx, offset szRaHead
  invoke RaAdd, xbx, offset szRaName, offset szRaEnd
  mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Version %s, %u-bit, build %u of %s"))
  invoke wsprintf, addr cLine, pTrFormat, offset szRaVer, TARGET_BITNESS, BUILD_NUMBER, offset szRaBuild
  invoke StrCat, xbx, addr cLine
  invoke StrCat, xbx, offset szRaPar
  invoke StrCopy, addr cLine, $OfsCStr(169, " ")
  invoke StrCat, addr cLine, offset szRaCopy
  invoke StrPos, addr cLine, offset szRaDate
  .if xax != NULL
    mov xdi, xax
    invoke AppTrCopy, xdi, offset szRaDate
  .endif
  invoke StrCat, xbx, addr cLine
  invoke StrCat, xbx, offset szRaPar
  invoke RaAdd, xbx, $OfsCStr("Built with"), offset szRaIcon
  invoke BASS_GetVersion
  invoke RaVersion, xbx, offset szRaBass, eax
  invoke StrCat, xbx, offset szRaLine
  xor edi, edi
  .if [xsi].dHlsPlugin != 0
    invoke BASS_PluginGetInfo, [xsi].dHlsPlugin
    mov xdi, xax
  .endif
  .if xdi != NULL
    invoke RaVersion, xbx, offset szRaHls, [xdi].BASS_PLUGININFO.version
  .else
    invoke AppTrStr, offset szRaNoHls
    invoke StrCat, xbx, xax
  .endif
  invoke StrCat, xbx, offset szRaPar
  invoke RaAdd, xbx, offset szRaNew1, offset szRaLine
  invoke RaAdd, xbx, offset szRaNew2, offset szRaPar
  invoke StrCat, xbx, offset szRaBold
  invoke RaAdd, xbx, offset szRaKeys, offset szRaEnd
  lea xdi, RaKeys
  .while POINTER ptr [xdi] != NULL
    invoke RaAdd, xbx, POINTER ptr [xdi], offset szRaLine
    add xdi, sizeof(POINTER)
  .endw

  mov Def.xCtlID, IDC_ABOUT_VIEW
  mov Def.dStyle, WS_TABSTOP
  m2z Def.dExStyle
  m2z Def.sdPosX
  m2z Def.sdPosY
  mov Def.dWidth, 100                                   ;Fit sets the size
  mov Def.dHeight, 100
  mov Def.pText, xbx
  OCall [xsi].View::RadioAboutView.Init, xsi, [xsi].hWnd, addr Def
  MemFree pText                                         ;The TextView has a copy
  OCall xsi.Fit

  ;Center it on the parent
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  invoke GetWindowRect, [xsi].hParent, addr BRect
  mov ebx, BRect.left
  add ebx, BRect.right
  sub ebx, Rct.right
  add ebx, Rct.left
  sar ebx, 1
  mov edi, BRect.top
  add edi, BRect.bottom
  sub edi, Rct.bottom
  add edi, Rct.top
  sar edi, 1
  invoke MoveWindowVisible, [xsi].hWnd, ebx, edi
  invoke SetFocus, [xsi].View.hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method RadioAbout.Done, uses xsi
  SetObject xsi
  .if [xsi].View.hWnd != 0
    OCall [xsi].View::RadioAboutView.Done
  .endif
  .if [xsi].hBrush != 0
    invoke DeleteObject, [xsi].hBrush
    m2z [xsi].hBrush
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.Fit
; Purpose:    Give the dialog the size of the text, but not more than the work area of the monitor.
; Arguments:  None.
; Return:     Nothing.

Method RadioAbout.Fit, uses xbx xdi xsi
  local Wnd:RECT, Rct:RECT, Btn:RECT, Info:MONITORINFO, hButton:HWND, dGapX:DWORD, dGapY:DWORD
  local dFrameX:DWORD, dFrameY:DWORD, dBar:DWORD

  SetObject xsi
  .if dTouchDpi != 0                                    ;Larger text. Extent follows
    invoke MulDiv, RA_TOUCH_ZOOM, dTouchDpi, [xsi].View.dLogPixY
    OCall [xsi].View::RadioAboutView.SetZoomFactor, eax
    OCall [xsi].View::RadioAboutView.Reset
    OCall [xsi].View::RadioAboutView.Parse
    OCall [xsi].View::RadioAboutView.SetExtent
    invoke BarAttach, [xsi].View.hWnd, BAR_ABOUT
  .endif
  invoke GetWindowRect, [xsi].hWnd, addr Wnd
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov eax, Wnd.right
  sub eax, Wnd.left
  sub eax, Rct.right
  mov dFrameX, eax
  mov eax, Wnd.bottom
  sub eax, Wnd.top
  sub eax, Rct.bottom
  mov dFrameY, eax

  ;The button keeps its distance to the right and to the bottom, also above it
  mov hButton, $invoke(GetDlgItem, [xsi].hWnd, IDOK)
  invoke GetWindowRect, hButton, addr Btn
  invoke MapWindowPoints, HWND_DESKTOP, [xsi].hWnd, addr Btn, 2
  mov eax, Rct.right
  sub eax, Btn.right
  mov dGapX, eax
  mov eax, Rct.bottom
  sub eax, Btn.bottom
  mov dGapY, eax
  shl eax, 1
  add eax, Btn.bottom
  sub eax, Btn.top
  mov dBar, eax

  mov ebx, [xsi].View.Extent.x                          ;ebx, edi = new client area
  mov edi, [xsi].View.Extent.y
  add edi, dBar
  mov Info.cbSize, sizeof(Info)
  invoke MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr Info
  .if eax != FALSE
    mov eax, Info.rcWork.right
    sub eax, Info.rcWork.left
    sub eax, dFrameX
    .if ebx > eax
      mov ebx, eax
    .endif
    mov eax, Info.rcWork.bottom
    sub eax, Info.rcWork.top
    sub eax, dFrameY
    .if edi > eax                                       ;Too high: first take half of the space above
      mov ecx, edi                                      ;   and below the button, before the text
      sub ecx, eax                                      ;   needs a scroll bar
      inc ecx
      shr ecx, 1                                        ;For each of both
      mov edx, dGapY
      shr edx, 1
      .if ecx > edx
        mov ecx, edx
      .endif
      sub dGapY, ecx
      add ecx, ecx
      sub dBar, ecx
      sub edi, ecx
      .if edi > eax
        mov edi, eax
        .if dTouchDpi != 0                              ;The wide bar needs its own space
          invoke BarSpace, 0
          add ebx, eax
        .endif
      .endif
    .endif
  .endif

  mov eax, ebx
  add eax, dFrameX
  mov Rct.left, eax
  mov eax, edi
  add eax, dFrameY
  mov Rct.top, eax
  invoke SetWindowPos, [xsi].hWnd, 0, 0, 0, Rct.left, Rct.top, \
                       SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  mov eax, edi
  sub eax, dBar
  mov Rct.top, eax
  invoke SetWindowPos, [xsi].View.hWnd, 0, 0, 0, ebx, Rct.top, SWP_NOZORDER or SWP_NOACTIVATE
  .if dTouchDpi != 0                                    ;Bars of the old size. If one is needed, it comes back
    invoke ShowScrollBar, [xsi].View.hWnd, SB_BOTH, FALSE
  .endif
  mov eax, ebx
  sub eax, dGapX
  sub eax, Btn.right
  add eax, Btn.left
  mov Rct.left, eax
  mov eax, Rct.top
  add eax, dGapY
  mov Rct.top, eax
  invoke SetWindowPos, hButton, 0, Rct.left, Rct.top, 0, 0, \
                       SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  invoke InvalidateRect, [xsi].hWnd, NULL, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.Init
; Purpose:    Initialize the dialog.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method RadioAbout.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_ABOUT
  mov [xsi].hBrush, $invoke(CreateSolidBrush, $RGB(27,36,48))  ;As RadioDisplay
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.OnCtlColorDlg
; Purpose:    Event procedure for the background around the button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Brush HANDLE.

Method RadioAbout.OnCtlColorDlg, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, [xsi].hBrush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioAbout.OnDpiChanged, OnLayout
; Purpose:    Event procedures for WM_DPICHANGED and WM_APP_LAYOUT. The dialog manager and the
;             TextView adapt to the new DPI after the first message, the exact size follows later.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioAbout.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method RadioAbout.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Fit
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAbout.OnNotify
; Purpose:    Event procedure for WM_NOTIFY: draw the ObjAsm icon into the text, between "Built with"
;             and "ObjAsm". It is loaded for the present scaling and released at once.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NMHDR.
; Return:     eax = Zero.

Method RadioAbout.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Gap:POINT, sdSize:SDWORD, sdX:SDWORD, sdY:SDWORD, hIcon:HICON, hPrvFont:HANDLE

  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.code == TVNMC_DRAW && [xbx].TVNM_DRAW.dID == 1
    mov xdi, [xbx].TVNM_DRAW.pStyle
    mov hPrvFont, $invoke(SelectObject, [xbx].TVNM_DRAW.hDC, [xdi].TVSTYLE.hFont)
    invoke GetTextExtentPoint32, [xbx].TVNM_DRAW.hDC, offset szRaGap, lengthof(szRaGap) - 1, addr Gap
    invoke SelectObject, [xbx].TVNM_DRAW.hDC, hPrvFont
    mov sdSize, $32($invoke(MulDiv, 16, [xsi].View.dPixZoom, TVZOOM_BASE))
    mov eax, Gap.x                                      ;Center it in the gap and in the line
    sub eax, sdSize
    sar eax, 1
    add eax, [xbx].TVNM_DRAW.Position.x
    mov sdX, eax
    mov eax, [xbx].TVNM_DRAW.dLineHeight
    sub eax, sdSize
    sar eax, 1
    add eax, [xbx].TVNM_DRAW.Position.y
    mov sdY, eax
    invoke LoadImage, hInstance, $OfsCStr("ICON_OBJASM"), IMAGE_ICON, sdSize, sdSize, LR_DEFAULTCOLOR
    .if xax != 0
      mov hIcon, xax
      invoke DrawIconEx, [xbx].TVNM_DRAW.hDC, sdX, sdY, hIcon, sdSize, sdSize, 0, 0, DI_NORMAL
      invoke DestroyIcon, hIcon
    .endif
  .endif
  xor eax, eax
MethodEnd
