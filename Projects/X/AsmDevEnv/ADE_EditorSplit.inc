; ==================================================================================================
; Title:      ADE_EditorSplit.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Split of an Editor into up to 4 EditorDisplays (panes) to show different sections of
;             the same text at once.
; Notes:      - Dragging the square at the lower right corner of an EditorDisplay sets a vertical
;               and/or a horizontal splitter at the mouse position.
;             - The bars between the panes are NeoSplitter objects (SplitV, SplitH). The panes follow
;               a dragged bar at once (NSPN_MOVED, see OnNotify).
;             - A splitter that is dragged outside of the Editor (corner square) or up to the edge
;               of the Editor (bar, it can not leave the client area) is removed on release
;               together with the panes on that side. The panes on the other side keep their content.
;             - Each pane has its own View (caret, scroll position, additional cursors). Text,
;               selection, undo history and bookmarks are shared (Editor).
;
;             Pane layout (EditorDisplay.dPane):
;
;               -------------------------
;              |   SPP_TL   |   SPP_TR   |
;              |------------+------------|  <- horizontal splitter (sdSplitY)
;              |   SPP_BL   |   SPP_BR   |
;               -------------------------
;                           ^ vertical splitter (sdSplitX)
; ==================================================================================================


;SPD_xxx, SPP_xxx and SPLIT_DRAG_MIN are defined in ADE_Main.inc (also used by EditorDisplay).

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitGetMetrics
; Purpose:    Get the splitter bar thickness and the minimal pane size.
; Arguments:  Arg1: -> Editor.
;             Arg2: -> DWORD receiving the bar thickness.
;             Arg3: -> DWORD receiving the minimal pane width.
;             Arg4: -> DWORD receiving the minimal pane height.
; Return:     Nothing.

SplitGetMetrics proc pEditor:POINTER, pBar:POINTER, pMinW:POINTER, pMinH:POINTER
  mov xax, pEditor
  mov xax, [xax].$Obj(Editor).pResources
  ;Minimal pane: 4 scrollbar sizes
  mov edx, [xax].$Obj(EditorResources).ScrollBarMetric.x
  shl edx, 2
  mov xcx, pMinW
  mov [xcx], edx
  mov edx, [xax].$Obj(EditorResources).ScrollBarMetric.y
  shl edx, 2
  mov xcx, pMinH
  mov [xcx], edx
  mov xcx, pEditor
  OCall [xcx].$Obj(Editor).SplitV::EditorSplitter.GetThickness
  mov xcx, pBar
  mov [xcx], eax
  ret
SplitGetMetrics endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitFindPane
; Purpose:    Find the EditorDisplay showing a pane.
; Arguments:  Arg1: -> Editor.
;             Arg2: Pane code (SPP_xxx combination).
; Return:     xax -> EditorDisplay or NULL.
;             ecx = Index in Editor.Displays.

SplitFindPane proc uses xbx xdi pEditor:POINTER, dPane:DWORD
  mov xdi, pEditor
  xor ebx, ebx
  .while ebx < [xdi].$Obj(Editor).Displays.dCount
    OCall [xdi].$Obj(Editor).Displays::Collection.ItemAt, ebx
    .if xax != NULL
      mov ecx, dPane
      .if [xax].$Obj(EditorDisplay).dPane == ecx
        mov ecx, ebx
        ret
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
  xor ecx, ecx
  ret
SplitFindPane endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitCopyView
; Purpose:    Copy the position of a View (scroll position and caret) to another View.
; Arguments:  Arg1: -> Destination EditorDisplay.
;             Arg2: -> Source EditorDisplay.
; Return:     Nothing.

SplitCopyView proc pDst:POINTER, pSrc:POINTER
  mov xcx, pSrc
  mov xdx, pDst
  mov eax, [xcx].$Obj(EditorDisplay).View.FirstVisChar.dLineIndex
  mov [xdx].$Obj(EditorDisplay).View.FirstVisChar.dLineIndex, eax
  mov eax, [xcx].$Obj(EditorDisplay).View.FirstVisChar.dCharIndex
  mov [xdx].$Obj(EditorDisplay).View.FirstVisChar.dCharIndex, eax
  mov eax, [xcx].$Obj(EditorDisplay).View.dFirstVisLineCount
  mov [xdx].$Obj(EditorDisplay).View.dFirstVisLineCount, eax
  mov eax, [xcx].$Obj(EditorDisplay).View.CaretLocation.dLineIndex
  mov [xdx].$Obj(EditorDisplay).View.CaretLocation.dLineIndex, eax
  mov eax, [xcx].$Obj(EditorDisplay).View.CaretLocation.dCharIndex
  mov [xdx].$Obj(EditorDisplay).View.CaretLocation.dCharIndex, eax
  mov [xdx].$Obj(EditorDisplay).View.dLockedCharIndex, -1
  .if dAdeWordWrap != FALSE
    lea xax, [xcx].$Obj(EditorDisplay).View
    lea xcx, [xdx].$Obj(EditorDisplay).View
    invoke EvWrapTopCopy, xcx, xax
  .endif
  ret
SplitCopyView endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitCopyColumn / SplitCopyRow
; Purpose:    Before a splitter is removed on the left (top) side, the panes of the right (bottom)
;             side give their position to the panes that stay.
; Arguments:  Arg1: -> Editor.
;             Arg2: Pane code of the destination.
;             Arg3: Pane code of the source.
; Return:     Nothing.

SplitCopyPane proc uses xbx pEditor:POINTER, dDstPane:DWORD, dSrcPane:DWORD
  local pDst:POINTER

  invoke SplitFindPane, pEditor, dDstPane
  .if xax != NULL
    mov pDst, xax
    invoke SplitFindPane, pEditor, dSrcPane
    .if xax != NULL
      mov xbx, xax
      invoke SplitCopyView, pDst, xbx
      ;The focus moves with the content
      mov xcx, pEditor
      lea xdx, [xbx].$Obj(EditorDisplay).View
      .if [xcx].$Obj(Editor).pFocusedView == xdx
        mov xax, pDst
        lea xdx, [xax].$Obj(EditorDisplay).View
        mov [xcx].$Obj(Editor).pFocusedView, xdx
      .endif
    .endif
  .endif
  ret
SplitCopyPane endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitInit
; Purpose:    Create the two bars (hidden until a split is made).
;             Limits 1: a bar can be dragged up to the edges, which removes it. 0 = no splitter.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SplitInit, uses xsi
  local DefSplitter:DEF_NEOSPLITTER

  SetObject xsi
  invoke MemZero, addr DefSplitter, sizeof(DEF_NEOSPLITTER)
  mov DefSplitter.dStyle, NSPS_NOCOLLAPSE or WS_CLIPSIBLINGS
  OCall [xsi].SplitV::NeoSplitter.Init, xsi, [xsi].hWnd, addr DefSplitter
  mov [xsi].SplitV.sdMin1, 1
  mov [xsi].SplitV.sdMin2, 1
  invoke ShowWindow, [xsi].SplitV.hWnd, SW_HIDE
  mov DefSplitter.dStyle, NSPS_HORZ or NSPS_NOCOLLAPSE or WS_CLIPSIBLINGS
  OCall [xsi].SplitH::NeoSplitter.Init, xsi, [xsi].hWnd, addr DefSplitter
  mov [xsi].SplitH.sdMin1, 1
  mov [xsi].SplitH.sdMin2, 1
  invoke ShowWindow, [xsi].SplitH.hWnd, SW_HIDE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitRemoveAll
; Purpose:    Remove all splitters (double click on the splitter square). The remaining pane shows
;             the content of the pane whose square was double clicked.
; Arguments:  Arg1: -> EditorDisplay whose content is kept.
; Return:     Nothing.

Method Editor.SplitRemoveAll, uses xbx xsi, pKeep:POINTER
  SetObject xsi
  .if [xsi].sdSplitX == 0 && [xsi].sdSplitY == 0
    ExitMethod                                          ;Not split
  .endif
  invoke SplitFindPane, xsi, 0                          ;The pane that remains
  .if xax != NULL && xax != pKeep && pKeep != NULL
    mov xbx, xax
    invoke SplitCopyView, xbx, pKeep
    ;The focus moves with the content
    mov xcx, pKeep
    lea xdx, [xcx].$Obj(EditorDisplay).View
    .if [xsi].pFocusedView == xdx
      lea xdx, [xbx].$Obj(EditorDisplay).View
      mov [xsi].pFocusedView, xdx
    .endif
  .endif
  mov [xsi].sdSplitX, 0
  mov [xsi].sdSplitY, 0
  OCall xsi.SplitLayout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitLayout
; Purpose:    Create, remove and position the EditorDisplays according to sdSplitX and sdSplitY.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SplitLayout, uses xbx xdi xsi
  local ClientRect:RECT, PaneRect:RECT, dBar:DWORD, dMinW:DWORD, dMinH:DWORD
  local dIndex:DWORD, dPane:DWORD, pSource:POINTER, dFocusLost:DWORD, dMax:DWORD
  local hFocus:HWND

  SetObject xsi
  .if [xsi].Displays.dCount == 0
    ExitMethod                                          ;Not created yet
  .endif
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  ;ClientRect and sdSplitY are relative to the area below the caption (ADE_EditorCaption.inc)
  OCall xsi.CapPlace, ClientRect.right
  sub ClientRect.bottom, eax
  .if SIGN?
    m2z ClientRect.bottom
  .endif
  invoke SplitGetMetrics, xsi, addr dBar, addr dMinW, addr dMinH

  ;Keep the splitters inside the client area. A bar that is being dragged can go up to the edge
  .if [xsi].sdSplitX != 0 && [xsi].SplitV.dPressedPart == NEO_PART_NONE
    mov eax, ClientRect.right
    sub eax, dBar
    sub eax, dMinW
    mov dMax, eax
    .if SDWORD ptr eax < dMinW
      mov eax, ClientRect.right                         ;Too narrow => middle
      shr eax, 1
      mov [xsi].sdSplitX, eax
    .else
      mov eax, [xsi].sdSplitX
      .if SDWORD ptr eax > dMax
        m2m [xsi].sdSplitX, dMax, eax
      .endif
      mov eax, [xsi].sdSplitX
      .if SDWORD ptr eax < dMinW
        m2m [xsi].sdSplitX, dMinW, eax
      .endif
    .endif
  .endif
  .if [xsi].sdSplitY != 0 && [xsi].SplitH.dPressedPart == NEO_PART_NONE
    mov eax, ClientRect.bottom
    sub eax, dBar
    sub eax, dMinH
    mov dMax, eax
    .if SDWORD ptr eax < dMinH
      mov eax, ClientRect.bottom
      shr eax, 1
      mov [xsi].sdSplitY, eax
    .else
      mov eax, [xsi].sdSplitY
      .if SDWORD ptr eax > dMax
        m2m [xsi].sdSplitY, dMax, eax
      .endif
      mov eax, [xsi].sdSplitY
      .if SDWORD ptr eax < dMinH
        m2m [xsi].sdSplitY, dMinH, eax
      .endif
    .endif
  .endif

  ;--- Remove the panes that are no longer needed ------------------------------------------------
  mov dFocusLost, FALSE
  mov eax, [xsi].Displays.dCount
  mov dIndex, eax
  .while dIndex != 0
    dec dIndex
    OCall [xsi].Displays::Collection.ItemAt, dIndex
    .continue .if xax == NULL
    mov xbx, xax
    mov eax, [xbx].$Obj(EditorDisplay).dPane
    xor ecx, ecx                                        ;ecx = FALSE: keep it
    .ifBitSet eax, SPP_RIGHT
      .if [xsi].sdSplitX == 0
        inc ecx
      .endif
    .endif
    .ifBitSet eax, SPP_BOTTOM
      .if [xsi].sdSplitY == 0
        inc ecx
      .endif
    .endif
    .if ecx != 0
      lea xax, [xbx].$Obj(EditorDisplay).View
      .if [xsi].pFocusedView == xax
        mov [xsi].pFocusedView, NULL
      .endif
      ;Does the keyboard focus lie in this pane?
      mov hFocus, $invoke(GetFocus)
      .if xax != NULL
        .if xax == [xbx].$Obj(EditorDisplay).hWnd
          mov dFocusLost, TRUE
        .else
          invoke IsChild, [xbx].$Obj(EditorDisplay).hWnd, hFocus
          .if eax != FALSE
            mov dFocusLost, TRUE
          .endif
        .endif
      .endif
      invoke DestroyWindow, [xbx].$Obj(EditorDisplay).hWnd
      OCall [xsi].Displays::Collection.DisposeAt, dIndex
    .endif
  .endw

  ;--- Create the missing panes ------------------------------------------------------------------
  mov dPane, 0
  .while dPane < 4
    mov eax, dPane
    xor ecx, ecx
    .ifBitSet eax, SPP_RIGHT
      .if [xsi].sdSplitX == 0
        inc ecx
      .endif
    .endif
    .ifBitSet eax, SPP_BOTTOM
      .if [xsi].sdSplitY == 0
        inc ecx
      .endif
    .endif
    .if ecx == 0
      invoke SplitFindPane, xsi, dPane
      .if xax == NULL
        ;Source of the position: the neighbor in the same row, otherwise in the same column
        mov eax, dPane
        xor eax, SPP_RIGHT
        mov dIndex, eax
        invoke SplitFindPane, xsi, dIndex
        .if xax == NULL
          mov eax, dPane
          xor eax, SPP_BOTTOM
          mov dIndex, eax
          invoke SplitFindPane, xsi, dIndex
          .if xax == NULL
            OCall [xsi].Displays::Collection.ItemAt, 0
          .endif
        .endif
        mov pSource, xax

        New EditorDisplay
        .if xax != NULL
          mov xbx, xax
          m2m [xbx].$Obj(EditorDisplay).dPane, dPane, eax
          OCall [xsi].Displays::Collection.Insert, xbx
          mov PaneRect.left, 0
          mov PaneRect.top, 0
          mov PaneRect.right, 1
          mov PaneRect.bottom, 1
          OCall xbx::EditorDisplay.Init, xsi, addr PaneRect, [xsi].pResources
          .if pSource != NULL
            invoke SplitCopyView, xbx, pSource
          .endif
        .endif
      .endif
    .endif
    inc dPane
  .endw

  ;--- Position all panes ------------------------------------------------------------------------
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Displays.dCount
    OCall [xsi].Displays::Collection.ItemAt, dIndex
    .if xax != NULL
      mov xbx, xax
      mov edx, [xbx].$Obj(EditorDisplay).dPane
      ;Horizontal
      .if [xsi].sdSplitX == 0
        mov PaneRect.left, 0
        m2m PaneRect.right, ClientRect.right, eax
      .elseIfBitSet edx, SPP_RIGHT
        mov eax, [xsi].sdSplitX
        add eax, dBar
        mov PaneRect.left, eax
        m2m PaneRect.right, ClientRect.right, eax
      .else
        mov PaneRect.left, 0
        m2m PaneRect.right, [xsi].sdSplitX, eax
      .endif
      ;Vertical
      mov edx, [xbx].$Obj(EditorDisplay).dPane
      .if [xsi].sdSplitY == 0
        mov PaneRect.top, 0
        m2m PaneRect.bottom, ClientRect.bottom, eax
      .elseIfBitSet edx, SPP_BOTTOM
        mov eax, [xsi].sdSplitY
        add eax, dBar
        mov PaneRect.top, eax
        m2m PaneRect.bottom, ClientRect.bottom, eax
      .else
        mov PaneRect.top, 0
        m2m PaneRect.bottom, [xsi].sdSplitY, eax
      .endif
      mov eax, PaneRect.right
      sub eax, PaneRect.left
      mov ecx, PaneRect.bottom
      sub ecx, PaneRect.top
      mov PaneRect.right, eax                           ;Width
      mov PaneRect.bottom, ecx                          ;Height
      mov eax, [xsi].dCapTop
      add PaneRect.top, eax
      invoke MoveWindow, [xbx].$Obj(EditorDisplay).hWnd, PaneRect.left, PaneRect.top, \
                         PaneRect.right, PaneRect.bottom, TRUE
      ;A new pane does not know the width of its selection bar before the first layout of the View
      mov eax, [xbx].$Obj(EditorDisplay).View.dSelBarWidth
      .if eax != [xbx].$Obj(EditorDisplay).StatusPanelRect.right
        OCall xbx::EditorDisplay.SetGuiLayout
        invoke RedrawWindow, [xbx].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
      .endif
    .endif
    inc dIndex
  .endw

  ;--- Splitter bars -----------------------------------------------------------------------------
  ;They move inside of the client area
  CloneRect [xsi].SplitV.Area, ClientRect, xax
  CloneRect [xsi].SplitH.Area, ClientRect, xax
  mov eax, [xsi].dCapTop
  add [xsi].SplitV.Area.top, eax
  add [xsi].SplitV.Area.bottom, eax
  add [xsi].SplitH.Area.top, eax
  add [xsi].SplitH.Area.bottom, eax
  mov [xsi].SplitV.dAreaSet, TRUE
  mov [xsi].SplitH.dAreaSet, TRUE
  m2m [xsi].SplitV.sdPos, [xsi].sdSplitX, eax
  m2m [xsi].SplitH.sdPos, [xsi].sdSplitY, eax
  .if [xsi].sdSplitX != 0
    invoke MoveWindow, [xsi].SplitV.hWnd, [xsi].sdSplitX, [xsi].dCapTop, dBar, ClientRect.bottom, TRUE
    invoke ShowWindow, [xsi].SplitV.hWnd, SW_SHOWNA
  .else
    invoke ShowWindow, [xsi].SplitV.hWnd, SW_HIDE
  .endif
  .if [xsi].sdSplitY != 0
    mov eax, [xsi].sdSplitY
    add eax, [xsi].dCapTop
    invoke MoveWindow, [xsi].SplitH.hWnd, 0, eax, ClientRect.right, dBar, TRUE
    invoke ShowWindow, [xsi].SplitH.hWnd, SW_SHOWNA
  .else
    invoke ShowWindow, [xsi].SplitH.hWnd, SW_HIDE
  .endif

  ;--- Focus -------------------------------------------------------------------------------------
  .if [xsi].pFocusedView == NULL
    OCall [xsi].Displays::Collection.ItemAt, 0
    .if xax != NULL
      lea xbx, [xax].$Obj(EditorDisplay).View
      mov [xsi].pFocusedView, xbx
    .endif
  .endif
  .if dFocusLost != FALSE
    mov xbx, [xsi].pFocusedView
    .if xbx != NULL
      invoke SetFocus, [xbx].$Obj(EditorView).hWnd       ;The pane with the focus was removed
    .endif
  .endif

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitDrop
; Purpose:    A splitter bar was released. If it was moved closer to an edge than the minimal pane
;             size, it is removed with the panes there.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SplitDrop, uses xsi
  local ClientRect:RECT, dBar:DWORD, dMinW:DWORD, dMinH:DWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  mov eax, [xsi].dCapTop
  sub ClientRect.bottom, eax
  invoke SplitGetMetrics, xsi, addr dBar, addr dMinW, addr dMinH
  .if [xsi].SplitV.dMoved != FALSE && [xsi].sdSplitX != 0
    mov eax, [xsi].sdSplitX
    mov ecx, ClientRect.right
    sub ecx, dBar
    sub ecx, dMinW
    .if SDWORD ptr eax < dMinW
      invoke SplitCopyPane, xsi, 0, SPP_RIGHT
      invoke SplitCopyPane, xsi, SPP_BOTTOM, SPP_RIGHT or SPP_BOTTOM
      mov [xsi].sdSplitX, 0
    .elseif SDWORD ptr eax > SDWORD ptr ecx
      mov [xsi].sdSplitX, 0
    .endif
  .endif
  .if [xsi].SplitH.dMoved != FALSE && [xsi].sdSplitY != 0
    mov eax, [xsi].sdSplitY
    mov ecx, ClientRect.bottom
    sub ecx, dBar
    sub ecx, dMinH
    .if SDWORD ptr eax < dMinH
      invoke SplitCopyPane, xsi, 0, SPP_BOTTOM
      invoke SplitCopyPane, xsi, SPP_RIGHT, SPP_RIGHT or SPP_BOTTOM
      mov [xsi].sdSplitY, 0
    .elseif SDWORD ptr eax > SDWORD ptr ecx
      mov [xsi].sdSplitY, 0
    .endif
  .endif
  m2z [xsi].SplitV.dMoved
  m2z [xsi].SplitH.dMoved
  OCall xsi.SplitLayout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitSetDragCursor
; Purpose:    Set the mouse cursor that matches the dragged splitters.
; Arguments:  Arg1: SPD_xxx combination.
; Return:     Nothing.

SplitSetDragCursor proc dFlags:DWORD
  local pCursorID:POINTER

  mov eax, dFlags
  .if eax == SPD_X
    mov pCursorID, IDC_SIZEWE
  .elseif eax == SPD_Y
    mov pCursorID, IDC_SIZENS
  .else
    mov pCursorID, IDC_SIZEALL
  .endif
  invoke LoadCursor, NULL, pCursorID
  invoke SetCursor, xax
  ret
SplitSetDragCursor endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitDragStart
; Purpose:    Start dragging splitters. The mouse is captured by the Editor.
; Arguments:  Arg1: SPD_xxx combination.
; Return:     Nothing.

Method Editor.SplitDragStart, uses xsi, dFlags:DWORD
  SetObject xsi
  m2m [xsi].dSplitDrag, dFlags, eax
  mov [xsi].dSplitMoved, FALSE
  invoke GetCursorPos, addr [xsi].SplitDragPos
  invoke ScreenToClient, [xsi].hWnd, addr [xsi].SplitDragPos
  invoke SetCapture, [xsi].hWnd
  invoke SplitSetDragCursor, dFlags
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitTrack
; Purpose:    Move the dragged splitters to a mouse position. A splitter outside of the client area
;             is removed with the panes on the side it left.
; Arguments:  Arg1: x position in client coordinates.
;             Arg2: y position in client coordinates.
; Return:     Nothing.

Method Editor.SplitTrack, uses xsi, sdPosX:SDWORD, sdPosY:SDWORD
  local ClientRect:RECT, sdOldX:SDWORD, sdOldY:SDWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  mov eax, [xsi].dCapTop                                ;The panes begin below the caption
  sub ClientRect.bottom, eax
  sub sdPosY, eax
  m2m sdOldX, [xsi].sdSplitX, eax
  m2m sdOldY, [xsi].sdSplitY, eax

  .ifBitSet [xsi].dSplitDrag, SPD_X
    mov eax, sdPosX
    .if SDWORD ptr eax < 0
      ;Left outside => the left panes disappear, the right ones keep their content
      .if [xsi].sdSplitX != 0
        invoke SplitCopyPane, xsi, 0, SPP_RIGHT
        invoke SplitCopyPane, xsi, SPP_BOTTOM, SPP_RIGHT or SPP_BOTTOM
      .endif
      mov [xsi].sdSplitX, 0
    .elseif SDWORD ptr eax >= ClientRect.right
      mov [xsi].sdSplitX, 0                             ;Right outside => right panes disappear
    .else
      .if eax == 0
        inc eax                                         ;0 means "no splitter", SplitLayout clamps
      .endif
      mov [xsi].sdSplitX, eax
    .endif
  .endif

  .ifBitSet [xsi].dSplitDrag, SPD_Y
    mov eax, sdPosY
    .if SDWORD ptr eax < 0
      ;Above => the upper panes disappear, the lower ones keep their content
      .if [xsi].sdSplitY != 0
        invoke SplitCopyPane, xsi, 0, SPP_BOTTOM
        invoke SplitCopyPane, xsi, SPP_RIGHT, SPP_RIGHT or SPP_BOTTOM
      .endif
      mov [xsi].sdSplitY, 0
    .elseif SDWORD ptr eax >= ClientRect.bottom
      mov [xsi].sdSplitY, 0
    .else
      .if eax == 0
        inc eax
      .endif
      mov [xsi].sdSplitY, eax
    .endif
  .endif

  OCall xsi.SplitLayout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SplitReparent
; Purpose:    Give a window a new parent and keep its position on the screen.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: New parent HANDLE (HWND_DESKTOP for a floating window).
; Return:     Nothing.

SplitReparent proc hWnd:HWND, hNewParent:HWND
  local WndRect:RECT

  invoke GetWindowRect, hWnd, addr WndRect              ;Screen coords
  invoke MapWindowPoints, HWND_DESKTOP, hNewParent, addr WndRect, 2
  invoke SetParent, hWnd, hNewParent
  mov eax, WndRect.left
  sub WndRect.right, eax
  mov eax, WndRect.top
  sub WndRect.bottom, eax
  invoke MoveWindow, hWnd, WndRect.left, WndRect.top, WndRect.right, WndRect.bottom, FALSE
  ret
SplitReparent endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitOverlayBegin
; Purpose:    While the corner square is dragged, the panes are not redrawn. Only the Splitter bars
;             follow the mouse, floating above the Editor and painted as if the mouse is over them.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SplitOverlayBegin, uses xsi
  SetObject xsi
  .ifBitSet [xsi].dSplitDrag, SPD_X
    mov [xsi].SplitV.dHotPart, 1
    invoke SplitReparent, [xsi].SplitV.hWnd, HWND_DESKTOP
  .endif
  .ifBitSet [xsi].dSplitDrag, SPD_Y
    mov [xsi].SplitH.dHotPart, 1
    invoke SplitReparent, [xsi].SplitH.hWnd, HWND_DESKTOP
  .endif
  mov [xsi].dSplitOverlay, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitOverlayMove
; Purpose:    Move the floating Splitter bars to the mouse position. A bar whose position lies
;             outside of the Editor is hidden: releasing the mouse there removes that splitter.
; Arguments:  Arg1: x position in client coordinates.
;             Arg2: y position in client coordinates.
; Return:     Nothing.

Method Editor.SplitOverlayMove, uses xsi, sdPosX:SDWORD, sdPosY:SDWORD
  local ClientRect:RECT, ClientOrg:POINT, dBar:DWORD, dMinW:DWORD, dMinH:DWORD, sdPos:SDWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  invoke SplitGetMetrics, xsi, addr dBar, addr dMinW, addr dMinH
  mov ClientOrg.x, 0
  mov ClientOrg.y, 0
  invoke ClientToScreen, [xsi].hWnd, addr ClientOrg           ;Client origin in screen coords
  mov eax, [xsi].dCapTop                                ;The panes begin below the caption
  sub ClientRect.bottom, eax
  sub sdPosY, eax
  add ClientOrg.y, eax

  .ifBitSet [xsi].dSplitDrag, SPD_X
    mov eax, sdPosX
    .if SDWORD ptr eax < 0 || SDWORD ptr eax >= ClientRect.right
      invoke ShowWindow, [xsi].SplitV.hWnd, SW_HIDE     ;Outside => will be removed
    .else
      ;Same limits as SplitLayout
      mov ecx, ClientRect.right
      sub ecx, dBar
      sub ecx, dMinW
      .if SDWORD ptr eax > SDWORD ptr ecx
        mov eax, ecx
      .endif
      .if SDWORD ptr eax < dMinW
        mov eax, dMinW
      .endif
      add eax, ClientOrg.x
      mov sdPos, eax
      invoke MoveWindow, [xsi].SplitV.hWnd, sdPos, ClientOrg.y, dBar, ClientRect.bottom, TRUE
      invoke ShowWindow, [xsi].SplitV.hWnd, SW_SHOWNA
      invoke UpdateWindow, [xsi].SplitV.hWnd
    .endif
  .endif

  .ifBitSet [xsi].dSplitDrag, SPD_Y
    mov eax, sdPosY
    .if SDWORD ptr eax < 0 || SDWORD ptr eax >= ClientRect.bottom
      invoke ShowWindow, [xsi].SplitH.hWnd, SW_HIDE
    .else
      mov ecx, ClientRect.bottom
      sub ecx, dBar
      sub ecx, dMinH
      .if SDWORD ptr eax > SDWORD ptr ecx
        mov eax, ecx
      .endif
      .if SDWORD ptr eax < dMinH
        mov eax, dMinH
      .endif
      add eax, ClientOrg.y
      mov sdPos, eax
      invoke MoveWindow, [xsi].SplitH.hWnd, ClientOrg.x, sdPos, ClientRect.right, dBar, TRUE
      invoke ShowWindow, [xsi].SplitH.hWnd, SW_SHOWNA
      invoke UpdateWindow, [xsi].SplitH.hWnd
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.SplitOverlayEnd
; Purpose:    Put the floating Splitter bars back into the Editor.
; Arguments:  None.
; Return:     Nothing.

Method Editor.SplitOverlayEnd, uses xsi
  SetObject xsi
  .if [xsi].dSplitOverlay != FALSE
    mov [xsi].dSplitOverlay, FALSE
    mov [xsi].SplitV.dHotPart, NEO_PART_NONE
    mov [xsi].SplitH.dHotPart, NEO_PART_NONE
    invoke GetParent, [xsi].SplitV.hWnd
    .if xax != [xsi].hWnd
      invoke SplitReparent, [xsi].SplitV.hWnd, [xsi].hWnd
      OCall [xsi].SplitV::NeoSplitter.Invalidate
    .endif
    invoke GetParent, [xsi].SplitH.hWnd
    .if xax != [xsi].hWnd
      invoke SplitReparent, [xsi].SplitH.hWnd, [xsi].hWnd
      OCall [xsi].SplitH::NeoSplitter.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message. Drag the splitters (corner square).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pos:POINT

  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam
  .if [xsi].dSplitDrag != 0
    PntS2Pnt Pos, lParam
    .if [xsi].dSplitMoved == FALSE
      ;The corner square starts the split only after a small move
      mov eax, Pos.x
      sub eax, [xsi].SplitDragPos.x
      .if SIGN?
        neg eax
      .endif
      mov ecx, Pos.y
      sub ecx, [xsi].SplitDragPos.y
      .if SIGN?
        neg ecx
      .endif
      .if eax < SPLIT_DRAG_MIN && ecx < SPLIT_DRAG_MIN
        xor eax, eax
        ExitMethod
      .endif
      mov [xsi].dSplitMoved, TRUE
      OCall xsi.SplitOverlayBegin
    .endif
    OCall xsi.SplitOverlayMove, Pos.x, Pos.y            ;Only the bars move, the panes stay
    invoke SplitSetDragCursor, [xsi].dSplitDrag
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message. End dragging the splitters: the panes are
;             created, moved or removed now.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pos:POINT

  SetObject xsi
  ACall xsi.OnLButtonUp, wParam, lParam
  .if [xsi].dSplitDrag != 0
    OCall xsi.SplitOverlayEnd
    .if [xsi].dSplitMoved != FALSE
      PntS2Pnt Pos, lParam
      OCall xsi.SplitTrack, Pos.x, Pos.y                ;Sets the splitters and the layout
    .endif
    mov [xsi].dSplitDrag, 0
    invoke ReleaseCapture
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnCaptureChanged
; Purpose:    Event procedure for WM_CAPTURECHANGED message. A lost capture cancels the drag.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Editor.OnCaptureChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam
  SetObject xsi
  .if [xsi].dSplitOverlay != FALSE
    OCall xsi.SplitOverlayEnd
    mov [xsi].dSplitDrag, 0
    OCall xsi.SplitLayout                               ;Back to the previous layout
  .endif
  mov [xsi].dSplitDrag, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message: a splitter bar was moved or released.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> NMHDR.
; Return:     eax = Zero if handled.

Method Editor.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov xdi, [xbx].NMHDR.hwndFrom
  .if xdi != 0 && (xdi == [xsi].SplitV.hWnd || xdi == [xsi].SplitH.hWnd)
    .if [xbx].NMHDR.code == NSPN_MOVED
      mov eax, [xbx].NMNEOSPLITTER.sdPosition
      .if eax == 0
        inc eax                                         ;0 means "no splitter"
      .endif
      .if xdi == [xsi].SplitV.hWnd
        mov [xsi].sdSplitX, eax
      .else
        mov [xsi].sdSplitY, eax
      .endif
      ;No drawing until all panes are in place. Otherwise their old picture is moved first, and the
      ;  scrollbars are shown at a wrong position for a moment
      invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, FALSE, 0
      OCall xsi.SplitLayout
      invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, TRUE, 0
      ;Paint the panes together with the bar, not when the message queue is empty (flicker)
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
    .elseif [xbx].NMHDR.code == ADSN_DRAGEND
      OCall xsi.SplitDrop
    .endif
    xor eax, eax
  .else
    invoke DefMDIChildProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
  .endif
MethodEnd
