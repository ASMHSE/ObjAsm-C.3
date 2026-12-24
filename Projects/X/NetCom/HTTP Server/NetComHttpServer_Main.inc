; ==================================================================================================
; Title:      NetComHttpServer_Main.inc
; Author:     G. Friedrich
; Version:    See NetComHttpServer.asm
; Purpose:    Window of the HTTP server.
;               - Header band with the server URLs, uptime, status pill and Start/Stop button.
;               - Four stat cards (requests, connections, received, sent).
;               - Activity log (ListView) with one row per request, newest first.
;               - Statusbar with the last request, engine counters and version.
;               - Flicker free, double buffered painting; DPI aware metrics.
; Notes:      The worker threads of NetCom never touch the GUI. They queue a heap allocated HTTP_LOG
;             in Shared and post WM_APP_LOG. PostMessage is used, not SendMessage, so a worker never
;             waits for the GUI thread, which itself waits for the workers in StopServer.
; ==================================================================================================


CLSSTYLE equ CS_BYTEALIGNWINDOW or CS_BYTEALIGNCLIENT or CS_VREDRAW or CS_HREDRAW

CStr szClassName, "OAC_NetComHttpServer"
%CStr szVersionStr, "&VER_PRODUCTVERSION_STR"

IDC_LOG             equ   2001
IDC_STATUS          equ   2002
LOG_MAX_ROWS        equ   2000                          ;Oldest rows are dropped beyond this count
LV_EXSTYLE          equ   LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER or LVS_EX_LABELTIP

;Columns of the activity log
LOG_COL_TIME        equ   0
LOG_COL_CLIENT      equ   1
LOG_COL_PROTO       equ   2
LOG_COL_REQUEST     equ   3
LOG_COL_STATUS      equ   4
LOG_COL_SIZE        equ   5
LOG_COL_DURATION    equ   6
LOG_COL_COUNT       equ   7

HTTP_ACCEPTORS      equ   8                             ;Connections waiting for a client, per port

;State of a port
PORT_OFF            equ   0
PORT_RUNNING        equ   1
PORT_FAILED         equ   2
PORT_NOCERT         equ   3                             ;HTTPS: there is no certificate

;Colors (COLORREF = 00BBGGRRh)
CLR_BACKGROUND      equ   00F0F0F0h                     ;RGB(240,240,240)  Windows dialog gray
CLR_HEADER          equ   00F9F9F9h                     ;RGB(249,249,249)
CLR_ACCENT          equ   00D5D5D5h                     ;RGB(213,213,213)  separator line
CLR_TITLE           equ   00202020h                     ;RGB( 32, 32, 32)
CLR_SUBTITLE        equ   00606060h                     ;RGB( 96, 96, 96)
CLR_CARD            equ   00FFFFFFh                     ;RGB(255,255,255)
CLR_CARD_BORDER     equ   00D9D9D9h                     ;RGB(217,217,217)
CLR_TEXT            equ   00202020h                     ;RGB( 32, 32, 32)
CLR_TEXT_DIM        equ   00606060h                     ;RGB( 96, 96, 96)
CLR_OK              equ   00327D2Eh                     ;RGB( 46,125, 50)
CLR_NOK             equ   002828C6h                     ;RGB(198, 40, 40)
CLR_WARN            equ   000051E6h                     ;RGB(230, 81,  0)
CLR_PILL_OK         equ   00548B22h                     ;RGB( 34,139, 84)
CLR_PILL_NOK        equ   001C1CB9h                     ;RGB(185, 28, 28)
CLR_PILL_TEXT       equ   00FFFFFFh                     ;White
CLR_PILL_BUSY       equ   000677D9h                     ;RGB(217,119,  6)

DT_LABEL            equ   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS

APP_LAYOUT struct
  rcHeader          RECT    <>
  rcCards           RECT    4 dup (<>)
  rcLabel           RECT    <>
  rcList            RECT    <>
APP_LAYOUT ends


Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  RedefineMethod    Done
  RedefineMethod    Init
  RedefineMethod    OnGetMinMaxInfo,  WPARAM, LPARAM
  RedefineMethod    OnSize,           WPARAM, LPARAM
  StaticMethod      Startup

  StaticMethod      StartServer
  StaticMethod      StopServer
  StaticMethod      StartPort,        POINTER, DWORD
  StaticMethod      UpdateState

  StaticMethod      AddColumn,        DWORD, DWORD, DWORD, PSTRING
  StaticMethod      CopyUrl
  StaticMethod      CreateCertificate
  StaticMethod      TrustCertificate
  StaticMethod      CreateControls
  StaticMethod      DrawLabel,        HDC, PSTRING, PRECT, DWORD, HFONT, DWORD
  StaticMethod      EditSettings
  StaticMethod      GetLayout,        POINTER
  StaticMethod      LogAdd,           POINTER
  StaticMethod      LogDrain,         DWORD
  StaticMethod      MakeFont,         DWORD, DWORD
  StaticMethod      OpenUrl,          PSTRING
  StaticMethod      PaintCard,        HDC, PRECT, PSTRING, PSTRING, PSTRING
  StaticMethod      PaintDashboard,   HDC, PRECT
  StaticMethod      Px,               DWORD
  StaticMethod      SetStatus,        PSTRING
  StaticMethod      ShowHelp
  StaticMethod      UpdateStatusbar

  VirtualEvent      OnAppLog,         WM_APP_LOG
  VirtualEvent      OnCommand,        WM_COMMAND
  VirtualEvent      OnDestroy,        WM_DESTROY
  VirtualEvent      OnEraseBkgnd,     WM_ERASEBKGND
  VirtualEvent      OnNotify,         WM_NOTIFY
  VirtualEvent      OnPaint,          WM_PAINT
  VirtualEvent      OnTimer,          WM_TIMER

  ;Server state
  DefineVariable    bRunning,         DWORD,        FALSE ;The engine is running
  DefineVariable    dHttpState,       DWORD,        PORT_OFF
  DefineVariable    dHttpsState,      DWORD,        PORT_OFF
  DefineVariable    cHttpUrl,         CHR,          128 dup(0)  ;Empty if not running
  DefineVariable    cHttpsUrl,        CHR,          128 dup(0)

  ;GUI state
  DefineVariable    hLog,             HWND,         0     ;Activity ListView
  DefineVariable    hStatus,          HWND,         0     ;Statusbar
  DefineVariable    hStartStop,       HWND,         0     ;Start/Stop button
  DefineVariable    hFontTitle,       HFONT,        0
  DefineVariable    hFontSub,         HFONT,        0
  DefineVariable    hFontCaption,     HFONT,        0
  DefineVariable    hFontValue,       HFONT,        0
  DefineVariable    hFontUI,          HFONT,        0
  DefineVariable    dDpi,             DWORD,        96
  DefineVariable    dM,               DWORD,        12    ;Margin [px], DPI scaled
  DefineVariable    dHdrH,            DWORD,        68    ;Header height [px], DPI scaled
  DefineVariable    dCardH,           DWORD,        94    ;Card height [px], DPI scaled
  DefineVariable    dLblH,            DWORD,        30    ;Section label height [px], DPI scaled
  DefineVariable    dTopmost,         DWORD,        FALSE

  Embed   Server,       NetComEngine
  Embed   Http,         HttpProtocol
  Embed   Https,        HttpsProtocol
  DefineVariable    Shared,           HTTP_SHARED,  {}
ObjectEnd                                               ;Ends object definition


.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

if IMPLEMENT

TimerID equ 1

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  CF_TCHAR equ CF_UNICODETEXT
else
  CF_TCHAR equ CF_TEXT
endif

.const
  CStr szHelpText, "The server sends the files of the web folder to every browser that asks for them. ", \
                   "The start page of a folder is index.html.", 13, 10, 13, 10, \
                   "Built-in addresses:", 13, 10, \
                   "   /time", 9, "current time", 13, 10, \
                   "   /status", 9, "counters of the server (JSON)", 13, 10, \
                   "   /form", 9, "shows the fields of a submitted form (POST)", 13, 10, 13, 10, \
                   "Ports, web folder and access: menu Server/Settings.", 13, 10, \
                   "HTTPS needs a certificate: menu Server/Create test certificate."

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  FillSolid
; Purpose:    Fills a rectangle with a solid color.
; Arguments:  Arg1: Device context.
;             Arg2: -> RECT.
;             Arg3: COLORREF.
; Return:     Nothing.

FillSolid proc uses xbx hDC:HDC, pRect:PRECT, dColor:DWORD
  invoke CreateSolidBrush, dColor
  mov xbx, xax
  invoke FillRect, hDC, pRect, xbx
  invoke DeleteObject, xbx
  ret
FillSolid endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatBytes
; Purpose:    Formats a byte count as "123 B", "12.3 KB", "4.5 MB", "1.2 GB" or "1.0 TB".
; Arguments:  Arg1: -> Destination buffer (at least 32 CHRs).
;             Arg2: Low DWORD of the byte count.
;             Arg3: High DWORD of the byte count.
; Return:     Nothing.

FormatBytes proc uses xbx pBuffer:PSTRING, dLow:DWORD, dHigh:DWORD
  mov eax, dLow
  mov edx, dHigh
  .if edx == 0 && eax < 1024
    invoke wsprintf, pBuffer, $OfsCStr("%lu B"), dLow
  .else
    mov xbx, $OfsCStr("KMGTPE")                         ;xbx -> letter of the unit
    .while edx != 0 || eax >= 100000h
      shrd eax, edx, 10
      shr edx, 10
      add xbx, sizeof(CHR)
    .endw
    lea eax, [eax + 4*eax]                              ;eax < 2^20: no overflow
    shl eax, 1
    shr eax, 10                                         ;eax = tenths of the unit
    xor edx, edx
    mov ecx, 10
    div ecx                                             ;eax = whole part, edx = tenth
    mov dLow, eax
    mov dHigh, edx
    movzx ebx, CHR ptr [xbx]
    invoke wsprintf, pBuffer, $OfsCStr("%lu.%lu %cB"), dLow, dHigh, ebx
  .endif
  ret
FormatBytes endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetStatusText
; Purpose:    Returns the text of the status column.
; Arguments:  Arg1: -> Destination buffer (at least 64 CHRs).
;             Arg2: -> HTTP_LOG.
; Return:     Nothing.

GetStatusText proc uses xbx pBuffer:PSTRING, pEntry:POINTER
  local cReason[48]:CHR

  mov xbx, pEntry
  .if [xbx].HTTP_LOG.bAborted != FALSE
    .if [xbx].HTTP_LOG.dProto == HTTP_PROTO_TLS
      invoke StrCopy, pBuffer, $OfsCStr("No connection")
    .elseif [xbx].HTTP_LOG.dStatus == 0
      invoke StrCopy, pBuffer, $OfsCStr("No response")
    .else
      invoke wsprintf, pBuffer, $OfsCStr("%lu, aborted"), [xbx].HTTP_LOG.dStatus
    .endif
  .else
    invoke HttpReason, [xbx].HTTP_LOG.dStatus
    invoke HttpAnsiToText, addr cReason, xax, lengthof cReason
    invoke wsprintf, pBuffer, $OfsCStr("%lu %s"), [xbx].HTTP_LOG.dStatus, addr cReason
  .endif
  ret
GetStatusText endp

; --------------------------------------------------------------------------------------------------
; Method:    Application.AddColumn
; Purpose:   Adds a column to the activity log.
; Arguments: Arg1: Column index.
;            Arg2: Width [px @ 96 DPI].
;            Arg3: Alignment (LVCFMT_xxx).
;            Arg4: -> Title.
; Return:    Nothing.

Method Application.AddColumn, uses xsi, dIndex:DWORD, dWidth:DWORD, dAlign:DWORD, pTitle:PSTRING
  local lvc:LVCOLUMN

  SetObject xsi
  mov lvc.mask_, LVCF_FMT or LVCF_WIDTH or LVCF_TEXT or LVCF_SUBITEM
  m2m lvc.fmt, dAlign, eax
  OCall xsi.Px, dWidth
  mov lvc.cx_, eax
  m2m lvc.pszText, pTitle, xax
  m2m lvc.iSubItem, dIndex, eax
  invoke SendMessage, [xsi].hLog, LVM_INSERTCOLUMN, dIndex, addr lvc
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.CopyUrl
; Purpose:   Copies the server URL to the clipboard: HTTP, or HTTPS if HTTP is not running.
; Arguments: None.
; Return:    Nothing.

Method Application.CopyUrl, uses xbx xdi xsi
  SetObject xsi
  lea xdi, [xsi].cHttpUrl
  .if CHR ptr [xdi] == 0
    lea xdi, [xsi].cHttpsUrl
  .endif
  invoke StrLength, xdi
  inc eax
if sizeof(CHR) eq 2
  shl eax, 1
endif                                                   ;Size in BYTEs incl. ZTC
  invoke GlobalAlloc, GMEM_MOVEABLE, xax
  mov xbx, xax
  .if xbx != 0
    invoke GlobalLock, xbx
    .if xax != NULL
      invoke StrCopy, xax, xdi
      invoke GlobalUnlock, xbx
      invoke OpenClipboard, [xsi].hWnd
    .endif
    .if eax != 0
      invoke EmptyClipboard
      invoke SetClipboardData, CF_TCHAR, xbx
      .if xax == 0
        invoke GlobalFree, xbx                          ;Clipboard did not take ownership
      .endif
      invoke CloseClipboard
    .else
      invoke GlobalFree, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.CreateCertificate
; Purpose:   Creates a self-signed certificate for HTTPS with a PowerShell script, if there is none,
;            and offers to trust it.
; Arguments: None.
; Return:    Nothing.

Method Application.CreateCertificate, uses xbx xsi
  local cCommand[MAX_PATH + 128]:CHR, StartInfo:STARTUPINFO, ProcInfo:PROCESS_INFORMATION
  local dExitCode:DWORD

  SetObject xsi
  .if Settings.cCertName != 0
    invoke MessageBox, [xsi].hWnd, \
           $OfsCStr("The server uses the certificate for a domain name. To use a test certificate, ", \
                    "clear the domain name in the settings first."), \
           offset szAppTitle, MB_OK or MB_ICONINFORMATION
    ExitMethod
  .endif

  OCall [xsi].Https::HttpsProtocol.HasCertificate
  .if eax != FALSE
    OCall xsi.TrustCertificate
    ExitMethod
  .endif

  invoke MessageBox, [xsi].hWnd, \
         $OfsCStr("Create a test certificate for HTTPS in your personal certificate store?"), \
         offset szAppTitle, MB_YESNO or MB_ICONQUESTION
  .if eax == IDYES
    invoke SetCursor, $invoke(LoadCursor, NULL, IDC_WAIT)
    invoke StrECopy, addr cCommand, $OfsCStr("powershell.exe -NoProfile -ExecutionPolicy Bypass -File ")
    mov xbx, xax
    mov CHR ptr [xbx], '"'
    add xbx, sizeof(CHR)
    invoke StrECopy, xbx, offset cAppFolder
    invoke StrECopy, xax, $OfsCStr("\CreateTestCertificate.ps1")
    mov CHR ptr [xax], '"'
    mov CHR ptr [xax + sizeof(CHR)], 0

    mov dExitCode, -1
    invoke MemZero, addr StartInfo, sizeof StartInfo
    mov StartInfo.cb, sizeof StartInfo
    invoke CreateProcess, NULL, addr cCommand, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, \
                          offset cAppFolder, addr StartInfo, addr ProcInfo
    .if eax != FALSE
      invoke WaitForSingleObject, ProcInfo.hProcess, 60000
      invoke GetExitCodeProcess, ProcInfo.hProcess, addr dExitCode
      invoke CloseHandle, ProcInfo.hThread
      invoke CloseHandle, ProcInfo.hProcess
    .endif
    .if dExitCode == 0
      .if [xsi].bRunning != FALSE                       ;Use it at once
        OCall xsi.StopServer
        OCall xsi.StartServer
      .endif
      OCall xsi.SetStatus, $OfsCStr("Test certificate created")
      OCall xsi.TrustCertificate
    .else
      invoke MessageBox, [xsi].hWnd, \
             $OfsCStr("The certificate could not be created. ", \
                      "Run CreateTestCertificate.ps1 in PowerShell to see the reason."), \
             offset szAppTitle, MB_OK or MB_ICONERROR
    .endif
    invoke SetCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.TrustCertificate
; Purpose:   Asks if the test certificate should be trusted. If not, everything works too, but
;            browsers show a warning and refuse the certificate on additional connections.
; Arguments: None.
; Return:    Nothing.

Method Application.TrustCertificate, uses xsi
  local dTrusted:DWORD

  SetObject xsi
  invoke MessageBox, [xsi].hWnd, \
         $OfsCStr("The test certificate is ready. Should Windows trust it for your user account?", \
                  13, 10, 13, 10, \
                  "Yes: Browsers show no warning. Windows asks for your permission next.", 13, 10, \
                  "No: HTTPS works too, but browsers show a warning."), \
         offset szAppTitle, MB_YESNO or MB_ICONQUESTION
  .if eax == IDYES
    invoke EnableWindow, [xsi].hWnd, FALSE              ;Windows shows its question without owner
    OCall [xsi].Https::HttpsProtocol.TrustCertificate
    mov dTrusted, eax
    invoke EnableWindow, [xsi].hWnd, TRUE
    invoke SetForegroundWindow, [xsi].hWnd
    .if dTrusted != FALSE
      OCall xsi.SetStatus, $OfsCStr("The test certificate is trusted. Restart the browser")
    .else
      OCall xsi.SetStatus, $OfsCStr("The test certificate is not trusted")
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.CreateControls
; Purpose:   Creates the fonts, the button, the activity ListView and the Statusbar.
; Arguments: None.
; Return:    Nothing.

Method Application.CreateControls, uses xbx xsi
  local icc:INITCOMMONCONTROLSEX

  SetObject xsi
  mov icc.dwSize, sizeof(INITCOMMONCONTROLSEX)
  mov icc.dwICC, ICC_LISTVIEW_CLASSES or ICC_BAR_CLASSES
  invoke InitCommonControlsEx, addr icc

  ;Fonts
  mov [xsi].hFontTitle,   $OCall(xsi.MakeFont, 22, FW_SEMIBOLD)
  mov [xsi].hFontSub,     $OCall(xsi.MakeFont, 13, FW_NORMAL)
  mov [xsi].hFontCaption, $OCall(xsi.MakeFont, 11, FW_SEMIBOLD)
  mov [xsi].hFontValue,   $OCall(xsi.MakeFont, 26, FW_SEMIBOLD)
  mov [xsi].hFontUI,      $OCall(xsi.MakeFont, 13, FW_NORMAL)

  ;Start/Stop button
  invoke CreateWindowEx, 0, $OfsCStr("BUTTON"), $OfsCStr("Start"), \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or BS_PUSHBUTTON, \
                         0, 0, 100, 28, [xsi].hWnd, IDM_STARTSTOP, hInstance, NULL
  mov [xsi].hStartStop, xax
  invoke SendMessage, [xsi].hStartStop, WM_SETFONT, [xsi].hFontUI, FALSE

  ;Statusbar
  invoke CreateWindowEx, 0, $OfsCStr("msctls_statusbar32"), NULL, \
                         WS_CHILD or WS_VISIBLE or SBARS_SIZEGRIP, \
                         0, 0, 0, 0, [xsi].hWnd, IDC_STATUS, hInstance, NULL
  mov [xsi].hStatus, xax
  invoke SendMessage, [xsi].hStatus, WM_SETFONT, [xsi].hFontUI, FALSE

  ;Activity ListView
  invoke CreateWindowEx, 0, $OfsCStr("SysListView32"), NULL, \
                         WS_CHILD or WS_VISIBLE or WS_BORDER or WS_TABSTOP or LVS_REPORT or \
                         LVS_SINGLESEL or LVS_SHOWSELALWAYS or LVS_NOSORTHEADER, \
                         0, 0, 100, 100, [xsi].hWnd, IDC_LOG, hInstance, NULL
  mov [xsi].hLog, xax
  invoke SendMessage, [xsi].hLog, LVM_SETEXTENDEDLISTVIEWSTYLE, LV_EXSTYLE, LV_EXSTYLE
  invoke SetWindowTheme, [xsi].hLog, $OfsCStr("Explorer"), NULL
  invoke SendMessage, [xsi].hLog, WM_SETFONT, [xsi].hFontUI, FALSE

  OCall xsi.AddColumn, LOG_COL_TIME,      70, LVCFMT_LEFT,  $OfsCStr("Time")
  OCall xsi.AddColumn, LOG_COL_CLIENT,   140, LVCFMT_LEFT,  $OfsCStr("Client")
  OCall xsi.AddColumn, LOG_COL_PROTO,     66, LVCFMT_LEFT,  $OfsCStr("Protocol")
  OCall xsi.AddColumn, LOG_COL_REQUEST,  280, LVCFMT_LEFT,  $OfsCStr("Request")
  OCall xsi.AddColumn, LOG_COL_STATUS,   150, LVCFMT_LEFT,  $OfsCStr("Status")
  OCall xsi.AddColumn, LOG_COL_SIZE,      76, LVCFMT_RIGHT, $OfsCStr("Size")
  OCall xsi.AddColumn, LOG_COL_DURATION,  76, LVCFMT_RIGHT, $OfsCStr("Duration")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.Done
; Purpose:   Stops the server and finalizes the application object.
; Arguments: None.
; Return:    Nothing.

Method Application.Done, uses xbx xsi
  SetObject xsi
  OCall xsi.StopServer
  OCall xsi.LogDrain, FALSE                             ;Free what the GUI did not consume
  invoke DeleteCriticalSection, addr [xsi].Shared.LogCS
  invoke DeleteCriticalSection, addr [xsi].Shared.Login.LoginCS
  invoke DeleteObject, [xsi].hFontTitle
  invoke DeleteObject, [xsi].hFontSub
  invoke DeleteObject, [xsi].hFontCaption
  invoke DeleteObject, [xsi].hFontValue
  invoke DeleteObject, [xsi].hFontUI
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.DrawLabel
; Purpose:   Draws a text with the given font and color.
; Arguments: Arg1: Device context.
;            Arg2: -> Text.
;            Arg3: -> RECT.
;            Arg4: COLORREF.
;            Arg5: Font HANDLE.
;            Arg6: DrawText flags.
; Return:    Nothing.

Method Application.DrawLabel,, hDC:HDC, pText:PSTRING, pRect:PRECT, dColor:DWORD, hFont:HFONT, \
                               dFlags:DWORD
  invoke SelectObject, hDC, hFont
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFlags
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.EditSettings
; Purpose:   Shows the settings dialog. A running server is restarted with the new settings.
; Arguments: None.
; Return:    Nothing.

Method Application.EditSettings, uses xbx xsi
  local pDlg:POINTER

  SetObject xsi
  New SettingsDlg
  .if xax != NULL
    mov pDlg, xax
    OCall pDlg::SettingsDlg.Init, xsi, [xsi].hWnd
    OCall pDlg::SettingsDlg.Show
    mov xbx, pDlg
    .if [xbx].$Obj(SettingsDlg).bAccepted != FALSE
      mov ebx, [xsi].bRunning
      .if ebx != FALSE
        OCall xsi.StopServer
      .endif
      mov xax, pDlg
      invoke MemClone, offset Settings, addr [xax].$Obj(SettingsDlg).Work, sizeof SETTINGS
      invoke SettingsSave
      .if ebx != FALSE
        OCall xsi.StartServer
      .endif
    .endif
    Destroy pDlg
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.GetLayout
; Purpose:   Computes the rectangles of the client area elements.
; Arguments: Arg1: -> APP_LAYOUT.
; Return:    Nothing.

Method Application.GetLayout, uses xbx xdi xsi, pLayout:POINTER
  local rc:RECT, rcSb:RECT, dSbH:DWORD, dCw:DWORD, dTop:DWORD

  SetObject xsi
  mov xdi, pLayout
  invoke GetClientRect, [xsi].hWnd, addr rc
  mov dSbH, 0
  .if [xsi].hStatus != 0
    invoke GetWindowRect, [xsi].hStatus, addr rcSb
    mov eax, rcSb.bottom
    sub eax, rcSb.top
    mov dSbH, eax
  .endif

  ;Header
  mov [xdi].APP_LAYOUT.rcHeader.left, 0
  mov [xdi].APP_LAYOUT.rcHeader.top, 0
  m2m [xdi].APP_LAYOUT.rcHeader.right, rc.right, eax
  m2m [xdi].APP_LAYOUT.rcHeader.bottom, [xsi].dHdrH, eax

  ;Cards: 4 equal columns separated by dM
  mov eax, rc.right
  mov ecx, [xsi].dM
  sub eax, ecx
  sub eax, ecx                                          ;Inner width
  lea ecx, [ecx + 2*ecx]
  sub eax, ecx                                          ;Minus 3 gaps
  .if SDWORD ptr eax < 4
    mov eax, 4
  .endif
  shr eax, 2
  mov dCw, eax

  mov eax, [xsi].dHdrH
  add eax, [xsi].dM
  mov dTop, eax

  lea xdx, [xdi].APP_LAYOUT.rcCards
  xor ebx, ebx
  .while ebx < 4
    mov eax, dCw
    add eax, [xsi].dM
    mul ebx                                             ;edx is clobbered
    add eax, [xsi].dM
    lea xdx, [xdi].APP_LAYOUT.rcCards
    mov ecx, ebx
    shl ecx, 4                                          ;sizeof(RECT) = 16
    add xdx, xcx
    mov [xdx].RECT.left, eax
    add eax, dCw
    .if ebx == 3
      mov eax, rc.right
      sub eax, [xsi].dM
    .endif
    mov [xdx].RECT.right, eax
    m2m [xdx].RECT.top, dTop, eax
    add eax, [xsi].dCardH
    mov [xdx].RECT.bottom, eax
    inc ebx
  .endw

  ;Section label
  mov eax, dTop
  add eax, [xsi].dCardH
  add eax, [xsi].dM
  mov [xdi].APP_LAYOUT.rcLabel.top, eax
  add eax, [xsi].dLblH
  mov [xdi].APP_LAYOUT.rcLabel.bottom, eax
  m2m [xdi].APP_LAYOUT.rcLabel.left, [xsi].dM, ecx
  mov ecx, rc.right
  sub ecx, [xsi].dM
  mov [xdi].APP_LAYOUT.rcLabel.right, ecx

  ;Activity list
  mov [xdi].APP_LAYOUT.rcList.top, eax
  m2m [xdi].APP_LAYOUT.rcList.left, [xsi].dM, edx
  mov [xdi].APP_LAYOUT.rcList.right, ecx
  mov ecx, rc.bottom
  sub ecx, dSbH
  sub ecx, [xsi].dM
  .if SDWORD ptr ecx < SDWORD ptr eax
    mov ecx, eax
  .endif
  mov [xdi].APP_LAYOUT.rcList.bottom, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.Init
; Purpose:   Initalizes the application object, creates the window and starts the server.
; Arguments: None.
; Return:    Nothing.

Method Application.Init, uses xbx xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD, hDC:HDC

  SetObject xsi
  ACall xsi.Init
  invoke InitializeCriticalSection, addr [xsi].Shared.LogCS
  invoke InitializeCriticalSection, addr [xsi].Shared.Login.LoginCS
  invoke SettingsLoad

  ;DPI dependent metrics
  mov hDC, $invoke(GetDC, 0)
  invoke GetDeviceCaps, hDC, LOGPIXELSY
  mov [xsi].dDpi, eax
  invoke ReleaseDC, 0, hDC
  OCall xsi.Px, 12
  mov [xsi].dM, eax
  OCall xsi.Px, 68
  mov [xsi].dHdrH, eax
  OCall xsi.Px, 94
  mov [xsi].dCardH, eax
  OCall xsi.Px, 30
  mov [xsi].dLblH, eax

  OCall xsi.Px, 900
  mov dWndWidth, eax                                    ;Default creation width
  OCall xsi.Px, 600
  mov dWndHeight, eax                                   ;Default creation height
  mov dWndPosX, $32($invoke(CenterForm, dWndWidth, $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))

  invoke CreateWindowEx, WS_EX_LEFT or WS_EX_APPWINDOW, \
                         offset szClassName, offset szAppTitle, WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, xsi

  ;Connect the protocols with the application
  m2m [xsi].Shared.hWnd, [xsi].hWnd, xax
  lea xax, [xsi].Server
  mov [xsi].Shared.pEngine, xax
  lea xax, [xsi].Shared
  mov [xsi].Http.pShared, xax
  mov [xsi].Https.pShared, xax

  OCall xsi.CreateControls
  OCall xsi.UpdateState
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL          ;Show the window
  invoke UpdateWindow, [xsi].hWnd                       ;Update if necessary
  .if Settings.bAutoStart != FALSE
    OCall xsi.StartServer
  .endif
  invoke SetTimer, [xsi].hWnd, TimerID, 500, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.StartServer
; Purpose:   Starts the engine and listens at the enabled ports.
; Arguments: None.
; Return:    Nothing. dHttpState and dHttpsState show the result.

Method Application.StartServer, uses xbx xsi
  local cFolder[MAX_PATH]:CHR, cText[128]:CHR, CertEnd:SYSTEMTIME
  local dYear:DWORD, dMonth:DWORD, dDay:DWORD

  SetObject xsi
  .if [xsi].bRunning != FALSE
    ExitMethod
  .endif
  mov [xsi].dHttpState, PORT_OFF
  mov [xsi].dHttpsState, PORT_OFF

  ;Web folder
  invoke SettingsGetFolder, addr cFolder, offset Settings.cFolder
  .if eax != FALSE
    invoke HttpSetRoot, addr [xsi].Shared, addr cFolder
  .endif
  .if eax == FALSE
    OCall xsi.SetStatus, $OfsCStr("The web folder doesn't exist, see Server/Settings")
    OCall xsi.UpdateState
    ExitMethod
  .endif

  ;Login and certificate
  invoke LoginSet, addr [xsi].Shared.Login, Settings.bLogin, offset Settings.cLogin
  .if eax == FALSE
    OCall xsi.SetStatus, $OfsCStr("The login needs a password, see Server/Settings")
    OCall xsi.UpdateState
    ExitMethod
  .endif
  mov [xsi].Shared.pCertName, NULL
  .if Settings.cCertName != 0
    lea xax, Settings.cCertName
    mov [xsi].Shared.pCertName, xax
  .endif

  ;New counters
  invoke GetTickCount64
  mov DWORD ptr [xsi].Shared.qStartTick[0], eax
if TARGET_BITNESS eq 64
  shr rax, 32
  mov DWORD ptr [xsi].Shared.qStartTick[4], eax
else
  mov DWORD ptr [xsi].Shared.qStartTick[4], edx
endif
  mov [xsi].Shared.dConnHttp, 0
  mov [xsi].Shared.dConnHttps, 0
  mov [xsi].Shared.dRequests, 0
  mov [xsi].Shared.dRequestsOK, 0
  mov [xsi].Shared.dRequestsFailed, 0
  mov [xsi].Server.dBytesIn, 0
  mov [xsi].Server.dBytesOut, 0
  mov [xsi].Server.dRateIn, 0
  mov [xsi].Server.dRateOut, 0
  mov [xsi].Server.dRateBytesIn, 0
  mov [xsi].Server.dRateBytesOut, 0

  ;Engine. The supervisor closes idle connections and frees closed ones
  imul eax, Settings.dTimeout, 10000000                 ;Seconds -> 100 ns
  mov $ObjTmpl(NetComSupervisor).dInactivityTimeout, eax
  OCall [xsi].Server::NetComEngine.Init, xsi, offset $ObjTmpl(NetComSupervisor), 20, 50, HTTP_IOJOB_SIZE
  mov ebx, eax
  mov [xsi].bRunning, TRUE
  OCall [xsi].Http::HttpProtocol.Init, xsi
  or ebx, eax
  OCall [xsi].Https::HttpsProtocol.Init, xsi
  or ebx, eax
  .if ebx != 0
    OCall xsi.StopServer
    OCall xsi.SetStatus, $OfsCStr("The network engine could not be started")
    ExitMethod
  .endif

  ;Ports
  OCall xsi.SetStatus, $OfsCStr("Waiting for the first request")
  .if Settings.bHttp != FALSE
    lea xax, [xsi].Http
    OCall xsi.StartPort, xax, Settings.dHttpPort
    mov [xsi].dHttpState, eax
  .endif
  .if Settings.bHttps != FALSE
    OCall [xsi].Https::HttpsProtocol.HasCertificate
    .if eax == FALSE
      mov [xsi].dHttpsState, PORT_NOCERT
      .if [xsi].dHttpState != PORT_FAILED
        .if Settings.cCertName == 0
          OCall xsi.SetStatus, $OfsCStr("HTTPS needs a certificate, see Server/Create test certificate")
        .else
          invoke wsprintf, addr cText, $OfsCStr("There is no valid certificate for %s"), \
                           addr Settings.cCertName
          OCall xsi.SetStatus, addr cText
        .endif
      .endif
    .else
      lea xax, [xsi].Https
      OCall xsi.StartPort, xax, Settings.dHttpsPort
      mov [xsi].dHttpsState, eax
      .if eax == PORT_RUNNING && Settings.cCertName != 0 && [xsi].dHttpState != PORT_FAILED
        OCall [xsi].Https::HttpsProtocol.GetCertEnd, addr CertEnd
        .if eax != FALSE
          movzx eax, CertEnd.wYear
          mov dYear, eax
          movzx eax, CertEnd.wMonth
          mov dMonth, eax
          movzx eax, CertEnd.wDay
          mov dDay, eax
          invoke wsprintf, addr cText, $OfsCStr("The certificate is valid until %lu-%02lu-%02lu"), \
                           dYear, dMonth, dDay
          OCall xsi.SetStatus, addr cText
        .endif
      .endif
    .endif
  .endif

  .if [xsi].dHttpState != PORT_RUNNING && [xsi].dHttpsState != PORT_RUNNING
    OCall xsi.StopServer                                ;Keeps the states
  .else
    OCall xsi.UpdateState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.StartPort
; Purpose:   Starts listening at a port.
; Arguments: Arg1: -> HttpProtocol or HttpsProtocol.
;            Arg2: Port number.
; Return:    eax = PORT_RUNNING or PORT_FAILED.

Method Application.StartPort, uses xbx xsi, pProtocol:POINTER, dPort:DWORD
  local cText[128]:CHR

  SetObject xsi
  mov xbx, pProtocol
  mov eax, dPort
  xchg al, ah                                           ;Network byte order
  mov [xbx].$Obj(HttpProtocol).ListeningAddr.wPort, ax
  .if Settings.bLocalOnly != FALSE
    mov DWORD ptr [xbx].$Obj(HttpProtocol).ListeningAddr.Address, 0100007Fh   ;127.0.0.1
  .else
    mov DWORD ptr [xbx].$Obj(HttpProtocol).ListeningAddr.Address, 0           ;All interfaces
  .endif
  OCall [xsi].Server::NetComEngine.StartListening, HTTP_ACCEPTORS, xbx
  .if eax == 0
    mov eax, PORT_RUNNING
  .else
    mov ebx, eax
    .if ebx == WSAEADDRINUSE
      invoke wsprintf, addr cText, $OfsCStr("Port %lu is already in use, see Server/Settings"), dPort
    .elseif ebx == WSAEACCES
      invoke wsprintf, addr cText, $OfsCStr("Windows does not allow the use of port %lu"), dPort
    .else
      invoke wsprintf, addr cText, $OfsCStr("Port %lu can't be used, error %lu"), dPort, ebx
    .endif
    OCall xsi.SetStatus, addr cText
    mov eax, PORT_FAILED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.StopServer
; Purpose:   Closes all connections and stops the engine. It takes about half a second.
; Arguments: None.
; Return:    Nothing.

Method Application.StopServer, uses xsi
  SetObject xsi
  .if [xsi].bRunning != FALSE
    invoke SetCursor, $invoke(LoadCursor, NULL, IDC_WAIT)
    OCall [xsi].Server::NetComEngine.Done               ;First the engine: it uses the protocols
    OCall [xsi].Http::HttpProtocol.Done
    OCall [xsi].Https::HttpsProtocol.Done
    mov [xsi].bRunning, FALSE
    .if [xsi].dHttpState == PORT_RUNNING
      mov [xsi].dHttpState, PORT_OFF
    .endif
    .if [xsi].dHttpsState == PORT_RUNNING
      mov [xsi].dHttpsState, PORT_OFF
    .endif
    invoke SetCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
    OCall xsi.UpdateState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.UpdateState
; Purpose:   Shows the new server state: URLs, button, menu and window.
; Arguments: None.
; Return:    Nothing.

Method Application.UpdateState, uses xbx xdi xsi
  local cHost[128]:CHR, hMenu:HMENU, dFlag:DWORD

  SetObject xsi
  mov [xsi].cHttpUrl, 0
  mov [xsi].cHttpsUrl, 0
  .if [xsi].bRunning != FALSE
    .if Settings.bLocalOnly != FALSE
      invoke StrCopy, addr cHost, $OfsCStr("127.0.0.1")
    .else
      invoke StrCCopy, addr cHost, [xsi].Server.pLocalHostName, 100
    .endif
    .if [xsi].dHttpState == PORT_RUNNING
      invoke wsprintf, addr [xsi].cHttpUrl, $OfsCStr("http://%s:%lu/"), addr cHost, Settings.dHttpPort
    .endif
    .if [xsi].dHttpsState == PORT_RUNNING
      .if Settings.cCertName != 0                       ;Browsers accept only this name
        invoke StrCopy, addr cHost, offset Settings.cCertName
      .endif
      invoke wsprintf, addr [xsi].cHttpsUrl, $OfsCStr("https://%s:%lu/"), addr cHost, Settings.dHttpsPort
    .endif
  .endif

  mov hMenu, $invoke(GetMenu, [xsi].hWnd)
  .if [xsi].bRunning != FALSE
    invoke SetWindowText, [xsi].hStartStop, $OfsCStr("Stop")
    invoke ModifyMenu, hMenu, IDM_STARTSTOP, MF_BYCOMMAND or MF_STRING, IDM_STARTSTOP, $OfsCStr("&Stop")
  .else
    invoke SetWindowText, [xsi].hStartStop, $OfsCStr("Start")
    invoke ModifyMenu, hMenu, IDM_STARTSTOP, MF_BYCOMMAND or MF_STRING, IDM_STARTSTOP, $OfsCStr("&Start")
  .endif
  mov dFlag, MF_BYCOMMAND or MF_GRAYED
  .if [xsi].cHttpUrl != 0
    mov dFlag, MF_BYCOMMAND or MF_ENABLED
  .endif
  invoke EnableMenuItem, hMenu, IDM_OPENHTTP, dFlag
  mov ebx, dFlag
  mov dFlag, MF_BYCOMMAND or MF_GRAYED
  .if [xsi].cHttpsUrl != 0
    mov dFlag, MF_BYCOMMAND or MF_ENABLED
    mov ebx, dFlag
  .endif
  invoke EnableMenuItem, hMenu, IDM_OPENHTTPS, dFlag
  invoke EnableMenuItem, hMenu, IDM_COPYURL, ebx        ;Copies one of them

  OCall xsi.UpdateStatusbar
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.LogAdd
; Purpose:   Inserts a request into the activity log.
; Arguments: Arg1: -> HTTP_LOG.
; Return:    Nothing.

Method Application.LogAdd, uses xbx xdi xsi, pEntry:POINTER
  local lvi:LVITEM, cBuffer[64]:CHR, cTime[16]:CHR, cStatus[64]:CHR
  local dHour:DWORD, dMin:DWORD, dSec:DWORD, cLast[320]:CHR

  SetObject xsi
  mov xbx, pEntry

  ;Drop the oldest row if the log is full
  invoke SendMessage, [xsi].hLog, LVM_GETITEMCOUNT, 0, 0
  .if eax >= LOG_MAX_ROWS
    dec eax
    invoke SendMessage, [xsi].hLog, LVM_DELETEITEM, xax, 0
  .endif

  ;The item data contains the status for the custom draw, 0 = no complete response
  movzx eax, [xbx].HTTP_LOG.Time.wHour
  mov dHour, eax
  movzx eax, [xbx].HTTP_LOG.Time.wMinute
  mov dMin, eax
  movzx eax, [xbx].HTTP_LOG.Time.wSecond
  mov dSec, eax
  invoke wsprintf, addr cTime, $OfsCStr("%02lu:%02lu:%02lu"), dHour, dMin, dSec

  mov lvi.mask_, LVIF_TEXT or LVIF_PARAM
  mov lvi.iItem, 0                                      ;Newest on top
  mov lvi.iSubItem, LOG_COL_TIME
  lea xax, cTime
  mov lvi.pszText, xax
  mov eax, [xbx].HTTP_LOG.dStatus
  .if [xbx].HTTP_LOG.bAborted != FALSE
    xor eax, eax
  .endif
  mov lvi.lParam, xax
  invoke SendMessage, [xsi].hLog, LVM_INSERTITEM, 0, addr lvi
  mov edi, eax

  mov lvi.iSubItem, LOG_COL_CLIENT
  lea xax, [xbx].HTTP_LOG.cClient
  mov lvi.pszText, xax
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  mov eax, [xbx].HTTP_LOG.dProto
  .if eax == HTTP_PROTO_HTTP
    c2m lvi.pszText, $OfsCStr("HTTP"), xax
  .elseif eax == HTTP_PROTO_TLS12
    c2m lvi.pszText, $OfsCStr("TLS 1.2"), xax
  .elseif eax == HTTP_PROTO_TLS13
    c2m lvi.pszText, $OfsCStr("TLS 1.3"), xax
  .else
    c2m lvi.pszText, $OfsCStr("TLS"), xax
  .endif
  mov lvi.iSubItem, LOG_COL_PROTO
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  mov lvi.iSubItem, LOG_COL_REQUEST
  lea xax, [xbx].HTTP_LOG.cRequest
  mov lvi.pszText, xax
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  invoke GetStatusText, addr cStatus, xbx
  mov lvi.iSubItem, LOG_COL_STATUS
  lea xax, cStatus
  mov lvi.pszText, xax
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  invoke FormatBytes, addr cBuffer, DWORD ptr [xbx].HTTP_LOG.qSize[0], DWORD ptr [xbx].HTTP_LOG.qSize[4]
  mov lvi.iSubItem, LOG_COL_SIZE
  lea xax, cBuffer
  mov lvi.pszText, xax
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  invoke wsprintf, addr cBuffer, $OfsCStr("%lu ms"), [xbx].HTTP_LOG.dDuration
  mov lvi.iSubItem, LOG_COL_DURATION
  invoke SendMessage, [xsi].hLog, LVM_SETITEMTEXT, edi, addr lvi

  ;Statusbar: last request
  invoke wsprintf, addr cLast, $OfsCStr("Last: %s   %s   at %s"), \
                   addr [xbx].HTTP_LOG.cRequest, addr cStatus, addr cTime
  OCall xsi.SetStatus, addr cLast
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.LogDrain
; Purpose:   Takes all queued HTTP_LOGs, optionally shows them (oldest first) and frees them.
; Arguments: Arg1: TRUE = add the entries to the activity log, FALSE = only free them.
; Return:    Nothing.

Method Application.LogDrain, uses xbx xdi xsi, dShow:DWORD
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Shared.LogCS
  mov xbx, [xsi].Shared.pLogHead                        ;Take the whole list
  mov [xsi].Shared.pLogHead, NULL
  mov [xsi].Shared.dLogCount, 0
  invoke LeaveCriticalSection, addr [xsi].Shared.LogCS

  ;Reverse it: the list is newest first, the log wants them oldest first
  xor edi, edi
  .while xbx != NULL
    mov xax, [xbx].HTTP_LOG.pNext
    mov [xbx].HTTP_LOG.pNext, xdi
    mov xdi, xbx
    mov xbx, xax
  .endw

  .if xdi != NULL && dShow != FALSE
    invoke SendMessage, [xsi].hLog, WM_SETREDRAW, FALSE, 0
  .else
    mov dShow, FALSE
  .endif
  .while xdi != NULL
    mov xbx, [xdi].HTTP_LOG.pNext
    .if dShow != FALSE
      OCall xsi.LogAdd, xdi
    .endif
    MemFree xdi
    mov xdi, xbx
  .endw
  .if dShow != FALSE
    invoke SendMessage, [xsi].hLog, WM_SETREDRAW, TRUE, 0
    invoke InvalidateRect, [xsi].hLog, NULL, FALSE
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE      ;Refresh the cards
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.MakeFont
; Purpose:   Creates a DPI scaled Segoe UI font.
; Arguments: Arg1: Character height [px @ 96 DPI].
;            Arg2: Weight (FW_xxx).
; Return:    xax = Font HANDLE.

Method Application.MakeFont, uses xsi, dHeight:DWORD, dWeight:DWORD
  SetObject xsi
  OCall xsi.Px, dHeight
  neg eax
  invoke CreateFont, eax, 0, 0, 0, dWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                     DEFAULT_PITCH or FF_DONTCARE, $OfsCStr("Segoe UI")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnAppLog
; Purpose:   Event procedure for WM_APP_LOG, posted by HttpLogPush.
; Arguments: Arg1: Not used.
;            Arg2: Not used (wake-up only, the entries are queued in Shared).
; Return:    eax = Zero.

Method Application.OnAppLog, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.LogDrain, TRUE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnCommand
; Purpose:   Event procedure for WM_COMMAND message.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  local DlgAbout:$Obj(DialogAbout), cFolder[MAX_PATH]:CHR, dCheck:DWORD

  SetObject xsi
  mov xax, wParam
  .if ax == IDM_STARTSTOP                               ;Menu and button
    .if [xsi].bRunning != FALSE
      OCall xsi.StopServer
      OCall xsi.SetStatus, $OfsCStr("Server stopped")
    .else
      OCall xsi.StartServer
    .endif
    xor eax, eax

  .elseif ax == IDM_SETTINGS
    OCall xsi.EditSettings
    xor eax, eax

  .elseif ax == IDM_CERTIFICATE
    OCall xsi.CreateCertificate
    xor eax, eax

  .elseif ax == IDM_COPYURL
    OCall xsi.CopyUrl
    OCall xsi.SetStatus, $OfsCStr("Server URL copied to the clipboard")
    xor eax, eax

  .elseif ax == IDM_OPENHTTP
    OCall xsi.OpenUrl, addr [xsi].cHttpUrl
    xor eax, eax

  .elseif ax == IDM_OPENHTTPS
    OCall xsi.OpenUrl, addr [xsi].cHttpsUrl
    xor eax, eax

  .elseif ax == IDM_OPENFOLDER
    invoke SettingsGetFolder, addr cFolder, offset Settings.cFolder
    .if eax != FALSE
      OCall xsi.OpenUrl, addr cFolder
    .endif
    xor eax, eax

  .elseif ax == IDM_CLEARLOG
    invoke SendMessage, [xsi].hLog, LVM_DELETEALLITEMS, 0, 0
    xor eax, eax

  .elseif ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL
    xor eax, eax

  .elseif ax == IDM_TOPMOST
    xor [xsi].dTopmost, TRUE
    .if [xsi].dTopmost != FALSE
      invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE
      mov dCheck, MF_BYCOMMAND or MF_CHECKED
    .else
      invoke SetWindowPos, [xsi].hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE
      mov dCheck, MF_BYCOMMAND or MF_UNCHECKED
    .endif
    invoke GetMenu, [xsi].hWnd
    invoke CheckMenuItem, xax, IDM_TOPMOST, dCheck
    xor eax, eax

  .elseif ax == IDM_ABOUT
    New DlgAbout::DialogAbout
    OCall DlgAbout::DialogAbout.Init, xsi, [xsi].hWnd
    OCall DlgAbout::DialogAbout.Show
    OCall DlgAbout::DialogAbout.Done
    xor eax, eax

  .elseif ax == IDM_HELP
    OCall xsi.ShowHelp
    xor eax, eax

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnDestroy
; Purpose:   Event procedure for WM_DESTROY message.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnDestroy,, wParam:WPARAM, lParam:LPARAM
  SetObject xax
  invoke KillTimer, [xax].hWnd, TimerID
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnEraseBkgnd
; Purpose:   Event procedure for WM_ERASEBKGND message. Everything is painted in OnPaint.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Non zero.

Method Application.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnGetMinMaxInfo
; Purpose:   Event procedure for WM_GETMINMAXINFO message. Limits the minimal window size.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnGetMinMaxInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnGetMinMaxInfo, wParam, lParam
  mov xbx, lParam
  OCall xsi.Px, 820
  mov [xbx].MINMAXINFO.ptMinTrackSize.x, eax
  OCall xsi.Px, 460
  mov [xbx].MINMAXINFO.ptMinTrackSize.y, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnNotify
; Purpose:   Event procedure for WM_NOTIFY message. Colors the status column of the log.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Custom draw result or zero.

Method Application.OnNotify, uses xbx, wParam:WPARAM, lParam:LPARAM
  mov xbx, lParam
  xor eax, eax
  .if [xbx].NMHDR.idFrom == IDC_LOG && [xbx].NMHDR.code == NM_CUSTOMDRAW
    mov ecx, [xbx].NMLVCUSTOMDRAW.nmcd.dwDrawStage
    .if ecx == CDDS_PREPAINT
      mov eax, CDRF_NOTIFYITEMDRAW
    .elseif ecx == CDDS_ITEMPREPAINT
      mov eax, CDRF_NOTIFYSUBITEMDRAW
    .elseif ecx == (CDDS_ITEMPREPAINT or CDDS_SUBITEM)
      mov ecx, CLR_TEXT
      .if [xbx].NMLVCUSTOMDRAW.iSubItem == LOG_COL_STATUS
        mov xdx, [xbx].NMLVCUSTOMDRAW.nmcd.lItemlParam
        .if edx == 0                                    ;No (complete) response
          mov ecx, CLR_NOK
        .elseif edx < 300
          mov ecx, CLR_OK
        .elseif edx < 400
          mov ecx, CLR_TEXT_DIM
        .elseif edx < 500
          mov ecx, CLR_WARN
        .else
          mov ecx, CLR_NOK
        .endif
      .endif
      mov [xbx].NMLVCUSTOMDRAW.clrText, ecx
      mov eax, CDRF_NEWFONT
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnPaint
; Purpose:   Event procedure for WM_PAINT message. Double buffered.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnPaint, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, hDC:HDC, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HBITMAP, rc:RECT

  SetObject xsi
  mov hDC, $invoke(BeginPaint, [xsi].hWnd, addr PS)
  invoke GetClientRect, [xsi].hWnd, addr rc
  .if rc.right > 0 && rc.bottom > 0
    mov hMemDC, $invoke(CreateCompatibleDC, hDC)
    mov hBmp, $invoke(CreateCompatibleBitmap, hDC, rc.right, rc.bottom)
    .if hMemDC != 0 && hBmp != 0
      mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)
      invoke SetBkMode, hMemDC, TRANSPARENT
      OCall xsi.PaintDashboard, hMemDC, addr rc
      invoke BitBlt, hDC, 0, 0, rc.right, rc.bottom, hMemDC, 0, 0, SRCCOPY
      invoke SelectObject, hMemDC, hOldBmp              ;Deselect before deleting
    .endif
    .if hBmp != 0
      invoke DeleteObject, hBmp
    .endif
    .if hMemDC != 0
      invoke DeleteDC, hMemDC
    .endif
  .endif
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnSize
; Purpose:   Event procedure for WM_SIZE message. Moves the child controls.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local L:APP_LAYOUT, Parts[3]:DWORD, dCliW:DWORD, dCol:DWORD, dLW:DWORD, dLH:DWORD, dSum:DWORD, dTop:DWORD

  SetObject xsi
  ACall xsi.OnSize, wParam, lParam
  .if wParam != SIZE_MINIMIZED && [xsi].hStatus != 0 && [xsi].hLog != 0
    invoke SendMessage, [xsi].hStatus, WM_SIZE, 0, 0

    movzx eax, WORD ptr lParam                          ;New client width
    mov dCliW, eax
    OCall xsi.Px, 330
    mov ecx, dCliW
    sub ecx, eax
    mov Parts[0*sizeof(DWORD)], ecx
    OCall xsi.Px, 150
    mov ecx, dCliW
    sub ecx, eax
    mov Parts[1*sizeof(DWORD)], ecx
    mov Parts[2*sizeof(DWORD)], -1
    invoke SendMessage, [xsi].hStatus, SB_SETPARTS, 3, addr Parts

    OCall xsi.GetLayout, addr L
    mov eax, L.rcList.right
    sub eax, L.rcList.left
    mov dLW, eax
    mov eax, L.rcList.bottom
    sub eax, L.rcList.top
    mov dLH, eax
    invoke MoveWindow, [xsi].hLog, L.rcList.left, L.rcList.top, dLW, dLH, TRUE

    ;Start/Stop button: right end of the header
    OCall xsi.Px, 92
    mov dLW, eax
    OCall xsi.Px, 28
    mov dLH, eax
    mov ecx, [xsi].dHdrH
    sub ecx, eax
    shr ecx, 1
    mov dTop, ecx
    mov eax, L.rcHeader.right
    sub eax, [xsi].dM
    sub eax, dLW
    mov dCol, eax
    invoke MoveWindow, [xsi].hStartStop, dCol, dTop, dLW, dLH, TRUE

    ;The request column takes the remaining width
    mov dSum, 0
    xor ebx, ebx
    .while ebx < LOG_COL_COUNT
      .if ebx != LOG_COL_REQUEST
        invoke SendMessage, [xsi].hLog, LVM_GETCOLUMNWIDTH, ebx, 0
        add dSum, eax
      .endif
      inc ebx
    .endw
    mov ebx, dSum
    invoke GetSystemMetrics, SM_CXVSCROLL
    add ebx, eax
    add ebx, 4                                          ;Borders
    mov eax, L.rcList.right
    sub eax, L.rcList.left
    sub eax, ebx
    mov dCol, eax
    OCall xsi.Px, 160
    .if SDWORD ptr dCol < SDWORD ptr eax
      mov dCol, eax
    .endif
    invoke SendMessage, [xsi].hLog, LVM_SETCOLUMNWIDTH, LOG_COL_REQUEST, dCol

    OCall xsi.UpdateStatusbar
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OnTimer
; Purpose:   Event procedure for WM_TIMER message. Refreshes the dashboard.
; Arguments: Arg1: First message parameter.
;            Arg2: Second message parameter.
; Return:    eax = Zero if handled.

Method Application.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == TimerID
    OCall xsi.UpdateStatusbar
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.OpenUrl
; Purpose:   Opens a web page or a folder with the default application.
; Arguments: Arg1: -> URL or path.
; Return:    Nothing.

Method Application.OpenUrl,, pUrl:PSTRING
  SetObject xcx
  invoke ShellExecute, [xcx].hWnd, $OfsCStr("open"), pUrl, NULL, NULL, SW_SHOWNORMAL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.PaintCard
; Purpose:   Paints a stat card.
; Arguments: Arg1: Device context.
;            Arg2: -> RECT.
;            Arg3: -> Caption.
;            Arg4: -> Value.
;            Arg5: -> Sub text.
; Return:    Nothing.

Method Application.PaintCard, uses xbx xdi xsi, hDC:HDC, pRect:PRECT, pCaption:PSTRING, \
                                                pValue:PSTRING, pSub:PSTRING
  local rc:RECT, hBrush:HBRUSH, hPen:HPEN, hOldBrush:HBRUSH, hOldPen:HPEN, dPad:DWORD, dRound:DWORD

  SetObject xsi
  mov xbx, pRect
  mov hBrush, $invoke(CreateSolidBrush, CLR_CARD)
  mov hPen, $invoke(CreatePen, PS_SOLID, 1, CLR_CARD_BORDER)
  mov hOldBrush, $invoke(SelectObject, hDC, hBrush)
  mov hOldPen, $invoke(SelectObject, hDC, hPen)
  OCall xsi.Px, 10
  mov dRound, eax
  invoke RoundRect, hDC, [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, [xbx].RECT.bottom, \
                    dRound, dRound
  invoke SelectObject, hDC, hOldBrush
  invoke SelectObject, hDC, hOldPen
  invoke DeleteObject, hBrush
  invoke DeleteObject, hPen

  OCall xsi.Px, 14
  mov dPad, eax
  mov eax, [xbx].RECT.left
  add eax, dPad
  mov rc.left, eax
  mov eax, [xbx].RECT.right
  sub eax, dPad
  mov rc.right, eax

  OCall xsi.Px, 10
  add eax, [xbx].RECT.top
  mov rc.top, eax
  OCall xsi.Px, 18
  add eax, rc.top
  mov rc.bottom, eax
  OCall xsi.DrawLabel, hDC, pCaption, addr rc, CLR_TEXT_DIM, [xsi].hFontCaption, DT_LABEL or DT_LEFT

  m2m rc.top, rc.bottom, eax
  OCall xsi.Px, 36
  add eax, rc.top
  mov rc.bottom, eax
  OCall xsi.DrawLabel, hDC, pValue, addr rc, CLR_TEXT, [xsi].hFontValue, DT_LABEL or DT_LEFT

  m2m rc.top, rc.bottom, eax
  OCall xsi.Px, 8
  mov ecx, [xbx].RECT.bottom
  sub ecx, eax
  mov rc.bottom, ecx
  OCall xsi.DrawLabel, hDC, pSub, addr rc, CLR_TEXT_DIM, [xsi].hFontSub, DT_LABEL or DT_LEFT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.PaintDashboard
; Purpose:   Paints header, cards and section label into a (memory) device context.
; Arguments: Arg1: Device context.
;            Arg2: -> Client RECT.
; Return:    Nothing.

Method Application.PaintDashboard, uses xbx xdi xsi, hDC:HDC, pRect:PRECT
  local L:APP_LAYOUT, rc:RECT, cBuf1[320]:CHR, cBuf2[96]:CHR
  local dDays:DWORD, dHours:DWORD, dMins:DWORD, dSecs:DWORD
  local dPillColor:DWORD, pPillText:PSTRING, dPillW:DWORD, dPillH:DWORD
  local dEl:DWORD, dEt:DWORD, dEr:DWORD, dEb:DWORD
  local hBrush:HBRUSH, hOldBrush:HBRUSH, hOldPen:HPEN, dCy:DWORD, dPx:DWORD
  local hSsDC:HDC, hSsBmp:HBITMAP, hSsOld:HBITMAP, dSsW:DWORD, dSsH:DWORD, rcSs:RECT

  SetObject xsi
  invoke FillSolid, hDC, pRect, CLR_BACKGROUND
  OCall xsi.GetLayout, addr L

  ; --- Header ---------------------------------------------------------------
  invoke FillSolid, hDC, addr L.rcHeader, CLR_HEADER
  m2m rc.left, L.rcHeader.left, eax
  m2m rc.right, L.rcHeader.right, eax
  m2m rc.bottom, L.rcHeader.bottom, eax
  mov ecx, rc.bottom
  dec ecx
  mov rc.top, ecx
  invoke FillSolid, hDC, addr rc, CLR_ACCENT        ;1 px separator line

  ;Title
  OCall xsi.Px, 4
  add eax, [xsi].dM
  mov rc.left, eax
  OCall xsi.Px, 8
  mov rc.top, eax
  OCall xsi.Px, 38
  mov rc.bottom, eax
  OCall xsi.Px, 290
  mov ecx, L.rcHeader.right
  sub ecx, eax
  mov rc.right, ecx
  OCall xsi.DrawLabel, hDC, $OfsCStr("NetCom HTTP Server"), addr rc, CLR_TITLE, [xsi].hFontTitle, \
                       DT_LABEL or DT_LEFT

  ;Subtitle: URLs and uptime
  .if [xsi].bRunning != FALSE
    invoke HttpUptime, addr [xsi].Shared
    xor edx, edx
    mov ecx, 86400
    div ecx
    mov dDays, eax
    mov eax, edx
    xor edx, edx
    mov ecx, 3600
    div ecx
    mov dHours, eax
    mov eax, edx
    xor edx, edx
    mov ecx, 60
    div ecx
    mov dMins, eax
    mov dSecs, edx
    lea xbx, cBuf1
    invoke StrECopy, xbx, addr [xsi].cHttpUrl
    .if [xsi].cHttpUrl != 0 && [xsi].cHttpsUrl != 0
      invoke StrECopy, xax, $OfsCStr("     ")
    .endif
    mov xbx, xax
    invoke StrECopy, xbx, addr [xsi].cHttpsUrl
    mov xbx, xax
    .if dDays != 0
      invoke wsprintf, xbx, $OfsCStr("     Up %lu d %02lu:%02lu:%02lu"), dDays, dHours, dMins, dSecs
    .else
      invoke wsprintf, xbx, $OfsCStr("     Up %02lu:%02lu:%02lu"), dHours, dMins, dSecs
    .endif
  .else
    invoke StrCopy, addr cBuf1, $OfsCStr("The server is stopped")
  .endif
  m2m rc.top, rc.bottom, eax
  OCall xsi.Px, 8
  mov ecx, L.rcHeader.bottom
  sub ecx, eax
  mov rc.bottom, ecx
  OCall xsi.DrawLabel, hDC, addr cBuf1, addr rc, CLR_SUBTITLE, [xsi].hFontSub, DT_LABEL or DT_LEFT

  ;Status pill
  mov dPillColor, CLR_PILL_NOK
  c2m pPillText, $OfsCStr("Stopped"), xax
  .if [xsi].bRunning != FALSE
    mov dPillColor, CLR_PILL_OK
    c2m pPillText, $OfsCStr("Running"), xax
    .if [xsi].dHttpsState == PORT_NOCERT || [xsi].dHttpsState == PORT_FAILED
      mov dPillColor, CLR_PILL_BUSY
      c2m pPillText, $OfsCStr("Only HTTP is running"), xax
    .elseif [xsi].dHttpState == PORT_FAILED
      mov dPillColor, CLR_PILL_BUSY
      c2m pPillText, $OfsCStr("Only HTTPS is running"), xax
    .endif
  .endif
  invoke SelectObject, hDC, [xsi].hFontCaption
  mov rc.left, 0
  mov rc.top, 0
  mov rc.right, 0
  mov rc.bottom, 0
  invoke DrawText, hDC, pPillText, -1, addr rc, DT_SINGLELINE or DT_NOPREFIX or DT_CALCRECT
  OCall xsi.Px, 36
  add eax, rc.right
  mov dPillW, eax
  OCall xsi.Px, 26
  mov dPillH, eax

  OCall xsi.Px, 92 + 12                                 ;Start/Stop button
  mov ecx, eax
  mov eax, L.rcHeader.right
  sub eax, [xsi].dM
  sub eax, ecx
  mov rc.right, eax
  sub eax, dPillW
  mov rc.left, eax
  mov ecx, L.rcHeader.bottom
  shr ecx, 1
  mov dCy, ecx
  mov eax, dPillH
  shr eax, 1
  sub ecx, eax
  mov rc.top, ecx
  add ecx, dPillH
  mov rc.bottom, ecx

  ;Antialiased pill: drawn 4x supersampled into a separate bitmap on the header color, then
  ;scaled down with HALFTONE (area averaging). Plain GDI, no GDI+ needed.
  mov eax, rc.right
  sub eax, rc.left
  shl eax, 2
  mov dSsW, eax                                         ;Supersampled width
  mov eax, dPillH
  shl eax, 2
  mov dSsH, eax                                         ;Supersampled height
  mov hSsDC, $invoke(CreateCompatibleDC, hDC)
  mov hSsBmp, $invoke(CreateCompatibleBitmap, hDC, dSsW, dSsH)
  .if hSsDC != 0 && hSsBmp != 0
    mov hSsOld, $invoke(SelectObject, hSsDC, hSsBmp)
    mov rcSs.left, 0
    mov rcSs.top, 0
    m2m rcSs.right, dSsW, eax
    m2m rcSs.bottom, dSsH, eax
    invoke FillSolid, hSsDC, addr rcSs, CLR_HEADER

    mov hBrush, $invoke(CreateSolidBrush, dPillColor)
    mov hOldBrush, $invoke(SelectObject, hSsDC, hBrush)
    mov hOldPen, $invoke(SelectObject, hSsDC, $invoke(GetStockObject, NULL_PEN))
    mov eax, dSsW
    inc eax
    mov ecx, dSsH
    inc ecx
    mov dEr, eax
    mov dEb, ecx
    invoke RoundRect, hSsDC, 0, 0, dEr, dEb, dSsH, dSsH
    invoke SelectObject, hSsDC, $invoke(GetStockObject, WHITE_BRUSH)
    invoke DeleteObject, hBrush

    ;White status dot, center at (Px(12), H/2), radius Px(4) - all times 4
    OCall xsi.Px, 4
    shl eax, 2
    mov dPx, eax
    OCall xsi.Px, 12
    shl eax, 2
    mov ebx, eax                                        ;Dot center x
    mov ecx, dSsH
    shr ecx, 1                                          ;Dot center y
    mov eax, ebx
    sub eax, dPx
    mov dEl, eax
    mov eax, ecx
    sub eax, dPx
    mov dEt, eax
    mov eax, ebx
    add eax, dPx
    mov dEr, eax
    mov eax, ecx
    add eax, dPx
    mov dEb, eax
    invoke Ellipse, hSsDC, dEl, dEt, dEr, dEb
    invoke SelectObject, hSsDC, hOldBrush
    invoke SelectObject, hSsDC, hOldPen

    mov eax, rc.right
    sub eax, rc.left
    mov dEr, eax                                        ;Destination width
    invoke SetStretchBltMode, hDC, HALFTONE
    invoke SetBrushOrgEx, hDC, 0, 0, NULL
    invoke StretchBlt, hDC, rc.left, rc.top, dEr, dPillH, hSsDC, 0, 0, dSsW, dSsH, SRCCOPY
    invoke SelectObject, hSsDC, hSsOld
  .endif
  .if hSsBmp != 0
    invoke DeleteObject, hSsBmp
  .endif
  .if hSsDC != 0
    invoke DeleteDC, hSsDC
  .endif

  OCall xsi.Px, 24
  add rc.left, eax
  OCall xsi.Px, 10
  sub rc.right, eax
  OCall xsi.DrawLabel, hDC, pPillText, addr rc, CLR_PILL_TEXT, [xsi].hFontCaption, DT_LABEL or DT_LEFT

  ; --- Cards ----------------------------------------------------------------
  invoke wsprintf, addr cBuf1, $OfsCStr("%lu"), [xsi].Shared.dRequests
  invoke wsprintf, addr cBuf2, $OfsCStr("%lu OK   |   %lu failed"), \
                   [xsi].Shared.dRequestsOK, [xsi].Shared.dRequestsFailed
  lea xbx, L.rcCards
  OCall xsi.PaintCard, hDC, xbx, $OfsCStr("REQUESTS"), addr cBuf1, addr cBuf2

  mov eax, [xsi].Shared.dConnHttp
  add eax, [xsi].Shared.dConnHttps
  mov dPx, eax
  invoke wsprintf, addr cBuf1, $OfsCStr("%lu"), dPx
  invoke wsprintf, addr cBuf2, $OfsCStr("%lu HTTP   |   %lu HTTPS"), \
                   [xsi].Shared.dConnHttp, [xsi].Shared.dConnHttps
  add xbx, sizeof(RECT)
  OCall xsi.PaintCard, hDC, xbx, $OfsCStr("OPEN CONNECTIONS"), addr cBuf1, addr cBuf2

  invoke FormatBytes, addr cBuf1, [xsi].Server.dBytesIn, 0
  invoke wsprintf, addr cBuf2, $OfsCStr("%lu kbit/s"), [xsi].Server.dRateIn
  add xbx, sizeof(RECT)
  OCall xsi.PaintCard, hDC, xbx, $OfsCStr("RECEIVED"), addr cBuf1, addr cBuf2

  invoke FormatBytes, addr cBuf1, [xsi].Server.dBytesOut, 0
  invoke wsprintf, addr cBuf2, $OfsCStr("%lu kbit/s"), [xsi].Server.dRateOut
  add xbx, sizeof(RECT)
  OCall xsi.PaintCard, hDC, xbx, $OfsCStr("SENT"), addr cBuf1, addr cBuf2

  ; --- Section label --------------------------------------------------------
  OCall xsi.DrawLabel, hDC, $OfsCStr("ACTIVITY LOG"), addr L.rcLabel, CLR_TEXT, \
                       [xsi].hFontCaption, DT_LABEL or DT_LEFT
  invoke wsprintf, addr cBuf2, $OfsCStr("Newest first, last %lu requests"), LOG_MAX_ROWS
  OCall xsi.DrawLabel, hDC, addr cBuf2, addr L.rcLabel, CLR_TEXT_DIM, \
                       [xsi].hFontSub, DT_LABEL or DT_RIGHT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.Px
; Purpose:   Scales a 96 DPI pixel value to the current DPI.
; Arguments: Arg1: Value [px @ 96 DPI].
; Return:    eax = Scaled value.

Method Application.Px, uses xsi, dValue:DWORD
  SetObject xsi
  invoke MulDiv, dValue, [xsi].dDpi, 96
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.SetStatus
; Purpose:   Shows a text in the first part of the statusbar.
; Arguments: Arg1: -> Text. The statusbar copies it.
; Return:    Nothing.

Method Application.SetStatus,, pText:PSTRING
  SetObject xcx
  invoke SendMessage, [xcx].hStatus, SB_SETTEXT, 0, pText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.ShowHelp
; Purpose:   Displays help information.
; Arguments: None.
; Return:    Nothing

Method Application.ShowHelp,,
  SetObject xcx
  invoke MessageBox, [xcx].hWnd, offset szHelpText, offset szAppTitle, MB_OK or MB_ICONINFORMATION
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.Startup
; Purpose:   Registers the object class with the OS.
; Arguments: None.
; Return:    Nothing.

Method Application.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  and WC.cbClsExtra, 0
  and WC.cbWndExtra, 0
  m2m WC.hInstance, hInstance, xax
  mov WC.hbrBackground, 0                               ;Everything is painted in OnPaint
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szClassName, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, NULL, IDC_ARROW)
  and WC.hIconSm, 0

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:    Application.UpdateStatusbar
; Purpose:   Refreshes the Statusbar parts.
; Arguments: None.
; Return:    Nothing.

Method Application.UpdateStatusbar, uses xsi
  local cBuffer[128]:CHR

  SetObject xsi
  .if [xsi].bRunning != FALSE
    invoke wsprintf, addr cBuffer, $OfsCStr("Workers %lu   IO jobs %lu"), \
                     [xsi].Server.dWorkerCount, [xsi].Server.IOJobPool.dCount
  .else
    mov cBuffer, 0
  .endif
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 1, addr cBuffer
  invoke wsprintf, addr cBuffer, $OfsCStr("Version %s  build %lu"), offset szVersionStr, BUILD_NUMBER
  invoke SendMessage, [xsi].hStatus, SB_SETTEXT, 2, addr cBuffer
MethodEnd

endif
