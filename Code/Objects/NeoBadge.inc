; ==================================================================================================
; Title:      NeoBadge.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoBadge objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoBadgeClass, "OAC_NeoBadge"
else
  externdef szNeoBadgeClass:CHR                             ;Defined in the object library
endif

DEF_NEOBADGE          textequ <DEF_NEOCONTROL>

;Styles
NBDS_ACCENT           equ   0
NBDS_NEUTRAL          equ   1
NBDS_ERROR            equ   2
NBDS_KINDMASK         equ   3
NBDS_DOT              equ   4
NBDS_HIDEZERO         equ   8

;Messages
NBDM_SETNUMBER        equ   WM_USER + 1                 ;wParam = number, lParam = limit or 0
NBDM_GETNUMBER        equ   WM_USER + 2
;wParam = face or NEO_CLR_DEFAULT, lParam = text
NBDM_SETCOLORS        equ   WM_USER + 3

ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

; --------------------------------------------------------------------------------------------------
; Object:     NeoBadge
; Purpose:    Show a number or a short text on a colored, round face, e.g. how many messages are new.
; Notes:      - The text is the window text. NBDM_SETNUMBER writes a number, 99+ if it is above its limit.
;             - NBDS_DOT shows only a dot, NBDS_HIDEZERO nothing for the number zero.
;             - It lies in the middle of its rectangle, GetIdealSize returns the size that it needs.
;             - Dialog resource: CONTROL "New", ID, "OAC_NeoBadge", 0, x, y, w, h

Object NeoBadge, NeoBadgeID, NeoControl
  VirtualMethod     GetFace,          PPOINT
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     GetFaceColor
  RedefineMethod    Paint,            PRECT
  RedefineMethod    OnNcHitTest,      WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnSetNumber,    NBDM_SETNUMBER
  VirtualEvent      OnGetNumber,    NBDM_GETNUMBER
  VirtualEvent      OnSetColors,    NBDM_SETCOLORS

  DefineVariable    dNumber,        DWORD,      0
  DefineVariable    dHidden,        DWORD,      FALSE   ;NBDS_HIDEZERO
  DefineVariable    dClrFace,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrText,       COLORREF,   0

  RedefineVariable  pClassName,     offset szNeoBadgeClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_BADGE_GAP         equ   6                           ;Beside the text at 96 DPI
NEO_BADGE_DOT         equ   10

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoBadge.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_TextControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.GetFace
; Purpose:    Return the size of the badge.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoBadge.GetFace, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  .ifBitSet [xsi].dStyle, NBDS_DOT
    OCall xsi.Scale, NEO_BADGE_DOT
    mov [xbx].POINT.x, eax
    mov [xbx].POINT.y, eax
  .else
    OCall xsi.GetLabelSize, xbx
    OCall xsi.Scale, 4
    add [xbx].POINT.y, eax
    OCall xsi.Scale, NEO_BADGE_GAP*2
    add eax, [xbx].POINT.x
    sMax eax, [xbx].POINT.y, eax                        ;A circle is the smallest badge
    mov [xbx].POINT.x, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.GetFaceColor
; Purpose:    Return the color of the badge.
; Arguments:  None.
; Return:     eax = Color of the face, edx = color of the text.

Method NeoBadge.GetFaceColor, uses xbx xdi xsi
  SetObject xsi
  mov ebx, [xsi].dStyle
  and ebx, NBDS_KINDMASK
  mov xdx, [xsi].pTheme
  mov edi, [xdx].$Obj(NeoTheme).dState
  .if [xsi].dCtlState & NEOS_DISABLED
    mov ebx, $32($OCall(xsi.GetColor, NTC_FACE_DISABLED))
    mov edi, $32($OCall(xsi.GetColor, NTC_TEXT_DISABLED))
  .elseif [xsi].dClrFace != NEO_CLR_DEFAULT
    mov ebx, [xsi].dClrFace
    mov edi, [xsi].dClrText
  .elseif ebx == NBDS_NEUTRAL
    mov ebx, $32($OCall(xsi.GetColor, NTC_FACE_PRESSED))
    mov edi, $32($OCall(xsi.GetColor, NTC_TEXT_PRESSED))
  .elseif ebx == NBDS_ERROR && !(edi & NTS_HIGHCONTRAST)
    mov ebx, $RGB(196,043,028)
    .if edi & NTS_DARK
      mov ebx, $RGB(255,108,096)
      mov edi, $RGB(000,000,000)
    .else
      mov edi, $RGB(255,255,255)
    .endif
  .else
    mov ebx, $32($OCall(xsi.GetColor, NTC_ACCENT))
    mov edi, $32($OCall(xsi.GetColor, NTC_ACCENT_TEXT))
  .endif
  mov edx, edi
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.GetIdealSize
; Purpose:    Return the best size of the control.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoBadge.GetIdealSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.GetFace, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_STATIC.

Method NeoBadge.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_STATIC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.OnGetNumber
; Purpose:    Event procedure for NBDM_GETNUMBER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoBadge.OnGetNumber,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dNumber
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The mouse goes through to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = HTTRANSPARENT.

Method NeoBadge.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  mov xax, HTTRANSPARENT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.OnSetColors
; Purpose:    Event procedure for NBDM_SETCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBadge.OnSetColors, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dClrFace, DWORD ptr wParam, eax
  m2m [xsi].dClrText, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.OnSetNumber
; Purpose:    Event procedure for NBDM_SETNUMBER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBadge.OnSetNumber, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cText[24]:CHR

  SetObject xsi
  mov eax, DWORD ptr wParam
  mov [xsi].dNumber, eax
  m2z [xsi].dHidden
  .if eax == 0
    .ifBitSet [xsi].dStyle, NBDS_HIDEZERO
      mov [xsi].dHidden, TRUE
    .endif
  .endif
  mov ecx, DWORD ptr lParam
  .if ecx != 0 && eax > ecx
    invoke wsprintf, addr cText, $OfsCStr("%u+"), ecx
  .else
    mov ecx, eax
    invoke wsprintf, addr cText, $OfsCStr("%u"), ecx
  .endif
  invoke SetWindowText, [xsi].hWnd, addr cText
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.Paint
; Purpose:    Paint the badge in the middle of the control.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoBadge.Paint, uses xbx xdi xsi, pRect:PRECT
  local FaceSize:POINT, Box:RECT, dClrText:COLORREF, dClrFace:COLORREF

  SetObject xsi
  .if [xsi].dHidden == FALSE
    mov xbx, pRect
    OCall xsi.GetFace, addr FaceSize
    mov eax, [xbx].RECT.left
    add eax, [xbx].RECT.right
    sub eax, FaceSize.x
    sar eax, 1
    mov Box.left, eax
    add eax, FaceSize.x
    mov Box.right, eax
    mov eax, [xbx].RECT.top
    add eax, [xbx].RECT.bottom
    sub eax, FaceSize.y
    sar eax, 1
    mov Box.top, eax
    add eax, FaceSize.y
    mov Box.bottom, eax
    OCall xsi.GetFaceColor
    mov dClrFace, eax
    mov dClrText, edx
    mov edi, FaceSize.y
    shr edi, 1
    OCall xsi.FillBox, addr Box, edi, dClrFace
    .ifBitClr [xsi].dStyle, NBDS_DOT
      OCall xsi.DrawLabel, addr Box, dClrText, DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.PartAt
; Purpose:    The mouse has no function here.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.

Method NeoBadge.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoBadge.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoBadgeClass, $MethodAddr(NeoBadge.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBadge.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoBadge.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoBadgeID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
