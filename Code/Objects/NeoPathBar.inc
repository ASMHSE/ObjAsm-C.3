; ==================================================================================================
; Title:      NeoPathBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPathBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPathBarClass, "OAC_NeoPathBar"
else
  externdef szNeoPathBarClass:CHR                       ;Defined in the object library
endif

DEF_NEOPATHBAR        textequ <DEF_NEOCONTROL>

;Styles
NPBS_LISTS            equ   1                           ;The arrows open a list, the parent fills it
NPBS_FOLDERS          equ   2                           ;The arrows open a list with the subfolders
NPBS_SLASH            equ   4                           ;The parts are separated by / instead of \

;Messages. The path is the window text
NPBM_GETCOUNT         equ   WM_USER + 280               ;Return: number of parts
NPBM_GETPATH          equ   WM_USER + 281               ;wParam = index, lParam -> CHR[NEO_TEXT_MAX]:
                                                        ;  path up to this part. Return: length

;Notifications
NPBN_CHANGE           equ   1                           ;WM_COMMAND: the user has chosen another path
NPBN_LIST             equ   -2800                       ;WM_NOTIFY, NEO_PATH_LIST: put the entries into
                                                        ;  hMenu with IDs from 1. Return TRUE

ifndef NEO_TEXT_MAX
NEO_TEXT_MAX          equ   260                         ;Same as in NeoScrollView
endif

NEO_PATH_LIST struct
  Hdr         NMHDR     {}
  dIndex      DWORD     ?                               ;Part whose list opens
  hMenu       HMENU     ?                               ;Empty popup menu
  pPath       PSTRING   ?                               ;-> Path up to this part
NEO_PATH_LIST ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoPathBar
; Purpose:    Implement a bar that shows the parts of a path side by side, e.g. the folders of a
;             file.
; Notes:      - WM_SETTEXT sets the path, WM_GETTEXT returns it. A drive, \\server\share and
;             https://server are one
;               part.
;             - A click on a part goes there: the path ends with it then and the parent gets
;             WM_COMMAND with
;               NPBN_CHANGE.
;             - With NPBS_FOLDERS the arrow behind a part opens a list with its subfolders. With
;             NPBS_LISTS the parent
;               gets NPBN_LIST and fills the list, e.g. with the groups of a data base. Both can be
;             used together,
;               the control searches the folders if the parent returns FALSE.
;             - If there is not enough room, the first parts are in the list of the button with
;             three points.
;             - Keyboard: Left, Right, Home, End, Enter or space bar goes to the part, Down opens
;             the list. Left on the
;               first visible part opens the list of the others.
;             - The longest path has NEO_TEXT_MAX - 1 characters.
;             - Dialog resource: CONTROL "C:\\Windows", ID, "OAC_NeoPathBar", 2 | WS_TABSTOP, x, y,
;             w, h

Object NeoPathBar, NeoPathBarID, NeoItems
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    GetItemRect,    DWORD, PRECT
  RedefineMethod    Layout
  RedefineMethod    NotifyParent
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnSetFont,      WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddFolders,     HMENU, PSTRING, DWORD
  VirtualMethod     GetArrowRect,   DWORD, PRECT
  VirtualMethod     GetPath,        DWORD, PSTRING
  VirtualMethod     GoTo,           PSTRING
  VirtualMethod     SetPath,        PSTRING
  VirtualMethod     ShowHidden
  VirtualMethod     ShowList,       DWORD

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnPathCount,    NPBM_GETCOUNT
  VirtualEvent      OnPathGet,      NPBM_GETPATH

  DefineVariable    dFirst,         DWORD,      0       ;First visible part
  DefineVariable    dListPart,      DWORD,      NEO_PART_NONE ;Part whose list was closed
  DefineVariable    dListTime,      DWORD,      0       ;and when
  DefineVariable    dListShut,      DWORD,      FALSE   ;TRUE = this click has closed the list

  RedefineVariable  pClassName,     offset szNeoPathBarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NPB_RING              equ   3                           ;Metrics at 96 DPI: space for the focus ring
NPB_PADDING           equ   7                           ;Space beside the text
NPB_ARROW             equ   18                          ;Width of an arrow
NPB_MORE              equ   26                          ;Width of the button with three points
NPB_PART_ARROW        equ   1000h                       ;Part of an arrow - index
NPB_REOPEN            equ   200                         ;ms, a click this soon has closed the list
NPB_PART_MORE         equ   2000h                       ;Button for the hidden parts
NPB_MAX_FOLDERS       equ   500                         ;Longest list

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.AddFolders
; Purpose:    Put the subfolders of a folder into a menu.
; Arguments:  Arg1: Menu HANDLE.
;             Arg2: -> Path.
;             Arg3: Index of the part.
; Return:     Nothing.

Method NeoPathBar.AddFolders, uses xbx xdi xsi, hMenu:HMENU, pPath:PSTRING, dIndex:DWORD
  local cText[NEO_TEXT_MAX + 4]:CHR, FindData:WIN32_FIND_DATA, hFind:HANDLE, dID:DWORD
  local pNext:PSTRING, dFlags:DWORD

  SetObject xsi
  mov pNext, NULL
  mov eax, dIndex
  inc eax
  OCall xsi.GetItem, eax
  .if xax != NULL
    add xax, sizeof(NEO_ITEM)
    mov pNext, xax
  .endif
  invoke StrCCopy, addr cText, pPath, NEO_TEXT_MAX - 1
  invoke StrLength, addr cText
  .if eax != 0
    lea xcx, cText
    .if CHR ptr [xcx + sizeof(CHR)*xax - sizeof(CHR)] != '\'
      invoke StrCat, addr cText, $OfsCStr("\")
    .endif
  .endif
  invoke StrCat, addr cText, $OfsCStr("*")
  m2z dID
  mov hFind, $invoke(FindFirstFile, addr cText, addr FindData)
  .if xax != INVALID_HANDLE_VALUE
    .repeat
      mov eax, FindData.dwFileAttributes
      and eax, FILE_ATTRIBUTE_DIRECTORY or FILE_ATTRIBUTE_HIDDEN
      .if eax == FILE_ATTRIBUTE_DIRECTORY && FindData.cFileName[0] != '.'
        inc dID
        mov dFlags, MF_STRING
        .if pNext != NULL
          invoke lstrcmpi, pNext, addr FindData.cFileName
          .if eax == 0
            mov dFlags, MF_STRING or MF_CHECKED
          .endif
        .endif
        ;A menu needs && for &
        lea xbx, FindData.cFileName
        lea xdi, cText
        xor ecx, ecx
        .while ecx < NEO_TEXT_MAX - 2
          if TARGET_STR_TYPE eq STR_TYPE_WIDE
            movzx eax, CHRW ptr [xbx]
            mov CHRW ptr [xdi], ax
          else
            movzx eax, CHRA ptr [xbx]
            mov CHRA ptr [xdi], al
          endif
          .break .if eax == 0
          add xbx, sizeof(CHR)
          add xdi, sizeof(CHR)
          inc ecx
          .if eax == '&'
            mov CHR ptr [xdi], '&'
            add xdi, sizeof(CHR)
            inc ecx
          .endif
        .endw
        mov CHR ptr [xdi], 0
        mov ebx, dID
        invoke AppendMenu, hMenu, dFlags, xbx, addr cText
      .endif
      invoke FindNextFile, hFind, addr FindData
    .until eax == FALSE || dID == NPB_MAX_FOLDERS
    invoke FindClose, hFind
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoPathBar.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov edx, sdValue
  dec edx
  mov eax, NAR_INVALID
  .if dAction == NAX_INVOKE && edx < [xsi].Items.dCount
    OCall xsi.GetPath, edx, addr cText
    OCall xsi.GoTo, addr cText                          ;Last call, it can destroy the object
    mov eax, NAR_OK
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GetAccess
; Purpose:    Describe the control or a part for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoPathBar.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  .if [xbx].NEO_ACCESS_INFO.dPart == 0
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NOSELECT
  .else
    mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_INVOKE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GetArrowRect
; Purpose:    Return the area of the arrow behind a part.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if it is visible.

Method NeoPathBar.GetArrowRect, uses xbx xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetItemRect, dIndex, xbx
  .if eax != FALSE
    ;The last part has one only if it opens a list
    mov ecx, dIndex
    inc ecx
    .if ecx < [xsi].Items.dCount || ([xsi].dStyle & (NPBS_LISTS or NPBS_FOLDERS))
      m2m [xbx].RECT.left, [xbx].RECT.right, eax
      OCall xsi.Scale, NPB_ARROW
      add [xbx].RECT.right, eax
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GetIdealSize
; Purpose:    Return the size that shows all parts.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoPathBar.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local dIndex:DWORD

  SetObject xsi
  mov xbx, pSize
  OCall xsi.Layout
  mov edi, $32($OCall(xsi.Scale, 2*NPB_RING + 4))
  .ColForEach [xsi].Items, dIndex
    add edi, [xax].NEO_ITEM.sdSize
  .ColNext
  OCall xsi.Scale, NPB_ARROW
  mul [xsi].Items.dCount
  add eax, edi
  mov [xbx].POINT.x, eax
  mov eax, NEO_TARGET_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .endif
  mov [xbx].POINT.y, $32($OCall(xsi.Scale, eax))
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GetItemRect
; Purpose:    Return the area of a part without its arrow.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if it is visible.

Method NeoPathBar.GetItemRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.GetItem, dIndex
  mov ecx, dIndex
  .if xax != NULL && ecx >= [xsi].dFirst
    mov xdi, xax
    OCall xsi.Scale, NPB_RING + 1
    add [xbx].RECT.top, eax
    sub [xbx].RECT.bottom, eax
    m2m [xbx].RECT.left, [xdi].NEO_ITEM.sdPos, eax
    add eax, [xdi].NEO_ITEM.sdSize
    mov [xbx].RECT.right, eax
    mov eax, TRUE
  .else
    m2z [xbx].RECT.right
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GetPath
; Purpose:    Return the path up to a part.
; Arguments:  Arg1: Index.
;             Arg2: -> CHR[NEO_TEXT_MAX].
; Return:     eax = Length.

Method NeoPathBar.GetPath, uses xbx xdi xsi, dIndex:DWORD, pBuffer:PSTRING
  SetObject xsi
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount && ebx <= dIndex
    .if ebx != 0
      invoke StrLength, xdi
      .if CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] != '\' && \
          CHR ptr [xdi + sizeof(CHR)*xax - sizeof(CHR)] != '/'
        .ifBitSet [xsi].dStyle, NPBS_SLASH
          invoke StrCCat, xdi, $OfsCStr("/"), NEO_TEXT_MAX - 1
        .else
          invoke StrCCat, xdi, $OfsCStr("\"), NEO_TEXT_MAX - 1
        .endif
      .endif
    .endif
    OCall xsi.GetItem, ebx
    add xax, sizeof(NEO_ITEM)
    invoke StrCCat, xdi, xax, NEO_TEXT_MAX - 1
    inc ebx
  .endw
  ;C: is not the root of the drive
  .if ebx == 1
    invoke StrLength, xdi
    .if eax == 2 && CHR ptr [xdi + sizeof(CHR)] == ':'
      invoke StrCat, xdi, $OfsCStr("\")
    .endif
  .endif
  invoke StrLength, xdi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.GoTo
; Purpose:    The user has chosen another path.
; Arguments:  Arg1: -> Path.
; Return:     Nothing.

Method NeoPathBar.GoTo, uses xsi, pPath:PSTRING
  SetObject xsi
  invoke SetWindowText, [xsi].hWnd, pPath
  OCall xsi.SendCommand, NPBN_CHANGE                    ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.Layout
; Purpose:    Measure the texts and find the first part that is visible.
; Arguments:  None.
; Return:     Nothing.

Method NeoPathBar.Layout, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, Rct:RECT, dPadding:DWORD, dIndex:DWORD
  local dLength:DWORD, sdArrow:SDWORD, sdTotal:SDWORD, sdRoom:SDWORD, sdMore:SDWORD, sdX:SDWORD

  SetObject xsi
  mov dPadding, $32($OCall(xsi.Scale, 2*NPB_PADDING))
  mov sdArrow, $32($OCall(xsi.Scale, NPB_ARROW))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  m2z sdTotal
  .ColForEach [xsi].Items, dIndex
    mov xbx, xax
    lea xdi, [xbx + sizeof(NEO_ITEM)]
    mov dLength, $32($invoke(StrLength, xdi))
    invoke GetTextExtentPoint32, hDC, xdi, dLength, addr TextSize
    mov eax, TextSize.x
    add eax, dPadding
    mov [xbx].NEO_ITEM.sdSize, eax
    add eax, sdArrow
    add sdTotal, eax
  .ColNext
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  .if !([xsi].dStyle & (NPBS_LISTS or NPBS_FOLDERS))
    mov eax, sdArrow
    sub sdTotal, eax
  .endif

  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov sdX, $32($OCall(xsi.Scale, NPB_RING + 2))
  mov ecx, Rct.right
  sub ecx, eax
  sub ecx, eax
  mov sdRoom, ecx
  mov sdMore, $32($OCall(xsi.Scale, NPB_MORE))
  m2z [xsi].dFirst
  mov eax, sdTotal
  .if SDWORD ptr eax > sdRoom
    mov eax, sdMore
    sub sdRoom, eax
    add sdX, eax
    xor ebx, ebx
    .while TRUE
      lea eax, [ebx + 1]
      .break .if eax >= [xsi].Items.dCount
      mov eax, sdTotal
      .break .if SDWORD ptr eax <= sdRoom
      OCall xsi.GetItem, ebx
      mov ecx, [xax].NEO_ITEM.sdSize
      add ecx, sdArrow
      sub sdTotal, ecx
      inc ebx
    .endw
    mov [xsi].dFirst, ebx
    .if ebx == 0                                        ;Only one part
      mov eax, sdMore
      add sdRoom, eax
      sub sdX, eax
    .endif
    mov eax, sdTotal
    sub eax, sdRoom
    .if SDWORD ptr eax > 0                              ;The last part gets narrower
      mov edi, eax
      mov ebx, [xsi].Items.dCount
      dec ebx
      OCall xsi.GetItem, ebx
      .if xax != NULL
        mov ecx, [xax].NEO_ITEM.sdSize
        sub ecx, edi
        sMax ecx, 0, ecx
        mov [xax].NEO_ITEM.sdSize, ecx
      .endif
    .endif
  .endif

  mov edi, sdX
  mov ebx, [xsi].dFirst
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItem, ebx
    mov [xax].NEO_ITEM.sdPos, edi
    add edi, [xax].NEO_ITEM.sdSize
    add edi, sdArrow
    inc ebx
  .endw
  ;The keyboard can't be on a hidden part
  mov eax, [xsi].dFirst
  .if [xsi].dCurSel != NEO_NOITEM && eax > [xsi].dCurSel
    mov [xsi].dCurSel, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.NotifyParent
; Purpose:    Another part has the keyboard. This is only for the control.
; Arguments:  None.
; Return:     Nothing.

Method NeoPathBar.NotifyParent
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPathBar.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dHostType, UIA_ToolBarControlTypeId
  mov [xsi].dItemType, UIA_HyperlinkControlTypeId
  ACall xsi.OnCreate, wParam, lParam
  mov xax, lParam
  OCall xsi.SetPath, [xax].CREATESTRUCT.lpszName
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoPathBar.OnGetDlgCode, uses xbx, wParam:WPARAM, lParam:LPARAM
  mov ebx, DLGC_WANTARROWS
  mov xcx, lParam
  .if xcx != NULL
    .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_RETURN
      or ebx, DLGC_WANTMESSAGE
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPathBar.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov edi, [xsi].Items.dCount
  .if edi != 0
    dec edi                                             ;Last part
    mov ebx, [xsi].dCurSel
    mov eax, DWORD ptr wParam
    .if eax == VK_HOME
      OCall xsi.SetCurSel, [xsi].dFirst
    .elseif eax == VK_END
      OCall xsi.SetCurSel, edi
    .elseif eax == VK_LEFT
      .if ebx > [xsi].dFirst
        dec ebx
        OCall xsi.SetCurSel, ebx
      .elseif ebx != 0
        OCall xsi.ShowHidden                            ;Last call, it can destroy the object
      .endif
    .elseif eax == VK_RIGHT
      .if ebx < edi
        inc ebx
        OCall xsi.SetCurSel, ebx
      .endif
    .elseif eax == VK_DOWN
      .if [xsi].dStyle & (NPBS_LISTS or NPBS_FOLDERS)
        OCall xsi.ShowList, ebx                         ;Last call, it can destroy the object
      .endif
    .elseif eax == VK_RETURN || eax == VK_SPACE
      OCall xsi.GetPath, ebx, addr cText
      OCall xsi.GoTo, addr cText                        ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnPathCount
; Purpose:    Event procedure for NPBM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of parts.

Method NeoPathBar.OnPathCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Items.dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnPathGet
; Purpose:    Event procedure for NPBM_GETPATH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length.

Method NeoPathBar.OnPathGet,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetPath, DWORD ptr wParam, PSTRING ptr lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPathBar.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.Layout
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPathBar.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $ACall(xsi.OnSetText, wParam, lParam)
  OCall xsi.SetPath, PSTRING ptr lParam
  mov xax, xbx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoPathBar.Paint, uses xbx xdi xsi, pRect:PRECT
  local dFocused:DWORD
  local Rct:RECT, Item:RECT, hPrevFont:HFONT, dClrText:DWORD, dRadius:DWORD, dPixel:DWORD
  local dPart:DWORD, dNormal:DWORD, dOn:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))

  ;Border and face
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NPB_RING))
  GrowRect Rct, ebx
  mov eax, NTC_BORDER
  mov edi, NTC_FACE
  mov dNormal, NTC_TEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
    mov edi, NTC_FACE_DISABLED
    mov dNormal, NTC_TEXT_DISABLED
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, edi
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT

  ;Button for the hidden parts, then each part and its arrow
  mov ebx, [xsi].dFirst
  mov dPart, ebx
  .if ebx != 0
    mov dPart, NPB_PART_MORE
  .else
    inc dPart
  .endif
  .while ebx < [xsi].Items.dCount
    .if dPart == NPB_PART_MORE
      OCall xsi.GetItemRect, ebx, addr Item
      m2m Item.right, Item.left, eax
      OCall xsi.Scale, NPB_MORE
      sub Item.left, eax
      mov eax, TRUE
    .elseif dPart >= NPB_PART_ARROW
      OCall xsi.GetArrowRect, ebx, addr Item
    .else
      OCall xsi.GetItemRect, ebx, addr Item
    .endif
    mov dOn, eax
    .if eax != FALSE
      m2m dClrText, dNormal, eax

      ;Face of the hot part. An arrow is only hot if it opens a list
      CloneRect Rct, Item, xax
      mov edi, $32($OCall(xsi.Scale, -1))
      add Rct.bottom, edi
      sub Rct.top, edi
      mov eax, dPart
      .if eax == [xsi].dHotPart && !([xsi].dCtlState & NEOS_DISABLED)
        mov dClrText, NTC_TEXT_HOT
        mov edi, NTC_FACE_HOT
        .if eax == [xsi].dPressedPart
          mov dClrText, NTC_TEXT_PRESSED
          mov edi, NTC_FACE_PRESSED
        .endif
        OCall xsi.GetColor, edi
        mov edi, dRadius
        sub edi, dPixel
        OCall xsi.FillBox, addr Rct, edi, eax
      .endif

      ;Frame around the part with the keyboard
      mov eax, [xsi].dCtlState
      and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
      lea ecx, [ebx + 1]
      mov dFocused, FALSE
      .if eax == NEOS_FOCUSED && ebx == [xsi].dCurSel && ecx == dPart
        mov dFocused, TRUE
        mov edi, NTC_FACE
        .if ecx == [xsi].dHotPart
          mov edi, NTC_FACE_HOT
        .endif
        OCall xsi.GetColor, NTC_FACE
        OCall xsi.PaintFocusBox, addr Rct, edi, eax
        .if eax != FALSE
          mov dFocused, FALSE                           ;It is painted
        .endif
      .endif
      .if dFocused != FALSE
        mov ecx, dPart
        OCall xsi.GetFocusColor
        mov edi, dRadius
        OCall xsi.FillBox, addr Rct, edi, eax
        mov edi, dPixel
        shl edi, 1
        neg edi
        GrowRect Rct, edi
        mov edi, NTC_FACE
        mov ecx, dPart
        .if ecx == [xsi].dHotPart
          mov edi, NTC_FACE_HOT
        .endif
        OCall xsi.GetColor, edi
        mov edi, dRadius
        sub edi, dPixel
        sub edi, dPixel
        OCall xsi.FillBox, addr Rct, edi, eax
      .endif

      mov edi, $32($OCall(xsi.GetColor, dClrText))
      .if dPart == NPB_PART_MORE || dPart < NPB_PART_ARROW
        invoke SetTextColor, [xsi].Canvas.hDC, edi
        mov xdi, $OfsCStr("...")
        .if dPart != NPB_PART_MORE
          OCall xsi.GetItem, ebx
          lea xdi, [xax + sizeof(NEO_ITEM)]
          OCall xsi.Scale, NPB_PADDING - 1
          add Item.left, eax
        .endif
        mov ecx, DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
        .if dPart == NPB_PART_MORE
          or ecx, DT_CENTER
        .endif
        mov eax, ecx
        invoke DrawText, [xsi].Canvas.hDC, xdi, -1, addr Item, eax
        invoke GdiFlush
      .else
        OCall xsi.DrawArrow, addr Item, NEO_ARROW_RIGHT, edi
      .endif
    .endif

    ;Next: "..." -> part -> its arrow -> next part
    .if dPart == NPB_PART_MORE
      lea eax, [ebx + 1]
    .elseif dPart >= NPB_PART_ARROW
      inc ebx
      lea eax, [ebx + 1]
    .else
      lea eax, [ebx + NPB_PART_ARROW]
    .endif
    mov dPart, eax
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = Index + 1, NPB_PART_ARROW + index, NPB_PART_MORE or NEO_PART_NONE.

Method NeoPathBar.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, [xsi].dFirst
  .if ebx != 0
    OCall xsi.GetItemRect, ebx, addr Rct
    mov eax, sdX
    .if SDWORD ptr eax < Rct.left
      mov eax, NPB_PART_MORE
      ExitMethod
    .endif
  .endif
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Rct
    mov eax, sdX
    .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right
      lea eax, [ebx + 1]
      ExitMethod
    .endif
    .if [xsi].dStyle & (NPBS_LISTS or NPBS_FOLDERS)
      OCall xsi.GetArrowRect, ebx, addr Rct
      mov eax, sdX
      .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right
        lea eax, [ebx + NPB_PART_ARROW]
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.PartPress
; Purpose:    A part was pressed. The click that closes a list comes here too, it must not open it
;             again.
; Arguments:  Arg1: Part.
;             Arg2: X position.
;             Arg3: Y position.
; Return:     Nothing.

Method NeoPathBar.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2z [xsi].dListShut
  mov eax, dPart
  .if eax == [xsi].dListPart
    invoke GetTickCount
    sub eax, [xsi].dListTime
    .if eax <= NPB_REOPEN
      inc [xsi].dListShut
    .endif
  .endif
  ACall xsi.PartPress, dPart, sdX, sdY
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoPathBar.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov ebx, dPart
  .if dInside != FALSE && [xsi].dListShut == FALSE
    .if ebx == NPB_PART_MORE
      OCall xsi.ShowHidden                              ;Last call, it can destroy the object
    .elseif ebx >= NPB_PART_ARROW
      sub ebx, NPB_PART_ARROW
      OCall xsi.SetCurSel, ebx
      OCall xsi.ShowList, ebx                           ;Last call, it can destroy the object
    .elseif ebx != NEO_PART_NONE
      dec ebx
      OCall xsi.GetPath, ebx, addr cText
      OCall xsi.GoTo, addr cText                        ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.SetPath
; Purpose:    Split a path into its parts.
; Arguments:  Arg1: -> Path or NULL.
; Return:     Nothing.

Method NeoPathBar.SetPath, uses xbx xdi xsi, pPath:PSTRING
  local cText[NEO_TEXT_MAX]:CHR, dSep:DWORD, dSkip:DWORD, dEnd:DWORD

  SetObject xsi
  OCall xsi.ResetItems
  .if pPath == NULL
    ExitMethod
  .endif
  invoke StrCCopy, addr cText, pPath, NEO_TEXT_MAX - 1
  mov dSep, '\'
  .ifBitSet [xsi].dStyle, NPBS_SLASH
    mov dSep, '/'
  .endif
  mov ecx, dSep
  lea xdi, cText                                        ;Start of the part
  mov xbx, xdi
  m2z dSkip                                             ;Separators that belong to the first part
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    movzx eax, CHRW ptr [xdi]
    movzx edx, CHRW ptr [xdi + sizeof(CHRW)]
  else
    movzx eax, CHRA ptr [xdi]
    movzx edx, CHRA ptr [xdi + 1]
  endif
  .if eax == ecx
    .if edx == ecx
      mov dSkip, 1                                      ;\\server\share
      add xbx, 2*sizeof(CHR)
    .else
      ;/usr: the root is a part of its own
      mov DWORD ptr dEnd, ecx                           ;Character and terminating zero
      OCall xsi.InsertItem, -1, addr dEnd, 0
      add xdi, sizeof(CHR)
      mov xbx, xdi
    .endif
  .else
    ;https://server
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ':'
      add xbx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] == ':' && CHR ptr [xbx + sizeof(CHR)] == '/' && CHR ptr [xbx + 2*sizeof(CHR)] == '/'
      add xbx, 3*sizeof(CHR)
    .else
      mov xbx, xdi
    .endif
  .endif

  m2z dEnd
  .while dEnd == FALSE
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      movzx eax, CHRW ptr [xbx]
    else
      movzx eax, CHRA ptr [xbx]
    endif
    .if eax == dSep && dSkip != 0
      dec dSkip
    .elseif eax == 0 || eax == dSep
      .if eax == 0
        inc dEnd
      .endif
      mov CHR ptr [xbx], 0
      .if CHR ptr [xdi] != 0                            ;\ at the end
        OCall xsi.InsertItem, -1, xdi, 0
      .endif
      lea xdi, [xbx + sizeof(CHR)]
    .endif
    add xbx, sizeof(CHR)
  .endw
  .if [xsi].Items.dCount != 0
    mov eax, [xsi].Items.dCount
    dec eax
    OCall xsi.SetCurSel, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.ShowHidden
; Purpose:    Show a list of the hidden parts.
; Arguments:  None.
; Return:     Nothing.

Method NeoPathBar.ShowHidden, uses xbx xdi xsi
  local hList:HMENU, Rct:RECT, hControl:HWND, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  .if [xsi].dFirst == 0
    ExitMethod
  .endif
  m2m hControl, [xsi].hWnd, xax
  mov hList, $invoke(CreatePopupMenu)
  mov ebx, [xsi].dFirst                                 ;The nearest one at the top
  .while ebx != 0
    mov eax, ebx
    dec eax
    mov xdi, $OCall(xsi.GetItem, eax)
    invoke AppendMenu, hList, MF_STRING, xbx, addr [xdi + sizeof(NEO_ITEM)]
    dec ebx
  .endw
  invoke GetClientRect, hControl, addr Rct
  mov edi, $32($OCall(xsi.Scale, NPB_RING))
  add Rct.left, edi
  sub Rct.bottom, edi
  invoke MapWindowPoints, hControl, 0, addr Rct, 2
  DCall hControl::NeoPopupMenu.Track, [xsi].pTheme, hList, Rct.left, Rct.bottom
  mov ebx, eax
  invoke DestroyMenu, hList
  invoke IsWindow, hControl
  .if eax != FALSE
    mov [xsi].dListTime, $32($invoke(GetTickCount))
    mov [xsi].dListPart, NPB_PART_MORE
    mov eax, TRUE
  .endif
  .if eax != FALSE && ebx != 0
    dec ebx
    OCall xsi.GetPath, ebx, addr cText
    OCall xsi.GoTo, addr cText                          ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.ShowList
; Purpose:    Show the list of a part.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoPathBar.ShowList, uses xbx xdi xsi, dIndex:DWORD
  local List:NEO_PATH_LIST, Rct:RECT, hControl:HWND, cText[2*NEO_TEXT_MAX]:CHR, cName[NEO_TEXT_MAX]:CHR

  SetObject xsi
  m2m hControl, [xsi].hWnd, xax
  OCall xsi.GetPath, dIndex, addr cText
  mov List.hMenu, $invoke(CreatePopupMenu)
  m2m List.dIndex, dIndex, eax
  lea xax, cText
  mov List.pPath, xax
  xor ebx, ebx
  .ifBitSet [xsi].dStyle, NPBS_LISTS
    mov ebx, $32($OCall(xsi.SendNotify, addr List, NPBN_LIST))
  .endif
  invoke IsWindow, hControl                             ;The parent can destroy the object
  .if eax == FALSE
    invoke DestroyMenu, List.hMenu
    ExitMethod
  .endif
  .if ebx == FALSE && ([xsi].dStyle & NPBS_FOLDERS)
    OCall xsi.AddFolders, List.hMenu, addr cText, dIndex
  .endif

  invoke GetMenuItemCount, List.hMenu
  .if SDWORD ptr eax > 0
    OCall xsi.GetArrowRect, dIndex, addr Rct
    mov edi, $32($OCall(xsi.Scale, 2))
    add Rct.bottom, edi
    invoke MapWindowPoints, hControl, 0, addr Rct, 2
    DCall hControl::NeoPopupMenu.Track, [xsi].pTheme, List.hMenu, Rct.left, Rct.bottom
    mov ebx, eax
    mov cName[0], 0
    .if ebx != 0
      invoke GetMenuString, List.hMenu, ebx, addr cName, NEO_TEXT_MAX, MF_BYCOMMAND
    .endif
    invoke IsWindow, hControl
    .if eax != FALSE
      mov [xsi].dListTime, $32($invoke(GetTickCount))
      mov eax, dIndex
      add eax, NPB_PART_ARROW
      mov [xsi].dListPart, eax
      mov eax, TRUE
    .endif
    .if eax != FALSE && cName[0] != 0
      ;&& is &
      lea xbx, cName
      mov xdi, xbx
      .repeat
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          movzx eax, CHRW ptr [xbx]
          mov CHRW ptr [xdi], ax
        else
          movzx eax, CHRA ptr [xbx]
          mov CHRA ptr [xdi], al
        endif
        add xbx, sizeof(CHR)
        add xdi, sizeof(CHR)
        .if eax == '&' && CHR ptr [xbx] == '&'
          add xbx, sizeof(CHR)
        .endif
      .until eax == 0

      invoke StrLength, addr cText
      .if eax != 0
        lea xcx, cText
        .if CHR ptr [xcx + sizeof(CHR)*xax - sizeof(CHR)] != '\' && \
            CHR ptr [xcx + sizeof(CHR)*xax - sizeof(CHR)] != '/'
          .ifBitSet [xsi].dStyle, NPBS_SLASH
            invoke StrCat, addr cText, $OfsCStr("/")
          .else
            invoke StrCat, addr cText, $OfsCStr("\")
          .endif
        .endif
      .endif
      invoke StrCat, addr cText, addr cName
      invoke DestroyMenu, List.hMenu
      m2z List.hMenu
      invoke StrLength, addr cText
      .if eax < NEO_TEXT_MAX
        OCall xsi.GoTo, addr cText                      ;Last call, it can destroy the object
      .else
        invoke MessageBeep, MB_OK
      .endif
    .endif
  .endif
  .if List.hMenu != 0
    invoke DestroyMenu, List.hMenu
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPathBar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoPathBarClass, $MethodAddr(NeoPathBar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPathBar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPathBar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoPathBarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
