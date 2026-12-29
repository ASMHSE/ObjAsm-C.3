; ==================================================================================================
; Title:      DiskAtlas_Start.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    Start page: the drives with their used space, and a card to choose a folder.
; Notes:      - The parent gets WM_COMMAND with ASN_OPEN. dChosen is the drive, dDrives = folder.
;             - Keys: arrows, Enter, Space.
;             - A drive can need very long for its answer, e.g. a virtual DVD drive or a disk that is
;               broken. So each drive is asked in its own thread. The thread uses only its DRIVEASK and
;               gives it to the window with WM_ATLAS_DRIVE. A drive is not asked again before that.
; ==================================================================================================


AtlasStartID        equ   900036                        ;Used only in this application

ASN_OPEN            equ   1
DRIVE_COUNT         equ   26
START_CARD_X        equ   300                           ;Sizes at 96 DPI
START_CARD_Y        equ   104
START_GAP           equ   16
START_EDGE          equ   32
START_HEAD          equ   112                           ;Height of the title
START_TIMER         equ   1                             ;Timer while drives are asked
START_TICK          equ   500                           ;[ms]
START_PATIENCE      equ   5000                          ;Then the card shows that there is no answer [ms]
WM_ATLAS_DRIVE      equ   WM_APP + 40h                  ;wParam = drive number, lParam -> DRIVEASK

;State of a drive
DST_NONE            equ   0                             ;Has no card: no drive or no disk in it
DST_ASKED           equ   1                             ;Has no card yet: most drives answer at once
DST_READING         equ   2                             ;No answer after START_TICK
DST_SILENT          equ   3                             ;No answer after START_PATIENCE
DST_KNOWN           equ   4

DRIVEINFO struc
  cRoot         CHR       4 dup(?)                      ;"C:\"
  cLabel        CHR       34 dup(?)
  qTotal        QWORD     ?
  qFree         QWORD     ?
  bKnown        DWORD     ?                             ;The sizes are known
  dState        DWORD     ?                             ;DST_xxx
  dTick         DWORD     ?                             ;When it was asked
  hThread       HANDLE    ?                             ;Not 0 = the drive is asked
DRIVEINFO ends

DRIVEASK struc                                          ;Question to a drive and its answer
  hWnd          HWND      ?
  cRoot         CHR       4 dup(?)
  cLabel        CHR       34 dup(?)
  qTotal        QWORD     ?
  qFree         QWORD     ?
  qCaller       QWORD     ?
  dDrive        DWORD     ?                             ;0 = A:
  bFound        DWORD     ?                             ;It has a disk
  bKnown        DWORD     ?
DRIVEASK ends

CStr szAtlasStartClass, "OAC_AtlasStart"

Object AtlasStart, AtlasStartID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM
  StaticMethod      AskDrive,       DWORD
  StaticMethod      GetCard,        DWORD, PRECT
  StaticMethod      GetDrive,       DWORD
  StaticMethod      MakeList
  StaticMethod      ReadDrives
  VirtualEvent      OnDrive,        WM_ATLAS_DRIVE
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnTimer,        WM_TIMER

  RedefineVariable  pClassName,     offset szAtlasStartClass
  DefineVariable    hTitleFont,     HFONT,    0
  DefineVariable    dFontDpi,       DWORD,    0
  DefineVariable    dColumns,       DWORD,    1
  DefineVariable    dCurrent,       DWORD,    0         ;Card of the keyboard
  DefineVariable    dChosen,        DWORD,    0
  DefineVariable    bMoved,         DWORD,    FALSE     ;The user has chosen the current card
  DefineVariable    dDrives,        DWORD,    0         ;Number of cards with a drive
  DefineVariable    bCards,         BYTE,     DRIVE_COUNT dup(0) ;Drive of each card, 0 = A:
  DefineVariable    Drives,         DRIVEINFO,  DRIVE_COUNT dup({}) ;A: to Z:
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  DriveThread
; Purpose:    Ask a drive for its size and name. This can take very long.
; Arguments:  Arg1: -> DRIVEASK. It is released here if the window does not exist any more.
; Return:     eax = Zero.

DriveThread proc uses xbx, pAsk:POINTER
  mov xbx, pAsk
  invoke GetDriveTypeW, addr [xbx].DRIVEASK.cRoot
  .if eax == DRIVE_REMOTE                               ;Is not asked, it is often not connected
    mov [xbx].DRIVEASK.bFound, TRUE
    invoke StrCopy, addr [xbx].DRIVEASK.cLabel, $OfsCStr("Network drive")
  .else
    invoke GetDiskFreeSpaceExW, addr [xbx].DRIVEASK.cRoot, addr [xbx].DRIVEASK.qCaller, \
                                addr [xbx].DRIVEASK.qTotal, addr [xbx].DRIVEASK.qFree
    .if eax != 0
      mov [xbx].DRIVEASK.bFound, TRUE
      .if DWORD ptr [xbx].DRIVEASK.qTotal[0] != 0 || DWORD ptr [xbx].DRIVEASK.qTotal[4] != 0
        mov [xbx].DRIVEASK.bKnown, TRUE
      .endif
      invoke GetVolumeInformationW, addr [xbx].DRIVEASK.cRoot, addr [xbx].DRIVEASK.cLabel, 34, NULL, NULL, NULL, NULL, 0
    .endif
  .endif
  mov eax, [xbx].DRIVEASK.dDrive
  invoke PostMessage, [xbx].DRIVEASK.hWnd, WM_ATLAS_DRIVE, xax, xbx
  .if eax == 0
    MemFree xbx
  .endif
  xor eax, eax
  ret
DriveThread endp

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.AskDrive
; Purpose:    Ask a drive in a new thread. The answer comes with WM_ATLAS_DRIVE.
; Arguments:  Arg1: Number of the drive, 0 = A:.
; Return:     Nothing.

Method AtlasStart.AskDrive, uses xbx xdi xsi, dDrive:DWORD
  local dThreadID:DWORD

  SetObject xsi
  imul eax, dDrive, sizeof DRIVEINFO
  lea xdi, [xsi].Drives
  add xdi, xax
  MemAlloc sizeof DRIVEASK
  .if xax != NULL
    mov xbx, xax
    invoke MemZero, xbx, sizeof DRIVEASK
    m2m [xbx].DRIVEASK.hWnd, [xsi].hWnd, xax
    m2m [xbx].DRIVEASK.dDrive, dDrive, eax
    invoke StrCopy, addr [xbx].DRIVEASK.cRoot, addr [xdi].DRIVEINFO.cRoot
    mov [xdi].DRIVEINFO.dTick, $32($invoke(GetTickCount))
    mov [xdi].DRIVEINFO.hThread, $invoke(CreateThread, NULL, 0, offset DriveThread, xbx, 0, addr dThreadID)
    .if xax == 0
      MemFree xbx
    .endif
  .endif
  .if [xdi].DRIVEINFO.hThread == 0                      ;Can be opened, only the size is missing
    mov [xdi].DRIVEINFO.dState, DST_KNOWN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.Done
; Purpose:    Finalize the object. Threads that still wait for a drive are not awaited.
; Arguments:  None.
; Return:     Nothing.

Method AtlasStart.Done, uses xbx xdi xsi
  SetObject xsi
  lea xdi, [xsi].Drives
  xor ebx, ebx
  .while ebx < DRIVE_COUNT
    .if [xdi].DRIVEINFO.hThread != 0
      invoke CancelSynchronousIo, [xdi].DRIVEINFO.hThread ;Otherwise Windows waits for it at the end
      invoke CloseHandle, [xdi].DRIVEINFO.hThread
      m2z [xdi].DRIVEINFO.hThread
    .endif
    add xdi, sizeof DRIVEINFO
    inc ebx
  .endw
  .if [xsi].hTitleFont != 0
    invoke DeleteObject, [xsi].hTitleFont
    m2z [xsi].hTitleFont
  .endif
  ACall xsi.Done
MethodEnd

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
        OCall xsi.GetDrive, edi
        mov xdi, xax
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
; Method:     AtlasStart.GetDrive
; Purpose:    Get the drive of a card.
; Arguments:  Arg1: Index of the card, less than dDrives.
; Return:     xax -> DRIVEINFO.

Method AtlasStart.GetDrive,, dIndex:DWORD
  SetObject xcx
  mov eax, dIndex
  movzx eax, [xcx + xax].$Obj(AtlasStart).bCards
  imul eax, eax, sizeof DRIVEINFO
  lea xcx, [xcx].Drives
  add xax, xcx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.MakeList
; Purpose:    Give each drive that is known or answers late a card. The card that the user chose stays
;             the current one.
; Arguments:  None.
; Return:     Nothing.

Method AtlasStart.MakeList, uses xbx xdi xsi
  local dDrive:DWORD, dNewCard:DWORD, bChanged:DWORD, pDrive:POINTER

  SetObject xsi
  mov dDrive, -1                                        ;No drive
  mov eax, [xsi].dCurrent
  .if eax < [xsi].dDrives && [xsi].bMoved != FALSE
    movzx eax, [xsi + xax].$Obj(AtlasStart).bCards
    mov dDrive, eax
  .endif
  mov dNewCard, -1
  mov bChanged, FALSE
  lea xax, [xsi].Drives
  mov pDrive, xax
  xor ebx, ebx
  xor edi, edi
  .while ebx < DRIVE_COUNT
    mov xax, pDrive
    .if [xax].DRIVEINFO.dState > DST_ASKED
      .if edi >= [xsi].dDrives || [xsi + xdi].$Obj(AtlasStart).bCards != bl
        mov bChanged, TRUE
        mov [xsi + xdi].$Obj(AtlasStart).bCards, bl
      .endif
      .if ebx == dDrive
        mov dNewCard, edi
      .endif
      inc edi
    .endif
    add pDrive, sizeof DRIVEINFO
    inc ebx
  .endw
  .if edi != [xsi].dDrives
    mov bChanged, TRUE
  .endif
  mov eax, dNewCard
  .if eax == -1
    mov eax, [xsi].dCurrent
    .if [xsi].bMoved == FALSE
      xor eax, eax
    .elseif eax == [xsi].dDrives      ;The folder keeps its place at the end
      mov eax, edi
    .elseif eax > edi
      mov eax, edi
    .endif
  .endif
  mov [xsi].dCurrent, eax
  mov [xsi].dDrives, edi
  .if bChanged != FALSE
    .if [xsi].dPressedPart != NEO_PART_NONE             ;The pointer may be on another card now
      invoke ReleaseCapture
    .endif
    mov [xsi].dHotPart, NEO_PART_NONE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.OnDrive
; Purpose:    Event procedure for WM_ATLAS_DRIVE message: a drive has answered.
; Arguments:  Arg1: Number of the drive, 0 = A:.
;             Arg2: -> DRIVEASK. It is released here.
; Return:     eax = Zero.

Method AtlasStart.OnDrive, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  imul eax, DWORD ptr wParam, sizeof DRIVEINFO
  lea xdi, [xsi].Drives
  add xdi, xax
  invoke CloseHandle, [xdi].DRIVEINFO.hThread
  m2z [xdi].DRIVEINFO.hThread
  .if [xbx].DRIVEASK.bFound == FALSE
    mov [xdi].DRIVEINFO.dState, DST_NONE
  .elseif [xdi].DRIVEINFO.dState != DST_NONE            ;Otherwise it was removed in the meantime
    mov [xdi].DRIVEINFO.dState, DST_KNOWN
    m2m [xdi].DRIVEINFO.bKnown, [xbx].DRIVEASK.bKnown, eax
    QCopy [xdi].DRIVEINFO.qTotal, [xbx].DRIVEASK.qTotal
    QCopy [xdi].DRIVEINFO.qFree, [xbx].DRIVEASK.qFree
    .if [xbx].DRIVEASK.cLabel[0] == 0
      invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Drive")
    .else
      invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, addr [xbx].DRIVEASK.cLabel
    .endif
  .endif
  MemFree xbx
  OCall xsi.MakeList
  OCall xsi.Invalidate
  xor eax, eax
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
      mov [xsi].bMoved, TRUE
      OCall xsi.Invalidate
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.OnTimer
; Purpose:    Event procedure for WM_TIMER message: show which drives do not answer.
; Arguments:  Arg1: Timer.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasStart.OnTimer, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dNow:DWORD, dWaiting:DWORD, bChanged:DWORD

  SetObject xsi
  .if DWORD ptr wParam == START_TIMER
    mov dNow, $32($invoke(GetTickCount))
    mov dWaiting, 0
    mov bChanged, FALSE
    lea xdi, [xsi].Drives
    xor ebx, ebx
    .while ebx < DRIVE_COUNT
      .if [xdi].DRIVEINFO.hThread != 0 && [xdi].DRIVEINFO.dState != DST_NONE && [xdi].DRIVEINFO.dState != DST_SILENT
        mov eax, dNow
        sub eax, [xdi].DRIVEINFO.dTick
        .if eax >= START_PATIENCE
          mov [xdi].DRIVEINFO.dState, DST_SILENT
          mov bChanged, TRUE
        .else
          inc dWaiting
          .if [xdi].DRIVEINFO.dState == DST_ASKED
            mov [xdi].DRIVEINFO.dState, DST_READING
            mov bChanged, TRUE
          .endif
        .endif
      .endif
      add xdi, sizeof DRIVEINFO
      inc ebx
    .endw
    .if dWaiting == 0
      invoke KillTimer, [xsi].hWnd, START_TIMER
    .endif
    .if bChanged != FALSE
      OCall xsi.MakeList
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
    .if eax < [xsi].dDrives
      OCall xsi.GetDrive, eax
      mov xdi, xax
    .endif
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
    .elseif [xdi].DRIVEINFO.dState != DST_KNOWN
      mov ebx, dLine
      add Rct.top, ebx
      add Rct.bottom, ebx
      .if [xdi].DRIVEINFO.dState == DST_SILENT
        invoke WriteLine, hDC_, $OfsCStr("This drive does not answer"), addr Rct, DT_LEFT or DT_END_ELLIPSIS, dColor
      .else
        invoke WriteLine, hDC_, $OfsCStr("Reading..."), addr Rct, DT_LEFT or DT_END_ELLIPSIS, dColor
      .endif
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
    mov [xcx].bMoved, TRUE
    mov [xcx].dChosen, eax
    OCall xcx.SendCommand, ASN_OPEN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasStart.ReadDrives
; Purpose:    Make the list of the drives and ask each one, never wait for an answer.
; Arguments:  None.
; Return:     Nothing.

Method AtlasStart.ReadDrives, uses xbx xdi xsi
  local dMask:DWORD

  SetObject xsi
  mov dMask, $32($invoke(GetLogicalDrives))
  xor ebx, ebx
  lea xdi, [xsi].Drives
  .while ebx < DRIVE_COUNT
    bt dMask, ebx
    .if CARRY?
      .if [xdi].DRIVEINFO.dState == DST_NONE
        lea eax, [xbx + "A"]
        mov [xdi].DRIVEINFO.cRoot[0], ax
        mov [xdi].DRIVEINFO.cRoot[sizeof CHR], ":"
        mov [xdi].DRIVEINFO.cRoot[2*sizeof CHR], "\"
        mov [xdi].DRIVEINFO.cRoot[3*sizeof CHR], 0
        invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Drive")
        mov [xdi].DRIVEINFO.bKnown, FALSE
        mov [xdi].DRIVEINFO.dState, DST_ASKED
      .endif
      .if [xdi].DRIVEINFO.hThread == 0                  ;Known sizes are shown until the answer comes
        OCall xsi.AskDrive, ebx
      .endif
    .else
      mov [xdi].DRIVEINFO.dState, DST_NONE
    .endif
    add xdi, sizeof DRIVEINFO
    inc ebx
  .endw
  OCall xsi.MakeList
  invoke SetTimer, [xsi].hWnd, START_TIMER, START_TICK, NULL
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
