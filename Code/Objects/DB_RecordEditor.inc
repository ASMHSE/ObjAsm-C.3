; ==================================================================================================
; Title:    DB_RecordEditor.inc
; Author:   G. Friedrich
; Version:  C.2.1
; Purpose:  ObjAsm Database DB_RecordEditor object.
; Notes:      Version C.1.1, August 2019
;             - Initial release.
;             Version C.2.0, December 2026
;             - Owner drawn lines. Only one real EDIT control exists. It is placed over the
;               active line; all other lines are painted (double buffered) to look like controls.
;               Resizing and scrolling no longer depend on the number of fields.
;             - Keyboard: Up/Down move to the previous/next field, PgUp/PgDn by a page.
;             Version C.2.1, December 2026
;             - Per monitor DPI: the radio button size comes from GetSystemMetricsForDpi. On
;               WM_DPICHANGED_AFTERPARENT the pixel metrics are rescaled, the dialog font is taken
;               again (or a rescaled copy is used) and the layout is recalculated.
; ==================================================================================================


Object DB_RecordEditorLine, DB_RecordEditorLineID, Primer
  RedefineMethod    Done
  RedefineMethod    Init,               $ObjPtr(Collection), $ObjPtr(DB_Field)
  VirtualMethod     SetText,            PSTRING

  DefineVariable    pField,             $ObjPtr(DB_Field),  NULL
  DefineVariable    pText,              PSTRING,    NULL    ;Field content as string or NULL
ObjectEnd


Object DB_RecordEditor, DB_RecordEditorID, WinPrimer
  VirtualMethod     Activate,           DWORD
  VirtualMethod     CtlsEnable,         DWORD
  VirtualMethod     CtlsGet,            $ObjPtr(DB_Record)
  VirtualMethod     CtlsInit,           $ObjPtr(DB_Table)
  VirtualMethod     CtlsMove
  VirtualMethod     CtlsSet,            $ObjPtr(DB_Record)
  VirtualMethod     Dispatch,           HWND, DWORD, WPARAM, LPARAM
  RedefineMethod    Done
  VirtualMethod     EnsureVisible,      DWORD
  VirtualMethod     Flush
  VirtualMethod     GetSelectedIndex
  RedefineMethod    Init,               POINTER, HWND
  VirtualMethod     InitRes,            HWND
  VirtualMethod     IsLineEnabled,      DWORD
  VirtualMethod     MoveActive,         SDWORD
  VirtualMethod     PlaceEdit
  VirtualMethod     ShowRadioButtons,   DWORD
  StaticMethod      Startup
  VirtualMethod     ThemesOpen
  VirtualMethod     ThemesClose
  VirtualMethod     WndProc,            DWORD, WPARAM, LPARAM

  ;Events
  StaticEvent       OnCommand,          WM_COMMAND
  StaticEvent       OnCreate,           WM_CREATE
  StaticEvent       OnDpiChanged,       WM_DPICHANGED_AFTERPARENT
  StaticEvent       OnEraseBkgnd,       WM_ERASEBKGND
  StaticEvent       OnLButtonDown,      WM_LBUTTONDOWN
  StaticEvent       OnMouseWheel,       WM_MOUSEWHEEL
  StaticEvent       OnPaint,            WM_PAINT
  StaticEvent       OnScrollVert,       WM_VSCROLL
  StaticEvent       OnSize,             WM_SIZE
  RedefineMethod    OnThemeChanged,     WPARAM, LPARAM      ;WinPrimer event

  DefineVariable    pTable,             $ObjPtr(DB_Table), NULL

  ;UI elements
  Embed             EditorLines,        Collection
  DefineVariable    hFont,              HFONT,      0
  DefineVariable    hOwnFont,           HFONT,      0       ;DPI rescaled copy of the parent font
  DefineVariable    dDpi,               DWORD,      96      ;DPI of the control
  DefineVariable    hEdit,              HWND,       0       ;The only real input control
  DefineVariable    hThemeEdit,         HANDLE,     0
  DefineVariable    hThemeButton,       HANDLE,     0
  DefineVariable    dActiveLine,        DWORD,      -1      ;Line covered by hEdit
  DefineVariable    dSelIndexLine,      DWORD,      -1      ;Line with the checked radio button
  DefineVariable    dShowRadios,        DWORD,      FALSE
  DefineVariable    dEnabled,           DWORD,      TRUE
  DefineVariable    dEdtTextX,          DWORD,      0       ;Text offset inside a drawn EDIT
  DefineVariable    dEdtTextY,          DWORD,      0

  ;Metrics
  DefineVariable    DlgBaseUnit,        POINT,      {0,0}
  DefineVariable    ViewOrigin,         POINT,      {0,0}   ;Pixel offset from 0,0
  DefineVariable    ViewExtent,         POINT,      {0,0}   ;Size of content in pixel
  DefineVariable    ScrollPage,         POINT,      {0,0}   ;Chars and Lines to (page)scroll
  DefineVariable    dEdtButOffsetY,     DWORD,      0       ;Vertical offset from Edit to Button ctl
  DefineVariable    dEdtStcOffsetY,     DWORD,      0       ;Vertical offset from Edit to Static ctl
  DefineVariable    BtnSize,            POINT,      {0,0}   ;Radio button size
  DefineVariable    CtlSize,            POINT,      {0,0}   ;This control size
  DefineVariable    EdtSize,            POINT,      {0, CTL_HEIGHT_EDIT}    ;Edit control size
  DefineVariable    StcSize,            POINT,      {0, CTL_HEIGHT_STATIC}  ;Static control size
  DefineVariable    Margin,             POINT,      {CTL_MARGIN_HORZ, CTL_MARGIN_VERT}
  DefineVariable    Separation,         POINT,      {CTL_SEPARATION_HORZ, CTL_SEPARATION_VERT}
  DefineVariable    sdPosX1,            SDWORD,     0       ;Radio button
  DefineVariable    sdPosX2,            SDWORD,     0       ;Field name
  DefineVariable    sdPosX3,            SDWORD,     0       ;Edit
ObjectEnd


if IMPLEMENT

% include &ObjPath&DpiSupport.inc

REL_EDIT_ID         equ   100                           ;Not IDOK or IDCANCEL

; ==================================================================================================
; DB_RecordEditorLine
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditorLine.Done
; Purpose:    Finalize the DB_RecordEditorLine object.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditorLine.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].pText
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditorLine.Init
; Purpose:    Initialize the DB_RecordEditorLine object.
; Arguments:  Arg1: -> Collection
;             Arg2: -> DB_Field.
; Return:     Nothing.

Method DB_RecordEditorLine.Init, uses xsi, pOwner:$ObjPtr(Collection), pField:$ObjPtr(DB_Field)
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pField, pField, xax
  m2z [xsi].pText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditorLine.SetText
; Purpose:    Replace the stored field text.
; Arguments:  Arg1: -> New string or NULL.
; Return:     Nothing.

Method DB_RecordEditorLine.SetText, uses xsi, pStr:PSTRING
  SetObject xsi
  invoke StrDispose, [xsi].pText
  m2z [xsi].pText
  mov xax, pStr
  .if xax != NULL
    .if CHR ptr [xax] != 0
      mov [xsi].pText, $invoke(StrNew, pStr)
    .endif
  .endif
MethodEnd


; ==================================================================================================
; DB_RecordEditor
; ==================================================================================================

CStr szDB_RecordEditorClass, "DB_RecordEditor"

;Vista+ theme parts used by EDIT controls with WS_EX_CLIENTEDGE
ifndef EP_EDITBORDER_NOSCROLL
  EP_EDITBORDER_NOSCROLL  equ   6
endif
ifndef EPSN_NORMAL
  EPSN_NORMAL             equ   1
endif
ifndef EPSN_DISABLED
  EPSN_DISABLED           equ   4
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  RecEdtSubclassProc
; Purpose:    Keyboard navigation between lines from the EDIT control.
; Arguments:  Standard SUBCLASSPROC arguments. dwRefData -> DB_RecordEditor.
; Return:     Message result.

RecEdtSubclassProc proc hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, \
                        uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, addr RecEdtSubclassProc, uIdSubclass
  .elseif uMsg == WM_KEYDOWN
    invoke GetKeyState, VK_CONTROL
    .if !(ax & 8000h)
      invoke GetKeyState, VK_MENU
      .if !(ax & 8000h)
        mov xax, wParam
        .if eax == VK_UP
          OCall dwRefData::DB_RecordEditor.MoveActive, -1
          xor eax, eax
          ret
        .elseif eax == VK_DOWN
          OCall dwRefData::DB_RecordEditor.MoveActive, 1
          xor eax, eax
          ret
        .elseif eax == VK_PRIOR || eax == VK_NEXT
          mov xcx, dwRefData
          mov eax, [xcx].$Obj(DB_RecordEditor).CtlSize.y
          cdq
          idiv [xcx].$Obj(DB_RecordEditor).Separation.y
          .if SDWORD ptr eax < 1
            mov eax, 1
          .endif
          mov xdx, wParam
          .if edx == VK_PRIOR
            neg eax
          .endif
          OCall dwRefData::DB_RecordEditor.MoveActive, eax
          xor eax, eax
          ret
        .endif
      .endif
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
RecEdtSubclassProc endp

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Activate
; Purpose:    Move the EDIT control to a line and load its content.
; Arguments:  Arg1: Line index or -1 to hide the EDIT control.
; Return:     Nothing.

Method DB_RecordEditor.Activate, uses xbx xdi xsi, dLine:DWORD
  local cEmpty[2]:CHR

  SetObject xsi
  m2z cEmpty[0]
  mov eax, dLine
  .if eax != -1
    .if eax >= [xsi].EditorLines.dCount
      mov dLine, -1
    .endif
  .endif
  mov eax, dLine
  .if eax == [xsi].dActiveLine
    ExitMethod
  .endif

  OCall xsi.Flush                                       ;Save the text of the previous line
  m2m [xsi].dActiveLine, dLine, eax
  .if eax == -1
    invoke ShowWindow, [xsi].hEdit, SW_HIDE
  .else
    OCall [xsi].EditorLines::Collection.ItemAt, eax
    mov xbx, xax                                        ;xbx -> DB_RecordEditorLine
    mov xdi, [xbx].$Obj(DB_RecordEditorLine).pField

    ;Limit the number of chars the user can input
    invoke DB_GetStdFieldInfo, [xdi].$Obj(DB_Field).Descriptor.bType
    .if [xax].STD_FIELD_INFO.bType == FDT_CHAR_WIDE
      movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength
      shr eax, 1
    .else
      movzx eax, [xax].STD_FIELD_INFO.bMaxInput
      .if eax == 0
        movzx eax, [xdi].$Obj(DB_Field).Descriptor.bLength
      .endif
    .endif
    invoke SendMessage, [xsi].hEdit, EM_SETLIMITTEXT, eax, 0

    mov xax, [xbx].$Obj(DB_RecordEditorLine).pText
    .if xax == NULL
      lea xax, cEmpty
    .endif
    invoke SetWindowText, [xsi].hEdit, xax
    invoke SendMessage, [xsi].hEdit, EM_SETMODIFY, FALSE, 0
    OCall xsi.IsLineEnabled, [xsi].dActiveLine
    invoke EnableWindow, [xsi].hEdit, eax
    OCall xsi.PlaceEdit
  .endif
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.CtlsEnable
; Purpose:    Enable or disable all edit controls.
; Arguments:  Arg1: TRUE or FALSE.
; Return:     Nothing.

Method DB_RecordEditor.CtlsEnable, uses xsi, dAction:DWORD
  SetObject xsi
  m2m [xsi].dEnabled, dAction, eax
  .if [xsi].dActiveLine != -1
    OCall xsi.IsLineEnabled, [xsi].dActiveLine
    invoke EnableWindow, [xsi].hEdit, eax
  .endif
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.CtlsGet
; Purpose:    Get the content of the editor lines and put it into the record fields.
; Arguments:  Arg1: -> DB_Record.
; Return:     Nothing.

Method DB_RecordEditor.CtlsGet, uses xbx xdi xsi, pRecord:$ObjPtr(DB_Record)
  local cEmpty[2]:CHR, dFieldIndex:DWORD

  SetObject xsi
  OCall xsi.Flush
  m2z cEmpty[0]
  m2m dFieldIndex, [xsi].EditorLines.dCount, eax
  .while dFieldIndex > 0
    dec dFieldIndex
    mov xbx, $OCall([xsi].EditorLines::Collection.ItemAt, dFieldIndex)  ;xbx -> DB_RecordEditorLine
    mov xdi, [xbx].$Obj(DB_RecordEditorLine).pText
    .if xdi == NULL
      lea xdi, cEmpty
    .endif
    OCall [xbx].$Obj(DB_RecordEditorLine).pField::DB_Field.DataPutStr, pRecord, xdi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.CtlsInit
; Purpose:    Create the editor lines according to the DB_Table information.
; Arguments:  Arg1: -> DB_Table.
; Return:     Nothing.

GetFieldNameMaxWidth proc pField:$ObjPtr(DB_Field), pOwner:$ObjPtr(DB_RecordEditor), hDC:HDC
  local FieldNameSize:SIZE_

  mov xax, pField
  lea xdx, [xax].$Obj(DB_Field).Descriptor.bName
  invoke GetTextExtentPoint32A, hDC, xdx, DB_FIELD_NAME_LENGTH, addr FieldNameSize  ;Not incl. ZTC
  mov xcx, pOwner
  mov eax, FieldNameSize.cx_
  .if eax > [xcx].$Obj(DB_RecordEditor).StcSize.x
    mov [xcx].$Obj(DB_RecordEditor).StcSize.x, eax
  .endif
  ret
GetFieldNameMaxWidth endp

NewRecordEditorLine proc uses xbx xsi pField:$ObjPtr(DB_Field), pControl:$ObjPtr(DB_RecordEditor), \
                                      xUnused:XWORD
  New DB_RecordEditorLine
  .if xax != NULL
    mov xbx, xax
    mov xcx, pControl
    lea xsi, [xcx].$Obj(DB_RecordEditor).EditorLines
    OCall xbx::DB_RecordEditorLine.Init, xsi, pField
    OCall xsi::Collection.Insert, xbx
  .endif
  ret
NewRecordEditorLine endp

Method DB_RecordEditor.CtlsInit, uses xbx xsi, pTable:$ObjPtr(DB_Table)
  local hParent:HWND, hDC:HDC, hPrevFont:HFONT, WRect:RECT, FRect:RECT, Pnt:POINT

  SetObject xsi
  mov hParent, $invoke(GetParent, [xsi].hWnd)
  mov [xsi].hFont, $invoke(SendMessage, hParent, WM_GETFONT, 0, 0)
  mov hDC, $invoke(GetDC, hParent)
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFont)

  ;Translate the control metrics from DLU to pixel.
  invoke GetDlgBaseUnits, hDC                           ;eax = DBUX, ecx = DBUY
  mov ebx, eax

  mov [xsi].Margin.x,     $Dlu2PixX([xsi].Margin.x, ebx)
  mov [xsi].Margin.y,     $Dlu2PixY([xsi].Margin.y, ecx)
  mov [xsi].Separation.x, $Dlu2PixX([xsi].Separation.x, ebx)
  mov [xsi].Separation.y, $Dlu2PixY([xsi].Separation.y, ecx)
  mov [xsi].EdtSize.y,    $Dlu2PixY([xsi].EdtSize.y, ecx)
  mov [xsi].StcSize.y,    $Dlu2PixY([xsi].StcSize.y, ecx)

  mov [xsi].dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov [xsi].BtnSize.x, $32($invoke(DpiGetSystemMetric, SM_CXMENUCHECK, [xsi].dDpi))
  mov [xsi].BtnSize.y, $32($invoke(DpiGetSystemMetric, SM_CYMENUCHECK, [xsi].dDpi))

  mov eax, [xsi].EdtSize.y
  sub eax, [xsi].StcSize.y
  shr eax, 1
  mov [xsi].dEdtStcOffsetY, eax

  mov eax, [xsi].EdtSize.y
  sub eax, [xsi].BtnSize.y
  shr eax, 1
  mov [xsi].dEdtButOffsetY, eax

  mrm [xsi].pTable, pTable, xbx
  mov [xsi].StcSize.x, 0
  OCall [xbx].$Obj(DB_Table).Fields::Collection.ForEach, offset(GetFieldNameMaxWidth), xsi, hDC
  OCall [xbx].$Obj(DB_Table).Fields::Collection.ForEach, offset(NewRecordEditorLine), xsi, 0

  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, hParent, hDC

  ;Set up the EDIT control and the text offsets used to draw the inactive lines like it
  invoke SendMessage, [xsi].hEdit, WM_SETFONT, [xsi].hFont, FALSE
  ;Measure where the real EDIT draws its text: client origin + formatting rectangle
  invoke SetWindowPos, [xsi].hEdit, NULL, 0, 0, 100, [xsi].EdtSize.y, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOMOVE
  invoke GetWindowRect, [xsi].hEdit, addr WRect
  mov Pnt.x, 0
  mov Pnt.y, 0
  invoke ClientToScreen, [xsi].hEdit, addr Pnt
  invoke SendMessage, [xsi].hEdit, EM_GETRECT, 0, addr FRect
  mov eax, Pnt.x
  sub eax, WRect.left
  add eax, FRect.left
  mov [xsi].dEdtTextX, eax
  mov eax, Pnt.y
  sub eax, WRect.top
  add eax, FRect.top
  mov [xsi].dEdtTextY, eax

  OCall xsi.ThemesOpen
  OCall xsi.Activate, 0                                 ;First line gets the EDIT control
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.CtlsMove
; Purpose:    Recalculate the layout, update the scrollbar, place the EDIT control and repaint.
;             The cost does not depend on the number of fields.
; Arguments:  None
; Return:     Nothing.

Method DB_RecordEditor.CtlsMove, uses xsi
  local ScrollInfo:SCROLLINFO

;  DbgText "DB_RecordEditor.CtlsMove"
  SetObject xsi

  ;Calulate the horizontal positions
  xor eax, eax
  mov [xsi].sdPosX1, eax
  mov xcx, [xsi].pOwner                                 ;xcx -> DB_RecordEditorDlg
  .if xcx != NULL
    .ifBitSet [xcx].$Obj(DB_RecordEditorDlg).dFlags, RDF_USE_INDEX_ENABLED
      invoke SendDlgItemMessage, [xcx].$Obj(DB_RecordEditorDlg).hWnd, IDC_RECORD_CHK_USE_INDEX, \
                                 BM_GETCHECK, 0, 0
      .if eax == BST_CHECKED
        add eax, [xsi].BtnSize.x
        add eax, [xsi].Separation.x
      .endif
    .endif
  .endif
  mov [xsi].sdPosX2, eax
  add eax, [xsi].StcSize.x
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX3, eax

  ;Calculate the X size of the edit control.
  mov edx, [xsi].CtlSize.x
  sub edx, eax
  mov ecx, [xsi].ViewExtent.y
  .if ecx > [xsi].CtlSize.y
    sub edx, [xsi].Margin.x                             ;Between EDIT and Scrollbar
  .endif
  mov [xsi].EdtSize.x, edx

  ;Update the Scrollbar information.
  ;This API shows/hides the Scrollbar automatically and may retrigger a WM_SIZE.
  mov ScrollInfo.cbSize, sizeof(ScrollInfo)
  mov ScrollInfo.fMask, SIF_PAGE or SIF_RANGE or SIF_POS
  mov ScrollInfo.nMin, 0
  mov eax, [xsi].ViewExtent.y
  dec eax
  mov ScrollInfo.nMax, eax
  mov eax, [xsi].CtlSize.y
  mov ScrollInfo.nPage, eax
  mov edx, [xsi].ViewOrigin.y
  neg edx
  mov ScrollInfo.nPos, edx
  invoke SetScrollInfo, [xsi].hWnd, SB_VERT, addr ScrollInfo, TRUE

  OCall xsi.PlaceEdit
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.CtlsSet
; Purpose:    Load the editor lines with the content of the record fields.
; Arguments:  Arg1: -> DB_Record or NULL to clear all lines.
; Return:     Nothing.

Method DB_RecordEditor.CtlsSet, uses xbx xdi xsi, pRecord:$ObjPtr(DB_Record)
  local cBuffer[LOCAL_BUFFER_SIZE]:CHR, dFieldIndex:DWORD, cEmpty[2]:CHR

  SetObject xsi
  m2z cEmpty[0]
  m2m dFieldIndex, [xsi].EditorLines.dCount, eax
  lea xdi, cBuffer
  .while dFieldIndex > 0
    dec dFieldIndex
    mov xbx, $OCall([xsi].EditorLines::Collection.ItemAt, dFieldIndex)  ;xbx -> DB_RecordEditorLine
    .if pRecord == NULL
      OCall xbx::DB_RecordEditorLine.SetText, NULL
    .else
      m2z CHR ptr [xdi]
      OCall [xbx].$Obj(DB_RecordEditorLine).pField::DB_Field.DataGetStr, pRecord, xdi
      .if eax == OBJ_OK
        OCall xbx::DB_RecordEditorLine.SetText, xdi
      .endif
    .endif
  .endw

  ;Reload the EDIT control without saving its old content
  mov eax, [xsi].dActiveLine
  .if eax != -1
    OCall [xsi].EditorLines::Collection.ItemAt, eax
    mov xax, [xax].$Obj(DB_RecordEditorLine).pText
    .if xax == NULL
      lea xax, cEmpty
    .endif
    invoke SetWindowText, [xsi].hEdit, xax
    invoke SendMessage, [xsi].hEdit, EM_SETMODIFY, FALSE, 0
  .endif
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Dispatch
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Window handle.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message.

Method DB_RecordEditor.Dispatch, uses xsi, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg
  SetObject xsi
  DispatchEvent <DefWindowProc, hWnd>                   ;xsi -> Object instance
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Done
; Purpose:    Finalize the DB_RecordEditor object.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.Done, uses xsi
  SetObject xsi
  .if [xsi].hOwnFont != 0
    invoke DeleteObject, [xsi].hOwnFont
  .endif
  OCall xsi.ThemesClose
  OCall [xsi].EditorLines::Collection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.EnsureVisible
; Purpose:    Scroll so that a line is completely visible.
; Arguments:  Arg1: Line index.
; Return:     Nothing.

Method DB_RecordEditor.EnsureVisible, uses xsi, dLine:DWORD
  SetObject xsi
  mov eax, dLine
  .if eax < [xsi].EditorLines.dCount
    imul eax, [xsi].Separation.y
    add eax, [xsi].ViewOrigin.y                         ;eax = line top
    .if SDWORD ptr eax < 0
      sub [xsi].ViewOrigin.y, eax
      OCall xsi.CtlsMove
    .else
      add eax, [xsi].EdtSize.y                          ;eax = line bottom
      .if SDWORD ptr eax > [xsi].CtlSize.y
        sub eax, [xsi].CtlSize.y
        sub [xsi].ViewOrigin.y, eax
        OCall xsi.CtlsMove
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Flush
; Purpose:    Store the content of the EDIT control in the active line.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.Flush, uses xbx xsi
  local cBuffer[LOCAL_BUFFER_SIZE]:CHR

  SetObject xsi
  mov eax, [xsi].dActiveLine
  .if eax != -1
    .if eax < [xsi].EditorLines.dCount
      mov xbx, $OCall([xsi].EditorLines::Collection.ItemAt, eax)
      m2z cBuffer[0]
      invoke GetWindowText, [xsi].hEdit, addr cBuffer, (LOCAL_BUFFER_SIZE/sizeof(CHR))
      OCall xbx::DB_RecordEditorLine.SetText, addr cBuffer
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.GetSelectedIndex
; Purpose:    Get the current selected Index.
; Arguments:  None.
; Return:     xax -> DB_Index or NULL.

Method DB_RecordEditor.GetSelectedIndex, uses xsi
  SetObject xsi
  xor eax, eax
  .if [xsi].dShowRadios != FALSE
    mov eax, [xsi].dSelIndexLine
    .if eax < [xsi].EditorLines.dCount
      OCall [xsi].EditorLines::Collection.ItemAt, eax
      mov xdx, [xax].$Obj(DB_RecordEditorLine).pField
      mov xax, [xdx].$Obj(DB_Field).pIndex
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Init
; Purpose:    Initialize the DB_RecordEditor object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     xax = hWnd or 0 if failed.

Method DB_RecordEditor.Init, uses xsi, pOwner:POINTER, hParent:HWND
;  DbgText "DB_RecordEditor.Init"

  SetObject xsi
  ACall xsi.Init, pOwner, 0

  ;Create DB_RecordEditor Window
  invoke CreateWindowEx, 0, offset(szDB_RecordEditorClass), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_CLIPCHILDREN or WS_VSCROLL, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                         hParent, NULL, hInstance, pSelf
  .if xax != 0
    mov [xsi].hWnd, xax
    invoke ShowWindow, [xsi].hWnd, SW_SHOWDEFAULT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.InitRes
; Purpose:    Initialize the Button object from a resource.
; Arguments:  Arg1: Button window handle.
; Return:     Nothing.

Method DB_RecordEditor.InitRes,, hWnd:HWND
;  DbgText "DB_RecordEditor.InitRes"
  SetObject xcx
  ?mov xdx, hWnd
  mov [xcx].hWnd, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.IsLineEnabled
; Purpose:    Check if a line can be edited.
; Arguments:  Arg1: Line index.
; Return:     eax = TRUE or FALSE.

Method DB_RecordEditor.IsLineEnabled, uses xsi, dLine:DWORD
  SetObject xsi
  xor eax, eax
  .if [xsi].dEnabled != FALSE
    mov eax, dLine
    .if eax < [xsi].EditorLines.dCount
      OCall [xsi].EditorLines::Collection.ItemAt, eax
      mov xcx, [xax].$Obj(DB_RecordEditorLine).pField
      invoke DB_GetStdFieldInfo, [xcx].$Obj(DB_Field).Descriptor.bType
      .ifBitSet [xax].STD_FIELD_INFO.bFlags, SFF_READ_ONLY
        xor eax, eax
      .else
        mov eax, TRUE
      .endif
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.MoveActive
; Purpose:    Move the EDIT control by a number of lines (keyboard navigation).
; Arguments:  Arg1: Line delta.
; Return:     Nothing.

Method DB_RecordEditor.MoveActive, uses xsi, sdDelta:SDWORD
  SetObject xsi
  mov ecx, [xsi].EditorLines.dCount
  .if ecx != 0
    mov eax, [xsi].dActiveLine
    .if eax == -1
      xor eax, eax
    .else
      add eax, sdDelta
      .if SDWORD ptr eax < 0
        xor eax, eax
      .elseif eax >= ecx
        lea eax, [ecx - 1]
      .endif
    .endif
    .if eax != [xsi].dActiveLine
      OCall xsi.Activate, eax
      OCall xsi.EnsureVisible, [xsi].dActiveLine
      invoke SendMessage, [xsi].hEdit, EM_SETSEL, 0, -1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Zero if handled.

Method DB_RecordEditor.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_RecordEditor.OnCommand"
  SetObject xsi
  mov xax, lParam
  .if xax == [xsi].hEdit && xax != 0
    mov xax, wParam
    shr eax, 16
    .if ax == EN_SETFOCUS                               ;E.g. reached with the TAB key
      OCall xsi.EnsureVisible, [xsi].dActiveLine
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue the window creation process and -1 to stop it.

Method DB_RecordEditor.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_RecordEditor.OnCreate"
  SetObject xsi
  OCall [xsi].EditorLines::Collection.Init, xsi, 10, 10, COL_MAX_CAPACITY
  mov [xsi].dActiveLine, -1
  mov [xsi].dSelIndexLine, -1
  mov [xsi].dEnabled, TRUE

  ;The one and only input control. Hidden until a line is activated.
  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("EDIT"), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or ES_AUTOHSCROLL, \
                         0, 0, 0, 0, [xsi].hWnd, REL_EDIT_ID, hInstance, 0
  mov [xsi].hEdit, xax
  .if xax != 0
    invoke SetWindowSubclass, [xsi].hEdit, offset RecEdtSubclassProc, 0, xsi
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message. The pixel metrics are rescaled
;             to the new DPI, the font of the parent dialog is taken again (or rescaled if the
;             parent kept it) and the layout is recalculated.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method DB_RecordEditor.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dOldDpi:DWORD, Rct:RECT

  SetObject xsi
  m2m dOldDpi, [xsi].dDpi, eax
  invoke DpiGetForWindow, [xsi].hWnd
  .if eax != dOldDpi
    mov [xsi].dDpi, eax
    invoke DpiRescale, [xsi].Margin.x, dOldDpi, [xsi].dDpi
    mov [xsi].Margin.x, eax
    invoke DpiRescale, [xsi].Margin.y, dOldDpi, [xsi].dDpi
    mov [xsi].Margin.y, eax
    invoke DpiRescale, [xsi].Separation.x, dOldDpi, [xsi].dDpi
    mov [xsi].Separation.x, eax
    invoke DpiRescale, [xsi].Separation.y, dOldDpi, [xsi].dDpi
    mov [xsi].Separation.y, eax
    invoke DpiRescale, [xsi].EdtSize.y, dOldDpi, [xsi].dDpi
    mov [xsi].EdtSize.y, eax
    invoke DpiRescale, [xsi].StcSize.x, dOldDpi, [xsi].dDpi
    mov [xsi].StcSize.x, eax
    invoke DpiRescale, [xsi].StcSize.y, dOldDpi, [xsi].dDpi
    mov [xsi].StcSize.y, eax
    invoke DpiRescale, [xsi].dEdtStcOffsetY, dOldDpi, [xsi].dDpi
    mov [xsi].dEdtStcOffsetY, eax
    invoke DpiRescale, [xsi].dEdtTextX, dOldDpi, [xsi].dDpi
    mov [xsi].dEdtTextX, eax
    invoke DpiRescale, [xsi].dEdtTextY, dOldDpi, [xsi].dDpi
    mov [xsi].dEdtTextY, eax
    invoke DpiRescale, [xsi].ViewOrigin.y, dOldDpi, [xsi].dDpi
    mov [xsi].ViewOrigin.y, eax
    mov [xsi].BtnSize.x, $32($invoke(DpiGetSystemMetric, SM_CXMENUCHECK, [xsi].dDpi))
    mov [xsi].BtnSize.y, $32($invoke(DpiGetSystemMetric, SM_CYMENUCHECK, [xsi].dDpi))
    mov eax, [xsi].EdtSize.y
    sub eax, [xsi].BtnSize.y
    shr eax, 1
    mov [xsi].dEdtButOffsetY, eax

    ;Font: a per monitor v2 dialog gets a font for the new DPI. If not, use a rescaled copy.
    invoke GetParent, [xsi].hWnd
    invoke SendMessage, xax, WM_GETFONT, 0, 0
    .if xax == [xsi].hFont || xax == 0
      invoke DpiCreateFontLike, [xsi].hFont, dOldDpi, [xsi].dDpi
      .if xax != 0
        mov xbx, xax
        .if [xsi].hOwnFont != 0
          invoke DeleteObject, [xsi].hOwnFont
        .endif
        mov [xsi].hOwnFont, xbx
        mov [xsi].hFont, xbx
      .endif
    .else
      mov [xsi].hFont, xax
    .endif
    invoke SendMessage, [xsi].hEdit, WM_SETFONT, [xsi].hFont, FALSE

    OCall xsi.ThemesClose                               ;Theme metrics depend on the DPI
    OCall xsi.ThemesOpen
    invoke GetClientRect, [xsi].hWnd, addr Rct
    Pnt2Reg32 eax, (POINT ptr Rct.right)
    invoke SendMessage, [xsi].hWnd, WM_SIZE, SIZE_RESTORED, eax
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message.
;             Nothing is erased here. OnPaint paints the complete client area.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Non zero if handled.

Method DB_RecordEditor.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message. Activates the clicked line.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_RecordEditor.OnLButtonDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdX:SDWORD, sdY:SDWORD, sdLineTop:SDWORD

  SetObject xsi
  mov xax, lParam
  movsx ecx, ax
  mov sdX, ecx
  shr eax, 16
  movsx ecx, ax
  mov sdY, ecx

  mov eax, sdY
  sub eax, [xsi].ViewOrigin.y
  .if SDWORD ptr eax < 0
    jmp @@Exit
  .endif
  cdq
  idiv [xsi].Separation.y
  .if eax >= [xsi].EditorLines.dCount
    jmp @@Exit
  .endif
  mov ebx, eax                                          ;ebx = clicked line
  imul eax, [xsi].Separation.y
  add eax, [xsi].ViewOrigin.y
  mov sdLineTop, eax

  mov eax, sdX
  .if SDWORD ptr eax < [xsi].sdPosX3
    ;Click on the radio button or the field name
    .if [xsi].dShowRadios != FALSE
      mov xdi, $OCall([xsi].EditorLines::Collection.ItemAt, ebx)
      mov xcx, [xdi].$Obj(DB_RecordEditorLine).pField
      .if [xcx].$Obj(DB_Field).pIndex != NULL
        .if ebx != [xsi].dSelIndexLine
          mov [xsi].dSelIndexLine, ebx                  ;Check the radio button
          invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
        .else
          OCall xsi.Activate, ebx
          invoke GetParent, [xsi].hWnd
          invoke SendMessage, xax, WM_NEXTDLGCTL, [xsi].hEdit, TRUE
        .endif
        ;Forward the WM_COMMAND to the parent
        invoke GetParent, [xsi].hWnd
        invoke SendMessage, xax, WM_COMMAND, IDC_RECORD_EDT, [xsi].hWnd
        jmp @@Exit
      .endif
    .endif
    OCall xsi.Activate, ebx
    OCall xsi.EnsureVisible, ebx
    invoke GetParent, [xsi].hWnd
    invoke SendMessage, xax, WM_NEXTDLGCTL, [xsi].hEdit, TRUE
  .else
    ;Click into the drawn EDIT: activate and put the caret where the user clicked
    OCall xsi.Activate, ebx
    invoke GetParent, [xsi].hWnd
    invoke SendMessage, xax, WM_NEXTDLGCTL, [xsi].hEdit, TRUE
    mov eax, sdX
    sub eax, [xsi].sdPosX3
    sub eax, [xsi].dEdtTextX
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov ecx, sdY
    sub ecx, sdLineTop
    sub ecx, [xsi].dEdtTextY
    .if SDWORD ptr ecx < 0
      xor ecx, ecx
    .endif
    shl ecx, 16
    and eax, 0FFFFh
    or eax, ecx
    invoke SendMessage, [xsi].hEdit, EM_CHARFROMPOS, 0, eax
    and eax, 0FFFFh
    invoke SendMessage, [xsi].hEdit, EM_SETSEL, eax, eax
    OCall xsi.EnsureVisible, ebx
  .endif

@@Exit:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method DB_RecordEditor.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_RecordEditor.OnMouseWheel"
  SetObject xsi
  mov eax, [xsi].ViewExtent.y
  .if eax > [xsi].CtlSize.y
    mov xdx, wParam
    shr edx, 16
    movsx ecx, dx                                       ;ecx = distance the wheel is rotated
    mov eax, [xsi].ViewOrigin.y

    ;Vertical scroll
    .ifBitSet wParam, MK_CONTROL
      ;Page scroll
      .if SDWORD ptr ecx > 0
        add eax, [xsi].CtlSize.y
      .else
        sub eax, [xsi].CtlSize.y
      .endif
    .else
      ;Regular scroll = 120 px
      .if SDWORD ptr ecx < 0
        mov eax, [xsi].ViewOrigin.y
        mov ecx, [xsi].Separation.y
        cdq
        idiv ecx
        dec eax
        imul ecx
        mov ecx, [xsi].ViewExtent.y
        sub ecx, [xsi].CtlSize.y
        neg ecx
        .if SDWORD ptr eax < ecx
          mov eax, ecx
        .endif
      .else
        mov eax, [xsi].ViewOrigin.y
        mov ecx, [xsi].Separation.y
        cdq
        idiv ecx
        .if edx == 0
          inc eax
        .endif
        imul ecx
        .if SDWORD ptr eax > 0
          xor eax, eax
        .endif
      .endif
    .endif

    ;Bound check
    .if SDWORD ptr eax > 0
      xor eax, eax
    .else
      mov ecx, [xsi].ViewExtent.y
      sub ecx, [xsi].CtlSize.y
      neg ecx
      .if SDWORD ptr eax < ecx
        mov eax, ecx
      .endif
    .endif

    .if eax != [xsi].ViewOrigin.y
      mov [xsi].ViewOrigin.y, eax
      OCall xsi.CtlsMove
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnPaint
; Purpose:    Event procedure for WM_PAINT message. Paints all visible lines into a memory
;             bitmap and copies it to the screen in one step (no flicker).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_RecordEditor.OnPaint, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, CRect:RECT, LRect:RECT, TRect:RECT
  local hDC:HDC, hMemDC:HDC, hBmp:HBITMAP, hPrevBmp:HBITMAP, hPrevFont:HFONT
  local hBgBrush:HBRUSH, dTextColor:DWORD, dLine:DWORD, sdLineTop:SDWORD
  local dEnabled:DWORD, dState:DWORD

  SetObject xsi
  mov hDC, $invoke(BeginPaint, [xsi].hWnd, addr PS)
  invoke GetClientRect, [xsi].hWnd, addr CRect
  .if CRect.right == 0 || CRect.bottom == 0
    jmp @@EndPaint
  .endif

  mov hMemDC, $invoke(CreateCompatibleDC, hDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hDC, CRect.right, CRect.bottom)
  mov hPrevBmp, $invoke(SelectObject, hMemDC, hBmp)
  mov hPrevFont, $invoke(SelectObject, hMemDC, [xsi].hFont)

  ;Background like the parent dialog. The parent also sets the text color in hMemDC.
  invoke GetParent, [xsi].hWnd
  invoke SendMessage, xax, WM_CTLCOLORSTATIC, hMemDC, [xsi].hWnd
  .if xax == 0
    invoke GetSysColorBrush, COLOR_BTNFACE
  .endif
  mov hBgBrush, xax
  invoke FillRect, hMemDC, addr CRect, hBgBrush
  mov dTextColor, $32($invoke(GetTextColor, hMemDC))
  invoke SetBkMode, hMemDC, TRANSPARENT

  ;First visible line
  mov eax, [xsi].ViewOrigin.y
  neg eax
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  cdq
  idiv [xsi].Separation.y
  mov dLine, eax

  .while TRUE
    mov eax, dLine
    .break .if eax >= [xsi].EditorLines.dCount
    imul eax, [xsi].Separation.y
    add eax, [xsi].ViewOrigin.y
    .break .if SDWORD ptr eax >= CRect.bottom
    mov sdLineTop, eax

    mov xdi, $OCall([xsi].EditorLines::Collection.ItemAt, dLine)  ;xdi -> DB_RecordEditorLine
    mov xbx, [xdi].$Obj(DB_RecordEditorLine).pField               ;xbx -> DB_Field
    mov dEnabled, $32($OCall(xsi.IsLineEnabled, dLine))

    ;Radio button
    .if [xsi].dShowRadios != FALSE && [xbx].$Obj(DB_Field).pIndex != NULL
      m2m LRect.left, [xsi].sdPosX1, eax
      add eax, [xsi].BtnSize.x
      mov LRect.right, eax
      mov eax, sdLineTop
      add eax, [xsi].dEdtButOffsetY
      mov LRect.top, eax
      add eax, [xsi].BtnSize.y
      mov LRect.bottom, eax
      mov eax, dLine
      .if [xsi].hThemeButton != 0
        .if eax == [xsi].dSelIndexLine
          mov dState, RBS_CHECKEDNORMAL
        .else
          mov dState, RBS_UNCHECKEDNORMAL
        .endif
        .if [xsi].dEnabled == FALSE
          add dState, RBS_UNCHECKEDDISABLED - RBS_UNCHECKEDNORMAL
        .endif
        invoke DrawThemeBackground, [xsi].hThemeButton, hMemDC, BP_RADIOBUTTON, dState, \
                                    addr LRect, NULL
      .else
        .if eax == [xsi].dSelIndexLine
          mov dState, DFCS_BUTTONRADIO or DFCS_CHECKED
        .else
          mov dState, DFCS_BUTTONRADIO
        .endif
        .if [xsi].dEnabled == FALSE
          or dState, DFCS_INACTIVE
        .endif
        invoke DrawFrameControl, hMemDC, addr LRect, DFC_BUTTON, dState
      .endif
    .endif

    ;Field name (greyed when the line can not be edited)
    .if dEnabled != FALSE
      invoke SetTextColor, hMemDC, dTextColor
    .else
      invoke GetSysColor, COLOR_GRAYTEXT
      invoke SetTextColor, hMemDC, eax
    .endif
    m2m LRect.left, [xsi].sdPosX2, eax
    add eax, [xsi].StcSize.x
    mov LRect.right, eax
    mov eax, sdLineTop
    add eax, [xsi].dEdtStcOffsetY
    mov LRect.top, eax
    add eax, [xsi].StcSize.y
    mov LRect.bottom, eax
    invoke DrawTextA, hMemDC, addr [xbx].$Obj(DB_Field).Descriptor.bName, -1, addr LRect, \
                      DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS or DT_NOPREFIX

    ;Edit look-alike (the active line is covered by the real EDIT control)
    mov eax, dLine
    .if eax != [xsi].dActiveLine && SDWORD ptr [xsi].EdtSize.x > 0
      m2m LRect.left, [xsi].sdPosX3, eax
      add eax, [xsi].EdtSize.x
      mov LRect.right, eax
      m2m LRect.top, sdLineTop, eax
      add eax, [xsi].EdtSize.y
      mov LRect.bottom, eax

      ;Border first, then the background inside it. A real EDIT uses COLOR_WINDOW,
      ;or COLOR_BTNFACE when it is disabled or read only.
      s2s TRect, LRect, xax, xcx
      .if [xsi].hThemeEdit != 0
        .if dEnabled != FALSE
          mov dState, EPSN_NORMAL
        .else
          mov dState, EPSN_DISABLED
        .endif
        invoke DrawThemeBackground, [xsi].hThemeEdit, hMemDC, EP_EDITBORDER_NOSCROLL, dState, \
                                    addr LRect, NULL
        invoke InflateRect, addr TRect, -1, -1
      .else
        invoke DrawEdge, hMemDC, addr LRect, EDGE_SUNKEN, BF_RECT
        invoke InflateRect, addr TRect, -2, -2
      .endif
      .if dEnabled != FALSE
        invoke GetSysColorBrush, COLOR_WINDOW
      .else
        invoke GetSysColorBrush, COLOR_BTNFACE
      .endif
      invoke FillRect, hMemDC, addr TRect, xax

      mov xax, [xdi].$Obj(DB_RecordEditorLine).pText
      .if xax != NULL
        .if dEnabled != FALSE
          invoke GetSysColor, COLOR_WINDOWTEXT
        .else
          invoke GetSysColor, COLOR_GRAYTEXT
        .endif
        invoke SetTextColor, hMemDC, eax
        mov eax, LRect.left
        add eax, [xsi].dEdtTextX
        mov TRect.left, eax
        mov eax, LRect.top
        add eax, [xsi].dEdtTextY
        mov TRect.top, eax
        mov eax, LRect.right
        sub eax, [xsi].dEdtTextX
        mov TRect.right, eax
        m2m TRect.bottom, LRect.bottom, eax
        invoke DrawText, hMemDC, [xdi].$Obj(DB_RecordEditorLine).pText, -1, addr TRect, \
                         DT_SINGLELINE or DT_LEFT or DT_TOP or DT_NOPREFIX
      .endif
    .endif

    inc dLine
  .endw

  invoke BitBlt, hDC, 0, 0, CRect.right, CRect.bottom, hMemDC, 0, 0, SRCCOPY
  invoke SelectObject, hMemDC, hPrevFont
  invoke SelectObject, hMemDC, hPrevBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC

@@EndPaint:
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnScrollVert
; Purpose:    Event procedure for WM_VSCROLL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_RecordEditor.OnScrollVert, uses xsi, wParam:WPARAM, lParam:LPARAM
  local ScrollInfo:SCROLLINFO

;  DbgText "DB_RecordEditor.OnScrollVert"
  SetObject xsi
  mov xax, wParam
  .if ax == SB_THUMBTRACK
    mov ScrollInfo.cbSize, sizeof(ScrollInfo)
    mov ScrollInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].hWnd, SB_VERT, addr ScrollInfo
    mov eax, ScrollInfo.nTrackPos
    neg eax

  .elseif ax == SB_LINEUP
    mov eax, [xsi].ViewOrigin.y
    mov ecx, [xsi].Separation.y
    cdq
    idiv ecx
    .if edx == 0
      inc eax
    .endif
    imul ecx
    .if SDWORD ptr eax > 0
      xor eax, eax
    .endif

  .elseif ax == SB_LINEDOWN
    mov eax, [xsi].ViewOrigin.y
    mov ecx, [xsi].Separation.y
    cdq
    idiv ecx
    dec eax
    imul ecx
    mov ecx, [xsi].ViewExtent.y
    sub ecx, [xsi].CtlSize.y
    neg ecx
    .if SDWORD ptr eax < ecx
      mov eax, ecx
    .endif

  .elseif ax == SB_PAGEUP
    mov eax, [xsi].ViewOrigin.y
    mov ecx, [xsi].CtlSize.y
    add eax, ecx
    .if SDWORD ptr eax > 0
      xor eax, eax
    .endif

  .elseif ax == SB_PAGEDOWN
    mov eax, [xsi].ViewOrigin.y
    mov ecx, [xsi].CtlSize.y
    sub eax, ecx
    mov ecx, [xsi].ViewExtent.y
    sub ecx, [xsi].CtlSize.y
    neg ecx
    .if SDWORD ptr eax < ecx
      mov eax, ecx
    .endif

  .else
    jmp @F
  .endif

  mov [xsi].ViewOrigin.y, eax
  OCall xsi.CtlsMove

@@:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter. wParam = SIZE_xxx
;             Arg2: Second message parameter. lParam = POINTS containing client area size.
; Return:     eax = Zero if handled.

Method DB_RecordEditor.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  local NewCtlSize:POINT

;  DbgText "DB_RecordEditor.OnSize"
  SetObject xsi

  .if wParam != SIZE_MINIMIZED && lParam != 0           ;x = 0 & y = 0
    PntS2Pnt NewCtlSize, lParam

    mov eax, NewCtlSize.y
    .if eax > [xsi].CtlSize.y
      sub eax, [xsi].CtlSize.y
      add [xsi].ViewOrigin.y, eax
      .if !SIGN?
        m2z [xsi].ViewOrigin.y
      .endif
    .endif
    s2s [xsi].CtlSize, NewCtlSize, xax, xcx

    mov eax, [xsi].EditorLines.dCount
    .if eax != 0
      ;Calculate the new ViewExtent
      m2m [xsi].ViewExtent.x, [xsi].CtlSize.x, edx
      dec eax
      mul [xsi].Separation.y
      add eax, [xsi].EdtSize.y
      mov ecx, [xsi].Margin.y
      shl ecx, 1
      add ecx, eax
      xor eax, eax
      mov [xsi].ViewExtent.y, ecx
    .else
      xor ecx, ecx
      mov [xsi].EdtSize.x, ecx
      mov [xsi].ViewExtent.y, ecx
    .endif

    OCall xsi.CtlsMove

    xor eax, eax
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.OnThemeChanged
; Purpose:    Event procedure for WM_THEMECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_RecordEditor.OnThemeChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnThemeChanged, wParam, lParam
  OCall xsi.ThemesClose
  OCall xsi.ThemesOpen
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.PlaceEdit
; Purpose:    Move the EDIT control over the active line.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.PlaceEdit, uses xsi
  local sdPosY:SDWORD, sdWidth:SDWORD

  SetObject xsi
  mov eax, [xsi].dActiveLine
  .if eax != -1 && [xsi].hEdit != 0
    imul eax, [xsi].Separation.y
    add eax, [xsi].ViewOrigin.y
    mov sdPosY, eax
    mov eax, [xsi].EdtSize.x
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdWidth, eax
    invoke SetWindowPos, [xsi].hEdit, NULL, [xsi].sdPosX3, sdPosY, sdWidth, [xsi].EdtSize.y, \
                         SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOOWNERZORDER or SWP_SHOWWINDOW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.ShowRadioButtons
; Purpose:    Shows or hides all RadioButtons.
; Arguments:  Arg1: TRUE or FALSE.
; Return:     Nothing.

Method DB_RecordEditor.ShowRadioButtons, uses xsi, dShow:DWORD
  SetObject xsi
  m2m [xsi].dShowRadios, dShow, eax
  OCall xsi.CtlsMove
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.Startup
; Purpose:    Register the DB_RecordEditor object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.Startup
  local WC:WNDCLASSEX

;  DbgText "DB_RecordEditor.Startup"
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, 0
  m2m WC.lpfnWndProc, $MethodAddr(DB_RecordEditor.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, edx
  mov WC.hbrBackground, 0
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset(szDB_RecordEditorClass), xdx
  m2z WC.hIcon
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.ThemesClose
; Purpose:    Release the visual style handles.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.ThemesClose, uses xsi
  SetObject xsi
  .if [xsi].hThemeEdit != 0
    invoke CloseThemeData, [xsi].hThemeEdit
    m2z [xsi].hThemeEdit
  .endif
  .if [xsi].hThemeButton != 0
    invoke CloseThemeData, [xsi].hThemeButton
    m2z [xsi].hThemeButton
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.ThemesOpen
; Purpose:    Open the visual style handles used to draw the inactive lines.
;             If visual styles are off, the handles stay 0 and classic drawing is used.
; Arguments:  None.
; Return:     Nothing.

Method DB_RecordEditor.ThemesOpen, uses xsi
  SetObject xsi
  mov [xsi].hThemeEdit, $invoke(OpenThemeData, [xsi].hWnd, $OfsCStrW("Edit"))
  mov [xsi].hThemeButton, $invoke(OpenThemeData, [xsi].hWnd, $OfsCStrW("Button"))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_RecordEditor.WindowProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message ID.
; Note:       Window HANDLE is passed in pSelf (hidden argument).

Method DB_RecordEditor.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg, "DB_RecordEditor.WndProc"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    .if [xax].CREATESTRUCT.lpCreateParams == NULL
      ;If lpCreateParams is 0, then it is a resource call => Create new object instance
      mov xsi, $New(DB_RecordEditor)
      OCall xax::DB_RecordEditor.InitRes, pSelf
    .else
      ;Init call
      mov xsi, [xax].CREATESTRUCT.lpCreateParams
      m2m [xsi].$Obj(DB_RecordEditor).hWnd, pSelf, xdx
    .endif
    invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, xsi
    OCall xsi::DB_RecordEditor.Dispatch, pSelf, uMsg, wParam, lParam
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWL_USERDATA wasn't set,
    .if xax == NULL                                     ;GetWindowLong returns NULL
      invoke DefWindowProc, pSelf, uMsg, wParam, lParam
    .else
      OCall xax::DB_RecordEditor.Dispatch, pSelf, uMsg, wParam, lParam
    .endif
  .endif
MethodEnd

endif
