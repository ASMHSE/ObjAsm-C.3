; ==================================================================================================
; Title:      NeoStatusBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoStatusBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoStatusBarClass, "OAC_NeoStatusBar"
else
  externdef szNeoStatusBarClass:CHR                         ;Defined in the object library
endif

DEF_NEOSTATUSBAR      textequ <DEF_NEOCONTROL>

NEO_STATUS_PARTS      equ   256                         ;Largest number of parts
NEO_STATUS_TEXT       equ   512                         ;Longest text that is painted
NEO_STATUS_GRIP       equ   10000h                      ;Part of the control: size grip

NEO_STATUS_PART struct
  xData       XWORD     ?                               ;Value of the application, SBT_OWNERDRAW
  pText       PSTRING   ?                               ;NULL or copy
  pTip        PSTRING   ?                               ;NULL or copy
  hIcon       HICON     ?
  sdRight     SDWORD    ?                               ;Right border, -1 = up to the end
  dStyle      DWORD     ?                               ;SBT_xxx
NEO_STATUS_PART ends
PNEO_STATUS_PART typedef ptr NEO_STATUS_PART

; --------------------------------------------------------------------------------------------------
; Object:     NeoStatusBar
; Purpose:    Implement a status bar with parts.
; Notes:      - Messages, notifications and styles like the status bar of Windows, msctls_statusbar32: SB_xxx,
;               SBT_xxx, SBARS_SIZEGRIP, NM_CLICK, NM_DBLCLK, NM_RCLICK, SBN_SIMPLEMODECHANGE.
;             - A tab character in a text centers what follows, two of them move it to the right side.
;             - SBT_OWNERDRAW sends WM_DRAWITEM to the parent. The background is already painted.
;             - A tip (SB_SETTIPTEXT) is always shown, SBARS_TOOLTIPS is not needed.
;             - The bar is at the bottom of the window. See NeoBar for the place.
;             - Dialog resource: CONTROL "Ready", ID, "OAC_NeoStatusBar", SBARS_SIZEGRIP, 0, 0, 0, 0

Object NeoStatusBar, NeoStatusBarID, NeoBar
  VirtualMethod     GetPart,          DWORD
  VirtualMethod     GetPartRect,      DWORD, PRECT
  VirtualMethod     SetPartText,      DWORD, POINTER, DWORD
  VirtualMethod     SetTip,           DWORD, PSTRING
  VirtualMethod     FreePart,         PNEO_STATUS_PART
  VirtualMethod     SetCount,         DWORD
  VirtualMethod     HasGrip
  VirtualMethod     GetGripRect,      PRECT
  RedefineMethod    Done
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    IsSizable
  RedefineMethod    Arrange
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  VirtualMethod     GetItemSpec,      DWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    RightClick,       LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintPart,        DWORD
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnSetText,        WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetText,      WM_GETTEXT
  VirtualEvent      OnGetTextLen,   WM_GETTEXTLENGTH
  VirtualEvent      OnSetPartText,  SB_SETTEXT
  VirtualEvent      OnGetPartText,  SB_GETTEXT
  VirtualEvent      OnGetPartLen,   SB_GETTEXTLENGTH
  VirtualEvent      OnSetParts,     SB_SETPARTS
  VirtualEvent      OnGetParts,     SB_GETPARTS
  VirtualEvent      OnGetBorders,   SB_GETBORDERS
  VirtualEvent      OnSetMinHeight, SB_SETMINHEIGHT
  VirtualEvent      OnSimple,       SB_SIMPLE
  VirtualEvent      OnIsSimple,     SB_ISSIMPLE
  VirtualEvent      OnGetPartRect,  SB_GETRECT
  VirtualEvent      OnSetPartIcon,  SB_SETICON
  VirtualEvent      OnGetPartIcon,  SB_GETICON
  VirtualEvent      OnSetTip,       SB_SETTIPTEXT
  VirtualEvent      OnGetTip,       SB_GETTIPTEXT
  VirtualEvent      OnSetBkColor,   SB_SETBKCOLOR
  VirtualEvent      OnSetCursor,    WM_SETCURSOR

  Embed             Parts,          DataCollection      ;NEO_STATUS_PART
  DefineVariable    SimplePart,     NEO_STATUS_PART,{}      ;SB_SIMPLEID
  DefineVariable    dSimple,        DWORD,      FALSE   ;SB_SIMPLE
  DefineVariable    dMinHeight,     DWORD,      0
  DefineVariable    dClrBack,       COLORREF,   CLR_NONE;CLR_NONE = color of the theme
  DefineVariable    dPressPos,      DWORD,      0       ;Position of the last click
  DefineVariable    xClickPos,      XWORD,      0

  RedefineVariable  dDefDock,       CCS_BOTTOM

  RedefineVariable  pClassName,     offset szNeoStatusBarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_STATUS_MOUSE      equ   24                          ;Smallest height at 96 DPI
NEO_STATUS_TOUCH      equ   32
NEO_STATUS_GRIPSIZE   equ   18

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.Arrange
; Purpose:    Give the places of the parts to the tooltip and move the size grip to the corner.
; Arguments:  None.
; Return:     Nothing.

Method NeoStatusBar.Arrange, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Parts.dCount
    OCall xsi.GetPart, ebx
    mov xdi, [xax].NEO_STATUS_PART.pTip
    .if xdi != NULL || [xsi].dTipReady != FALSE
      OCall xsi.GetTip
      OCall [xsi].Tip::NeoTooltip.DelTip, [xsi].hWnd, xbx
      .if xdi != NULL && [xsi].dSimple == FALSE
        OCall xsi.GetPartRect, ebx, addr Rct
        OCall [xsi].Tip::NeoTooltip.AddRectTip, [xsi].hWnd, addr Rct, ebx, xdi
      .endif
    .endif
    inc ebx
  .endw
  .ifBitSet [xsi].dStyle, SBARS_SIZEGRIP
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .if !(eax & WS_CLIPCHILDREN)
      or eax, WS_CLIPCHILDREN
      invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
    .endif
    OCall xsi.PlaceGripper, TRUE, [xsi].dClrBack        ;CLR_NONE = CLR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoStatusBar.Done, uses xsi
  SetObject xsi
  OCall xsi.SetCount, 0
  OCall xsi.FreePart, addr [xsi].SimplePart
  OCall [xsi].Parts::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.FreePart
; Purpose:    Free the texts of a part.
; Arguments:  Arg1: -> NEO_STATUS_PART.
; Return:     Nothing.

Method NeoStatusBar.FreePart, uses xbx, pPart:PNEO_STATUS_PART
  mov xbx, pPart
  .if [xbx].NEO_STATUS_PART.pText != NULL
    invoke StrDispose, [xbx].NEO_STATUS_PART.pText
    m2z [xbx].NEO_STATUS_PART.pText
  .endif
  .if [xbx].NEO_STATUS_PART.pTip != NULL
    invoke StrDispose, [xbx].NEO_STATUS_PART.pTip
    m2z [xbx].NEO_STATUS_PART.pTip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetAccess
; Purpose:    Describe the control or a part for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoStatusBar.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov edi, [xsi].Parts.dCount
  .if [xsi].dSimple != FALSE
    mov edi, 1
  .endif
  mov [xbx].dParts, edi
  mov edi, [xbx].dPart
  .if edi == 0
    mov [xbx].dType, UIA_StatusBarControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_HORIZONTAL or NAF_NAME
  .else
    dec edi
    .if [xsi].dSimple != FALSE
      mov edi, SB_SIMPLEID
    .endif
    mov [xbx].dType, UIA_TextControlTypeId
    OCall xsi.GetPartRect, edi, addr [xbx].Bounds
    OCall xsi.GetPart, edi
    .if xax != NULL
      mov xdi, [xax].NEO_STATUS_PART.pText
      .if xdi == NULL                                   ;Only an icon
        mov xdi, [xax].NEO_STATUS_PART.pTip
      .endif
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetGripRect
; Purpose:    Return the area of the size grip.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoStatusBar.GetGripRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.Scale, NEO_STATUS_GRIPSIZE
  mov ecx, [xbx].RECT.right
  sub ecx, eax
  mov [xbx].RECT.left, ecx
  mov ecx, [xbx].RECT.bottom
  sub ecx, eax
  sMax ecx, 0, ecx
  mov [xbx].RECT.top, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetIdealSize
; Purpose:    Return the best size of the bar.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoStatusBar.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NEO_STATUS_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_STATUS_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 6
  add eax, TM.tmHeight
  uMax eax, ebx, eax
  mov ecx, [xsi].dMinHeight
  add ecx, 2
  uMax eax, ecx, eax
  mov xcx, pSize
  mov [xcx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetItemSpec
; Purpose:    Return the number of a part for a notification.
; Arguments:  Arg1: Part of the control.
; Return:     xax = Number.

Method NeoStatusBar.GetItemSpec,, dPart:DWORD
  SetObject xcx
  mov eax, dPart
  .if [xcx].dSimple != FALSE
    mov eax, SB_SIMPLEID
  .elseif eax > NEO_STATUS_PARTS || eax == 0
    mov xax, -2                                         ;The size grip or nothing
  .else
    dec eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetPart
; Purpose:    Return a part.
; Arguments:  Arg1: Index of the part, SB_SIMPLEID = text of the simple mode.
; Return:     xax -> NEO_STATUS_PART or NULL.

Method NeoStatusBar.GetPart,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  .if edx == SB_SIMPLEID
    lea xax, [xcx].SimplePart
  .else
    xor eax, eax
    .if edx < [xcx].Parts.dCount
      OCall [xcx].Parts::DataCollection.ItemAt, edx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.GetPartRect
; Purpose:    Return the area of a part.
; Arguments:  Arg1: Index of the part, SB_SIMPLEID = text of the simple mode.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the index is right.

Method NeoStatusBar.GetPartRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov [xbx].RECT.top, 2                                 ;See OnGetBorders
  .if dIndex == SB_SIMPLEID
    mov eax, TRUE
  .else
    OCall xsi.GetPart, dIndex
    .if xax != NULL
      mov edi, [xax].NEO_STATUS_PART.sdRight
      .if edi != -1
        mov [xbx].RECT.right, edi
      .endif
      mov eax, dIndex
      .if eax != 0
        dec eax
        OCall xsi.GetPart, eax
        mov eax, [xax].NEO_STATUS_PART.sdRight
        add eax, 2
        mov [xbx].RECT.left, eax
      .endif
      mov eax, [xbx].RECT.left
      sMax eax, [xbx].RECT.right, eax
      mov [xbx].RECT.right, eax
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.IsSizable
; Purpose:    Find out if the main window of the bar can be resized now.
; Arguments:  None.
; Return:     eax = TRUE if it can.

Method NeoStatusBar.IsSizable
  SetObject xcx
  invoke GetAncestor, [xcx].hWnd, GA_ROOT
  mov xcx, xax
  invoke GetWindowLongPtr, xcx, GWL_STYLE
  .if (eax & WS_THICKFRAME) && !(eax & (WS_MAXIMIZE or WS_MINIMIZE))
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.HasGrip
; Purpose:    Find out if the bar has to paint a visible size grip. It has none if there is a NeoGripper.
; Arguments:  None.
; Return:     eax = TRUE if it is visible.

Method NeoStatusBar.HasGrip, uses xsi
  SetObject xsi
  .if ([xsi].dStyle & SBARS_SIZEGRIP) && ([xsi].hNeoGrip == 0 || [xsi].hNeoGrip == -1)
    OCall xsi.IsSizable
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoStatusBar.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Parts::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  OCall xsi.SetCount, 1
  ACall xsi.OnCreate, wParam, lParam
  mov xcx, lParam
  .if [xcx].CREATESTRUCT.lpszName != NULL
    mov xax, [xcx].CREATESTRUCT.lpszName
    OCall xsi.SetPartText, 0, xax, 0
  .endif
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetBorders
; Purpose:    Event procedure for SB_GETBORDERS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoStatusBar.OnGetBorders,, wParam:WPARAM, lParam:LPARAM
  mov xdx, lParam
  m2z DWORD ptr [xdx]                                   ;Left
  mov DWORD ptr [xdx + 4], 2                            ;Top
  mov DWORD ptr [xdx + 8], 2                            ;Between the parts
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetPartIcon
; Purpose:    Event procedure for SB_GETICON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Icon HANDLE or zero.

Method NeoStatusBar.OnGetPartIcon,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax == -1
    mov eax, SB_SIMPLEID
  .endif
  OCall xcx.GetPart, eax
  .if xax != NULL
    mov xax, [xax].NEO_STATUS_PART.hIcon
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetPartLen
; Purpose:    Event procedure for SB_GETTEXTLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters and SBT_xxx shifted by 16 bits.

Method NeoStatusBar.OnGetPartLen, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx edx, BYTE ptr wParam
  OCall xsi.GetPart, edx
  .if xax != NULL
    mov xbx, xax
    xor eax, eax
    .if [xbx].NEO_STATUS_PART.pText != NULL
      invoke StrLength, [xbx].NEO_STATUS_PART.pText
      and eax, 0FFFFh
    .endif
    mov ecx, [xbx].NEO_STATUS_PART.dStyle
    shl ecx, 16
    or eax, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetPartRect
; Purpose:    Event procedure for SB_GETRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoStatusBar.OnGetPartRect,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetPartRect, DWORD ptr wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetPartText
; Purpose:    Event procedure for SB_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters and SBT_xxx shifted by 16 bits.

Method NeoStatusBar.OnGetPartText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdi, lParam
  movzx ebx, BYTE ptr wParam
  OCall xsi.GetPart, ebx
  .if xax != NULL
    mov xbx, xax
    .ifBitSet [xbx].NEO_STATUS_PART.dStyle, SBT_OWNERDRAW
      mov xax, [xbx].NEO_STATUS_PART.xData
    .else
      .if xdi != NULL
        mov CHR ptr [xdi], 0
        .if [xbx].NEO_STATUS_PART.pText != NULL
          invoke StrCopy, xdi, [xbx].NEO_STATUS_PART.pText
        .endif
      .endif
      OCall xsi.OnGetPartLen, wParam, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetParts
; Purpose:    Event procedure for SB_GETPARTS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of parts.

Method NeoStatusBar.OnGetParts, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdi, lParam
  .if xdi != NULL
    xor ebx, ebx
    .while ebx < DWORD ptr wParam && ebx < [xsi].Parts.dCount
      OCall xsi.GetPart, ebx
      mov ecx, [xax].NEO_STATUS_PART.sdRight
      mov [xdi + sizeof(DWORD)*xbx], ecx
      inc ebx
    .endw
  .endif
  mov eax, [xsi].Parts.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetText
; Purpose:    Event procedure for WM_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoStatusBar.OnGetText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xsi
  mov xbx, lParam
  .if wParam != 0 && xbx != NULL
    mov CHR ptr [xbx], 0
    OCall xsi.GetPart, 0
    .if xax != NULL
      mov xdi, [xax].NEO_STATUS_PART.pText
      .if xdi != NULL
        mov ecx, DWORD ptr wParam
        dec ecx
        mov dLength, ecx
        invoke StrCCopy, xbx, xdi, dLength
        invoke StrLength, xbx
        ExitMethod
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetTextLen
; Purpose:    Event procedure for WM_GETTEXTLENGTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of characters.

Method NeoStatusBar.OnGetTextLen,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnGetPartLen, 0, 0
  and eax, 0FFFFh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnGetTip
; Purpose:    Event procedure for SB_GETTIPTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoStatusBar.OnGetTip, uses xbx, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xcx
  mov xbx, lParam
  mov CHR ptr [xbx], 0
  mov eax, DWORD ptr wParam
  shr eax, 16
  mov dLength, eax
  movzx edx, WORD ptr wParam
  OCall xcx.GetPart, edx
  .if xax != NULL && dLength != 0
    mov xcx, [xax].NEO_STATUS_PART.pTip
    .if xcx != NULL
      dec dLength
      mov xax, xcx
      invoke StrCCopy, xbx, xax, dLength
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnIsSimple
; Purpose:    Event procedure for SB_ISSIMPLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoStatusBar.OnIsSimple,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dSimple
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetBkColor
; Purpose:    Event procedure for SB_SETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoStatusBar.OnSetBkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrBack
  mov eax, DWORD ptr lParam
  .if eax == 0FF000000h                                 ;CLR_DEFAULT
    mov eax, CLR_NONE
  .endif
  mov [xsi].dClrBack, eax
  OCall xsi.Arrange
  OCall xsi.Invalidate
  .if ebx == CLR_NONE
    mov ebx, 0FF000000h
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoStatusBar.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if lParam.DOUBLEWORD.LoWrd == HTCLIENT
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax == NEO_STATUS_GRIP
      invoke LoadCursor, 0, IDC_SIZENWSE
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetMinHeight
; Purpose:    Event procedure for SB_SETMINHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoStatusBar.OnSetMinHeight, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dMinHeight, DWORD ptr wParam, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetPartIcon
; Purpose:    Event procedure for SB_SETICON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoStatusBar.OnSetPartIcon, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == -1
    mov eax, SB_SIMPLEID
  .endif
  OCall xsi.GetPart, eax
  .if xax != NULL
    m2m [xax].NEO_STATUS_PART.hIcon, lParam, xcx
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetPartText
; Purpose:    Event procedure for SB_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoStatusBar.OnSetPartText,, wParam:WPARAM, lParam:LPARAM
  local dPartStyle:DWORD

  SetObject xcx
  movzx eax, BYTE ptr wParam
  mov edx, DWORD ptr wParam
  and edx, 0FF00h
  mov dPartStyle, edx
  mov edx, eax
  OCall xcx.SetPartText, edx, lParam, dPartStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetParts
; Purpose:    Event procedure for SB_SETPARTS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoStatusBar.OnSetParts, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  mov xdi, lParam
  .if eax == 0 || eax > NEO_STATUS_PARTS || xdi == NULL
    xor eax, eax
  .else
    OCall xsi.SetCount, DWORD ptr wParam
    xor ebx, ebx
    .while ebx < [xsi].Parts.dCount
      OCall xsi.GetPart, ebx
      mov ecx, [xdi + sizeof(DWORD)*xbx]
      mov [xax].NEO_STATUS_PART.sdRight, ecx
      inc ebx
    .endw
    OCall xsi.Arrange
    OCall xsi.Invalidate
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message. It is the text of the first part.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoStatusBar.OnSetText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetPartText, 0, lParam, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSetTip
; Purpose:    Event procedure for SB_SETTIPTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoStatusBar.OnSetTip,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetTip, DWORD ptr wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.OnSimple
; Purpose:    Event procedure for SB_SIMPLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoStatusBar.OnSimple, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  .if wParam != 0
    inc ebx
  .endif
  .if ebx != [xsi].dSimple
    mov [xsi].dSimple, ebx
    OCall xsi.Arrange
    OCall xsi.Invalidate
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    OCall xsi.SendNotify, NULL, SBN_SIMPLEMODECHANGE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoStatusBar.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, sdPixel:SDWORD, Grip:RECT

  SetObject xsi
  mov xbx, pRect
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  .if [xsi].dClrBack != CLR_NONE
    OCall xsi.FillBox, xbx, 0, [xsi].dClrBack
  .endif
  ;Line to the content
  CloneRect Rct, RECT ptr [xbx], xax
  mov eax, Rct.top
  add eax, sdPixel
  mov Rct.bottom, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  .if [xsi].dSimple != FALSE
    OCall xsi.PaintPart, SB_SIMPLEID
  .else
    xor edi, edi
    .while edi < [xsi].Parts.dCount
      OCall xsi.PaintPart, edi
      inc edi
    .endw
  .endif
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush

  OCall xsi.HasGrip
  .if eax != FALSE
    OCall xsi.GetGripRect, addr Grip
    OCall xsi.PaintGrip, addr Grip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.PaintPart
; Purpose:    Paint a part.
; Arguments:  Arg1: Index of the part, SB_SIMPLEID = text of the simple mode.
; Return:     Nothing.

Method NeoStatusBar.PaintPart, uses xbx xdi xsi, dIndex:DWORD
  local Rct:RECT, Box:RECT, cText[NEO_STATUS_TEXT]:CHR, Draw:DRAWITEMSTRUCT, dAlign:DWORD
  local sdY:SDWORD, dIconSize:DWORD, hParentWnd:HWND, dMore:DWORD, dFlags:DWORD, dNoTabs:DWORD

  SetObject xsi
  OCall xsi.GetPart, dIndex
  mov xbx, xax
  assume xbx:ptr NEO_STATUS_PART
  OCall xsi.GetPartRect, dIndex, addr Rct
  mov eax, Rct.right
  .if SDWORD ptr eax > Rct.left
    .ifBitSet [xbx].dStyle, SBT_POPOUT
      CloneRect Box, Rct, xax
      invoke GdiFlush
      mov edi, $32($OCall(xsi.Scale, 2))
      add Box.top, edi
      sub Box.bottom, edi
      add Box.left, edi
      sub Box.right, edi
      mov dAlign, $32($OCall(xsi.GetColor, NTC_FACE_PRESSED))
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
      OCall xsi.FillBox, addr Box, edi, dAlign
    .elseif !([xbx].dStyle & SBT_NOBORDERS) && dIndex != SB_SIMPLEID
      ;Line to the next part
      mov eax, dIndex
      inc eax
      .if eax < [xsi].Parts.dCount
        invoke GdiFlush
        CloneRect Box, Rct, xax
        OCall xsi.Scale, 1
        mov ecx, Box.right
        mov Box.left, ecx
        add Box.right, eax
        mov edi, $32($OCall(xsi.Scale, 4))
        add Box.top, edi
        sub Box.bottom, edi
        OCall xsi.GetColor, NTC_BORDER_DISABLED
        OCall xsi.FillBox, addr Box, 0, eax
      .endif
    .endif

    mov eax, NTC_TEXT
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov eax, NTC_TEXT_DISABLED
    .endif
    mov dAlign, $32($OCall(xsi.GetColor, eax))
    invoke SetTextColor, [xsi].Canvas.hDC, dAlign

    .ifBitSet [xbx].dStyle, SBT_OWNERDRAW
      invoke GdiFlush
      invoke MemZero, addr Draw, sizeof(DRAWITEMSTRUCT)
      invoke GetWindowLongPtr, [xsi].hWnd, GWL_ID
      mov Draw.CtlID, eax
      m2m Draw.itemID, dIndex, eax
      mov Draw.itemAction, ODA_DRAWENTIRE
      m2m Draw.hwndItem, [xsi].hWnd, xax
      m2m Draw.hDC, [xsi].Canvas.hDC, xax
      CloneRect Draw.rcItem, Rct, xax
      m2m Draw.itemData, [xbx].xData, xax
      mov hParentWnd, $invoke(GetParent, [xsi].hWnd)
      invoke SendMessage, hParentWnd, WM_DRAWITEM, Draw.CtlID, addr Draw
      invoke GdiFlush
    .else
      OCall xsi.Scale, 6
      add Rct.left, eax
      sub Rct.right, eax
      .if [xbx].hIcon != 0
        mov dIconSize, $32($OCall(xsi.Scale, 16))
        mov eax, Rct.top
        add eax, Rct.bottom
        sub eax, dIconSize
        sar eax, 1
        mov sdY, eax
        invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, sdY, [xbx].hIcon, dIconSize, dIconSize, \
                           0, 0, DI_NORMAL
        OCall xsi.Scale, 6
        add eax, dIconSize
        add Rct.left, eax
      .endif
      .if [xbx].pText != NULL
        mov eax, [xbx].dStyle
        and eax, SBT_NOTABPARSING
        mov dNoTabs, eax
        invoke StrCCopy, addr cText, [xbx].pText, NEO_STATUS_TEXT - 1
        ;A tab character centers the text behind it, the second one moves it to the right side
        mov dAlign, DT_LEFT
        lea xbx, cText
        assume xbx:NOTHING
        .repeat
          mov xdi, xbx
          .while TRUE
            movzx eax, CHR ptr [xdi]
            .break .if eax == 0
            .break .if eax == 9 && dAlign != DT_RIGHT && dNoTabs == 0
            add xdi, sizeof(CHR)
          .endw
          movzx eax, CHR ptr [xdi]
          mov dMore, eax
          mov CHR ptr [xdi], 0
          .if CHR ptr [xbx] != 0
            mov eax, dAlign
            or eax, DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
            mov dFlags, eax
            invoke DrawText, [xsi].Canvas.hDC, xbx, -1, addr Rct, dFlags
          .endif
          lea xbx, [xdi + sizeof(CHR)]
          mov eax, DT_CENTER
          .if dAlign == DT_CENTER
            mov eax, DT_RIGHT
          .endif
          mov dAlign, eax
        .until dMore == 0
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part, NEO_STATUS_GRIP or NEO_PART_NONE.

Method NeoStatusBar.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.HasGrip
  .if eax != FALSE
    OCall xsi.GetGripRect, addr Rct
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
        SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
      mov eax, NEO_STATUS_GRIP
      ExitMethod
    .endif
  .endif
  .if [xsi].dSimple == FALSE
    xor ebx, ebx
    .while ebx < [xsi].Parts.dCount
      OCall xsi.GetPartRect, ebx, addr Rct
      mov eax, sdX
      .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right
        lea eax, [ebx + 1]
        ExitMethod
      .endif
      inc ebx
    .endw
  .endif
  mov eax, NEO_STATUS_PARTS + 1                         ;The bar without a part
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.PartPress
; Purpose:    The mouse button was pressed on a part.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoStatusBar.PartPress, uses xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if dPart == NEO_STATUS_GRIP
    m2z [xsi].dPressedPart
    invoke ReleaseCapture
    mov xdi, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT)
    invoke GetMessagePos
    invoke SendMessage, xdi, WM_NCLBUTTONDOWN, HTBOTTOMRIGHT, xax ;Windows changes the size
  .else
    mov eax, sdY
    shl eax, 16
    movzx ecx, WORD ptr sdX
    or eax, ecx
    mov [xsi].dPressPos, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoStatusBar.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  local dCode:DWORD

  SetObject xsi
  .if dInside != FALSE
    mov xbx, $OCall(xsi.GetItemSpec, dPart)
    OCall xsi.IsDoubleClick, dPart
    mov ecx, NM_CLICK
    .if eax != FALSE
      mov ecx, NM_DBLCLK
    .endif
    mov edx, [xsi].dPressPos
    mov [xsi].xClickPos, xdx
    mov dCode, ecx
    OCall xsi.SendMouse, dCode, xbx, 0, [xsi].xClickPos   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.RightClick
; Purpose:    Tell the parent that the right mouse button was used.
; Arguments:  Arg1: Position, lParam of the mouse message.
; Return:     eax = TRUE if the parent has done everything.

Method NeoStatusBar.RightClick, uses xsi, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.PartAt, Pnt.x, Pnt.y
  OCall xsi.GetItemSpec, eax
  OCall xsi.SendMouse, NM_RCLICK, xax, 0, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.SetCount
; Purpose:    Set the number of parts. New parts are empty.
; Arguments:  Arg1: Number of parts.
; Return:     Nothing.

Method NeoStatusBar.SetCount, uses xbx xsi, dNumber:DWORD
  SetObject xsi
  mov ebx, dNumber
  .while [xsi].Parts.dCount > ebx
    mov eax, [xsi].Parts.dCount
    dec eax
    OCall xsi.GetPart, eax
    OCall xsi.FreePart, xax
    mov eax, [xsi].Parts.dCount
    dec eax
    .if [xsi].dTipReady != FALSE
      OCall [xsi].Tip::NeoTooltip.DelTip, [xsi].hWnd, xax
    .endif
    mov edx, [xsi].Parts.dCount
    dec edx
    OCall [xsi].Parts::DataCollection.DisposeAt, edx
  .endw
  .while [xsi].Parts.dCount < ebx
    MemAlloc sizeof(NEO_STATUS_PART), MEM_INIT_ZERO
    .break .if xax == NULL
    mov [xax].NEO_STATUS_PART.sdRight, -1
    OCall [xsi].Parts::DataCollection.Insert, xax
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.SetPartText
; Purpose:    Set the text of a part.
; Arguments:  Arg1: Index of the part, SB_SIMPLEID = text of the simple mode.
;             Arg2: -> Text or NULL. With SBT_OWNERDRAW a value of the application.
;             Arg3: SBT_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoStatusBar.SetPartText, uses xbx xdi xsi, dIndex:DWORD, pText:POINTER, dPartStyle:DWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetPart, dIndex
  .if xax != NULL
    mov xbx, xax
    assume xbx:ptr NEO_STATUS_PART
    m2m [xbx].dStyle, dPartStyle, eax
    .if [xbx].pText != NULL
      invoke StrDispose, [xbx].pText
      m2z [xbx].pText
    .endif
    m2m [xbx].xData, pText, xax
    .ifBitClr dPartStyle, SBT_OWNERDRAW
      m2z [xbx].xData
      .if pText != NULL
        mov [xbx].pText, $invoke(StrNew, pText)
      .endif
    .endif
    assume xbx:NOTHING
    ;Only this part is painted
    OCall xsi.GetPartRect, dIndex, addr Rct
    invoke InvalidateRect, [xsi].hWnd, addr Rct, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.SetTip
; Purpose:    Set the tooltip of a part.
; Arguments:  Arg1: Index of the part, SB_SIMPLEID = text of the simple mode.
;             Arg2: -> Text. NULL or an empty text removes it.
; Return:     Nothing.

Method NeoStatusBar.SetTip, uses xbx xsi, dIndex:DWORD, pText:PSTRING
  SetObject xsi
  OCall xsi.GetPart, dIndex
  .if xax != NULL
    mov xbx, xax
    .if [xbx].NEO_STATUS_PART.pTip != NULL
      invoke StrDispose, [xbx].NEO_STATUS_PART.pTip
      m2z [xbx].NEO_STATUS_PART.pTip
    .endif
    mov xax, pText
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov [xbx].NEO_STATUS_PART.pTip, $invoke(StrNew, xax)
      .endif
    .endif
    OCall xsi.Arrange
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoStatusBar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoStatusBarClass, $MethodAddr(NeoStatusBar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoStatusBar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoStatusBar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoStatusBarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
