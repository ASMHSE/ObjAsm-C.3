; ==================================================================================================
; Title:      ADE_EditorCaption.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Caption of an Editor: a NeoWindow caption with a toolbar at its left end.
; Notes:      - EditorCaption is a child window at the top of the client area of the Editor. The frame
;               of the Editor (NC theme) keeps only a thin border, see Editor.CapFrameTheme.
;             - A maximized Editor has no caption. Its buttons are at the right end of the document
;               tabs, see AdeMdiButtons (ADE_NeoControls.inc).
;             - The toolbar is shown in the active Editor only. The state of the buttons is copied from
;               the editor context menu (BarState).
;             - Buttons without space are hidden from the right side. Then the last button opens the
;               complete context menu.
;             - Minimized Editors and Editors with the frame of Windows (high contrast) keep their
;               normal caption.
;             - A minimized Editor has no space for its title: a tooltip shows it (EcTipShow).
; ==================================================================================================


EC_TIP_CHARS        equ   1040                          ;Title of an Editor

.data
align ALIGN_DATA
hEcTip              HWND      0                         ;Tooltip of the minimized Editors
hEcTipEditor        HWND      0                         ;Editor whose title it contains

.data?
cEcTipText          CHR       EC_TIP_CHARS dup(?)

.const
CStr szEditorCaptionClass,  "OAC_EditorCaption"

IDC_EDITORCAP       equ   240                           ;Toolbar in the caption
IDM_EC_MORE         equ   0FE01h                        ;Button that opens the context menu

align ALIGN_DATA
EcButtons           label TBBUTTON
  TBBUTTON {IDB_EDIT_CUT,         IDM_EDIT_CUT,         TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {IDB_EDIT_COPY,        IDM_EDIT_COPY,        TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {IDB_EDIT_PASTE,       IDM_EDIT_PASTE,       TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {IDB_EDIT_DELETE,      IDM_EDIT_DELETE,      TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {0,                    -11,                  TBSTATE_ENABLED, BTNS_SEP}
  TBBUTTON {IDB_EDIT_FIND,        IDM_EDIT_FIND,        TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {IDB_EDIT_BOOKMARKS,   IDM_EDIT_BOOKMARKS,   TBSTATE_ENABLED, BTNS_BUTTON}
  TBBUTTON {I_IMAGENONE,          IDM_EC_MORE,          TBSTATE_ENABLED or TBSTATE_HIDDEN, \
                                                        BTNS_WHOLEDROPDOWN or BTNS_SHOWTEXT}
EC_COUNT            equ   7                             ;Without IDM_EC_MORE

;Strings of the buttons (offsets from dLangID), zero = separator
EcStrings           WORD  24, 25, 26, 27, 0, 29, 159

.code
; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof(WNDCLASSEX)
  m2z WC.style
  m2m WC.lpfnWndProc, $MethodAddr(NeoWindow.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xdx
  m2z WC.hbrBackground
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szEditorCaptionClass, xdx
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP_CHILD"))
  mov WC.hIconSm, $invoke(LoadImage, hInstance, $OfsCStr("ICON_APP_CHILD"), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR)
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.Create
; Purpose:    Create the window. Editor.CapPlace moves it to its place.
; Arguments:  Arg1: -> Editor.
; Return:     Nothing.

Method EditorCaption.Create, uses xsi, pNewEditor:POINTER
  SetObject xsi
  OCall xsi.Init, pNewEditor, 0
  mov xax, pNewEditor
  m2m [xsi].hEditor, [xax].$Obj(Editor).hWnd, xcx
  BitSet [xsi].dWndState, NWS_FRAME                     ;OnNcCreate doesn't do it for a child window
  invoke CreateWindowEx, 0, offset szEditorCaptionClass, NULL, \
                         WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS or \
                         WS_SYSMENU or WS_MINIMIZEBOX or WS_MAXIMIZEBOX, \
                         0, 0, 0, 0, [xsi].hEditor, 0, hInstance, xsi
  OCall xsi.SetCaptionBar, 0                            ;Computes dCaptionHeight
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarCreate
; Purpose:    Create the toolbar when it is needed for the first time.
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.BarCreate, uses xsi
  SetObject xsi
  .if [xsi].hBar == 0
    invoke CreateWindowEx, 0, offset szNeoToolbarClass, NULL, \
                           WS_CHILD or TBSTYLE_TOOLTIPS or TBSTYLE_FLAT or TBSTYLE_LIST or \
                           CCS_NORESIZE or CCS_NOPARENTALIGN or CCS_NODIVIDER, \
                           0, 0, 0, 0, [xsi].hWnd, IDC_EDITORCAP, hInstance, NULL
    mov [xsi].hBar, xax
    invoke GetWindowLongPtr, [xsi].hBar, GWLP_USERDATA
    .if xax != 0
      mov [xax].$Obj(NeoToolbar).dMinSize, 20           ;Lower than AdeToolbar:
      mov [xax].$Obj(NeoToolbar).Padding.x, 4
      mov [xax].$Obj(NeoToolbar).Padding.y, 2           ;  the caption keeps its height
    .endif
    invoke SendMessage, [xsi].hBar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS or TBSTYLE_EX_DRAWDDARROWS
    invoke SendMessage, [xsi].hBar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0
    invoke SendMessage, [xsi].hBar, TB_SETIMAGELIST, 0, $ObjTmpl(Application).IconImageList.hImageList
    invoke SendMessage, [xsi].hBar, TB_ADDBUTTONS, EC_COUNT + 1, offset EcButtons
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarImages
; Purpose:    Use the icons of the application again (new DPI: new image size).
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.BarImages, uses xsi
  SetObject xsi
  .if [xsi].hBar != 0
    invoke SendMessage, [xsi].hBar, TB_SETIMAGELIST, 0, $ObjTmpl(Application).IconImageList.hImageList
    invoke SendMessage, [xsi].hBar, TB_AUTOSIZE, 0, 0
  .endif
  .if [xsi].hWnd != 0
    OCall xsi.BarUpdate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarTexts
; Purpose:    Set the button texts in the current language. They are shown as tooltips:
;             "C&ut~Ctrl+X|Help text" => "Cut (Ctrl+X)".
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.BarTexts, uses xbx xdi xsi
  local cText[256]:CHR, cTip[256]:CHR, BtnInfo:TBBUTTONINFO, dCommand:DWORD, hToolbar:HWND

  SetObject xsi
  mov eax, $ObjTmpl(Application).dLangID
  .if [xsi].hBar != 0 && eax != [xsi].dBarLang
    mov [xsi].dBarLang, eax
    m2m hToolbar, [xsi].hBar, xax
    xor ebx, ebx
    .while ebx < EC_COUNT
      lea xcx, EcStrings
      movzx eax, WORD ptr [xcx + sizeof(WORD)*xbx]
      .if eax != 0
        add eax, $ObjTmpl(Application).dLangID
        mov edi, eax
        invoke LoadString, hInstance, edi, addr cText, lengthof cText
        lea xsi, cText
        lea xdi, cTip
        xor edx, edx
        .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "|"
          mov ax, [xsi]
          add xsi, sizeof(CHR)
          .continue .if ax == "&"
          .if ax == "~"
            inc edx
            mov CHR ptr [xdi], " "
            add xdi, sizeof(CHR)
            mov ax, "("
          .endif
          mov [xdi], ax
          add xdi, sizeof(CHR)
        .endw
        .if edx != 0
          mov CHR ptr [xdi], ")"
          add xdi, sizeof(CHR)
        .endif
        mov CHR ptr [xdi], 0
        invoke MemZero, addr BtnInfo, sizeof(BtnInfo)
        imul ecx, ebx, sizeof(TBBUTTON)
        lea xax, EcButtons
        mov eax, [xax + xcx].TBBUTTON.idCommand
        mov dCommand, eax
        mov BtnInfo.cbSize, sizeof(BtnInfo)
        mov BtnInfo.dwMask, TBIF_TEXT
        lea xax, cTip
        mov BtnInfo.pszText, xax
        invoke SendMessage, hToolbar, TB_SETBUTTONINFO, dCommand, addr BtnInfo
      .endif
      inc ebx
    .endw
    invoke MemZero, addr BtnInfo, sizeof(BtnInfo)
    mov BtnInfo.cbSize, sizeof(BtnInfo)
    mov BtnInfo.dwMask, TBIF_TEXT
    c2m BtnInfo.pszText, $OfsCStr("..."), xax
    invoke SendMessage, hToolbar, TB_SETBUTTONINFO, IDM_EC_MORE, addr BtnInfo
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarFit
; Purpose:    Hide the buttons that have no space, beginning at the right side.
; Arguments:  None.
; Return:     eax = TRUE if there is space for the toolbar.

Method EditorCaption.BarFit, uses xbx xdi xsi
  local CRect:RECT, BarSize:POINT, sdSpace:SDWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  OCall xsi.Scale, 3*NEO_CAPTION_BUTTON
  sub CRect.right, eax
  OCall xsi.Scale, NEO_CAPTION_ICON + 2*NEO_CAPTION_GAP + NEO_CAPTION_DRAG + 2
  sub CRect.right, eax
  m2m sdSpace, CRect.right, eax

  lea xdi, EcButtons
  xor ebx, ebx
  .while ebx < EC_COUNT
    invoke SendMessage, [xsi].hBar, TB_HIDEBUTTON, [xdi].TBBUTTON.idCommand, FALSE
    add xdi, sizeof(TBBUTTON)
    inc ebx
  .endw                                                 ;xdi -> IDM_EC_MORE
  invoke SendMessage, [xsi].hBar, TB_HIDEBUTTON, IDM_EC_MORE, TRUE
  invoke SendMessage, [xsi].hBar, TB_GETMAXSIZE, 0, addr BarSize
  mov eax, BarSize.x
  .if SDWORD ptr eax > sdSpace
    invoke SendMessage, [xsi].hBar, TB_HIDEBUTTON, IDM_EC_MORE, FALSE
    .while ebx != 0
      dec ebx
      sub xdi, sizeof(TBBUTTON)
      invoke SendMessage, [xsi].hBar, TB_HIDEBUTTON, [xdi].TBBUTTON.idCommand, TRUE
      invoke SendMessage, [xsi].hBar, TB_GETMAXSIZE, 0, addr BarSize
      mov eax, BarSize.x
      .if SDWORD ptr eax <= sdSpace
        .break .if ebx == 0
        movzx eax, [xdi - sizeof(TBBUTTON)].TBBUTTON.fsStyle
        and eax, BTNS_SEP
        .break .if eax == 0                             ;No separator at the end
      .endif
    .endw
    mov eax, BarSize.x
  .endif
  .if SDWORD ptr eax <= sdSpace
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarUpdate
; Purpose:    Show the toolbar in the active Editor if there is space for it.
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.BarUpdate, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .if [xsi].dShowBar != FALSE
    OCall xsi.BarCreate
    OCall xsi.BarTexts
    .if [xsi].hBar != 0
      OCall xsi.BarFit
      mov ebx, eax
    .endif
  .endif
  .if ebx != FALSE
    OCall xsi.SetCaptionBar, [xsi].hBar
    invoke ShowWindow, [xsi].hBar, SW_SHOWNA
  .else
    .if [xsi].hBar != 0
      invoke ShowWindow, [xsi].hBar, SW_HIDE
    .endif
    OCall xsi.SetCaptionBar, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.BarState
; Purpose:    Copy the state of the commands from the editor context menu.
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.BarState, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].hBar != 0
    lea xdi, EcButtons
    xor ebx, ebx
    .while ebx < EC_COUNT
      .if [xdi].TBBUTTON.idCommand > 0
        invoke GetMenuState, $ObjTmpl(Application).hMenuContextEditor, [xdi].TBBUTTON.idCommand, MF_BYCOMMAND
        .if eax != -1
          and eax, MF_GRAYED or MF_DISABLED
          .if eax != 0
            xor eax, eax
          .else
            inc eax
          .endif
          invoke SendMessage, [xsi].hBar, TB_ENABLEBUTTON, [xdi].TBBUTTON.idCommand, xax
        .endif
      .endif
      add xdi, sizeof(TBBUTTON)
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.SetActive
; Purpose:    The Editor was activated or deactivated.
; Arguments:  Arg1: TRUE = active.
; Return:     Nothing.

Method EditorCaption.SetActive, uses xsi, dActive:DWORD
  SetObject xsi
  .if [xsi].hWnd != 0
    mov eax, dActive
    .if eax != [xsi].dShowBar
      mov [xsi].dShowBar, eax
      OCall xsi.BarUpdate
      OCall xsi.BarState
    .endif
    mov eax, dActive
    OCall xsi.OnNcActivate, xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.DropMenu
; Purpose:    Open the editor context menu below the last button. The main window gets the command.
; Arguments:  Arg1: Command ID of the button.
; Return:     Nothing.

Method EditorCaption.DropMenu, uses xdi xsi, dCommand:DWORD
  local TPM:TPMPARAMS, BtnRect:RECT

  SetObject xsi
  mov xdi, $invoke(GetSubMenu, $ObjTmpl(Application).hMenuContextEditor, 0)
  .if xdi != 0
    ;These two need the column below the mouse
    invoke EnableMenuItem, xdi, IDM_ALIGN_ADD, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
    invoke EnableMenuItem, xdi, IDM_ALIGN_DEL, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
    invoke SendMessage, [xsi].hBar, TB_GETRECT, dCommand, addr BtnRect
    invoke MapWindowPoints, [xsi].hBar, HWND_DESKTOP, addr BtnRect, 2
    mov TPM.cbSize, sizeof(TPMPARAMS)
    CloneRect TPM.rcExclude, BtnRect, xax
    invoke TrackPopupMenuEx, xdi, TPM_LEFTALIGN or TPM_LEFTBUTTON or TPM_VERTICAL, \
                             BtnRect.left, BtnRect.bottom, $ObjTmpl(Application).hWnd, addr TPM
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_NULL, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.SystemMenu
; Purpose:    Show the system menu of the Editor.
; Arguments:  Arg1: X position on the screen.
;             Arg2: Y position on the screen.
; Return:     Nothing.

Method EditorCaption.SystemMenu, uses xdi xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov xdi, $invoke(GetSystemMenu, [xsi].hEditor, FALSE)
  .if xdi != 0
    invoke EnableMenuItem, xdi, SC_RESTORE, MF_GRAYED   ;A maximized Editor has no caption
    invoke EnableMenuItem, xdi, SC_MOVE, MF_ENABLED
    invoke EnableMenuItem, xdi, SC_SIZE, MF_ENABLED
    invoke EnableMenuItem, xdi, SC_MAXIMIZE, MF_ENABLED
    DCall [xsi].hWnd::NeoPopupMenu.Track, [xsi].pTheme, xdi, sdX, sdY
    .if eax != 0
      invoke PostMessage, [xsi].hEditor, WM_SYSCOMMAND, xax, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.Layout
; Purpose:    The caption can have a new height (DPI, touch mode): arrange the Editor again.
; Arguments:  None.
; Return:     Nothing.

Method EditorCaption.Layout, uses xsi
  SetObject xsi
  mov xcx, [xsi].pOwner
  mov eax, [xcx].$Obj(Editor).dCapTop
  .if eax != 0 && eax != [xsi].dCaptionHeight
    OCall xcx::Editor.SplitLayout
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.PaintCaption
; Purpose:    Paint the caption with the title left aligned beside the toolbar. NeoWindow would center
;             it in the free space.
; Arguments:  Arg1: -> RECT of the caption.
; Return:     Nothing.

Method EditorCaption.PaintCaption, uses xsi, pRect:PRECT
  local Rct:RECT, cText[256]:CHR, hPrevFont:HFONT, dColor:COLORREF

  SetObject xsi
  .if [xsi].dBarRight == 0 || [xsi].dAlertKind != NMK_NONE
    ACall xsi.PaintCaption, pRect
  .else
    mov [xsi].dNoTitle, TRUE                            ;See OnGetText
    ACall xsi.PaintCaption, pRect
    mov [xsi].dNoTitle, FALSE

    mov xcx, pRect
    CloneRect Rct, RECT ptr [xcx], xax
    OCall xsi.Scale, NEO_CAPTION_GAP
    add eax, [xsi].dBarRight
    mov Rct.left, eax
    OCall xsi.Scale, 3*NEO_CAPTION_BUTTON + NEO_CAPTION_GAP
    sub Rct.right, eax
    mov eax, Rct.right
    .if SDWORD ptr eax > Rct.left
      invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
      mov eax, NTC_CAPTION_TEXT
      .ifBitClr [xsi].dWndState, NWS_ACTIVE
        mov eax, NTC_CAPTION_DISABLED
      .endif
      OCall xsi.GetColor, eax
      mov dColor, eax
      mov xdx, [xsi].pTheme
      .if ([xsi].dWndState & NWS_ACTIVE) && ([xdx].$Obj(NeoTheme).dState & NTS_STRIPE)
        OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
      .else
        OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
      .endif
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
      invoke SetTextColor, [xsi].Canvas.hDC, dColor
      invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, \
                       DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX or DT_END_ELLIPSIS
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
      invoke GdiFlush                                   ;PixelCanvas accesses the bitmap directly
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnCommand
; Purpose:    Event procedure for WM_COMMAND message: the main window executes the command.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method EditorCaption.OnCommand,, wParam:WPARAM, lParam:LPARAM
  movzx eax, WORD ptr wParam
  invoke SendMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, xax, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message: system menu of the Editor.
; Arguments:  Arg1: First message parameter, window HANDLE.
;             Arg2: Second message parameter, screen position.
; Return:     eax = Zero.

Method EditorCaption.OnContextMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hWnd && DWORD ptr lParam != -1
    PntS2Pnt Pnt, lParam
    OCall xsi.SystemMenu, Pnt.x, Pnt.y
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnGetText
; Purpose:    Event procedure for WM_GETTEXT message: title of the Editor. A path without enough
;             space is shortened in the middle, so that the file name stays visible.
; Arguments:  Arg1: First message parameter, size of the buffer in characters.
;             Arg2: Second message parameter, -> buffer.
; Return:     eax = Length of the text.

Method EditorCaption.OnGetText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cPath[1040]:CHR, CRect:RECT, hPrevFont:HFONT

  SetObject xsi
  mov cPath[0], 0
  xor eax, eax
  .if [xsi].dNoTitle == FALSE
    invoke GetWindowText, [xsi].hEditor, addr cPath, 1024
  .endif
  lea xdi, cPath
  .if eax > 250                                         ;PathCompactPath: up to MAX_PATH characters
    sub eax, 250
    lea xdi, [xdi + sizeof(CHR)*xax]
  .endif
  .if [xsi].Canvas.hDC != 0
    invoke GetClientRect, [xsi].hWnd, addr CRect
    OCall xsi.Scale, 3*NEO_CAPTION_BUTTON + 2*NEO_CAPTION_GAP
    sub CRect.right, eax
    mov eax, [xsi].dBarRight
    .if eax == 0
      OCall xsi.Scale, NEO_CAPTION_ICON + 2*NEO_CAPTION_GAP
    .endif
    sub CRect.right, eax
    .if SDWORD ptr CRect.right > 0
      OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      invoke PathCompactPath, [xsi].Canvas.hDC, xdi, CRect.right
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    .endif
  .endif
  mov ebx, DWORD ptr wParam
  xor eax, eax
  .if ebx != 0
    dec ebx
    invoke StrCCopy, lParam, xdi, ebx
    invoke StrLength, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnMouseActivate
; Purpose:    Event procedure for WM_MOUSEACTIVATE message: a click activates the Editor.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MA_xxx.

Method EditorCaption.OnMouseActivate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $invoke(GetParent, [xsi].hEditor)            ;MDI client
  invoke SendMessage, xbx, WM_MDIGETACTIVE, 0, 0
  .if xax != [xsi].hEditor
    invoke SendMessage, xbx, WM_MDIACTIVATE, [xsi].hEditor, 0
  .endif
  OCall xsi.DefProc, WM_MOUSEACTIVATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnNcCalcSize
; Purpose:    Event procedure for WM_NCCALCSIZE message. The whole window is client area.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method EditorCaption.OnNcCalcSize,, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The sizing border of the Editor reaches a few
;             pixels into the caption.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, screen position.
; Return:     xax = HTxxx.

Method EditorCaption.OnNcHitTest, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].hEditor, WM_NCHITTEST, 0, lParam
  .if eax >= HTLEFT && eax <= HTBOTTOMRIGHT
    mov xax, HTTRANSPARENT                              ;The Editor gets the mouse
  .else
    ACall xsi.OnNcHitTest, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnNcLButtonDbl, EditorCaption.OnNcLButtonDown
; Purpose:    Event procedures for WM_NCLBUTTONDBLCLK and WM_NCLBUTTONDOWN messages. The Editor is
;             moved, maximized or restored as with its own caption.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter, screen position.
; Return:     eax = Zero if handled.

Method EditorCaption.OnNcLButtonDbl, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == HTCAPTION
    invoke PostMessage, [xsi].hEditor, WM_NCLBUTTONDBLCLK, wParam, lParam
    xor eax, eax
  .elseif wParam == HTSYSMENU
    invoke PostMessage, [xsi].hEditor, WM_SYSCOMMAND, SC_CLOSE, 0
    xor eax, eax
  .else
    ACall xsi.OnNcLButtonDbl, wParam, lParam
  .endif
MethodEnd

Method EditorCaption.OnNcLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if wParam == HTCAPTION
    invoke PostMessage, [xsi].hEditor, WM_NCLBUTTONDOWN, wParam, lParam
    xor eax, eax
  .elseif wParam == HTSYSMENU
    m2z Pnt.x
    m2m Pnt.y, [xsi].dCaptionHeight, eax
    invoke ClientToScreen, [xsi].hWnd, addr Pnt
    OCall xsi.SystemMenu, Pnt.x, Pnt.y
    xor eax, eax
  .else
    ACall xsi.OnNcLButtonDown, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnNeoLayout
; Purpose:    Event procedure for WM_NEO_LAYOUT message, e.g. touch mode: other button sizes.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Result of NeoWindow.

Method EditorCaption.OnNeoLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.BarUpdate
  ACall xsi.OnNeoLayout, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> NMHDR.
; Return:     eax = Depends on the notification.

Method EditorCaption.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  .if [xax].NMHDR.code == TBN_DROPDOWN
    mov eax, [xax].NMTOOLBAR.iItem
    OCall xsi.DropMenu, eax
    mov eax, TBDDRET_DEFAULT
  .else
    OCall xsi.DefProc, WM_NOTIFY, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method EditorCaption.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dShowBar != FALSE
    OCall xsi.BarUpdate
  .endif
  ACall xsi.OnSize, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorCaption.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message: caption buttons. Posted, because SC_CLOSE
;             destroys this object.
; Arguments:  Arg1: First message parameter, SC_xxx.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method EditorCaption.OnSysCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hEditor, WM_SYSCOMMAND, wParam, lParam
  xor eax, eax
MethodEnd

; ==================================================================================================
;    Tooltip of the minimized Editors
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  EcTipHide
; Purpose:    Hide the tooltip and forget the Editor.
; Arguments:  None.
; Return:     Nothing.

EcTipHide proc
  local Info:TOOLINFO

  .if hEcTipEditor != 0
    invoke MemZero, addr Info, sizeof(TOOLINFO)
    mov Info.cbSize, sizeof(TOOLINFO)
    m2m Info.hwnd, hEcTipEditor, xax
    m2m Info.uId, hEcTipEditor, xax
    invoke SendMessage, hEcTip, TTM_POP, 0, 0
    invoke SendMessage, hEcTip, TTM_DELTOOL, 0, addr Info
    mov hEcTipEditor, 0
  .endif
  ret
EcTipHide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EcTipShow
; Purpose:    The mouse is over a minimized Editor: tell it to the tooltip. It shows the complete
;             title after the usual delay and disappears when the mouse leaves the Editor.
; Arguments:  Arg1: Editor HANDLE.
; Return:     Nothing.

EcTipShow proc hEditor:HWND
  local Info:TOOLINFO, Msg:MSG, cText[EC_TIP_CHARS]:CHR

  .if hEcTip == 0
    invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("OAC_NeoTooltip"), NULL, WS_POPUP or TTS_NOPREFIX, \
                           0, 0, 0, 0, $ObjTmpl(Application).hWnd, 0, hInstance, NULL
    mov hEcTip, xax                                     ;Closed together with its owner
    .if xax == 0
      ret
    .endif
  .endif

  mov cText[0], 0
  invoke GetWindowText, hEditor, addr cText, EC_TIP_CHARS
  invoke StrComp, addr cText, addr cEcTipText
  mov xcx, hEditor
  .if eax != 0 || xcx != hEcTipEditor                   ;Other Editor or other title
    invoke EcTipHide
    invoke StrCopy, addr cEcTipText, addr cText
    invoke MemZero, addr Info, sizeof(TOOLINFO)
    mov Info.cbSize, sizeof(TOOLINFO)
    mov Info.uFlags, TTF_IDISHWND
    m2m Info.hwnd, hEditor, xax
    m2m Info.uId, hEditor, xax
    lea xax, cEcTipText
    mov Info.lpszText, xax
    invoke SendMessage, hEcTip, TTM_ADDTOOL, 0, addr Info
    m2m hEcTipEditor, hEditor, xax
  .endif

  invoke MemZero, addr Msg, sizeof(MSG)
  m2m Msg.hwnd, hEditor, xax
  mov Msg.message, WM_MOUSEMOVE
  invoke SendMessage, hEcTip, TTM_RELAYEVENT, 0, addr Msg
  ret
EcTipShow endp

; ==================================================================================================
;    Editor
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Editor.CapPlace
; Purpose:    Show or hide the caption and move it to the top of the client area. It is hidden while
;             the Editor is maximized and with the frame of Windows.
; Arguments:  Arg1: Width of the client area.
; Return:     eax = Height of the caption (dCapTop), zero = hidden.

Method Editor.CapPlace, uses xsi, dWidth:DWORD
  SetObject xsi
  m2z [xsi].dCapTop
  .if [xsi].Caption.hWnd != 0
    invoke IsZoomed, [xsi].hWnd
    .if eax == FALSE && [xsi].pBaseTheme != NULL
      m2m [xsi].dCapTop, [xsi].Caption.dCaptionHeight, eax
      invoke MoveWindow, [xsi].Caption.hWnd, 0, 0, dWidth, [xsi].dCapTop, TRUE
      invoke ShowWindow, [xsi].Caption.hWnd, SW_SHOWNA
    .else
      invoke ShowWindow, [xsi].Caption.hWnd, SW_HIDE
    .endif
  .endif
  mov eax, [xsi].dCapTop
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.CapFrameTheme
; Purpose:    Build the frame theme from the wanted one: only a thin border, the caption is a child
;             window. A minimized Editor has the complete caption.
; Arguments:  None.
; Return:     Nothing.

Method Editor.CapFrameTheme, uses xsi
  SetObject xsi
  .if [xsi].pBaseTheme != NULL
    invoke MemClone, addr [xsi].CapTheme, [xsi].pBaseTheme, sizeof(NC_THEME)
    invoke IsIconic, [xsi].hWnd
    .if eax == FALSE
      mov [xsi].CapTheme.dCaptionHeight, EC_BORDER
      mov [xsi].CapTheme.dBorderWidth, EC_BORDER
      and [xsi].CapTheme.dFlags, not (NCF_SHOW_ICON or NCF_SHOW_TEXT or NCF_ALL_BUTTONS or \
                                      NCF_CAPTION_TAPE or NCF_CAPTION_CHEVRON or NCF_HAZARD_STRIPES)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SetNCTheme
; Purpose:    Install a frame theme. The colors of an error or a warning go to the caption too.
; Arguments:  Arg1: -> NC_THEME or NULL = frame of Windows.
; Return:     Nothing.

Method Editor.SetNCTheme, uses xsi, pTheme:PNC_THEME
  SetObject xsi
  m2m [xsi].pBaseTheme, pTheme, xax
  .if pTheme == NULL
    ACall xsi.SetNCTheme, NULL
  .else
    OCall xsi.CapFrameTheme
    ACall xsi.SetNCTheme, addr [xsi].CapTheme
  .endif
  .if [xsi].Caption.hWnd != 0
    mov xax, [xsi].pNcTheme
    lea xcx, NCErrorTheme
    lea xdx, NCWarningTheme
    .if xax == xcx
      mov eax, NMK_ERROR
    .elseif xax == xdx
      mov eax, NMK_WARNING
    .else
      mov eax, NMK_NONE
    .endif
    .if eax != [xsi].Caption.dAlertKind
      OCall [xsi].Caption::EditorCaption.SetCaptionAlert, eax, NCA_STRIPES
    .endif
    invoke IsIconic, [xsi].hWnd
    .if eax == FALSE
      OCall xsi.SplitLayout
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnMdiActivate
; Purpose:    Event procedure for WM_MDIACTIVATE message.
; Arguments:  Arg1: First message parameter (Editor losing the activation).
;             Arg2: Second message parameter (Editor receiving the activation).
; Return:     eax = Zero if handled.

Method Editor.OnMdiActivate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnMdiActivate, wParam, lParam
  xor ebx, ebx
  mov xax, lParam
  .if xax == [xsi].hWnd
    inc ebx
  .endif
  OCall [xsi].Caption::EditorCaption.SetActive, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnNcActivate
; Purpose:    Event procedure for WM_NCACTIVATE message. The caption changes its color too. The
;             toolbar stays, so that it doesn't jump when e.g. the Find dialog gets the focus.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result of the default processing.

Method Editor.OnNcActivate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnNcActivate, wParam, lParam
  mov xbx, xax
  .if [xsi].Caption.hWnd != 0
    OCall [xsi].Caption::EditorCaption.OnNcActivate, wParam, -1
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnNcCalcSize
; Purpose:    Event procedure for WM_NCCALCSIZE message. The frame depends on the minimized state.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result of the default processing.

Method Editor.OnNcCalcSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CapFrameTheme
  ACall xsi.OnNcCalcSize, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnNcLButtonDown
; Purpose:    Event procedure for WM_NCLBUTTONDOWN message. A click hides the tooltip.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter, screen position.
; Return:     eax = Zero if handled.

Method Editor.OnNcLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke EcTipHide
  ACall xsi.OnNcLButtonDown, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnNcMouseMove
; Purpose:    Event procedure for WM_NCMOUSEMOVE message. A minimized Editor shows its title.
; Arguments:  Arg1: First message parameter, HTxxx.
;             Arg2: Second message parameter, screen position.
; Return:     eax = Zero if handled.

Method Editor.OnNcMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke IsIconic, [xsi].hWnd
  .if eax != FALSE
    invoke EcTipShow, [xsi].hWnd
  .endif
  ACall xsi.OnNcMouseMove, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result of the default processing.

Method Editor.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetText, wParam, lParam
  mov xbx, xax
  .if [xsi].Caption.hWnd != 0
    OCall [xsi].Caption::EditorCaption.Invalidate
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  EcImagesProc
; Purpose:    EnumChildWindows callback: refresh the toolbar in the caption of an Editor.
; Arguments:  Arg1: Child window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE (continue the enumeration).

EcImagesProc proc uses xbx hWnd:HWND, lParam:LPARAM
  local cClass[32]:CHR

  ANNOTATION use:lParam
  invoke GetClassName, hWnd, addr cClass, lengthof cClass
  invoke StrComp, addr cClass, offset szEditorCaptionClass
  .if eax == 0
    mov xbx, $invoke(GetWindowLongPtr, hWnd, GWLP_USERDATA)
    .if xbx != 0
      invoke DpiGetForWindow, hWnd
      mov [xbx].$Obj(EditorCaption).dDpi, eax
      OCall xbx::EditorCaption.BarImages
    .endif
  .endif
  mov eax, TRUE
  ret
EcImagesProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EcImages
; Purpose:    Refresh the toolbars of all Editors: new icon size or language.
; Arguments:  None.
; Return:     Nothing.

EcImages proc
  mov xax, $ObjTmpl(Application).pClientWnd
  .if xax != NULL
    invoke EnumChildWindows, [xax].$Obj(ClientWnd).hWnd, offset EcImagesProc, 0
  .endif
  ret
EcImages endp
