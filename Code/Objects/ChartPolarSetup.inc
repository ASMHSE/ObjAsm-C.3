; ==================================================================================================
; Title:      ChartPolarSetup.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of the ChartPolarWnd setup dialog.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - ChartPolarSetup owns 4 tabs: Plot, Angle, Radius and Series. The last one edits all
;                 series of the chart, one at a time.
;               - The tabs only write to the chart in CtlsGet (OK and Preview buttons). Cancel
;                 restores the values saved by BackupCreate.
;               - The application needs the resources of ChartPolarSetupDlg.rc and the icons
;                 ICON_SETUP, ICON_POLAR_ANGLE, ICON_POLAR_RADIUS and ICON_SERIESXY.
; ==================================================================================================



IDD_CHT_POL_SETUP               equ   5500
IDC_CHT_POL_PREVIEW_BTN         equ   5501

IDD_CHT_POL_PLOT_TAB            equ   5510
IDC_CHT_POL_COLOR_BTN           equ   5511              ;6 buttons, same order as CHT_COLOR_CONFIG
IDC_CHT_POL_SMOOTH_CHK          equ   5520
IDC_CHT_POL_COLORS_CHK          equ   5521
IDC_CHT_POL_TIPS_CHK            equ   5522
IDC_CHT_POL_ROTATE_CHK          equ   5523
IDC_CHT_POL_ZOOM_CHK            equ   5524

IDD_CHT_POL_ANGLE_TAB           equ   5530
IDC_CHT_POL_ZERO_CBO            equ   5531
IDC_CHT_POL_ZERO_EDT            equ   5532
IDC_CHT_POL_ROT_EDT             equ   5533
IDC_CHT_POL_ROT_BTN             equ   5534
IDC_CHT_POL_CCW_RDO             equ   5535
IDC_CHT_POL_CW_RDO              equ   5536
IDC_CHT_POL_DEG_RDO             equ   5537
IDC_CHT_POL_RAD_RDO             equ   5538
IDC_CHT_POL_SECTOR_CBO          equ   5539
IDC_CHT_POL_SPLIT_CBO           equ   5540
IDC_CHT_POL_ANGLE_SHOW          equ   5541              ;6 controls, see CHT_POL_SHOW_xxx

IDD_CHT_POL_RADIUS_TAB          equ   5560
IDC_CHT_POL_CENTER_CHK          equ   5561              ;Checkboxes are followed by their edit control
IDC_CHT_POL_CENTER_EDT          equ   5562
IDC_CHT_POL_OUTER_CHK           equ   5563
IDC_CHT_POL_OUTER_EDT           equ   5564
IDC_CHT_POL_STEP_CHK            equ   5565
IDC_CHT_POL_STEP_EDT            equ   5566
IDC_CHT_POL_RING_SPLIT_CBO      equ   5567
IDC_CHT_POL_RADIUS_SHOW         equ   5571              ;6 controls, see CHT_POL_SHOW_xxx

IDD_CHT_POL_SERIES_TAB          equ   5580
IDC_CHT_POL_SERIES_CBO          equ   5581
IDC_CHT_POL_NAME_EDT            equ   5582
IDC_CHT_POL_DESC_EDT            equ   5583
IDC_CHT_POL_LINE_CHK            equ   5584
IDC_CHT_POL_CLOSED_CHK          equ   5585
IDC_CHT_POL_LINE_COLOR_BTN      equ   5586
IDC_CHT_POL_LINE_WIDTH_EDT      equ   5587
IDC_CHT_POL_LINE_WIDTH_UDN      equ   5588
IDC_CHT_POL_LINE_STYLE_CBO      equ   5589
IDC_CHT_POL_MARK_CHK            equ   5590
IDC_CHT_POL_MARK_FILL_BTN       equ   5591
IDC_CHT_POL_MARK_BORDER_BTN     equ   5592
IDC_CHT_POL_MARK_SIZE_EDT       equ   5593
IDC_CHT_POL_MARK_SIZE_UDN       equ   5594
IDC_CHT_POL_MARK_SHAPE_CBO      equ   5595
IDC_CHT_POL_MARK_WIDTH_EDT      equ   5596
IDC_CHT_POL_MARK_WIDTH_UDN      equ   5597

;Control offsets relative to IDC_CHT_POL_ANGLE_SHOW and IDC_CHT_POL_RADIUS_SHOW
CHT_POL_SHOW_MJR                equ   0
CHT_POL_SHOW_MNR                equ   1
CHT_POL_SHOW_LABEL              equ   2
CHT_POL_SHOW_TITLE              equ   3
CHT_POL_SHOW_DESC               equ   4
CHT_POL_SHOW_UNIT               equ   5

CHT_POL_COLOR_COUNT             equ   sizeof(CHT_COLOR_CONFIG)/sizeof(COLORREF)
CHT_POL_LINE_WIDTH_MAX          equ   10
CHT_POL_MARK_SIZE_MAX           equ   50
CHT_POL_MAX_RINGS               equ   100

.const
ChartPolarTabCtrl DEF_TABCONTROL {100, WS_CHILD or WS_VISIBLE or WS_TABSTOP or TCS_TABS or TCS_HOTTRACK, \
                                  WS_EX_CONTROLPARENT, NULL, {<4,3,268,200>}}
fChtPolarQuarter      REAL4     90.0
fChtPolarHundred      REAL4     100.0
dChtPolarMaxRings     DWORD     CHT_POL_MAX_RINGS

.data
ChtPolarCustColors    COLORREF  00000FFh, 00080FFh, 000C0C0h, 0008000h, 0808000h, 0C06000h, 0800080h, 0000000h
                      COLORREF  0404040h, 0606060h, 0808080h, 0A0A0A0h, 0C0C0C0h, 0E0E0E0h, 0F0F0F0h, 0FFFFFFh

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgCheckSet
; Purpose:    Check or uncheck a button.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: Zero = unchecked, otherwise checked.
; Return:     Nothing.

ChtDlgCheckSet proc hDlg:HWND, dCtrlID:DWORD, dValue:DWORD
  .if dValue != 0
    mov dValue, BST_CHECKED
  .endif
  invoke CheckDlgButton, hDlg, dCtrlID, dValue
  ret
ChtDlgCheckSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgFlagGet
; Purpose:    Set or clear a flag according to the state of a button.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: -> Flags.
;             Arg4: Flag mask.
; Return:     Nothing.

ChtDlgFlagGet proc uses xbx hDlg:HWND, dCtrlID:DWORD, pFlags:POINTER, dMask:DWORD
  mov xbx, pFlags
  invoke IsDlgButtonChecked, hDlg, dCtrlID
  mov ecx, dMask
  .if eax == BST_CHECKED
    or DWORD ptr [xbx], ecx
  .else
    not ecx
    and DWORD ptr [xbx], ecx
  .endif
  ret
ChtDlgFlagGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgEnable
; Purpose:    Enable or disable a control.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: TRUE = enabled.
; Return:     Nothing.

ChtDlgEnable proc hDlg:HWND, dCtrlID:DWORD, dEnabled:DWORD
  invoke GetDlgItem, hDlg, dCtrlID
  .if xax != 0
    invoke EnableWindow, xax, dEnabled
  .endif
  ret
ChtDlgEnable endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgStrGet
; Purpose:    Replace a string with the text of a control.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: -> PSTRING. It is set to NULL if the control is empty.
; Return:     Nothing.

ChtDlgStrGet proc hDlg:HWND, dCtrlID:DWORD, ppString:POINTER
  local cText[1024]:CHR

  invoke GetDlgItemText, hDlg, dCtrlID, addr cText, lengthof cText
  .if eax == 0
    invoke StrReplace, ppString, NULL
  .else
    invoke StrNew, addr cText
    invoke StrReplace, ppString, xax
  .endif
  ret
ChtDlgStrGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgFloatSet
; Purpose:    Show st(0) with 7 significant digits.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             st(0): Value. It is removed from the FPU stack.
; Return:     Nothing.

ChtDlgFloatSet proc uses xbx xdi hDlg:HWND, dCtrlID:DWORD
  local cText[64]:CHR, sdExponent:SDWORD, dDecimals:DWORD, dFormat:DWORD

  m2z sdExponent
  fld st(0)
  fabs
  fldz
  fcomip st(0), st(1)
  .if !ZERO?
    fLogT
    fRndDn
    fistp sdExponent
  .else
    fUnload
  .endif
  mov dFormat, f_NOR or f_TRIM
  mov dDecimals, 6
  .if (sdExponent > 7) || (sdExponent < -6)
    mov dFormat, f_SCI or f_TRIM
  .else
    mov eax, 6
    sub eax, sdExponent
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov dDecimals, eax
  .endif
  invoke St0ToStr, addr cText, 0, dDecimals, dFormat
  fUnload
  invoke StrLTrim, addr cText, addr cText
  .if dFormat == f_SCI or f_TRIM
    ;Remove useless digits: 1.500000E+0012 => 1.5E12
    lea xbx, cText
    xor edi, edi                                        ;-> Last digit to keep
    .while (CHR ptr [xbx] != 0) && (CHR ptr [xbx] != "E")
      .if (CHR ptr [xbx] != "0") && (CHR ptr [xbx] != ".")
        mov xdi, xbx
      .endif
      add xbx, sizeof(CHR)
    .endw
    .if (CHR ptr [xbx] == "E") && (xdi != 0)
      add xdi, sizeof(CHR)
      mov CHR ptr [xdi], "E"
      add xdi, sizeof(CHR)
      add xbx, sizeof(CHR)
      .if CHR ptr [xbx] == "-"
        mov CHR ptr [xdi], "-"
        add xdi, sizeof(CHR)
        add xbx, sizeof(CHR)
      .elseif CHR ptr [xbx] == "+"
        add xbx, sizeof(CHR)
      .endif
      .while CHR ptr [xbx] == "0"
        add xbx, sizeof(CHR)
      .endw
      invoke StrCopy, xdi, xbx
    .endif
  .endif
  invoke SetDlgItemText, hDlg, dCtrlID, addr cText
  ret
ChtDlgFloatSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgFloatGet
; Purpose:    Read a number. Decimal point and comma are accepted.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     eax = TRUE and st(0) = value, or
;             eax = FALSE if the text is not a number. The FPU stack is not changed.

ChtDlgFloatGet proc uses xbx hDlg:HWND, dCtrlID:DWORD
  local cText[32]:CHR

  invoke GetDlgItemText, hDlg, dCtrlID, addr cText, lengthof cText
  lea xbx, cText
  .while CHR ptr [xbx] != 0
    .if CHR ptr [xbx] == ","
      mov CHR ptr [xbx], "."
    .endif
    add xbx, sizeof(CHR)
  .endw
  lea xcx, cText
  .while xbx > xcx                                      ;Remove trailing spaces
    sub xbx, sizeof(CHR)
    .break .if CHR ptr [xbx] != " "
    mov CHR ptr [xbx], 0
  .endw
  fnclex                                                ;StrToSt0 checks the sticky exception flags
  invoke StrToSt0, addr cText
  .if eax == f_OK
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
ChtDlgFloatGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgIntGet
; Purpose:    Read a positive integer and limit it to a range. Nothing is changed if the text is empty.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: -> DWORD receiving the value.
;             Arg4: Maximal value. The minimal value is 1.
; Return:     Nothing.

ChtDlgIntGet proc uses xbx hDlg:HWND, dCtrlID:DWORD, pValue:POINTER, dMaximum:DWORD
  local dIsValid:DWORD

  mov xbx, pValue
  invoke GetDlgItemInt, hDlg, dCtrlID, addr dIsValid, FALSE
  .if dIsValid != FALSE
    .if eax == 0
      inc eax
    .elseif eax > dMaximum
      mov eax, dMaximum
    .endif
    mov DWORD ptr [xbx], eax
  .endif
  ret
ChtDlgIntGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgCboAdd
; Purpose:    Append an item to a combobox.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: -> Text.
;             Arg4: Item data.
; Return:     eax = Item index.

ChtDlgCboAdd proc uses xbx hDlg:HWND, dCtrlID:DWORD, pText:PSTRING, dData:DWORD
  invoke SendDlgItemMessage, hDlg, dCtrlID, CB_ADDSTRING, 0, pText
  mov ebx, eax
  mov eax, dData
  invoke SendDlgItemMessage, hDlg, dCtrlID, CB_SETITEMDATA, ebx, xax
  mov eax, ebx
  ret
ChtDlgCboAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgCboGet
; Purpose:    Return the data of the selected combobox item.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     eax = Item data, -1 if there is no selection.

ChtDlgCboGet proc hDlg:HWND, dCtrlID:DWORD
  invoke SendDlgItemMessage, hDlg, dCtrlID, CB_GETCURSEL, 0, 0
  .if eax != CB_ERR
    invoke SendDlgItemMessage, hDlg, dCtrlID, CB_GETITEMDATA, eax, 0
  .endif
  ret
ChtDlgCboGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgCboSelect
; Purpose:    Select the combobox item with the given data. If it is missing, it is added.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: Item data.
;             Arg4: -> Format string for missing items, e.g. "%d parts".
; Return:     Nothing.

ChtDlgCboSelect proc uses xbx hDlg:HWND, dCtrlID:DWORD, dData:DWORD, pFormat:PSTRING
  local cText[64]:CHR, dItems:DWORD

  mov dItems, $32($invoke(SendDlgItemMessage, hDlg, dCtrlID, CB_GETCOUNT, 0, 0))
  xor ebx, ebx
  .while ebx < dItems
    invoke SendDlgItemMessage, hDlg, dCtrlID, CB_GETITEMDATA, ebx, 0
    .break .if eax == dData
    inc ebx
  .endw
  .if ebx == dItems
    invoke wsprintf, addr cText, pFormat, dData
    invoke ChtDlgCboAdd, hDlg, dCtrlID, addr cText, dData
    mov ebx, eax
  .endif
  invoke SendDlgItemMessage, hDlg, dCtrlID, CB_SETCURSEL, ebx, 0
  ret
ChtDlgCboSelect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgScaleSet / ChtDlgScaleGet
; Purpose:    Transfer the visibility flags, description and unit of a scale.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: ID of the first control, see CHT_POL_SHOW_xxx.
;             Arg3: -> CHT_SCALE_DATA.
; Return:     Nothing.

ChtDlgScaleSet proc uses xbx xdi hDlg:HWND, dFirstID:DWORD, pScaleData:PCHT_SCALE_DATA
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA
  mov ebx, dFirstID
  mov eax, [xdi].dFlags
  and eax, CHT_SCALE_SHOW_MJR_GRID
  invoke ChtDlgCheckSet, hDlg, addr [xbx + CHT_POL_SHOW_MJR], eax
  mov eax, [xdi].dFlags
  and eax, CHT_SCALE_SHOW_MNR_GRID
  invoke ChtDlgCheckSet, hDlg, addr [xbx + CHT_POL_SHOW_MNR], eax
  mov eax, [xdi].dFlags
  and eax, CHT_SCALE_SHOW_LABEL
  invoke ChtDlgCheckSet, hDlg, addr [xbx + CHT_POL_SHOW_LABEL], eax
  mov eax, [xdi].dFlags
  and eax, CHT_SCALE_SHOW_TITLE
  invoke ChtDlgCheckSet, hDlg, addr [xbx + CHT_POL_SHOW_TITLE], eax
  invoke SetDlgItemText, hDlg, addr [xbx + CHT_POL_SHOW_DESC], [xdi].pDescription
  invoke SetDlgItemText, hDlg, addr [xbx + CHT_POL_SHOW_UNIT], [xdi].pUnit
  assume xdi:NOTHING
  ret
ChtDlgScaleSet endp

ChtDlgScaleGet proc uses xbx xdi hDlg:HWND, dFirstID:DWORD, pScaleData:PCHT_SCALE_DATA
  mov xdi, pScaleData
  assume xdi:PCHT_SCALE_DATA
  mov ebx, dFirstID
  invoke ChtDlgFlagGet, hDlg, addr [xbx + CHT_POL_SHOW_MJR], addr [xdi].dFlags, CHT_SCALE_SHOW_MJR_GRID
  invoke ChtDlgFlagGet, hDlg, addr [xbx + CHT_POL_SHOW_MNR], addr [xdi].dFlags, CHT_SCALE_SHOW_MNR_GRID
  invoke ChtDlgFlagGet, hDlg, addr [xbx + CHT_POL_SHOW_LABEL], addr [xdi].dFlags, CHT_SCALE_SHOW_LABEL
  invoke ChtDlgFlagGet, hDlg, addr [xbx + CHT_POL_SHOW_TITLE], addr [xdi].dFlags, CHT_SCALE_SHOW_TITLE
  invoke ChtDlgStrGet, hDlg, addr [xbx + CHT_POL_SHOW_DESC], addr [xdi].pDescription
  invoke ChtDlgStrGet, hDlg, addr [xbx + CHT_POL_SHOW_UNIT], addr [xdi].pUnit
  assume xdi:NOTHING
  ret
ChtDlgScaleGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgSplitFill
; Purpose:    Fill a combobox with the number of minor divisions.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     Nothing.

ChtDlgSplitFill proc hDlg:HWND, dCtrlID:DWORD
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("Automatic"), 0
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("Not divided"), 1
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("2 parts"), 2
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("3 parts"), 3
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("4 parts"), 4
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("5 parts"), 5
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("6 parts"), 6
  invoke ChtDlgCboAdd, hDlg, dCtrlID, $OfsCStr("10 parts"), 10
  ret
ChtDlgSplitFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChtDlgSplitSet / ChtDlgSplitGet
; Purpose:    Transfer the number of minor divisions of a scale.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: -> CHT_SCALE_DATA.
; Return:     Nothing.

ChtDlgSplitSet proc hDlg:HWND, dCtrlID:DWORD, pScaleData:PCHT_SCALE_DATA
  mov xcx, pScaleData
  xor eax, eax
  .ifBitClr [xcx].CHT_SCALE_DATA.dFlags, CHT_SCALE_AUTO_MNR_DIV
    mov eax, [xcx].CHT_SCALE_DATA.dSetupMnrDiv
    .if eax == 0
      inc eax
    .endif
  .endif
  invoke ChtDlgCboSelect, hDlg, dCtrlID, eax, $OfsCStr("%d parts")
  ret
ChtDlgSplitSet endp

ChtDlgSplitGet proc uses xbx hDlg:HWND, dCtrlID:DWORD, pScaleData:PCHT_SCALE_DATA
  mov xbx, pScaleData
  invoke ChtDlgCboGet, hDlg, dCtrlID
  .if eax == 0
    BitSet [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_AUTO_MNR_DIV
  .elseif eax != -1
    BitClr [xbx].CHT_SCALE_DATA.dFlags, CHT_SCALE_AUTO_MNR_DIV
    mov [xbx].CHT_SCALE_DATA.dSetupMnrDiv, eax
  .endif
  ret
ChtDlgSplitGet endp



; ==================================================================================================
;    ChartPolarTab implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTab.Init
; Purpose:    Initialize the ChartPolarTab object.
; Arguments:  Arg1: -> TabCtrl.
;             Arg2: -> ChartPolarWnd.
;             Arg3: Dialog ID.
; Return:     Nothing.

Method ChartPolarTab.Init, uses xbx xsi, pOwner:POINTER, pChartWnd:POINTER, pTemplate:POINTER
  SetObject xsi
  mov xbx, pOwner
  m2m [xsi].pChart, pChartWnd, xax
  ACall xsi.Init, xbx, [xbx].$Obj(TabCtrl).hWnd, pTemplate, offset $ObjTmpl(Application).hActiveMlsDlg
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTab.OnCtlColorDlg
; Purpose:    Event procedure for WM_CTLCOLORDLG and WM_CTLCOLORSTATIC messages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Brush to paint the background.

Method ChartPolarTab.OnCtlColorDlg,, wParam:WPARAM, lParam:LPARAM
  local HC:HIGHCONTRAST

  mov HC.cbSize, sizeof HIGHCONTRAST
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(HIGHCONTRAST), addr HC, 0
  .ifBitSet HC.dwFlags, HCF_HIGHCONTRASTON
    xor eax, eax
  .else
    invoke GetStockObject, WHITE_BRUSH
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTab.PickColor
; Purpose:    Let the user choose the color of a ColorButton. The chart is not changed.
; Arguments:  Arg1: Control ID.
; Return:     Nothing.

Method ChartPolarTab.PickColor, uses xbx xsi, dCtrlID:DWORD
  local ChooseClr:CHOOSECOLOR

  SetObject xsi
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, dCtrlID)
  mov ChooseClr.lStructSize, sizeof ChooseClr
  m2m ChooseClr.hwndOwner, [xsi].hWnd, xdx
  m2m ChooseClr.hInstance, hInstance, xdx
  mov ChooseClr.Flags, CC_RGBINIT or CC_FULLOPEN
  m2z ChooseClr.lCustData
  m2z ChooseClr.lpfnHook
  m2z ChooseClr.lpTemplateName
  lea xax, ChtPolarCustColors
  mov ChooseClr.lpCustColors, xax
  mov ChooseClr.rgbResult, $32($invoke(SendMessage, xbx, BM_GETCOLOR, 0, 0))
  invoke ChooseColor, addr ChooseClr
  .if eax != FALSE
    mov eax, ChooseClr.rgbResult
    invoke SendMessage, xbx, BM_SETCOLOR, 0, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTab.Validate
; Purpose:    Check the user input.
; Arguments:  None.
; Return:     eax = Zero if all values are valid, otherwise the ID of the wrong control. In this case
;                   xcx -> error message.

Method ChartPolarTab.Validate
  xor eax, eax
MethodEnd



; ==================================================================================================
;    ChartPolarTabPlot implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabPlot.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabPlot.CtlsGet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pChart
  xor ebx, ebx
  .while ebx < CHT_POL_COLOR_COUNT
    invoke SendDlgItemMessage, [xsi].hWnd, addr [xbx + IDC_CHT_POL_COLOR_BTN], BM_GETCOLOR, 0, 0
    mov COLORREF ptr [xdi + xbx*sizeof(COLORREF)].$Obj(ChartPolarWnd).Colors, eax
    inc ebx
  .endw
  lea xbx, [xdi].$Obj(ChartPolarWnd).dFlags
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_SMOOTH_CHK, xbx, CHT_WND_ANTIALIAS
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_COLORS_CHK, xbx, CHT_WND_COLOR
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_TIPS_CHK, xbx, CHT_WND_DATA_TOOLTIPS_SHOW
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_ROTATE_CHK, xbx, CHT_WND_PANABLE
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_ZOOM_CHK, xbx, CHT_WND_ZOOMABLE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabPlot.CtlsSet
; Purpose:    Set the controls of the dialog.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabPlot.CtlsSet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pChart
  xor ebx, ebx
  .while ebx < CHT_POL_COLOR_COUNT
    mov eax, COLORREF ptr [xdi + xbx*sizeof(COLORREF)].$Obj(ChartPolarWnd).Colors
    invoke SendDlgItemMessage, [xsi].hWnd, addr [xbx + IDC_CHT_POL_COLOR_BTN], BM_SETCOLOR, 0, xax
    inc ebx
  .endw
  mov ebx, [xdi].$Obj(ChartPolarWnd).dFlags
  mov eax, ebx
  and eax, CHT_WND_ANTIALIAS
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_SMOOTH_CHK, eax
  mov eax, ebx
  and eax, CHT_WND_COLOR
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_COLORS_CHK, eax
  mov eax, ebx
  and eax, CHT_WND_DATA_TOOLTIPS_SHOW
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_TIPS_CHK, eax
  mov eax, ebx
  and eax, CHT_WND_PANABLE
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_ROTATE_CHK, eax
  mov eax, ebx
  and eax, CHT_WND_ZOOMABLE
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_ZOOM_CHK, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabPlot.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarTabPlot.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr wParam
  .if (eax >= IDC_CHT_POL_COLOR_BTN) && (eax < IDC_CHT_POL_COLOR_BTN + CHT_POL_COLOR_COUNT)
    OCall xsi.PickColor, eax
  .endif
  xor eax, eax
MethodEnd



; ==================================================================================================
;    ChartPolarTabAngle implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabAngle.CtlsGet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pChart
  assume xdi:$ObjPtr(ChartPolarWnd)

  invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT
  .if eax != FALSE
    fstp [xdi].fAngleZero
  .endif
  invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_ROT_EDT
  .if eax != FALSE
    fstp [xdi].fRotation
  .endif
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_CW_RDO, addr [xdi].dPolarFlags, CHT_POLAR_CLOCKWISE
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_RAD_RDO, addr [xdi].dPolarFlags, CHT_POLAR_RADIANS

  invoke ChtDlgCboGet, [xsi].hWnd, IDC_CHT_POL_SECTOR_CBO
  .if eax == 0
    BitSet [xdi].ScaleX.dFlags, CHT_SCALE_AUTO_MJR_DIV
  .elseif eax != -1
    BitClr [xdi].ScaleX.dFlags, CHT_SCALE_AUTO_MJR_DIV
    mov [xdi].ScaleX.dSetupMjrDiv, eax
  .endif
  invoke ChtDlgSplitGet, [xsi].hWnd, IDC_CHT_POL_SPLIT_CBO, addr [xdi].ScaleX
  invoke ChtDlgScaleGet, [xsi].hWnd, IDC_CHT_POL_ANGLE_SHOW, addr [xdi].ScaleX
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.CtlsSet
; Purpose:    Set the controls of the dialog.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabAngle.CtlsSet, uses xbx xdi xsi
  local sdQuarter:SDWORD

  SetObject xsi
  mov xdi, [xsi].pChart
  assume xdi:$ObjPtr(ChartPolarWnd)

  ;Is it one of the 4 main directions?
  fld [xdi].fAngleZero
  invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT
  fld [xdi].fAngleZero
  fdiv fChtPolarQuarter
  fist sdQuarter
  ficomp sdQuarter
  fnstsw ax
  sahf
  mov eax, 4                                            ;Other
  .if ZERO?
    mov eax, sdQuarter
    and eax, 3
  .endif
  mov ebx, eax
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_ZERO_CBO, CB_SETCURSEL, ebx, 0
  xor eax, eax
  .if ebx == 4
    inc eax
  .endif
  invoke ChtDlgEnable, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT, eax

  ;User rotation, -180..180 degrees
  fld r8ChtPolarFullTurn
  fld [xdi].fRotation
  fprem1
  fstp st(1)
  fmul fChtPolarHundred
  frndint
  fdiv fChtPolarHundred
  invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_ROT_EDT

  mov eax, IDC_CHT_POL_CCW_RDO
  .ifBitSet [xdi].dPolarFlags, CHT_POLAR_CLOCKWISE
    mov eax, IDC_CHT_POL_CW_RDO
  .endif
  invoke CheckRadioButton, [xsi].hWnd, IDC_CHT_POL_CCW_RDO, IDC_CHT_POL_CW_RDO, eax
  mov eax, IDC_CHT_POL_DEG_RDO
  .ifBitSet [xdi].dPolarFlags, CHT_POLAR_RADIANS
    mov eax, IDC_CHT_POL_RAD_RDO
  .endif
  invoke CheckRadioButton, [xsi].hWnd, IDC_CHT_POL_DEG_RDO, IDC_CHT_POL_RAD_RDO, eax

  xor eax, eax
  .ifBitClr [xdi].ScaleX.dFlags, CHT_SCALE_AUTO_MJR_DIV
    mov eax, [xdi].ScaleX.dSetupMjrDiv
    .if eax == 0
      inc eax
    .endif
  .endif
  invoke ChtDlgCboSelect, [xsi].hWnd, IDC_CHT_POL_SECTOR_CBO, eax, $OfsCStr("%d sectors")
  invoke ChtDlgSplitSet, [xsi].hWnd, IDC_CHT_POL_SPLIT_CBO, addr [xdi].ScaleX
  invoke ChtDlgScaleSet, [xsi].hWnd, IDC_CHT_POL_ANGLE_SHOW, addr [xdi].ScaleX
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarTabAngle.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdDegrees:SDWORD

  SetObject xsi
  movzx edi, WORD ptr wParam                            ;Control ID
  movzx ebx, WORD ptr [wParam + sizeof(WORD)]           ;Notification
  .if edi == IDC_CHT_POL_ZERO_CBO
    .if ebx == CBN_SELCHANGE
      invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_ZERO_CBO, CB_GETCURSEL, 0, 0
      .if eax < 4
        imul eax, eax, 90
        mov sdDegrees, eax
        fild sdDegrees
        invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT
        invoke ChtDlgEnable, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT, FALSE
      .else
        invoke ChtDlgEnable, [xsi].hWnd, IDC_CHT_POL_ZERO_EDT, TRUE
      .endif
    .endif
  .elseif ebx == BN_CLICKED
    .if edi == IDC_CHT_POL_ROT_BTN
      fldz
      invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_ROT_EDT
    .elseif edi == IDC_CHT_POL_DEG_RDO
      OCall xsi.SwapUnit, $OfsCStr("rad"), $OfsCStr("deg")
    .elseif edi == IDC_CHT_POL_RAD_RDO
      OCall xsi.SwapUnit, $OfsCStr("deg"), $OfsCStr("rad")
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method ChartPolarTabAngle.OnInitDialog, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hWnd
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_ZERO_CBO, $OfsCStr("Right"), 0
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_ZERO_CBO, $OfsCStr("Top"), 1
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_ZERO_CBO, $OfsCStr("Left"), 2
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_ZERO_CBO, $OfsCStr("Bottom"), 3
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_ZERO_CBO, $OfsCStr("Other"), 4

  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("Automatic"), 0
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("90 degrees"), 4
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("60 degrees"), 6
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("45 degrees"), 8
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("30 degrees"), 12
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("20 degrees"), 18
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("15 degrees"), 24
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_SECTOR_CBO, $OfsCStr("10 degrees"), 36
  invoke ChtDlgSplitFill, xbx, IDC_CHT_POL_SPLIT_CBO

  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_ZERO_EDT, EM_LIMITTEXT, 16, 0
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_ROT_EDT, EM_LIMITTEXT, 16, 0
  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.SwapUnit
; Purpose:    Adapt the unit text to the new data unit, if it was the standard one.
; Arguments:  Arg1: -> Old unit.
;             Arg2: -> New unit.
; Return:     Nothing.

Method ChartPolarTabAngle.SwapUnit, uses xsi, pOldUnit:PSTRING, pNewUnit:PSTRING
  local cText[32]:CHR

  SetObject xsi
  invoke GetDlgItemText, [xsi].hWnd, IDC_CHT_POL_ANGLE_SHOW + CHT_POL_SHOW_UNIT, addr cText, lengthof cText
  invoke StrIComp, addr cText, pOldUnit
  .if eax == 0
    invoke SetDlgItemText, [xsi].hWnd, IDC_CHT_POL_ANGLE_SHOW + CHT_POL_SHOW_UNIT, pNewUnit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabAngle.Validate
; Purpose:    Check the user input.
; Arguments:  None.
; Return:     eax = Zero if all values are valid, otherwise the ID of the wrong control. In this case
;                   xcx -> error message.

Method ChartPolarTabAngle.Validate, uses xbx xsi
  SetObject xsi
  mov ebx, IDC_CHT_POL_ZERO_EDT
  invoke ChtDlgFloatGet, [xsi].hWnd, ebx
  .if eax != FALSE
    fUnload
    mov ebx, IDC_CHT_POL_ROT_EDT
    invoke ChtDlgFloatGet, [xsi].hWnd, ebx
    .if eax != FALSE
      fUnload
      xor ebx, ebx
    .endif
  .endif
  mov xcx, $OfsCStr("Please enter an angle in degrees.")
  mov eax, ebx
MethodEnd



; ==================================================================================================
;    ChartPolarTabRadius implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabRadius.CtlsGet, uses xdi xsi
  SetObject xsi
  mov xdi, [xsi].pChart
  assume xdi:$ObjPtr(ChartPolarWnd)

  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_CENTER_CHK, addr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MIN
  .ifBitClr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MIN
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_CENTER_EDT
    .if eax != FALSE
      fstp [xdi].ScaleY1.fSetupMin
    .endif
  .endif
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_OUTER_CHK, addr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MAX
  .ifBitClr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MAX
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_OUTER_EDT
    .if eax != FALSE
      fstp [xdi].ScaleY1.fSetupMax
    .endif
  .endif
  invoke ChtDlgFlagGet, [xsi].hWnd, IDC_CHT_POL_STEP_CHK, addr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MJR_DIV
  .ifBitClr [xdi].ScaleY1.dFlags, CHT_SCALE_AUTO_MJR_DIV
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_STEP_EDT
    .if eax != FALSE
      fstp [xdi].fRingStep
    .endif
  .endif
  invoke ChtDlgSplitGet, [xsi].hWnd, IDC_CHT_POL_RING_SPLIT_CBO, addr [xdi].ScaleY1
  invoke ChtDlgScaleGet, [xsi].hWnd, IDC_CHT_POL_RADIUS_SHOW, addr [xdi].ScaleY1
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.CtlsSet
; Purpose:    Set the controls of the dialog. Automatic values are shown as they are drawn.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabRadius.CtlsSet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pChart
  assume xdi:$ObjPtr(ChartPolarWnd)

  fld [xdi].ScaleY1.fScaleMin
  invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_CENTER_EDT
  fld [xdi].ScaleY1.fScaleMax
  invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_OUTER_EDT
  fld [xdi].ScaleY1.fDivMjrStp
  invoke ChtDlgFloatSet, [xsi].hWnd, IDC_CHT_POL_STEP_EDT

  mov eax, [xdi].ScaleY1.dFlags
  and eax, CHT_SCALE_AUTO_MIN
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_CENTER_CHK, eax
  mov eax, [xdi].ScaleY1.dFlags
  and eax, CHT_SCALE_AUTO_MAX
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_OUTER_CHK, eax
  mov eax, [xdi].ScaleY1.dFlags
  and eax, CHT_SCALE_AUTO_MJR_DIV
  invoke ChtDlgCheckSet, [xsi].hWnd, IDC_CHT_POL_STEP_CHK, eax
  OCall xsi.EnableEdit, IDC_CHT_POL_CENTER_CHK
  OCall xsi.EnableEdit, IDC_CHT_POL_OUTER_CHK
  OCall xsi.EnableEdit, IDC_CHT_POL_STEP_CHK

  invoke ChtDlgSplitSet, [xsi].hWnd, IDC_CHT_POL_RING_SPLIT_CBO, addr [xdi].ScaleY1
  invoke ChtDlgScaleSet, [xsi].hWnd, IDC_CHT_POL_RADIUS_SHOW, addr [xdi].ScaleY1
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.EnableEdit
; Purpose:    Enable the edit control of a checkbox if it is not checked.
; Arguments:  Arg1: Checkbox ID.
; Return:     Nothing.

Method ChartPolarTabRadius.EnableEdit, uses xsi, dCheckID:DWORD
  SetObject xsi
  invoke IsDlgButtonChecked, [xsi].hWnd, dCheckID
  xor eax, BST_CHECKED
  inc dCheckID
  invoke ChtDlgEnable, [xsi].hWnd, dCheckID, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarTabRadius.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr wParam
  .if (eax == IDC_CHT_POL_CENTER_CHK) || (eax == IDC_CHT_POL_OUTER_CHK) || (eax == IDC_CHT_POL_STEP_CHK)
    OCall xsi.EnableEdit, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method ChartPolarTabRadius.OnInitDialog, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke ChtDlgSplitFill, [xsi].hWnd, IDC_CHT_POL_RING_SPLIT_CBO
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_CENTER_EDT, EM_LIMITTEXT, 16, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_OUTER_EDT, EM_LIMITTEXT, 16, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_STEP_EDT, EM_LIMITTEXT, 16, 0
  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabRadius.Validate
; Purpose:    Check the user input.
; Arguments:  None.
; Return:     eax = Zero if all values are valid, otherwise the ID of the wrong control. In this case
;                   xcx -> error message.

Method ChartPolarTabRadius.Validate, uses xbx xdi xsi
  local r8Center:REAL8, r8Outer:REAL8, r8Step:REAL8, pMessage:PSTRING

  SetObject xsi
  mov xdi, [xsi].pChart
  assume xdi:$ObjPtr(ChartPolarWnd)
  c2m pMessage, $OfsCStr("Please enter a number."), xax

  ;Center value
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_CENTER_CHK
  .if eax == BST_CHECKED
    fldz                                                ;Same rule as in ChartPolarWnd.Calc
    fld [xdi].ScaleY1.fDataMin
    fcomi st(0), st(1)
    .if !CARRY?
      fxch                                              ;fDataMin >= 0 => zero
    .endif
    fstp r8Center
    fUnload
  .else
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_CENTER_EDT
    mov ebx, IDC_CHT_POL_CENTER_EDT
    test eax, eax
    jz @@Error
    fstp r8Center
  .endif

  ;Outer ring
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_OUTER_CHK
  .if eax == BST_CHECKED
    fld [xdi].ScaleY1.fDataMax
  .else
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_OUTER_EDT
    mov ebx, IDC_CHT_POL_OUTER_EDT
    test eax, eax
    jz @@Error
  .endif
  fst r8Outer
  fld r8Center
  fcomip st(0), st(1)
  fstp st(0)                                            ;Does not change the CPU flags
  .if !CARRY?                                           ;Center >= Outer
    ;Two automatic values are handled by the chart
    invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_OUTER_CHK
    mov ebx, IDC_CHT_POL_OUTER_EDT
    .if eax == BST_CHECKED
      invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_CENTER_CHK
      mov ebx, IDC_CHT_POL_CENTER_EDT
      .if eax == BST_CHECKED
        xor ebx, ebx
      .endif
    .endif
    .if ebx != 0
      c2m pMessage, $OfsCStr("The outer ring must be greater than the center value."), xax
      jmp @@Error
    .endif
  .endif

  ;Ring distance
  invoke IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_STEP_CHK
  .if eax != BST_CHECKED
    mov ebx, IDC_CHT_POL_STEP_EDT
    invoke ChtDlgFloatGet, [xsi].hWnd, IDC_CHT_POL_STEP_EDT
    test eax, eax
    jz @@Error
    fst r8Step
    fimul dChtPolarMaxRings                             ;Step*100
    fld r8Outer
    fsub r8Center                                       ;Range | Step*100
    fcomip st(0), st(1)
    fstp st(0)                                          ;Does not change the CPU flags
    .if !CARRY? && !ZERO?                               ;Range > Step*100, also if Step is negative
      c2m pMessage, $OfsCStr("The distance must be positive and at least 1/100 of the radius range."), xax
      jmp @@Error
    .endif
    fldz
    fld r8Step
    fcomip st(0), st(1)
    fstp st(0)
    .if CARRY? || ZERO?                                 ;Step <= 0
      c2m pMessage, $OfsCStr("The distance must be positive and at least 1/100 of the radius range."), xax
      jmp @@Error
    .endif
  .endif
  xor ebx, ebx

@@Error:
  mov xcx, pMessage
  mov eax, ebx
  assume xdi:NOTHING
MethodEnd



; ==================================================================================================
;    ChartPolarTabSeries implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.CtlsGet
; Purpose:    Write the controls to the current series.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabSeries.CtlsGet, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pSeries
  ExitMethod .if xdi == NULL
  assume xdi:$ObjPtr(ChartPolarSeries)
  mov xbx, [xsi].hWnd

  invoke ChtDlgStrGet, xbx, IDC_CHT_POL_NAME_EDT, addr [xdi].pName
  invoke ChtDlgStrGet, xbx, IDC_CHT_POL_DESC_EDT, addr [xdi].pDescription

  invoke ChtDlgFlagGet, xbx, IDC_CHT_POL_LINE_CHK, addr [xdi].dFlags, CHT_SERIES_SHOW_DEPICTION
  invoke ChtDlgFlagGet, xbx, IDC_CHT_POL_CLOSED_CHK, addr [xdi].dFlags, CHT_SERIES_CLOSED
  invoke ChtDlgFlagGet, xbx, IDC_CHT_POL_MARK_CHK, addr [xdi].dFlags, CHT_SERIES_SHOW_MARKER

  mov [xdi].Setup.LineColor, $32($invoke(SendDlgItemMessage, xbx, IDC_CHT_POL_LINE_COLOR_BTN, BM_GETCOLOR, 0, 0))
  mov [xdi].Setup.MarkerFillColor, $32($invoke(SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_FILL_BTN, BM_GETCOLOR, 0, 0))
  mov [xdi].Setup.MarkerBorderColor, $32($invoke(SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_BORDER_BTN, BM_GETCOLOR, 0, 0))

  invoke ChtDlgIntGet, xbx, IDC_CHT_POL_LINE_WIDTH_EDT, addr [xdi].Setup.dLineWidth, CHT_POL_LINE_WIDTH_MAX
  invoke ChtDlgIntGet, xbx, IDC_CHT_POL_MARK_SIZE_EDT, addr [xdi].Setup.dMarkerSize, CHT_POL_MARK_SIZE_MAX
  invoke ChtDlgIntGet, xbx, IDC_CHT_POL_MARK_WIDTH_EDT, addr [xdi].Setup.dMarkerBorderWidth, CHT_POL_LINE_WIDTH_MAX

  invoke ChtDlgCboGet, xbx, IDC_CHT_POL_LINE_STYLE_CBO
  .if eax != -1
    mov [xdi].Setup.dLineStyle, eax
  .endif
  invoke ChtDlgCboGet, xbx, IDC_CHT_POL_MARK_SHAPE_CBO
  .if eax != -1
    mov [xdi].Setup.dMarkerShape, eax
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.CtlsSet
; Purpose:    Fill the list of series and show the current one.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabSeries.CtlsSet, uses xbx xdi xsi
  local cText[32]:CHR, dItem:DWORD

  SetObject xsi
  ;The names may have changed
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_SERIES_CBO, CB_RESETCONTENT, 0, 0
  mov xdi, [xsi].pChart
  .ColForEach [xdi].$Obj(ChartPolarWnd).Data, ebx
    mov xdi, xax
    .ifBitSet [xdi].$Obj(ChartPolarSeries).dFlags, CHT_SERIES_SHOW_TAB
      mov xax, [xdi].$Obj(ChartPolarSeries).pName
      .if xax == NULL
        lea eax, [ebx + 1]
        invoke wsprintf, addr cText, $OfsCStr("Series %d"), eax
        lea xax, cText
      .endif
      invoke ChtDlgCboAdd, [xsi].hWnd, IDC_CHT_POL_SERIES_CBO, xax, ebx
      mov dItem, eax
      .if [xsi].pSeries == NULL
        mov [xsi].pSeries, xdi
      .endif
      .if xdi == [xsi].pSeries
        invoke SendDlgItemMessage, [xsi].hWnd, IDC_CHT_POL_SERIES_CBO, CB_SETCURSEL, dItem, 0
      .endif
    .endif
    mov xdi, [xsi].pChart
  .ColNext

  OCall xsi.ShowSeries
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarTabSeries.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx edi, WORD ptr wParam                            ;Control ID
  movzx ebx, WORD ptr [wParam + sizeof(WORD)]           ;Notification
  .if edi == IDC_CHT_POL_SERIES_CBO
    .if ebx == CBN_SELCHANGE
      invoke ChtDlgCboGet, [xsi].hWnd, edi
      .if eax != -1
        mov ebx, eax
        OCall xsi.CtlsGet                               ;Keep the changes of the previous series
        mov xcx, [xsi].pChart
        mov [xsi].pSeries, $OCall([xcx].$Obj(ChartPolarWnd).Data::Collection.ItemAt, ebx)
        OCall xsi.CtlsSet
      .endif
    .endif
  .elseif (edi == IDC_CHT_POL_LINE_COLOR_BTN) || (edi == IDC_CHT_POL_MARK_FILL_BTN) || \
          (edi == IDC_CHT_POL_MARK_BORDER_BTN)
    OCall xsi.PickColor, edi
  .elseif (edi == IDC_CHT_POL_LINE_CHK) || (edi == IDC_CHT_POL_MARK_CHK)
    OCall xsi.EnableCtls
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.EnableCtls
; Purpose:    Enable the line and marker controls only if the line or the markers are visible.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabSeries.EnableCtls, uses xbx xdi xsi
  SetObject xsi
  mov edi, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_LINE_CHK))
  mov ebx, IDC_CHT_POL_CLOSED_CHK
  .while ebx <= IDC_CHT_POL_LINE_STYLE_CBO
    invoke ChtDlgEnable, [xsi].hWnd, ebx, edi
    inc ebx
  .endw
  mov edi, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHT_POL_MARK_CHK))
  mov ebx, IDC_CHT_POL_MARK_FILL_BTN
  .while ebx <= IDC_CHT_POL_MARK_WIDTH_UDN
    invoke ChtDlgEnable, [xsi].hWnd, ebx, edi
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method ChartPolarTabSeries.OnInitDialog, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hWnd
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_LINE_STYLE_CBO, $OfsCStr("Solid"), PS_SOLID
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_LINE_STYLE_CBO, $OfsCStr("Dash"), PS_DASH
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_LINE_STYLE_CBO, $OfsCStr("Dot"), PS_DOT
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_LINE_STYLE_CBO, $OfsCStr("Dash-Dot"), PS_DASHDOT
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_LINE_STYLE_CBO, $OfsCStr("Dash-Dot-Dot"), PS_DASHDOTDOT

  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Square"), CHTXY_MARKER_SQUARE
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Rectangle Horizontal"), CHTXY_MARKER_RECT_HOR
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Rectangle Vertical"), CHTXY_MARKER_RECT_VER
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Circle"), CHTXY_MARKER_CIRCLE
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Ellipse Horizontal"), CHTXY_MARKER_ELLIPSE_HOR
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Ellipse Vertical"), CHTXY_MARKER_ELLIPSE_VER
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Rhombus"), CHTXY_MARKER_RHOMBUS
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Rhombus Horizontal"), CHTXY_MARKER_RHOMBUS_HOR
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Rhombus Vertical"), CHTXY_MARKER_RHOMBUS_VER
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("Cross"), CHTXY_MARKER_CROSS
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("4 Point Star"), CHTXY_MARKER_STAR_4
  invoke ChtDlgCboAdd, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, $OfsCStr("8 Point Star"), CHTXY_MARKER_STAR_8

  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_LINE_WIDTH_UDN, UDM_SETRANGE32, 1, CHT_POL_LINE_WIDTH_MAX
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_SIZE_UDN, UDM_SETRANGE32, 1, CHT_POL_MARK_SIZE_MAX
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_WIDTH_UDN, UDM_SETRANGE32, 1, CHT_POL_LINE_WIDTH_MAX
  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarTabSeries.ShowSeries
; Purpose:    Set the controls with the values of the current series.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarTabSeries.ShowSeries, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].pSeries
  ExitMethod .if xdi == NULL
  assume xdi:$ObjPtr(ChartPolarSeries)
  mov xbx, [xsi].hWnd

  invoke SetDlgItemText, xbx, IDC_CHT_POL_NAME_EDT, [xdi].pName
  invoke SetDlgItemText, xbx, IDC_CHT_POL_DESC_EDT, [xdi].pDescription

  mov eax, [xdi].dFlags
  and eax, CHT_SERIES_SHOW_DEPICTION
  invoke ChtDlgCheckSet, xbx, IDC_CHT_POL_LINE_CHK, eax
  mov eax, [xdi].dFlags
  and eax, CHT_SERIES_CLOSED
  invoke ChtDlgCheckSet, xbx, IDC_CHT_POL_CLOSED_CHK, eax
  mov eax, [xdi].dFlags
  and eax, CHT_SERIES_SHOW_MARKER
  invoke ChtDlgCheckSet, xbx, IDC_CHT_POL_MARK_CHK, eax

  mov eax, [xdi].Setup.LineColor
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_LINE_COLOR_BTN, BM_SETCOLOR, 0, xax
  mov eax, [xdi].Setup.MarkerFillColor
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_FILL_BTN, BM_SETCOLOR, 0, xax
  mov eax, [xdi].Setup.MarkerBorderColor
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_BORDER_BTN, BM_SETCOLOR, 0, xax

  invoke SetDlgItemInt, xbx, IDC_CHT_POL_LINE_WIDTH_EDT, [xdi].Setup.dLineWidth, FALSE
  invoke SetDlgItemInt, xbx, IDC_CHT_POL_MARK_SIZE_EDT, [xdi].Setup.dMarkerSize, FALSE
  invoke SetDlgItemInt, xbx, IDC_CHT_POL_MARK_WIDTH_EDT, [xdi].Setup.dMarkerBorderWidth, FALSE
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_LINE_STYLE_CBO, CB_SETCURSEL, [xdi].Setup.dLineStyle, 0
  invoke SendDlgItemMessage, xbx, IDC_CHT_POL_MARK_SHAPE_CBO, CB_SETCURSEL, [xdi].Setup.dMarkerShape, 0
  assume xdi:NOTHING
  OCall xsi.EnableCtls
MethodEnd



; ==================================================================================================
;    ChartPolarSetup implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.BackupCreate
; Purpose:    Save all values that can be changed with the dialog.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSetup.BackupCreate, uses xbx xdi xsi
  local pItem:POINTER, dBytes:DWORD

  SetObject xsi
  mov xdi, [xsi].pOwner
  assume xdi:$ObjPtr(ChartPolarWnd)
  m2m [xsi].Backup.dFlags, [xdi].dFlags, eax
  m2m [xsi].Backup.dPolarFlags, [xdi].dPolarFlags, eax
  m2m DWORD ptr [xsi].Backup.fAngleZero, DWORD ptr [xdi].fAngleZero, eax
  m2m DWORD ptr [xsi].Backup.fRotation, DWORD ptr [xdi].fRotation, eax
  m2m DWORD ptr [xsi].Backup.fRingStep, DWORD ptr [xdi].fRingStep, eax
  invoke MemClone, addr [xsi].Backup.Colors, addr [xdi].Colors, sizeof(CHT_COLOR_CONFIG)
  invoke MemClone, addr [xsi].Backup.AngleData, addr [xdi].ScaleX, sizeof(CHT_SCALE_BASIC_DATA)
  invoke MemClone, addr [xsi].Backup.RadiusData, addr [xdi].ScaleY1, sizeof(CHT_SCALE_BASIC_DATA)
  mov [xsi].Backup.AngleData.pDescription, $invoke(StrNew, [xdi].ScaleX.pDescription)
  mov [xsi].Backup.AngleData.pUnit, $invoke(StrNew, [xdi].ScaleX.pUnit)
  mov [xsi].Backup.RadiusData.pDescription, $invoke(StrNew, [xdi].ScaleY1.pDescription)
  mov [xsi].Backup.RadiusData.pUnit, $invoke(StrNew, [xdi].ScaleY1.pUnit)

  mov eax, [xdi].Data.dCount
  .if eax != 0
    imul eax, eax, sizeof(CHT_POLAR_SERIES_BACKUP)
    mov dBytes, eax
    MemAlloc dBytes
    mov [xsi].pSeriesBackup, xax
    mov pItem, xax
    .if xax != NULL
      .ColForEach [xdi].Data, ebx
        assume xdi:$ObjPtr(ChartPolarSeries)
        mov xdi, xax
        mov xcx, pItem
        m2m [xcx].CHT_POLAR_SERIES_BACKUP.dFlags, [xdi].dFlags, eax
        invoke MemClone, addr [xcx].CHT_POLAR_SERIES_BACKUP.Setup, addr [xdi].Setup, sizeof(SeriesSetupXY)
        invoke StrNew, [xdi].pName
        mov xcx, pItem
        mov [xcx].CHT_POLAR_SERIES_BACKUP.pName, xax
        invoke StrNew, [xdi].pDescription
        mov xcx, pItem
        mov [xcx].CHT_POLAR_SERIES_BACKUP.pDescription, xax
        add pItem, sizeof(CHT_POLAR_SERIES_BACKUP)
        mov xdi, [xsi].pOwner
        assume xdi:$ObjPtr(ChartPolarWnd)
      .ColNext
    .endif
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.BackupFree
; Purpose:    Release the saved values.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSetup.BackupFree, uses xbx xdi xsi
  SetObject xsi
  invoke StrReplace, addr [xsi].Backup.AngleData.pDescription, NULL
  invoke StrReplace, addr [xsi].Backup.AngleData.pUnit, NULL
  invoke StrReplace, addr [xsi].Backup.RadiusData.pDescription, NULL
  invoke StrReplace, addr [xsi].Backup.RadiusData.pUnit, NULL
  mov xdi, [xsi].pSeriesBackup
  .if xdi != NULL
    mov xcx, [xsi].pOwner
    mov ebx, [xcx].$Obj(ChartPolarWnd).Data.dCount
    .while ebx != 0
      invoke StrDispose, [xdi].CHT_POLAR_SERIES_BACKUP.pName
      invoke StrDispose, [xdi].CHT_POLAR_SERIES_BACKUP.pDescription
      add xdi, sizeof(CHT_POLAR_SERIES_BACKUP)
      dec ebx
    .endw
    MemFree [xsi].pSeriesBackup
    m2z [xsi].pSeriesBackup
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.BackupRestore
; Purpose:    Write the saved values back to the chart. Strings change their owner.
; Arguments:  None.
; Return:     Nothing.

CHT_POL_WND_FLAGS equ CHT_WND_ANTIALIAS or CHT_WND_COLOR or CHT_WND_DATA_TOOLTIPS_SHOW or \
                      CHT_WND_PANABLE or CHT_WND_ZOOMABLE

Method ChartPolarSetup.BackupRestore, uses xbx xdi xsi
  local pItem:POINTER

  SetObject xsi
  mov xdi, [xsi].pOwner
  assume xdi:$ObjPtr(ChartPolarWnd)
  mov eax, [xsi].Backup.dFlags
  and eax, CHT_POL_WND_FLAGS
  and [xdi].dFlags, not (CHT_POL_WND_FLAGS)
  or [xdi].dFlags, eax
  m2m [xdi].dPolarFlags, [xsi].Backup.dPolarFlags, eax
  m2m DWORD ptr [xdi].fAngleZero, DWORD ptr [xsi].Backup.fAngleZero, eax
  m2m DWORD ptr [xdi].fRotation, DWORD ptr [xsi].Backup.fRotation, eax
  m2m DWORD ptr [xdi].fRingStep, DWORD ptr [xsi].Backup.fRingStep, eax
  invoke MemClone, addr [xdi].Colors, addr [xsi].Backup.Colors, sizeof(CHT_COLOR_CONFIG)

  invoke StrDispose, [xdi].ScaleX.pDescription
  invoke StrDispose, [xdi].ScaleX.pUnit
  invoke StrDispose, [xdi].ScaleY1.pDescription
  invoke StrDispose, [xdi].ScaleY1.pUnit
  invoke MemClone, addr [xdi].ScaleX, addr [xsi].Backup.AngleData, sizeof(CHT_SCALE_BASIC_DATA)
  invoke MemClone, addr [xdi].ScaleY1, addr [xsi].Backup.RadiusData, sizeof(CHT_SCALE_BASIC_DATA)
  m2z [xsi].Backup.AngleData.pDescription
  m2z [xsi].Backup.AngleData.pUnit
  m2z [xsi].Backup.RadiusData.pDescription
  m2z [xsi].Backup.RadiusData.pUnit

  m2m pItem, [xsi].pSeriesBackup, xax
  .if xax != NULL
    .ColForEach [xdi].Data, ebx
      assume xdi:$ObjPtr(ChartPolarSeries)
      mov xdi, xax
      mov xdx, pItem
      m2m [xdi].dFlags, [xdx].CHT_POLAR_SERIES_BACKUP.dFlags, eax
      invoke MemClone, addr [xdi].Setup, addr [xdx].CHT_POLAR_SERIES_BACKUP.Setup, sizeof(SeriesSetupXY)
      mov xdx, pItem
      invoke StrReplace, addr [xdi].pName, [xdx].CHT_POLAR_SERIES_BACKUP.pName
      mov xdx, pItem
      invoke StrReplace, addr [xdi].pDescription, [xdx].CHT_POLAR_SERIES_BACKUP.pDescription
      mov xdx, pItem
      m2z [xdx].CHT_POLAR_SERIES_BACKUP.pName
      m2z [xdx].CHT_POLAR_SERIES_BACKUP.pDescription
      add pItem, sizeof(CHT_POLAR_SERIES_BACKUP)
      mov xdi, [xsi].pOwner
      assume xdi:$ObjPtr(ChartPolarWnd)
    .ColNext
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.CtlsGet
; Purpose:    Read the setting of all tabs.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSetup.CtlsGet, uses xsi
  SetObject xsi
  .if [xsi].TabPlot.hWnd != 0
    OCall [xsi].TabPlot::ChartPolarTabPlot.CtlsGet
  .endif
  .if [xsi].TabAngle.hWnd != 0
    OCall [xsi].TabAngle::ChartPolarTabAngle.CtlsGet
  .endif
  .if [xsi].TabRadius.hWnd != 0
    OCall [xsi].TabRadius::ChartPolarTabRadius.CtlsGet
  .endif
  .if [xsi].TabSeries.hWnd != 0
    OCall [xsi].TabSeries::ChartPolarTabSeries.CtlsGet
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.CtlsSet
; Purpose:    Set the controls of all tabs.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSetup.CtlsSet, uses xsi
  SetObject xsi
  .if [xsi].TabPlot.hWnd != 0
    OCall [xsi].TabPlot::ChartPolarTabPlot.CtlsSet
  .endif
  .if [xsi].TabAngle.hWnd != 0
    OCall [xsi].TabAngle::ChartPolarTabAngle.CtlsSet
  .endif
  .if [xsi].TabRadius.hWnd != 0
    OCall [xsi].TabRadius::ChartPolarTabRadius.CtlsSet
  .endif
  .if [xsi].TabSeries.hWnd != 0
    OCall [xsi].TabSeries::ChartPolarTabSeries.CtlsSet
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.Done
; Purpose:    Finalize the ChartPolarSetup object.
; Arguments:  None.
; Return:     Nothing.

Method ChartPolarSetup.Done, uses xsi
  SetObject xsi
  OCall xsi.BackupFree
  OCall [xsi].IconImageList::MaskedImageList.Done
  OCall [xsi].TabPlot::ChartPolarTabPlot.Done
  OCall [xsi].TabAngle::ChartPolarTabAngle.Done
  OCall [xsi].TabRadius::ChartPolarTabRadius.Done
  OCall [xsi].TabSeries::ChartPolarTabSeries.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.Init
; Purpose:    Initialize the ChartPolarSetup object.
; Arguments:  Arg1: -> Owner object (ChartPolarWnd).
;             Arg2: Parent window HANDLE.
;             Arg3: ID of the selected chart element (CHT_ID_xxx or series index).
; Return:     Nothing.

Method ChartPolarSetup.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND, sdSelElementID:DWORD
  local dIconSize:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_CHT_POL_SETUP
  m2m [xsi].sdSelElementID, sdSelElementID, eax

  ;Tab icons: 16x16 at 96 DPI, scaled to the DPI of the chart
  mov xax, pOwner
  ChtDpiScale 16, xax
  mov dIconSize, eax
  lea xbx, [xsi].IconImageList
  OCall xbx::MaskedImageList.Init, xsi, dIconSize, dIconSize, 4
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SETUP")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_POLAR_ANGLE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_POLAR_RADIUS")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SERIESXY")

  OCall xsi.BackupCreate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartPolarSetup.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, WORD ptr wParam
  .if (ebx == IDOK) || (ebx == IDC_CHT_POL_PREVIEW_BTN)
    OCall xsi.Validate
    .if eax != FALSE
      OCall xsi.CtlsGet
      OCall [xsi].pOwner::ChartPolarWnd.Refresh
      .if ebx == IDOK
        OCall xsi.DestroyDialog, IDOK
      .else
        invoke UpdateWindow, [xsi].hParent              ;Recalculate the automatic values
        OCall xsi.CtlsSet
      .endif
    .endif
  .elseif ebx == IDCANCEL
    OCall xsi.BackupRestore
    OCall [xsi].pOwner::ChartPolarWnd.Refresh
    OCall xsi.DestroyDialog, IDCANCEL
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message. Create the tabs.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

ChtPolarAddTab macro TabObj:req, TabType:req, DialogID:req, TabText:req, IconIndex:req
  OCall [xsi].&TabObj&::&TabType&.Init, xbx, xdi, DialogID
  OCall [xsi].&TabObj&::&TabType&.Show
  invoke ShowWindow, [xsi].&TabObj&.hWnd, SW_HIDE
  invoke SendMessage, [xbx].$Obj(TabCtrl).hWnd, TCM_GETITEMCOUNT, 0, 0
  OCall xbx::TabCtrl.Insert, eax, [xsi].&TabObj&.hWnd, $OfsCStr(TabText), IconIndex
endm

Method ChartPolarSetup.OnInitDialog, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local CtrlSetup:DEF_TABCONTROL, dHasSeries:DWORD, hSelTab:HWND

  SetObject xsi
  lea xbx, [xsi].TabControl
  invoke MemClone, addr CtrlSetup, offset ChartPolarTabCtrl, sizeof DEF_TABCONTROL
  invoke MapDialogRect, [xsi].hWnd, addr CtrlSetup.sdPosX
  OCall xbx::TabCtrl.Init, xsi, [xsi].hWnd, addr [xsi].IconImageList, addr CtrlSetup

  ;Select the series before its tab is created
  mov xdi, [xsi].pOwner
  m2z dHasSeries
  .ColForEach [xdi].$Obj(ChartPolarWnd).Data, ebx
    .ifBitSet [xax].$Obj(ChartPolarSeries).dFlags, CHT_SERIES_SHOW_TAB
      mov dHasSeries, TRUE
      .if ebx == [xsi].sdSelElementID
        mov [xsi].TabSeries.pSeries, xax
      .endif
    .endif
  .ColNext

  lea xbx, [xsi].TabControl
  .ifBitSet [xdi].$Obj(ChartPolarWnd).dFlags, CHT_WND_SHOW_GENERAL_TAB
    ChtPolarAddTab TabPlot, ChartPolarTabPlot, IDD_CHT_POL_PLOT_TAB, "Plot", 0
  .endif
  .ifBitSet [xdi].$Obj(ChartPolarWnd).ScaleX.dFlags, CHT_SCALE_SHOW_TAB
    ChtPolarAddTab TabAngle, ChartPolarTabAngle, IDD_CHT_POL_ANGLE_TAB, "Angle", 1
  .endif
  .ifBitSet [xdi].$Obj(ChartPolarWnd).ScaleY1.dFlags, CHT_SCALE_SHOW_TAB
    ChtPolarAddTab TabRadius, ChartPolarTabRadius, IDD_CHT_POL_RADIUS_TAB, "Radius", 2
  .endif
  .if dHasSeries != FALSE
    ChtPolarAddTab TabSeries, ChartPolarTabSeries, IDD_CHT_POL_SERIES_TAB, "Series", 3
  .endif

  mov eax, [xsi].sdSelElementID
  mov xcx, [xsi].TabPlot.hWnd
  .if eax == CHT_ID_SCALEX
    mov xcx, [xsi].TabAngle.hWnd
  .elseif eax == CHT_ID_SCALEY1
    mov xcx, [xsi].TabRadius.hWnd
  .elseif SDWORD ptr eax >= 0
    mov xcx, [xsi].TabSeries.hWnd
  .endif
  mov hSelTab, xcx
  OCall xsi.SelectTab, hSelTab

  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.SelectTab
; Purpose:    Show a tab and hide all others.
; Arguments:  Arg1: Window HANDLE of the tab. If it is not found, the first tab is shown.
; Return:     Nothing.

Method ChartPolarSetup.SelectTab, uses xbx xdi xsi, hTab:HWND
  local TCI:TC_ITEM, dItems:DWORD, hShow:HWND, dShow:DWORD

  SetObject xsi
  mov xdi, [xsi].TabControl.hWnd
  mov dItems, $32($invoke(SendMessage, xdi, TCM_GETITEMCOUNT, 0, 0))
  m2z hShow
  m2z dShow
  xor ebx, ebx
  .while ebx < dItems
    mov TCI.mask_, TCIF_PARAM
    invoke SendMessage, xdi, TCM_GETITEM, ebx, addr TCI
    invoke ShowWindow, TCI.lParam, SW_HIDE
    mov xax, TCI.lParam
    .if (ebx == 0) || (xax == hTab)
      mov hShow, xax
      mov dShow, ebx
    .endif
    inc ebx
  .endw
  .if hShow != 0
    invoke SendMessage, xdi, TCM_SETCURSEL, dShow, 0
    invoke ShowWindow, hShow, SW_SHOW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartPolarSetup.Validate
; Purpose:    Check the input of all tabs. The first wrong control gets the focus.
; Arguments:  None.
; Return:     eax = TRUE if all values are valid.

Method ChartPolarSetup.Validate, uses xbx xdi xsi
  local pMessage:PSTRING, hWrong:HWND

  SetObject xsi
  xor ebx, ebx
  .if [xsi].TabAngle.hWnd != 0
    OCall [xsi].TabAngle::ChartPolarTabAngle.Validate
    mov pMessage, xcx
    mov ebx, eax
    mov xdi, [xsi].TabAngle.hWnd
  .endif
  .if (ebx == 0) && ([xsi].TabRadius.hWnd != 0)
    OCall [xsi].TabRadius::ChartPolarTabRadius.Validate
    mov pMessage, xcx
    mov ebx, eax
    mov xdi, [xsi].TabRadius.hWnd
  .endif
  .if ebx != 0
    OCall xsi.SelectTab, xdi
    mov hWrong, $invoke(GetDlgItem, xdi, ebx)
    invoke SetFocus, hWrong
    invoke SendMessage, hWrong, EM_SETSEL, 0, -1
    invoke MessageBox, [xsi].hWnd, pMessage, $OfsCStr("Polar Chart Setup"), MB_OK or MB_ICONWARNING
    xor eax, eax
  .else
    xor eax, eax
    inc eax
  .endif
MethodEnd
