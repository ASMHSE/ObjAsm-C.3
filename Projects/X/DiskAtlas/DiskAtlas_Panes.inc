; ==================================================================================================
; Title:      DiskAtlas_Panes.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    Panes "Details" and "File types".
; Notes:      - Both only show what the application enters in their variables.
; ==================================================================================================


AtlasDetailsID      equ   900037                        ;Used only in this application
AtlasTypesID        equ   900038

ADN_OPEN            equ   1                             ;Buttons of the details: also the parts
ADN_EXPLORER        equ   2
ADN_COPY            equ   3
ADN_COUNT           equ   3
ATN_CHOOSE          equ   1                             ;Another line of the types was chosen
DETAIL_ROWS         equ   5
DETAIL_CHARS        equ   300

CStr szAtlasDetailsClass, "OAC_AtlasDetails"
CStr szAtlasTypesClass,   "OAC_AtlasTypes"

Object AtlasDetails, AtlasDetailsID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szAtlasDetailsClass
  DefineVariable    bButtons,       DWORD,    FALSE     ;The buttons can be used
  DefineVariable    bOpen,          DWORD,    FALSE     ;Also the first one
  DefineVariable    dHueColor,      DWORD,    0         ;Color of the mark
  DefineVariable    dShare,         DWORD,    0         ;Part of the view, 0 to 1000
  DefineVariable    cName,          CHR,      DETAIL_CHARS dup(0)
  DefineVariable    cKind,          CHR,      64 dup(0)
  DefineVariable    cRows,          CHR,      DETAIL_ROWS*64 dup(0) ;Values, see DetailNames
  DefineVariable    cPath,          CHR,      ROOT_CHARS dup(0)
  DefineVariable    Buttons,        RECT,     ADN_COUNT dup({})
ObjectEnd

Object AtlasTypes, AtlasTypesID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN

  RedefineVariable  pClassName,     offset szAtlasTypesClass
  DefineVariable    dFirst,         DWORD,    0         ;HUE_xxx of the first line
  DefineVariable    dLines,         DWORD,    TYPE_COUNT
  DefineVariable    dCurrent,       DWORD,    0         ;Line of the keyboard
  DefineVariable    dOnly,          DWORD,    -1        ;Chosen HUE_xxx, -1 = all
  DefineVariable    dLineHigh,      DWORD,    1
  DefineVariable    dHeadHigh,      DWORD,    0
  DefineVariable    qTotal,         QWORD,    0
  DefineVariable    Sums,           ATLASSUM, HUE_COUNT dup({})
ObjectEnd

.const
CStr szDetail0, "Size"
CStr szDetail1, "Share"
CStr szDetail2, "Files"
CStr szDetail3, "Changed"
CStr szDetail4, "Items"
CStr szButton1, "Open"
CStr szButton2, "Show in Explorer"
CStr szButton3, "Copy path"
DetailNames     POINTER   offset szDetail0, offset szDetail1, offset szDetail2, offset szDetail3, offset szDetail4
DetailButtons   POINTER   offset szButton1, offset szButton2, offset szButton3

.code
; --------------------------------------------------------------------------------------------------
; Method:     AtlasDetails.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method AtlasDetails.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  ACall xsi.GetAccess, pInfo
  mov xbx, pInfo
  .if [xbx].NEO_ACCESS_INFO.dPart == 0 && [xbx].NEO_ACCESS_INFO.pName != NULL
    invoke wsprintfW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("%.150s, %s, %s"), addr [xsi].cName, \
                      addr [xsi].cKind, addr [xsi].cRows
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasDetails.Paint
; Purpose:    Paint the control in the back buffer.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method AtlasDetails.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Box:RECT, dPad:DWORD, dLine:DWORD, dPixel:DWORD, dRadius:DWORD, hDC_:HDC, hPrevFont:HFONT, hFont:HFONT
  local dColor:DWORD, dSoft:DWORD, dIndex:DWORD, dNames:DWORD, pText:POINTER, szExtent:POINT, dChars:DWORD, dHigh:DWORD

  SetObject xsi
  mov xbx, pRect
  mov xax, [xsi].Canvas.hDC
  mov hDC_, xax
  mov dPad, $32($OCall(xsi.Scale, 12))
  mov dLine, $32($OCall(xsi.Scale, 22))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dNames, $32($OCall(xsi.Scale, 76))
  mov dColor, $32($OCall(xsi.GetColor, NTC_WINDOWTEXT))
  mov edi, eax
  OCall xsi.GetColor, NTC_WINDOW
  mov dSoft, $32($invoke(AtlasBlend, edi, eax, 90))     ;35 % background
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_HIGHCONTRAST
    m2m dSoft, dColor, eax
  .endif
  OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
  mov hFont, xax
  mov hPrevFont, $invoke(SelectObject, hDC_, hFont)
  invoke SetBkMode, hDC_, TRANSPARENT
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, dPad
  neg ebx
  GrowRect Rct, ebx

  ;Name with the color of the type
  mov eax, Rct.top
  add eax, dLine
  mov Rct.bottom, eax
  mov ebx, $32($OCall(xsi.Scale, 12))
  mov eax, dLine
  sub eax, ebx
  shr eax, 1
  add eax, Rct.top
  mov Box.top, eax
  add eax, ebx
  mov Box.bottom, eax
  m2m Box.left, Rct.left, eax
  add eax, ebx
  mov Box.right, eax
  OCall xsi.FillBox, addr Box, ebx, [xsi].dHueColor     ;Circle: FillBox limits the radius
  CloneRect Box, Rct, xax
  mov eax, ebx
  shl eax, 1
  sub eax, dPixel
  add Box.left, eax
  OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
  invoke SelectObject, hDC_, xax
  invoke WriteLine, hDC_, addr [xsi].cName, addr Box, DT_LEFT or DT_END_ELLIPSIS, dColor
  invoke SelectObject, hDC_, hFont
  mov ebx, dLine
  add Box.top, ebx
  add Box.bottom, ebx
  invoke WriteLine, hDC_, addr [xsi].cKind, addr Box, DT_LEFT or DT_END_ELLIPSIS, dSoft

  ;Bar with the share
  mov eax, Box.bottom
  add eax, dPad
  mov Box.top, eax
  mov ebx, $32($OCall(xsi.Scale, 6))
  add eax, Box.top
  mov Box.bottom, eax
  m2m Box.left, Rct.left, eax
  shr ebx, 1
  OCall xsi.GetColor, NTC_TRACK
  OCall xsi.FillBox, addr Box, ebx, eax
  mov eax, Box.right
  sub eax, Box.left
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mul [xsi].dShare
  mov ecx, 1000                                         ;See FormatShare
  div ecx
  add eax, Box.left
  mov Box.right, eax
  OCall xsi.GetColor, NTC_ACCENT
  OCall xsi.FillBox, addr Box, ebx, eax
  mov eax, Box.bottom
  mov ecx, dPad
  shr ecx, 1
  add eax, ecx
  mov Rct.top, eax

  ;Names and values
  mov dIndex, 0
  .while dIndex < DETAIL_ROWS
    mov eax, dIndex
    imul ecx, eax, 64*sizeof(CHR)
    lea xbx, [xsi].cRows
    add xbx, xcx
    lea xcx, DetailNames
    m2m pText, [xcx + sizeof(POINTER)*xax], xdx
    .if CHR ptr [xbx] != 0
      mov eax, Rct.top
      add eax, dLine
      mov Rct.bottom, eax
      invoke WriteLine, hDC_, pText, addr Rct, DT_LEFT, dSoft
      CloneRect Box, Rct, xax
      mov eax, dNames
      add Box.left, eax
      invoke WriteLine, hDC_, xbx, addr Box, DT_LEFT or DT_END_ELLIPSIS, dColor
      m2m Rct.top, Rct.bottom, eax
    .endif
    inc dIndex
  .endw

  ;Path, up to 3 lines
  mov eax, dPad
  shr eax, 1
  add Rct.top, eax
  imul eax, dLine, 3
  add eax, Rct.top
  mov Rct.bottom, eax
  CloneRect Box, Rct, xax
  invoke DrawText, hDC_, addr [xsi].cPath, -1, addr Box, DT_CALCRECT or DT_WORDBREAK or DT_EDITCONTROL or DT_NOPREFIX
  mov eax, Box.bottom
  .if SDWORD ptr eax > Rct.bottom
    mov eax, Rct.bottom
  .endif
  mov dHigh, eax
  invoke SetTextColor, hDC_, dSoft
  invoke DrawText, hDC_, addr [xsi].cPath, -1, addr Rct, DT_WORDBREAK or DT_EDITCONTROL or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke GdiFlush
  mov eax, dHigh
  add eax, dPad
  mov Rct.top, eax

  ;Buttons, in several rows if there is not enough space
  mov xbx, pRect
  m2m Box.left, Rct.left, eax
  m2m Box.top, Rct.top, eax
  mov dHigh, $32($OCall(xsi.Scale, 28))
  mov dIndex, 0
  .while dIndex < ADN_COUNT
    mov eax, dIndex
    lea xcx, DetailButtons
    m2m pText, [xcx + sizeof(POINTER)*xax], xdx
    imul eax, eax, sizeof RECT
    lea xdi, [xsi].Buttons
    add xdi, xax
    invoke SetRectEmpty, xdi
    .if [xsi].bButtons != FALSE && (dIndex != 0 || [xsi].bOpen != FALSE)
      mov dChars, $32($invoke(StrLength, pText))
      invoke GetTextExtentPoint32, hDC_, pText, dChars, addr szExtent
      mov eax, dPad
      add eax, dPad
      add szExtent.x, eax
      mov eax, Box.left
      .if eax != Rct.left
        add eax, szExtent.x
        .if SDWORD ptr eax > Rct.right
          m2m Box.left, Rct.left, eax
          mov eax, dHigh
          add eax, dRadius
          add Box.top, eax
        .endif
      .endif
      mov eax, Box.left
      add eax, szExtent.x
      mov Box.right, eax
      mov eax, Box.top
      add eax, dHigh
      mov Box.bottom, eax
      CloneRect RECT ptr [xdi], Box, xax
      OCall xsi.GetColor, NTC_BORDER
      OCall xsi.FillBox, xdi, dRadius, eax
      mov ebx, dPixel
      neg ebx
      CloneRect Box, RECT ptr [xdi], xax
      GrowRect Box, ebx
      mov ecx, NTC_FACE
      mov eax, dIndex
      inc eax
      .if eax == [xsi].dHotPart
        mov ecx, NTC_FACE_HOT
        .if eax == [xsi].dPressedPart
          mov ecx, NTC_FACE_PRESSED
        .endif
      .endif
      mov eax, ecx
      OCall xsi.GetColor, eax
      OCall xsi.FillBox, addr Box, dRadius, eax
      OCall xsi.GetColor, NTC_TEXT
      invoke WriteLine, hDC_, pText, xdi, DT_CENTER, eax
      m2m Box.top, [xdi].RECT.top, eax
      mov eax, [xdi].RECT.right
      add eax, dRadius
      add eax, dRadius
      mov Box.left, eax
    .endif
    inc dIndex
  .endw
  invoke SelectObject, hDC_, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasDetails.PartAt
; Purpose:    Return the button at a position.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = ADN_xxx or NEO_PART_NONE.

Method AtlasDetails.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  lea xcx, [xsi].Buttons
  xor eax, eax
  .while eax < ADN_COUNT
    inc eax
    mov edx, sdX
    .if SDWORD ptr edx >= [xcx].RECT.left && SDWORD ptr edx < [xcx].RECT.right
      mov edx, sdY
      .if SDWORD ptr edx >= [xcx].RECT.top && SDWORD ptr edx < [xcx].RECT.bottom
        ExitMethod
      .endif
    .endif
    add xcx, sizeof RECT
  .endw
  xor eax, eax                                          ;NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasDetails.PartRelease
; Purpose:    A button was clicked.
; Arguments:  Arg1: ADN_xxx.
;             Arg2: TRUE = the pointer is still there.
; Return:     Nothing.

Method AtlasDetails.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    OCall xcx.SendCommand, dPart
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    AtlasDetails.Startup, AtlasDetails.WndProc
; Purpose:    Register the window class, window procedure.

Method AtlasDetails.Startup
  DCall NULL::NeoControl.RegisterClass, offset szAtlasDetailsClass, $MethodAddr(AtlasDetails.WndProc)
MethodEnd

Method AtlasDetails.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.GetAccess
; Purpose:    Describe the control and its lines for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method AtlasTypes.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cSize[32]:CHR

  SetObject xsi
  ACall xsi.GetAccess, pInfo
  mov xbx, pInfo
  m2m [xbx].NEO_ACCESS_INFO.dParts, [xsi].dLines, eax
  mov edi, [xbx].NEO_ACCESS_INFO.dPart
  .if edi == 0
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ListControlTypeId
    .if [xbx].NEO_ACCESS_INFO.pName != NULL
      invoke StrCopyW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("File types")
    .endif
  .elseif edi <= [xsi].dLines
    dec edi
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ListItemControlTypeId
    mov eax, edi
    mul [xsi].dLineHigh
    add eax, [xsi].dHeadHigh
    mov [xbx].NEO_ACCESS_INFO.Bounds.top, eax
    add eax, [xsi].dLineHigh
    mov [xbx].NEO_ACCESS_INFO.Bounds.bottom, eax
    m2z [xbx].NEO_ACCESS_INFO.Bounds.left
    m2m [xbx].NEO_ACCESS_INFO.Bounds.right, [xsi].Canvas.dWidth, eax
    .if [xbx].NEO_ACCESS_INFO.pName != NULL
      add edi, [xsi].dFirst
      imul eax, edi, sizeof ATLASSUM
      lea xcx, [xsi].Sums
      add xcx, xax
      invoke FormatSize, xcx, addr cSize
      lea xcx, HueNames
      mov xdi, [xcx + sizeof(POINTER)*xdi]
      invoke wsprintfW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("%s, %s"), xdi, addr cSize
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message: arrows are used.
; Arguments:  Not used.
; Return:     eax = DLGC_xxx.

Method AtlasTypes.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: Virtual key.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasTypes.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dCurrent
  mov eax, DWORD ptr wParam
  .if eax == VK_SPACE
    inc ebx
    OCall xsi.PartRelease, ebx, TRUE
  .else
    .if eax == VK_UP
      dec ebx
    .elseif eax == VK_DOWN
      inc ebx
    .endif
    .if ebx < [xsi].dLines
      mov [xsi].dCurrent, ebx
      OCall xsi.Invalidate
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.Paint
; Purpose:    Paint the control in the back buffer.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method AtlasTypes.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Box:RECT, dPad:DWORD, dPixel:DWORD, dRadius:DWORD, hDC_:HDC, hPrevFont:HFONT, dIndex:DWORD
  local dColor:DWORD, dHue:DWORD, dHueColor:DWORD, bDark:DWORD, dShare:DWORD, cShare[16]:CHR, cSize[32]:CHR
  local dText:DWORD, dSizeAt:DWORD, dShareAt:DWORD, dMark:DWORD, dTrack:DWORD

  SetObject xsi
  mov xbx, pRect
  mov xax, [xsi].Canvas.hDC
  mov hDC_, xax
  mov dPad, $32($OCall(xsi.Scale, 12))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dMark, $32($OCall(xsi.Scale, 12))
  mov dSizeAt, $32($OCall(xsi.Scale, 80))
  mov dShareAt, $32($OCall(xsi.Scale, 56))
  mov [xsi].dHeadHigh, $32($OCall(xsi.Scale, 6))
  mov [xsi].dLineHigh, $32($OCall(xsi.Scale, 34))
  mov bDark, $32($invoke(AtlasDark, [xsi].pTheme))
  mov dTrack, $32($OCall(xsi.GetColor, NTC_TRACK))
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC_, xax)
  invoke SetBkMode, hDC_, TRANSPARENT

  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dLines
    add eax, [xsi].dFirst
    mov dHue, eax
    imul eax, eax, sizeof ATLASSUM
    lea xdi, [xsi].Sums
    add xdi, xax
    mov dHueColor, $32($invoke(AtlasHue, dHue, bDark))
    mov eax, dIndex
    mul [xsi].dLineHigh
    add eax, [xsi].dHeadHigh
    mov Rct.top, eax
    add eax, [xsi].dLineHigh
    mov Rct.bottom, eax
    mov ecx, dPad
    shr ecx, 1
    mov Rct.left, ecx
    mov eax, [xbx].RECT.right
    sub eax, ecx
    mov Rct.right, eax

    ;State of the line
    mov eax, dIndex
    .if eax == [xsi].dCurrent
      OCall xsi.PaintFocus, addr Rct
    .endif
    mov dColor, NTC_WINDOWTEXT
    mov ecx, -1
    mov eax, dIndex
    inc eax
    mov edx, dHue
    .if edx == [xsi].dOnly
      mov ecx, NTC_SELECTION
      mov dColor, NTC_TEXT
    .elseif eax == [xsi].dHotPart
      mov ecx, NTC_FACE_HOT
      mov dColor, NTC_TEXT_HOT
    .endif
    .if ecx != -1
      CloneRect Box, Rct, xax
      mov ebx, dPixel
      neg ebx
      shl ebx, 1
      GrowRect Box, ebx
      mov xbx, pRect
      mov eax, ecx
      OCall xsi.GetColor, eax
      OCall xsi.FillBox, addr Box, dRadius, eax
    .endif
    mov dColor, $32($OCall(xsi.GetColor, dColor))

    ;Mark
    mov eax, Rct.left
    mov ecx, dPad
    shr ecx, 1
    add eax, ecx
    mov Box.left, eax
    add eax, dMark
    mov Box.right, eax
    mov eax, [xsi].dLineHigh
    sub eax, dMark
    shr eax, 1
    add eax, Rct.top
    mov Box.top, eax
    add eax, dMark
    mov Box.bottom, eax
    OCall xsi.FillBox, addr Box, dMark, dHueColor       ;Circle: FillBox limits the radius

    ;Share, size, name
    mov dShare, $32($invoke(FormatShare, addr [xdi].ATLASSUM.qSize, addr [xsi].qTotal, addr cShare))
    invoke FormatSize, addr [xdi].ATLASSUM.qSize, addr cSize
    mov eax, Box.right
    add eax, dPad
    mov dText, eax
    m2m Box.top, Rct.top, eax
    mov eax, Rct.bottom
    mov ecx, dPixel
    shl ecx, 3
    sub eax, ecx
    mov Box.bottom, eax
    mov eax, Rct.right
    mov ecx, dPad
    shr ecx, 1
    sub eax, ecx
    mov Box.right, eax
    sub eax, dShareAt
    mov Box.left, eax
    invoke WriteLine, hDC_, addr cShare, addr Box, DT_RIGHT, dColor
    m2m Box.right, Box.left, eax
    sub eax, dSizeAt
    mov Box.left, eax
    invoke WriteLine, hDC_, addr cSize, addr Box, DT_RIGHT, dColor
    m2m Box.right, Box.left, eax
    m2m Box.left, dText, eax
    mov eax, dHue
    lea xcx, HueNames
    mov xdi, [xcx + sizeof(POINTER)*xax]
    invoke WriteLine, hDC_, xdi, addr Box, DT_LEFT or DT_END_ELLIPSIS, dColor

    ;Bar below the text
    mov eax, Rct.right
    mov ecx, dPad
    shr ecx, 1
    sub eax, ecx
    mov Box.right, eax
    mov eax, Rct.bottom
    mov ecx, dPixel
    imul ecx, ecx, 5
    sub eax, ecx
    mov Box.bottom, eax
    mov ecx, dPixel
    imul ecx, ecx, 3
    sub eax, ecx
    mov Box.top, eax
    OCall xsi.FillBox, addr Box, dPixel, dTrack
    mov eax, Box.right
    sub eax, Box.left
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mul dShare
    mov ecx, 1000                                       ;See FormatShare
    div ecx
    add eax, Box.left
    mov Box.right, eax
    OCall xsi.FillBox, addr Box, dPixel, dHueColor
    inc dIndex
  .endw
  invoke SelectObject, hDC_, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.PartAt
; Purpose:    Return the line at a position.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = index + 1 or NEO_PART_NONE.

Method AtlasTypes.PartAt,, sdX:SDWORD, sdY:SDWORD
  SetObject xcx
  mov eax, sdY
  sub eax, [xcx].dHeadHigh
  .if SDWORD ptr eax < 0
    xor eax, eax                                        ;NEO_PART_NONE
  .else
    xor edx, edx
    div [xcx].dLineHigh
    inc eax
    .if eax > [xcx].dLines
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasTypes.PartRelease
; Purpose:    A line was clicked: show only this type, or all again.
; Arguments:  Arg1: Index + 1.
;             Arg2: TRUE = the pointer is still there.
; Return:     Nothing.

Method AtlasTypes.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dInside != FALSE
    mov eax, dPart
    dec eax
    mov [xsi].dCurrent, eax
    add eax, [xsi].dFirst
    .if eax == [xsi].dOnly
      mov eax, -1
    .endif
    mov [xsi].dOnly, eax
    OCall xsi.Invalidate
    OCall xsi.SendCommand, ATN_CHOOSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    AtlasTypes.Startup, AtlasTypes.WndProc
; Purpose:    Register the window class, window procedure.

Method AtlasTypes.Startup
  DCall NULL::NeoControl.RegisterClass, offset szAtlasTypesClass, $MethodAddr(AtlasTypes.WndProc)
MethodEnd

Method AtlasTypes.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd
