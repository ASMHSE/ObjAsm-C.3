; ==================================================================================================
; Title:      NeoDialog.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDialog objects: modal dialog based on NeoWindow.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Independent of Dialog.inc.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDialogClass, "OAC_NeoDialog"
else
  externdef szNeoDialogClass:CHR                        ;Defined in the object library
endif

;Kind of a control from a dialog resource (NEO_DLG_ITEM.dKind)
NDK_NATIVE            equ   0                           ;Control of Windows or of another library
NDK_PLAIN             equ   1                           ;Neo control, uses the rectangle as it is
NDK_RING              equ   2                           ;The focus ring is around the rectangle
NDK_CHECK             equ   3                           ;Focus ring, never narrower than its text
NDK_LABEL             equ   4
NDK_TAB               equ   5                           ;Only as high as its tabs
NDK_COMBO             equ   6                           ;The height in the resource includes the list
NDK_UPDOWN            equ   7                           ;Goes beside its field
NDK_BAR               equ   8                           ;Goes to the border of the dialog, see CCS_xxx
NDK_EXPANDER          equ   9                          ;NeoExpander

NEO_DLG_ITEM struct                                     ;Control from a dialog resource
  hWnd        HWND      ?
  sdX         SDWORD    ?                               ;Dialog units
  sdY         SDWORD    ?
  sdWidth     SDWORD    ?
  sdHeight    SDWORD    ?
  dKind       DWORD     ?                               ;NDK_xxx
NEO_DLG_ITEM ends
PNEO_DLG_ITEM typedef ptr NEO_DLG_ITEM


; --------------------------------------------------------------------------------------------------
; Object:     NeoDialog
; Purpose:    Implement a modal dialog that is painted like every NeoWindow: theme, DPI, caption.
; Notes:      - Created in code: a descendant creates its controls in Init, returns the size of the
;               content in GetIdealSize and arranges the controls in Layout.
;             - Created from a dialog resource, DIALOG or DIALOGEX: call InitRes instead of Init.
;                 - The controls of Windows are replaced by Neo controls, see GetResClass. Those that
;                   have no Neo counterpart stay, with the font and the colors of the theme.
;                 - Dialog units are converted with the message font for the current DPI, also when
;                   the DPI changes later. The FONT statement is not used.
;                 - In touch mode everything is stretched vertically, a button with the standard
;                   height of 14 units gets the height for touch.
;                 - The program needs MakeObjects for each Neo control that is used.
;                 - The style of the dialog and its menu are not used.
;                 - Buttons with BS_SPLITBUTTON, BS_COMMANDLINK or BS_PUSHLIKE become a NeoButton too.
;                 - GetControl returns the object of a control. Neo controls understand the messages
;                   of the Windows controls too.
;             - Show disables the parent, runs a message loop and returns the value that was passed to
;               EndDlg. Tab, arrow keys, Enter, Esc and the access keys work like in a Windows dialog.
;             - WM_COMMAND with IDOK or IDCANCEL ends the dialog. Redefine OnCommand for more.
;               Esc and the close button of the caption send IDCANCEL.
;             - dDefaultID is the button that is pressed with Enter.
;             - With WS_THICKFRAME the dialog has a size grip and can't get smaller than GetMinSize.
;             - The object can be shown again after Show has returned: the window stays, hidden.
;               Done destroys it.

Object NeoDialog, NeoDialogID, NeoWindow
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, PSTRING
  RedefineMethod    Layout
  VirtualMethod     CreateWnd,      HWND, PSTRING
  VirtualMethod     EndDlg,         XWORD
  VirtualMethod     FilterMsg,      PMSG
  VirtualMethod     Fit
  VirtualMethod     GetBaseUnits
  VirtualMethod     GetControl,     DWORD
  VirtualMethod     GetIdealSize,   PPOINT
  VirtualMethod     GetMinSize,     PPOINT
  VirtualMethod     GetResClass,    PSTRINGW, DWORD
  VirtualMethod     InitRes,        POINTER, HWND, PSTRING
  VirtualMethod     LoadTemplate,   POINTER
  VirtualMethod     Show
  VirtualMethod     UpdateDefault
  StaticMethod      Startup

  VirtualEvent      OnClose,        WM_CLOSE
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnCtlFace,      WM_CTLCOLOREDIT, WM_CTLCOLORLISTBOX
  VirtualEvent      OnCtlWindow,    WM_CTLCOLORSTATIC, WM_CTLCOLORBTN
  VirtualEvent      OnGetDefId,     DM_GETDEFID
  VirtualEvent      OnGetMinMax,    WM_GETMINMAXINFO
  VirtualEvent      OnNcDestroy,    WM_NCDESTROY
  VirtualEvent      OnNextDlgCtl,   WM_NEXTDLGCTL
  VirtualEvent      OnSetDefId,     DM_SETDEFID
  RedefineMethod    OnDpiChanged,   WPARAM, LPARAM
  RedefineMethod    OnSettingChange,WPARAM, LPARAM

  Private
  StaticMethod      GetKind,        PSTRINGW
  StaticMethod      SetCtlColors,   HDC, DWORD
  StaticMethod      SetDefaults,    HWND, HWND
  StaticMethod      SkipField,      POINTER
  PrivateEnd

  DefineVariable    hParent,        HWND,       0
  DefineVariable    dDefaultID,     DWORD,      IDOK    ;Default button
  DefineVariable    hLastFocus,     HWND,       0       ;Control that had the focus at the last check
  DefineVariable    dRunning,       DWORD,      FALSE   ;The message loop is running
  DefineVariable    xResult,        XWORD,      0       ;Result of Show
  Embed             ResItems,       DataCollection      ;NEO_DLG_ITEM, controls from a resource
  DefineVariable    sdResWidth,     SDWORD,     0       ;Size in dialog units, 0 = no resource
  DefineVariable    sdResHeight,    SDWORD,     0
  DefineVariable    dExpanders,     DWORD,      0       ;Number of NeoExpander controls
  DefineVariable    dDoneY,         DWORD,      0       ;Values of the last Layout with expanders
  DefineVariable    dDoneX,         DWORD,      0
  DefineVariable    dDoneTop,       DWORD,      0
  DefineVariable    dBaseX,         DWORD,      4       ;[pixel] 4 dialog units
  DefineVariable    dBaseY,         DWORD,      8       ;[pixel] 8 dialog units
  DefineVariable    dFontHeight,    DWORD,      8       ;As dBaseY, but not stretched for touch
  RedefineVariable  dWndState,      NWS_SIZEGRIP
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_EXP_LAYOUT        equ   WM_USER + 210               ;NEXM_LAYOUT of NeoExpander
NEO_EXP_SAVED         equ   WM_USER + 211               ;NEXM_GETSAVED

NEO_DLG_CLASS struct
  pName       PSTRINGW  ?
  dKind       DWORD     ?
NEO_DLG_CLASS ends

;Dialog resources contain WIDE strings in any build
CStrW wNeoClsBadge,        "OAC_NeoBadge"
CStrW wNeoClsButton,        "OAC_NeoButton"
CStrW wNeoClsCheckBox,      "OAC_NeoCheckBox"
CStrW wNeoClsColorBox,      "OAC_NeoColorComboBox"
CStrW wNeoClsComboBox,      "OAC_NeoComboBox"
CStrW wNeoClsComboBoxEx,    "OAC_NeoComboBoxEx"
CStrW wNeoClsDatePicker,   "OAC_NeoDatePicker"
CStrW wNeoClsEdit,          "OAC_NeoEdit"
CStrW wNeoClsGrid,          "OAC_NeoGrid"
CStrW wNeoClsSegments,        "OAC_NeoSegments"
CStrW wNeoClsRange,           "OAC_NeoRange"
CStrW wNeoClsPathBar,         "OAC_NeoPathBar"
CStrW wNeoClsChips,           "OAC_NeoChips"
CStrW wNeoClsGroupBox,      "OAC_NeoGroupBox"
CStrW wNeoClsHeader,       "OAC_NeoHeader"
CStrW wNeoClsHotKey,       "OAC_NeoHotKey"
CStrW wNeoClsIPAddress,    "OAC_NeoIPAddress"
CStrW wNeoClsImage,        "OAC_NeoImage"
CStrW wNeoClsLabel,         "OAC_NeoLabel"
CStrW wNeoClsLink,         "OAC_NeoLink"
CStrW wNeoClsList,          "OAC_NeoList"
CStrW wNeoClsListView,     "OAC_NeoListView"
CStrW wNeoClsMemo,         "OAC_NeoMemo"
CStrW wNeoClsMonthCal,     "OAC_NeoMonthCal"
CStrW wNeoClsPager,        "OAC_NeoPager"
CStrW wNeoClsPages,        "OAC_NeoPages"
CStrW wNeoClsProgress,     "OAC_NeoProgress"
CStrW wNeoClsPropertyGrid, "OAC_NeoPropertyGrid"
CStrW wNeoClsRadioButton,   "OAC_NeoRadioButton"
CStrW wNeoClsRebar,        "OAC_NeoRebar"
CStrW wNeoClsScrollBar,     "OAC_NeoScrollBar"
CStrW wNeoClsSlider,       "OAC_NeoSlider"
CStrW wNeoClsSplitter,     "OAC_NeoSplitter"
CStrW wNeoClsStatusBar,    "OAC_NeoStatusBar"
CStrW wNeoClsSwitch,       "OAC_NeoSwitch"
CStrW wNeoClsTab,           "OAC_NeoTab"
CStrW wNeoClsThrobber,     "OAC_NeoThrobber"
CStrW wNeoClsSpinner,      "OAC_NeoSpinner"
CStrW wNeoClsDocTab,       "OAC_NeoDocTab"
CStrW wNeoClsExpander,     "OAC_NeoExpander"
CStrW wNeoClsColorPanel,   "OAC_NeoColorPanel"
CStrW wNeoClsMessageBar,   "OAC_NeoMessageBar"
CStrW wNeoClsSuggestEdit,  "OAC_NeoSuggestEdit"
CStrW wNeoClsDock,         "OAC_NeoDock"
CStrW wNeoClsToolbar,      "OAC_NeoToolbar"
CStrW wNeoClsTextView,     "OAC_NeoTextView"
CStrW wNeoClsTreeView,     "OAC_NeoTreeView"
CStrW wNeoClsUpDown,       "OAC_NeoUpDown"
CStrW wNeoClsGauge,        "OAC_NeoGauge"
CStrW wNeoClsMeter,        "OAC_NeoMeter"
CStrW wNeoClsLevel,        "OAC_NeoLevel"
CStrW wNeoClsDigits,       "OAC_NeoDigits"
CStrW wNeoClsLamp,         "OAC_NeoLamp"
CStrW wNeoOrdinal,         "#%u"
CStrW wNeoWinButton,        "Button"
CStrW wNeoWinEdit,          "Edit"
CStrW wNeoWinStatic,        "Static"
CStrW wNeoWinListBox,       "ListBox"
CStrW wNeoWinScrollBar,     "ScrollBar"
CStrW wNeoWinComboBox,      "ComboBox"
CStrW wNeoWinComboBoxEx,    "ComboBoxEx32"
CStrW wNeoWinHotKey,       "msctls_hotkey32"
CStrW wNeoWinIPAddress,    "SysIPAddress32"
CStrW wNeoWinLink,         "SysLink"
CStrW wNeoWinProgress,     "msctls_progress32"
CStrW wNeoWinHeader,       "SysHeader32"
CStrW wNeoWinListView,     "SysListView32"
CStrW wNeoWinTreeView,     "SysTreeView32"
CStrW wNeoWinMonthCal,     "SysMonthCal32"
CStrW wNeoWinDatePicker,   "SysDateTimePick32"
CStrW wNeoWinPager,        "SysPager"
CStrW wNeoWinRebar,        "ReBarWindow32"
CStrW wNeoWinStatusBar,    "msctls_statusbar32"
CStrW wNeoWinToolbar,      "ToolbarWindow32"
CStrW wNeoWinSlider,       "msctls_trackbar32"
CStrW wNeoWinUpDown,       "msctls_updown32"
CStrW wNeoWinTab,           "SysTabControl32"

.const
align ALIGN_DATA
;Class numbers 80h - 85h in dialog resources
NeoDlgAtoms           PSTRINGW  offset wNeoWinButton, offset wNeoWinEdit, offset wNeoWinStatic
                      PSTRINGW  offset wNeoWinListBox, offset wNeoWinScrollBar, offset wNeoWinComboBox
NeoDlgClasses                      NEO_DLG_CLASS {offset wNeoClsBadge, NDK_PLAIN}
         NEO_DLG_CLASS {offset wNeoClsButton, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsCheckBox, NDK_CHECK}
                      NEO_DLG_CLASS {offset wNeoClsColorBox, NDK_COMBO}
                      NEO_DLG_CLASS {offset wNeoClsComboBox, NDK_COMBO}
                      NEO_DLG_CLASS {offset wNeoClsComboBoxEx, NDK_COMBO}
                      NEO_DLG_CLASS {offset wNeoClsDatePicker, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsEdit, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsGrid, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsSegments, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsRange, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsPathBar, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsChips, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsGroupBox, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsHeader, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsHotKey, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsIPAddress, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsImage, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsLabel, NDK_LABEL}
                      NEO_DLG_CLASS {offset wNeoClsLink, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsList, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsListView, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsMemo, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsMonthCal, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsPager, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsPages, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsProgress, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsPropertyGrid, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsRadioButton, NDK_CHECK}
                      NEO_DLG_CLASS {offset wNeoClsRebar, NDK_BAR}
                      NEO_DLG_CLASS {offset wNeoClsScrollBar, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsSlider, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsSplitter, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsStatusBar, NDK_BAR}
                      NEO_DLG_CLASS {offset wNeoClsSwitch, NDK_CHECK}
                      NEO_DLG_CLASS {offset wNeoClsTab, NDK_TAB}
                      NEO_DLG_CLASS {offset wNeoClsThrobber, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsSpinner, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsDocTab, NDK_TAB}
                      NEO_DLG_CLASS {offset wNeoClsExpander, NDK_EXPANDER}
                      NEO_DLG_CLASS {offset wNeoClsColorPanel, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsMessageBar, NDK_BAR}
                      NEO_DLG_CLASS {offset wNeoClsSuggestEdit, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsDock, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsToolbar, NDK_BAR}
                      NEO_DLG_CLASS {offset wNeoClsTextView, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsTreeView, NDK_RING}
                      NEO_DLG_CLASS {offset wNeoClsUpDown, NDK_UPDOWN}
                      NEO_DLG_CLASS {offset wNeoClsGauge, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsMeter, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsLevel, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsDigits, NDK_PLAIN}
                      NEO_DLG_CLASS {offset wNeoClsLamp, NDK_PLAIN}
NEO_DLG_CLASSES       equ   ($ - NeoDlgClasses)/sizeof(NEO_DLG_CLASS)

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.CreateWnd
; Purpose:    Create the hidden window. A descendant with another kind of window redefines it.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> Title.
; Return:     xax = Window HANDLE.

Method NeoDialog.CreateWnd,, hParentWnd:HWND, pTitle:PSTRING
  local Rct:RECT

  invoke MemZero, addr Rct, sizeof(RECT)
  .if hParentWnd != 0
    invoke GetWindowRect, hParentWnd, addr Rct          ;Same monitor => same DPI
  .endif
  invoke CreateWindowEx, WS_EX_DLGMODALFRAME or WS_EX_CONTROLPARENT, \
                         offset szNeoDialogClass, pTitle, \
                         WS_POPUP or WS_CAPTION or WS_SYSMENU or WS_CLIPCHILDREN, \
                         Rct.left, Rct.top, 320, 200, hParentWnd, 0, hInstance, pSelf
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Done
; Purpose:    Destroy the window and finalize the NeoDialog object. Descendants finalize their controls
;             before they call it.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0
    invoke DestroyWindow, [xsi].hWnd                    ;OnNcDestroy resets hWnd
  .endif
  OCall [xsi].ResItems::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.EndDlg
; Purpose:    End the message loop of Show.
; Arguments:  Arg1: Result of Show.
; Return:     Nothing.

Method NeoDialog.EndDlg, uses xsi, xValue:XWORD
  SetObject xsi
  .if [xsi].dRunning != FALSE
    m2m [xsi].xResult, xValue, xax
    m2z [xsi].dRunning
    invoke PostMessage, [xsi].hWnd, WM_NULL, 0, 0       ;Leave GetMessage
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.FilterMsg
; Purpose:    Look at a message before the dialog gets it. Descendants redefine it for own
;             shortcuts.
; Arguments:  Arg1: -> MSG.
; Return:     eax = TRUE if the message is done.

Method NeoDialog.FilterMsg,, pMsg:PMSG
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Fit
; Purpose:    Give the window the size of the content. Call it again if the content has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.Fit, uses xbx xdi xsi
  local DlgSize:POINT, WRect:RECT, CRect:RECT

  SetObject xsi
  ;Size of the window: content + caption + border
  invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0   ;Height of the caption
  OCall xsi.GetIdealSize, addr DlgSize
  invoke GetWindowRect, [xsi].hWnd, addr WRect
  invoke GetClientRect, [xsi].hWnd, addr CRect
  mov ebx, WRect.right
  sub ebx, WRect.left
  sub ebx, CRect.right
  add ebx, DlgSize.x                                     ;ebx = width
  mov edi, WRect.bottom
  sub edi, WRect.top
  sub edi, CRect.bottom
  add edi, DlgSize.y
  add edi, [xsi].dCaptionHeight
  add edi, [xsi].dBarHeight                             ;edi = height
  invoke SetWindowPos, [xsi].hWnd, NULL, 0, 0, ebx, edi, \
                       SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetBaseUnits
; Purpose:    Calculate the size of the dialog units for the font of the theme.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.GetBaseUnits, uses xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, TM:TEXTMETRIC, Info:MONITORINFO, sdSpace:SDWORD

  SetObject xsi
  .if [xsi].pTheme != NULL
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    mov edx, [xsi].dDpi
    OCall [xsi].pTheme::NeoTheme.GetFont, edx
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextMetrics, hDC, addr TM
    invoke GetTextExtentPoint32, hDC, \
                                 $OfsCStr("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"), \
                                 52, addr TextSize
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
    ;Average width as Windows calculates it: (width/26 + 1)/2
    mov eax, TextSize.x
    xor edx, edx
    mov ecx, 26
    div ecx
    inc eax
    shr eax, 1
    mov [xsi].dBaseX, eax
    mov eax, TM.tmHeight
    mov [xsi].dBaseY, eax
    mov [xsi].dFontHeight, eax
    mov xcx, [xsi].pTheme
    .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
      OCall xsi.Scale, NEO_TARGET_TOUCH
      invoke MulDiv, eax, 8, 14                         ;14 units are the height of a button
      .if eax > [xsi].dBaseY
        mov [xsi].dBaseY, eax
        ;A high dialog is stretched only as far as it fits on the monitor
        mov Info.cbSize, sizeof(MONITORINFO)
        mov xdx, $invoke(MonitorFromWindow, [xsi].hWnd, MONITOR_DEFAULTTONEAREST)
        invoke GetMonitorInfo, xdx, addr Info
        .if eax != FALSE && [xsi].sdResHeight != 0
          OCall xsi.Scale, NEO_TARGET_TOUCH + 16        ;Caption and borders
          mov ecx, Info.rcWork.bottom
          sub ecx, Info.rcWork.top
          sub ecx, eax
          mov sdSpace, ecx
          invoke MulDiv, sdSpace, 8, [xsi].sdResHeight
          uMin eax, [xsi].dBaseY, eax
          uMax eax, [xsi].dFontHeight, eax
          mov [xsi].dBaseY, eax
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetControl
; Purpose:    Return the object of a Neo control.
; Arguments:  Arg1: Control ID.
; Return:     xax -> Object or NULL.

Method NeoDialog.GetControl,, dCtlID:DWORD
  SetObject xcx
  invoke GetDlgItem, [xcx].hWnd, dCtlID
  .if xax != 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetIdealSize
; Purpose:    Return the size of the content. Descendants without a dialog resource redefine it.
; Arguments:  Arg1: -> POINT that receives width and height in pixels, without caption.
; Return:     Nothing.

Method NeoDialog.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  .if [xsi].sdResWidth != 0
    OCall xsi.GetBaseUnits
    mov [xbx].POINT.x, $32($invoke(MulDiv, [xsi].sdResWidth, [xsi].dBaseX, 4))
    mov [xbx].POINT.y, $32($invoke(MulDiv, [xsi].sdResHeight, [xsi].dBaseY, 8))
    .if [xsi].dExpanders != 0
      xor edi, edi
      .while edi < [xsi].ResItems.dCount
        OCall [xsi].ResItems::DataCollection.ItemAt, edi
        .if [xax].NEO_DLG_ITEM.dKind == NDK_EXPANDER
          invoke SendMessage, [xax].NEO_DLG_ITEM.hWnd, NEO_EXP_SAVED, 0, 0
          sub [xbx].POINT.y, eax
        .endif
        inc edi
      .endw
    .endif
  .else
    mov [xbx].POINT.x, $32($OCall(xsi.Scale, 320))
    mov [xbx].POINT.y, $32($OCall(xsi.Scale, 160))
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetKind
; Purpose:    Return how a control has to be placed. pSelf is not used.
; Arguments:  Arg1: -> Window class name, WIDE.
; Return:     eax = NDK_xxx.

Method NeoDialog.GetKind, uses xbx xdi, pClass:PSTRINGW
  lea xdi, NeoDlgClasses
  xor ebx, ebx
  .while ebx < NEO_DLG_CLASSES
    invoke StrICompW, [xdi].NEO_DLG_CLASS.pName, pClass
    .if eax == 0
      mov eax, [xdi].NEO_DLG_CLASS.dKind
      ExitMethod
    .endif
    add xdi, sizeof(NEO_DLG_CLASS)
    inc ebx
  .endw
  mov eax, NDK_NATIVE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetMinSize
; Purpose:    Return the smallest size of the content if the user can change the size. Redefine it
;             for a smaller one.
; Arguments:  Arg1: -> POINT that receives width and height in pixels, without caption.
; Return:     Nothing.

Method NeoDialog.GetMinSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.GetIdealSize, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.GetResClass
; Purpose:    Replace a window class of a dialog resource. Descendants can redefine it.
; Arguments:  Arg1: -> Window class name in the resource, WIDE.
;             Arg2: Style of the control.
; Return:     xax -> Class name to use, WIDE. Arg1 = no replacement.

Method NeoDialog.GetResClass, uses xbx xdi, pClass:PSTRINGW, dStyle:DWORD
  mov ebx, dStyle
  mov xdi, pClass                                       ;Result

  invoke StrICompW, pClass, offset wNeoWinButton
  .if eax == 0
    .if !(ebx & (BS_ICON or BS_BITMAP))
      mov eax, ebx
      and ebx, BS_TYPEMASK
      .if ebx == BS_PUSHBUTTON || ebx == BS_DEFPUSHBUTTON || ebx >= 0Ch  ;BS_SPLITBUTTON, BS_COMMANDLINK
        mov xdi, offset wNeoClsButton
      .elseif (eax & BS_PUSHLIKE) && ebx != BS_GROUPBOX && ebx <= BS_AUTORADIOBUTTON
        mov xdi, offset wNeoClsButton
      .elseif ebx == BS_RADIOBUTTON || ebx == BS_AUTORADIOBUTTON
        mov xdi, offset wNeoClsRadioButton
      .elseif ebx == BS_GROUPBOX
        mov xdi, offset wNeoClsGroupBox
      .elseif ebx <= BS_AUTO3STATE
        mov xdi, offset wNeoClsCheckBox
      .endif
    .endif
  .endif

  invoke StrICompW, pClass, offset wNeoWinEdit
  .if eax == 0
    .if !(ebx & (ES_UPPERCASE or ES_LOWERCASE))
      mov xdi, offset wNeoClsEdit
      .if ebx & ES_MULTILINE
        mov xdi, offset wNeoClsMemo
      .endif
    .endif
  .endif

  invoke StrICompW, pClass, offset wNeoWinStatic
  .if eax == 0
    and ebx, SS_TYPEMASK
    .if ebx <= SS_RIGHT || ebx == SS_SIMPLE || ebx == SS_LEFTNOWORDWRAP
      mov xdi, offset wNeoClsLabel
    .elseif ebx != SS_OWNERDRAW && ebx != SS_USERITEM && ebx <= SS_ETCHEDFRAME
      mov xdi, offset wNeoClsImage                      ;Icon, bitmap, metafile, shape
    .endif
  .endif

  invoke StrICompW, pClass, offset wNeoWinListBox
  .if eax == 0
    .if !(ebx & (LBS_MULTICOLUMN or LBS_NODATA or LBS_OWNERDRAWFIXED or LBS_OWNERDRAWVARIABLE))
      mov xdi, offset wNeoClsList
    .endif
  .endif

  invoke StrICompW, pClass, offset wNeoWinScrollBar
  .if eax == 0
    .if !(ebx & (SBS_SIZEBOX or SBS_SIZEGRIP))
      mov xdi, offset wNeoClsScrollBar
    .endif
  .endif

  ;Not CBS_SIMPLE, owner draw, upper and lower case
  mov eax, ebx
  and eax, CBS_DROPDOWNLIST
  .if eax != CBS_SIMPLE && !(ebx & 6030h)
    invoke StrICompW, pClass, offset wNeoWinComboBox
    .if eax == 0
      mov xdi, offset wNeoClsComboBox
    .endif
    invoke StrICompW, pClass, offset wNeoWinComboBoxEx
    .if eax == 0
      mov xdi, offset wNeoClsComboBoxEx
    .endif
  .endif

  invoke StrICompW, pClass, offset wNeoWinHotKey
  .if eax == 0
    mov xdi, offset wNeoClsHotKey
  .endif

  invoke StrICompW, pClass, offset wNeoWinIPAddress
  .if eax == 0
    mov xdi, offset wNeoClsIPAddress
  .endif

  invoke StrICompW, pClass, offset wNeoWinLink
  .if eax == 0
    mov xdi, offset wNeoClsLink
  .endif

  invoke StrICompW, pClass, offset wNeoWinProgress
  .if eax == 0
    mov xdi, offset wNeoClsProgress
  .endif

  invoke StrICompW, pClass, offset wNeoWinHeader
  .if eax == 0
    mov xdi, offset wNeoClsHeader
  .endif

  invoke StrICompW, pClass, offset wNeoWinListView
  .if eax == 0
    mov xdi, offset wNeoClsListView
  .endif

  invoke StrICompW, pClass, offset wNeoWinTreeView
  .if eax == 0
    mov xdi, offset wNeoClsTreeView
  .endif

  invoke StrICompW, pClass, offset wNeoWinMonthCal
  .if eax == 0
    mov xdi, offset wNeoClsMonthCal
  .endif

  invoke StrICompW, pClass, offset wNeoWinDatePicker
  .if eax == 0
    mov xdi, offset wNeoClsDatePicker
  .endif

  invoke StrICompW, pClass, offset wNeoWinPager
  .if eax == 0
    mov xdi, offset wNeoClsPager
  .endif

  invoke StrICompW, pClass, offset wNeoWinRebar
  .if eax == 0
    mov xdi, offset wNeoClsRebar
  .endif

  invoke StrICompW, pClass, offset wNeoWinStatusBar
  .if eax == 0
    mov xdi, offset wNeoClsStatusBar
  .endif

  invoke StrICompW, pClass, offset wNeoWinToolbar
  .if eax == 0
    mov xdi, offset wNeoClsToolbar
  .endif

  invoke StrICompW, pClass, offset wNeoWinSlider
  .if eax == 0
    mov xdi, offset wNeoClsSlider
  .endif

  invoke StrICompW, pClass, offset wNeoWinUpDown
  .if eax == 0
    mov xdi, offset wNeoClsUpDown
  .endif

  invoke StrICompW, pClass, offset wNeoWinTab
  .if eax == 0
    .if !(ebx & 2080h)                                  ;TCS_VERTICAL, TCS_OWNERDRAWFIXED
      mov xdi, offset wNeoClsTab
    .endif
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Init
; Purpose:    Create the hidden window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> Title.
; Return:     Nothing.

Method NeoDialog.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, pTitle:PSTRING
  SetObject xsi
  m2m [xsi].hParent, hParentWnd, xax
  OCall [xsi].ResItems::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  OCall xsi.CreateWnd, hParentWnd, pTitle
  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.InitRes
; Purpose:    Create the hidden window and its controls from a dialog resource.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> Name of the resource or MAKEINTRESOURCE value.
; Return:     eax = TRUE if everything was created.

Method NeoDialog.InitRes, uses xbx xsi, pOwner:POINTER, hParentWnd:HWND, pResName:PSTRING
  SetObject xsi
  DCall xsi::NeoDialog.Init, pOwner, hParentWnd, NULL
  xor ebx, ebx
  .if [xsi].hWnd != 0
    invoke FindResource, hInstance, pResName, RT_DIALOG
    .if xax != 0
      invoke LoadResource, hInstance, xax
      .if xax != 0
        invoke LockResource, xax
        .if xax != NULL
          mov ebx, $32($OCall(xsi.LoadTemplate, xax))
        .endif
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Layout
; Purpose:    Arrange the controls of a dialog resource.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.Layout, uses xbx xdi xsi
  local WRect:RECT, Rct:RECT, IdealSize:POINT, dRing:DWORD, hFont:HFONT, dIndex:DWORD

  SetObject xsi
  .if [xsi].ResItems.dCount != 0
    OCall xsi.GetBaseUnits
    OCall xsi.GetWorkRect, addr WRect
    .if [xsi].dExpanders != 0
      ;An expander has changed the height of the window: everything is in place already
      mov eax, [xsi].dBaseX
      mov ecx, [xsi].dBaseY
      mov edx, WRect.top
      .if eax == [xsi].dDoneX && ecx == [xsi].dDoneY && edx == [xsi].dDoneTop
        ExitMethod
      .endif
      mov [xsi].dDoneX, eax
      mov [xsi].dDoneY, ecx
      mov [xsi].dDoneTop, edx
    .endif
    mov dRing, $32($OCall(xsi.Scale, 3))
    mov edx, [xsi].dDpi
    OCall [xsi].pTheme::NeoTheme.GetFont, edx
    mov hFont, xax
    m2z dIndex
    .while TRUE
      mov eax, dIndex
      .break .if eax >= [xsi].ResItems.dCount
      OCall [xsi].ResItems::DataCollection.ItemAt, eax
      mov xbx, xax
      assume xbx:PNEO_DLG_ITEM

      ;Dialog units => pixels
      mov Rct.left, $32($invoke(MulDiv, [xbx].sdX, [xsi].dBaseX, 4))
      mov Rct.top, $32($invoke(MulDiv, [xbx].sdY, [xsi].dBaseY, 8))
      mov eax, [xbx].sdX
      add eax, [xbx].sdWidth
      mov Rct.right, $32($invoke(MulDiv, eax, [xsi].dBaseX, 4))
      mov eax, [xbx].sdY
      add eax, [xbx].sdHeight
      mov Rct.bottom, $32($invoke(MulDiv, eax, [xsi].dBaseY, 8))
      mov eax, WRect.top
      add Rct.top, eax
      add Rct.bottom, eax

      .if [xbx].dKind == NDK_NATIVE
        invoke SendMessage, [xbx].hWnd, WM_SETFONT, hFont, TRUE
      .elseif [xbx].dKind == NDK_LABEL
        .if [xbx].sdHeight < 16                         ;One line: keep it beside its field in touch
          mov edi, Rct.top                              ;  mode too
          add edi, Rct.bottom
          mov eax, $32($invoke(MulDiv, [xbx].sdHeight, [xsi].dFontHeight, 8))
          sub edi, eax
          sar edi, 1
          mov Rct.top, edi
          add edi, eax
          mov Rct.bottom, edi
        .endif
      .elseif [xbx].dKind != NDK_PLAIN && [xbx].dKind != NDK_UPDOWN && [xbx].dKind != NDK_BAR
        invoke GetWindowLongPtr, [xbx].hWnd, GWLP_USERDATA
        .if xax != NULL
          mov xdi, xax
          OCall xdi::NeoControl.GetIdealSize, addr IdealSize
          .if [xbx].dKind == NDK_TAB
            mov eax, Rct.top
            add eax, IdealSize.y
            mov Rct.bottom, eax
          .else
            mov edi, dRing
            GrowRect Rct, edi
            .if [xbx].dKind == NDK_CHECK
              OCall xsi.Scale, 4                        ;The mark starts at the rectangle
              sub Rct.left, eax
              mov eax, Rct.left
              add eax, IdealSize.x
              .if SDWORD ptr eax > Rct.right
                mov Rct.right, eax
              .endif
            .endif
          .endif
        .endif
      .endif

      mov eax, Rct.left
      sub Rct.right, eax
      mov eax, Rct.top
      sub Rct.bottom, eax
      invoke SetWindowPos, [xbx].hWnd, NULL, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                           SWP_NOZORDER or SWP_NOACTIVATE
      .if [xbx].dKind == NDK_BAR
        invoke SendMessage, [xbx].hWnd, WM_SIZE, 0, 0   ;It finds its place itself
      .elseif [xbx].dKind == NDK_UPDOWN
        ;With UDS_ALIGNxxx it goes beside its field now
        invoke SendMessage, [xbx].hWnd, UDM_GETBUDDY, 0, 0
        invoke SendMessage, [xbx].hWnd, UDM_SETBUDDY, xax, 0
      .endif
      assume xbx:NOTHING
      inc dIndex
    .endw

    ;All areas are open now. Close them, an inner one before the outer one
    .if [xsi].dExpanders != 0
      mov edi, [xsi].ResItems.dCount
      .while edi != 0
        dec edi
        OCall [xsi].ResItems::DataCollection.ItemAt, edi
        .if [xax].NEO_DLG_ITEM.dKind == NDK_EXPANDER
          invoke SendMessage, [xax].NEO_DLG_ITEM.hWnd, NEO_EXP_LAYOUT, 0, 0
        .endif
      .endw
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.LoadTemplate
; Purpose:    Create the controls of a dialog template and set the title.
; Arguments:  Arg1: -> DLGTEMPLATE or DLGTEMPLATEEX.
; Return:     eax = TRUE if all controls were created.

Method NeoDialog.LoadTemplate, uses xbx xdi xsi, pTemplate:POINTER
  local dExtended:DWORD, dCount:DWORD, dStyle:DWORD, dExStyle:DWORD, dCtlID:DWORD
  local pClass:PSTRINGW, pTitle:PSTRINGW, Item:NEO_DLG_ITEM, dResult:DWORD, wName[16]:CHRW

  SetObject xsi
  mov dResult, TRUE
  mov xbx, pTemplate
  m2z dExtended
  .if DWORD ptr [xbx] == 0FFFF0001h                     ;DLGTEMPLATEEX: version 1, signature
    mov dExtended, TRUE
    mov eax, DWORD ptr [xbx + 12]
    add xbx, 16
  .else
    mov eax, DWORD ptr [xbx]
    add xbx, 8
  .endif
  mov dStyle, eax
  movzx eax, WORD ptr [xbx]                             ;Number of controls, x, y, width, height
  mov dCount, eax
  movsx eax, SWORD ptr [xbx + 6]
  mov [xsi].sdResWidth, eax
  movsx eax, SWORD ptr [xbx + 8]
  mov [xsi].sdResHeight, eax
  add xbx, 10
  mov xbx, $OCall(xsi.SkipField, xbx)                   ;Menu
  mov xbx, $OCall(xsi.SkipField, xbx)                   ;Window class
  invoke SetWindowTextW, [xsi].hWnd, xbx
  mov xbx, $OCall(xsi.SkipField, xbx)                   ;Title
  .ifBitSet dStyle, DS_SETFONT
    add xbx, 2                                          ;Size
    .if dExtended != FALSE
      add xbx, 4                                        ;Weight, italic, character set
    .endif
    mov xbx, $OCall(xsi.SkipField, xbx)                 ;Font name
  .endif

  .while dCount != 0
    add xbx, 3
    and xbx, -4                                         ;Each control starts at a DWORD
    .if dExtended != FALSE
      add xbx, 4                                        ;Help ID
      m2m dExStyle, DWORD ptr [xbx], eax
      m2m dStyle, DWORD ptr [xbx + 4], eax
    .else
      m2m dStyle, DWORD ptr [xbx], eax
      m2m dExStyle, DWORD ptr [xbx + 4], eax
    .endif
    movsx eax, SWORD ptr [xbx + 8]
    mov Item.sdX, eax
    movsx eax, SWORD ptr [xbx + 10]
    mov Item.sdY, eax
    movsx eax, SWORD ptr [xbx + 12]
    mov Item.sdWidth, eax
    movsx eax, SWORD ptr [xbx + 14]
    mov Item.sdHeight, eax
    .if dExtended != FALSE
      mov eax, DWORD ptr [xbx + 16]
      add xbx, 20
    .else
      movzx eax, WORD ptr [xbx + 16]
      add xbx, 18
    .endif
    mov dCtlID, eax

    ;Window class, a name or a number
    mov pClass, xbx
    .if WORD ptr [xbx] == 0FFFFh
      movzx eax, WORD ptr [xbx + 2]
      sub eax, 80h
      .if eax < 6
        lea xdx, NeoDlgAtoms
        mov xax, [xdx + sizeof(POINTER)*xax]
        mov pClass, xax
      .endif
    .endif
    mov xbx, $OCall(xsi.SkipField, xbx)
    mov pTitle, xbx
    mov xbx, $OCall(xsi.SkipField, xbx)
    movzx eax, WORD ptr [xbx]                           ;Creation data
    lea xbx, [xbx + xax + 2]

    mov pClass, $OCall(xsi.GetResClass, pClass, dStyle)
    mov Item.dKind, $32($OCall(xsi.GetKind, pClass))
    .if eax == NDK_COMBO
      mov Item.dKind, NDK_RING
      .if Item.sdHeight > 20
        mov Item.sdHeight, 14                           ;Height of the field
      .endif
    .endif
    .if eax != NDK_NATIVE
      invoke StrICompW, pClass, offset wNeoClsMemo
      .if eax == 0 && (dStyle & WS_HSCROLL)
        BitSet dStyle, ES_AUTOHSCROLL                   ;Long lines are not broken
      .endif
      ;Neo controls paint their borders and scrollbars themselves
      invoke StrICompW, pClass, offset wNeoClsList
      .if eax == 0                                      ;Its scrollbar needs the style
        BitClr dStyle, WS_CAPTION or WS_THICKFRAME or WS_VSCROLL
      .else
        BitClr dStyle, WS_CAPTION or WS_THICKFRAME or WS_HSCROLL or WS_VSCROLL
      .endif
      BitClr dExStyle, WS_EX_CLIENTEDGE or WS_EX_STATICEDGE or WS_EX_DLGMODALFRAME
      invoke StrICompW, pClass, offset wNeoClsLabel
      .if eax == 0
        mov eax, dStyle
        and eax, SS_TYPEMASK
        .if eax > SS_RIGHT
          BitClr dStyle, SS_TYPEMASK
        .endif
      .endif
      invoke StrICompW, pClass, offset wNeoClsButton
      .if eax == 0
        mov eax, dStyle
        and eax, BS_TYPEMASK
        .if eax == BS_DEFPUSHBUTTON || eax == 0Dh || eax == 0Fh ;BS_DEFSPLITBUTTON, BS_DEFCOMMANDLINK
          m2m [xsi].dDefaultID, dCtlID, eax
        .endif
      .endif
    .endif

    ;The name of an icon or bitmap can be a number
    invoke StrICompW, pClass, offset wNeoClsImage
    .if eax == 0
      mov xax, pTitle
      .if WORD ptr [xax] == 0FFFFh
        movzx eax, WORD ptr [xax + 2]
        invoke wsprintfW, addr wName, offset wNeoOrdinal, eax
        lea xax, wName
        mov pTitle, xax
      .endif
    .endif

    mov eax, dStyle
    or eax, WS_CHILD
    mov edi, dCtlID
    invoke CreateWindowExW, dExStyle, pClass, pTitle, eax, 0, 0, 0, 0, \
                            [xsi].hWnd, xdi, hInstance, NULL
    .if xax != 0
      mov Item.hWnd, xax
      .if Item.dKind == NDK_EXPANDER
        inc [xsi].dExpanders
        m2z [xsi].dDoneX
      .endif
      MemAlloc sizeof(NEO_DLG_ITEM)
      .if xax != NULL
        mov xdi, xax
        invoke MemClone, xdi, addr Item, sizeof(NEO_DLG_ITEM)
        OCall [xsi].ResItems::DataCollection.Insert, xdi
      .endif
    .else
      m2z dResult                                       ;Unknown window class: MakeObjects is missing
    .endif
    dec dCount
  .endw
  OCall xsi.Fit                                         ;The controls get their sizes now
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDialog.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDCANCEL, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDialog.OnCommand,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == IDOK || eax == IDCANCEL
    OCall xcx.EndDlg, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnCtlFace, NeoDialog.OnCtlWindow
; Purpose:    Event procedures for WM_CTLCOLORxxx messages. Give controls of Windows the colors of
;             the theme.
; Arguments:  Arg1: First message parameter, HDC.
;             Arg2: Second message parameter, HWND of the control.
; Return:     xax = Background brush.

Method NeoDialog.OnCtlFace,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetCtlColors, HDC ptr wParam, NTC_FACE
MethodEnd

Method NeoDialog.OnCtlWindow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetCtlColors, HDC ptr wParam, NTC_WINDOW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message.
; Arguments:  Arg1: First message parameter, new DPI.
;             Arg2: Second message parameter, -> RECT proposed by Windows.
; Return:     eax = Zero.

Method NeoDialog.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiChanged, wParam, lParam
  OCall xsi.Fit                                         ;Fonts don't grow exactly like the DPI
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnGetDefId, NeoDialog.OnSetDefId
; Purpose:    Event procedures for DM_GETDEFID and DM_SETDEFID messages. IsDialogMessage uses them.
; Arguments:  Arg1: First message parameter, control ID.
;             Arg2: Second message parameter.
; Return:     eax = Control ID and DC_HASDEFID, eax = TRUE.

Method NeoDialog.OnGetDefId,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dDefaultID
  .if eax != 0
    or eax, DC_HASDEFID shl 16
  .endif
MethodEnd

Method NeoDialog.OnSetDefId,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dDefaultID, DWORD ptr wParam, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnGetMinMax
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDialog.OnGetMinMax, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local WRect:RECT, CRect:RECT, MinSize:POINT, Pnt:POINT

  SetObject xsi
  OCall xsi.DefProc, WM_GETMINMAXINFO, wParam, lParam
  .if [xsi].hWnd != 0 && [xsi].dCaptionHeight != 0
    OCall xsi.IsSizable
    .if eax != FALSE
      OCall xsi.GetMinSize, addr MinSize
      invoke GetWindowRect, [xsi].hWnd, addr WRect
      invoke GetClientRect, [xsi].hWnd, addr CRect
      mov xbx, lParam
      mov eax, WRect.right
      sub eax, WRect.left
      sub eax, CRect.right
      add eax, MinSize.x
      mov [xbx].MINMAXINFO.ptMinTrackSize.x, eax
      ;Only the lower frame: at the top there is one while the dialog is still maximized
      m2z Pnt.x
      m2m Pnt.y, CRect.bottom, eax
      invoke ClientToScreen, [xsi].hWnd, addr Pnt
      mov eax, WRect.bottom
      sub eax, Pnt.y
      add eax, MinSize.y
      add eax, [xsi].dCaptionHeight
      add eax, [xsi].dBarHeight
      mov [xbx].MINMAXINFO.ptMinTrackSize.y, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnNcDestroy
; Purpose:    Event procedure for WM_NCDESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDialog.OnNcDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
  m2z [xsi].hWnd
  m2z [xsi].dRunning
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnNextDlgCtl
; Purpose:    Event procedure for WM_NEXTDLGCTL message. Move the focus.
; Arguments:  Arg1: First message parameter, HWND of a control or 0 = next, 1 = previous control.
;             Arg2: Second message parameter, TRUE = Arg1 is a HWND.
; Return:     eax = Zero.

Method NeoDialog.OnNextDlgCtl, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, wParam
  .if DWORD ptr lParam == FALSE
    invoke GetFocus
    mov xbx, $invoke(GetNextDlgTabItem, [xsi].hWnd, xax, DWORD ptr wParam)
  .endif
  .if xbx != 0
    invoke SetFocus, xbx
    invoke SendMessage, xbx, WM_GETDLGCODE, 0, 0
    .if eax & DLGC_HASSETSEL
      invoke SendMessage, xbx, EM_SETSEL, 0, -1
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE message. The font may be a new one.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDialog.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSettingChange, wParam, lParam
  invoke SendMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.SetCtlColors
; Purpose:    Set the colors of a Windows control.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: Background, NTC_WINDOW or NTC_FACE.
; Return:     xax = Brush HANDLE.

Method NeoDialog.SetCtlColors, uses xbx xsi, hDC:HDC, dColor:DWORD
  SetObject xsi
  mov eax, dColor
  inc eax                                               ;NTC_WINDOWTEXT
  .if dColor == NTC_FACE
    mov eax, NTC_TEXT
  .endif
  mov ebx, $32($OCall(xsi.GetColor, eax))
  invoke SetTextColor, hDC, ebx
  mov ebx, $32($OCall(xsi.GetColor, dColor))
  invoke SetBkColor, hDC, ebx
  invoke SetDCBrushColor, hDC, ebx
  invoke GetStockObject, DC_BRUSH
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.SetDefaults
; Purpose:    Show one button as default button, all others not.
; Arguments:  Arg1: Window with the buttons.
;             Arg2: Default button or 0.
; Return:     Nothing.

Method NeoDialog.SetDefaults, uses xbx xdi xsi, hParentWnd:HWND, hDefault:HWND
  SetObject xsi
  mov xdi, $invoke(GetWindow, hParentWnd, GW_CHILD)
  .while xdi != 0
    invoke SendMessage, xdi, WM_GETDLGCODE, 0, 0
    mov ebx, eax
    .if xdi == hDefault
      .if ebx & DLGC_UNDEFPUSHBUTTON
        invoke SendMessage, xdi, BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE
      .endif
    .elseif ebx & DLGC_DEFPUSHBUTTON
      invoke SendMessage, xdi, BM_SETSTYLE, BS_PUSHBUTTON, TRUE
    .endif
    invoke GetWindowLongPtr, xdi, GWL_EXSTYLE
    .if eax & WS_EX_CONTROLPARENT
      OCall xsi.SetDefaults, xdi, hDefault
    .endif
    mov xdi, $invoke(GetWindow, xdi, GW_HWNDNEXT)
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Show
; Purpose:    Show the dialog in the center of its parent and wait until it is ended.
; Arguments:  None.
; Return:     xax = Value passed to EndDlg, IDOK or IDCANCEL if OnCommand is not redefined.
; Note:       The parent is enabled before the dialog is hidden, otherwise Windows would activate
;             another program.

Method NeoDialog.Show, uses xbx xdi xsi
  local Msg:MSG, WRect:RECT, PRect:RECT, hRoot:HWND

  SetObject xsi
  .if [xsi].hWnd == 0
    xor eax, eax
    ExitMethod
  .endif

  OCall xsi.Fit
  invoke GetWindowRect, [xsi].hWnd, addr WRect
  mov ebx, WRect.right
  sub ebx, WRect.left                                   ;ebx = width
  mov edi, WRect.bottom
  sub edi, WRect.top                                    ;edi = height

  ;Center of the parent
  .if [xsi].hParent != 0
    invoke GetWindowRect, [xsi].hParent, addr PRect
  .else
    invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr PRect, 0
  .endif
  mov eax, PRect.left
  add eax, PRect.right
  sub eax, ebx
  sar eax, 1
  mov ebx, eax
  mov eax, PRect.top
  add eax, PRect.bottom
  sub eax, edi
  sar eax, 1
  mov edi, eax
  invoke MoveWindowVisible, [xsi].hWnd, ebx, edi

  xor edi, edi                                          ;edi = TRUE: the parent was enabled
  .if [xsi].hParent != 0
    invoke EnableWindow, [xsi].hParent, FALSE
    .if eax == FALSE
      inc edi
    .endif
  .endif
  mov [xsi].dRunning, TRUE
  mov [xsi].xResult, IDCANCEL
  invoke ShowWindow, [xsi].hWnd, SW_SHOW
  invoke GetNextDlgTabItem, [xsi].hWnd, 0, FALSE
  .if xax != 0
    invoke SendMessage, [xsi].hWnd, WM_NEXTDLGCTL, xax, TRUE
  .endif

  lea xbx, Msg
  .while [xsi].dRunning != FALSE
    invoke GetMessage, xbx, 0, 0, 0
    .if eax == 0 || eax == -1
      .if eax == 0
        invoke PostQuitMessage, DWORD ptr Msg.wParam    ;For the outer message loop
      .endif
      .break
    .endif
    OCall xsi.FilterMsg, xbx
    .if eax == FALSE
      ;A window that belongs to the dialog and has controls, e.g. a floating window of NeoDock
      m2m hRoot, [xsi].hWnd, xax
      mov xbx, $invoke(GetAncestor, Msg.hwnd, GA_ROOT)
      .if xax != 0 && xax != [xsi].hWnd
        invoke GetWindow, xbx, GW_OWNER
        .if xax == [xsi].hWnd
          invoke GetWindowLongPtr, xbx, GWL_EXSTYLE
          .if eax & WS_EX_CONTROLPARENT
            mov hRoot, xbx
          .endif
        .endif
      .endif
      lea xbx, Msg
      invoke IsDialogMessage, hRoot, xbx
    .endif
    .if eax == FALSE
      invoke TranslateMessage, xbx
      invoke DispatchMessage, xbx
    .endif
    invoke GetFocus
    .if xax != [xsi].hLastFocus && [xsi].dRunning != FALSE
      mov [xsi].hLastFocus, xax
      OCall xsi.UpdateDefault
    .endif
  .endw
  m2z [xsi].dRunning

  .if edi != FALSE
    invoke EnableWindow, [xsi].hParent, TRUE
  .endif
  .if [xsi].hWnd != 0
    invoke ShowWindow, [xsi].hWnd, SW_HIDE
  .endif
  .if [xsi].hParent != 0
    invoke SetActiveWindow, [xsi].hParent
  .endif
  mov xax, [xsi].xResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.SkipField
; Purpose:    Skip a text or a number in a dialog template. pSelf is not used.
; Arguments:  Arg1: -> Field: WIDE text, or 0FFFFh and a number.
; Return:     xax -> Next field.

Method NeoDialog.SkipField,, pField:POINTER
  mov xax, pField
  .if WORD ptr [xax] == 0FFFFh
    add xax, 4
  .else
    .while WORD ptr [xax] != 0
      add xax, 2
    .endw
    add xax, 2
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.Startup
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CS_DBLCLKS or CS_SAVEBITS
  mov xax, $MethodAddr(NeoDialog.WndProc)
  mov WC.lpfnWndProc, xax
  mov WC.cbWndExtra, DLGWINDOWEXTRA                     ;Used by IsDialogMessage
  m2m WC.hInstance, hInstance, xax
  c2m WC.lpszClassName, offset szNeoDialogClass, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDialog.UpdateDefault
; Purpose:    Show which button is pressed with Enter: the button with the focus, otherwise the
;             button dDefaultID.
; Arguments:  None.
; Return:     Nothing.

Method NeoDialog.UpdateDefault, uses xbx xdi xsi
  local hDefault:HWND

  SetObject xsi
  mov hDefault, $invoke(GetDlgItem, [xsi].hWnd, [xsi].dDefaultID)
  invoke GetFocus
  .if xax != 0
    mov xdi, xax
    invoke IsChild, [xsi].hWnd, xdi                     ;It can be on a page of NeoPages
    .if eax != FALSE
      invoke SendMessage, xdi, WM_GETDLGCODE, 0, 0
      .if eax & (DLGC_DEFPUSHBUTTON or DLGC_UNDEFPUSHBUTTON)
        mov hDefault, xdi
      .endif
    .endif
  .endif

  OCall xsi.SetDefaults, [xsi].hWnd, hDefault
MethodEnd

endif
