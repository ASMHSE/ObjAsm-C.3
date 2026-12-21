; ==================================================================================================
; Title:      ChartSetup.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of ChartSetup objects.
; Notes:      Version C.1.0, August 2021
;               - Initial release.
;             Version C.1.1, December 2026
;               - One "Series" tab with a combobox instead of one tab per series. The dialog grows
;                 by the height of the combobox strip, the resources remain unchanged.
;               - One such tab per series type ("Bars", "XY"), named by ChartTabSeries.pTabTitle.
;             Version C.1.2, December 2026
;               - The tab icons are scaled to the DPI of the chart.
; ==================================================================================================



; ==================================================================================================
;    ChartSetup implementation
; ==================================================================================================

STSTYLE   equ   WS_CHILD or WS_VISIBLE or WS_TABSTOP or TCS_TABS or TCS_HOTTRACK

.const
ChartSetupTabCtrl DEF_TABCONTROL {100, STSTYLE, WS_EX_CONTROLPARENT, NULL, {<4,3,268,200>}}

IDD_CHT_SETUP               equ   5000
IDC_CHT_SETUP_BTN_PREVIEW   equ   5001

;Position and size of the Series tab page in DLUs, without the strip of the combobox
ChtSeriesHostPos    RECT  {1, 13, 265, 185}
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtWndGrow
; Purpose:    Increase the height of a window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Additional height in pixel.
; Return:     Nothing.

ChtWndGrow proc hWnd:HWND, dHeight:DWORD
  local WndRect:RECT

  invoke GetWindowRect, hWnd, addr WndRect
  mov eax, WndRect.left
  sub WndRect.right, eax
  mov eax, dHeight
  sub eax, WndRect.top
  add WndRect.bottom, eax
  invoke SetWindowPos, hWnd, 0, 0, 0, WndRect.right, WndRect.bottom,                        SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  ret
ChtWndGrow endp

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method ChartSetup.CtlsGet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pOwner
  ACall xsi.CtlsGet
  .ifBitSet [xdi].$Obj(ChartWnd).dFlags, CHT_WND_SHOW_GENERAL_TAB
    OCall [xsi].TabGeneral::ChartTabGeneral.CtlsGet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleX.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleX::ChartTabScale.CtlsGet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY1::ChartTabScale.CtlsGet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY2.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY2::ChartTabScale.CtlsGet
  .endif
  .ColForEach [xsi].TabSeriesColl, ebx
    OCall xax::ChartTabSeries.CtlsGet
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.CtlsSet
; Purpose:    Set the controls of the setup dialog.
; Arguments:  None.
; Return:     eax = this procedure should return TRUE to direct Windows to set the keyboard focus to
;                   the control specified by hwndFocus. Otherwise, it should return FALSE to prevent
;                   Windows from setting the default keyboard focus.

Method ChartSetup.CtlsSet, uses xbx xdi xsi
  SetObject xsi
  ACall xsi.CtlsSet
  mov xdi, [xsi].pOwner
  .ifBitSet [xdi].$Obj(ChartWnd).dFlags, CHT_WND_SHOW_GENERAL_TAB
    OCall [xsi].TabGeneral::ChartTabGeneral.CtlsSet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleX.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleX::ChartTabScale.CtlsSet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY1::ChartTabScale.CtlsSet
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY2.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY2::ChartTabScale.CtlsSet
  .endif
  .ColForEach [xsi].TabSeriesColl, ebx
    OCall xax::ChartTabSeries.CtlsSet
  .ColNext
  .ColForEach [xsi].TabHostColl, ebx
    OCall xax::ChartTabSeriesHost.CtlsSet
  .ColNext
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.Done
; Purpose:    Finalize the ChartSetup object.
; Arguments:  None.
; Return:     Nothing.

Method ChartSetup.Done, uses xsi
  SetObject xsi
  OCall [xsi].IconImageList::MaskedImageList.Done
  OCall [xsi].TabGeneral::ChartTabGeneral.Done
  OCall [xsi].TabScaleX::ChartTabScale.Done
  OCall [xsi].TabScaleY1::ChartTabScale.Done
  OCall [xsi].TabScaleY2::ChartTabScale.Done
  OCall [xsi].TabSeriesColl::Collection.Done          ;Disposes the series pages
  OCall [xsi].TabHostColl::Collection.Done            ;Disposes the hosts
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.Init
; Purpose:    Initialaize a ChartSetup object.
; Arguments:  Arg1: -> Owner object (ChartWnd).
;             Arg2: -> Parent window HANDLE.
;             Arg3: ID of the selected chart element.
; Return:     Nothing.

Method ChartSetup.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, sdSelElementID:DWORD
  local dIconSize:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_CHT_SETUP
  m2m [xsi].sdSelElementID, sdSelElementID, eax

  ;Tab icons: 16x16 at 96 DPI, scaled to the DPI of the chart
  mov xax, pOwner
  ChtDpiScale 16, xax
  mov dIconSize, eax
  lea xbx, [xsi].IconImageList
  OCall xbx::MaskedImageList.Init, xsi, dIconSize, dIconSize, 10
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SETUP")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SCALEX")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SCALEY1")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SCALEY2")

  OCall [xsi].TabSeriesColl::Collection.Init, xsi, 2, 1, COL_MAX_CAPACITY
  OCall [xsi].TabHostColl::Collection.Init, xsi, 2, 1, COL_MAX_CAPACITY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartSetup.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == IDOK
    ;Set current values and exit
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, wParam
    OCall [xsi].pOwner::ChartWnd.Refresh

  .elseif wParam == IDCANCEL
    ;Restore previous values and exit
    OCall xsi.Restore
    OCall xsi.DestroyDialog, wParam
    OCall [xsi].pOwner::ChartWnd.Refresh

  .elseif wParam == IDC_CHT_SETUP_BTN_PREVIEW
    ;Set current values and exit
    OCall xsi.CtlsGet
    OCall xsi.CtlsSet                                   ;In case of an invalid setting
    OCall [xsi].pOwner::ChartWnd.Refresh
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method ChartSetup.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, DWLP_USER, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method ChartSetup.OnInitDialog, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local CtrlSetup:DEF_TABCONTROL, HostPos:RECT, CtrlRect:RECT, dGrow:DWORD
  local pSeries:$ObjPtr(ChartSeries), pSeriesTab:$ObjPtr(ChartTabSeries)
  local pIconImageList:$ObjPtr(MaskedImageList), pHost:$ObjPtr(ChartTabSeriesHost)
  local pTitle:PSTRING, hHostWnd:HWND

  SetObject xsi
  mov xdi, [xsi].pOwner
  mov [xsi].dSelTabIndex, 0
  mov [xsi].hSelTabWnd, 0
  mov [xsi].dTabCount, 0
  invoke MemClone, addr CtrlSetup, offset ChartSetupTabCtrl, sizeof DEF_TABCONTROL
  invoke MapDialogRect, [xsi].hWnd, addr CtrlSetup.sdPosX

  ;The Series tab needs additional room for the combobox => move the buttons down
  mov dGrow, 0
  .ColForEach [xdi].$Obj(ChartWnd).Data, ebx
    .ifBitSet [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_SHOW_TAB
      mov HostPos.left, 0
      mov HostPos.top, 0
      mov HostPos.right, 0
      mov HostPos.bottom, CHT_SERIES_HOST_STRIP
      invoke MapDialogRect, [xsi].hWnd, addr HostPos
      m2m dGrow, HostPos.bottom, eax
      .break
    .endif
  .ColNext
  .if dGrow != 0
    mov eax, dGrow
    add CtrlSetup.dHeight, eax
    invoke ChtWndGrow, [xsi].hWnd, dGrow
    mov xbx, $invoke(GetWindow, [xsi].hWnd, GW_CHILD)
    .while xbx != 0
      invoke GetWindowRect, xbx, addr CtrlRect
      invoke MapWindowPoints, 0, [xsi].hWnd, addr CtrlRect, 2
      mov eax, CtrlRect.top
      add eax, dGrow
      invoke SetWindowPos, xbx, 0, CtrlRect.left, eax, 0, 0, \
                           SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
      mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
    .endw
  .endif
  lea xbx, [xsi].TabControl
  OCall xbx::TabCtrl.Init, xsi, [xsi].hWnd, addr [xsi].IconImageList, addr CtrlSetup

  .ifBitSet [xdi].$Obj(ChartWnd).dFlags, CHT_WND_SHOW_GENERAL_TAB
    OCall [xsi].TabGeneral::ChartTabGeneral.Init, xbx, [xsi].pOwner
    OCall [xsi].TabGeneral::ChartTabGeneral.Show
    invoke ChtWndGrow, [xsi].TabGeneral.hWnd, dGrow
    invoke ShowWindow, [xsi].TabGeneral.hWnd, SW_HIDE
    OCall [xsi].TabControl::TabCtrl.Insert, [xsi].dTabCount, [xsi].TabGeneral.hWnd, \
                                            $OfsCStr("General"), 0
    .if [xsi].sdSelElementID == CHT_ID_NONE || [xsi].sdSelElementID == CHT_ID_PLOT
      mov [xsi].dSelTabIndex, eax
      m2m [xsi].hSelTabWnd, [xsi].TabGeneral.hWnd, ecx
    .endif
    .if eax != -1
      inc [xsi].dTabCount
    .endif
  .endif

  .ifBitSet [xdi].$Obj(ChartWnd).ScaleX.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleX::ChartTabScale.Init, xbx, addr [xdi].$Obj(ChartWnd).ScaleX
    OCall [xsi].TabScaleX::ChartTabScale.Show
    invoke ChtWndGrow, [xsi].TabScaleX.hWnd, dGrow
    invoke ShowWindow, [xsi].TabScaleX.hWnd, SW_HIDE
    OCall [xsi].TabControl::TabCtrl.Insert, [xsi].dTabCount, [xsi].TabScaleX.hWnd, \
                                            $OfsCStr("X"), 1
    .if [xsi].sdSelElementID == CHT_ID_SCALEX
      mov [xsi].dSelTabIndex, eax
      m2m [xsi].hSelTabWnd, [xsi].TabScaleX.hWnd, ecx
    .endif
    .if eax != -1
      inc [xsi].dTabCount
    .endif
  .endif

  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY1::ChartTabScale.Init, xbx, addr [xdi].$Obj(ChartWnd).ScaleY1
    OCall [xsi].TabScaleY1::ChartTabScale.Show
    invoke ChtWndGrow, [xsi].TabScaleY1.hWnd, dGrow
    invoke ShowWindow, [xsi].TabScaleY1.hWnd, SW_HIDE
    OCall [xsi].TabControl::TabCtrl.Insert, [xsi].dTabCount, [xsi].TabScaleY1.hWnd, \
                                            $OfsCStr("Y1"), 2
    .if [xsi].sdSelElementID == CHT_ID_SCALEY1
      mov [xsi].dSelTabIndex, eax
      m2m [xsi].hSelTabWnd, [xsi].TabScaleY1.hWnd, ecx
    .endif
    .if eax != -1
      inc [xsi].dTabCount
    .endif
  .endif

  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY2.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY2::ChartTabScale.Init, xbx, addr [xdi].$Obj(ChartWnd).ScaleY2
    OCall [xsi].TabScaleY2::ChartTabScale.Show
    invoke ChtWndGrow, [xsi].TabScaleY2.hWnd, dGrow
    invoke ShowWindow, [xsi].TabScaleY2.hWnd, SW_HIDE
    OCall [xsi].TabControl::TabCtrl.Insert, [xsi].dTabCount, [xsi].TabScaleY2.hWnd, \
                                            $OfsCStr("Y2"), 3
    .if [xsi].sdSelElementID == CHT_ID_SCALEY2
      mov [xsi].dSelTabIndex, eax
      m2m [xsi].hSelTabWnd, [xsi].TabScaleY2.hWnd, ecx
    .endif
    .if eax != -1
      inc [xsi].dTabCount
    .endif
  .endif

  mov xcx, [xsi].pOwner
  lea xdi, [xcx].$Obj(ChartWnd).Data
  lea xax, [xsi].IconImageList
  mov pIconImageList, xax
  .ColForEach [xdi], ebx
    .ifBitSet [xax].$Obj(ChartSeries).dFlags, CHT_SERIES_SHOW_TAB
      mov pSeries, xax
      ;Create the page object. Its window is created by Show, once its host is known.
      OCall pSeries::ChartSeries.GetSetupDialogTab, [xsi].TabControl.hWnd, pIconImageList
      mov pSeriesTab, xax
      .if [xax].$Obj(ChartTabSeries).pTabTitle == NULL
        mov xcx, $OfsCStr("Series")
        mov [xax].$Obj(ChartTabSeries).pTabTitle, xcx
      .endif
      m2m pTitle, [xax].$Obj(ChartTabSeries).pTabTitle, xcx

      ;Find the host of this series type
      mov pHost, NULL
      .ColForEach [xsi].TabHostColl
        mov xcx, pTitle
        .if [xax].$Obj(ChartTabSeriesHost).pTitle == xcx
          mov pHost, xax
          .break
        .endif
      .ColNext

      ;None yet => create a new tab for this series type
      .if pHost == NULL
        mov pHost, $New(ChartTabSeriesHost)
        OCall pHost::ChartTabSeriesHost.Init, addr [xsi].TabControl, xsi
        mov xax, pHost
        m2m [xax].$Obj(ChartTabSeriesHost).pTitle, pTitle, xcx
        OCall pHost::ChartTabSeriesHost.Show
        OCall [xsi].TabHostColl::Collection.Insert, pHost
        invoke MemClone, addr HostPos, offset ChtSeriesHostPos, sizeof(RECT)
        invoke MapDialogRect, [xsi].hWnd, addr HostPos
        ;Host HWND in a local, so no call argument depends on xcx (rcx carries the 1st argument)
        mov xcx, pHost
        m2m hHostWnd, [xcx].$Obj(ChartTabSeriesHost).hWnd, xax
        mov eax, HostPos.bottom
        add eax, dGrow
        invoke MoveWindow, hHostWnd, HostPos.left, HostPos.top, HostPos.right, eax, FALSE
        ;Dialog.OnInitDialog shows the window (WndFadeIn) => hide it like the other tab pages.
        ;Otherwise all hosts stay visible and the first one covers the others.
        invoke ShowWindow, hHostWnd, SW_HIDE
        OCall [xsi].TabControl::TabCtrl.Insert, [xsi].dTabCount, hHostWnd, pTitle, 0
        .if eax != -1
          mov xcx, pHost
          mov [xcx].$Obj(ChartTabSeriesHost).dTabIndex, eax
          inc [xsi].dTabCount
        .endif
      .endif

      ;Create the page window as child of the host
      mov xcx, pSeriesTab
      mov xax, pHost
      m2m [xcx].$Obj(ChartTabSeries).hParent, [xax].$Obj(ChartTabSeriesHost).hWnd, xdx
      OCall pSeriesTab::ChartTabSeries.Show
      OCall pHost::ChartTabSeriesHost.AddPage, pSeriesTab
      .if [xsi].sdSelElementID == ebx
        mov xax, pHost
        m2m [xax].$Obj(ChartTabSeriesHost).pPage, pSeriesTab, xcx
        m2m [xsi].dSelTabIndex, [xax].$Obj(ChartTabSeriesHost).dTabIndex, ecx
        m2m [xsi].hSelTabWnd, [xax].$Obj(ChartTabSeriesHost).hWnd, xcx
      .endif
    .endif
  .ColNext

  .if [xsi].dTabCount != 0
    invoke SendMessage, [xsi].TabControl.hWnd, TCM_SETCURSEL, [xsi].dSelTabIndex, 0
    invoke ShowWindow, [xsi].hSelTabWnd, SW_SHOWDEFAULT
  .endif

  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartSetup.Restore
; Purpose:    Restore original values.
; Arguments:  None.
; Return:     Nothing.

Method ChartSetup.Restore, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pOwner
  .ifBitSet [xdi].$Obj(ChartWnd).dFlags, CHT_WND_SHOW_GENERAL_TAB
    OCall [xsi].TabGeneral::ChartTabGeneral.Restore
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleX.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleX::ChartTabScale.Restore
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY1::ChartTabScale.Restore
  .endif
  .ifBitSet [xdi].$Obj(ChartWnd).ScaleY2.dFlags, CHT_SCALE_SHOW_TAB
    OCall [xsi].TabScaleY2::ChartTabScale.Restore
  .endif
  .ColForEach [xsi].TabSeriesColl, ebx
    OCall xax::ChartTabSeries.Restore
  .ColNext
MethodEnd
