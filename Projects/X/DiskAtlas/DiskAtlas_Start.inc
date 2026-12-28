; ==================================================================================================
; Title:      DiskAtlas_Start.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    Start page: the drives with their used space, and a card to choose a folder.
; Notes:      - The parent gets WM_COMMAND with ASN_OPEN. dChosen is the drive, dDrives = folder.
;             - Keys: arrows, Enter, Space.
; ==================================================================================================


AtlasStartID        equ   900036                        ;Used only in this application

ASN_OPEN            equ   1
DRIVE_COUNT         equ   26
START_CARD_X        equ   300                           ;Sizes at 96 DPI
START_CARD_Y        equ   104
START_GAP           equ   16
START_EDGE          equ   32
START_HEAD          equ   112                           ;Height of the title

DRIVEINFO struc
  cRoot         CHR       4 dup(?)                      ;"C:\"
  cLabel        CHR       34 dup(?)
  qTotal        QWORD     ?
  qFree         QWORD     ?
  bKnown        DWORD     ?                             ;The sizes are known
DRIVEINFO ends

CStr szAtlasStartClass, "OAC_AtlasStart"

Object AtlasStart, AtlasStartID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM
  StaticMethod      GetCard,        DWORD, PRECT
  StaticMethod      ReadDrives
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN

  RedefineVariable  pClassName,     offset szAtlasStartClass
  DefineVariable    hTitleFont,     HFONT,    0
  DefineVariable    dFontDpi,       DWORD,    0
  DefineVariable    dColumns,       DWORD,    1
  DefineVariable    dCurrent,       DWORD,    0         ;Card of the keyboard
  DefineVariable    dChosen,        DWORD,    0
  DefineVariable    dDrives,        DWORD,    0
  DefineVariable    Drives,         DRIVEINFO,  DRIVE_COUNT dup({})
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.GetAccess
; Purpose:    Describe the control and its cards for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method AtlasStart.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  ACall xsi.GetAccess, pInfo
  mov xbx, pInfo
  mov eax, [xsi].dDrives
  inc eax
  mov [xbx].NEO_ACCESS_INFO.dParts, eax
  mov edi, [xbx].NEO_ACCESS_INFO.dPart
  .if edi == 0
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ListControlTypeId
    .if [xbx].NEO_ACCESS_INFO.pName != NULL
      invoke StrCopyW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("Drives")
    .endif
  .elseif edi <= eax
    dec edi
    mov [xbx].NEO_ACCESS_INFO.dType, UIA_ListItemControlTypeId
    OCall xsi.GetCard, edi, addr [xbx].NEO_ACCESS_INFO.Bounds
    .if [xbx].NEO_ACCESS_INFO.pName != NULL
      .if edi == [xsi].dDrives
        invoke StrCopyW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("Choose a folder")
      .else
        imul eax, edi, sizeof DRIVEINFO
        lea xdi, [xsi].Drives
        add xdi, xax
        invoke wsprintfW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("%s (%s)"), \
                          addr [xdi].DRIVEINFO.cLabel, addr [xdi].DRIVEINFO.cRoot
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.GetCard
; Purpose:    Get the place of a card. dColumns must be set.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT.
; Return:     Nothing.

Method AtlasStart.GetCard, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local dRow:DWORD, dStepX:DWORD, dStepY:DWORD, dEdge:DWORD

  SetObject xsi
  mov dEdge, $32($OCall(xsi.Scale, START_EDGE))
  mov dStepX, $32($OCall(xsi.Scale, START_CARD_X + START_GAP))
  mov dStepY, $32($OCall(xsi.Scale, START_CARD_Y + START_GAP))
  mov edi, $32($OCall(xsi.Scale, START_HEAD))
  mov eax, dIndex
  xor edx, edx
  div [xsi].dColumns
  mov dRow, eax
  imul edx, dStepX
  add edx, dEdge
  mov xbx, pRect
  mov [xbx].RECT.left, edx
  mov eax, dRow
  imul eax, dStepY
  add eax, edi
  mov [xbx].RECT.top, eax
  OCall xsi.Scale, START_CARD_X
  add eax, [xbx].RECT.left
  mov [xbx].RECT.right, eax
  OCall xsi.Scale, START_CARD_Y
  add eax, [xbx].RECT.top
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message: arrows and Enter are used.
; Arguments:  Arg1: Virtual key.
;             Arg2: -> MSG or NULL.
; Return:     eax = DLGC_xxx.

Method AtlasStart.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
  .if lParam != NULL && DWORD ptr wParam == VK_RETURN
    or eax, DLGC_WANTALLKEYS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: Virtual key.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasStart.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dCurrent
  mov eax, DWORD ptr wParam
  .if eax == VK_RETURN || eax == VK_SPACE
    mov [xsi].dChosen, ebx
    OCall xsi.SendCommand, ASN_OPEN
  .else
    .if eax == VK_LEFT
      dec ebx
    .elseif eax == VK_RIGHT
      inc ebx
    .elseif eax == VK_UP
      sub ebx, [xsi].dColumns
    .elseif eax == VK_DOWN
      add ebx, [xsi].dColumns
    .elseif eax == VK_HOME
      xor ebx, ebx
    .elseif eax == VK_END
      mov ebx, [xsi].dDrives
    .endif
    .if ebx <= [xsi].dDrives                            ;The last card is the folder
      mov [xsi].dCurrent, ebx
      OCall xsi.Invalidate
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.Paint
; Purpose:    Paint the control in the back buffer.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method AtlasStart.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Bar:RECT, dIndex:DWORD, dPixel:DWORD, dRadius:DWORD, dPad:DWORD, dLine:DWORD, hPrevFont:HFONT
  local dColor:DWORD, dSoft:DWORD, cText[128]:CHR, cPart[32]:CHR, cWhole[32]:CHR, hDC_:HDC, dStep:DWORD
  local dShare:DWORD, qUsed:QWORD, hFont:HFONT, cShare[16]:CHR

  SetObject xsi
  mov xbx, pRect
  mov xax, [xsi].Canvas.hDC
  mov hDC_, xax
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPad, $32($OCall(xsi.Scale, 14))
  mov dLine, $32($OCall(xsi.Scale, 22))
  mov eax, [xsi].dDpi
  .if eax != [xsi].dFontDpi
    mov [xsi].dFontDpi, eax
    .if [xsi].hTitleFont != 0
      invoke DeleteObject, [xsi].hTitleFont
    .endif
    OCall xsi.Scale, 28
    neg eax
    mov dStep, eax
    mov [xsi].hTitleFont, $invoke(CreateFont, dStep, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, \
                                  $OfsCStr("Segoe UI"))
  .endif

  ;Columns
  mov dStep, $32($OCall(xsi.Scale, START_CARD_X + START_GAP))
  OCall xsi.Scale, 2*START_EDGE - START_GAP
  mov ecx, [xbx].RECT.right
  sub ecx, eax
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .endif
  mov eax, ecx
  xor edx, edx
  div dStep
  .if eax == 0
    inc eax
  .elseif eax > 4                                       ;Short rows are easier to read
    mov eax, 4
  .endif
  mov [xsi].dColumns, eax

  ;Title
  mov dColor, $32($OCall(xsi.GetColor, NTC_WINDOWTEXT))
  mov ebx, eax
  OCall xsi.GetColor, NTC_WINDOW
  mov dSoft, $32($invoke(AtlasBlend, ebx, eax, 90))     ;35 % background
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_HIGHCONTRAST
    m2m dSoft, dColor, eax
  .endif
  invoke SetBkMode, hDC_, TRANSPARENT
  mov hPrevFont, $invoke(SelectObject, hDC_, [xsi].hTitleFont)
  mov Rct.left, $32($OCall(xsi.Scale, START_EDGE))
  mov xbx, pRect
  m2m Rct.right, [xbx].RECT.right, eax
  mov Rct.top, $32($OCall(xsi.Scale, 22))
  mov Rct.bottom, $32($OCall(xsi.Scale, 62))
  invoke WriteLine, hDC_, $OfsCStr("Where does the space go?"), addr Rct, DT_LEFT, dColor
  OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
  mov hFont, xax
  invoke SelectObject, hDC_, hFont
  mov Rct.top, $32($OCall(xsi.Scale, 64))
  mov Rct.bottom, $32($OCall(xsi.Scale, 88))
  invoke WriteLine, hDC_, $OfsCStr("Choose a drive or a folder. You can also drop a folder on this window."), \
                    addr Rct, DT_LEFT or DT_END_ELLIPSIS, dSoft

  ;Cards
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax > [xsi].dDrives
    imul eax, eax, sizeof DRIVEINFO
    lea xdi, [xsi].Drives
    add xdi, xax
    OCall xsi.GetCard, dIndex, addr Rct
    mov eax, dIndex
    .if eax == [xsi].dCurrent
      CloneRect Bar, Rct, xax
      mov ebx, $32($OCall(xsi.Scale, 3))
      GrowRect Bar, ebx
      OCall xsi.PaintFocus, addr Bar
    .endif
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, dRadius, eax
    mov ebx, dPixel
    neg ebx
    GrowRect Rct, ebx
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
    OCall xsi.FillBox, addr Rct, dRadius, eax
    mov dColor, $32($OCall(xsi.GetColor, NTC_TEXT))
    mov ebx, dPad
    neg ebx
    GrowRect Rct, ebx
    mov eax, Rct.top
    add eax, dLine
    mov Rct.bottom, eax

    ;Name
    mov eax, dIndex
    .if eax == [xsi].dDrives
      invoke StrCopy, addr cText, $OfsCStr("Choose a folder...")
    .else
      movzx eax, [xdi].DRIVEINFO.cRoot[0]
      mov dStep, eax
      invoke wsprintf, addr cText, $OfsCStr("%s (%c:)"), addr [xdi].DRIVEINFO.cLabel, dStep
    .endif
    OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
    invoke SelectObject, hDC_, xax
    invoke WriteLine, hDC_, addr cText, addr Rct, DT_LEFT or DT_END_ELLIPSIS, dColor
    invoke SelectObject, hDC_, hFont

    mov eax, dIndex
    .if eax == [xsi].dDrives
      mov ebx, dLine
      add Rct.top, ebx
      add Rct.bottom, ebx
      invoke WriteLine, hDC_, $OfsCStr("See only one folder of a drive"), addr Rct, DT_LEFT or DT_END_ELLIPSIS, dColor
    .elseif [xdi].DRIVEINFO.bKnown != FALSE
      QCopy qUsed, [xdi].DRIVEINFO.qTotal
      QSub qUsed, [xdi].DRIVEINFO.qFree
      mov dShare, $32($invoke(FormatShare, addr qUsed, addr [xdi].DRIVEINFO.qTotal, addr cShare))
      ;Bar
      mov ebx, dLine
      m2m Bar.left, Rct.left, eax
      m2m Bar.right, Rct.right, eax
      mov eax, Rct.bottom
      mov ecx, ebx
      shr ecx, 2
      add eax, ecx
      mov Bar.top, eax
      mov dStep, $32($OCall(xsi.Scale, 8))
      add eax, Bar.top
      mov Bar.bottom, eax
      shr dStep, 1                                      ;Radius
      OCall xsi.GetColor, NTC_TRACK
      OCall xsi.FillBox, addr Bar, dStep, eax
      mov eax, Bar.right
      sub eax, Bar.left
      mul dShare
      mov ecx, 1000                                     ;See FormatShare
      div ecx
      add eax, Bar.left
      mov Bar.right, eax
      .if dShare >= 900                                 ;Almost full: 90 %
        invoke AtlasDark, [xsi].pTheme
        .if eax != FALSE
          mov eax, $RGB(0EBh, 062h, 063h)
        .else
          mov eax, $RGB(0C8h, 02Ch, 02Eh)
        .endif
      .else
        OCall xsi.GetColor, NTC_ACCENT
      .endif
      OCall xsi.FillBox, addr Bar, dStep, eax
      ;Sizes
      add Rct.top, ebx
      add Rct.top, ebx
      add Rct.bottom, ebx
      add Rct.bottom, ebx
      invoke FormatSize, addr [xdi].DRIVEINFO.qFree, addr cPart
      invoke FormatSize, addr [xdi].DRIVEINFO.qTotal, addr cWhole
      invoke wsprintf, addr cText, $OfsCStr("%s free of %s"), addr cPart, addr cWhole
      invoke WriteLine, hDC_, addr cText, addr Rct, DT_LEFT or DT_END_ELLIPSIS, dColor
      invoke wsprintf, addr cText, $OfsCStr("%s used"), addr cShare
      invoke WriteLine, hDC_, addr cText, addr Rct, DT_RIGHT, dColor
    .endif
    inc dIndex
  .endw
  invoke SelectObject, hDC_, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.PartAt
; Purpose:    Return the card at a position.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = index + 1 or NEO_PART_NONE.

Method AtlasStart.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx <= [xsi].dDrives
    OCall xsi.GetCard, ebx, addr Rct
    inc ebx
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
        SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  xor eax, eax                                          ;NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.PartRelease
; Purpose:    A card was clicked.
; Arguments:  Arg1: Index + 1.
;             Arg2: TRUE = the pointer is still there.
; Return:     Nothing.

Method AtlasStart.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    mov eax, dPart
    dec eax
    mov [xcx].dCurrent, eax
    mov [xcx].dChosen, eax
    OCall xcx.SendCommand, ASN_OPEN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.ReadDrives
; Purpose:    Make the list of the drives.
; Arguments:  None.
; Return:     Nothing.

Method AtlasStart.ReadDrives, uses xbx xdi xsi
  local dMask:DWORD, qCaller:QWORD, dKind:DWORD

  SetObject xsi
  mov [xsi].dDrives, 0
  mov dMask, $32($invoke(GetLogicalDrives))
  xor ebx, ebx
  lea xdi, [xsi].Drives
  .while ebx < DRIVE_COUNT
    bt dMask, ebx
    .if CARRY?
      invoke MemZero, xdi, sizeof DRIVEINFO
      lea eax, [xbx + "A"]
      mov [xdi].DRIVEINFO.cRoot[0], ax
      mov [xdi].DRIVEINFO.cRoot[sizeof CHR], ":"
      mov [xdi].DRIVEINFO.cRoot[2*sizeof CHR], "\"
      mov dKind, $32($invoke(GetDriveTypeW, xdi))
      .if eax == DRIVE_REMOTE                           ;The answer can take very long
        invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Network drive")
        inc [xsi].dDrives
        add xdi, sizeof DRIVEINFO
      .else
        invoke GetDiskFreeSpaceExW, xdi, addr qCaller, addr [xdi].DRIVEINFO.qTotal, addr [xdi].DRIVEINFO.qFree
        .if eax != 0
          .if DWORD ptr [xdi].DRIVEINFO.qTotal[0] != 0 || DWORD ptr [xdi].DRIVEINFO.qTotal[4] != 0
            mov [xdi].DRIVEINFO.bKnown, TRUE
          .endif
          invoke GetVolumeInformationW, xdi, addr [xdi].DRIVEINFO.cLabel, 34, NULL, NULL, NULL, NULL, 0
          .if [xdi].DRIVEINFO.cLabel[0] == 0
            invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Drive")
          .endif
          inc [xsi].dDrives
          add xdi, sizeof DRIVEINFO
        .endif
      .endif
    .endif
    inc ebx
  .endw
  mov eax, [xsi].dCurrent
  .if eax > [xsi].dDrives
    mov [xsi].dCurrent, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method AtlasStart.Startup
  DCall NULL::NeoControl.RegisterClass, offset szAtlasStartClass, $MethodAddr(AtlasStart.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method AtlasStart.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd
