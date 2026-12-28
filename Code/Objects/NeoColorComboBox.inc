; ==================================================================================================
; Title:      NeoColorComboBox.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoColorComboBox objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoColorComboBoxClass, "OAC_NeoColorComboBox"
  CStr szNeoColorGridClass, "OAC_NeoColorGrid"
else
  externdef szNeoColorGridClass:CHR
  externdef szNeoColorComboBoxClass:CHR                     ;Defined in the object library
endif

DEF_NEOCOLORCOMBOBOX  textequ <DEF_NEOCONTROL>

;Messages, notifications and labels are the same as those of ColorComboBox and ColorComboBoxEx
ifndef CCBN_SELCHANGE
CCBN_SELCHANGE        equ   1                           ;The user picked a color
CCBN_DROPDOWN         equ   7
CCBN_CLOSEUP          equ   8
CCBM_GETCUSTCOLORS    equ   WM_USER + 110               ;Return -> 16 COLORREFs of the color dialog
CCBM_SETCUSTCOLORS    equ   WM_USER + 111               ;lParam -> 16 COLORREFs, NULL = shared array
CCBM_SETLABEL         equ   WM_USER + 116               ;wParam = CCB_LABEL_xxx, lParam -> text
CCB_LABEL_MORE        equ   0                           ;Text of the button = window caption
endif

ifndef CCBM_SETPALETTE
CCBM_SETPALETTE       equ   WM_USER + 112               ;wParam = columns/rows, lParam -> COLORREFs
CCBM_GETPALETTE       equ   WM_USER + 113               ;wParam -> 2 DWORDs or NULL, return -> COLORREFs
CCBM_SETRECENTCOLORS  equ   WM_USER + 114               ;lParam -> COLORREFs, NULL = shared array
CCBM_GETRECENTCOLORS  equ   WM_USER + 115               ;Return -> COLORREFs
CCB_LABEL_RECENT      equ   1                           ;Text above the recent colors
CCBX_COLS_MAX         equ   32                          ;Max. palette columns
CCBX_ROWS_MAX         equ   32                          ;Max. palette rows
CCBX_RECENT_MAX       equ   CCBX_COLS_MAX               ;Recent colors stored. One row is shown
endif

ifndef BM_GETCOLOR
BM_GETCOLOR           equ   WM_USER + 100
BM_SETCOLOR           equ   WM_USER + 101
endif

ifndef CLR_INVALID
CLR_INVALID           equ   0FFFFFFFFh
endif

NCC_COLS              equ   8                           ;Default palette
NCC_ROWS              equ   6


; --------------------------------------------------------------------------------------------------
; Object:     NeoColorGrid
; Purpose:    Implement the content of the popup of a NeoColorComboBox: palette, recent colors and the
;             button for the color dialog. The owner is the NeoColorComboBox.
; Notes:      - The items are numbered row by row: palette, recent colors, button.

Object NeoColorGrid, NeoColorGridID, NeoControl
  RedefineMethod    GetIdealSize,   PPOINT
  VirtualMethod     GetButtonItem
  VirtualMethod     GetCellStep
  VirtualMethod     GetItemColor,   DWORD
  VirtualMethod     GetItemRect,    DWORD, PRECT
  VirtualMethod     GetTextWidth,   PSTRING
  VirtualMethod     IsItemEnabled,  DWORD
  VirtualMethod     MoveHotItem,    DWORD
  RedefineMethod    OnMouseMove,    WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  VirtualMethod     SetHotItem,     DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  DefineVariable    pPalette,       POINTER,    NULL    ;-> dCols*dRows colors, NULL = default palette
  DefineVariable    pRecent,        POINTER,    NULL    ;-> CCBX_RECENT_MAX colors, NULL = shared
  DefineVariable    dCols,          DWORD,      NCC_COLS
  DefineVariable    dRows,          DWORD,      NCC_ROWS
  DefineVariable    dMarkItem,       DWORD,      -1
  RedefineVariable  pClassName,     offset szNeoColorGridClass
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Object:     NeoColorComboBox
; Purpose:    Implement a field that shows a color, with a palette that opens below it. It does what
;             ColorComboBox and ColorComboBoxEx do together.
; Notes:      - The parent gets WM_COMMAND with CCBN_SELCHANGE, CCBN_DROPDOWN and CCBN_CLOSEUP.
;             - BM_GETCOLOR and BM_SETCOLOR (lParam = COLORREF) read and set the color.
;             - CCBM_SETPALETTE: own palette with 1 to 32 columns and rows. The array is not copied.
;               CLR_INVALID entries stay empty. lParam = NULL restores the default palette, 8 x 6.
;             - Every picked color moves to the front of the recent colors. They are shared by all
;               instances. CCBM_SETRECENTCOLORS uses an array of the application, e.g. to save it, with
;               CCBX_RECENT_MAX entries. Unused ones must be CLR_INVALID.
;             - CCBM_SETCUSTCOLORS does the same for the 16 custom colors of the color dialog.
;             - Texts: CCBM_SETLABEL or SetLabel with CCB_LABEL_MORE ("More colors...", the caption of
;               the window) and CCB_LABEL_RECENT ("Recent"). NULL or an empty text restores them.
;             - Keyboard: F4, Alt + arrow, space bar or Down open the palette. The arrows move, Enter
;               and the space bar pick, Esc closes.
;             - The button below the palette opens NeoColorDialog. The program needs NeoDialog, NeoColorPanel
;               and NeoColorDialog before this object, and the objects that NeoColorDialog lists.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoColorComboBox", WS_TABSTOP, x, y, w, h

Object NeoColorComboBox, NeoColorComboBoxID, NeoControl
  VirtualMethod     AddRecentColor, COLORREF
  VirtualMethod     CloseUp
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  VirtualMethod     DropDown
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetLabel,       DWORD
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnEnable,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  VirtualMethod     PickColor,      COLORREF
  VirtualMethod     PickItem,       DWORD
  VirtualMethod     SetLabel,       DWORD, PSTRING
  VirtualMethod     ShowColorDialog
  StaticMethod      Startup
  VirtualMethod     Toggle
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnColorGet,     BM_GETCOLOR
  VirtualEvent      OnColorSet,     BM_SETCOLOR
  VirtualEvent      OnGetCustColors,CCBM_GETCUSTCOLORS
  VirtualEvent      OnSetCustColors,CCBM_SETCUSTCOLORS
  VirtualEvent      OnGetPalette,   CCBM_GETPALETTE
  VirtualEvent      OnSetPalette,   CCBM_SETPALETTE
  VirtualEvent      OnGetRecent,    CCBM_GETRECENTCOLORS
  VirtualEvent      OnSetRecent,    CCBM_SETRECENTCOLORS
  VirtualEvent      OnSetLabel,     CCBM_SETLABEL
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnPopupEnd,     WM_NEO_POPUPEND

  Embed             Popup,          NeoPopup
  Embed             Grid,           NeoColorGrid
  DefineVariable    Color,          COLORREF,   $RGB(000,000,255)
  DefineVariable    pCustColors,    POINTER,    NULL    ;-> 16 custom colors, NULL = shared
  DefineVariable    pMoreLabel,     PSTRING,    NULL    ;Own copies, NULL = default text
  DefineVariable    pRecentLabel,   PSTRING,    NULL
  RedefineVariable  pClassName,     offset szNeoColorComboBoxClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NCC_CELL              equ   20                          ;Color + gap at 96 DPI
NCC_CELL_TOUCH        equ   40
NCC_MARGIN            equ   10                          ;Margin at 96 DPI, 3 pixels are the ring
NCC_ARROW             equ   26                          ;Width of the arrow at 96 DPI

CStr szNeoColorMore,   "More colors..."
CStr szNeoColorRecent, "Recent"

.const
NCC_Palette label COLORREF
  COLORREF $RGB(255,255,255), $RGB(255,192,192), $RGB(255,224,192), $RGB(255,255,192)
  COLORREF $RGB(192,255,192), $RGB(192,255,255), $RGB(192,192,255), $RGB(255,192,255)
  COLORREF $RGB(224,224,224), $RGB(255,128,128), $RGB(255,192,128), $RGB(255,255,128)
  COLORREF $RGB(128,255,128), $RGB(128,255,255), $RGB(128,128,255), $RGB(255,128,255)
  COLORREF $RGB(192,192,192), $RGB(255,000,000), $RGB(255,128,000), $RGB(255,255,000)
  COLORREF $RGB(000,255,000), $RGB(000,255,255), $RGB(000,000,255), $RGB(255,000,255)
  COLORREF $RGB(128,128,128), $RGB(192,000,000), $RGB(192,096,000), $RGB(192,192,000)
  COLORREF $RGB(000,192,000), $RGB(000,192,192), $RGB(000,000,192), $RGB(192,000,192)
  COLORREF $RGB(064,064,064), $RGB(128,000,000), $RGB(128,064,000), $RGB(128,128,000)
  COLORREF $RGB(000,128,000), $RGB(000,128,128), $RGB(000,000,128), $RGB(128,000,128)
  COLORREF $RGB(000,000,000), $RGB(064,000,000), $RGB(064,032,000), $RGB(064,064,000)
  COLORREF $RGB(000,064,000), $RGB(000,064,064), $RGB(000,000,064), $RGB(064,000,064)

.data
NCC_CustColors  COLORREF  16 dup(00FFFFFFh)             ;Custom colors shared by all instances
NCC_Recent      COLORREF  CCBX_RECENT_MAX dup(CLR_INVALID) ;Recent colors shared by all instances

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetButtonItem
; Purpose:    Return the item number of the button.
; Arguments:  None.
; Return:     eax = Item.

Method NeoColorGrid.GetButtonItem, uses xsi
  SetObject xsi
  mov eax, [xsi].dRows
  inc eax                                               ;Recent colors
  mul [xsi].dCols
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetCellStep
; Purpose:    Return the size of a color with its gap.
; Arguments:  None.
; Return:     eax = Size in pixels.

Method NeoColorGrid.GetCellStep
  SetObject xcx
  mov xdx, [xcx].pTheme
  mov eax, NCC_CELL
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NCC_CELL_TOUCH
  .endif
  OCall xcx.Scale, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetIdealSize
; Purpose:    Return the size of the content.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoColorGrid.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local Rct:RECT, dWidth:DWORD

  SetObject xsi
  mov ebx, $32($OCall(xsi.GetCellStep))
  mov eax, [xsi].dCols
  mul ebx
  mov dWidth, eax
  OCall [xsi].pOwner::NeoColorComboBox.GetLabel, CCB_LABEL_MORE
  mov xbx, xax
  OCall xsi.GetTextWidth, xbx
  mov ebx, eax
  OCall xsi.Scale, 24
  add eax, ebx
  .if eax < dWidth
    mov eax, dWidth
  .endif
  mov dWidth, eax
  OCall xsi.Scale, 2*NCC_MARGIN
  add dWidth, eax
  mov ebx, $32($OCall(xsi.GetButtonItem))
  OCall xsi.GetItemRect, ebx, addr Rct
  OCall xsi.Scale, NCC_MARGIN
  add eax, Rct.bottom
  mov xbx, pSize
  mov [xbx].POINT.y, eax
  m2m [xbx].POINT.x, dWidth, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetItemColor
; Purpose:    Return the color of an item.
; Arguments:  Arg1: Item.
; Return:     eax = Color or CLR_INVALID.

Method NeoColorGrid.GetItemColor, uses xsi, dItem:DWORD
  SetObject xsi
  mov eax, [xsi].dCols
  mul [xsi].dRows
  mov ecx, dItem
  .if ecx < eax
    mov xdx, [xsi].pPalette
    .if xdx == NULL
      lea xdx, NCC_Palette
    .endif
    mov eax, [xdx + sizeof(COLORREF)*xcx]
  .else
    sub ecx, eax
    mov eax, CLR_INVALID
    .if ecx < [xsi].dCols
      mov xdx, [xsi].pRecent
      .if xdx == NULL
        lea xdx, NCC_Recent
      .endif
      mov eax, [xdx + sizeof(COLORREF)*xcx]
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetItemRect
; Purpose:    Return the area of an item.
; Arguments:  Arg1: Item.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoColorGrid.GetItemRect, uses xbx xdi xsi, dItem:DWORD, pRect:PRECT
  local dStep:DWORD, dMargin:DWORD, dCol:DWORD, Client:RECT

  SetObject xsi
  mov xbx, pRect
  mov dStep, $32($OCall(xsi.GetCellStep))
  mov dMargin, $32($OCall(xsi.Scale, NCC_MARGIN))
  mov edi, $32($OCall(xsi.GetButtonItem))
  mov eax, dItem
  xor edx, edx
  div [xsi].dCols
  mov dCol, edx
  mov ecx, eax                                          ;Row
  mul dStep
  add eax, dMargin
  mov [xbx].RECT.top, eax
  .if ecx >= [xsi].dRows
    OCall xsi.Scale, 22                                 ;Label of the recent colors
    add [xbx].RECT.top, eax
  .endif
  invoke GetClientRect, [xsi].hWnd, addr Client
  .if dItem >= edi
    ;Button
    OCall xsi.Scale, 6
    add [xbx].RECT.top, eax
    m2m [xbx].RECT.left, dMargin, eax
    mov ecx, Client.right
    sub ecx, eax
    mov [xbx].RECT.right, ecx
    mov xcx, [xsi].pTheme
    mov eax, NEO_TARGET_MOUSE - 6
    .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
      mov eax, NEO_TARGET_TOUCH - 6
    .endif
    OCall xsi.Scale, eax
  .else
    ;The colors are centered
    mov eax, [xsi].dCols
    mul dStep
    mov ecx, Client.right
    sub ecx, eax
    sar ecx, 1
    mov edi, ecx
    mov eax, dCol
    mul dStep
    add eax, edi
    mov [xbx].RECT.left, eax
    add eax, dStep
    mov [xbx].RECT.right, eax
    mov eax, dStep
  .endif
  add eax, [xbx].RECT.top
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.GetTextWidth
; Purpose:    Return the width of a text.
; Arguments:  Arg1: -> Text.
; Return:     eax = Pixels.

Method NeoColorGrid.GetTextWidth, uses xsi, pText:PSTRING
  local hDC:HDC, hPrevFont:HFONT, Rct:RECT

  SetObject xsi
  invoke MemZero, addr Rct, sizeof(RECT)
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke DrawText, hDC, pText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov eax, Rct.right
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.IsItemEnabled
; Purpose:    Check if an item can be picked.
; Arguments:  Arg1: Item.
; Return:     eax = TRUE or FALSE.

Method NeoColorGrid.IsItemEnabled, uses xsi, dItem:DWORD
  SetObject xsi
  OCall xsi.GetButtonItem
  .if eax == dItem
    mov eax, TRUE
  .else
    OCall xsi.GetItemColor, dItem
    .if eax == CLR_INVALID
      xor eax, eax
    .else
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.MoveHotItem
; Purpose:    Move the hot item with the arrow keys. The button is always enabled, so the loops end.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method NeoColorGrid.MoveHotItem, uses xbx xdi xsi, dKey:DWORD
  local dButton:DWORD, dFirstRecent:DWORD

  SetObject xsi
  mov dButton, $32($OCall(xsi.GetButtonItem))
  sub eax, [xsi].dCols
  mov dFirstRecent, eax
  mov ebx, [xsi].dMarkItem
  .if ebx > dButton
    mov ebx, dButton                                    ;None: start at the first color
    mov dKey, VK_RIGHT
  .elseif ebx == dButton && dKey == VK_DOWN
    mov dKey, VK_RIGHT
  .endif
  .repeat
    .if dKey == VK_LEFT
      .if ebx == 0
        mov ebx, dButton
      .else
        dec ebx
      .endif
    .elseif dKey == VK_RIGHT
      .if ebx == dButton
        xor ebx, ebx
      .else
        inc ebx
      .endif
    .elseif dKey == VK_UP
      .if ebx < [xsi].dCols
        mov ebx, dButton
      .else
        sub ebx, [xsi].dCols
      .endif
    .else
      add ebx, [xsi].dCols
      .if ebx > dButton
        mov ebx, dButton
      .elseif ebx >= dFirstRecent && ebx < dButton
        ;Empty place in the recent row: the last color before it, else the button
        mov edi, ebx
        mov ebx, dButton
        .while TRUE
          OCall xsi.IsItemEnabled, edi
          .if eax != FALSE
            mov ebx, edi
            .break
          .endif
          .break .if edi == dFirstRecent
          dec edi
        .endw
      .endif
    .endif
    OCall xsi.IsItemEnabled, ebx
  .until eax != FALSE
  OCall xsi.SetHotItem, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorGrid.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam
  mov eax, [xsi].dHotPart
  .if eax != NEO_PART_NONE
    dec eax
    OCall xsi.SetHotItem, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.Paint
; Purpose:    Paint the palette, the recent colors and the button.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoColorGrid.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dButton:DWORD, dColor:COLORREF, dClrMark:DWORD, dInner:DWORD
  local hPrevFont:HFONT, pLabel:PSTRING, dClrFace:DWORD, dClrText:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dButton, $32($OCall(xsi.GetButtonItem))
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT

  ;Border and face
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_POPUP_RING))
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_BORDER
  OCall xsi.FillBox, addr Rct, 0, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_FACE
  OCall xsi.FillBox, addr Rct, 0, eax

  ;Colors
  xor edi, edi
  .while edi < dButton
    OCall xsi.GetItemColor, edi
    mov dColor, eax
    mov eax, dButton
    sub eax, [xsi].dCols                                ;First recent color
    .if dColor != CLR_INVALID || edi >= eax
      OCall xsi.GetItemRect, edi, addr Rct
      mov dClrMark, NTC_FACE
      .if dColor != CLR_INVALID
        .if edi == [xsi].dMarkItem
          mov dClrMark, NTC_ACCENT
        .else
          mov xax, [xsi].pOwner
          mov eax, [xax].$Obj(NeoColorComboBox).Color
          .if eax == dColor
            mov dClrMark, NTC_TEXT
          .endif
        .endif
      .endif
      mov ebx, dPixel
      neg ebx
      .if dClrMark != NTC_FACE
        ;Ring of 2 pixels, 1 pixel away from the color
        OCall xsi.GetColor, dClrMark
        OCall xsi.FillBox, addr Rct, dRadius, eax
        shl ebx, 1
        GrowRect Rct, ebx
        mov eax, dRadius
        sub eax, dPixel
        mov dInner, eax
        OCall xsi.GetColor, NTC_FACE
        OCall xsi.FillBox, addr Rct, dInner, eax
        sar ebx, 1
        GrowRect Rct, ebx
      .else
        shl ebx, 1
        GrowRect Rct, ebx
        sar ebx, 1
      .endif
      OCall xsi.GetColor, NTC_BORDER
      OCall xsi.FillBox, addr Rct, dPixel, eax
      GrowRect Rct, ebx
      mov eax, dColor
      .if eax == CLR_INVALID
        OCall xsi.GetColor, NTC_FACE
      .endif
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif
    inc edi
  .endw

  ;Label of the recent colors
  mov ebx, dButton
  sub ebx, [xsi].dCols
  OCall xsi.GetItemRect, ebx, addr Rct
  mov eax, Rct.top
  mov Rct.bottom, eax
  OCall xsi.Scale, 22
  sub Rct.top, eax
  mov xbx, pRect
  m2m Rct.right, [xbx].RECT.right, eax
  add Rct.left, 2
  OCall [xsi].pOwner::NeoColorComboBox.GetLabel, CCB_LABEL_RECENT
  mov pLabel, xax
  OCall xsi.GetColor, NTC_TEXT
  invoke SetTextColor, [xsi].Canvas.hDC, eax
  invoke DrawText, [xsi].Canvas.hDC, pLabel, -1, addr Rct, \
                   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke GdiFlush

  ;Button
  OCall xsi.GetItemRect, dButton, addr Rct
  mov eax, dButton
  .if eax == [xsi].dMarkItem
    mov dClrFace, NTC_ACCENT
    mov dClrText, NTC_ACCENT_TEXT
    .if [xsi].dPressedPart != NEO_PART_NONE
      mov dClrFace, NTC_ACCENT_PRESSED
    .endif
    OCall xsi.GetColor, dClrFace
    OCall xsi.FillBox, addr Rct, dRadius, eax
  .else
    mov dClrText, NTC_TEXT
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, dRadius, eax
    mov ebx, dPixel
    neg ebx
    GrowRect Rct, ebx
    OCall xsi.GetColor, NTC_FACE
    mov ebx, dRadius
    sub ebx, dPixel
    OCall xsi.FillBox, addr Rct, ebx, eax
  .endif
  OCall [xsi].pOwner::NeoColorComboBox.GetLabel, CCB_LABEL_MORE
  mov pLabel, xax
  OCall xsi.GetColor, dClrText
  invoke SetTextColor, [xsi].Canvas.hDC, eax
  invoke DrawText, [xsi].Canvas.hDC, pLabel, -1, addr Rct, \
                   DT_SINGLELINE or DT_VCENTER or DT_CENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.PartAt
; Purpose:    Return the part at a position, item + 1.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoColorGrid.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, Pnt:POINT, dButton:DWORD

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov dButton, $32($OCall(xsi.GetButtonItem))
  xor ebx, ebx
  .while ebx <= dButton
    OCall xsi.GetItemRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      OCall xsi.IsItemEnabled, ebx
      .if eax != FALSE
        lea eax, [ebx + 1]
      .endif
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.PartRelease
; Purpose:    Pick the item.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoColorGrid.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    mov eax, dPart
    dec eax
    OCall [xcx].pOwner::NeoColorComboBox.PickItem, eax  ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.SetHotItem
; Purpose:    Mark an item.
; Arguments:  Arg1: Item, -1 = none.
; Return:     Nothing.

Method NeoColorGrid.SetHotItem,, dItem:DWORD
  SetObject xcx
  mov eax, dItem
  .if eax != [xcx].dMarkItem
    mov [xcx].dMarkItem, eax
    OCall xcx.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorGrid.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoColorGridClass, $MethodAddr(NeoColorGrid.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorGrid.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoColorGrid.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoColorGridID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.AddRecentColor
; Purpose:    Move a color to the front of the recent colors.
; Arguments:  Arg1: Color.
; Return:     Nothing.

Method NeoColorComboBox.AddRecentColor, uses xdi xsi, NewColor:COLORREF
  SetObject xsi
  mov xdi, [xsi].Grid.pRecent
  .if xdi == NULL
    lea xdi, NCC_Recent
  .endif
  mov eax, NewColor
  .if eax != CLR_INVALID
    ;Find the place to fill: the one with the same color, else the last one
    xor ecx, ecx
    .while ecx < CCBX_RECENT_MAX - 1
      .break .if eax == [xdi + sizeof(COLORREF)*xcx]
      inc ecx
    .endw
    ;Move the newer colors
    .while ecx != 0
      mov edx, [xdi + sizeof(COLORREF)*xcx - sizeof(COLORREF)]
      mov [xdi + sizeof(COLORREF)*xcx], edx
      dec ecx
    .endw
    mov [xdi], eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.CloseUp
; Purpose:    Close the palette.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.CloseUp, uses xsi
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    OCall [xsi].Popup::NeoPopup.Close
    OCall xsi.Invalidate
    OCall xsi.SendCommand, CCBN_CLOSEUP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Not used.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoColorComboBox.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_EXPAND
    .if [xsi].Popup.dOpen == FALSE
      invoke PostMessage, [xsi].hWnd, WM_KEYDOWN, VK_F4, 0
    .endif
    mov eax, NAR_OK
  .elseif dAction == NAX_COLLAPSE
    invoke PostMessage, [xsi].hWnd, WM_NEO_POPUPEND, 0, 0
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.Done, uses xsi
  SetObject xsi
  OCall [xsi].Grid::NeoColorGrid.Done
  OCall [xsi].Popup::NeoPopup.Done
  invoke StrDispose, [xsi].pMoreLabel
  invoke StrDispose, [xsi].pRecentLabel
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.DropDown
; Purpose:    Open the palette.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.DropDown, uses xbx xdi xsi
  local Rct:RECT, GridSize:POINT, dRing:DWORD

  SetObject xsi
  .if [xsi].Popup.dOpen == FALSE && !([xsi].dCtlState & NEOS_DISABLED)
    mov xbx, [xsi].hWnd
    OCall xsi.SendCommand, CCBN_DROPDOWN
    invoke IsWindow, xbx
    .if eax == FALSE
      ExitMethod
    .endif
    mov xax, [xsi].pTheme
    .if xax != [xsi].Popup.pTheme
      OCall [xsi].Popup::NeoPopup.SetTheme, xax
      OCall [xsi].Grid::NeoColorGrid.SetTheme, [xsi].pTheme
    .endif
    ;Mark the current color
    mov edi, -1
    OCall [xsi].Grid::NeoColorGrid.GetButtonItem
    mov ebx, eax
    .while ebx != 0
      dec ebx
      OCall [xsi].Grid::NeoColorGrid.GetItemColor, ebx
      .if eax == [xsi].Color
        mov edi, ebx
      .endif
    .endw
    OCall [xsi].Grid::NeoColorGrid.SetHotItem, edi

    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov dRing, $32($OCall(xsi.Scale, NEO_POPUP_RING))
    mov ebx, eax
    neg ebx
    GrowRect Rct, ebx
    OCall [xsi].Grid::NeoColorGrid.GetIdealSize, addr GridSize
    mov eax, dRing                                      ;The ring is outside of the popup
    shl eax, 1
    sub GridSize.x, eax
    sub GridSize.y, eax
    mov ebx, Rct.right
    sub ebx, Rct.left
    .if ebx < GridSize.x
      mov ebx, GridSize.x
    .endif
    OCall [xsi].Popup::NeoPopup.Open, addr Rct, ebx, GridSize.y
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.GetAccess
; Purpose:    Describe the control for screen readers. The color is a part of the name.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoColorComboBox.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_ComboBoxControlTypeId
  BitSet [xbx].dPatterns, NAP_EXPAND
  .if [xsi].Popup.dOpen != FALSE
    BitSet [xbx].dFlags, NAF_EXPANDED
  .endif
  .if [xbx].pName != NULL
    BitSet [xbx].dFlags, NAF_NAME
    OCall xsi.GetLabelName, [xbx].pName
    invoke StrLengthW, [xbx].pName
    .if eax > 240
      mov eax, 240
    .endif
    mov xdi, [xbx].pName
    lea xdi, [xdi + sizeof(CHRW)*xax]
    ;COLORREF -> " #RRGGBB"
    mov DWORD ptr [xdi], 00230020h
    add xdi, 4
    mov ecx, [xsi].Color
    bswap ecx                                           ;RRGGBB00
    mov ebx, 6
    .repeat
      rol ecx, 4
      mov eax, ecx
      and eax, 0Fh
      .if eax > 9
        add eax, "A" - "0" - 10
      .endif
      add eax, "0"
      mov [xdi], ax
      add xdi, 2
      dec ebx
    .until ebx == 0
    mov WORD ptr [xdi], 0
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.GetLabel
; Purpose:    Return the text of a label.
; Arguments:  Arg1: CCB_LABEL_MORE or CCB_LABEL_RECENT.
; Return:     xax -> Text, NULL if the index is not valid.

Method NeoColorComboBox.GetLabel,, dIndex:DWORD
  SetObject xcx
  .if dIndex == CCB_LABEL_MORE
    mov xax, [xcx].pMoreLabel
    .if xax == NULL
      mov xax, offset szNeoColorMore
    .endif
  .elseif dIndex == CCB_LABEL_RECENT
    mov xax, [xcx].pRecentLabel
    .if xax == NULL
      mov xax, offset szNeoColorRecent
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnColorGet
; Purpose:    Event procedure for BM_GETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoColorComboBox.OnColorGet,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Color
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnColorSet
; Purpose:    Event procedure for BM_SETCOLOR message. No notification is sent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, COLORREF.
; Return:     eax = Zero.

Method NeoColorComboBox.OnColorSet, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].Color, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  mov xbx, lParam
  OCall xsi.SetLabel, CCB_LABEL_MORE, [xbx].CREATESTRUCT.lpszName
  OCall [xsi].Popup::NeoPopup.Init, xsi, [xsi].hWnd
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  OCall [xsi].Grid::NeoColorGrid.Init, xsi, [xsi].Popup.hWnd, addr Def
  m2m [xsi].Popup.hContent, [xsi].Grid.hWnd, xax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  ACall xsi.OnEnable, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnGetCustColors
; Purpose:    Event procedure for CCBM_GETCUSTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax -> 16 COLORREFs.

Method NeoColorComboBox.OnGetCustColors,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].pCustColors
  .if xax == NULL
    lea xax, NCC_CustColors
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. The open palette needs Enter and Esc.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoColorComboBox.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS
  mov xcx, lParam
  .if xcx != NULL && [xsi].Popup.dOpen != FALSE
    .if [xcx].MSG.message == WM_KEYDOWN
      .if [xcx].MSG.wParam == VK_RETURN || [xcx].MSG.wParam == VK_ESCAPE
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnGetPalette
; Purpose:    Event procedure for CCBM_GETPALETTE message.
; Arguments:  Arg1: First message parameter, -> 2 DWORDs for columns and rows, or NULL.
;             Arg2: Second message parameter.
; Return:     xax -> Colors, row by row.

Method NeoColorComboBox.OnGetPalette, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, wParam
  .if xcx != NULL
    m2m DWORD ptr [xcx], [xsi].Grid.dCols, eax
    m2m DWORD ptr [xcx + sizeof(DWORD)], [xsi].Grid.dRows, eax
  .endif
  mov xax, [xsi].Grid.pPalette
  .if xax == NULL
    lea xax, NCC_Palette
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnGetRecent
; Purpose:    Event procedure for CCBM_GETRECENTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax -> CCBX_RECENT_MAX COLORREFs, newest first.

Method NeoColorComboBox.OnGetRecent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].Grid.pRecent
  .if xax == NULL
    lea xax, NCC_Recent
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if [xsi].Popup.dOpen == FALSE
    .if ebx == VK_F4 || ebx == VK_SPACE || ebx == VK_DOWN
      OCall xsi.DropDown
    .endif
  .elseif ebx == VK_ESCAPE || ebx == VK_F4
    OCall xsi.CloseUp
  .elseif ebx == VK_RETURN || ebx == VK_SPACE
    OCall xsi.PickItem, [xsi].Grid.dMarkItem             ;Last call, it can destroy the object
  .elseif ebx >= VK_LEFT && ebx <= VK_DOWN
    OCall [xsi].Grid::NeoColorGrid.MoveHotItem, ebx
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnPopupEnd
; Purpose:    Event procedure for WM_NEO_POPUPEND message, a click outside of the palette.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnPopupEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseUp
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSetCustColors
; Purpose:    Event procedure for CCBM_SETCUSTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnSetCustColors,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].pCustColors, lParam, xax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSetLabel
; Purpose:    Event procedure for CCBM_SETLABEL message.
; Arguments:  Arg1: First message parameter, CCB_LABEL_xxx.
;             Arg2: Second message parameter, -> text.
; Return:     eax = TRUE if the index is valid.

Method NeoColorComboBox.OnSetLabel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetLabel, DWORD ptr wParam, PSTRING ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSetPalette
; Purpose:    Event procedure for CCBM_SETPALETTE message.
; Arguments:  Arg1: First message parameter, columns (LOWORD) and rows (HIWORD).
;             Arg2: Second message parameter, -> colors, NULL = default palette.
; Return:     eax = TRUE if the size is valid.

Method NeoColorComboBox.OnSetPalette, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, NCC_COLS
  mov edi, NCC_ROWS
  .if lParam != NULL
    mov eax, DWORD ptr wParam
    movzx ebx, ax
    shr eax, 16
    mov edi, eax
  .endif
  .if ebx == 0 || ebx > CCBX_COLS_MAX || edi == 0 || edi > CCBX_ROWS_MAX
    xor eax, eax
  .else
    OCall xsi.CloseUp
    mov [xsi].Grid.dCols, ebx
    mov [xsi].Grid.dRows, edi
    m2m [xsi].Grid.pPalette, lParam, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSetRecent
; Purpose:    Event procedure for CCBM_SETRECENTCOLORS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnSetRecent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  m2m [xsi].Grid.pRecent, lParam, xax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message. It is the text of the button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoColorComboBox.OnSetText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SetLabel, CCB_LABEL_MORE, PSTRING ptr lParam
  ACall xsi.OnSetText, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt + arrow opens and closes the palette.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorComboBox.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam      ;Always, otherwise Alt opens the menu
  .if wParam == VK_DOWN || wParam == VK_UP
    OCall xsi.Toggle                                    ;Last call, it can destroy the object
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.Paint
; Purpose:    Paint the field with the color.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoColorComboBox.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dClrText:DWORD, dClrBorder:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_POPUP_RING))
  GrowRect Rct, ebx
  mov dClrBorder, NTC_BORDER
  mov dClrText, NTC_TEXT
  mov edi, NTC_FACE
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    mov edi, NTC_FACE_DISABLED
  .elseif [xsi].dHotPart != NEO_PART_NONE || [xsi].Popup.dOpen != FALSE
    mov dClrBorder, NTC_BORDER_HOT
    mov edi, NTC_FACE_HOT
  .endif
  OCall xsi.GetFrameColor, dClrBorder
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, edi
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax

  ;Color
  mov ebx, $32($OCall(xsi.Scale, -4))
  GrowRect Rct, ebx
  OCall xsi.Scale, NCC_ARROW - 5
  sub Rct.right, eax
  OCall xsi.GetColor, dClrBorder
  OCall xsi.FillBox, addr Rct, dPixel, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    OCall xsi.GetColor, NTC_FACE_DISABLED
  .else
    mov eax, [xsi].Color
  .endif
  OCall xsi.FillBox, addr Rct, 0, eax

  ;Arrow
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.Scale, NEO_POPUP_RING
  sub Rct.right, eax
  OCall xsi.Scale, NCC_ARROW
  mov ecx, Rct.right
  sub ecx, eax
  mov Rct.left, ecx
  OCall xsi.GetColor, dClrText
  OCall xsi.DrawArrow, addr Rct, NEO_ARROW_DOWN, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.PartPress
; Purpose:    Open or close the palette.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoColorComboBox.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xcx
  OCall xcx.Toggle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.PickColor
; Purpose:    The user has chosen a color.
; Arguments:  Arg1: Color.
; Return:     Nothing.

Method NeoColorComboBox.PickColor, uses xsi, NewColor:COLORREF
  SetObject xsi
  OCall xsi.AddRecentColor, NewColor                    ;First, the parent may read the list
  m2m [xsi].Color, NewColor, eax
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
  OCall xsi.SendCommand, CCBN_SELCHANGE                 ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.PickItem
; Purpose:    The user has chosen an item of the palette.
; Arguments:  Arg1: Item.
; Return:     Nothing.

Method NeoColorComboBox.PickItem, uses xbx xdi xsi, dItem:DWORD
  SetObject xsi
  mov edi, $32($OCall([xsi].Grid::NeoColorGrid.GetButtonItem))
  .if edi >= dItem
    mov ebx, $32($OCall([xsi].Grid::NeoColorGrid.GetItemColor, dItem))
    .if edi == dItem
      OCall xsi.CloseUp
      OCall xsi.ShowColorDialog
    .elseif ebx != CLR_INVALID
      OCall xsi.CloseUp
      OCall xsi.PickColor, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.SetLabel
; Purpose:    Set the text of a label.
; Arguments:  Arg1: CCB_LABEL_MORE or CCB_LABEL_RECENT.
;             Arg2: -> Text, copied. NULL or empty = default text.
; Return:     eax = TRUE if the index is valid.

Method NeoColorComboBox.SetLabel, uses xbx xdi xsi, dIndex:DWORD, pText:PSTRING
  SetObject xsi
  lea xbx, [xsi].pMoreLabel
  .if dIndex == CCB_LABEL_RECENT
    lea xbx, [xsi].pRecentLabel
  .elseif dIndex != CCB_LABEL_MORE
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.CloseUp                                     ;Its size depends on the text
  invoke StrDispose, POINTER ptr [xbx]
  m2z POINTER ptr [xbx]
  mov xdi, pText
  .if xdi != NULL && CHR ptr [xdi] != 0
    invoke StrNew, xdi
    mov [xbx], xax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.ShowColorDialog
; Purpose:    Show NeoColorDialog.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.ShowColorDialog, uses xbx xdi xsi
  local NewColor:COLORREF, pDialog:POINTER, dDone:DWORD, pColors:POINTER

  SetObject xsi
  m2z dDone
  m2m NewColor, [xsi].Color, eax
  OCall xsi.OnGetCustColors, 0, 0
  mov pColors, xax
  mov pDialog, $New(NeoColorDialog)
  .if xax != NULL
    mov xdi, xax
    mov xbx, $invoke(GetAncestor, [xsi].hWnd, GA_ROOT)
    OCall xdi::NeoColorDialog.Init, xsi, xbx, NULL
    mov dDone, $32($OCall(xdi::NeoColorDialog.Choose, addr NewColor, NULL, pColors))
    Destroy pDialog
  .endif
  invoke SetFocus, [xsi].hWnd
  .if dDone != FALSE
    OCall xsi.PickColor, NewColor                       ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.Toggle
; Purpose:    Open or close the palette.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.Toggle
  SetObject xcx
  .if [xcx].Popup.dOpen == FALSE
    OCall xcx.DropDown
  .else
    OCall xcx.CloseUp
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorComboBox.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoColorComboBoxClass, $MethodAddr(NeoColorComboBox.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorComboBox.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoColorComboBox.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoColorComboBoxID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
