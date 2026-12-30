; ==================================================================================================
; Title:      ADE_NeoDialog.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: dialogs with NeoUX controls.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             - AdeDialogModal and AdeDialogModeless are used like DialogModal and DialogModeless. Show
;               loads the dialog resource and exchanges the window classes of the controls before the
;               dialog is created. The Neo controls understand the messages of the Windows controls and
;               send their notifications, so the code of the dialogs stays as it is.
;             - The dialogs use the message font, not the one of the resource, like NeoDialog. Dialog units
;               follow the font.
;             - A dialog with WS_CAPTION gets the caption of a NeoWindow, see NdtFrame. The controls are moved
;               below it. Code that places something at the top of the client area has to add NdtTop.
;               If it can be sized (WS_THICKFRAME), it gets a NeoGripper too. Don't use DLF_ADD_GRIPPER.
;             - Controls that NeoDialog.GetResClass doesn't know (owner drawn buttons, pictures) stay.
; ==================================================================================================


AdeDialogModalID    equ   0
AdeDialogModelessID equ   0

; --------------------------------------------------------------------------------------------------

Object AdeDialogModal, AdeDialogModalID, DialogModal
  RedefineMethod    Show
ObjectEnd

Object AdeDialogModeless, AdeDialogModelessID, DialogModeless
  RedefineMethod    Show
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NdtFrame
; Purpose:    Caption, frame and background of a dialog, painted by NeoWindow. It is attached to the window
;             of a dialog of Windows with a subclass procedure, which passes only the messages of the
;             frame. NdtFrameProc destroys the object together with the dialog.

NdtFrameID          equ   0

Object NdtFrame, NdtFrameID, NeoWindow
  RedefineMethod    DefProc,        DWORD, WPARAM, LPARAM

  DefineVariable    hDlgGripper,    HWND,       0       ;NeoGripper, 0 = fixed size
ObjectEnd

NDT_SUBCLASS_ID     equ   1

NdtGripPlace        proto :POINTER

AdeScale            proto :DWORD                        ;ADE_Dpi.inc

NDT_RING            equ   2                             ;[DLU] Space for the focus mark of a control
NDT_CHECK           equ   2                             ;[DLU] More at the left side of a check box
NDT_FIELD           equ   12                            ;[DLU] Height of a combo box, like the edit fields

.const
CStrW wNdtImage,    "OAC_NeoImage"
CStrW wNdtMemo,     "OAC_NeoMemo"
CStrW wNdtList,     "OAC_NeoList"
CStrW wNdtLabel,    "OAC_NeoLabel"
CStrW wNdtGroup,    "OAC_NeoGroupBox"
CStrW wNdtCheck,    "OAC_NeoCheckBox"
CStrW wNdtRadio,    "OAC_NeoRadioButton"
CStrW wNdtNeoCombo, "OAC_NeoComboBox"
CStrW wNdtNeoTab,   "OAC_NeoTab"
CStrW wNdtButton,   "Button"
CStrW wNdtEdit,     "Edit"
CStrW wNdtStatic,   "Static"
CStrW wNdtListBox,  "ListBox"
CStrW wNdtScroll,   "ScrollBar"
CStrW wNdtCombo,    "ComboBox"
align @WordSize
NdtKinds            POINTER   offset wNdtGroup, NDK_PLAIN, offset wNdtLabel, NDK_PLAIN, offset wNdtNeoTab, NDK_PLAIN
                    POINTER   offset wNdtCheck, NDK_CHECK, offset wNdtRadio, NDK_CHECK
                    POINTER   offset wNdtNeoCombo, NDK_COMBO, NULL
NdtAtoms            POINTER   offset wNdtButton, offset wNdtEdit, offset wNdtStatic
                    POINTER   offset wNdtListBox, offset wNdtScroll, offset wNdtCombo

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NdtField
; Purpose:    Copy a field of a dialog template: a zero terminated string or 0FFFFh and a number.
; Arguments:  Arg1: -> Field.
;             Arg2: -> Destination or NULL.
; Return:     xax -> Behind the field.
;             xcx -> Behind the copy.

NdtField proc uses xdi xsi pField:POINTER, pDest:POINTER
  mov xsi, pField
  mov xdi, pDest
  .if WORD ptr [xsi] == 0FFFFh
    mov eax, DWORD ptr [xsi]
    add xsi, 4
    .if xdi != NULL
      mov DWORD ptr [xdi], eax
      add xdi, 4
    .endif
  .else
    .repeat
      mov ax, WORD ptr [xsi]
      add xsi, 2
      .if xdi != NULL
        mov WORD ptr [xdi], ax
        add xdi, 2
      .endif
    .until ax == 0
  .endif
  mov xax, xsi
  mov xcx, xdi
  ret
NdtField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtKind
; Purpose:    How a Neo control uses its rectangle, see NDK_xxx of NeoDialog.
; Arguments:  Arg1: -> Window class.
; Return:     eax = NDK_xxx.

NdtKind proc uses xbx pClass:PSTRINGW
  lea xbx, NdtKinds
  .while POINTER ptr [xbx] != NULL
    invoke StrICompW, pClass, POINTER ptr [xbx]
    .if eax == 0
      mov eax, DWORD ptr [xbx + sizeof(POINTER)]
      ret
    .endif
    add xbx, 2*sizeof(POINTER)
  .endw
  mov eax, NDK_RING
  ret
NdtKind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtBuild
; Purpose:    Build a dialog template with Neo controls out of a dialog resource.
; Arguments:  Arg1: Name or ID of the dialog resource.
; Return:     xax -> DLGTEMPLATEEX (MemFree) or NULL.

NdtBuild proc uses xbx xdi xsi pResName:POINTER
  local hRes:HANDLE, dSize:DWORD, pDest:POINTER, dExtended:DWORD, dCount:DWORD, dStyle:DWORD
  local dExStyle:DWORD, dHelpID:DWORD, dCtlID:DWORD, sdX:SDWORD, sdY:SDWORD, sdCX:SDWORD, sdCY:SDWORD
  local pClass:PSTRINGW, pOrgClass:POINTER, pNewClass:PSTRINGW, dKind:DWORD, hScreenDC:HDC
  local NCM:NONCLIENTMETRICSW

  mov hRes, $invoke(FindResource, hInstance, pResName, RT_DIALOG)
  .if xax == 0
    ret
  .endif
  mov dSize, $32($invoke(SizeofResource, hInstance, hRes))
  invoke LoadResource, hInstance, hRes
  invoke LockResource, xax
  mov xbx, xax                                          ;xbx -> Resource
  mov eax, dSize
  shl eax, 2                                            ;Longer class names and items of DLGTEMPLATE
  add eax, 1000
  MemAlloc xax, MEM_INIT_ZERO
  mov pDest, xax
  .if xax == NULL
    ret
  .endif
  mov xdi, xax

  ;Header
  mov dExtended, FALSE
  m2z dHelpID
  .if DWORD ptr [xbx] == 0FFFF0001h
    mov dExtended, TRUE
    m2m dHelpID, DWORD ptr [xbx + 4], eax
    m2m dExStyle, DWORD ptr [xbx + 8], eax
    m2m dStyle, DWORD ptr [xbx + 12], eax
    add xbx, 16
  .else
    m2m dStyle, DWORD ptr [xbx], eax
    m2m dExStyle, DWORD ptr [xbx + 4], eax
    add xbx, 8
  .endif
  movzx eax, WORD ptr [xbx]
  mov dCount, eax
  mov DWORD ptr [xdi], 0FFFF0001h
  m2m DWORD ptr [xdi + 4], dHelpID, eax
  m2m DWORD ptr [xdi + 8], dExStyle, eax
  mov eax, dStyle
  or eax, DS_SETFONT
  mov DWORD ptr [xdi + 12], eax
  mov eax, DWORD ptr [xbx]                              ;Count, x, y, width, height
  mov DWORD ptr [xdi + 16], eax
  mov eax, DWORD ptr [xbx + 4]
  mov DWORD ptr [xdi + 20], eax
  mov ax, WORD ptr [xbx + 8]
  mov WORD ptr [xdi + 24], ax
  add xbx, 10
  add xdi, 26
  mov esi, 3                                            ;Menu, class, title
  .repeat
    invoke NdtField, xbx, xdi
    mov xbx, xax
    mov xdi, xcx
    dec esi
  .until ZERO?
  .if dStyle & DS_SETFONT
    add xbx, 2
    .if dExtended != FALSE
      add xbx, 4
    .endif
    invoke NdtField, xbx, NULL
    mov xbx, xax
  .endif

  ;Message font: size, weight, italic, character set, name
  invoke MemZero, addr NCM, sizeof(NCM)
  mov NCM.cbSize, sizeof(NCM)
  invoke SystemParametersInfoW, SPI_GETNONCLIENTMETRICS, sizeof(NCM), addr NCM, 0
  mov hScreenDC, $invoke(GetDC, 0)
  invoke GetDeviceCaps, hScreenDC, LOGPIXELSY
  mov ecx, NCM.lfMessageFont.lfHeight
  neg ecx
  mov esi, eax
  invoke MulDiv, ecx, 72, esi
  .if SDWORD ptr eax < 8 || SDWORD ptr eax > 30
    mov eax, 9
  .endif
  mov WORD ptr [xdi], ax
  invoke ReleaseDC, 0, hScreenDC
  mov ax, WORD ptr NCM.lfMessageFont.lfWeight
  mov WORD ptr [xdi + 2], ax
  mov al, NCM.lfMessageFont.lfItalic
  mov BYTE ptr [xdi + 4], al
  mov BYTE ptr [xdi + 5], DEFAULT_CHARSET
  add xdi, 6
  invoke NdtField, addr NCM.lfMessageFont.lfFaceName, xdi
  mov xdi, xcx

  ;Controls
  .while dCount != 0
    add xbx, 3
    and xbx, -4
    add xdi, 3
    and xdi, -4
    .if dExtended != FALSE
      m2m dHelpID, DWORD ptr [xbx], eax
      m2m dExStyle, DWORD ptr [xbx + 4], eax
      m2m dStyle, DWORD ptr [xbx + 8], eax
      add xbx, 12
    .else
      m2m dStyle, DWORD ptr [xbx], eax
      m2m dExStyle, DWORD ptr [xbx + 4], eax
      add xbx, 8
    .endif
    movsx eax, SWORD ptr [xbx]
    mov sdX, eax
    movsx eax, SWORD ptr [xbx + 2]
    mov sdY, eax
    movsx eax, SWORD ptr [xbx + 4]
    mov sdCX, eax
    movsx eax, SWORD ptr [xbx + 6]
    mov sdCY, eax
    .if dExtended != FALSE
      m2m dCtlID, DWORD ptr [xbx + 8], eax
      add xbx, 12
    .else
      movsx eax, SWORD ptr [xbx + 8]
      mov dCtlID, eax
      add xbx, 10
    .endif

    ;Window class
    mov pOrgClass, xbx
    mov pClass, xbx
    .if WORD ptr [xbx] == 0FFFFh
      movzx eax, WORD ptr [xbx + 2]
      sub eax, 80h
      .if eax < 6
        lea xdx, NdtAtoms
        mov xax, [xdx + sizeof(POINTER)*xax]
        mov pClass, xax
      .endif
    .endif
    OCall $ObjTmpl(NeoDialog)::NeoDialog.GetResClass, pClass, dStyle
    mov pNewClass, xax
    invoke StrICompW, pNewClass, offset wNdtImage       ;The picture of a Static is loaded by Windows
    .if eax == 0
      m2m pNewClass, pClass, xax
    .endif
    mov xax, pNewClass
    .if xax != pClass
      invoke NdtKind, pNewClass
      mov dKind, eax
      .if eax == NDK_COMBO                              ;The height includes the list in the resource
        mov sdCY, NDT_FIELD
      .endif
      .if eax == NDK_RING || eax == NDK_COMBO || eax == NDK_CHECK
        sub sdX, NDT_RING
        sub sdY, NDT_RING
        add sdCX, 2*NDT_RING
        add sdCY, 2*NDT_RING
        .if eax == NDK_CHECK
          sub sdX, NDT_CHECK
          add sdCX, NDT_CHECK
        .endif
      .endif
      ;Neo controls paint their borders and scrollbars themselves
      invoke StrICompW, pNewClass, offset wNdtMemo
      .if eax == 0 && (dStyle & WS_HSCROLL)
        or dStyle, ES_AUTOHSCROLL
      .endif
      and dExStyle, not (WS_EX_CLIENTEDGE or WS_EX_STATICEDGE or WS_EX_DLGMODALFRAME)
      invoke StrICompW, pNewClass, offset wNdtList
      .if eax != 0
        and dStyle, not (WS_HSCROLL or WS_VSCROLL)
      .endif
      and dStyle, not (WS_CAPTION or WS_THICKFRAME)
      invoke StrICompW, pNewClass, offset wNdtLabel
      .if eax == 0
        mov eax, dStyle
        and eax, SS_TYPEMASK
        .if eax > SS_RIGHT
          and dStyle, not SS_TYPEMASK
        .endif
      .endif
    .endif

    m2m DWORD ptr [xdi], dHelpID, eax
    m2m DWORD ptr [xdi + 4], dExStyle, eax
    m2m DWORD ptr [xdi + 8], dStyle, eax
    mov eax, sdX
    mov WORD ptr [xdi + 12], ax
    mov eax, sdY
    mov WORD ptr [xdi + 14], ax
    mov eax, sdCX
    mov WORD ptr [xdi + 16], ax
    mov eax, sdCY
    mov WORD ptr [xdi + 18], ax
    m2m DWORD ptr [xdi + 20], dCtlID, eax
    add xdi, 24
    invoke NdtField, pNewClass, xdi
    mov xdi, xcx
    invoke NdtField, pOrgClass, NULL
    mov xbx, xax
    invoke NdtField, xbx, xdi                           ;Title
    mov xbx, xax
    mov xdi, xcx
    movzx eax, WORD ptr [xbx]                           ;Creation data
    lea xbx, [xbx + xax + 2]
    mov WORD ptr [xdi], 0
    add xdi, 2
    dec dCount
  .endw
  mov xax, pDest
  ret
NdtBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtFitProc
; Purpose:    EnumChildWindows callback: a check box or radio button is never narrower than its text.
; Arguments:  Arg1: Child window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE to continue the enumeration.

NdtFitProc proc uses xdi hWnd:HWND, lParam:LPARAM
  local cClass[32]:CHR, WRect:RECT, IdealSize:POINT, sdWidth:SDWORD, sdTrim:SDWORD

  ANNOTATION use:lParam

  invoke GetClassName, hWnd, addr cClass, lengthof cClass
  invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoCheckBox")
  .if eax != 0
    invoke StrIComp, addr cClass, $OfsCStr("OAC_NeoRadioButton")
  .endif
  .if eax == 0
    invoke GetWindowLongPtr, hWnd, GWLP_USERDATA
    .if xax != NULL
      mov xdi, xax
      OCall xdi::NeoControl.GetIdealSize, addr IdealSize
      invoke GetWindowRect, hWnd, addr WRect
      mov eax, WRect.right
      sub eax, WRect.left
      mov sdWidth, eax
      mov ecx, WRect.bottom
      sub ecx, WRect.top
      mov WRect.bottom, ecx
      ;The rows are close together: without some of the space around the mark, else the window of the
      ;  check box covers the border of the control above or at its left side.
      invoke AdeScale, 1
      mov sdTrim, eax
      shl eax, 1
      sub WRect.bottom, eax
      invoke GetWindowTextLength, hWnd
      .if eax == 0                                      ;Only the mark
        invoke AdeScale, 26                             ;NeoCheckBox.Paint: the mark ends at 25
        mov sdWidth, eax
      .else
        mov eax, IdealSize.x
        .if SDWORD ptr eax > sdWidth
          mov sdWidth, eax
        .endif
      .endif
      invoke GetParent, hWnd
      mov xcx, xax
      invoke ScreenToClient, xcx, addr WRect            ;left, top
      mov eax, sdTrim
      add WRect.top, eax
      invoke SetWindowPos, hWnd, NULL, WRect.left, WRect.top, sdWidth, WRect.bottom, \
                           SWP_NOZORDER or SWP_NOACTIVATE
    .endif
  .endif
  mov eax, TRUE
  ret
NdtFitProc endp

; --------------------------------------------------------------------------------------------------
; Method:     NdtFrame.DefProc
; Purpose:    Default processing of a window message: the dialog.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.

Method NdtFrame.DefProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke DefSubclassProc, [xcx].hWnd, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtFrameProc
; Purpose:    Subclass procedure of a dialog with a Neo caption.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
;             Arg5: Subclass ID.
;             Arg6: -> NdtFrame.
; Return:     xax = Result, depends on the message.

NdtFrameProc proc uses xbx xdi xsi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, xID:XWORD, pFrame:POINTER
  ANNOTATION use:xID

  mov xsi, pFrame
  mov edi, uMsg
  .if edi == WM_NCCALCSIZE
    OCall xsi::NdtFrame.OnNcCalcSize, wParam, lParam
  .elseif edi == WM_NCHITTEST
    OCall xsi::NdtFrame.OnNcHitTest, wParam, lParam
  .elseif edi == WM_NCACTIVATE
    OCall xsi::NdtFrame.OnNcActivate, wParam, lParam
  .elseif edi == WM_NCMOUSEMOVE
    OCall xsi::NdtFrame.OnNcMouseMove, wParam, lParam
  .elseif edi == WM_NCMOUSELEAVE
    OCall xsi::NdtFrame.OnNcMouseLeave, wParam, lParam
  .elseif edi == WM_NCLBUTTONDOWN
    OCall xsi::NdtFrame.OnNcLButtonDown, wParam, lParam
  .elseif edi == WM_NCLBUTTONDBLCLK
    OCall xsi::NdtFrame.OnNcLButtonDbl, wParam, lParam
  .elseif edi == WM_NCLBUTTONUP
    OCall xsi::NdtFrame.OnNcLButtonUp, wParam, lParam
  .elseif edi == WM_NCRBUTTONDOWN
    OCall xsi::NdtFrame.OnNcRButtonDown, wParam, lParam
  .elseif edi == WM_NCRBUTTONUP && (wParam == HTCAPTION || wParam == HTSYSMENU)
    OCall xsi::NdtFrame.OnContextMenu, hWnd, lParam     ;Not sent to the dialog, it can have its own
  .elseif edi == WM_SETTEXT
    OCall xsi::NdtFrame.OnSetText, wParam, lParam
  .elseif edi == WM_ERASEBKGND
    mov eax, TRUE
  .elseif edi == WM_PAINT
    OCall xsi::NdtFrame.OnPaint, wParam, lParam
  .elseif edi == WM_SIZE
    .if wParam != SIZE_MINIMIZED
      OCall xsi::NdtFrame.SetCaptionBar, 0              ;Updates the layout
    .endif
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xbx, xax
    invoke NdtGripPlace, xsi
    mov xax, xbx
  .elseif edi == WM_DPICHANGED
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam  ;Size of the dialog and its controls
    mov xbx, xax
    movzx eax, WORD ptr wParam
    mov [xsi].$Obj(NdtFrame).dDpi, eax
    OCall xsi::NdtFrame.SetCaptionBar, 0
    invoke NdtGripPlace, xsi
    mov xax, xbx
  .elseif edi == WM_NCDESTROY
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    mov xbx, xax
    invoke RemoveWindowSubclass, hWnd, offset NdtFrameProc, NDT_SUBCLASS_ID
    Destroy xsi
    mov xax, xbx
  .else
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  .endif
  ret
NdtFrameProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtFrameAttach
; Purpose:    Give a dialog the caption of a NeoWindow. The dialog gets higher and the controls are moved
;             down, because this caption is a part of the client area.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.

NdtFrameAttach proc uses xbx xsi hDlg:HWND
  local WRect:RECT, CRect:RECT, sdWidth:SDWORD, sdHeight:SDWORD, sdClient:SDWORD, sdTop:SDWORD

  invoke GetWindowLongPtr, hDlg, GWL_STYLE
  mov ebx, eax
  and eax, WS_CAPTION
  .if !(ebx & WS_CHILD) && eax == WS_CAPTION
    mov xsi, $New(NdtFrame)
    .if xsi != NULL
      OCall xsi::NdtFrame.Init, NULL, hDlg
      invoke DpiGetForWindow, hDlg
      mov [xsi].$Obj(NdtFrame).dDpi, eax
      BitSet [xsi].$Obj(NdtFrame).dWndState, NWS_FRAME
      OCall xsi::NdtFrame.SetTheme, NULL
      invoke GetWindowRect, hDlg, addr WRect
      invoke GetClientRect, hDlg, addr CRect
      m2m sdClient, CRect.bottom, eax
      mov eax, WRect.right
      sub eax, WRect.left
      mov sdWidth, eax
      mov eax, WRect.bottom
      sub eax, WRect.top
      mov sdHeight, eax
      invoke SetWindowSubclass, hDlg, offset NdtFrameProc, NDT_SUBCLASS_ID, xsi
      OCall xsi::NdtFrame.SetCaptionBar, 0              ;Calculates dCaptionHeight
      m2m sdTop, [xsi].$Obj(NdtFrame).dCaptionHeight, eax

      ;Same space for the controls as before
      invoke SetWindowPos, hDlg, NULL, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                           SWP_NOACTIVATE or SWP_FRAMECHANGED or SWP_NOCOPYBITS
      invoke GetClientRect, hDlg, addr CRect
      mov eax, sdHeight
      add eax, sdClient
      add eax, sdTop
      sub eax, CRect.bottom
      mov sdHeight, eax
      invoke SetWindowPos, hDlg, NULL, 0, 0, sdWidth, sdHeight, \
                           SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOCOPYBITS

      invoke GetWindow, hDlg, GW_CHILD
      .while xax != 0
        mov xbx, xax
        invoke GetWindowRect, xbx, addr WRect
        invoke MapWindowPoints, 0, hDlg, addr WRect, 2
        mov eax, sdTop
        add WRect.top, eax
        invoke SetWindowPos, xbx, NULL, WRect.left, WRect.top, 0, 0, \
                             SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
        invoke GetWindow, xbx, GW_HWNDNEXT
      .endw

      ;Size grip. With this ID the dynamic layout of the dialog doesn't count it as a control
      invoke GetWindowLongPtr, hDlg, GWL_STYLE
      .ifBitSet eax, WS_THICKFRAME
        invoke CreateWindowEx, 0, offset szNeoGripperClass, NULL, WS_CHILD or WS_CLIPSIBLINGS, \
                               0, 0, 10, 10, hDlg, IDC__GRIPPER_, hInstance, NULL
        mov [xsi].$Obj(NdtFrame).hDlgGripper, xax
        invoke NdtGripPlace, xsi
      .endif
    .endif
  .endif
  ret
NdtFrameAttach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtGripPlace
; Purpose:    Move the NeoGripper of a dialog to the lower right corner.
; Arguments:  Arg1: -> NdtFrame object.
; Return:     Nothing.
; Note:       The control is not searched by its ID: labels can have the ID -1 too.

NdtGripPlace proc pFrame:POINTER
  mov xcx, pFrame
  mov xax, [xcx].$Obj(NdtFrame).hDlgGripper
  .if xax != 0
    invoke GetWindowLongPtr, xax, GWLP_USERDATA
    .if xax != NULL
      OCall xax::NeoGripper.Place, TRUE
    .endif
  .endif
  ret
NdtGripPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtTop
; Purpose:    Get the height of the Neo caption in the client area of a dialog.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     eax = Height in pixels, 0 = no Neo caption.

NdtTop proc hDlg:HWND
  local xFrame:XWORD

  m2z xFrame
  invoke GetWindowSubclass, hDlg, offset NdtFrameProc, NDT_SUBCLASS_ID, addr xFrame
  .if eax != FALSE
    mov xax, xFrame
    mov eax, [xax].$Obj(NdtFrame).dCaptionHeight
  .endif
  ret
NdtTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NdtDlgProc
; Purpose:    Dialog procedure: Dialog.DlgProc with the colors of the theme.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result, depends on the message.

NdtDlgProc proc uses xbx xsi hDlg:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_INITDIALOG
    OCall $ObjTmpl(NeoTheme)::NeoTheme.ApplyFrame, hDlg
    invoke NdtFrameAttach, hDlg
  .endif
  DCall hDlg::Dialog.DlgProc, uMsg, wParam, lParam
  .if xax == 0 && uMsg >= WM_CTLCOLORMSGBOX && uMsg <= WM_CTLCOLORSTATIC
    mov ebx, NTC_WINDOW
    mov esi, NTC_WINDOWTEXT
    .if uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORLISTBOX
      mov ebx, NTC_FACE
      mov esi, NTC_TEXT
    .endif
    OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, esi
    invoke SetTextColor, wParam, eax
    OCall $ObjTmpl(NeoTheme)::NeoTheme.GetColor, ebx
    mov ebx, eax
    invoke SetBkColor, wParam, ebx
    invoke SetDCBrushColor, wParam, ebx
    invoke GetStockObject, DC_BRUSH
  .endif
  ret
NdtDlgProc endp

; --------------------------------------------------------------------------------------------------
; Method:     AdeDialogModal.Show, AdeDialogModeless.Show
; Purpose:    Show the dialog with Neo controls.
; Arguments:  None.
; Return:     xax = Result of EndDialog or the dialog HANDLE.

Method AdeDialogModal.Show, uses xbx xdi xsi
  SetObject xsi
  invoke NdtBuild, [xsi].pTemplate
  .if xax == NULL
    ACall xsi.Show
  .else
    mov xbx, xax
    invoke DialogBoxIndirectParam, hInstance, xbx, [xsi].hParent, offset NdtDlgProc, xsi
    mov xdi, xax
    MemFree xbx
    mov xax, xdi
  .endif
MethodEnd

Method AdeDialogModeless.Show, uses xbx xdi xsi
  SetObject xsi
  invoke NdtBuild, [xsi].pTemplate
  .if xax == NULL
    ACall xsi.Show
  .else
    mov xbx, xax
    invoke CreateDialogIndirectParam, hInstance, xbx, [xsi].hParent, offset NdtDlgProc, xsi
    mov xdi, xax
    MemFree xbx
    mov xax, xdi
  .endif
MethodEnd
