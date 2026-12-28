; ==================================================================================================
; Title:      NeoControl.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoControl objects: common ancestor of all NeoUX controls.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;Control state (NeoControl.dCtlState)
NEOS_HOT              equ   BIT00                       ;The mouse is over the control
NEOS_FOCUSED          equ   BIT01
NEOS_DISABLED         equ   BIT02
NEOS_TRACKING         equ   BIT03                       ;TrackMouseEvent is armed
NEOS_KEYPRESSED       equ   BIT04                       ;Pressed with the keyboard
NEOS_HIDEFOCUS        equ   BIT05                       ;UISF_HIDEFOCUS
NEOS_HIDEACCEL        equ   BIT06                       ;UISF_HIDEACCEL
NEOS_RESOURCE         equ   BIT07                       ;Created by a dialog resource

NEO_PART_NONE         equ   0                           ;Result of PartAt: outside of all parts

;Metrics at 96 DPI
NEO_TARGET_MOUSE      equ   32                          ;Height of a control
NEO_TARGET_TOUCH      equ   44                          ;Height of a control in touch mode
NEO_RADIUS            equ   4                           ;Corner radius

DEF_NEOCONTROL struc
  xCtlID        XWORD     ?                             ;Control ID
  dStyle        DWORD     ?                             ;Style
  dExStyle      DWORD     ?                             ;Extended style
  pTitle        PSTRING   ?                             ;-> Text
  sdPosX        SDWORD    ?                             ;X position
  sdPosY        SDWORD    ?                             ;Y position
  dWidth        DWORD     ?                             ;Width
  dHeight       DWORD     ?                             ;Height
DEF_NEOCONTROL ends
PDEF_NEOCONTROL typedef ptr DEF_NEOCONTROL


; --------------------------------------------------------------------------------------------------
; Object:     NeoControl
; Purpose:    Implement everything that the NeoUX controls have in common: creation, mouse, touch and
;             pen input, focus and state. Theme, DPI and back buffer come from NeoWindow.
; Notes:      - A descendant has to
;                 - register its window class in Startup with NeoControl.RegisterClass,
;                 - redefine WndProc: NeoControl.CreateInstance for WM_NCCREATE, then
;                   NeoControl.WndProc, inherited from NeoWindow (see NeoButton),
;                 - set the class name with RedefineVariable pClassName,
;                 - redefine Paint. The background is already painted. Drawing goes to Canvas, a
;                   PixelCanvas, or with GDI to Canvas.hDC.
;             - Mouse, touch and pen. A control has one or more parts, numbered from 1. PartAt returns
;               the part at a position. NeoControl does the capture, the hot and the pressed state and
;               calls PartPress, PartDrag, PartRelease and PartCancel. If the capture is lost, e.g. a
;               message box pops up, PartCancel is called instead of PartRelease.
;             - PartRelease can destroy the object (a button that closes its window). It is the last
;               call, nothing of the object is used after it.
;             - Sizes: the parent sets position and size, in pixels. GetIdealSize returns the size for
;               the DPI of the control and the touch mode.
;             - After WM_DPICHANGED_AFTERPARENT the control repaints itself. The parent has to move it.
;             - A font set with WM_SETFONT belongs to the caller and is used as it is. Without it, the
;               message font of the theme for the current DPI is used.
;             - The focus ring follows the rules of Windows: it is hidden as long as only the mouse is
;               used (WM_UPDATEUISTATE).
;             - Screen readers (UI Automation) are answered by NeoAccess. A descendant redefines
;               GetAccess to describe its type and its value, and DoAccess to do what they ask for. It
;               calls NotifyAccess after its value has changed. Name, access key and state come from
;               here.

Object NeoControl, NeoControlID, NeoWindow
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  VirtualMethod     InitRes,        HWND
  StaticMethod      CreateInstance, LPARAM, DWORD
  StaticMethod      RegisterClass,  PSTRING, POINTER

  ;For descendants
  VirtualMethod     DoAccess,       DWORD, SDWORD
  VirtualMethod     GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetIdealSize,   PPOINT
  VirtualMethod     PartAt,         SDWORD, SDWORD
  VirtualMethod     PartCancel
  VirtualMethod     PartDrag,       SDWORD, SDWORD
  VirtualMethod     PartPress,      DWORD, SDWORD, SDWORD
  VirtualMethod     PartRelease,    DWORD, DWORD
  VirtualMethod     SetAccessText,  PSTRINGW

  ;Tools
  VirtualMethod     DrawCheckMark,  PRECT, DWORD, COLORREF
  VirtualMethod     DrawLabel,      PRECT, COLORREF, DWORD
  VirtualMethod     GetLabelName,   PSTRINGW
  VirtualMethod     GetLabelSize,   PPOINT
  VirtualMethod     IsDoubleClick,  DWORD
  VirtualMethod     IsTouchInput
  VirtualMethod     NotifyAccess
  VirtualMethod     GetFocusColor
  VirtualMethod     GetFrameColor,  DWORD
  VirtualMethod     PaintDots,      PRECT
  VirtualMethod     PaintFocus,     PRECT
  VirtualMethod     PaintFocusMark, PRECT, COLORREF
  VirtualMethod     PaintFocusBox,  PRECT, DWORD, COLORREF
  VirtualMethod     PaintFrameEdge, PRECT, DWORD
  VirtualMethod     SendNotify,     POINTER, DWORD
  StaticMethod      CopyAccessText, PSTRINGW, PSTRING
  VirtualMethod     SendCommand,    DWORD

  ;Events
  VirtualEvent      OnCaptureChanged, WM_CAPTURECHANGED
  VirtualEvent      OnEnable,       WM_ENABLE
  VirtualEvent      OnGestureNotify,WM_GESTURENOTIFY
  VirtualEvent      OnGetFont,      WM_GETFONT
  VirtualEvent      OnGetObject,    WM_GETOBJECT
  VirtualEvent      OnGetUnicode,   2006h               ;CCM_GETUNICODEFORMAT, e.g. LVM_ and TBM_
  VirtualEvent      OnKillFocus,    WM_KILLFOCUS
  VirtualEvent      OnLButtonDown,  WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,    WM_LBUTTONUP
  VirtualEvent      OnMouseLeave,   WM_MOUSELEAVE
  VirtualEvent      OnMouseMove,    WM_MOUSEMOVE
  VirtualEvent      OnNcDestroy,    WM_NCDESTROY
  VirtualEvent      OnNeoAccess,    WM_NEO_ACCESS
  VirtualEvent      OnQueryGesture, 02CCh               ;WM_TABLET_QUERYSYSTEMGESTURESTATUS
  VirtualEvent      OnSetFont,      WM_SETFONT
  VirtualEvent      OnSetUnicode,   2005h               ;CCM_SETUNICODEFORMAT
  VirtualEvent      OnUpdateUIState,WM_UPDATEUISTATE
  VirtualEvent      OnWndPosChanging, WM_WINDOWPOSCHANGING
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    OnNcCreate,     WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM

  DefineVariable    pClassName,     PSTRING,    NULL    ;-> Window class name
  DefineVariable    hUserFont,      HFONT,      0       ;WM_SETFONT
  DefineVariable    dStyle,         DWORD,      0       ;Style at creation
  DefineVariable    dBarStyle,      DWORD,      0       ;WS_VSCROLL and WS_HSCROLL at creation
  DefineVariable    dCtlState,      DWORD,      0       ;NEOS_xxx
  DefineVariable    dHotPart,       DWORD,      NEO_PART_NONE
  DefineVariable    dPressedPart,   DWORD,      NEO_PART_NONE
  DefineVariable    dClickPart,     DWORD,      NEO_PART_NONE ;Last click, to find a double click
  DefineVariable    dClickTime,     DWORD,      0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_FOCUS_SPACE       equ   3                           ;Space for the focus mark at 96 DPI

% include &ObjPath&DpiSupport.inc

NEO_TOUCH_SIG_MASK    equ   0FFFFFF00h                  ;GetMessageExtraInfo
NEO_TOUCH_SIG         equ   0FF515700h                  ;MI_WP_SIGNATURE: made from pen or touch

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.CopyAccessText
; Purpose:    Copy a text to the name of a NEO_ACCESS_INFO.
; Arguments:  Arg1: -> CHRW[256] or NULL.
;             Arg2: -> Text or NULL.
; Return:     Nothing.

Method NeoControl.CopyAccessText, uses xbx, pBuffer:PSTRINGW, pText:PSTRING
  mov xbx, pBuffer
  .if xbx != NULL
    mov CHRW ptr [xbx], 0
    .if pText != NULL
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        invoke StrCCopyW, xbx, pText, 255
      else
        invoke MultiByteToWideChar, CP_ACP, 0, pText, -1, xbx, 255
      endif
      mov CHRW ptr [xbx + 255*sizeof(CHRW)], 0
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.CreateInstance
; Purpose:    Create the object of a control that was created by a dialog resource. Called by the
;             window procedures for WM_NCCREATE. pSelf is the window HANDLE.
; Arguments:  Arg1: lParam of WM_NCCREATE, -> CREATESTRUCT.
;             Arg2: Object ID of the control.
; Return:     Nothing.
; Note:       The new instance is entered in the CREATESTRUCT, as if it came from Init.

Method NeoControl.CreateInstance, uses xbx xsi, lParam:LPARAM, dObjectID:DWORD
  mov xbx, lParam
  .if [xbx].CREATESTRUCT.lpCreateParams == NULL         ;Dialog resource
    invoke NewObjInst, dObjectID
    .if xax != NULL
      mov xsi, xax
      OCall xsi::NeoControl.InitRes, pSelf
      mov [xbx].CREATESTRUCT.lpCreateParams, xsi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.DoAccess
; Purpose:    Do what a screen reader asks for. The control is enabled.
; Arguments:  Arg1: NAX_INVOKE, NAX_TOGGLE, NAX_SELECT, NAX_SETVALUE or NAX_SHOW.
;             Arg2: New value for NAX_SETVALUE, part for NAX_SELECT and NAX_SHOW.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoControl.DoAccess,, dAction:DWORD, sdValue:SDWORD
  mov eax, NAR_INVALID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.Done
; Purpose:    Finalize the NeoControl object. If the window still exists, it stays as an empty window
;             until its parent destroys it.
; Arguments:  None.
; Return:     Nothing.

Method NeoControl.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0
    DCall NULL::NeoAccess.Disconnect, [xsi].hWnd         ;The window gets no messages any more
    invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.DrawCheckMark
; Purpose:    Draw the mark of a check box of 18 x 18 pixels at 96 DPI.
; Arguments:  Arg1: -> RECT of the box.
;             Arg2: BST_xxx.
;             Arg3: Color.
; Return:     Nothing.

Method NeoControl.DrawCheckMark, uses xbx xdi xsi, pRect:PRECT, dMark:DWORD, dMarkColor:COLORREF
  local r4Unit:REAL4, r4Line:REAL4, Rct:RECT
  local r4X1:REAL4, r4Y1:REAL4, r4X2:REAL4, r4Y2:REAL4, r4X3:REAL4, r4Y3:REAL4

  SetObject xsi
  mov xbx, pRect
  .if dMark == BST_CHECKED
    ;Check mark: (4.5, 9) (8, 12.5) (13.5, 6) in a box of 18 x 18
    or dMarkColor, 0FF000000h
    fild [xsi].dDpi
    fmul $CReal4(0.010416667)                           ;1/96
    fstp r4Unit
    fld r4Unit
    fmul $CReal4(1.8)
    fstp r4Line
    fild [xbx].RECT.left
    fsub $CReal4(0.5)                                   ;PixelCanvas: x.0 = center of a pixel
    fild [xbx].RECT.top
    fsub $CReal4(0.5)                                   ;st(0) = top, st(1) = left
    fld r4Unit
    fmul $CReal4(4.5)
    fadd st(0), st(2)
    fstp r4X1
    fld r4Unit
    fmul $CReal4(9.0)
    fadd st(0), st(1)
    fstp r4Y1
    fld r4Unit
    fmul $CReal4(8.0)
    fadd st(0), st(2)
    fstp r4X2
    fld r4Unit
    fmul $CReal4(12.5)
    fadd st(0), st(1)
    fstp r4Y2
    fld r4Unit
    fmul $CReal4(13.5)
    fadd st(0), st(2)
    fstp r4X3
    fld r4Unit
    fmul $CReal4(6.0)
    fadd st(0), st(1)
    fstp r4Y3
    fstp st(0)
    fstp st(0)
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4X1, r4Y1, r4X2, r4Y2, r4Line, dMarkColor
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4X2, r4Y2, r4X3, r4Y3, r4Line, dMarkColor

  .elseif dMark == BST_INDETERMINATE
    CloneRect Rct, RECT ptr [xbx], xax
    mov edi, $32($OCall(xsi.Scale, 5))
    add Rct.left, edi
    sub Rct.right, edi
    mov edi, $32($OCall(xsi.Scale, 8))
    add Rct.top, edi
    sub Rct.bottom, edi
    OCall xsi.FillBox, addr Rct, 0, dMarkColor
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.DrawLabel
; Purpose:    Draw the text of the control.
; Arguments:  Arg1: -> RECT.
;             Arg2: Color.
;             Arg3: DT_xxx flags.
; Return:     Nothing.

Method NeoControl.DrawLabel, uses xbx xsi, pRect:PRECT, dColor:COLORREF, dFlags:DWORD
  local cText[1024]:CHR, hPrevFont:HFONT

  SetObject xsi
  invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
  .if eax != 0
    .ifBitSet [xsi].dCtlState, NEOS_HIDEACCEL
      or dFlags, DT_HIDEPREFIX
    .endif
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, pRect, dFlags
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoControl.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_CustomControlTypeId
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_ENABLED
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
    .if eax & WS_TABSTOP
      BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_FOCUSABLE
    .endif
  .endif
  .ifBitSet [xsi].dCtlState, NEOS_FOCUSED
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_FOCUSED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetFocusColor
; Purpose:    Return the color of a focus mark on a part of the control, for example around an item.
; Arguments:  None.
; Return:     eax = COLORREF.

Method NeoControl.GetFocusColor, uses xsi
  SetObject xsi
  OCall [xsi].pTheme::NeoTheme.GetFocusMark
  mov ecx, eax
  mov eax, NTC_FOCUS
  .if ecx == NFM_GLOW
    mov eax, NTC_ACCENT
  .endif
  OCall xsi.GetColor, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetFrameColor
; Purpose:    Return the color of the frame around the control. With the focus mark NFM_GLOW it is
;             colored.
; Arguments:  Arg1: NTC_xxx of the frame without the focus.
; Return:     eax = COLORREF.

Method NeoControl.GetFrameColor, uses xsi, dIndex:DWORD
  SetObject xsi
  mov ecx, [xsi].dCtlState
  and ecx, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if ecx == NEOS_FOCUSED
    OCall [xsi].pTheme::NeoTheme.GetFocusMark
    .if eax == NFM_GLOW
      mov dIndex, NTC_ACCENT
    .endif
  .endif
  OCall xsi.GetColor, dIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetIdealSize
; Purpose:    Return the best size of the control for its text, its DPI and the touch mode.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoControl.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetLabelSize, xbx
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .else
    mov eax, NEO_TARGET_MOUSE
  .endif
  OCall xsi.Scale, eax
  mov ecx, eax
  sMax ecx, [xbx].POINT.y, ecx
  mov [xbx].POINT.y, ecx
  sMax eax, [xbx].POINT.x, eax
  mov [xbx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetLabelName
; Purpose:    Get the text of the label before the control. It is the name for screen readers.
; Arguments:  Arg1: -> CHRW[256], empty if there is no label.
; Return:     Nothing.

Method NeoControl.GetLabelName, uses xdi, pName:PSTRINGW
  SetObject xcx
  invoke GetWindow, [xcx].hWnd, GW_HWNDPREV
  .if xax != 0
    mov xdi, xax
    invoke SendMessage, xdi, WM_GETDLGCODE, 0, 0
    .if eax & DLGC_STATIC
      invoke GetWindowTextW, xdi, pName, 256
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.GetLabelSize
; Purpose:    Measure the text of the control.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoControl.GetLabelSize, uses xbx xsi, pSize:PPOINT
  local cText[256]:CHR, hDC:HDC, hPrevFont:HFONT, Rct:RECT

  SetObject xsi
  invoke MemZero, addr Rct, sizeof(RECT)
  invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
  .if eax != 0
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke DrawText, hDC, addr cText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
  .endif
  mov xbx, pSize
  m2m [xbx].POINT.x, Rct.right, eax
  m2m [xbx].POINT.y, Rct.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.Init
; Purpose:    Create the control and initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_NEOCONTROL structure.
; Return:     Nothing.

Method NeoControl.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, pDefStruc:PDEF_NEOCONTROL
  SetObject xsi
  mov xbx, pDefStruc
  assume xbx:PDEF_NEOCONTROL
  mov eax, [xbx].dStyle
  or eax, WS_CHILD or WS_VISIBLE
  invoke CreateWindowEx, [xbx].dExStyle, [xsi].pClassName, [xbx].pTitle, \
                         eax, [xbx].sdPosX, [xbx].sdPosY, [xbx].dWidth, [xbx].dHeight, \
                         hParent, [xbx].xCtlID, hInstance, pSelf
  assume xbx:NOTHING
  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.InitRes
; Purpose:    Initialize the object of a control that was created by a dialog resource.
; Arguments:  Arg1: Window HANDLE.
; Return:     Nothing.

Method NeoControl.InitRes, uses xsi, hWnd:HWND
  SetObject xsi
  BitSet [xsi].dCtlState, NEOS_RESOURCE
  invoke GetParent, hWnd
  .if xax != 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0 ;Get instance POINTER of the parent object
  .endif
  ACall xsi.Init, xax, hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.IsDoubleClick
; Purpose:    Remember a click and find out if it is the second one on the same part.
; Arguments:  Arg1: Part.
; Return:     eax = TRUE for a double click.

Method NeoControl.IsDoubleClick, uses xbx xdi xsi, dPart:DWORD
  SetObject xsi
  mov ebx, $32($invoke(GetMessageTime))
  mov edi, ebx
  sub edi, [xsi].dClickTime
  mov [xsi].dClickTime, ebx
  mov eax, dPart
  mov ecx, [xsi].dClickPart
  mov [xsi].dClickPart, eax
  xor ebx, ebx
  .if eax == ecx && eax != NEO_PART_NONE
    invoke GetDoubleClickTime
    .if edi <= eax
      inc ebx
      m2z [xsi].dClickPart                              ;The third click is a new one
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.IsTouchInput
; Purpose:    Check if the mouse message that is processed was made from a touch or pen input.
; Arguments:  None.
; Return:     eax = TRUE if touch or pen.

Method NeoControl.IsTouchInput
  invoke GetMessageExtraInfo
  and eax, NEO_TOUCH_SIG_MASK
  .if eax == NEO_TOUCH_SIG
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.NotifyAccess
; Purpose:    Tell screen readers that the value of the control has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoControl.NotifyAccess, uses xsi
  local Info:NEO_ACCESS_INFO

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NEO_ACCESS_INFO)
  OCall xsi.GetAccess, addr Info
  mov eax, EVENT_OBJECT_STATECHANGE
  .ifBitSet Info.dPatterns, NAP_RANGE or NAP_VALUE
    mov eax, EVENT_OBJECT_VALUECHANGE
  .endif
  invoke NotifyWinEvent, eax, [xsi].hWnd, OBJID_CLIENT, 0
  DCall NULL::NeoAccess.Notify, [xsi].hWnd, addr Info
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnCaptureChanged
; Purpose:    Event procedure for WM_CAPTURECHANGED message. Another window took the mouse.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnCaptureChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPressedPart != NEO_PART_NONE
    m2z [xsi].dPressedPart
    m2z [xsi].dHotPart
    OCall xsi.PartCancel
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dStyle, $32($invoke(GetWindowLongPtr, [xsi].hWnd, GWL_STYLE))
  mov eax, [xsi].dBarStyle
  or [xsi].dStyle, eax
  .ifBitSet [xsi].dStyle, WS_DISABLED
    BitSet [xsi].dCtlState, NEOS_DISABLED
  .endif
  ACall xsi.OnCreate, wParam, lParam                    ;DPI and theme
  invoke SendMessage, [xsi].hWnd, WM_QUERYUISTATE, 0, 0
  BitUpdate eax & UISF_HIDEFOCUS, [xsi].dCtlState, NEOS_HIDEFOCUS
  BitUpdate eax & UISF_HIDEACCEL, [xsi].dCtlState, NEOS_HIDEACCEL
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  DCall NULL::NeoAccess.Disconnect, [xsi].hWnd
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE
    BitClr [xsi].dCtlState, NEOS_DISABLED
  .else
    BitSet [xsi].dCtlState, NEOS_DISABLED
    BitClr [xsi].dCtlState, NEOS_KEYPRESSED or NEOS_HOT
    .if [xsi].dPressedPart != NEO_PART_NONE
      invoke ReleaseCapture                             ;=> OnCaptureChanged
    .endif
    m2z [xsi].dHotPart
  .endif
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnGestureNotify
; Purpose:    Event procedure for WM_GESTURENOTIFY message. Without gestures, the finger works like the
;             mouse from the first moment.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefWindowProc.

Method NeoControl.OnGestureNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  local GC:GESTURECONFIG

  SetObject xsi
  m2z GC.dwID                                           ;All gestures
  m2z GC.dwWant
  mov GC.dwBlock, 1                                     ;GC_ALLGESTURES
  invoke SetGestureConfig, [xsi].hWnd, 0, 1, addr GC, sizeof(GESTURECONFIG)
  invoke DefWindowProc, [xsi].hWnd, WM_GESTURENOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnGetFont
; Purpose:    Event procedure for WM_GETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Font HANDLE.

Method NeoControl.OnGetFont,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hUserFont
  .if xax == 0
    mov edx, [xcx].dDpi
    OCall [xcx].pTheme::NeoTheme.GetFont, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnGetObject
; Purpose:    Event procedure for WM_GETOBJECT message. A screen reader asks what this window is.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, object ID.
; Return:     xax = Provider for UI Automation, or result of DefWindowProc.

Method NeoControl.OnGetObject, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if eax == UIA_ROOT_OBJECT_ID
    DCall NULL::NeoAccess.Reply, [xsi].hWnd, wParam, lParam
  .else
    OCall xsi.DefProc, WM_GETOBJECT, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnGetUnicode
; Purpose:    Event procedure for CCM_GETUNICODEFORMAT message. Texts have the encoding of the
;             object library.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the texts are wide.


Method NeoControl.OnGetUnicode,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    inc eax
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  BitClr [xsi].dCtlState, NEOS_FOCUSED or NEOS_KEYPRESSED
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, dPart:DWORD

  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED or NEOS_KEYPRESSED
    PntS2Pnt Pnt, lParam
    mov dPart, $32($OCall(xsi.PartAt, Pnt.x, Pnt.y))
    .if eax != NEO_PART_NONE
      .ifBitSet [xsi].dStyle, WS_TABSTOP
        invoke SetFocus, [xsi].hWnd
      .endif
      invoke SetCapture, [xsi].hWnd
      m2m [xsi].dPressedPart, dPart, eax
      mov [xsi].dHotPart, eax
      OCall xsi.Invalidate
      OCall xsi.PartPress, dPart, Pnt.x, Pnt.y
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnLButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, dInside:DWORD

  SetObject xsi
  mov ebx, [xsi].dPressedPart
  .if ebx != NEO_PART_NONE
    PntS2Pnt Pnt, lParam
    m2z dInside
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax == ebx
      mov dInside, TRUE
    .endif
    m2z [xsi].dPressedPart                              ;First, so that it is not a lost capture
    invoke ReleaseCapture
    OCall xsi.IsTouchInput
    .if eax != FALSE
      m2z [xsi].dHotPart                                ;The finger is gone
      BitClr [xsi].dCtlState, NEOS_HOT
    .endif
    OCall xsi.Invalidate
    OCall xsi.PartRelease, ebx, dInside                 ;Last call, see the notes
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  BitClr [xsi].dCtlState, NEOS_TRACKING or NEOS_HOT
  m2z [xsi].dHotPart
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, TME:TRACKMOUSEEVENT

  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    PntS2Pnt Pnt, lParam
    mov ebx, $32($OCall(xsi.PartAt, Pnt.x, Pnt.y))
    .if [xsi].dPressedPart != NEO_PART_NONE
      .if ebx != [xsi].dHotPart
        mov [xsi].dHotPart, ebx
        OCall xsi.Invalidate
      .endif
      OCall xsi.PartDrag, Pnt.x, Pnt.y
    .else
      OCall xsi.IsTouchInput
      .if eax == FALSE                                  ;A finger can't hover
        .ifBitClr [xsi].dCtlState, NEOS_TRACKING
          mov TME.cbSize, sizeof(TRACKMOUSEEVENT)
          mov TME.dwFlags, TME_LEAVE
          m2m TME.hwndTrack, [xsi].hWnd, xax
          m2z TME.dwHoverTime
          invoke TrackMouseEvent, addr TME
          BitSet [xsi].dCtlState, NEOS_TRACKING
        .endif
        .if ebx != [xsi].dHotPart || !([xsi].dCtlState & NEOS_HOT)
          mov [xsi].dHotPart, ebx
          BitSet [xsi].dCtlState, NEOS_HOT
          OCall xsi.Invalidate
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnNcCreate
; Purpose:    Event procedure for WM_NCCREATE message. The scrollbars of Windows are taken away
;             before the window gets its frame, the control paints its own ones. dStyle keeps the
;             style bits.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoControl.OnNcCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  mov ebx, eax
  and eax, WS_VSCROLL or WS_HSCROLL
  .if !ZERO?
    mov [xsi].dBarStyle, eax
    BitClr ebx, WS_VSCROLL or WS_HSCROLL
    invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xbx
    mov xbx, lParam
    BitClr [xbx].CREATESTRUCT.style, WS_VSCROLL or WS_HSCROLL
  .endif
  ACall xsi.OnNcCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnNcDestroy
; Purpose:    Event procedure for WM_NCDESTROY message. The object of a dialog resource control is
;             destroyed here, all others belong to the application.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnNcDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
  m2z [xsi].hWnd
  .ifBitSet [xsi].dCtlState, NEOS_RESOURCE
    Destroy xsi
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnNeoAccess
; Purpose:    Event procedure for WM_NEO_ACCESS message, sent by NeoAccess.
; Arguments:  Arg1: First message parameter, NAX_xxx.
;             Arg2: Second message parameter, depends on the request.
; Return:     eax = NAR_xxx.

Method NeoControl.OnNeoAccess, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NAX_INFO
    OCall xsi.GetAccess, lParam
    mov eax, NAR_OK
  .elseif wParam == NAX_PARTAT
    mov xbx, lParam
    OCall xsi.PartAt, [xbx].POINT.x, [xbx].POINT.y
    mov [xbx].POINT.x, eax
    mov eax, NAR_OK
  .elseif [xsi].dCtlState & NEOS_DISABLED
    mov eax, NAR_DISABLED
  .elseif wParam == NAX_FOCUS
    invoke SetFocus, [xsi].hWnd
    mov eax, NAR_OK
  .elseif wParam == NAX_SETTEXT
    OCall xsi.SetAccessText, lParam                     ;Last call, it can destroy the object
  .else
    OCall xsi.DoAccess, DWORD ptr wParam, SDWORD ptr lParam ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnQueryGesture
; Purpose:    Event procedure for WM_TABLET_QUERYSYSTEMGESTURESTATUS message. Without press-and-hold and
;             flicks the pressed state is visible as soon as the finger touches the control.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TABLET_DISABLE_PRESSANDHOLD or TABLET_DISABLE_FLICKS.

Method NeoControl.OnQueryGesture,, wParam:WPARAM, lParam:LPARAM
  mov eax, 1 or 10000h
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  BitSet [xsi].dCtlState, NEOS_FOCUSED
  OCall xsi.Invalidate
  invoke GetAncestor, [xsi].hWnd, GA_ROOT
  invoke SendMessage, xax, WM_NEO_FOCUS, [xsi].hWnd, 0  ;NeoWindow gives the focus back later
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter, font HANDLE. 0 = font of the theme.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoControl.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].hUserFont, wParam, xax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> text.
; Return:     xax = Result of DefWindowProc.

Method NeoControl.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetText, wParam, lParam
  mov xbx, xax
  OCall xsi.Invalidate
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnSetUnicode
; Purpose:    Event procedure for CCM_SETUNICODEFORMAT message. The encoding can't be changed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Encoding, like CCM_GETUNICODEFORMAT.


Method NeoControl.OnSetUnicode, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.OnGetUnicode, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnUpdateUIState
; Purpose:    Event procedure for WM_UPDATEUISTATE message.
; Arguments:  Arg1: First message parameter, LOWORD = action, HIWORD = UISF_xxx.
;             Arg2: Second message parameter.
; Return:     xax = Result of DefWindowProc.

Method NeoControl.OnUpdateUIState, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DefWindowProc, [xsi].hWnd, WM_UPDATEUISTATE, wParam, lParam
  mov xbx, xax
  mov eax, DWORD ptr wParam
  HiWord eax, ecx                                       ;ecx = UISF_xxx
  xor edx, edx
  .if ecx & UISF_HIDEFOCUS
    or edx, NEOS_HIDEFOCUS
  .endif
  .if ecx & UISF_HIDEACCEL
    or edx, NEOS_HIDEACCEL
  .endif
  .if ax == UIS_SET
    or [xsi].dCtlState, edx
  .elseif ax == UIS_CLEAR
    not edx
    and [xsi].dCtlState, edx
  .endif
  OCall xsi.Invalidate
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.OnWndPosChanging
; Purpose:    Event procedure for WM_WINDOWPOSCHANGING message. A moved control paints itself again,
;             copied pixels would be wrong if the controls in a row move over each other.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> WINDOWPOS.
; Return:     eax = Zero.

Method NeoControl.OnWndPosChanging,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  or [xdx].WINDOWPOS.flags, SWP_NOCOPYBITS
  OCall xcx.DefProc, WM_WINDOWPOSCHANGING, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PaintDots
; Purpose:    Paint a dotted line if the control has the focus and the focus mark is NFM_DOTS.
; Arguments:  Arg1: -> RECT, the line is at its inner side.
; Return:     Nothing.

Method NeoControl.PaintDots, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if eax == NEOS_FOCUSED
    OCall [xsi].pTheme::NeoTheme.GetFocusMark
    .if eax == NFM_DOTS
      invoke SetTextColor, [xsi].Canvas.hDC, 0          ;DrawFocusRect inverts the dots
      mov ebx, eax
      invoke SetBkColor, [xsi].Canvas.hDC, 0FFFFFFh
      invoke DrawFocusRect, [xsi].Canvas.hDC, pRect
      invoke SetTextColor, [xsi].Canvas.hDC, ebx
      invoke GdiFlush
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PaintFocus
; Purpose:    Paint the focus ring if the control has the focus and the keyboard is used.
; Arguments:  Arg1: -> Outer RECT of the ring.
; Return:     Nothing.

Method NeoControl.PaintFocus, uses xsi, pRect:PRECT
  SetObject xsi
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if eax == NEOS_FOCUSED
    OCall xsi.GetColor, [xsi].dBackColor
    OCall xsi.PaintFocusMark, pRect, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PaintFocusBox
; Purpose:    Paint the box of a row, cell or part that has the focus, with the same mark as a
;             control.
; Arguments:  Arg1: -> RECT of the box. The mark is inside of it.
;             Arg2: Color of the box, NTC_xxx. NTC_FACE = same as behind it.
;             Arg3: Color behind it.
; Return:     eax = FALSE if nothing was painted, with NFM_RING the box paints its own frame.

Method NeoControl.PaintFocusBox, uses xbx xdi xsi, pRect:PRECT, dFace:DWORD, BackColor:COLORREF
  local Rct:RECT, dMark:DWORD, FaceColor:COLORREF

  SetObject xsi
  mov dMark, $32($OCall([xsi].pTheme::NeoTheme.GetFocusMark))
  .if eax == NFM_RING
    xor eax, eax
    ExitMethod
  .endif
  mov eax, BackColor
  .if dFace != NTC_FACE
    OCall xsi.GetColor, dFace
  .endif
  mov FaceColor, eax
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
  .if dMark == NFM_GLOW
    OCall xsi.PaintFocusMark, xbx, BackColor
    mov ebx, $32($OCall(xsi.Scale, NEO_FOCUS_SPACE))
    neg ebx
    GrowRect Rct, ebx
    .if dFace != NTC_ACCENT && dFace != NTC_ACCENT_HOT  ;Keep the frame
      mov ebx, $32($OCall(xsi.Scale, -1))
      GrowRect Rct, ebx
      add edi, ebx
    .endif
    OCall xsi.FillBox, addr Rct, edi, FaceColor
  .else
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    OCall xsi.FillBox, addr Rct, edi, FaceColor
    OCall xsi.PaintDots, addr Rct
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PaintFocusMark
; Purpose:    Paint the focus mark of the theme. PaintFocus uses it if the control has the keyboard.
; Arguments:  Arg1: -> RECT, outer edge of the mark.
;             Arg2: Color behind it.
; Return:     Nothing.

Method NeoControl.PaintFocusMark, uses xbx xdi xsi, pRect:PRECT, BackColor:COLORREF
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dMark:DWORD, dSteps:DWORD, dStep:DWORD
  local FocusColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dMark, $32($OCall([xsi].pTheme::NeoTheme.GetFocusMark))

  .if eax == NFM_GLOW
    ;Rings of 1 pixel, from the outside to the frame of the control. Their color grows quickly
    mov FocusColor, $32($OCall(xsi.GetColor, NTC_ACCENT))
    mov dSteps, $32($OCall(xsi.Scale, NEO_FOCUS_SPACE))
    mov dStep, 1
    .repeat
      ;Part of the color = Step*(Step + 1)/((Steps + 1)*(Steps + 2))
      mov eax, dStep
      lea ecx, [eax + 1]
      imul eax, ecx
      shl eax, 8
      mov ecx, dSteps
      lea ebx, [ecx + 1]
      inc ebx
      inc ecx
      imul ecx, ebx
      xor edx, edx
      div ecx
      mov ebx, eax
      OCall [xsi].pTheme::NeoTheme.MixColors, BackColor, FocusColor, ebx
      mov ebx, dRadius
      add ebx, dSteps
      sub ebx, dStep
      inc ebx
      OCall xsi.FillBox, addr Rct, ebx, eax
      GrowRect Rct, -1
      inc dStep
      mov eax, dStep
    .until eax > dSteps
    ;The frame itself. Controls with an own frame paint it again
    OCall xsi.FillBox, addr Rct, dRadius, FocusColor
    mov ebx, dPixel
    neg ebx
    GrowRect Rct, ebx
    add ebx, dRadius
    OCall xsi.FillBox, addr Rct, ebx, BackColor

  .elseif eax == NFM_DOTS
    mov ebx, dPixel
    neg ebx
    GrowRect Rct, ebx
    OCall xsi.PaintDots, addr Rct

  .else
    ;Ring: 2 pixels thick, 1 pixel away from the face
    mov FocusColor, $32($OCall(xsi.GetColor, NTC_FOCUS))
    mov ebx, dRadius
    add ebx, dPixel
    add ebx, dPixel
    OCall xsi.FillBox, addr Rct, ebx, FocusColor
    mov ebx, dPixel
    shl ebx, 1
    neg ebx
    GrowRect Rct, ebx
    mov ebx, dRadius
    add ebx, dPixel
    OCall xsi.FillBox, addr Rct, ebx, BackColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PaintFrameEdge
; Purpose:    Paint the edge of a style with raised and sunken edges in place of a frame of 1 pixel.
; Arguments:  Arg1: -> RECT of the face inside of the frame.
;             Arg2: NEO_EDGE_xxx.
; Return:     Nothing.


Method NeoControl.PaintFrameEdge, uses xbx xsi, pRect:PRECT, dEdge:DWORD
  local Rct:RECT

  SetObject xsi
  mov xdx, [xsi].pTheme
  .if xdx != NULL && ([xdx].$Obj(NeoTheme).dState & NTS_EDGES)
    mov xbx, pRect
    CloneRect Rct, RECT ptr [xbx], xax
    mov ebx, $32($OCall(xsi.Scale, 1))
    GrowRect Rct, ebx
    OCall xsi.PaintEdge, addr Rct, dEdge
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PartAt
; Purpose:    Return the part of the control at a position. Here the client area is one part.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoControl.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, Pnt:POINT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke IsPntInRect, addr Pnt, addr Rct                ;TRUE = part 1, FALSE = NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PartCancel
; Purpose:    The capture was lost while a part was pressed.
; Arguments:  None.
; Return:     Nothing.

Method NeoControl.PartCancel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PartDrag
; Purpose:    The mouse moves while a part (dPressedPart) is pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoControl.PartDrag,, sdX:SDWORD, sdY:SDWORD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PartPress
; Purpose:    A part was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoControl.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.PartRelease
; Purpose:    A pressed part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoControl.PartRelease,, dPart:DWORD, dInside:DWORD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.RegisterClass
; Purpose:    Register the window class of a control. Called by the Startup methods of the descendants.
; Arguments:  Arg1: -> Class name.
;             Arg2: -> Window procedure.
; Return:     Nothing.

Method NeoControl.RegisterClass,, pName:PSTRING, pWndProc:POINTER
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  m2m WC.lpfnWndProc, pWndProc, xax
  m2m WC.hInstance, hInstance, xax
  m2m WC.lpszClassName, pName, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.SetAccessText
; Purpose:    A screen reader sets the text. The control is enabled and not read only.
; Arguments:  Arg1: -> Text, WIDE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoControl.SetAccessText,, pNewText:PSTRINGW
  SetObject xcx
  invoke SetWindowTextW, [xcx].hWnd, pNewText
  mov eax, NAR_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.SendCommand
; Purpose:    Send a WM_COMMAND notification to the parent.
; Arguments:  Arg1: Notification code.
; Return:     Nothing.

Method NeoControl.SendCommand, uses xbx xdi, dCode:DWORD
  SetObject xcx
  mov xbx, [xcx].hWnd
  mov xdi, $invoke(GetParent, xbx)
  invoke GetWindowLongPtr, xbx, GWL_ID
  and eax, 0FFFFh
  mov ecx, dCode
  shl ecx, 16
  or eax, ecx
  invoke SendMessage, xdi, WM_COMMAND, xax, xbx
MethodEnd
; --------------------------------------------------------------------------------------------------
; Method:     NeoControl.SendNotify
; Purpose:    Send WM_NOTIFY to the parent.
; Arguments:  Arg1: -> Structure that starts with NMHDR, NULL = only NMHDR.
;             Arg2: Code, NM_xxx.
; Return:     xax = Result of the parent.

Method NeoControl.SendNotify, uses xbx xdi xsi, pHeader:POINTER, dCode:DWORD
  local Hdr:NMHDR

  SetObject xsi
  mov xbx, pHeader
  .if xbx == NULL
    lea xbx, Hdr
  .endif
  mov xdi, [xsi].hWnd
  mov [xbx].NMHDR.hwndFrom, xdi
  mov eax, dCode
  mov [xbx].NMHDR.code, eax
  invoke GetWindowLongPtr, xdi, GWL_ID
  mov [xbx].NMHDR.idFrom, xax
  invoke GetParent, xdi
  mov xdx, xax
  invoke SendMessage, xdx, WM_NOTIFY, [xbx].NMHDR.idFrom, xbx ;Last call, it can destroy the object
MethodEnd


endif
