; ==================================================================================================
; Title:      ADE_GitView.inc
; Author:     G. Friedrich
; Version:    0.1.0
; Purpose:    ObjAsm Assembler Development Environment: list of the GitHub tool.
; Notes:      Version 0.1.0, December 2026
;               - First prototype.
;             - One control for four contents (GVK_xxx): changed files, changes of a file, commits and
;               files of a commit. Scrollbars, touch and frame come from NeoScrollView.
;             - A row is a GVROW, its texts belong to the control (GvText, GvTextW).
;             - The parent gets WM_NOTIFY: NM_CLICK, NM_DBLCLK, NM_RETURN, GVN_SELECT and GVN_CHECK.
; ==================================================================================================


;Content
GV_BOX              equ   16                            ;Size of a check box at 96 DPI
GV_BOX_GAP          equ   6                             ;Space at both sides of a check box at 96 DPI

GVK_CHANGES         equ   0                             ;Changed files with check boxes
GVK_DIFF            equ   1                             ;Changes of a file
GVK_LOG             equ   2                             ;Commits
GVK_FILES           equ   3                             ;Files of a commit

;Kinds of rows
GVR_GROUP           equ   0
GVR_FILE            equ   1
GVR_CONTEXT         equ   2                             ;Diff: unchanged line
GVR_ADD             equ   3
GVR_DEL             equ   4
GVR_HUNK            equ   5
GVR_NOTE            equ   6
GVR_COMMIT          equ   7

;State of a row
GVS_CHECKED         equ   BIT00
GVS_BINARY          equ   BIT01                         ;No numbers of lines
GVS_UNPUSHED        equ   BIT02                         ;Commit that is not on the server
GVS_MERGE           equ   BIT03                         ;Commit with several parents
GVS_COUNTED         equ   BIT04                         ;dNum1 and dNum2 are valid
GVS_UNTRACKED       equ   BIT05                         ;File that is taken out of the index
GVS_HIDDEN          equ   BIT06                         ;Not shown, see ADE_GitFilter.inc
GVS_BLOCKED         equ   BIT07                         ;File in a folder that never goes to GitHub
GVS_UNSURE          equ   BIT08                         ;Git calls it binary, ADE looks itself (ADE_GitText.inc)

;Groups of changed files
GVG_CONFLICT        equ   0
GVG_SOURCE          equ   1
GVG_PROGRAM         equ   2
GVG_NEW             equ   3
GVG_COUNT           equ   4

;Notifications
GVN_SELECT          equ   -2301                         ;Another row by keyboard
GVN_CHECK           equ   -2302                         ;A check box has changed

GVROW struct
  dType             DWORD     ?                         ;GVR_xxx
  dState            DWORD     ?                         ;GVS_xxx
  dGroup            DWORD     ?                         ;GVG_xxx
  dMark             DWORD     ?                         ;M, A, D, T, U or ?
  dNum1             DWORD     ?                         ;Lines added, old line number. Group: shown files
  dNum2             DWORD     ?                         ;Lines removed, new line number. Group: all files
  dLane             DWORD     ?                         ;Commit: column of the graph
  dLanesUp          DWORD     ?                         ;Bits: lanes that come from above
  dLanesDown        DWORD     ?                         ;Bits: lanes that go on below
  dLanesIn          DWORD     ?                         ;Bits: lanes from above that end in this commit
  dLanesOut         DWORD     ?                         ;Bits: lanes to the parents
  pText             PSTRINGW  ?                         ;Path, line or subject
  pText2            PSTRINGW  ?                         ;Name in the path, author
  pText3            PSTRINGW  ?                         ;Date
  pText4            PSTRINGW  ?                         ;Hash
  pText5            PSTRINGW  ?                         ;Branches and tags
  pText6            PSTRINGW  ?                         ;Parents
GVROW ends
PGVROW typedef ptr GVROW

GV_ROW_STEP         equ   256
GV_LANES            equ   16                            ;Shown lanes of the graph
GV_TIP_CHARS        equ   1200

GitText             proto :POINTER, :DWORD
GvFreeTexts         proto :POINTER
GvTipOff            proto :POINTER
GvGroupCheck        proto :POINTER, :DWORD

CStr szGitViewClass, "ADE_GitView"
CStr szGitCheckClass, "ADE_GitCheck"

Object GitView,, NeoScrollView
  RedefineMethod    Done
  RedefineMethod    DrawCheckMark,      PRECT, DWORD, COLORREF
  RedefineMethod    GetExtent
  RedefineMethod    GetRowCount
  RedefineMethod    GetRowHeight
  RedefineMethod    PaintRows
  RedefineMethod    PartAt,             SDWORD, SDWORD
  RedefineMethod    PartDrag,           SDWORD, SDWORD
  RedefineMethod    PartPress,          DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,        DWORD, DWORD
  RedefineMethod    OnMouseMove,        WPARAM, LPARAM
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM
  StaticMethod      Startup

  VirtualEvent      OnKeyDown,          WM_KEYDOWN

  Embed             Tip,                NeoTooltip
  DefineVariable    dContent,           DWORD,        GVK_CHANGES
  DefineVariable    pRows,              POINTER,      NULL      ;-> GVROW array
  DefineVariable    dCount,             DWORD,        0
  DefineVariable    dCapacity,          DWORD,        0
  DefineVariable    pIndex,             POINTER,      NULL      ;-> DWORDs: shown rows or NULL = all
  DefineVariable    dShown,             DWORD,        0         ;Rows in pIndex
  DefineVariable    pTexts,             POINTER,      NULL      ;Chain of the texts
  DefineVariable    dSel,               DWORD,        -1        ;Selected row (position in the view)
  DefineVariable    dMaxChars,          DWORD,        0         ;Diff: longest line
  DefineVariable    dLaneCount,         DWORD,        0         ;Commits: used lanes
  DefineVariable    hFixFont,           HFONT,        0         ;Diff
  DefineVariable    dFixDpi,            DWORD,        0
  DefineVariable    dFixWidth,          DWORD,        8
  DefineVariable    dFixHeight,         DWORD,        16
  DefineVariable    dTipRow,            DWORD,        -1
  DefineVariable    pEmptyText,         PSTRING,      NULL      ;Shown if there are no rows
  DefineVariable    cTip,               CHR,          GV_TIP_CHARS dup(0)

  RedefineVariable  pClassName,         offset szGitViewClass
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     GitCheck
; Purpose:    Check box without text above the list. Size and look are those of the boxes in the list.

Object GitCheck,, NeoCheckBox
  RedefineMethod    DrawCheckMark,      PRECT, DWORD, COLORREF
  RedefineMethod    Paint,              PRECT
  RedefineMethod    WndProc,            DWORD, WPARAM, LPARAM
  RedefineMethod    Startup

  RedefineVariable  pClassName,         offset szGitCheckClass
ObjectEnd

.data
align ALIGN_DATA
dGvLeftOut          DWORD     0                         ;Files that the last "all" has not ticked
GvUserColors        DWORD     6 dup(0)                  ;Setup > GitHub, bit 24 = set, otherwise automatic

.const
align ALIGN_DATA
GvLaneColors        DWORD     0E08A3Ch, 04FA83Dh, 03C78E0h, 0C060B8h, 0A8A02Ch, 05A5AE0h, 02CA8C8h, 0B09080h  ;BGR

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GvClear
; Purpose:    Remove all rows and texts.
; Arguments:  Arg1: -> GitView.
; Return:     Nothing.

GvClear proc uses xbx xsi pView:POINTER
  mov xsi, pView
  .if [xsi].$Obj(GitView).pRows != NULL
    MemFree [xsi].$Obj(GitView).pRows
    m2z [xsi].$Obj(GitView).pRows
  .endif
  .if [xsi].$Obj(GitView).pIndex != NULL
    MemFree [xsi].$Obj(GitView).pIndex
    m2z [xsi].$Obj(GitView).pIndex
  .endif
  invoke GvFreeTexts, [xsi].$Obj(GitView).pTexts
  m2z [xsi].$Obj(GitView).pTexts
  m2z [xsi].$Obj(GitView).dCount
  m2z [xsi].$Obj(GitView).dCapacity
  m2z [xsi].$Obj(GitView).dShown
  m2z [xsi].$Obj(GitView).dMaxChars
  m2z [xsi].$Obj(GitView).dLaneCount
  mov [xsi].$Obj(GitView).dSel, -1
  invoke GvTipOff, xsi
  ret
GvClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvFreeTexts
; Purpose:    Release a chain of texts.
; Arguments:  Arg1: -> First text or NULL.
; Return:     Nothing.

GvFreeTexts proc uses xbx xdi pChain:POINTER
  mov xbx, pChain
  .while xbx != NULL
    mov xdi, xbx
    mov xbx, POINTER ptr [xbx]
    MemFree xdi
  .endw
  ret
GvFreeTexts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvTextW
; Purpose:    Keep a copy of a text.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Text.
;             Arg3: Characters.
; Return:     xax -> Text.

GvTextW proc uses xbx pView:POINTER, pText:PSTRINGW, dChars:DWORD
  mov eax, dChars
  lea eax, [2*eax + 16]
  MemAlloc eax
  mov xbx, xax
  mov xcx, pView
  m2m POINTER ptr [xbx], [xcx].$Obj(GitView).pTexts, xax
  mov [xcx].$Obj(GitView).pTexts, xbx
  add xbx, 8
  mov eax, dChars
  add eax, eax
  .if eax != 0
    invoke MemClone, xbx, pText, eax
  .endif
  mov eax, dChars
  mov CHRW ptr [xbx + sizeof(CHRW)*xax], 0
  mov xax, xbx
  ret
GvTextW endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvText
; Purpose:    Keep a text of git.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Bytes.
;             Arg3: Number of bytes.
;             Arg4: Width of a tab or zero = keep the tabs.
; Return:     xax -> Text, ecx = characters.

GvText proc uses xbx xdi xsi pView:POINTER, pBytes:POINTER, dBytes:DWORD, dTab:DWORD
  local pTemp:POINTER, pWide:POINTER, dTabs:DWORD, dChars:DWORD

  mov xsi, $invoke(GitText, pBytes, dBytes)
  mov pTemp, xax
  ;Count the tabs
  xor ecx, ecx
  xor edx, edx
  .while CHRW ptr [xsi + sizeof(CHRW)*xcx] != 0
    .if CHRW ptr [xsi + sizeof(CHRW)*xcx] == 9
      inc edx
    .endif
    inc ecx
  .endw
  mov dTabs, edx
  mov dChars, ecx
  .if edx == 0 || dTab == 0
    invoke GvTextW, pView, pTemp, dChars
    mov xbx, xax
  .else
    mov eax, dTabs
    mul dTab
    add eax, dChars
    lea eax, [2*eax + 8]
    MemAlloc eax
    mov pWide, xax
    mov xdi, xax
    xor ebx, ebx                                        ;Column
    .while CHRW ptr [xsi] != 0
      mov ax, CHRW ptr [xsi]
      .if ax == 9
        .repeat
          mov CHRW ptr [xdi], " "
          add xdi, sizeof(CHRW)
          inc ebx
          mov eax, ebx
          xor edx, edx
          div dTab
        .until edx == 0
      .else
        mov CHRW ptr [xdi], ax
        add xdi, sizeof(CHRW)
        inc ebx
      .endif
      add xsi, sizeof(CHRW)
    .endw
    mov dChars, ebx
    invoke GvTextW, pView, pWide, dChars
    mov xbx, xax
    MemFree pWide
  .endif
  MemFree pTemp
  mov xax, xbx
  mov ecx, dChars
  ret
GvText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvAdd
; Purpose:    Append a row. All members except the type are zero.
; Arguments:  Arg1: -> GitView.
;             Arg2: GVR_xxx.
; Return:     xax -> GVROW, valid until the next row is appended.

GvAdd proc uses xbx xdi xsi pView:POINTER, dType:DWORD
  local dNewCap:DWORD

  mov xsi, pView
  mov ebx, [xsi].$Obj(GitView).dCount
  .if ebx >= [xsi].$Obj(GitView).dCapacity
    lea eax, [2*ebx + GV_ROW_STEP]
    mov dNewCap, eax
    mov ecx, sizeof(GVROW)
    mul ecx
    MemAlloc eax
    mov xdi, xax
    .if ebx != 0
      mov eax, ebx
      mov ecx, sizeof(GVROW)
      mul ecx
      invoke MemClone, xdi, [xsi].$Obj(GitView).pRows, eax
      MemFree [xsi].$Obj(GitView).pRows
    .endif
    mov [xsi].$Obj(GitView).pRows, xdi
    m2m [xsi].$Obj(GitView).dCapacity, dNewCap, eax
  .endif
  mov eax, ebx
  mov ecx, sizeof(GVROW)
  mul ecx
  mov xdi, [xsi].$Obj(GitView).pRows
  add xdi, xax
  invoke MemZero, xdi, sizeof(GVROW)
  m2m [xdi].GVROW.dType, dType, eax
  inc [xsi].$Obj(GitView).dCount
  mov xax, xdi
  ret
GvAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvRow
; Purpose:    Get a row.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view.
; Return:     xax -> GVROW or NULL.

GvRow proc pView:POINTER, dRow:DWORD
  mov xcx, pView
  mov eax, dRow
  .if [xcx].$Obj(GitView).pIndex != NULL
    .if eax >= [xcx].$Obj(GitView).dShown
      xor eax, eax
      ret
    .endif
    mov xdx, [xcx].$Obj(GitView).pIndex
    mov eax, DWORD ptr [xdx + 4*xax]
  .endif
  .if eax >= [xcx].$Obj(GitView).dCount
    xor eax, eax
    ret
  .endif
  mov edx, sizeof(GVROW)
  mul edx
  add xax, [xcx].$Obj(GitView).pRows
  ret
GvRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvRowAll
; Purpose:    Get a row, also one that is hidden by a filter.
; Arguments:  Arg1: -> GitView.
;             Arg2: Index of the row in the whole list.
; Return:     xax -> GVROW or NULL.

GvRowAll proc pView:POINTER, dRow:DWORD
  mov xcx, pView
  mov eax, dRow
  .if eax >= [xcx].$Obj(GitView).dCount
    xor eax, eax
    ret
  .endif
  mov edx, sizeof(GVROW)
  mul edx
  add xax, [xcx].$Obj(GitView).pRows
  ret
GvRowAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvSelRow
; Purpose:    Get the selected row.
; Arguments:  Arg1: -> GitView.
; Return:     xax -> GVROW or NULL.

GvSelRow proc pView:POINTER
  mov xcx, pView
  invoke GvRow, xcx, [xcx].$Obj(GitView).dSel
  ret
GvSelRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvChanged
; Purpose:    Show changed rows.
; Arguments:  Arg1: -> GitView.
; Return:     Nothing.

GvChanged proc uses xsi pView:POINTER
  mov xsi, pView
  OCall xsi::GitView.Changed
  ret
GvChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvSelect
; Purpose:    Select a row and make it visible.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view or -1.
; Return:     Nothing.

GvSelect proc uses xsi pView:POINTER, dRow:DWORD
  mov xsi, pView
  m2m [xsi].$Obj(GitView).dSel, dRow, eax
  .if eax != -1
    OCall xsi::GitView.ShowRow, dRow
  .endif
  OCall xsi::GitView.Invalidate
  ret
GvSelect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvToggle
; Purpose:    Change the check box of a file or of all shown files of a group. Files in blocked folders
;             are only ticked one by one.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view.
; Return:     Nothing.

GvToggle proc uses xbx xdi xsi pView:POINTER, dRow:DWORD
  local dSet:DWORD

  mov xsi, pView
  .if [xsi].$Obj(GitView).dContent == GVK_CHANGES
    invoke GvRow, xsi, dRow
    .if xax != NULL && [xax].GVROW.dGroup != GVG_CONFLICT
      mov xdi, xax
      mov dGvLeftOut, 0
      .if [xdi].GVROW.dType == GVR_FILE
        xor [xdi].GVROW.dState, GVS_CHECKED
      .else
        ;All checked: remove all, otherwise check all
        invoke GvGroupCheck, xsi, dRow
        mov dSet, TRUE
        .if eax == BST_CHECKED
          mov dSet, FALSE
        .endif
        mov ebx, dRow
        .while TRUE
          inc ebx
          invoke GvRow, xsi, ebx
          .break .if xax == NULL
          .break .if [xax].GVROW.dType != GVR_FILE
          .if dSet == FALSE
            and [xax].GVROW.dState, not GVS_CHECKED
          .elseif !([xax].GVROW.dState & GVS_BLOCKED)
            or [xax].GVROW.dState, GVS_CHECKED
          .elseif !([xax].GVROW.dState & GVS_CHECKED)
            inc dGvLeftOut
          .endif
        .endw
      .endif
      OCall xsi::GitView.Invalidate
      OCall xsi::GitView.SendNotify, NULL, GVN_CHECK
    .endif
  .endif
  ret
GvToggle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvGroupCheck
; Purpose:    Find the state of the check box of a group.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position of the group in the view.
; Return:     eax = BST_UNCHECKED, BST_CHECKED or BST_INDETERMINATE.

GvGroupCheck proc uses xbx xdi pView:POINTER, dRow:DWORD
  xor edi, edi                                          ;Bit 0: one is checked, bit 1: one is not
  mov ebx, dRow
  .while TRUE
    inc ebx
    invoke GvRow, pView, ebx
    .break .if xax == NULL
    .break .if [xax].GVROW.dType != GVR_FILE
    .if [xax].GVROW.dState & GVS_CHECKED
      or edi, 1
    .elseif !([xax].GVROW.dState & GVS_BLOCKED)
      or edi, 2
    .endif
  .endw
  mov eax, BST_UNCHECKED
  .if edi == 1
    mov eax, BST_CHECKED
  .elseif edi == 3
    mov eax, BST_INDETERMINATE
  .endif
  ret
GvGroupCheck endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvIsDark
; Purpose:    Find out if a background is dark.
; Arguments:  Arg1: COLORREF.
; Return:     eax = TRUE or FALSE.

GvIsDark proc dColor:DWORD
  movzx eax, BYTE ptr dColor                            ;Red
  movzx ecx, BYTE ptr dColor[1]                         ;Green
  movzx edx, BYTE ptr dColor[2]                         ;Blue
  add eax, ecx
  add eax, ecx
  add eax, edx
  .if eax < 4*128
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
GvIsDark endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvFill
; Purpose:    Fill an area.
; Arguments:  Arg1: HDC.
;             Arg2-5: Left, top, right, bottom.
;             Arg6: COLORREF.
; Return:     Nothing.

GvFill proc hDC:HDC, dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, dColor:DWORD
  local Area:RECT, hBrush:HBRUSH

  m2m Area.left, dX1, eax
  m2m Area.top, dY1, eax
  m2m Area.right, dX2, eax
  m2m Area.bottom, dY2, eax
  invoke SetDCBrushColor, hDC, dColor
  mov hBrush, $invoke(GetStockObject, DC_BRUSH)
  invoke FillRect, hDC, addr Area, hBrush
  ret
GvFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvPut
; Purpose:    Write a text in one line.
; Arguments:  Arg1: HDC.
;             Arg2-5: Left, top, right, bottom.
;             Arg6: -> Text.
;             Arg7: COLORREF.
;             Arg8: DT_xxx.
; Return:     eax = Width of the text, not larger than the area.

GvPut proc hDC:HDC, dX1:DWORD, dY1:DWORD, dX2:DWORD, dY2:DWORD, pText:PSTRINGW, dColor:DWORD, dFlags:DWORD
  local Area:RECT, TextSize:POINT, dLen:DWORD, dWidth:DWORD

  mov dWidth, 0
  mov eax, dX2
  .if SDWORD ptr eax > dX1 && pText != NULL
    m2m Area.left, dX1, eax
    m2m Area.top, dY1, eax
    m2m Area.right, dX2, eax
    m2m Area.bottom, dY2, eax
    invoke SetTextColor, hDC, dColor
    mov dLen, $32($invoke(StrLengthW, pText))
    m2z TextSize.x
    invoke GetTextExtentPoint32W, hDC, pText, dLen, addr TextSize
    or dFlags, DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke DrawTextW, hDC, pText, dLen, addr Area, dFlags
    mov eax, dX2
    sub eax, dX1
    .if eax > TextSize.x
      mov eax, TextSize.x
    .endif
    mov dWidth, eax
  .endif
  mov eax, dWidth
  ret
GvPut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvLine
; Purpose:    Draw a smooth line of the graph.
; Arguments:  Arg1: -> GitView.
;             Arg2-5: X1, Y1, X2, Y2.
;             Arg6: Width in 1/10 pixel.
;             Arg7: COLORREF.
; Return:     Nothing.

GvLine proc uses xsi pView:POINTER, sdX1:SDWORD, sdY1:SDWORD, sdX2:SDWORD, sdY2:SDWORD, sdWidth:SDWORD, dColor:DWORD
  local r4X1:REAL4, r4Y1:REAL4, r4X2:REAL4, r4Y2:REAL4, r4Width:REAL4

  mov xsi, pView
  fild sdX1
  fstp r4X1
  fild sdY1
  fstp r4Y1
  fild sdX2
  fstp r4X2
  fild sdY2
  fstp r4Y2
  fild sdWidth
  fmul $CReal4(0.1)
  fstp r4Width
  or dColor, 0FF000000h
  OCall [xsi].$Obj(GitView).Canvas::PixelCanvas.DrawSmoothLine, r4X1, r4Y1, r4X2, r4Y2, r4Width, dColor
  ret
GvLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvDot
; Purpose:    Draw a point of the graph.
; Arguments:  Arg1: -> GitView.
;             Arg2-3: X, Y of the center.
;             Arg4: Diameter in 1/10 pixel.
;             Arg5: COLORREF.
; Return:     Nothing.

GvDot proc uses xsi pView:POINTER, sdX:SDWORD, sdY:SDWORD, sdWidth:SDWORD, dColor:DWORD
  local r4X1:REAL4, r4X2:REAL4, r4Y:REAL4, r4Width:REAL4

  mov xsi, pView
  fild sdX
  fsub $CReal4(0.05)
  fst r4X1
  fadd $CReal4(0.1)
  fstp r4X2
  fild sdY
  fstp r4Y
  fild sdWidth
  fmul $CReal4(0.1)
  fstp r4Width
  or dColor, 0FF000000h
  OCall [xsi].$Obj(GitView).Canvas::PixelCanvas.DrawSmoothLine, r4X1, r4Y, r4X2, r4Y, r4Width, dColor
  ret
GvDot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvFont
; Purpose:    Create the font of the diff for the present DPI.
; Arguments:  Arg1: -> GitView.
; Return:     Nothing.

GvFont proc uses xbx xsi pView:POINTER
  local hDC:HDC, hPrev:HFONT, TextSize:POINT, dHeight:DWORD

  mov xsi, pView
  mov eax, dAdeDpi
  .if [xsi].$Obj(GitView).hFixFont == 0 || eax != [xsi].$Obj(GitView).dFixDpi
    mov [xsi].$Obj(GitView).dFixDpi, eax
    .if [xsi].$Obj(GitView).hFixFont != 0
      invoke DeleteObject, [xsi].$Obj(GitView).hFixFont
    .endif
    invoke AdeScale, 14
    neg eax
    mov dHeight, eax
    invoke CreateFont, dHeight, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, \
                       FIXED_PITCH or FF_MODERN, $OfsCStr("Consolas")
    mov [xsi].$Obj(GitView).hFixFont, xax
    mov hDC, $invoke(GetDC, [xsi].$Obj(GitView).hWnd)
    mov hPrev, $invoke(SelectObject, hDC, [xsi].$Obj(GitView).hFixFont)
    mov TextSize.x, 80
    mov TextSize.y, 16
    invoke GetTextExtentPoint32W, hDC, $OfsCStrW("0000000000"), 10, addr TextSize
    invoke SelectObject, hDC, hPrev
    invoke ReleaseDC, [xsi].$Obj(GitView).hWnd, hDC
    mov eax, TextSize.x
    xor edx, edx
    mov ecx, 10
    div ecx
    mov [xsi].$Obj(GitView).dFixWidth, eax
    m2m [xsi].$Obj(GitView).dFixHeight, TextSize.y, eax
  .endif
  ret
GvFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvCheckZone
; Purpose:    Get the width of the area of the check boxes.
; Arguments:  Arg1: -> GitView.
; Return:     eax = Pixel or zero = no check boxes.

GvCheckZone proc pView:POINTER
  mov xcx, pView
  xor eax, eax
  .if [xcx].$Obj(GitView).dContent == GVK_CHANGES
    OCall xcx::GitView.Scale, 34
  .endif
  ret
GvCheckZone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvBoxLeft
; Purpose:    Get the left side of the check boxes in the window of the list, see GvPaintFile.
; Arguments:  Arg1: -> GitView.
; Return:     eax = Pixel.

GvBoxLeft proc uses xbx xsi pView:POINTER
  mov xsi, pView
  mov ebx, $32($OCall(xsi::GitView.Scale, -(NEO_VIEW_RING + 1)))  ;View.left, see NeoScrollView
  OCall xsi::GitView.Scale, GV_BOX_GAP
  sub eax, ebx
  ret
GvBoxLeft endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvBoxRect
; Purpose:    Get the place of a check box: in the middle of the row.
; Arguments:  Arg1: -> NeoControl (GitView or GitCheck).
;             Arg2: Left side of the box.
;             Arg3: -> RECT of the row.
;             Arg4: -> RECT that receives the place.
; Return:     Nothing.

GvBoxRect proc uses xbx xdi pControl:POINTER, dLeft:DWORD, pRow:PRECT, pBox:PRECT
  mov xcx, pControl
  mov edi, $32($OCall(xcx::NeoControl.Scale, GV_BOX))
  mov xbx, pBox
  mov xcx, pRow
  mov eax, [xcx].RECT.top
  add eax, [xcx].RECT.bottom
  sub eax, edi
  sar eax, 1
  mov [xbx].RECT.top, eax
  add eax, edi
  mov [xbx].RECT.bottom, eax
  mov eax, dLeft
  mov [xbx].RECT.left, eax
  add eax, edi
  mov [xbx].RECT.right, eax
  ret
GvBoxRect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvPaintDash
; Purpose:    Paint the dash of a partly ticked box: 2 pixels high at 96 DPI, in the middle.
; Arguments:  Arg1: -> NeoControl (GitView or GitCheck).
;             Arg2: -> RECT of the box.
;             Arg3: COLORREF.
; Return:     Nothing.

GvPaintDash proc uses xbx xdi xsi pControl:POINTER, pBox:PRECT, dColor:COLORREF
  local Dash:RECT

  mov xsi, pControl
  mov xbx, pBox
  CloneRect Dash, RECT ptr [xbx], xax
  OCall xsi::NeoControl.Scale, 4                        ;Space at the left and the right side
  add Dash.left, eax
  sub Dash.right, eax
  mov edi, $32($OCall(xsi::NeoControl.Scale, 1))        ;Half of the height
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  sar eax, 1
  mov Dash.top, eax
  mov Dash.bottom, eax
  sub Dash.top, edi
  add Dash.bottom, edi
  OCall xsi::NeoControl.FillBox, addr Dash, 0, dColor
  ret
GvPaintDash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvPaintFile
; Purpose:    Paint a group or a file.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view.
;             Arg3: -> GVROW.
;             Arg4: -> RECT.
; Return:     Nothing.

GvPaintFile proc uses xbx xdi xsi pView:POINTER, dRow:DWORD, pRow:PGVROW, pRect:PRECT
  local Rct:RECT, Box:RECT, hDC:HDC, dColor:DWORD, dDim:DWORD, dState:DWORD, dPosX:DWORD, dRight:DWORD
  local dClrAdd:DWORD, dClrDel:DWORD, dMark:DWORD, dDpi:DWORD, hPrev:HFONT, dGap:DWORD, dCell:DWORD
  local cNum[32]:CHR, dLeft:DWORD, cFolder[MAX_PATH]:CHR, dWidth:DWORD, dNameMin:DWORD

  mov xsi, pView
  mov xbx, pRow
  invoke CopyRect, addr Rct, pRect
  m2m hDC, [xsi].$Obj(GitView).Canvas.hDC, xax
  mov dGap, $32($OCall(xsi::GitView.Scale, GV_BOX_GAP))
  mov dCell, $32($OCall(xsi::GitView.Scale, 44))

  mov dState, 0
  mov eax, dRow
  .if eax == [xsi].$Obj(GitView).dSel
    mov dState, NVR_SELECTED or NVR_FOCUS
  .endif
  inc eax
  .if eax == [xsi].$Obj(GitView).dHotPart
    or dState, NVR_HOT
  .endif
  mov dColor, $32($OCall(xsi::GitView.PaintBox, addr Rct, dState))
  OCall xsi::GitView.GetColor, NTC_TEXT_DISABLED
  mov dDim, eax
  OCall xsi::GitView.GetColor, NTC_FACE
  invoke GvIsDark, eax
  .if eax != FALSE
    mov dClrAdd, 07BD067h
    mov dClrDel, 07A7AF2h
  .else
    mov dClrAdd, 037801Ah
    mov dClrDel, 02E22CFh
  .endif
  .if (dState & NVR_SELECTED) && ([xsi].$Obj(GitView).dCtlState & NEOS_FOCUSED)
    m2m dDim, dColor, eax
    m2m dClrAdd, dColor, eax
    m2m dClrDel, dColor, eax
  .endif

  mov eax, Rct.left
  add eax, dGap
  mov dLeft, eax
  .if [xsi].$Obj(GitView).dContent == GVK_CHANGES
    ;Check box
    invoke GvBoxRect, xsi, dLeft, addr Rct, addr Box
    .if [xbx].GVROW.dGroup != GVG_CONFLICT
      mov dMark, BST_UNCHECKED
      .if [xbx].GVROW.dType == GVR_GROUP
        mov dMark, $32($invoke(GvGroupCheck, xsi, dRow))
      .elseif [xbx].GVROW.dState & GVS_CHECKED
        mov dMark, BST_CHECKED
      .endif
      OCall xsi::GitView.PaintCheck, addr Box, dMark, dState
      invoke GdiFlush
    .endif
    mov eax, Box.right
    add eax, dGap
    mov dLeft, eax
  .endif
  mov eax, Rct.right
  sub eax, dGap
  mov dRight, eax

  .if [xbx].GVROW.dType == GVR_GROUP
    mov eax, [xsi].$Obj(GitView).dDpi
    mov dDpi, eax
    OCall [xsi].$Obj(GitView).pTheme::NeoTheme.GetBoldFont, dDpi
    mov hPrev, $invoke(SelectObject, hDC, xax)
    invoke GvPut, hDC, dLeft, Rct.top, dRight, Rct.bottom, [xbx].GVROW.pText, dColor, DT_LEFT
    add eax, dLeft
    mov dPosX, eax
    mov eax, [xbx].GVROW.dNum2
    .if eax != 0                                        ;Number of files
      .if eax == [xbx].GVROW.dNum1
        invoke wsprintf, addr cNum, $OfsCStr(" (%u)"), [xbx].GVROW.dNum2
      .else
        invoke wsprintf, addr cNum, $OfsCStr(" (%u of %u)"), [xbx].GVROW.dNum1, [xbx].GVROW.dNum2
      .endif
      invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, addr cNum, dColor, DT_LEFT
    .endif
    invoke SelectObject, hDC, hPrev
    ret
  .endif

  ;Right side: number of lines or a word. In a narrow panel the name needs the room, the tooltip
  ;shows the rest.
  mov eax, $32($OCall(xsi::GitView.Scale, 60))          ;Smallest room for the name
  add eax, dLeft
  mov dNameMin, eax                                     ;Nothing at the right side begins before
  xor edi, edi                                          ;-> Word
  mov eax, [xbx].GVROW.dMark
  .if eax == "U"
    mov xdi, $OfsCStr("conflict")
  .elseif eax == "D"
    mov xdi, $OfsCStr("deleted")
  .elseif [xbx].GVROW.dState & GVS_BINARY
    mov xdi, $OfsCStr("binary")
  .endif
  .if xdi != NULL
    OCall xsi::GitView.GetTextWidth, xdi
    mov dPosX, eax
    mov eax, dRight
    sub eax, dPosX
    mov dPosX, eax
    .if SDWORD ptr eax >= dNameMin
      invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, xdi, dDim, DT_LEFT
      mov eax, dPosX
      sub eax, dGap
      mov dRight, eax
    .endif
  .elseif [xbx].GVROW.dState & GVS_COUNTED
    mov eax, dRight
    sub eax, dCell
    mov dPosX, eax
    sub eax, dCell
    .if SDWORD ptr eax >= dNameMin
      invoke wsprintf, addr cNum, $OfsCStr("-%u"), [xbx].GVROW.dNum2
      invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, addr cNum, dClrDel, DT_RIGHT
      mov eax, dPosX
      mov dRight, eax
      sub eax, dCell
      mov dPosX, eax
      invoke wsprintf, addr cNum, $OfsCStr("+%u"), [xbx].GVROW.dNum1
      invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, addr cNum, dClrAdd, DT_RIGHT
      m2m dRight, dPosX, eax
    .endif
  .endif

  ;Name, behind it the folder
  invoke GvPut, hDC, dLeft, Rct.top, dRight, Rct.bottom, [xbx].GVROW.pText2, dColor, DT_LEFT
  mov dWidth, eax
  mov xax, [xbx].GVROW.pText2
  .if xax > [xbx].GVROW.pText
    sub xax, [xbx].GVROW.pText
    shr eax, 1                                          ;Characters with the last backslash
    .if eax < MAX_PATH - 1
      mov edi, eax                                      ;StrCCopy counts characters
      dec edi
      invoke StrCCopyW, addr cFolder, [xbx].GVROW.pText, edi
      mov eax, dLeft
      add eax, dWidth
      add eax, dGap
      mov dLeft, eax
      mov ecx, dRight
      sub ecx, eax
      .if SDWORD ptr ecx > dCell
        invoke GvPut, hDC, dLeft, Rct.top, dRight, Rct.bottom, addr cFolder, dDim, DT_LEFT or DT_PATH_ELLIPSIS
      .endif
    .endif
  .endif
  ret
GvPaintFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvGraphWidth
; Purpose:    Get the width of the graph.
; Arguments:  Arg1: -> GitView.
; Return:     eax = Pixel.

GvGraphWidth proc uses xbx xsi pView:POINTER
  mov xsi, pView
  xor eax, eax
  .if [xsi].$Obj(GitView).pIndex == NULL                ;A selection of commits has no graph
    mov ebx, [xsi].$Obj(GitView).dLaneCount
    .if ebx > GV_LANES
      mov ebx, GV_LANES
    .endif
    imul ebx, ebx, 14
    add ebx, 10
    OCall xsi::GitView.Scale, ebx
  .endif
  ret
GvGraphWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvPaintCommit
; Purpose:    Paint a commit: graph, branches and tags, subject, author, date, hash.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view.
;             Arg3: -> GVROW.
;             Arg4: -> RECT.
; Return:     Nothing.

GvPaintCommit proc uses xbx xdi xsi pView:POINTER, dRow:DWORD, pRow:PGVROW, pRect:PRECT
  local Rct:RECT, hDC:HDC, dColor:DWORD, dDim:DWORD, dState:DWORD, dPosX:DWORD, dRight:DWORD, dGap:DWORD
  local dStep:DWORD, dMidX:DWORD, dMidY:DWORD, dLaneX:DWORD, dClrFace:DWORD, dBit:DWORD, dLine:DWORD
  local dWidth:DWORD, dClrLane:DWORD, dGraph:DWORD, cRef[128]:CHR, dClrRef:DWORD, dClrRefText:DWORD
  local Tag:RECT, dBig:DWORD, dSmall:DWORD, dRefW:DWORD, dRound:DWORD

  mov xsi, pView
  mov xbx, pRow
  invoke CopyRect, addr Rct, pRect
  m2m hDC, [xsi].$Obj(GitView).Canvas.hDC, xax
  mov dGap, $32($OCall(xsi::GitView.Scale, 8))

  mov dState, 0
  mov eax, dRow
  .if eax == [xsi].$Obj(GitView).dSel
    mov dState, NVR_SELECTED or NVR_FOCUS
  .endif
  inc eax
  .if eax == [xsi].$Obj(GitView).dHotPart
    or dState, NVR_HOT
  .endif
  mov dGraph, $32($invoke(GvGraphWidth, xsi))
  mov eax, Rct.left
  add Rct.left, 0
  mov dPosX, eax
  mov eax, dGraph
  add Rct.left, eax                                     ;The graph stays visible beside the selection
  mov dColor, $32($OCall(xsi::GitView.PaintBox, addr Rct, dState))
  m2m dDim, dColor, eax
  .if !(dState & NVR_SELECTED)
    mov dDim, $32($OCall(xsi::GitView.GetColor, NTC_TEXT_DISABLED))
  .endif
  mov dClrFace, $32($OCall(xsi::GitView.GetColor, NTC_FACE))
  invoke GdiFlush

  .if dGraph != 0
    mov dStep, $32($OCall(xsi::GitView.Scale, 14))
    mov dLine, $32($OCall(xsi::GitView.Scale, 18))
    mov dBig, $32($OCall(xsi::GitView.Scale, 100))
    mov dSmall, $32($OCall(xsi::GitView.Scale, 60))
    mov eax, Rct.top
    add eax, Rct.bottom
    shr eax, 1
    mov dMidY, eax
    mov eax, [xbx].GVROW.dLane
    mul dStep
    add eax, dPosX
    add eax, dStep
    mov dMidX, eax
    xor edi, edi
    .while edi < GV_LANES
      mov ecx, edi
      mov eax, 1
      shl eax, cl
      mov dBit, eax
      mov eax, edi
      mul dStep
      add eax, dPosX
      add eax, dStep
      mov dLaneX, eax
      mov eax, edi
      and eax, 7
      lea xcx, GvLaneColors
      m2m dClrLane, DWORD ptr [xcx + 4*xax], edx
      mov eax, dBit
      .if eax & [xbx].GVROW.dLanesIn
        invoke GvLine, xsi, dLaneX, Rct.top, dMidX, dMidY, dLine, dClrLane
      .elseif edi == [xbx].GVROW.dLane
        .if eax & [xbx].GVROW.dLanesUp
          invoke GvLine, xsi, dLaneX, Rct.top, dLaneX, dMidY, dLine, dClrLane
        .endif
        mov eax, dBit
        .if eax & [xbx].GVROW.dLanesDown
          invoke GvLine, xsi, dLaneX, dMidY, dLaneX, Rct.bottom, dLine, dClrLane
        .endif
      .elseif (eax & [xbx].GVROW.dLanesUp) && (eax & [xbx].GVROW.dLanesDown)
        invoke GvLine, xsi, dLaneX, Rct.top, dLaneX, Rct.bottom, dLine, dClrLane
      .endif
      mov eax, dBit
      .if (eax & [xbx].GVROW.dLanesOut) && edi != [xbx].GVROW.dLane
        invoke GvLine, xsi, dMidX, dMidY, dLaneX, Rct.bottom, dLine, dClrLane
      .endif
      inc edi
    .endw
    ;The commit: filled = on the server, open = only here
    mov eax, [xbx].GVROW.dLane
    and eax, 7
    lea xcx, GvLaneColors
    m2m dClrLane, DWORD ptr [xcx + 4*xax], edx
    .if [xbx].GVROW.dLane < GV_LANES
      invoke GvDot, xsi, dMidX, dMidY, dBig, dClrLane
      .if [xbx].GVROW.dState & GVS_UNPUSHED
        invoke GvDot, xsi, dMidX, dMidY, dSmall, dClrFace
      .endif
    .endif
  .endif

  ;Columns at the right side
  mov eax, Rct.right
  sub eax, dGap
  mov dRight, eax
  mov eax, Rct.right
  sub eax, Rct.left
  mov dWidth, eax
  mov edi, $32($OCall(xsi::GitView.Scale, 440))
  .if SDWORD ptr dWidth > edi
    mov edi, $32($OCall(xsi::GitView.Scale, 66))
    mov eax, dRight
    sub eax, edi
    mov dPosX, eax
    invoke StrCCopyW, addr cRef, [xbx].GVROW.pText4, 7
    invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, addr cRef, dDim, DT_LEFT
    mov eax, dPosX
    sub eax, dGap
    mov dRight, eax
  .endif
  mov edi, $32($OCall(xsi::GitView.Scale, 220))
  .if SDWORD ptr dWidth > edi                           ;Else the date would cover the graph
    mov edi, $32($OCall(xsi::GitView.Scale, 112))
    mov eax, dRight
    sub eax, edi
    mov dPosX, eax
    invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, [xbx].GVROW.pText3, dDim, DT_LEFT
    mov eax, dPosX
    sub eax, dGap
    mov dRight, eax
  .endif
  mov edi, $32($OCall(xsi::GitView.Scale, 540))
  .if SDWORD ptr dWidth > edi
    mov edi, $32($OCall(xsi::GitView.Scale, 110))
    mov eax, dRight
    sub eax, edi
    mov dPosX, eax
    invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, [xbx].GVROW.pText2, dDim, DT_LEFT
    mov eax, dPosX
    sub eax, dGap
    mov dRight, eax
  .endif

  ;Branches and tags: "HEAD -> master, main/master, tag: v1"
  mov eax, Rct.left
  add eax, dGap
  mov dPosX, eax
  mov xdi, [xbx].GVROW.pText5
  .while xdi != NULL && CHRW ptr [xdi] != 0
    .while CHRW ptr [xdi] == " " || CHRW ptr [xdi] == ","
      add xdi, sizeof(CHRW)
    .endw
    .break .if CHRW ptr [xdi] == 0
    mov dClrRef, $32($OCall(xsi::GitView.GetColor, NTC_SELECTION))
    mov dClrRefText, $32($OCall(xsi::GitView.GetColor, NTC_TEXT_PRESSED))
    invoke StrCCompW, xdi, $OfsCStrW("HEAD -"), 6
    .if eax == 0
      add xdi, 8*sizeof(CHRW)
      mov dClrRef, $32($OCall(xsi::GitView.GetColor, NTC_ACCENT))
      mov dClrRefText, $32($OCall(xsi::GitView.GetColor, NTC_ACCENT_TEXT))
    .endif
    invoke StrCCompW, xdi, $OfsCStrW("tag: "), 5
    .if eax == 0
      add xdi, 5*sizeof(CHRW)
    .endif
    lea xcx, cRef
    xor edx, edx
    .while CHRW ptr [xdi] != 0 && CHRW ptr [xdi] != ","
      .if edx < 120
        mov ax, CHRW ptr [xdi]
        mov CHRW ptr [xcx + sizeof(CHRW)*xdx], ax
        inc edx
      .endif
      add xdi, sizeof(CHRW)
    .endw
    mov CHRW ptr [xcx + sizeof(CHRW)*xdx], 0
    OCall xsi::GitView.GetTextWidth, addr cRef
    add eax, dGap
    mov dRefW, eax
    m2m Tag.left, dPosX, ecx
    add eax, Tag.left
    mov Tag.right, eax
    .break .if SDWORD ptr eax > dRight
    mov eax, $32($OCall(xsi::GitView.Scale, 4))
    mov ecx, Rct.top
    add ecx, eax
    mov Tag.top, ecx
    mov ecx, Rct.bottom
    sub ecx, eax
    mov Tag.bottom, ecx
    invoke GdiFlush
    mov dRound, $32($OCall(xsi::GitView.Scale, 4))
    OCall xsi::GitView.FillBox, addr Tag, dRound, dClrRef
    invoke GvPut, hDC, Tag.left, Rct.top, Tag.right, Rct.bottom, addr cRef, dClrRefText, DT_CENTER
    mov eax, $32($OCall(xsi::GitView.Scale, 4))
    add eax, Tag.right
    mov dPosX, eax
  .endw
  invoke GvPut, hDC, dPosX, Rct.top, dRight, Rct.bottom, [xbx].GVROW.pText, dColor, DT_LEFT
  ret
GvPaintCommit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvGutter
; Purpose:    Get the width of the line numbers and of the sign.
; Arguments:  Arg1: -> GitView.
; Return:     eax = Pixel.

GvGutter proc pView:POINTER
  mov xcx, pView
  mov eax, [xcx].$Obj(GitView).dFixWidth
  imul eax, eax, 16                                     ;2*6 digits, 3 spaces, sign
  ret
GvGutter endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvPaintLine
; Purpose:    Paint a line of the diff.
; Arguments:  Arg1: -> GitView.
;             Arg2: Position in the view.
;             Arg3: -> GVROW.
;             Arg4: -> RECT.
; Return:     Nothing.

GvUserColor macro Index:req, Variable:req
  mov eax, GvUserColors[Index*sizeof(DWORD)]
  .ifBitSet eax, BIT24
    and eax, 0FFFFFFh
    mov Variable, eax
  .endif
endm

GvPaintLine proc uses xbx xdi xsi pView:POINTER, dRow:DWORD, pRow:PGVROW, pRect:PRECT
  local Rct:RECT, hDC:HDC, dDark:DWORD, dClrBack:DWORD, dClrText:DWORD, dClrNum:DWORD, dClrSign:DWORD
  local dGutter:DWORD, dPosX:DWORD, dX2:DWORD, cNum[16]:CHR, dLen:DWORD, dY:DWORD, dChar:DWORD, dBase:DWORD

  mov xsi, pView
  mov xbx, pRow
  invoke CopyRect, addr Rct, pRect
  m2m hDC, [xsi].$Obj(GitView).Canvas.hDC, xax
  m2m dChar, [xsi].$Obj(GitView).dFixWidth, eax
  mov dGutter, $32($invoke(GvGutter, xsi))
  m2m dBase, [xsi].$Obj(GitView).dClrBack, eax
  mov dClrBack, eax
  mov dDark, $32($invoke(GvIsDark, eax))
  m2m dClrText, $ObjTmpl(Application).AsmEditorResources.EditorTextRegular.ForeColor, eax
  .if dDark != FALSE
    mov dClrNum, 0858585h
  .else
    mov dClrNum, 0808080h
  .endif
  m2m dClrSign, dClrText, eax

  mov eax, [xbx].GVROW.dType
  .if eax == GVR_ADD
    .if dDark != FALSE
      mov dClrBack, 020440Fh                            ;#0F4420
      mov dClrSign, 07BD067h
    .else
      mov dClrBack, 0E2F6DDh
      mov dClrSign, 037801Ah
    .endif
    GvUserColor 0, dClrBack
    GvUserColor 1, dClrSign
  .elseif eax == GVR_DEL
    .if dDark != FALSE
      mov dClrBack, 0261A5Ah                            ;#5A1A26
      mov dClrSign, 07A7AF2h
    .else
      mov dClrBack, 0E5E2FFh
      mov dClrSign, 02E22CFh
    .endif
    GvUserColor 2, dClrBack
    GvUserColor 3, dClrSign
  .elseif eax == GVR_HUNK
    .if dDark != FALSE
      mov dClrBack, 0402D26h
      mov dClrText, 0E0C0A0h
    .else
      mov dClrBack, 0F8ECE0h
      mov dClrText, 0804020h
    .endif
    GvUserColor 4, dClrBack
    GvUserColor 5, dClrText
  .endif
  invoke GvFill, hDC, Rct.left, Rct.top, Rct.right, Rct.bottom, dClrBack
  invoke SelectObject, hDC, [xsi].$Obj(GitView).hFixFont

  .if [xbx].GVROW.dType == GVR_HUNK || [xbx].GVROW.dType == GVR_NOTE
    mov eax, Rct.left
    add eax, dChar
    mov dPosX, eax
    invoke GvPut, hDC, dPosX, Rct.top, Rct.right, Rct.bottom, [xbx].GVROW.pText, dClrText, DT_LEFT
  .else
    ;Text, then the numbers over the part that is scrolled out
    mov eax, Rct.left
    add eax, dGutter
    sub eax, [xsi].$Obj(GitView).sdLeft
    mov dPosX, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, [xsi].$Obj(GitView).dFixHeight
    sar eax, 1
    mov dY, eax
    mov dLen, $32($invoke(StrLengthW, [xbx].GVROW.pText))
    .if eax > 4096
      mov dLen, 4096
    .endif
    invoke SetTextColor, hDC, dClrText
    invoke TextOutW, hDC, dPosX, dY, [xbx].GVROW.pText, dLen
    mov eax, Rct.left
    add eax, dGutter
    mov dPosX, eax
    invoke GvFill, hDC, Rct.left, Rct.top, dPosX, Rct.bottom, dClrBack
    .if [xbx].GVROW.dNum1 != 0
      invoke wsprintf, addr cNum, $OfsCStr("%u"), [xbx].GVROW.dNum1
      mov eax, dChar
      imul eax, eax, 6
      add eax, Rct.left
      mov dX2, eax
      invoke GvPut, hDC, Rct.left, Rct.top, dX2, Rct.bottom, addr cNum, dClrNum, DT_RIGHT
    .endif
    .if [xbx].GVROW.dNum2 != 0
      invoke wsprintf, addr cNum, $OfsCStr("%u"), [xbx].GVROW.dNum2
      mov eax, dChar
      imul eax, eax, 7
      add eax, Rct.left
      mov dPosX, eax
      mov eax, dChar
      imul eax, eax, 13
      add eax, Rct.left
      mov dX2, eax
      invoke GvPut, hDC, dPosX, Rct.top, dX2, Rct.bottom, addr cNum, dClrNum, DT_RIGHT
    .endif
    xor edi, edi
    .if [xbx].GVROW.dType == GVR_ADD
      mov xdi, $OfsCStr("+")
    .elseif [xbx].GVROW.dType == GVR_DEL
      mov xdi, $OfsCStr("-")
    .endif
    .if xdi != NULL
      mov eax, dChar
      imul eax, eax, 14
      add eax, Rct.left
      mov dPosX, eax
      add eax, dChar
      add eax, dChar
      mov dX2, eax
      invoke GvPut, hDC, dPosX, Rct.top, dX2, Rct.bottom, xdi, dClrSign, DT_LEFT
    .endif
  .endif

  mov eax, dRow
  .if eax == [xsi].$Obj(GitView).dSel
    ;The selected line has a bar at the left side
    OCall xsi::GitView.GetColor, NTC_ACCENT
    mov dClrNum, eax
    mov eax, $32($OCall(xsi::GitView.Scale, 3))
    add eax, Rct.left
    mov dPosX, eax
    invoke GvFill, hDC, Rct.left, Rct.top, dPosX, Rct.bottom, dClrNum
  .endif
  ret
GvPaintLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvTipOff
; Purpose:    Remove the tooltip of a row.
; Arguments:  Arg1: -> GitView.
; Return:     Nothing.

GvTipOff proc uses xsi pView:POINTER
  mov xsi, pView
  .if [xsi].$Obj(GitView).dTipRow != -1
    mov [xsi].$Obj(GitView).dTipRow, -1
    OCall [xsi].$Obj(GitView).Tip::NeoTooltip.DelTip, [xsi].$Obj(GitView).hWnd, 1
  .endif
  ret
GvTipOff endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvTipText
; Purpose:    Build the tooltip of a row.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> GVROW.
; Return:     Nothing, the text is in cTip.

GvTipText proc uses xbx xdi xsi pView:POINTER, pRow:PGVROW
  local cText[128]:CHR

  mov xsi, pView
  mov xbx, pRow
  lea xdi, [xsi].$Obj(GitView).cTip
  mov CHR ptr [xdi], 0

  .if [xbx].GVROW.dType == GVR_GROUP
    .if [xbx].GVROW.dGroup == GVG_CONFLICT
      invoke StrCCopy, xdi, $OfsCStr("Both sides changed these files. Open them and solve the conflicts first."), GV_TIP_CHARS - 1
    .elseif [xbx].GVROW.dGroup == GVG_NEW
      invoke StrCCopy, xdi, $OfsCStr("Files that Git does not know yet. The check box ticks all shown ones, but not the files in blocked folders."), GV_TIP_CHARS - 1
    .else
      invoke StrCCopy, xdi, $OfsCStr("The check box ticks all shown files of this group for the commit, but not the files in blocked folders."), GV_TIP_CHARS - 1
    .endif
  .elseif [xbx].GVROW.dType == GVR_FILE
    invoke StrCCopy, xdi, [xbx].GVROW.pText, GV_TIP_CHARS - 200
    mov eax, [xbx].GVROW.dMark
    .if eax == "?" || eax == "A"
      invoke StrCat, xdi, $OfsCStr(13, 10, "New file")
    .elseif eax == "D"
      .if [xbx].GVROW.dState & GVS_UNTRACKED
        invoke StrCat, xdi, $OfsCStr(13, 10, "Git does not track this file any more")
      .else
        invoke StrCat, xdi, $OfsCStr(13, 10, "Deleted file")
      .endif
    .elseif eax == "U"
      invoke StrCat, xdi, $OfsCStr(13, 10, "Conflict: both sides changed it")
    .else
      invoke StrCat, xdi, $OfsCStr(13, 10, "Changed file")
    .endif
    .if [xbx].GVROW.dState & GVS_COUNTED
      invoke wsprintf, addr cText, $OfsCStr(", %u lines added, %u removed"), [xbx].GVROW.dNum1, [xbx].GVROW.dNum2
      invoke StrCat, xdi, addr cText
    .elseif [xbx].GVROW.dState & GVS_BINARY
      invoke StrCat, xdi, $OfsCStr(", not a text file")
    .endif
    .if [xsi].$Obj(GitView).dContent == GVK_CHANGES
      invoke StrCat, xdi, $OfsCStr(13, 10, "Click: show the changes. Double-click: open in the editor.")
    .else
      invoke StrCat, xdi, $OfsCStr(13, 10, "Click: show what this commit changed.")
    .endif
  .elseif [xbx].GVROW.dType == GVR_COMMIT
    invoke StrCCopy, xdi, [xbx].GVROW.pText, 600
    invoke StrCat, xdi, $OfsCStr(13, 10)
    invoke StrCCat, xdi, [xbx].GVROW.pText2, 700
    invoke StrCat, xdi, $OfsCStr(", ")
    invoke StrCat, xdi, [xbx].GVROW.pText3
    .if [xbx].GVROW.pText5 != NULL
      mov xax, [xbx].GVROW.pText5
      .if CHRW ptr [xax] != 0
        invoke StrCat, xdi, $OfsCStr(13, 10)
        invoke StrCCat, xdi, [xbx].GVROW.pText5, 1000
      .endif
    .endif
    .if [xbx].GVROW.dState & GVS_UNPUSHED
      invoke StrCat, xdi, $OfsCStr(13, 10, "Only on this PC, not pushed yet (open circle)")
    .endif
  .endif
  ret
GvTipText endp

; ==================================================================================================
;    GitView implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     GitView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method GitView.Done, uses xsi
  SetObject xsi
  invoke GvClear, xsi
  .if [xsi].hFixFont != 0
    invoke DeleteObject, [xsi].hFixFont
    m2z [xsi].hFixFont
  .endif
  OCall [xsi].Tip::NeoTooltip.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.GetExtent
; Purpose:    Get the width of the content. Only the diff scrolls horizontally.
; Arguments:  None.
; Return:     eax = Pixel.

Method GitView.GetExtent, uses xsi
  SetObject xsi
  xor eax, eax
  .if [xsi].dContent == GVK_DIFF
    mov eax, [xsi].dMaxChars
    .if eax > 4096
      mov eax, 4096
    .endif
    add eax, 17
    mul [xsi].dFixWidth
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.GetRowCount
; Purpose:    Get the number of rows.
; Arguments:  None.
; Return:     eax = Rows.

Method GitView.GetRowCount
  SetObject xcx
  mov eax, [xcx].dCount
  .if [xcx].pIndex != NULL
    mov eax, [xcx].dShown
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.GetRowHeight
; Purpose:    Get the height of a row.
; Arguments:  None.
; Return:     eax = Pixel.

Method GitView.GetRowHeight, uses xsi
  SetObject xsi
  .if [xsi].dContent == GVK_DIFF
    invoke GvFont, xsi
    mov eax, [xsi].dFixHeight
    add eax, 2
  .else
    ACall xsi.GetRowHeight
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method GitView.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dRows:DWORD, hMem:HANDLE, dBytes:DWORD

  SetObject xsi
  mov dRows, $32($OCall(xsi.GetRowCount))
  mov ebx, [xsi].dSel
  mov eax, DWORD ptr wParam
  .if eax == VK_RETURN
    OCall xsi.SendNotify, NULL, NM_RETURN
  .elseif eax == VK_SPACE
    invoke GvToggle, xsi, ebx
  .elseif eax == "C"
    OCall xsi.GetModifiers
    .if eax & NVK_CONTROL
      invoke GvSelRow, xsi
      .if xax != NULL && [xax].GVROW.pText != NULL
        mov xdi, [xax].GVROW.pText
        mov dBytes, $32($invoke(StrSizeW, xdi))
        invoke OpenClipboard, [xsi].hWnd
        .if eax != FALSE
          invoke EmptyClipboard
          mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, dBytes)
          .if xax != 0
            invoke GlobalLock, hMem
            mov xcx, xax
            invoke MemClone, xcx, xdi, dBytes
            invoke GlobalUnlock, hMem
            invoke SetClipboardData, CF_UNICODETEXT, hMem
          .endif
          invoke CloseClipboard
        .endif
      .endif
    .endif
  .elseif dRows != 0
    mov edi, ebx
    .if eax == VK_UP
      .if ebx != 0 && ebx != -1
        dec ebx
      .else
        xor ebx, ebx
      .endif
    .elseif eax == VK_DOWN
      inc ebx
    .elseif eax == VK_HOME
      xor ebx, ebx
    .elseif eax == VK_END
      mov ebx, dRows
    .elseif eax == VK_PRIOR
      OCall xsi.GetPageRows
      .if ebx == -1 || ebx < eax
        xor ebx, ebx
      .else
        sub ebx, eax
      .endif
    .elseif eax == VK_NEXT
      OCall xsi.GetPageRows
      .if ebx == -1
        xor ebx, ebx
      .endif
      add ebx, eax
    .endif
    .if ebx != edi
      .if ebx >= dRows
        mov ebx, dRows
        dec ebx
      .endif
      .if ebx != edi
        invoke GvSelect, xsi, ebx
        OCall xsi.SendNotify, NULL, GVN_SELECT
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message. The tooltip belongs to the row below the mouse.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method GitView.OnMouseMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam
  .if [xsi].dContent != GVK_DIFF && [xsi].dPressedPart == NEO_PART_NONE
    mov ebx, [xsi].dHotPart
    dec ebx                                             ;-1 = no row
    .if ebx != [xsi].dTipRow
      invoke GvTipOff, xsi
      .if ebx != -1
        mov xdi, $invoke(GvRow, xsi, ebx)
        .if xdi != NULL
          mov [xsi].dTipRow, ebx
          invoke GvTipText, xsi, xdi
          OCall xsi.GetRowRect, ebx, addr Rct
          OCall [xsi].Tip::NeoTooltip.AddRectTip, [xsi].hWnd, addr Rct, 1, addr [xsi].cTip
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.PaintRows
; Purpose:    Paint the visible rows.
; Arguments:  None.
; Return:     Nothing.

Method GitView.PaintRows, uses xbx xdi xsi
  local Rct:RECT, dRows:DWORD, dColor:DWORD

  SetObject xsi
  mov dRows, $32($OCall(xsi.GetRowCount))
  .if eax == 0
    .if [xsi].pEmptyText != NULL
      mov dColor, $32($OCall(xsi.GetColor, NTC_TEXT_DISABLED))
      CloneRect Rct, [xsi].View, xax
      mov ebx, $32($OCall(xsi.Scale, -10))
      GrowRect Rct, ebx
      invoke SetTextColor, [xsi].Canvas.hDC, dColor
      invoke DrawText, [xsi].Canvas.hDC, [xsi].pEmptyText, -1, addr Rct, DT_LEFT or DT_WORDBREAK or DT_NOPREFIX
    .endif
    ExitMethod
  .endif
  mov ebx, [xsi].dTopRow
  .while ebx < dRows
    OCall xsi.GetRowRect, ebx, addr Rct
    .break .if eax == FALSE
    mov eax, Rct.top                                    ;The last row can be cut off
    add eax, [xsi].dRowHeight
    mov Rct.bottom, eax
    mov xdi, $invoke(GvRow, xsi, ebx)
    .break .if xdi == NULL
    mov eax, [xsi].dContent
    .if eax == GVK_DIFF
      invoke GvPaintLine, xsi, ebx, xdi, addr Rct
    .elseif eax == GVK_LOG
      invoke GvPaintCommit, xsi, ebx, xdi, addr Rct
    .else
      invoke GvPaintFile, xsi, ebx, xdi, addr Rct
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.PartAt
; Purpose:    Find the row at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Row + 1 or NEO_PART_NONE.

Method GitView.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  xor ebx, ebx
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr eax >= [xsi].View.left && SDWORD ptr eax < [xsi].View.right && \
      SDWORD ptr ecx >= [xsi].View.top && SDWORD ptr ecx < [xsi].View.bottom && [xsi].dRowHeight != 0
    mov eax, ecx
    sub eax, [xsi].View.top
    xor edx, edx
    div [xsi].dRowHeight
    add eax, [xsi].dTopRow
    mov ebx, eax
    OCall xsi.GetRowCount
    .if ebx < eax
      inc ebx
    .else
      xor ebx, ebx
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.PartDrag
; Purpose:    The pressed mouse or finger moves.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method GitView.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsTouchInput
  .if eax != FALSE
    OCall xsi.PanMove, sdX, sdY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.PartPress
; Purpose:    A row is pressed.
; Arguments:  Arg1: Row + 1.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method GitView.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  invoke GvTipOff, xsi
  OCall xsi.PanStart, sdX, sdY
  OCall xsi.IsTouchInput
  .if eax == FALSE
    mov eax, dPart
    dec eax
    mov [xsi].dSel, eax                                 ;No scrolling: the click must end on this row
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.PartRelease
; Purpose:    The mouse button or the finger is released.
; Arguments:  Arg1: Row + 1.
;             Arg2: TRUE = still on this row.
; Return:     Nothing.

Method GitView.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  local dZone:DWORD

  SetObject xsi
  .if [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
  .elseif dInside != FALSE
    mov ebx, dPart
    dec ebx
    .if ebx != [xsi].dSel
      mov [xsi].dSel, ebx
      OCall xsi.Invalidate
    .endif
    mov dZone, $32($invoke(GvCheckZone, xsi))
    mov eax, [xsi].sdDragX
    sub eax, [xsi].View.left
    .if SDWORD ptr eax < dZone
      invoke GvToggle, xsi, ebx
    .else
      OCall xsi.IsDoubleClick, dPart
      .if eax != FALSE
        OCall xsi.SendNotify, NULL, NM_DBLCLK           ;Last call, it can destroy the object
      .else
        OCall xsi.SendNotify, NULL, NM_CLICK
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.DrawCheckMark
; Purpose:    Paint the symbol of a check box. The dash of NeoControl has no height in a box of GV_BOX.
; Arguments:  Arg1: -> RECT of the box.
;             Arg2: BST_xxx.
;             Arg3: COLORREF.
; Return:     Nothing.

Method GitView.DrawCheckMark, uses xsi, pRect:PRECT, dMark:DWORD, dMarkColor:COLORREF
  SetObject xsi
  .if dMark == BST_INDETERMINATE
    invoke GvPaintDash, xsi, pRect, dMarkColor
  .else
    ACall xsi.DrawCheckMark, pRect, dMark, dMarkColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method GitView.Startup
  DCall NULL::NeoControl.RegisterClass, offset szGitViewClass, $MethodAddr(GitView.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitView.WndProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result.

Method GitView.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitCheck.DrawCheckMark
; Purpose:    Paint the symbol of a check box. The dash of NeoControl has no height in a box of GV_BOX.
; Arguments:  Arg1: -> RECT of the box.
;             Arg2: BST_xxx.
;             Arg3: COLORREF.
; Return:     Nothing.

Method GitCheck.DrawCheckMark, uses xsi, pRect:PRECT, dMark:DWORD, dMarkColor:COLORREF
  SetObject xsi
  .if dMark == BST_INDETERMINATE
    invoke GvPaintDash, xsi, pRect, dMarkColor
  .else
    ACall xsi.DrawCheckMark, pRect, dMark, dMarkColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitCheck.Paint
; Purpose:    Paint the box like NeoScrollView.PaintCheck, with the colors of the mouse and a focus mark
;             around it.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method GitCheck.Paint, uses xbx xsi, pRect:PRECT
  local Box:RECT, Focus:RECT

  SetObject xsi
  mov xcx, pRect
  mov ebx, [xcx].RECT.left
  OCall xsi.Scale, NEO_FOCUS_SPACE
  add ebx, eax
  invoke GvBoxRect, xsi, ebx, pRect, addr Box
  CloneRect Focus, Box, xax
  mov ebx, $32($OCall(xsi.Scale, NEO_FOCUS_SPACE))
  GrowRect Focus, ebx
  OCall xsi.PaintFocus, addr Focus
  mov ebx, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
  OCall xsi.PaintMarkFace, addr Box, ebx, [xsi].dCheck
  OCall xsi.DrawCheckMark, addr Box, [xsi].dCheck, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitCheck.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method GitCheck.Startup
  DCall NULL::NeoControl.RegisterClass, offset szGitCheckClass, $MethodAddr(GitCheck.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitCheck.WndProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result.

Method GitCheck.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  GvCheckCreate
; Purpose:    Create the check box above the list. Its owner destroys the object.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: Control ID.
;             Arg3: BS_xxx.
; Return:     xax -> GitCheck.

GvCheckCreate proc uses xsi hParent:HWND, dCtlID:DWORD, dStyle:DWORD
  local Def:DEF_NEOCONTROL

  New GitCheck
  mov xsi, xax
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov eax, dCtlID
  mov Def.xCtlID, xax
  mov eax, dStyle
  or eax, WS_TABSTOP or WS_CLIPSIBLINGS
  mov Def.dStyle, eax
  OCall xsi::GitCheck.Init, NULL, hParent, addr Def
  mov xax, xsi
  ret
GvCheckCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GvCreate
; Purpose:    Create a list.
; Arguments:  Arg1: -> Owner.
;             Arg2: Parent window HANDLE.
;             Arg3: Control ID.
;             Arg4: GVK_xxx.
; Return:     xax -> GitView.

GvCreate proc uses xsi pOwner:POINTER, hParent:HWND, dCtlID:DWORD, dContent:DWORD
  local Def:DEF_NEOCONTROL

  New GitView
  mov xsi, xax
  m2m [xsi].$Obj(GitView).dContent, dContent, eax
  .if eax == GVK_DIFF
    m2m [xsi].$Obj(GitView).dClrBack, $ObjTmpl(Application).AsmEditorResources.EditorBG.Color, eax
  .endif
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov eax, dCtlID
  mov Def.xCtlID, xax
  mov Def.dStyle, WS_TABSTOP or WS_CLIPSIBLINGS
  OCall xsi::GitView.Init, pOwner, hParent, addr Def
  OCall [xsi].$Obj(GitView).Tip::NeoTooltip.Init, xsi, [xsi].$Obj(GitView).hWnd, 0
  invoke SendMessage, [xsi].$Obj(GitView).Tip.hWnd, TTM_SETMAXTIPWIDTH, 0, 600
  mov xax, xsi
  ret
GvCreate endp
