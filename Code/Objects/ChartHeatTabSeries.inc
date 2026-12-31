; ==================================================================================================
; Title:      ChartHeatTabSeries.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of ChartHeatTabSeries objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================



; ==================================================================================================
;    ChartHeatTabSeries implementation
; ==================================================================================================

IDD_CHT_SER_HEAT_TAB              equ   5700
IDC_CHT_SER_HEAT_NAME_STC         equ   5701
IDC_CHT_SER_HEAT_NAME_EDT         equ   5702
IDC_CHT_SER_HEAT_DESC_STC         equ   5703
IDC_CHT_SER_HEAT_DESC_EDT         equ   5704
IDC_CHT_SER_HEAT_Y2_CHK           equ   5705
IDC_CHT_SER_HEAT_COLOR_GRP        equ   5710
IDC_CHT_SER_HEAT_SHOW_CHK         equ   5711
IDC_CHT_SER_HEAT_PALETTE_STC      equ   5712
IDC_CHT_SER_HEAT_PALETTE_CBO      equ   5713
IDC_CHT_SER_HEAT_REVERSE_CHK      equ   5714
IDC_CHT_SER_HEAT_MAXVAL_STC       equ   5715
IDC_CHT_SER_HEAT_MAXVAL_EDT       equ   5716
IDC_CHT_SER_HEAT_MAXVAL_CHK       equ   5717
IDC_CHT_SER_HEAT_MINVAL_STC       equ   5718
IDC_CHT_SER_HEAT_MINVAL_EDT       equ   5719
IDC_CHT_SER_HEAT_MINVAL_CHK       equ   5720
IDC_CHT_SER_HEAT_VALUE_GRP        equ   5730
IDC_CHT_SER_HEAT_VALUE_CHK        equ   5731
IDC_CHT_SER_HEAT_DECIMALS_STC     equ   5732
IDC_CHT_SER_HEAT_DECIMALS_EDT     equ   5733
IDC_CHT_SER_HEAT_DECIMALS_UDN     equ   5734

;Transfer the state of a checkbox to a flag and vice versa
ChtHeatChkGet macro CtlID:req, Flags:req, Bits:req
  invoke IsDlgButtonChecked, [xsi].hWnd, CtlID
  .if eax == BST_CHECKED
    BitSet Flags, Bits
  .else
    BitClr Flags, Bits
  .endif
endm

ChtHeatChkSet macro CtlID:req, Flags:req, Bits:req
  .ifBitSet Flags, Bits
    invoke CheckDlgButton, [xsi].hWnd, CtlID, BST_CHECKED
  .else
    invoke CheckDlgButton, [xsi].hWnd, CtlID, BST_UNCHECKED
  .endif
endm

;Write a limit of the color scale to its editbox, that is only enabled if the auto mode is off
ChtHeatLimitSet macro EditID:req, CheckID:req, Value:req, AutoBit:req
  fld Value
  invoke St0ToStr, xbx, 0, 7, f_NOR or f_TRIM
  fUnload
  invoke StrLRTrim, xbx, xbx
  invoke SetDlgItemText, [xsi].hWnd, EditID, xbx
  ChtHeatChkSet CheckID, [xdi].ScaleZ.dFlags, AutoBit
  mov dEnable, TRUE
  .ifBitSet [xdi].ScaleZ.dFlags, AutoBit
    mov dEnable, FALSE
  .endif
  invoke GetDlgItem, [xsi].hWnd, EditID
  invoke EnableWindow, xax, dEnable
endm

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.CtlsGet
; Purpose:    Read the setting of all controls.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatTabSeries.CtlsGet, uses xbx xdi xsi
  local cBuffer[1024]:CHR, dTranslated:DWORD

  SetObject xsi
  lea xbx, cBuffer
  mov xdi, [xsi].pOwner
  assume xdi:$ObjPtr(ChartHeatSeries)

  invoke StrDispose, [xdi].pName
  invoke GetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_NAME_EDT, xbx, lengthof cBuffer
  .if eax == 0
    xor eax, eax
  .else
    invoke StrNew, xbx
  .endif
  mov [xdi].pName, xax

  invoke StrDispose, [xdi].pDescription
  invoke GetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_DESC_EDT, xbx, lengthof cBuffer
  .if eax == 0
    xor eax, eax
  .else
    invoke StrNew, xbx
  .endif
  mov [xdi].pDescription, xax

  ChtHeatChkGet IDC_CHT_SER_HEAT_Y2_CHK, [xdi].dFlags, CHT_SERIES_USE_Y2
  ChtHeatChkGet IDC_CHT_SER_HEAT_SHOW_CHK, [xdi].dFlags, CHT_SERIES_SHOW_DEPICTION
  ChtHeatChkGet IDC_CHT_SER_HEAT_VALUE_CHK, [xdi].dFlags, CHT_SERIES_SHOW_MARKER

  invoke GetDlgItem, [xsi].hWnd, IDC_CHT_SER_HEAT_PALETTE_CBO
  invoke SendMessage, xax, CB_GETCURSEL, 0, 0
  .if eax <= CHTHEAT_PALETTE_LAST
    mov [xdi].Setup.dPalette, eax
  .endif
  ChtHeatChkGet IDC_CHT_SER_HEAT_REVERSE_CHK, [xdi].Setup.dReverse, TRUE

  invoke GetDlgItemInt, [xsi].hWnd, IDC_CHT_SER_HEAT_DECIMALS_EDT, addr dTranslated, FALSE
  .if dTranslated != FALSE
    .if eax <= CHTHEAT_DECIMALS_MAX
      mov [xdi].Setup.dDecimals, eax
    .endif
  .endif

  ;The limits are only read if the auto mode is off. Otherwise CalcScaleZ sets them
  ChtHeatChkGet IDC_CHT_SER_HEAT_MINVAL_CHK, [xdi].ScaleZ.dFlags, CHT_SCALE_AUTO_MIN
  .ifBitClr [xdi].ScaleZ.dFlags, CHT_SCALE_AUTO_MIN
    invoke GetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_MINVAL_EDT, xbx, lengthof cBuffer
    fldStr xbx
    fstp [xdi].ScaleZ.fSetupMin
  .endif
  ChtHeatChkGet IDC_CHT_SER_HEAT_MAXVAL_CHK, [xdi].ScaleZ.dFlags, CHT_SCALE_AUTO_MAX
  .ifBitClr [xdi].ScaleZ.dFlags, CHT_SCALE_AUTO_MAX
    invoke GetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_MAXVAL_EDT, xbx, lengthof cBuffer
    fldStr xbx
    fstp [xdi].ScaleZ.fSetupMax
  .endif

  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.CtlsSet
; Purpose:    Set the controls of the setup dialog.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatTabSeries.CtlsSet, uses xbx xdi xsi
  local cBuffer[256]:CHR, dEnable:DWORD

  SetObject xsi
  mov xdi, [xsi].pOwner
  assume xdi:$ObjPtr(ChartHeatSeries)

  invoke SetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_NAME_EDT, [xdi].pName
  invoke SetDlgItemText, [xsi].hWnd, IDC_CHT_SER_HEAT_DESC_EDT, [xdi].pDescription

  ChtHeatChkSet IDC_CHT_SER_HEAT_Y2_CHK, [xdi].dFlags, CHT_SERIES_USE_Y2
  invoke GetDlgItem, [xsi].hWnd, IDC_CHT_SER_HEAT_Y2_CHK
  .ifBitSet [xdi].dFlags, CHT_SERIES_SHOW_Y2_CHK
    invoke ShowWindow, xax, SW_SHOW
  .else
    invoke ShowWindow, xax, SW_HIDE
  .endif
  ChtHeatChkSet IDC_CHT_SER_HEAT_SHOW_CHK, [xdi].dFlags, CHT_SERIES_SHOW_DEPICTION
  ChtHeatChkSet IDC_CHT_SER_HEAT_VALUE_CHK, [xdi].dFlags, CHT_SERIES_SHOW_MARKER

  invoke GetDlgItem, [xsi].hWnd, IDC_CHT_SER_HEAT_PALETTE_CBO
  mov xbx, xax
  invoke SendMessage, xbx, CB_RESETCONTENT, 0, 0
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Viridis")       ;CHTHEAT_PALETTE_xxx order
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Inferno")
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Blues")
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Blue-White-Red")
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Rainbow")
  invoke SendMessage, xbx, CB_ADDSTRING, 0, $OfsCStr("Gray")
  invoke SendMessage, xbx, CB_SETCURSEL, [xdi].Setup.dPalette, 0
  ChtHeatChkSet IDC_CHT_SER_HEAT_REVERSE_CHK, [xdi].Setup.dReverse, TRUE

  invoke SetDlgItemInt, [xsi].hWnd, IDC_CHT_SER_HEAT_DECIMALS_EDT, [xdi].Setup.dDecimals, FALSE

  lea xbx, cBuffer
  OCall xdi::ChartHeatSeries.CalcScaleZ                                  ;Updates the setup values in auto mode
  ChtHeatLimitSet IDC_CHT_SER_HEAT_MINVAL_EDT, IDC_CHT_SER_HEAT_MINVAL_CHK, \
                  [xdi].ScaleZ.fSetupMin, CHT_SCALE_AUTO_MIN
  ChtHeatLimitSet IDC_CHT_SER_HEAT_MAXVAL_EDT, IDC_CHT_SER_HEAT_MAXVAL_CHK, \
                  [xdi].ScaleZ.fSetupMax, CHT_SCALE_AUTO_MAX

  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.Init
; Purpose:    Initialize the ChartHeatTabSeries object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> MaskedImageList.
; Return:     Nothing.

Method ChartHeatTabSeries.Init, uses xsi, pOwner:POINTER, hParent:HWND, pImageList:$ObjPtr(MaskedImageList)
  SetObject xsi
  TCall xsi::DialogModeless.Init, pOwner, hParent, IDD_CHT_SER_HEAT_TAB, \
                                  offset $ObjTmpl(Application).hActiveMlsDlg

  OCall pImageList::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SERIESHEAT")
  mov [xsi].dIconIndex, eax

  ;Create local copies
  ACall xsi.Init, pOwner
  mov xax, $OfsCStr("Heatmap")                          ;All heatmap series share one setup tab
  mov [xsi].pTabTitle, xax
  mov xcx, pOwner
  s2s [xsi].LocalSetup, [xcx].$Obj(ChartHeatSeries).Setup, xax, xdx
  m2m [xsi].dLocalZFlags, [xcx].$Obj(ChartHeatSeries).ScaleZ.dFlags, eax
  s2s [xsi].fLocalZMin, [xcx].$Obj(ChartHeatSeries).ScaleZ.fSetupMin, xax, xdx
  s2s [xsi].fLocalZMax, [xcx].$Obj(ChartHeatSeries).ScaleZ.fSetupMax, xax, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. The auto checkboxes enable or disable their
;             editbox.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChartHeatTabSeries.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx edi, WORD ptr wParam
  .if (edi == IDC_CHT_SER_HEAT_MINVAL_CHK) || (edi == IDC_CHT_SER_HEAT_MAXVAL_CHK)
    mov eax, edi
    dec eax                                             ;ID of the editbox
    mov xbx, $invoke(GetDlgItem, [xsi].hWnd, eax)
    invoke IsDlgButtonChecked, [xsi].hWnd, edi
    .if eax == BST_CHECKED
      invoke EnableWindow, xbx, FALSE
    .else
      invoke EnableWindow, xbx, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method ChartHeatTabSeries.OnInitDialog, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDC_CHT_SER_HEAT_DECIMALS_UDN
  invoke SendMessage, xax, UDM_SETRANGE32, 0, CHTHEAT_DECIMALS_MAX
  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChartHeatTabSeries.Restore
; Purpose:    Restore original values.
; Arguments:  None.
; Return:     Nothing.

Method ChartHeatTabSeries.Restore, uses xsi
  SetObject xsi

  ;Restore from local copies
  ACall xsi.Restore
  mov xcx, [xsi].pOwner
  s2s [xcx].$Obj(ChartHeatSeries).Setup, [xsi].LocalSetup, xax, xdx
  m2m [xcx].$Obj(ChartHeatSeries).ScaleZ.dFlags, [xsi].dLocalZFlags, eax
  s2s [xcx].$Obj(ChartHeatSeries).ScaleZ.fSetupMin, [xsi].fLocalZMin, xax, xdx
  s2s [xcx].$Obj(ChartHeatSeries).ScaleZ.fSetupMax, [xsi].fLocalZMax, xax, xdx
MethodEnd
