; ==================================================================================================
; Title:      NeoExpander.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoExpander objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoExpanderClass, "OAC_NeoExpander"
else
  externdef szNeoExpanderClass:CHR                      ;Defined in the object library
endif

DEF_NEOEXPANDER       textequ <DEF_NEOCONTROL>

;Styles
NEXS_OPEN             equ   10h                         ;Open at the start
NEXS_FITPARENT        equ   20h                         ;The parent window gets smaller and larger too

;Messages
NEXM_LAYOUT           equ   WM_USER + 210               ;All controls have their places with open areas
NEXM_GETSAVED         equ   WM_USER + 211               ;Pixels by which the parent window is smaller now


; --------------------------------------------------------------------------------------------------
; Object:     NeoExpander
; Purpose:    Implement an area with a header. A click on the header opens and closes the area.
; Notes:      - The window has the size of the open area. All controls of the same parent inside of
;             it belong to
;               the area, they need no change. If it closes, they are hidden and the controls below
;             move up.
;             - Controls around it, like a group box or another expander, get smaller and larger
;             with it.
;             - NEXS_FITPARENT changes the height of the parent window as well.
;             - It is a NeoButton with two states: BM_GETCHECK returns BST_CHECKED if it is open,
;             BM_SETCHECK
;               opens and closes it, and the parent gets BN_CLICKED after a click. SetImage,
;             SetNote and
;               SetBadge add an icon, a second line and a short text to the header.
;             - Keyboard: space bar and the access key (&). A focus inside of the area goes to the
;             header.
;             - NeoDialog and NeoPage place everything. Other windows create the controls with open
;             areas and then
;               send NEXM_LAYOUT to each expander, the last one first.
;             - Dialog resource: CONTROL "&Title", ID, "OAC_NeoExpander", 0x10 | WS_TABSTOP, x, y,
;             w, h

Object NeoExpander, NeoExpanderID, NeoButton
  RedefineMethod    Done
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  RedefineMethod    InitRes,        HWND
  VirtualMethod     GetHeaderHeight
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    SetCheck,       DWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnExpLayout,    NEXM_LAYOUT
  VirtualEvent      OnExpSaved,     NEXM_GETSAVED
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnGetFont,      WPARAM, LPARAM

  Private
  StaticMethod      Arrange,        DWORD
  PrivateEnd

  DefineVariable    dReady,         DWORD,      FALSE   ;NEXM_LAYOUT was received
  DefineVariable    dClosed,        DWORD,      FALSE   ;The window has the height of the header
  DefineVariable    sdOpenHeight,   SDWORD,     0       ;[pixel] Height of the open window
  Embed             Hidden,         DataCollection      ;HWND of the controls that it has hidden

  RedefineVariable  pClassName,     offset szNeoExpanderClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_EXP_RING          equ   3                           ;Space for the focus ring at 96 DPI
NEO_EXP_CHEVRON       equ   24                          ;Width of the chevron
NEO_EXP_OFFSET        equ   100000h                     ;Property of a hidden control: distance + this

;Window property of the controls that are hidden by an expander
CStr szNeoExpHidden, "NeoExpanderHidden"

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Arrange
; Purpose:    Open or close the area: change the height, move and hide the other controls.
; Arguments:  Arg1: TRUE = close, FALSE = open.
; Return:     eax = Change of the height in pixels.

Method NeoExpander.Arrange, uses xbx xdi xsi, dClose:DWORD
  local hParentWnd:HWND, Own:RECT, Rct:RECT, sdDelta:SDWORD, sdEdge:SDWORD, dFlags:DWORD
  local dDone:DWORD, sdTop:SDWORD

  SetObject xsi
  mov hParentWnd, $invoke(GetParent, [xsi].hWnd)
  invoke GetWindowRect, [xsi].hWnd, addr Own
  invoke MapWindowPoints, HWND_DESKTOP, hParentWnd, addr Own, 2
  mov edi, Own.bottom
  sub edi, Own.top                                      ;edi = height now
  .if dClose != FALSE
    mov [xsi].sdOpenHeight, edi
    OCall xsi.GetHeaderHeight
    .if SDWORD ptr eax > edi
      mov eax, edi
    .endif
  .else
    mov eax, [xsi].sdOpenHeight
  .endif
  sub eax, edi
  mov sdDelta, eax
  m2m [xsi].dClosed, dClose, eax
  mov sdEdge, $32($OCall(xsi.Scale, 2*NEO_EXP_RING))    ;The rings of two controls can overlap
  mov eax, Own.bottom
  sub eax, sdEdge
  mov sdEdge, eax

  ;A hidden control must not keep the focus
  .if dClose != FALSE
    mov xbx, $invoke(GetFocus)
    .if xbx != 0 && xbx != [xsi].hWnd
      invoke IsChild, hParentWnd, xbx
      .if eax != FALSE
        invoke GetWindowRect, xbx, addr Rct
        invoke MapWindowPoints, HWND_DESKTOP, hParentWnd, addr Rct, 2
        mov eax, Rct.top
        mov ecx, Rct.left
        .if SDWORD ptr eax >= Own.top && SDWORD ptr eax < sdEdge && \
            SDWORD ptr ecx >= Own.left && SDWORD ptr ecx < Own.right
          invoke SetFocus, [xsi].hWnd
        .endif
      .endif
    .endif
  .endif

  mov xbx, $invoke(GetWindow, [xsi].hWnd, GW_HWNDFIRST)
  .while xbx != 0
    m2z dDone
    ;Skip what is hidden by an expander, also by another one: it gets its place when it is shown again
    xor eax, eax
    .if xbx != [xsi].hWnd
      invoke GetProp, xbx, offset szNeoExpHidden
      .if xax == 0
        inc eax
      .else
        xor eax, eax
      .endif
    .endif
    .if eax != FALSE
      invoke GetWindowRect, xbx, addr Rct
      invoke MapWindowPoints, HWND_DESKTOP, hParentWnd, addr Rct, 2
      mov eax, Rct.left
      mov ecx, Rct.right
      .if SDWORD ptr eax < Own.right && SDWORD ptr ecx > Own.left
        ;Center of the control
        mov eax, Rct.top
        add eax, Rct.bottom
        sar eax, 1
        mov edi, Rct.left
        add edi, Rct.right
        sar edi, 1
        mov ecx, Rct.top
        mov edx, Rct.bottom
        .if SDWORD ptr ecx <= Own.top && SDWORD ptr edx >= Own.bottom
          ;It is around this control: change the height
          sub edx, ecx
          add edx, sdDelta
          mov eax, Rct.right
          sub eax, Rct.left
          mov edi, edx
          invoke SetWindowPos, xbx, NULL, 0, 0, eax, edi, \
                               SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
          inc dDone
        .elseif dClose != FALSE && SDWORD ptr eax > Own.top && SDWORD ptr eax < Own.bottom && \
                SDWORD ptr edi > Own.left && SDWORD ptr edi < Own.right
          ;It is inside
          invoke GetWindowLongPtr, xbx, GWL_STYLE
          .if eax & WS_VISIBLE
            invoke ShowWindow, xbx, SW_HIDE
            mov edi, Rct.top
            sub edi, Own.top
            add edi, NEO_EXP_OFFSET
            invoke SetProp, xbx, offset szNeoExpHidden, xdi
            OCall [xsi].Hidden::DataCollection.Insert, xbx
          .endif
          inc dDone
        .endif
        mov eax, Rct.top
        .if dDone == FALSE && SDWORD ptr eax >= sdEdge
          ;It is below
          add eax, sdDelta
          mov edi, eax
          invoke SetWindowPos, xbx, NULL, Rct.left, edi, 0, 0, \
                               SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
        .endif
      .endif
    .endif
    mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
  .endw

  mov eax, Own.right
  sub eax, Own.left
  mov edi, Own.bottom
  sub edi, Own.top
  add edi, sdDelta
  invoke SetWindowPos, [xsi].hWnd, NULL, 0, 0, eax, edi, \
                       SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  OCall xsi.Layout

  .if dClose == FALSE
    .ColForEach [xsi].Hidden, edi
      mov xbx, xax
      invoke IsWindow, xbx
      .if eax != FALSE
        invoke GetWindowRect, xbx, addr Rct
        invoke MapWindowPoints, HWND_DESKTOP, hParentWnd, addr Rct, 2
        invoke RemoveProp, xbx, offset szNeoExpHidden
        sub eax, NEO_EXP_OFFSET
        add eax, Own.top
        mov sdTop, eax
        invoke SetWindowPos, xbx, NULL, Rct.left, sdTop, 0, 0, \
                             SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
        invoke ShowWindow, xbx, SW_SHOWNA
      .endif
    .ColNext
    OCall [xsi].Hidden::DataCollection.DeleteAll
  .endif
  mov eax, sdDelta
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Not used.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoExpander.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov eax, dAction
  mov ecx, [xsi].dCheck
  .if (eax == NAX_EXPAND && ecx != BST_UNCHECKED) || (eax == NAX_COLLAPSE && ecx == BST_UNCHECKED)
    mov eax, NAR_OK                                     ;Nothing to do
  .elseif eax == NAX_EXPAND || eax == NAX_COLLAPSE || eax == NAX_INVOKE
    invoke PostMessage, [xsi].hWnd, BM_CLICK, 0, 0      ;The caller must not wait for the parent
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Done
; Purpose:    Finalize the NeoExpander object.
; Arguments:  None.
; Return:     Nothing.

Method NeoExpander.Done, uses xsi
  SetObject xsi
  OCall [xsi].Hidden::DataCollection.DeleteAll          ;The items are window HANDLEs
  OCall [xsi].Hidden::DataCollection.Done
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoExpander.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_EXPAND
  .if [xsi].dCheck != BST_UNCHECKED
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_EXPANDED
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.GetHeaderHeight
; Purpose:    Return the height of the header, with the space for the focus ring.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoExpander.GetHeaderHeight, uses xsi
  local IdealSize:POINT

  SetObject xsi
  OCall xsi.GetIdealSize, addr IdealSize
  mov eax, IdealSize.y
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Init
; Purpose:    Initialize the NeoExpander object and create the window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_NEOEXPANDER.
; Return:     Nothing.

Method NeoExpander.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, pDef:PDEF_NEOCONTROL
  SetObject xsi
  OCall [xsi].Hidden::DataCollection.Init, xsi, 8, 16, COL_MAX_CAPACITY
  ACall xsi.Init, pOwner, hParentWnd, pDef
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.InitRes
; Purpose:    Initialize the NeoExpander object for a window that exists.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

Method NeoExpander.InitRes, uses xsi, hWindow:HWND
  SetObject xsi
  OCall [xsi].Hidden::DataCollection.Init, xsi, 8, 16, COL_MAX_CAPACITY
  ACall xsi.InitRes, hWindow
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Layout
; Purpose:    Cut the area of the other controls out of the window.
; Arguments:  None.
; Return:     Nothing.

Method NeoExpander.Layout, uses xbx xdi xsi
  local CRect:RECT, sdWidth:SDWORD, sdHeader:SDWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  mov sdHeader, $32($OCall(xsi.GetHeaderHeight))
  mov sdWidth, $32($OCall(xsi.Scale, NEO_EXP_RING + NEO_RADIUS))
  mov xbx, $invoke(CreateRectRgn, 0, 0, CRect.right, CRect.bottom)
  mov eax, sdWidth
  sub CRect.right, eax
  sub CRect.bottom, eax
  mov edx, sdHeader
  .if CRect.right > eax && CRect.bottom > edx
    mov xdi, $invoke(CreateRectRgn, sdWidth, sdHeader, CRect.right, CRect.bottom)
    invoke CombineRgn, xbx, xbx, xdi, RGN_DIFF
    invoke DeleteObject, xdi
  .endif
  invoke SetWindowRgn, [xsi].hWnd, xbx, TRUE            ;Windows owns the region now
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoExpander.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  and [xsi].dStyle, not BS_TYPEMASK
  or [xsi].dStyle, BS_AUTOCHECKBOX or BS_LEFT
  .ifBitSet [xsi].dStyle, NEXS_OPEN
    mov [xsi].dCheck, BST_CHECKED
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.OnExpLayout
; Purpose:    Event procedure for NEXM_LAYOUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoExpander.OnExpLayout, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Own:RECT, Rct:RECT

  SetObject xsi
  mov [xsi].dReady, TRUE
  ;The controls that are hidden already have a new place in the open area
  invoke GetWindowRect, [xsi].hWnd, addr Own
  .ColForEach [xsi].Hidden, edi
    mov xbx, xax
    invoke IsWindow, xbx
    .if eax != FALSE
      invoke GetWindowRect, xbx, addr Rct
      mov eax, Rct.top
      sub eax, Own.top
      add eax, NEO_EXP_OFFSET
      invoke SetProp, xbx, offset szNeoExpHidden, xax
    .endif
  .ColNext
  m2z [xsi].dClosed
  .if [xsi].dCheck == BST_UNCHECKED
    OCall xsi.Arrange, TRUE
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.OnExpSaved
; Purpose:    Event procedure for NEXM_GETSAVED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of pixels, zero without NEXS_FITPARENT.

Method NeoExpander.OnExpSaved, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if [xsi].dClosed != FALSE && ([xsi].dStyle & NEXS_FITPARENT)
    OCall xsi.GetHeaderHeight
    mov ecx, [xsi].sdOpenHeight
    sub ecx, eax
    xor eax, eax
    .if SDWORD ptr ecx > 0
      mov eax, ecx
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.OnGetFont
; Purpose:    Event procedure for WM_GETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Font HANDLE, bold if the program has not set another one.

Method NeoExpander.OnGetFont,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hUserFont
  .if xax == 0
    mov edx, [xcx].dDpi
    OCall [xcx].pTheme::NeoTheme.GetBoldFont, edx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Paint
; Purpose:    Paint focus ring, frame, chevron and header.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoExpander.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Head:RECT, dRadius:DWORD, dPixel:DWORD, dState:DWORD, dClrFace:DWORD, dClrText:DWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.Scale, -NEO_EXP_RING
  mov ebx, eax
  GrowRect Rct, ebx
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))

  ;Colors of the state
  xor edi, edi                                          ;0 = normal, 1 = hot, 2 = pressed
  .if [xsi].dCtlState & NEOS_KEYPRESSED
    mov edi, 2
  .elseif [xsi].dHotPart != NEO_PART_NONE
    mov edi, 1
    .if [xsi].dPressedPart != NEO_PART_NONE
      mov edi, 2
    .endif
  .endif
  lea eax, [edi + NTC_BUTTON]
  mov dClrFace, eax
  lea eax, [edi + NTC_TEXT]
  mov dClrText, eax
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrFace, NTC_FACE_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
  .endif

  ;Frame
  OCall xsi.GetFrameColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.GetColor, dClrFace
  mov edi, eax
  CloneRect Head, Rct, xax
  .if [xsi].dClosed == FALSE
    ;Header with a line below it, then the open area
    OCall xsi.GetHeaderHeight
    mov Head.bottom, eax
    OCall xsi.GetColor, [xsi].dBackColor
    OCall xsi.FillBox, addr Rct, ebx, eax
    OCall xsi.FillBox, addr Head, ebx, edi
    mov eax, Head.bottom                                ;Square corners at the bottom of the header
    sub eax, dRadius
    mov Rct.top, eax
    m2m Rct.bottom, Head.bottom, eax
    OCall xsi.FillBox, addr Rct, 0, edi
    mov eax, Head.bottom
    sub eax, dPixel
    mov Rct.top, eax
    OCall xsi.GetColor, NTC_BORDER_DISABLED
    OCall xsi.FillBox, addr Rct, 0, eax
  .else
    OCall xsi.FillBox, addr Head, ebx, edi
  .endif
  mov ebx, NEO_EDGE_RAISED
  .if dClrFace == NTC_BUTTON_PRESSED
    mov ebx, NEO_EDGE_SUNKEN
  .endif
  OCall xsi.PaintFrameEdge, addr Head, ebx

  ;Chevron, then image, text, second line and badge like a button
  mov dState, NEO_ARROW_RIGHT
  .if [xsi].dClosed == FALSE
    mov dState, NEO_ARROW_DOWN
  .endif
  CloneRect Rct, Head, xax
  OCall xsi.Scale, NEO_EXP_CHEVRON
  mov ebx, eax
  mov eax, Rct.left
  add eax, ebx
  mov Rct.right, eax
  OCall xsi.Scale, 4
  add Rct.left, eax
  add Rct.right, eax
  mov ebx, $32($OCall(xsi.GetColor, dClrText))
  OCall xsi.DrawArrow, addr Rct, dState, ebx
  OCall xsi.Scale, NEO_EXP_CHEVRON - 8
  add Head.left, eax
  OCall xsi.PaintContent, addr Head, ebx, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.PartAt
; Purpose:    Return the part at a position. Only the header can be clicked.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = NEO_BTN_PART_FACE or NEO_PART_NONE.

Method NeoExpander.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.GetHeaderHeight
  .if SDWORD ptr eax > sdY
    ACall xsi.PartAt, sdX, sdY
  .else
    mov eax, NEO_PART_NONE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.SetCheck
; Purpose:    Open or close the area. The parent is not notified.
; Arguments:  Arg1: BST_CHECKED = open, BST_UNCHECKED = closed.
; Return:     Nothing.

Method NeoExpander.SetCheck, uses xbx xdi xsi, dState:DWORD
  local WRect:RECT, sdDelta:SDWORD

  SetObject xsi
  mov eax, dState
  .if eax != BST_UNCHECKED
    mov eax, BST_CHECKED
  .endif
  .if eax != [xsi].dCheck
    ACall xsi.SetCheck, eax
    .if [xsi].dReady != FALSE
      xor ebx, ebx
      .if [xsi].dCheck == BST_UNCHECKED
        inc ebx
      .endif
      OCall xsi.Arrange, ebx
      mov sdDelta, eax
      .ifBitSet [xsi].dStyle, NEXS_FITPARENT
        mov xdi, $invoke(GetParent, [xsi].hWnd)
        invoke GetWindowRect, xdi, addr WRect
        mov eax, WRect.right
        sub eax, WRect.left
        mov ebx, WRect.bottom
        sub ebx, WRect.top
        add ebx, sdDelta
        invoke SetWindowPos, xdi, NULL, 0, 0, eax, ebx, \
                             SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoExpander.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoExpanderClass, $MethodAddr(NeoExpander.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoExpander.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoExpander.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoExpanderID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd
endif
