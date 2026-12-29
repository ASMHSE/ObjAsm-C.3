; ==================================================================================================
; Title:      RadioLayout.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, third part: size of the window and its controls for the DPI and the
;             work area of the monitor.
; Notes:      - Two steps. Layout sets the basic positions for the DPI: they are calculated from the
;               ones at start (CTL_BASE), so nothing adds up when the window goes from monitor to
;               monitor. Then the Dynamic Layout of the object Window measures them and moves the
;               controls whenever the size of the window changes. LayoutRules says who gets the
;               additional space.
;             - The dialog manager scales the fonts of a per monitor v2 dialog.
;             - The user can make the station lists lower, but not less than dMaxList. If the monitor is
;               still too low, the space is taken in this order: the gap over the Play button, display,
;               station lists again. These cuts are in base pixels.
;             - The compact view has the width of the full view. Its height is always the one of the
;               display.
;             - Radio.ini has the position and the size of the normal window. Mouse and touch mode have the
;               same position, but each its own size, see PosAway. At start the window is moved
;               completely into the work area of the nearest monitor.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     Application.FitHeight
; Purpose:    Calculate the cuts, so that the smallest window fits into the work area of its monitor.
; Arguments:  Arg1: -> RECT that receives the work area.
; Return:     eax = TRUE if the cuts have changed.

Method Application.FitHeight, uses xbx xdi xsi, pWork:PRECT
  local Wnd:RECT, Rct:RECT, Info:MONITORINFO, dList:DWORD, dGap:DWORD, dHead:DWORD, dLay:DWORD

  SetObject xsi
  invoke GetWindowRect, [xsi].hWnd, addr Wnd
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov Info.cbSize, sizeof(Info)
  invoke MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr Info
  .if eax == FALSE
    invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr Info.rcWork, 0
  .endif
  mov xdi, pWork
  s2s RECT ptr [xdi], Info.rcWork, xax, xcx, xdx, xmm0, xmm1

  invoke IsZoomed, [xsi].hWnd
  .if eax != FALSE
    mov ebx, Rct.bottom
  .else
    mov ebx, Info.rcWork.bottom                         ;Height for the client area
    sub ebx, Info.rcWork.top
    sub ebx, Wnd.bottom
    add ebx, Wnd.top
    add ebx, Rct.bottom
  .endif
  invoke MulDiv, ebx, [xsi].dBaseDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov edi, eax
  mov ebx, [xsi].dBaseCy
  sub ebx, [xsi].dMaxList
  sub ebx, eax                                          ;ebx = missing base pixels
  .if SDWORD ptr ebx > 0
    inc ebx                                             ;Rounding
  .else
    xor ebx, ebx
  .endif

  mov dGap, $uMin(ebx, [xsi].dMaxGap)
  sub ebx, eax
  mov dHead, $uMin(ebx, [xsi].dMaxHead)
  sub ebx, eax
  .if [xsi].dCompact != FALSE
    mov dHead, 0                                        ;There is space enough
  .endif
  mov dList, $uMin(ebx, [xsi].dMaxList2)

  mov dLay, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  xor ebx, ebx
  .if [xsi].dTouch != FALSE                             ;Not enough: all gets smaller, see RadioTouch.inc
    mov eax, [xsi].dBaseCy
    sub eax, [xsi].dMaxList
    sub eax, [xsi].dMaxGap
    sub eax, [xsi].dMaxHead
    .if SDWORD ptr edi < eax
      invoke MulDiv, dLay, edi, eax
      dec eax                                           ;Rounding
      .if SDWORD ptr eax < 48
        mov eax, 48
      .endif
      mov dLay, eax
    .endif
    mov eax, dLay
    .if eax != [xsi].dLayDpi
      inc ebx
    .endif
  .endif
  m2m [xsi].dLayDpi, dLay, eax

  mov eax, dList
  .if eax != [xsi].dCutList
    mov [xsi].dCutList, eax
    inc ebx
  .endif
  mov eax, dGap
  .if eax != [xsi].dCutGap
    mov [xsi].dCutGap, eax
    inc ebx
  .endif
  mov eax, dHead
  .if eax != [xsi].dCutHead
    mov [xsi].dCutHead, eax
    inc ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Layout
; Purpose:    Adapt the window to the DPI, to the view and to the work area. Does nothing if all is right.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xbx xdi xsi
  local Work:RECT, Rct:RECT, dDpi:DWORD, dFit:DWORD, dCuts:DWORD, dNewDpi:DWORD, dZoomed:DWORD
  local dWidth:DWORD, dHeight:DWORD, dFrameX:DWORD, dFrameY:DWORD, dMinY:DWORD

  SetObject xsi
  .if [xsi].dBases == 0
    ExitMethod
  .endif
  invoke IsIconic, [xsi].hWnd
  .if eax != FALSE
    mov [xsi].dFitLater, TRUE                           ;See OnSize
    ExitMethod
  .endif
  mov dZoomed, $32($invoke(IsZoomed, [xsi].hWnd))

  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  m2z dFit
  m2z dCuts
  .if [xsi].dTouch != FALSE && [xsi].dMoving == FALSE && dZoomed == FALSE && eax != [xsi].dDpi
    inc [xsi].dSizing
    invoke TouchWiden, [xsi].hWnd                       ;Otherwise FitHeight sees a menu bar with two lines
    dec [xsi].dSizing
  .endif
  .if [xsi].dMoving == FALSE                            ;The work area waits until the user drops the window
    mov dCuts, $32($OCall(xsi.FitHeight, addr Work))
    or eax, [xsi].dFitLater
    mov [xsi].dFitLater, FALSE
    mov dFit, eax
    invoke EqualRect, addr Work, addr [xsi].WorkRct
    .if eax == FALSE
      or dFit, 2                                        ;Other monitor or other taskbar
      s2s [xsi].WorkRct, Work, xax, xcx, xdx, xmm0, xmm1
    .endif
  .endif
  m2z dNewDpi
  mov eax, dDpi
  .if eax != [xsi].dDpi
    inc dNewDpi
  .elseif dFit == 0
    OCall xsi.LayoutList, 0
    ExitMethod
  .endif

  .if dNewDpi != FALSE
    mov [xsi].dDpi, eax
    .if [xsi].dMoving != FALSE                          ;FitHeight comes later
      mov [xsi].dLayDpi, eax
    .endif
    OCall xsi.SetIcons
  .endif
  ;Limits. The compact view has only one height
  mov [xsi].Dynamic.Header.MinSize.x, $32($invoke(MulDiv, [xsi].dBaseCx, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov eax, [xsi].dBaseCy
  sub eax, [xsi].dMaxList
  sub eax, [xsi].dCutGap
  sub eax, [xsi].dCutHead
  sub eax, [xsi].dCutList
  .if [xsi].dCompact != FALSE
    mov eax, [xsi].dHeadCy
  .endif
  mov ecx, eax
  mov dMinY, $32($invoke(MulDiv, ecx, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov [xsi].Dynamic.Header.MinSize.y, eax
  mov [xsi].Dynamic.Header.MaxSize.y, eax
  and [xsi].Dynamic.Header.dFlags, not DLF_LIMIT_MAX_Y
  .if [xsi].dCompact != FALSE
    or [xsi].Dynamic.Header.dFlags, DLF_LIMIT_MAX_Y
  .endif

  ;Window
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  mov ebx, Rct.right
  sub ebx, Rct.left
  mov edi, Rct.bottom
  sub edi, Rct.top
  invoke GetClientRect, [xsi].hWnd, addr Rct
  .if dZoomed != FALSE
    m2m dWidth, Rct.right, eax
    m2m dHeight, Rct.bottom, eax
    .if dNewDpi != FALSE || dFit & 1
      mov [xsi].dFitLater, TRUE                         ;Windows restores a size for the old DPI
    .endif
  .else
    sub ebx, Rct.right
    sub edi, Rct.bottom
    mov dFrameX, ebx
    mov dFrameY, edi
    mov [xsi].dFrameCx, ebx
    mov [xsi].dFrameCy, edi
    mov ebx, $32($invoke(MulDiv, [xsi].SizeFull.x, dDpi, [xsi].dSizeDpi))  ;ebx, edi = client area
    .if [xsi].dSwitch == 1 && dNewDpi == FALSE
      mov ebx, Rct.right                                ;Exactly as it is
    .endif
    .if [xsi].dCompact == FALSE
      mov edi, $32($invoke(MulDiv, [xsi].SizeFull.y, dDpi, [xsi].dSizeDpi))
    .else
      mov edi, dMinY
    .endif
    .if [xsi].dMoving == FALSE                          ;Not larger than the work area
      mov eax, Work.right
      sub eax, Work.left
      sub eax, dFrameX
      .if SDWORD ptr eax < ebx && [xsi].dSwitch == 0
        mov ebx, eax
      .endif
      mov eax, Work.bottom
      sub eax, Work.top
      sub eax, dFrameY
      .if SDWORD ptr eax < edi
        mov edi, eax
      .endif
    .endif
    mov eax, [xsi].Dynamic.Header.MinSize.x
    .if SDWORD ptr ebx < eax
      mov ebx, eax
    .endif
    mov eax, dMinY
    .if SDWORD ptr edi < eax
      mov edi, eax
    .endif
    .if [xsi].dMoving == FALSE && (ebx != Rct.right || edi != Rct.bottom)
      or dFit, 1
    .endif
    mov dWidth, ebx
    mov dHeight, edi
    add ebx, dFrameX
    add edi, dFrameY
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    .if [xsi].dSwitch != 0
      .if dNewDpi != FALSE
        mov [xsi].dFold, FALSE
      .endif
      OCall xsi.LayoutFold, addr Rct, edi, addr Work
    .elseif dFit & 1                                    ;Inside of the work area
      mov eax, Work.right
      sub eax, ebx
      .if SDWORD ptr eax < Rct.left
        mov Rct.left, eax
      .endif
      mov eax, Work.left
      .if SDWORD ptr eax > Rct.left
        mov Rct.left, eax
      .endif
      mov eax, Work.bottom
      sub eax, edi
      .if SDWORD ptr eax < Rct.top
        mov Rct.top, eax
      .endif
      mov eax, Work.top
      .if SDWORD ptr eax > Rct.top
        mov Rct.top, eax
      .endif
    .endif
    inc [xsi].dSizing                                   ;OnSize must not see it as a change by the user
    invoke SetWindowPos, [xsi].hWnd, 0, Rct.left, Rct.top, ebx, edi, \
                         SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOCOPYBITS
    dec [xsi].dSizing
  .endif

  ;Controls
  .if dNewDpi != FALSE || dCuts != FALSE || [xsi].pDynamicLayout == NULL
    .if [xsi].dTouch != FALSE
      m2m dTouchDpi, [xsi].dLayDpi, eax
      OCall xsi.TouchFonts
    .endif
    lea xdi, [xsi].Bases
    xor ebx, ebx
    .while ebx < [xsi].dBases
      OCall xsi.LayoutControl, xdi
      add xdi, sizeof(CTL_BASE)
      inc ebx
    .endw
    .if dNewDpi != FALSE
      invoke MarksReset, [xsi].hWnd                     ;Arrows, sliders and boxes in the new size
    .endif
    OCall xsi.AlignVolume
    OCall xsi.LayoutMeasure
  .endif
  mov eax, SIZE_RESTORED
  .if dZoomed != FALSE
    mov eax, SIZE_MAXIMIZED
  .endif
  mov ebx, eax
  OCall xsi.LayoutMove, ebx, dWidth, dHeight

  .if dNewDpi != FALSE || dCuts != FALSE                ;Compact and full view keep the position
    mov xbx, [xsi].hList
    invoke SendMessage, xbx, LVM_GETNEXTITEM, -1, LVNI_SELECTED
    .if eax != -1
      mov edi, eax
      invoke SendMessage, xbx, LVM_ENSUREVISIBLE, xdi, FALSE
    .endif
    mov xbx, [xsi].hResults
    invoke SendMessage, xbx, LVM_GETNEXTITEM, -1, LVNI_FOCUSED
    .if eax != -1
      mov edi, eax
      invoke SendMessage, xbx, LVM_ENSUREVISIBLE, xdi, FALSE
    .endif
  .endif

  ;The controls were moved without drawing
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutFold
; Purpose:    Set the top of the window when the view changes. Left side and width stay as they are.
; Arguments:  Arg1: -> Window rectangle. Only its top is changed.
;             Arg2: New height of the window.
;             Arg3: -> Work area.
; Return:     Nothing.
; Note:       The full view goes up if there is not enough space below the compact view. As long as the
;             user does not move the window, each view returns to its own place.

Method Application.LayoutFold, uses xbx xdi xsi, pWindow:PRECT, dHeight:DWORD, pWork:PRECT
  SetObject xsi
  mov xbx, pWindow
  mov xdi, pWork
  mov ecx, [xbx].RECT.top                               ;ecx = present top
  mov eax, [xsi].sdFoldX
  .if eax != [xbx].RECT.left
    mov [xsi].dFold, FALSE
  .endif
  .if [xsi].dCompact != FALSE
    .if [xsi].dFold == FALSE || ecx != [xsi].sdFoldFull
      mov [xsi].dFoldFit, FALSE
      mov [xsi].sdFoldFull, ecx
      mov [xsi].sdFoldCompact, ecx
    .endif
    mov eax, [xsi].sdFoldCompact
  .else
    .if [xsi].dFold == FALSE || ecx != [xsi].sdFoldCompact
      mov [xsi].dFoldFit, FALSE
      mov [xsi].sdFoldCompact, ecx
      mov eax, [xdi].RECT.bottom
      sub eax, dHeight
      .if SDWORD ptr eax < [xdi].RECT.top
        mov eax, [xdi].RECT.top
      .endif
      .if SDWORD ptr eax > ecx                          ;Space enough
        mov eax, ecx
      .endif
      mov [xsi].sdFoldFull, eax
    .endif
    mov eax, [xsi].sdFoldFull
  .endif
  .if [xsi].dFoldFit != FALSE                           ;The mode has changed, this view has an other height
    mov [xsi].dFoldFit, FALSE
    invoke PosClamp, eax, dHeight, [xdi].RECT.top, [xdi].RECT.bottom
    mov ecx, [xsi].dCompact
    mov [xsi].sdFoldFull[sizeof(SDWORD)*xcx], eax
    mov [xsi].sdNowFull[sizeof(SDWORD)*xcx], eax
  .endif
  mov [xbx].RECT.top, eax
  m2m [xsi].sdFoldX, [xbx].RECT.left, eax
  mov [xsi].dFold, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutMeasure
; Purpose:    Let the Dynamic Layout measure the basic positions of the controls.
; Arguments:  None.
; Return:     Nothing.

Method Application.LayoutMeasure, uses xbx xdi xsi
  local dCount:DWORD

  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDC__GRIPPER_          ;A new one in the size for the DPI
  .if xax != 0
    invoke DestroyWindow, xax
  .endif
  lea xax, [xsi].Dynamic
  mov [xsi].pDynamicLayout, xax
  ACall xsi.InitWindow
  mov ebx, $32($invoke(DpiGetSystemMetric, SM_CXVSCROLL, [xsi].dDpi))
  invoke GetDlgItem, [xsi].hWnd, IDC__GRIPPER_
  .if xax != 0
    invoke SetWindowPos, xax, 0, 0, 0, ebx, ebx, SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOREDRAW
  .endif

  ;The positions belong to this size, and not to the present one of the window
  mov [xsi].Dynamic.Header.IniSize.x, $32($invoke(MulDiv, [xsi].dBaseCx, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov eax, [xsi].dBaseCy
  sub eax, [xsi].dCutGap
  sub eax, [xsi].dCutHead
  sub eax, [xsi].dCutList
  mov ecx, eax
  mov [xsi].Dynamic.Header.IniSize.y, $32($invoke(MulDiv, ecx, [xsi].dLayDpi, [xsi].dBaseDpi))

  ;Comboboxes need the height with the open list
  lea xdi, [xsi].Bases
  lea xbx, [xsi].Dynamic.Ctls
  m2m dCount, [xsi].dBases, eax
  .while dCount != 0
    .if [xdi].CTL_BASE.dField != 0
      mov [xbx].DL_CHILD_INFO.PositionInfo.bottom, \
          $32($invoke(MulDiv, [xdi].CTL_BASE.Rct.bottom, [xsi].dLayDpi, [xsi].dBaseDpi))
    .endif
    add xdi, sizeof(CTL_BASE)
    add xbx, sizeof(DL_CHILD_INFO)
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutMove
; Purpose:    Move the controls with the Dynamic Layout for a size of the client area.
; Arguments:  Arg1: SIZE_xxx.
;             Arg2: Width.
;             Arg3: Height.
; Return:     Nothing.

Method Application.LayoutMove, uses xbx xdi xsi, dKind:DWORD, dWidth:DWORD, dHeight:DWORD
  SetObject xsi
  mov eax, dWidth
  sub eax, [xsi].dLastCx
  .if SDWORD ptr eax < 0 && [xsi].dLastCx != 0          ;First the columns, otherwise the lists show a
    OCall xsi.LayoutList, eax                           ;  horizontal scroll bar for a moment
  .endif
  m2m [xsi].dLastCx, dWidth, eax

  mov ebx, dHeight
  .if [xsi].dCompact != FALSE
    mov ebx, [xsi].Dynamic.Header.IniSize.y             ;The other controls stay below the window
    mov dKind, SIZE_MAXIMIZED                           ;Without the size grip
  .endif
  shl ebx, 16
  mov eax, dWidth
  and eax, 0FFFFh
  or ebx, eax
  mov edi, dKind
  ACall xsi.OnSize, xdi, xbx
  OCall xsi.LayoutList, 0

  ;Windows keeps the old picture of a control that gets wider, but text and spectrum are at the right
  lea xdi, [xsi].Bases
  xor ebx, ebx
  .while ebx < [xsi].dBases
    imul eax, ebx, sizeof(DL_CHILD_INFO)
    .if [xsi + xax].Dynamic.Ctls.ChangeInfo.right != 0
      mov eax, [xdi].CTL_BASE.dID
      .if eax != IDC_STATIONS && eax != IDC_FOUND && eax != IDC_RESULTS
        invoke InvalidateRect, [xdi].CTL_BASE.hCtl, NULL, FALSE
      .endif
    .endif
    add xdi, sizeof(CTL_BASE)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetMaxBox
; Purpose:    Allow to maximize the window only in the full view.
; Arguments:  None.
; Return:     Nothing.

Method Application.SetMaxBox, uses xbx xsi
  SetObject xsi
  mov ebx, $32($invoke(GetWindowLongPtr, [xsi].hWnd, GWL_STYLE))
  or ebx, WS_MAXIMIZEBOX
  .if [xsi].dCompact != FALSE
    and ebx, not WS_MAXIMIZEBOX
  .endif
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xbx
  invoke SetWindowPos, [xsi].hWnd, 0, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                       SWP_NOACTIVATE or SWP_FRAMECHANGED
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutControl
; Purpose:    Set position and size of a control.
; Arguments:  Arg1: -> CTL_BASE.
; Return:     Nothing.

Method Application.LayoutControl, uses xbx xdi xsi, pCtl:POINTER
  local Rct:RECT

  SetObject xsi
  mov xdi, pCtl
  assume xdi:ptr CTL_BASE
  mov ebx, [xdi].Rct.top                                ;Base values: ebx = top, Rct.bottom = height
  mov eax, [xdi].Rct.bottom
  mov Rct.bottom, eax
  .if [xdi].dID == IDC_DISPLAY
    mov eax, [xsi].dCutHead
    sub Rct.bottom, eax
  .else
    sub ebx, [xsi].dCutHead
  .endif
  .if [xdi].dID == IDC_STATIONS || [xdi].dID == IDC_FOUND || [xdi].dID == IDC_RESULTS
    mov eax, [xsi].dCutList
    sub Rct.bottom, eax
  .endif
  mov eax, [xdi].Rct.top
  .if eax >= [xsi].dBelowList
    sub ebx, [xsi].dCutList
  .endif
  .if eax >= [xsi].dRowPlay
    sub ebx, [xsi].dCutGap
  .endif

  mov Rct.top, $32($invoke(MulDiv, ebx, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov Rct.bottom, $32($invoke(MulDiv, Rct.bottom, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov Rct.left, $32($invoke(MulDiv, [xdi].Rct.left, [xsi].dLayDpi, [xsi].dBaseDpi))
  mov Rct.right, $32($invoke(MulDiv, [xdi].Rct.right, [xsi].dLayDpi, [xsi].dBaseDpi))
  invoke SetWindowPos, [xdi].hCtl, 0, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOCOPYBITS or SWP_NOREDRAW
  .if [xdi].dField != 0                                 ;Combobox: as high as the edit control beside
    invoke MulDiv, [xdi].dField, [xsi].dLayDpi, [xsi].dBaseDpi
    sub eax, [xdi].dBorder
    mov ebx, eax
    invoke SendMessage, [xdi].hCtl, CB_SETITEMHEIGHT, -1, xbx
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutInit
; Purpose:    Remember the positions of the dialog template and fit the window to the monitor.
; Arguments:  None.
; Return:     Nothing.

Method Application.LayoutInit, uses xbx xdi xsi
  local Rct:RECT, Work:RECT

  SetObject xsi
  mov [xsi].dBaseDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov [xsi].dDpi, eax
  mov [xsi].dLayDpi, eax
  OCall xsi.SetIcons
  .if [xsi].dTouch != FALSE
    invoke TouchWiden, [xsi].hWnd
  .endif
  OCall [xsi].Menus::RadioXMenu.Setup, xsi, [xsi].hWnd  ;Before the height of the menu bar is used

  ;Dialog units of Radio.rc => pixels
  s2s Rct, LayoutSize, xax, xcx, xdx, xmm0, xmm1
  invoke MapDialogRect, [xsi].hWnd, addr Rct
  m2m [xsi].dBaseCx, Rct.right, eax
  m2m [xsi].dBaseCy, Rct.bottom, eax
  s2s Rct, LayoutRows, xax, xcx, xdx, xmm0, xmm1
  invoke MapDialogRect, [xsi].hWnd, addr Rct
  m2m [xsi].dBelowList, Rct.top, eax
  m2m [xsi].dRowPlay, Rct.bottom, eax
  s2s Rct, LayoutCuts, xax, xcx, xdx, xmm0, xmm1
  invoke MapDialogRect, [xsi].hWnd, addr Rct
  m2m [xsi].dMaxList, Rct.top, eax
  m2m [xsi].dMaxGap, Rct.bottom, eax
  s2s Rct, LayoutCuts2, xax, xcx, xdx, xmm0, xmm1
  invoke MapDialogRect, [xsi].hWnd, addr Rct
  m2m [xsi].dMaxHead, Rct.top, eax
  m2m [xsi].dMaxList2, Rct.bottom, eax

  lea xdi, [xsi].Bases
  assume xdi:ptr CTL_BASE
  mov xbx, $invoke(GetWindow, [xsi].hWnd, GW_CHILD)
  .while xbx != 0
    .break .if [xsi].dBases >= MAX_CTLS
    mov [xdi].hCtl, xbx
    mov [xdi].dID, $32($invoke(GetDlgCtrlID, xbx))
    invoke GetWindowRect, xbx, addr [xdi].Rct
    .if [xdi].dID == IDC_COUNTRY || [xdi].dID == IDC_STYLE
      mov eax, [xdi].Rct.bottom
      sub eax, [xdi].Rct.top
      mov [xdi].dField, eax
      invoke SendMessage, xbx, CB_GETITEMHEIGHT, -1, 0
      mov ecx, [xdi].dField
      sub ecx, eax
      mov [xdi].dBorder, ecx
      invoke SendMessage, xbx, CB_GETDROPPEDCONTROLRECT, 0, addr [xdi].Rct
    .endif
    invoke MapWindowPoints, HWND_DESKTOP, [xsi].hWnd, addr [xdi].Rct, 2
    mov eax, [xdi].Rct.left
    sub [xdi].Rct.right, eax                            ;Width
    mov eax, [xdi].Rct.top
    sub [xdi].Rct.bottom, eax                           ;Height
    .if [xdi].dID == IDC_DISPLAY
      m2m [xsi].dHeadCy, [xdi].Rct.bottom, eax
    .endif
    imul eax, [xsi].dBases, sizeof(DL_CHILD_INFO)       ;Part of the additional space
    lea xcx, [xsi + xax].Dynamic.Ctls
    lea xdx, LayoutRules
    mov eax, [xdi].dID
    .while [xdx].LAYOUT_RULE.dID != 0
      .if eax == [xdx].LAYOUT_RULE.dID
        s2s [xcx].DL_CHILD_INFO.ChangeInfo, [xdx].LAYOUT_RULE.Change, xax, xcx, xdx, xmm0, xmm1
        .break
      .endif
      add xdx, sizeof(LAYOUT_RULE)
    .endw
    inc [xsi].dBases
    add xdi, sizeof(CTL_BASE)
    mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
  .endw
  assume xdi:NOTHING

  mov [xsi].Dynamic.Header.dFlags, DLF_LIMIT_MIN or DLF_CHILD_COUNT or DLF_ADD_GRIPPER
  m2m [xsi].Dynamic.Header.dChildCount, [xsi].dBases, eax

  .if [xsi].dTouch != FALSE
    OCall xsi.LayoutLabels
    OCall xsi.TouchApply
  .endif
  m2m [xsi].SizeFull.x, [xsi].dBaseCx, eax
  m2m [xsi].SizeFull.y, [xsi].dBaseCy, eax
  m2m [xsi].dSizeDpi, [xsi].dBaseDpi, eax
  OCall xsi.RestoreSize
  OCall xsi.SetMaxBox
  OCall xsi.LayoutLabels                                ;The language is already selected
  OCall xsi.FitHeight, addr Work
  mov [xsi].dFitLater, TRUE                             ;The menu bar may have changed the height
  OCall xsi.Layout
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  PosValue
; Purpose:    Read a signed number of up to 7 digits.
; Arguments:  Arg1: -> Text.
;             Arg2: -> SDWORD that receives the number.
; Return:     xax -> First character after the number, or NULL if there is none or it is too long.

PosValue proc uses xbx pText:PSTRING, pValue:POINTER
  mov xcx, pText
  xor ebx, ebx                                          ;ebx = TRUE: negative
  .if CHR ptr [xcx] == "-"
    inc ebx
    add xcx, sizeof(CHR)
  .endif
  mov xax, xcx
  add xax, 7*sizeof(CHR)
  mov pText, xax                                        ;End of the longest number
  xor edx, edx
  xor eax, eax
  .while CHR ptr [xcx] >= "0" && CHR ptr [xcx] <= "9"
    .if xcx >= pText
      xor eax, eax
      ret
    .endif
    movzx eax, CHR ptr [xcx]
    imul edx, edx, 10
    lea edx, [edx + eax - "0"]
    add xcx, sizeof(CHR)
  .endw
  .if eax != 0                                          ;At least one digit
    .if ebx != FALSE
      neg edx
    .endif
    mov xax, pValue
    mov DWORD ptr [xax], edx
    mov xax, xcx
  .endif
  ret
PosValue endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.RestoreSize
; Purpose:    Read the size of the last session: width, height, DPI. If something is wrong, the default
;             stays. Layout checks the limits.
; Arguments:  None.
; Return:     Nothing.
; Note:       An older version has written a width of the compact view before the DPI. It is ignored.

Method Application.RestoreSize, uses xbx xdi xsi
  local cText[48]:CHR, dValues[4]:DWORD, dDpi:DWORD

  SetObject xsi
  mov xbx, $invoke(TouchKey, $OfsCStr("WindowMaximized"))
  invoke GetPrivateProfileInt, offset szSettings, xbx, 0, addr [xsi].cIniFile
  .if eax == 1
    mov [xsi].dMaxView, TRUE                            ;See Init and SetCompact
  .endif
  mov xbx, $invoke(TouchKey, $OfsCStr("WindowSize"))
  invoke GetPrivateProfileString, offset szSettings, xbx, $OfsCStr(""), \
                                  addr cText, lengthof(cText), addr [xsi].cIniFile
  lea xdi, cText
  xor ebx, ebx
  .while ebx < 4
    lea xax, dValues[sizeof(DWORD)*xbx]
    invoke PosValue, xdi, xax
    .if xax == NULL || dValues[sizeof(DWORD)*xbx] == 0 || dValues[sizeof(DWORD)*xbx] > MAX_WND_SIZE
      ExitMethod
    .endif
    mov xdi, xax
    inc ebx
    .break .if ebx == 3 && CHR ptr [xdi] == 0
    .if ebx < 4
      .if CHR ptr [xdi] != ","
        ExitMethod
      .endif
      add xdi, sizeof(CHR)
    .elseif CHR ptr [xdi] != 0
      ExitMethod
    .endif
  .endw
  mov eax, dValues[sizeof(DWORD)*xbx - sizeof(DWORD)]
  mov dDpi, eax
  .if eax >= 48 && eax <= 960
    m2m [xsi].SizeFull.x, dValues[0*sizeof(DWORD)], eax
    m2m [xsi].SizeFull.y, dValues[1*sizeof(DWORD)], eax
    m2m [xsi].dSizeDpi, dDpi, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RestorePos
; Purpose:    Move the hidden window to the position of the last session, but always completely into
;             the work area of the nearest monitor.
; Arguments:  None.
; Return:     Nothing. Without a valid position the window stays where it is.

Method Application.RestorePos, uses xbx xdi xsi
  local Rct:RECT, Info:MONITORINFO, cText[32]:CHR, sdX:SDWORD, sdY:SDWORD, sdSavedY:SDWORD, sdOther:SDWORD
  local pOther:PSTRING

  SetObject xsi
  ;An older version had an own position for the touch mode. The mode that was active counts
  m2m pOther, $OfsCStr("TouchWindowOtherTop"), xax
  mov cText[0], 0
  .if [xsi].dTouch != FALSE
    invoke GetPrivateProfileString, offset szSettings, $OfsCStr("TouchWindowPos"), $OfsCStr(""), \
                                    addr cText, lengthof(cText), addr [xsi].cIniFile
  .endif
  .if cText[0] == 0
    m2m pOther, $OfsCStr("WindowOtherTop"), xax
    invoke GetPrivateProfileString, offset szSettings, $OfsCStr("WindowPos"), $OfsCStr(""), \
                                    addr cText, lengthof(cText), addr [xsi].cIniFile
  .endif
  invoke PosValue, addr cText, addr sdX
  .if xax == NULL || CHR ptr [xax] != ","
    ExitMethod
  .endif
  lea xcx, [xax + sizeof(CHR)]
  invoke PosValue, xcx, addr sdY
  .if xax == NULL || CHR ptr [xax] != 0
    ExitMethod
  .endif
  m2m sdSavedY, sdY, eax

  invoke GetWindowRect, [xsi].hWnd, addr Rct
  mov ebx, Rct.right
  sub ebx, Rct.left                                     ;ebx = width
  mov edi, Rct.bottom
  sub edi, Rct.top                                      ;edi = height
  mov eax, sdX
  mov Rct.left, eax
  add eax, ebx
  mov Rct.right, eax
  mov eax, sdY
  mov Rct.top, eax
  add eax, edi
  mov Rct.bottom, eax
  invoke MonitorFromRect, addr Rct, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  mov Info.cbSize, sizeof(Info)
  invoke GetMonitorInfo, xcx, addr Info
  .if eax == FALSE
    ExitMethod
  .endif

  mov eax, Info.rcWork.right
  sub eax, ebx
  .if SDWORD ptr eax < sdX
    mov sdX, eax
  .endif
  mov eax, Info.rcWork.left
  .if SDWORD ptr eax > sdX
    mov sdX, eax
  .endif
  mov eax, Info.rcWork.bottom
  sub eax, edi
  .if SDWORD ptr eax < sdY
    mov sdY, eax
  .endif
  mov eax, Info.rcWork.top
  .if SDWORD ptr eax > sdY
    mov sdY, eax
  .endif
  invoke SetWindowPos, [xsi].hWnd, 0, sdX, sdY, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  mov [xsi].dFitLater, TRUE                             ;This monitor may have an other DPI or height
  OCall xsi.Layout

  ;The top in the other view, if it is different
  invoke GetPrivateProfileString, offset szSettings, pOther, $OfsCStr(""), \
                                  addr cText, lengthof(cText), addr [xsi].cIniFile
  invoke PosValue, addr cText, addr sdOther
  .if xax != NULL && CHR ptr [xax] == 0
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov eax, sdOther
    mov ecx, Rct.top
    .if ecx == sdSavedY && SDWORD ptr eax > Info.rcMonitor.top && SDWORD ptr eax < Info.rcWork.bottom
      mov [xsi].sdFoldFull, ecx
      mov [xsi].sdFoldCompact, eax
      .if [xsi].dCompact != FALSE
        mov [xsi].sdFoldFull, eax
        mov [xsi].sdFoldCompact, ecx
      .endif
      m2m [xsi].sdFoldX, Rct.left, eax
      mov [xsi].dFold, TRUE
      mov [xsi].dFoldFit, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  PosClamp
; Purpose:    Move one edge of the window as far as needed into the work area.
; Arguments:  Arg1: Left or top edge.
;             Arg2: Width or height.
;             Arg3: Begin of the work area.
;             Arg4: End of the work area.
; Return:     eax = New edge.

PosClamp proc sdPos:SDWORD, dSize:DWORD, sdLow:SDWORD, sdHigh:SDWORD
  mov eax, sdHigh
  sub eax, dSize
  .if SDWORD ptr eax > sdPos
    mov eax, sdPos
  .endif
  .if SDWORD ptr eax < sdLow
    mov eax, sdLow
  .endif
  ret
PosClamp endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.PosAway
; Purpose:    The mode changes between mouse and touch: find the place that the window shall have. That
;             is the present one. If PosBack had to move the window and the user has not moved it since,
;             it is the place before, so the window does not wander when the mode changes several times.
;             The tops of the compact and the full view can be different, see LayoutFold.
; Arguments:  None.
; Return:     Nothing.

Method Application.PosAway, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  mov [xsi].hPosMon, $invoke(MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST)
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  mov ebx, [xsi].dCompact                               ;xbx = index of this view, xdi = the other one
  mov edi, ebx
  xor edi, 1
  mov eax, Rct.left
  mov ecx, Rct.top
  .if eax != [xsi].sdFoldX || ecx != [xsi].sdFoldFull[sizeof(SDWORD)*xbx]
    mov [xsi].dFold, FALSE
  .endif
  .if [xsi].dFold == FALSE                              ;Both views have the same top
    mov [xsi].sdFoldFull[sizeof(SDWORD)*xdi], ecx
  .endif
  mov edx, [xsi].sdNowX
  .if eax == edx
    mov eax, [xsi].sdWantX
    .if ecx == [xsi].sdNowFull[sizeof(SDWORD)*xbx]
      mov ecx, [xsi].sdWantFull[sizeof(SDWORD)*xbx]
    .endif
    mov edx, [xsi].sdFoldFull[sizeof(SDWORD)*xdi]
    .if [xsi].dFold != FALSE && edx == [xsi].sdNowFull[sizeof(SDWORD)*xdi]
      mov edx, [xsi].sdWantFull[sizeof(SDWORD)*xdi]
    .endif
  .else
    mov edx, [xsi].sdFoldFull[sizeof(SDWORD)*xdi]
  .endif
  .if [xsi].dFold == FALSE
    mov edx, ecx
  .endif
  mov [xsi].sdWantX, eax
  mov [xsi].sdWantFull[sizeof(SDWORD)*xbx], ecx
  mov [xsi].sdWantFull[sizeof(SDWORD)*xdi], edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PosBack
; Purpose:    The mode has changed and the window has its new size: put it at the place that PosAway has
;             found, but completely into the work area of the same monitor.
; Arguments:  None.
; Return:     Nothing.

Method Application.PosBack, uses xbx xdi xsi
  local Rct:RECT, Info:MONITORINFO, sdX:SDWORD, dSize:DWORD

  SetObject xsi
  mov ebx, [xsi].dCompact
  mov Info.cbSize, sizeof(Info)
  invoke GetMonitorInfo, [xsi].hPosMon, addr Info
  .if eax != FALSE
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov eax, Rct.right
    sub eax, Rct.left
    mov dSize, eax
    mov sdX, $32($invoke(PosClamp, [xsi].sdWantX, dSize, Info.rcWork.left, Info.rcWork.right))
    mov eax, Rct.bottom
    sub eax, Rct.top
    mov dSize, eax
    invoke PosClamp, [xsi].sdWantFull[sizeof(SDWORD)*xbx], dSize, Info.rcWork.top, Info.rcWork.bottom
    mov edi, eax
    invoke SetWindowPos, [xsi].hWnd, 0, sdX, edi, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
    mov [xsi].dFitLater, TRUE                           ;As in RestorePos
    OCall xsi.Layout
  .endif

  invoke GetWindowRect, [xsi].hWnd, addr Rct
  mov edi, ebx
  xor edi, 1
  mov eax, Rct.left
  mov [xsi].sdNowX, eax
  mov [xsi].sdFoldX, eax
  mov eax, Rct.top
  mov [xsi].sdNowFull[sizeof(SDWORD)*xbx], eax
  mov [xsi].sdFoldFull[sizeof(SDWORD)*xbx], eax
  .if [xsi].dFold != FALSE
    mov eax, [xsi].sdWantFull[sizeof(SDWORD)*xdi]        ;LayoutFold moves it into the work area
    mov [xsi].dFoldFit, TRUE
  .endif
  mov [xsi].sdNowFull[sizeof(SDWORD)*xdi], eax
  mov [xsi].sdFoldFull[sizeof(SDWORD)*xdi], eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SavePos
; Purpose:    Write position and size of the normal window to Radio.ini.
; Arguments:  None.
; Return:     Nothing.

Method Application.SavePos, uses xbx xsi
  local WP:WINDOWPLACEMENT, Rct:RECT, Info:MONITORINFO, cText[64]:CHR

  SetObject xsi
  invoke wsprintf, addr cText, $OfsCStr("%u,%u,%u"), [xsi].SizeFull.x, [xsi].SizeFull.y, [xsi].dSizeDpi
  mov xbx, $invoke(TouchKey, $OfsCStr("WindowSize"))
  invoke WritePrivateProfileString, offset szSettings, xbx, addr cText, \
                                    addr [xsi].cIniFile
  mov xbx, $invoke(TouchKey, $OfsCStr("WindowMaximized"))
  OCall xsi.WriteSetting, xbx, [xsi].dMaxView
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    invoke IsZoomed, [xsi].hWnd
  .endif
  .if eax == FALSE
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    .if eax == FALSE
      ExitMethod
    .endif
  .else
    mov WP.length_, sizeof(WP)
    invoke GetWindowPlacement, [xsi].hWnd, addr WP
    .if eax == FALSE
      ExitMethod
    .endif
    s2s Rct, WP.rcNormalPosition, xax, xcx, xdx, xmm0, xmm1
    invoke MonitorFromRect, addr Rct, MONITOR_DEFAULTTONEAREST
    mov xcx, xax
    mov Info.cbSize, sizeof(Info)
    invoke GetMonitorInfo, xcx, addr Info
    .if eax != FALSE                                    ;Workspace => screen coordinates
      mov eax, Info.rcWork.left
      sub eax, Info.rcMonitor.left
      add Rct.left, eax
      mov eax, Info.rcWork.top
      sub eax, Info.rcMonitor.top
      add Rct.top, eax
    .endif
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%d,%d"), Rct.left, Rct.top
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("WindowPos"), addr cText, \
                                    addr [xsi].cIniFile
  xor ebx, ebx                                          ;xbx -> Text, NULL = remove the key
  mov eax, Rct.left
  .if [xsi].dFold != FALSE && eax == [xsi].sdFoldX
    mov eax, Rct.top
    mov ecx, [xsi].sdFoldFull                           ;ecx = top in this view, edx = in the other one
    mov edx, [xsi].sdFoldCompact
    .if [xsi].dCompact != FALSE
      xchg ecx, edx
    .endif
    .if eax == ecx && ecx != edx
      invoke wsprintf, addr cText, $OfsCStr("%d"), edx
      lea xbx, cText
    .endif
  .endif
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("WindowOtherTop"), xbx, addr [xsi].cIniFile
  ;Keys of an older version, see RestorePos
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("TouchWindowPos"), NULL, addr [xsi].cIniFile
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("TouchWindowOtherTop"), NULL, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.AlignVolume
; Purpose:    Put the volume slider at the height of its texts. Windows draws the thumb not in the
;             middle of the control, and its size depends on the DPI.
; Arguments:  None.
; Return:     Nothing.

Method Application.AlignVolume, uses xbx xdi xsi
  local Rct:RECT, Thumb:RECT

  SetObject xsi
  .if [xsi].dTouch != FALSE                             ;SliderProc draws it in the middle
    ExitMethod
  .endif
  mov xdi, $invoke(GetDlgItem, [xsi].hWnd, IDC_VOLUME)
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_TXT_VOLUME)
  invoke GetWindowRect, xbx, addr Rct
  mov ebx, Rct.top
  add ebx, Rct.bottom                                   ;ebx = twice the middle of the text
  invoke SendMessage, xdi, TBM_GETTHUMBRECT, 0, addr Thumb
  invoke MapWindowPoints, xdi, HWND_DESKTOP, addr Thumb, 2
  sub ebx, Thumb.top
  sub ebx, Thumb.bottom
  sar ebx, 1                                            ;ebx = distance to go down
  invoke GetWindowRect, xdi, addr Rct
  invoke MapWindowPoints, HWND_DESKTOP, [xsi].hWnd, addr Rct, 2
  add ebx, Rct.top
  invoke SetWindowPos, xdi, 0, Rct.left, ebx, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOREDRAW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetIcons
; Purpose:    Load both icons in the size for the DPI of the window and release the old ones.
; Arguments:  None.
; Return:     Nothing.

Method Application.SetIcons, uses xbx xdi xsi
  local hBig:HICON, hSmall:HICON

  SetObject xsi
  m2z hBig
  m2z hSmall
  mov ebx, $32($invoke(DpiGetSystemMetric, SM_CXICON, [xsi].dDpi))
  invoke LoadIconWithScaleDown, hInstance, $OfsCStrW("ICON_APP"), ebx, ebx, addr hBig
  mov ebx, $32($invoke(DpiGetSystemMetric, SM_CXSMICON, [xsi].dDpi))
  invoke LoadIconWithScaleDown, hInstance, $OfsCStrW("ICON_APP"), ebx, ebx, addr hSmall
  .if hBig != 0 && hSmall != 0
    invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_BIG, hBig
    invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_SMALL, hSmall
    mov xdi, [xsi].hIconBig
    mov xbx, [xsi].hIconSmall
    m2m [xsi].hIconBig, hBig, xcx
    m2m [xsi].hIconSmall, hSmall, xcx
  .else
    mov xdi, hBig                                       ;Keep the old ones
    mov xbx, hSmall
  .endif
  .if xdi != 0
    invoke DestroyIcon, xdi
  .endif
  .if xbx != 0
    invoke DestroyIcon, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnDisplayChange, OnEnterSizeMove, OnExitSizeMove, OnSettingChange, OnSize
; Purpose:    Event procedures: adapt the window when it was moved, or when the monitor, its resolution
;             or the taskbar has changed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnDisplayChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dFold, FALSE
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method Application.OnEnterSizeMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dMoving, TRUE
  xor eax, eax
MethodEnd

Method Application.OnExitSizeMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dMoving, FALSE
  OCall xsi.Layout
  xor eax, eax
MethodEnd

Method Application.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == SPI_SETWORKAREA
    mov [xsi].dFold, FALSE
    invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  .endif
  ACall xsi.OnSettingChange, wParam, lParam
MethodEnd

Method Application.OnSize, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dSizing == 0 && wParam != SIZE_MINIMIZED
    .if wParam == SIZE_RESTORED && [xsi].dFitLater != FALSE  ;Changed while it was minimized or maximized
      invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
    .endif
    .if [xsi].pDynamicLayout != NULL && [xsi].dDpi != 0  ;Otherwise Layout comes later
      mov eax, DWORD ptr lParam
      movzx ebx, ax                                     ;ebx, edi = width, height
      shr eax, 16
      mov edi, eax
      .if wParam == SIZE_RESTORED
        .if [xsi].dCompact == FALSE
          mov [xsi].dMaxView, FALSE
        .endif
        .if [xsi].dFitLater == FALSE                    ;Remember the size that the user has set
          .if [xsi].dCompact == FALSE
            mov [xsi].SizeFull.x, ebx
            mov [xsi].SizeFull.y, edi
            m2m [xsi].dSizeDpi, [xsi].dDpi, eax
          .else                                         ;The height of the full view stays
            mov [xsi].SizeFull.x, ebx
            mov [xsi].SizeFull.y, $32($invoke(MulDiv, [xsi].SizeFull.y, [xsi].dDpi, [xsi].dSizeDpi))
            m2m [xsi].dSizeDpi, [xsi].dDpi, eax
          .endif
        .endif
      .elseif wParam == SIZE_MAXIMIZED
        mov [xsi].dMaxView, TRUE
      .endif
      OCall xsi.LayoutMove, DWORD ptr wParam, ebx, edi
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnGetMinMaxInfo
; Purpose:    Event procedure for WM_GETMINMAXINFO: the Dynamic Layout knows the limits.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnGetMinMaxInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke IsIconic, [xsi].hWnd                           ;Minimized: the frame has an other size
  .if eax == FALSE
    ACall xsi.OnGetMinMaxInfo, wParam, lParam
    .if [xsi].dFrameCy != 0 && [xsi].dDpi != 0          ;Window measures the frame, but it is a small one
      mov xbx, lParam                                   ;  when Windows restores the minimized window
      mov eax, [xsi].Dynamic.Header.MinSize.x
      add eax, [xsi].dFrameCx
      mov [xbx].MINMAXINFO.ptMinTrackSize.x, eax
      mov eax, [xsi].Dynamic.Header.MinSize.y
      add eax, [xsi].dFrameCy
      mov [xbx].MINMAXINFO.ptMinTrackSize.y, eax
      .if [xsi].dCompact != FALSE
        mov [xbx].MINMAXINFO.ptMaxTrackSize.y, eax
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd
