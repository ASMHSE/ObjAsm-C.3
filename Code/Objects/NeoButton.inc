; ==================================================================================================
; Title:      NeoButton.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoButton objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoButtonClass, "OAC_NeoButton"
else
  externdef szNeoButtonClass:CHR                        ;Defined in the object library
endif

DEF_NEOBUTTON   textequ <DEF_NEOCONTROL>

;Kind of the button, as CommCtrl.inc has them
NBS_SPLITBUTTON       equ   0000000Ch                   ;BS_SPLITBUTTON
NBS_COMMANDLINK       equ   0000000Eh                   ;BS_COMMANDLINK

;Messages of the Windows button
NBM_GETIDEALSIZE      equ   1601h                       ;BCM_GETIDEALSIZE
NBM_SETTEXTMARGIN     equ   1604h                       ;BCM_SETTEXTMARGIN
NBM_GETTEXTMARGIN     equ   1605h                       ;BCM_GETTEXTMARGIN
NBM_SETDROPDOWNSTATE  equ   1606h                       ;BCM_SETDROPDOWNSTATE
NBM_SETNOTE           equ   1609h                       ;BCM_SETNOTE
NBM_GETNOTE           equ   160Ah                       ;BCM_GETNOTE
NBM_GETNOTELENGTH     equ   160Bh                       ;BCM_GETNOTELENGTH
NBM_SETSHIELD         equ   160Ch                       ;BCM_SETSHIELD
NBN_DROPDOWN          equ   -1248                       ;BCN_DROPDOWN

;Own messages
NBM_SETBADGE          equ   WM_USER + 200               ;lParam -> Text or NULL
NBM_SETMENU           equ   WM_USER + 201               ;lParam = HMENU or 0

NEO_BTN_PART_FACE     equ   1
NEO_BTN_PART_ARROW    equ   2

NEO_BTN_DROPDOWN struct                                 ;NMBCDROPDOWN
  hdr         NMHDR     {}
  rcButton    RECT      {}
NEO_BTN_DROPDOWN ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoButton
; Purpose:    Implement a push button.
; Notes:      - The parent gets WM_COMMAND with BN_CLICKED, like from a Windows button.
;             - The style BS_DEFPUSHBUTTON shows the button in the accent color.
;             - Keyboard: space bar. In a dialog, or if the message loop calls IsDialogMessage, also
;               Tab, Enter and the access key (&).
;             - Messages: BM_CLICK, BM_GETSTATE, BM_SETSTYLE, BM_GETCHECK, BM_SETCHECK, BM_GETIMAGE,
;               BM_SETIMAGE (icon), BCM_GETIDEALSIZE, BCM_SETNOTE, BCM_GETNOTE, BCM_GETNOTELENGTH,
;               BCM_SETDROPDOWNSTATE, BCM_GETTEXTMARGIN, BCM_SETTEXTMARGIN [pixel, added to the normal
;               space], BCM_SETSHIELD, BM_SETSTATE, NBM_SETBADGE and NBM_SETMENU.
;             - Image: SetImage, an icon beside the text. It belongs to the caller. The size is the one of
;               the icon at 96 DPI, so 16 or 32 pixels are usual.
;             - Second line: SetNote, a smaller text below the text. BS_COMMANDLINK shows the text at the
;               left side and an arrow if there is no image.
;             - Arrow: BS_SPLITBUTTON has an arrow at the right side with its own area. SetMenu gives any
;               button a menu: the chosen command goes to the parent with WM_COMMAND. Without BS_SPLITBUTTON
;               the whole button opens it. A BS_SPLITBUTTON without menu sends BCN_DROPDOWN. Keyboard: arrow
;               down.
;             - On/off: BS_AUTOCHECKBOX or BS_AUTO3STATE with BS_PUSHLIKE. BS_AUTORADIOBUTTON with
;               BS_PUSHLIKE: one button of the group is on. Get the state with BM_GETCHECK.
;             - SetBadge shows a short text in a small box behind the text, e.g. a number.
;             - BS_FLAT is the look of a navigation entry: no border, a bar at the left side if it is on.
;               With BS_AUTORADIOBUTTON, BS_PUSHLIKE and BS_LEFT it can select the page of NeoPages.
;             - BS_LEFT moves the text to the left side.
;             - Dialog resource: CONTROL "&Text", ID, "OAC_NeoButton", WS_TABSTOP, x, y, w, h

Object NeoButton, NeoButtonID, NeoControl
  RedefineMethod    Done
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    SendCommand,    DWORD
  VirtualMethod     DropDown
  VirtualMethod     SetBadge,       PSTRING
  VirtualMethod     SetCheck,       DWORD
  VirtualMethod     SetImage,       HICON
  VirtualMethod     SetMenu,        HMENU
  VirtualMethod     SetNote,        PSTRING
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnClick,        BM_CLICK
  VirtualEvent      OnBtnGetIdeal,  NBM_GETIDEALSIZE
  VirtualEvent      OnBtnGetNote,   NBM_GETNOTE
  VirtualEvent      OnBtnGetMargin, NBM_GETTEXTMARGIN
  VirtualEvent      OnBtnNoteLen,   NBM_GETNOTELENGTH
  VirtualEvent      OnBtnSetBadge,  NBM_SETBADGE
  VirtualEvent      OnBtnSetDrop,   NBM_SETDROPDOWNSTATE
  VirtualEvent      OnBtnSetMargin, NBM_SETTEXTMARGIN
  VirtualEvent      OnBtnSetMenu,   NBM_SETMENU
  VirtualEvent      OnBtnSetNote,   NBM_SETNOTE
  VirtualEvent      OnBtnSetShield, NBM_SETSHIELD
  VirtualEvent      OnGetCheck,     BM_GETCHECK
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnGetImage,     BM_GETIMAGE
  VirtualEvent      OnGetState,     BM_GETSTATE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnKeyUp,        WM_KEYUP
  VirtualEvent      OnSetCheck,     BM_SETCHECK
  VirtualEvent      OnSetImage,     BM_SETIMAGE
  VirtualEvent      OnSetState,     BM_SETSTATE
  VirtualEvent      OnSetStyle,     BM_SETSTYLE
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM

  Private
  StaticMethod      GetImageSize,   PPOINT
  StaticMethod      GetKind
  StaticMethod      GetNoteSize,    PSTRING, PPOINT
  StaticMethod      GetNoteFont
  StaticMethod      HasArrow
  StaticMethod      IsRadio
  StaticMethod      MixColor,       COLORREF, COLORREF
  StaticMethod      PaintContent,   PRECT, COLORREF, COLORREF
  PrivateEnd

  DefineVariable    dCheck,         DWORD,      BST_UNCHECKED
  DefineVariable    dDropped,       DWORD,      FALSE   ;The menu is open
  DefineVariable    dDropTime,      DWORD,      0       ;[ms] When the menu was closed
  DefineVariable    hImage,         HICON,      0       ;Belongs to the caller
  DefineVariable    hMenu,          HMENU,      0       ;Belongs to the caller
  DefineVariable    pBadge,         PSTRING,    NULL
  DefineVariable    Margin,         RECT,       {}      ;NBM_SETTEXTMARGIN
  DefineVariable    pNote,          PSTRING,    NULL

  RedefineVariable  pClassName,     offset szNeoButtonClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_BTN_RING          equ   3                           ;Space for the focus ring at 96 DPI
NEO_BTN_PADDING       equ   16                          ;Space beside the text at 96 DPI
NEO_BTN_GAP           equ   8                           ;Between image, text and badge
NEO_BTN_ARROW         equ   28                          ;Width of the arrow
NEO_BTN_ARROW_TOUCH   equ   44
NEO_BTN_BADGE         equ   6                           ;Space beside the text of the badge
NEO_BTN_NOTE          equ   3                           ;Between text and note
NEO_BTN_NAV           equ   3                           ;Width of the bar of a navigation entry
NEO_BTN_REOPEN        equ   200                         ;[ms] The click that closes the menu ends within

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoButton.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_INVOKE || dAction == NAX_TOGGLE || dAction == NAX_SELECT
    invoke PostMessage, [xsi].hWnd, BM_CLICK, 0, 0      ;The caller must not wait for the parent
    mov eax, NAR_OK
  .elseif dAction == NAX_EXPAND || dAction == NAX_COLLAPSE
    mov ecx, FALSE
    .if dAction == NAX_EXPAND
      inc ecx
    .endif
    mov eax, ecx
    invoke PostMessage, [xsi].hWnd, NBM_SETDROPDOWNSTATE, xax, 0
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.Done
; Purpose:    Finalize the NeoButton object.
; Arguments:  None.
; Return:     Nothing.

Method NeoButton.Done, uses xsi
  SetObject xsi
  .if [xsi].pNote != NULL
    invoke StrDispose, [xsi].pNote
    m2z [xsi].pNote
  .endif
  .if [xsi].pBadge != NULL
    invoke StrDispose, [xsi].pBadge
    m2z [xsi].pBadge
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.DropDown
; Purpose:    Open the menu below the button, or tell the parent to do it.
; Arguments:  None.
; Return:     Nothing. The object can be destroyed.

Method NeoButton.DropDown, uses xbx xdi xsi
  local Info:NEO_BTN_DROPDOWN, Rct:RECT, hButton:HWND

  SetObject xsi
  .if [xsi].dDropped == FALSE && !([xsi].dCtlState & NEOS_DISABLED)
    m2m hButton, [xsi].hWnd, xax
    mov [xsi].dDropped, TRUE
    OCall xsi.Invalidate
    OCall xsi.NotifyAccess
    .if [xsi].hMenu != 0
      invoke UpdateWindow, hButton
      invoke GetWindowRect, hButton, addr Rct
      OCall xsi.Scale, NEO_BTN_RING
      add Rct.left, eax
      sub Rct.bottom, eax
      mov xdi, $invoke(GetParent, hButton)
      DCall hButton::NeoPopupMenu.Track, [xsi].pTheme, [xsi].hMenu, Rct.left, Rct.bottom
      mov ebx, eax
    .else
      invoke MemZero, addr Info, sizeof(NEO_BTN_DROPDOWN)
      invoke GetClientRect, hButton, addr Info.rcButton
      OCall xsi.SendNotify, addr Info, NBN_DROPDOWN
      xor ebx, ebx
    .endif
    invoke IsWindow, hButton
    .if eax != FALSE                                    ;The parent can have destroyed it
      invoke GetTickCount
      mov [xsi].dDropTime, eax
      m2z [xsi].dDropped
      OCall xsi.Invalidate
      OCall xsi.NotifyAccess
      .if ebx != 0
        and ebx, 0FFFFh
        invoke SendMessage, xdi, WM_COMMAND, xbx, 0     ;Like a menu. Last call
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoButton.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[256]:CHR, cName[256]:CHR

  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ButtonControlTypeId
  mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_INVOKE
  OCall xsi.IsRadio
  .if eax != FALSE
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_RadioButtonControlTypeId
    mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_SELECT
    .ifBitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_ENABLED
      BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_FOCUSABLE ;Only one of the group is a tab stop
    .endif
    m2m [xbx].NEO_ACCESS_INFO.sdValue, [xsi].dCheck, eax
  .else
    OCall xsi.GetKind
    .if eax >= BS_CHECKBOX && eax <= BS_AUTO3STATE
      mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_TOGGLE
      m2m [xbx].NEO_ACCESS_INFO.sdValue, [xsi].dCheck, eax
    .else
      OCall xsi.HasArrow
      .if eax != FALSE
        BitSet [xbx].NEO_ACCESS_INFO.dPatterns, NAP_EXPAND
        .if [xsi].dDropped != FALSE
          BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_EXPANDED
        .endif
        mov [xbx].NEO_ACCESS_INFO.dType, UIA_SplitButtonControlTypeId
      .endif
    .endif
  .endif

  ;Second line and badge are part of the name
  .if ([xsi].pNote != NULL || [xsi].pBadge != NULL) && [xbx].NEO_ACCESS_INFO.pName != NULL
    invoke GetWindowText, [xsi].hWnd, addr cText, 200
    lea xcx, cText
    lea xdi, cName
    .while CHR ptr [xcx] != 0                           ;Without the access key
      .if CHR ptr [xcx] == "&"
        add xcx, sizeof(CHR)
        .break .if CHR ptr [xcx] == 0
      .endif
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        mov ax, [xcx]
        mov [xdi], ax
      else
        mov al, [xcx]
        mov [xdi], al
      endif
      add xcx, sizeof(CHR)
      add xdi, sizeof(CHR)
    .endw
    mov CHR ptr [xdi], 0
    .if [xsi].pBadge != NULL
      invoke StrCCat, addr cName, $OfsCStr(" "), lengthof cName - 1
      invoke StrCCat, addr cName, [xsi].pBadge, lengthof cName - 1
    .endif
    .if [xsi].pNote != NULL
      invoke StrCCat, addr cName, $OfsCStr(", "), lengthof cName - 1
      invoke StrCCat, addr cName, [xsi].pNote, lengthof cName - 1
    .endif
    OCall xsi.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, addr cName
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NAME
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetIdealSize
; Purpose:    Return the best size of the button.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoButton.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local Part:POINT, dTextHeight:DWORD

  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetLabelSize, addr Part
  m2m dTextHeight, Part.y, eax
  ACall xsi.GetIdealSize, xbx
  m2m [xbx].POINT.x, Part.x, eax
  .if [xsi].pNote != NULL
    OCall xsi.GetNoteSize, [xsi].pNote, addr Part
    mov eax, Part.x
    .if SDWORD ptr eax > [xbx].POINT.x
      mov [xbx].POINT.x, eax
    .endif
    OCall xsi.Scale, NEO_BTN_NOTE + 2*(NEO_BTN_RING + NEO_BTN_GAP)
    add eax, dTextHeight
    add eax, Part.y
    .if SDWORD ptr eax > [xbx].POINT.y
      mov [xbx].POINT.y, eax
    .endif
  .endif
  OCall xsi.GetImageSize, addr Part
  .if Part.x != 0
    mov eax, Part.x
    add [xbx].POINT.x, eax
    OCall xsi.Scale, NEO_BTN_GAP
    add [xbx].POINT.x, eax
    OCall xsi.Scale, 2*(NEO_BTN_RING + NEO_BTN_GAP/2)
    add eax, Part.y
    .if SDWORD ptr eax > [xbx].POINT.y
      mov [xbx].POINT.y, eax
    .endif
  .endif
  .if [xsi].pBadge != NULL
    OCall xsi.GetNoteSize, [xsi].pBadge, addr Part
    OCall xsi.Scale, NEO_BTN_GAP + 2*NEO_BTN_BADGE
    add eax, Part.x
    add [xbx].POINT.x, eax
  .endif
  OCall xsi.HasArrow
  add [xbx].POINT.x, eax
  OCall xsi.Scale, 2*(NEO_BTN_PADDING + NEO_BTN_RING)
  add eax, [xsi].Margin.left
  add eax, [xsi].Margin.right
  add [xbx].POINT.x, eax
  mov eax, [xsi].Margin.top
  add eax, [xsi].Margin.bottom
  add [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetImageSize
; Purpose:    Return the size of the image for the current DPI.
; Arguments:  Arg1: -> POINT, 0 = no image.
; Return:     Nothing.

Method NeoButton.GetImageSize, uses xbx xsi, pSize:PPOINT
  local Info:ICONINFO, Bmp:BITMAP

  SetObject xsi
  mov xbx, pSize
  m2z [xbx].POINT.x
  m2z [xbx].POINT.y
  .if [xsi].hImage != 0
    invoke GetIconInfo, [xsi].hImage, addr Info
    .if eax != FALSE
      invoke GetObject, Info.hbmMask, sizeof(BITMAP), addr Bmp
      .if Info.hbmColor != 0
        invoke DeleteObject, Info.hbmColor
      .else
        shr Bmp.bmHeight, 1                             ;Two masks, one above the other
      .endif
      invoke DeleteObject, Info.hbmMask
      mov [xbx].POINT.x, $32($OCall(xsi.Scale, Bmp.bmWidth))
      mov [xbx].POINT.y, $32($OCall(xsi.Scale, Bmp.bmHeight))
    .endif
  .elseif [xsi].dStyle & NBS_COMMANDLINK
    OCall xsi.GetKind
    .if eax == NBS_COMMANDLINK || eax == NBS_COMMANDLINK + 1
      mov [xbx].POINT.x, $32($OCall(xsi.Scale, 16))     ;Arrow
      mov [xbx].POINT.y, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetKind
; Purpose:    Return the kind of the button.
; Arguments:  None.
; Return:     eax = BS_xxx.

Method NeoButton.GetKind
  SetObject xcx
  mov eax, [xcx].dStyle
  and eax, BS_TYPEMASK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetNoteFont
; Purpose:    Return the font of the second line and of the badge.
; Arguments:  None.
; Return:     xax = Font HANDLE, it belongs to the theme.

Method NeoButton.GetNoteFont, uses xsi
  SetObject xsi
  invoke MulDiv, [xsi].dDpi, 7, 8
  mov edx, eax
  OCall [xsi].pTheme::NeoTheme.GetFont, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.GetNoteSize
; Purpose:    Return the size of the second line or of the badge.
; Arguments:  Arg1: -> Text.
;             Arg2: -> POINT.
; Return:     Nothing.

Method NeoButton.GetNoteSize, uses xbx xdi xsi, pText:PSTRING, pSize:PPOINT
  local Rct:RECT, hPrevFont:HFONT

  SetObject xsi
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.GetNoteFont
  mov hPrevFont, $invoke(SelectObject, xbx, xax)
  invoke MemZero, addr Rct, sizeof(RECT)
  invoke DrawText, xbx, pText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  invoke SelectObject, xbx, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, xbx
  mov xdi, pSize
  m2m [xdi].POINT.x, Rct.right, eax
  m2m [xdi].POINT.y, Rct.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.HasArrow
; Purpose:    Check if the button has an arrow.
; Arguments:  None.
; Return:     eax = Width of the arrow in pixels, 0 = no arrow.

Method NeoButton.HasArrow, uses xsi
  SetObject xsi
  OCall xsi.GetKind
  .if eax == NBS_SPLITBUTTON || eax == NBS_SPLITBUTTON + 1 || [xsi].hMenu != 0
    mov eax, NEO_BTN_ARROW
    mov xcx, [xsi].pTheme
    .if xcx != NULL
      .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
        mov eax, NEO_BTN_ARROW_TOUCH
      .endif
    .endif
    OCall xsi.Scale, eax
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.IsRadio
; Purpose:    Check if only one button of the group is on.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoButton.IsRadio
  SetObject xcx
  mov ecx, [xcx].dStyle
  and ecx, BS_TYPEMASK
  xor eax, eax
  .if ecx == BS_RADIOBUTTON || ecx == BS_AUTORADIOBUTTON
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.MixColor
; Purpose:    Mix two colors, pSelf is not used.
; Arguments:  Arg1: First color, 3/4.
;             Arg2: Second color, 1/4.
; Return:     eax = Color.

Method NeoButton.MixColor,, dColor1:COLORREF, dColor2:COLORREF
  mov eax, dColor1
  mov ecx, dColor2
  and eax, 0FCFCFCh
  and ecx, 0FCFCFCh
  shr eax, 2
  shr ecx, 2
  lea eax, [eax + 2*eax]
  add eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnGetIdeal
; Purpose:    Event procedure for BCM_GETIDEALSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoButton.OnBtnGetIdeal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if lParam != 0
    OCall xcx.GetIdealSize, lParam
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnGetMargin
; Purpose:    Event procedure for BCM_GETTEXTMARGIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoButton.OnBtnGetMargin,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  CloneRect RECT ptr [xdx], [xcx].Margin, xax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnGetNote
; Purpose:    Event procedure for BCM_GETNOTE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoButton.OnBtnGetNote, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local wText[512]:CHRW, dLength:DWORD

  SetObject xsi
  xor eax, eax
  mov xbx, wParam
  .if [xsi].pNote != NULL && xbx != NULL && lParam != 0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      invoke StrCCopyW, addr wText, [xsi].pNote, 511
    else
      invoke MultiByteToWideChar, CP_ACP, 0, [xsi].pNote, -1, addr wText, 512
    endif
    mov dLength, $32($invoke(StrLengthW, addr wText))
    .if eax < DWORD ptr [xbx]
      invoke StrCopyW, lParam, addr wText
      mov eax, TRUE
    .else
      inc eax
      mov DWORD ptr [xbx], eax
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnNoteLen
; Purpose:    Event procedure for BCM_GETNOTELENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoButton.OnBtnNoteLen,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].pNote != NULL
    invoke StrLength, [xcx].pNote
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetBadge
; Purpose:    Event procedure for NBM_SETBADGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnBtnSetBadge,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetBadge, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetDrop
; Purpose:    Event procedure for BCM_SETDROPDOWNSTATE message. TRUE opens the menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoButton.OnBtnSetDrop, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if DWORD ptr wParam == FALSE
    .if [xsi].dDropped != FALSE && [xsi].hMenu != 0
      invoke EndMenu
    .endif
  .else
    OCall xsi.DropDown                                  ;Last call, it can destroy the object
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetMargin
; Purpose:    Event procedure for BCM_SETTEXTMARGIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.


Method NeoButton.OnBtnSetMargin, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdx, lParam
  CloneRect [xsi].Margin, RECT ptr [xdx], xax
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetMenu
; Purpose:    Event procedure for NBM_SETMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnBtnSetMenu,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetMenu, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetNote
; Purpose:    Event procedure for BCM_SETNOTE message. The text is always WIDE.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoButton.OnBtnSetNote, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cText[512]:CHR

  SetObject xsi
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    OCall xsi.SetNote, lParam
  else
    .if lParam == 0
      OCall xsi.SetNote, NULL
    .else
      invoke WideCharToMultiByte, CP_ACP, 0, lParam, -1, addr cText, 511, NULL, NULL
      mov CHR ptr cText[511], 0
      OCall xsi.SetNote, addr cText
    .endif
  endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnBtnSetShield
; Purpose:    Event procedure for BCM_SETSHIELD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 1. The button gets the shield of Windows as image.


Method NeoButton.OnBtnSetShield, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if lParam != FALSE
    invoke LoadImage, 0, 32518, IMAGE_ICON, 16, 16, LR_SHARED ;IDI_SHIELD
    .if xax == 0
      invoke LoadIcon, 0, 32518
    .endif
  .endif
  OCall xsi.SetImage, xax
  mov eax, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnClick
; Purpose:    Event procedure for BM_CLICK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnClick, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    invoke SetFocus, [xsi].hWnd                         ;Like Windows: an access key moves the focus
    OCall xsi.PartRelease, NEO_BTN_PART_FACE, TRUE      ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnCreate
; Purpose:    Event procedure for WM_CREATE message. Every button of a group takes the focus when it
;             is clicked, also if it is not the tab stop.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  OCall xsi.IsRadio
  .if eax != FALSE
    BitSet [xsi].dStyle, WS_TABSTOP
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnGetCheck
; Purpose:    Event procedure for BM_GETCHECK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = BST_UNCHECKED, BST_CHECKED or BST_INDETERMINATE.

Method NeoButton.OnGetCheck,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCheck
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoButton.OnGetDlgCode, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsRadio
  .if eax != FALSE
    mov eax, DLGC_BUTTON or DLGC_RADIOBUTTON
  .else
    OCall xsi.GetKind
    .if eax >= BS_CHECKBOX && eax <= BS_AUTO3STATE
      mov eax, DLGC_BUTTON                              ;Never the default button
    .elseif eax & BS_DEFPUSHBUTTON
      mov eax, DLGC_BUTTON or DLGC_DEFPUSHBUTTON
    .else
      mov eax, DLGC_BUTTON or DLGC_UNDEFPUSHBUTTON
    .endif
    mov xcx, lParam                                     ;The arrow key opens the menu
    .if xcx != 0 && [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_DOWN
      mov ecx, [xsi].dStyle
      and ecx, BS_TYPEMASK
      .if ecx == NBS_SPLITBUTTON || ecx == NBS_SPLITBUTTON + 1 || [xsi].hMenu != 0
        or eax, DLGC_WANTARROWS
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnGetImage
; Purpose:    Event procedure for BM_GETIMAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Icon HANDLE or 0.

Method NeoButton.OnGetImage,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if DWORD ptr wParam == IMAGE_ICON
    mov xax, [xcx].hImage
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnGetState
; Purpose:    Event procedure for BM_GETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = BST_PUSHED, BST_FOCUS, BST_CHECKED, BST_INDETERMINATE.

Method NeoButton.OnGetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCheck
  .if [xcx].dPressedPart != NEO_PART_NONE || ([xcx].dCtlState & NEOS_KEYPRESSED)
    or eax, BST_PUSHED
  .endif
  .ifBitSet [xcx].dCtlState, NEOS_FOCUSED
    or eax, BST_FOCUS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message. The space bar presses the button, Esc cancels.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPressedPart == NEO_PART_NONE
    .if wParam == VK_SPACE
      .ifBitClr [xsi].dCtlState, NEOS_KEYPRESSED or NEOS_DISABLED
        BitSet [xsi].dCtlState, NEOS_KEYPRESSED
        OCall xsi.Invalidate
      .endif
    .elseif wParam == VK_ESCAPE
      BitClr [xsi].dCtlState, NEOS_KEYPRESSED
      OCall xsi.Invalidate
    .elseif wParam == VK_DOWN || wParam == VK_F4
      OCall xsi.HasArrow
      .if eax != 0
        OCall xsi.DropDown                              ;Last call, it can destroy the object
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_SPACE
    .ifBitSet [xsi].dCtlState, NEOS_KEYPRESSED
      BitClr [xsi].dCtlState, NEOS_KEYPRESSED
      OCall xsi.Invalidate
      OCall xsi.PartRelease, NEO_BTN_PART_FACE, TRUE    ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSetState
; Purpose:    Event procedure for BM_SETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. The button looks pressed, the parent is not notified.


Method NeoButton.OnSetState, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE
    BitSet [xsi].dCtlState, NEOS_KEYPRESSED
  .else
    BitClr [xsi].dCtlState, NEOS_KEYPRESSED
  .endif
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt+Down opens the menu of the arrow.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoButton.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam      ;Always, otherwise Alt opens the menu
  .if wParam == VK_DOWN && [xsi].dPressedPart == NEO_PART_NONE && !([xsi].dCtlState & NEOS_DISABLED)
    OCall xsi.HasArrow
    .if eax != 0
      OCall xsi.DropDown                                ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSetCheck
; Purpose:    Event procedure for BM_SETCHECK message.
; Arguments:  Arg1: First message parameter, BST_xxx.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnSetCheck,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetCheck, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. In a group, an arrow key turns the button on.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnSetFocus, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  OCall xsi.IsRadio
  .if eax != FALSE && !([xsi].dCtlState & NEOS_DISABLED)
    mov ebx, VK_LEFT
    .while ebx <= VK_DOWN                               ;VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN
      invoke GetKeyState, ebx
      .if eax & 8000h
        OCall xsi.SendCommand, BN_CLICKED               ;Last call, it can destroy the object
        .break
      .endif
      inc ebx
    .endw
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSetImage
; Purpose:    Event procedure for BM_SETIMAGE message.
; Arguments:  Arg1: First message parameter, IMAGE_ICON.
;             Arg2: Second message parameter, icon HANDLE.
; Return:     xax = Previous icon HANDLE.

Method NeoButton.OnSetImage, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  .if DWORD ptr wParam == IMAGE_ICON
    mov xbx, [xsi].hImage
    OCall xsi.SetImage, lParam
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.OnSetStyle
; Purpose:    Event procedure for BM_SETSTYLE message. Dialogs move the default button with it.
; Arguments:  Arg1: First message parameter, new style.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoButton.OnSetStyle, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax & (BS_TYPEMASK and not BS_DEFPUSHBUTTON)      ;Another kind of button
    and eax, BS_TYPEMASK
    and [xsi].dStyle, not BS_TYPEMASK
    or [xsi].dStyle, eax
  .else
    BitUpdate eax & BS_DEFPUSHBUTTON, [xsi].dStyle, BS_DEFPUSHBUTTON
  .endif
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.Paint
; Purpose:    Paint the button.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoButton.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dClrFace:DWORD, dClrText:DWORD, dClrBorder:DWORD, dDefault:DWORD
  local dFaceColor:COLORREF
  local dLine:DWORD, dBarWidth:DWORD, Bar:RECT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))

  OCall [xsi].pTheme::NeoTheme.GetFocusMark
  .if eax != NFM_DOTS || ([xsi].dStyle & BS_FLAT)
    OCall xsi.PaintFocus, xbx
  .endif
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.Scale, -NEO_BTN_RING
  mov ebx, eax
  GrowRect Rct, ebx

  ;Colors of the state
  xor edi, edi                                          ;edi != 0 => default button
  OCall xsi.GetKind
  .if eax < BS_CHECKBOX || eax >= NBS_SPLITBUTTON
    and eax, BS_DEFPUSHBUTTON
    mov edi, eax
  .endif
  mov dDefault, edi
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
    xor edi, edi                                        ;A default button only has a black frame
  .endif
  m2z dBarWidth
  mov dLine, 1
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrFace, NTC_FACE_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    .ifBitSet [xsi].dStyle, BS_FLAT
      m2m dClrFace, [xsi].dBackColor, eax
      m2m dClrBorder, [xsi].dBackColor, eax
    .endif
  .else
    xor ebx, ebx                                        ;0 = normal, 1 = hot, 2 = pressed
    .if ([xsi].dCtlState & NEOS_KEYPRESSED) || [xsi].dDropped != FALSE
      mov ebx, 2
    .elseif [xsi].dHotPart != NEO_PART_NONE
      mov ebx, 1
      .if [xsi].dPressedPart != NEO_PART_NONE
        mov ebx, 2
      .endif
    .endif
    .if edi != 0
      lea eax, [ebx + NTC_ACCENT]
      mov dClrFace, eax
      mov dClrBorder, eax
      mov dClrText, NTC_ACCENT_TEXT
    .else
      lea eax, [ebx + NTC_BUTTON]
      mov dClrFace, eax
      lea eax, [ebx + NTC_TEXT]
      mov dClrText, eax
      mov dClrBorder, NTC_BORDER
      .if ebx != 0
        mov dClrBorder, NTC_BORDER_HOT
      .endif
      .ifBitSet [xsi].dStyle, BS_FLAT                   ;Navigation entry
        .if ebx == 0
          m2m dClrFace, [xsi].dBackColor, eax
          mov dClrText, NTC_WINDOWTEXT
          .if [xsi].dCheck != BST_UNCHECKED
            mov dClrFace, NTC_FACE_HOT
            mov dClrText, NTC_TEXT_HOT
          .endif
        .endif
        m2m dClrBorder, dClrFace, eax
        .if [xsi].dCheck != BST_UNCHECKED
          mov dBarWidth, NEO_BTN_NAV
        .endif
      .elseif [xsi].dCheck != BST_UNCHECKED             ;On: border and text in the accent color
        mov dClrBorder, NTC_ACCENT
        mov dLine, 2
        .if ebx == 0
          mov dClrFace, NTC_FACE_HOT
          mov dClrText, NTC_TEXT_HOT
        .endif
      .endif
    .endif
  .endif

  ;Border and face
  mov xdx, [xsi].pTheme
  .if dDefault != 0 && ([xdx].$Obj(NeoTheme).dState & NTS_EDGES) && !([xsi].dCtlState & NEOS_DISABLED)
    CloneRect Bar, Rct, xax
    mov ebx, $32($OCall(xsi.Scale, 1))
    GrowRect Bar, ebx
    OCall xsi.GetColor, NTC_FOCUS
    OCall xsi.FillBox, addr Bar, 0, eax
  .endif
  OCall xsi.GetFrameColor, dClrBorder
  OCall xsi.FillBox, addr Rct, dRadius, eax
  OCall xsi.Scale, dLine
  mov dLine, eax
  neg eax
  mov ebx, eax
  GrowRect Rct, ebx
  OCall xsi.GetColor, dClrFace
  mov ebx, dRadius
  sub ebx, dLine
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  mov dFaceColor, eax
  OCall xsi.FillBox, addr Rct, ebx, eax
  .if dDefault != 0
    mov eax, [xsi].dCtlState
    and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
    .if eax == NEOS_FOCUSED
      OCall [xsi].pTheme::NeoTheme.GetFocusMark
      .if eax == NFM_GLOW
        CloneRect Bar, Rct, xax
        mov edi, $32($OCall(xsi.Scale, -1))
        GrowRect Bar, edi
        add ebx, edi
        OCall xsi.GetColor, NTC_ACCENT_TEXT
        OCall [xsi].pTheme::NeoTheme.MixColors, dFaceColor, eax, 160
        OCall xsi.FillBox, addr Bar, ebx, eax
        GrowRect Bar, edi
        add ebx, edi
        .if SDWORD ptr ebx < 0
          xor ebx, ebx
        .endif
        OCall xsi.FillBox, addr Bar, ebx, dFaceColor
      .endif
    .endif
  .endif
  .ifBitClr [xsi].dStyle, BS_FLAT
    mov edi, NEO_EDGE_RAISED
    .if dClrFace == NTC_BUTTON_PRESSED || [xsi].dCheck != BST_UNCHECKED
      mov edi, NEO_EDGE_SUNKEN
    .endif
    OCall xsi.PaintFrameEdge, addr Rct, edi
    CloneRect Bar, Rct, xax
    mov edi, $32($OCall(xsi.Scale, -3))
    GrowRect Bar, edi
    OCall xsi.PaintDots, addr Bar
  .endif

  ;Bar of a navigation entry
  .if dBarWidth != 0
    CloneRect Bar, Rct, xax
    mov eax, Rct.bottom
    sub eax, Rct.top
    shr eax, 2
    add Bar.top, eax
    sub Bar.bottom, eax
    OCall xsi.Scale, dBarWidth
    mov ebx, eax
    add eax, Bar.left
    mov Bar.right, eax
    shr ebx, 1
    OCall xsi.GetColor, NTC_ACCENT
    OCall xsi.FillBox, addr Bar, ebx, eax
  .endif

  mov edi, $32($OCall(xsi.GetColor, dClrText))
  mov ebx, $32($OCall(xsi.GetColor, dClrFace))
  OCall xsi.PaintContent, addr Rct, edi, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.PaintContent
; Purpose:    Paint image, text, second line, badge and arrow.
; Arguments:  Arg1: -> RECT of the face.
;             Arg2: Color of the text.
;             Arg3: Color of the face.
; Return:     Nothing.

Method NeoButton.PaintContent, uses xbx xdi xsi, pRect:PRECT, dClrText:COLORREF, dClrFace:COLORREF
  local Rct:RECT, Part:RECT, ImageSize:POINT, TextSize:POINT, NoteSize:POINT, BadgeSize:POINT
  local dGap:DWORD, dLeft:DWORD, dClrNote:COLORREF, hPrevFont:HFONT, dKind:DWORD, dArrow:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov eax, [xsi].Margin.left
  add Rct.left, eax
  mov eax, [xsi].Margin.top
  add Rct.top, eax
  mov eax, [xsi].Margin.right
  sub Rct.right, eax
  mov eax, [xsi].Margin.bottom
  sub Rct.bottom, eax
  mov dKind, $32($OCall(xsi.GetKind))
  mov dArrow, $32($OCall(xsi.HasArrow))
  OCall xsi.GetImageSize, addr ImageSize

  .if [xsi].pNote == NULL && [xsi].pBadge == NULL && ImageSize.x == 0 && dArrow == 0 && \
      !([xsi].dStyle & BS_LEFT)
    ;Only a text
    OCall xsi.DrawLabel, addr Rct, dClrText, \
                         DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_END_ELLIPSIS
    ExitMethod
  .endif

  mov dGap, $32($OCall(xsi.Scale, NEO_BTN_GAP))
  m2m dClrNote, dClrText, eax
  mov xcx, [xsi].pTheme
  .if !([xcx].$Obj(NeoTheme).dState & NTS_HIGHCONTRAST)
    OCall xsi.MixColor, dClrText, dClrFace
    mov dClrNote, eax
  .endif

  ;Arrow with a line before it
  .if dArrow != 0
    CloneRect Part, Rct, xax
    mov eax, Part.right
    sub eax, dArrow
    mov Part.left, eax
    mov Rct.right, eax
    .if dKind == NBS_SPLITBUTTON || dKind == NBS_SPLITBUTTON + 1
      OCall xsi.MixColor, dClrFace, dClrText            ;3/4 of the face
      mov edi, eax
      OCall xsi.Scale, 1
      mov ecx, Part.left
      add ecx, eax
      mov Part.right, ecx
      OCall xsi.Scale, 5
      add Part.top, eax
      sub Part.bottom, eax
      OCall xsi.FillBox, addr Part, 0, edi
      CloneRect Part, RECT ptr [xbx], xax
      m2m Part.left, Rct.right, eax
    .endif
    OCall xsi.DrawArrow, addr Part, NEO_ARROW_DOWN, dClrText
  .endif

  ;Sizes
  OCall xsi.GetLabelSize, addr TextSize
  invoke MemZero, addr NoteSize, sizeof(POINT)
  invoke MemZero, addr BadgeSize, sizeof(POINT)
  .if [xsi].pNote != NULL
    OCall xsi.GetNoteSize, [xsi].pNote, addr NoteSize
    mov eax, NoteSize.x
    .if SDWORD ptr eax > TextSize.x
      mov TextSize.x, eax                               ;Width of the longer line
    .endif
  .endif
  .if [xsi].pBadge != NULL
    OCall xsi.GetNoteSize, [xsi].pBadge, addr BadgeSize
    OCall xsi.Scale, 2*NEO_BTN_BADGE
    add BadgeSize.x, eax
    OCall xsi.Scale, 2
    add BadgeSize.y, eax
    mov eax, BadgeSize.y
    .if SDWORD ptr eax > BadgeSize.x
      mov BadgeSize.x, eax                              ;Not narrower than a circle
    .endif
  .endif

  ;Left side of image and text
  OCall xsi.Scale, NEO_BTN_PADDING
  mov dLeft, eax
  .if [xsi].dStyle & BS_FLAT
    OCall xsi.Scale, NEO_BTN_NAV + NEO_BTN_GAP
    mov dLeft, eax
  .endif
  mov eax, Rct.left
  add eax, dLeft
  mov edi, eax                                          ;edi = position
  .if !([xsi].dStyle & BS_LEFT) && dKind != NBS_COMMANDLINK && dKind != NBS_COMMANDLINK + 1
    mov eax, Rct.right
    sub eax, Rct.left
    sub eax, TextSize.x
    .if ImageSize.x != 0
      sub eax, ImageSize.x
      sub eax, dGap
    .endif
    .if BadgeSize.x != 0
      sub eax, BadgeSize.x
      sub eax, dGap
    .endif
    sar eax, 1
    add eax, Rct.left
    mov ecx, Rct.left
    add ecx, dGap
    sMax eax, ecx, edi                                  ;Not outside of the button
  .endif

  ;Image
  .if ImageSize.x != 0
    mov Part.left, edi
    mov eax, edi
    add eax, ImageSize.x
    mov Part.right, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, ImageSize.y
    sar eax, 1
    mov Part.top, eax
    add eax, ImageSize.y
    mov Part.bottom, eax
    .if [xsi].hImage != 0
      invoke GdiFlush
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        invoke DrawState, [xsi].Canvas.hDC, 0, NULL, [xsi].hImage, 0, Part.left, Part.top, \
                          ImageSize.x, ImageSize.y, DST_ICON or DSS_DISABLED
      .else
        invoke DrawIconEx, [xsi].Canvas.hDC, Part.left, Part.top, [xsi].hImage, \
                           ImageSize.x, ImageSize.y, 0, 0, DI_NORMAL
      .endif
      invoke GdiFlush
    .else
      OCall xsi.DrawArrow, addr Part, NEO_ARROW_RIGHT, dClrText
    .endif
    mov eax, ImageSize.x
    add edi, eax
    add edi, dGap
  .endif

  ;Badge: behind the text, or at the right side if the text is at the left side
  .if BadgeSize.x != 0
    mov eax, edi
    add eax, TextSize.x
    add eax, dGap
    mov ecx, Rct.right
    sub ecx, dGap
    sub ecx, BadgeSize.x
    .if ([xsi].dStyle & BS_LEFT) || SDWORD ptr eax > ecx
      mov eax, ecx
    .endif
    mov Part.left, eax
    sub eax, dGap
    mov Rct.right, eax                                  ;End of the text
    mov eax, Part.left
    add eax, BadgeSize.x
    mov Part.right, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, BadgeSize.y
    sar eax, 1
    mov Part.top, eax
    add eax, BadgeSize.y
    mov Part.bottom, eax
    mov ebx, BadgeSize.y
    shr ebx, 1
    OCall xsi.FillBox, addr Part, ebx, dClrText
    OCall xsi.GetNoteFont
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dClrFace
    invoke DrawText, [xsi].Canvas.hDC, [xsi].pBadge, -1, addr Part, \
                     DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush
  .elseif dArrow == 0
    mov eax, dGap
    sub Rct.right, eax
  .endif

  ;Text and second line
  mov Rct.left, edi
  .if [xsi].pNote == NULL
    OCall xsi.DrawLabel, addr Rct, dClrText, DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_END_ELLIPSIS
  .else
    OCall xsi.Scale, NEO_BTN_NOTE
    mov edi, eax                                        ;edi = space between the lines
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, TextSize.y
    sub eax, NoteSize.y
    sub eax, edi
    sar eax, 1
    mov Rct.top, eax
    OCall xsi.DrawLabel, addr Rct, dClrText, DT_LEFT or DT_SINGLELINE or DT_END_ELLIPSIS
    mov eax, TextSize.y
    add eax, edi
    add Rct.top, eax
    OCall xsi.GetNoteFont
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dClrNote
    invoke DrawText, [xsi].Canvas.hDC, [xsi].pNote, -1, addr Rct, \
                     DT_LEFT or DT_SINGLELINE or DT_END_ELLIPSIS or DT_NOPREFIX
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.PartAt
; Purpose:    Return which part of the button is at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_BTN_PART_xxx or NEO_PART_NONE.

Method NeoButton.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  ACall xsi.PartAt, sdX, sdY
  mov ebx, eax
  .if ebx != NEO_PART_NONE
    OCall xsi.GetKind
    .if eax == NBS_SPLITBUTTON || eax == NBS_SPLITBUTTON + 1
      invoke GetClientRect, [xsi].hWnd, addr Rct
      OCall xsi.Scale, NEO_BTN_RING
      sub Rct.right, eax
      OCall xsi.HasArrow
      mov ecx, Rct.right
      sub ecx, eax
      .if sdX >= ecx
        mov ebx, NEO_BTN_PART_ARROW
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.PartPress
; Purpose:    The button was pressed. A menu opens at once.
; Arguments:  Arg1: Part.
;             Arg2: X position.
;             Arg3: Y position.
; Return:     Nothing.

Method NeoButton.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.GetKind
  .if (eax == NBS_SPLITBUTTON || eax == NBS_SPLITBUTTON + 1)
    mov eax, FALSE
    .if dPart == NEO_BTN_PART_ARROW
      inc eax
    .endif
  .else
    mov eax, FALSE
    .if [xsi].hMenu != 0
      inc eax
    .endif
  .endif
  .if eax != FALSE
    invoke ReleaseCapture
    invoke GetTickCount
    sub eax, [xsi].dDropTime
    .if eax > NEO_BTN_REOPEN                            ;Otherwise this click has closed the menu
      OCall xsi.DropDown                                ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.PartRelease
; Purpose:    The button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over the button.
; Return:     Nothing.

Method NeoButton.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dInside != FALSE
    OCall xsi.GetKind
    .if dPart == NEO_BTN_PART_ARROW || \
        ([xsi].hMenu != 0 && eax != NBS_SPLITBUTTON && eax != NBS_SPLITBUTTON + 1)
      OCall xsi.DropDown                                ;With the keyboard or a click message
    .else
      OCall xsi.SendCommand, BN_CLICKED
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SendCommand
; Purpose:    Send a WM_COMMAND notification to the parent. A click changes the state before.
; Arguments:  Arg1: Notification code.
; Return:     Nothing.

Method NeoButton.SendCommand, uses xbx xdi xsi, dCode:DWORD
  SetObject xsi
  .if dCode == BN_CLICKED
    OCall xsi.GetKind
    .if eax == BS_AUTOCHECKBOX
      xor eax, eax
      .if [xsi].dCheck == BST_UNCHECKED
        inc eax                                         ;BST_CHECKED
      .endif
      OCall xsi.SetCheck, eax
    .elseif eax == BS_AUTO3STATE
      mov eax, [xsi].dCheck
      inc eax
      .if eax > BST_INDETERMINATE
        xor eax, eax
      .endif
      OCall xsi.SetCheck, eax
    .elseif eax == BS_AUTORADIOBUTTON
      .if [xsi].dCheck != BST_UNCHECKED
        ExitMethod                                      ;No change
      .endif
      ;Clear the other radio buttons of the group
      mov xdi, $invoke(GetParent, [xsi].hWnd)
      mov xbx, [xsi].hWnd
      .while TRUE
        invoke GetNextDlgGroupItem, xdi, xbx, FALSE
        .break .if xax == 0 || xax == xbx || xax == [xsi].hWnd
        mov xbx, xax
        invoke SendMessage, xbx, WM_GETDLGCODE, 0, 0
        .if eax & DLGC_RADIOBUTTON
          invoke SendMessage, xbx, BM_SETCHECK, BST_UNCHECKED, 0
        .endif
      .endw
      OCall xsi.SetCheck, BST_CHECKED
    .endif
  .endif
  ACall xsi.SendCommand, dCode                          ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SetBadge
; Purpose:    Show a short text in a small box behind the text.
; Arguments:  Arg1: -> Text or NULL. It is copied.
; Return:     Nothing.

Method NeoButton.SetBadge, uses xsi, pText:PSTRING
  SetObject xsi
  .if [xsi].pBadge != NULL
    invoke StrDispose, [xsi].pBadge
    m2z [xsi].pBadge
  .endif
  mov xax, pText
  .if xax != NULL && CHR ptr [xax] != 0
    mov [xsi].pBadge, $invoke(StrNew, xax)
  .endif
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SetCheck
; Purpose:    Set the state. The parent is not notified. In a group, the button that is on is the tab
;             stop.
; Arguments:  Arg1: BST_UNCHECKED, BST_CHECKED or BST_INDETERMINATE.
; Return:     Nothing.

Method NeoButton.SetCheck, uses xsi, dState:DWORD
  SetObject xsi
  mov eax, dState
  .if eax != [xsi].dCheck
    mov [xsi].dCheck, eax
    OCall xsi.Invalidate
    OCall xsi.NotifyAccess
  .endif
  OCall xsi.IsRadio
  .if eax != FALSE
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .if [xsi].dCheck != BST_UNCHECKED
      or eax, WS_TABSTOP
    .else
      and eax, not WS_TABSTOP
    .endif
    invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SetImage
; Purpose:    Show an icon beside the text.
; Arguments:  Arg1: Icon HANDLE or 0. It belongs to the caller.
; Return:     Nothing.

Method NeoButton.SetImage,, hIcon:HICON
  SetObject xcx
  m2m [xcx].hImage, hIcon, xax
  OCall xcx.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SetMenu
; Purpose:    Give the button a menu.
; Arguments:  Arg1: Menu HANDLE of a popup menu or 0. It belongs to the caller.
; Return:     Nothing.

Method NeoButton.SetMenu,, hNewMenu:HMENU
  SetObject xcx
  m2m [xcx].hMenu, hNewMenu, xax
  OCall xcx.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.SetNote
; Purpose:    Show a second, smaller line below the text.
; Arguments:  Arg1: -> Text or NULL. It is copied.
; Return:     Nothing.

Method NeoButton.SetNote, uses xsi, pText:PSTRING
  SetObject xsi
  .if [xsi].pNote != NULL
    invoke StrDispose, [xsi].pNote
    m2z [xsi].pNote
  .endif
  mov xax, pText
  .if xax != NULL && CHR ptr [xax] != 0
    mov [xsi].pNote, $invoke(StrNew, xax)
  .endif
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoButton.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoButtonClass, $MethodAddr(NeoButton.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoButton.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoButton.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoButtonID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
