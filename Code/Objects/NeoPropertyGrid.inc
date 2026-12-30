; ==================================================================================================
; Title:      NeoPropertyGrid.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPropertyGrid objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPropertyGridClass, "OAC_NeoPropertyGrid"
else
  externdef szNeoPropertyGridClass:CHR                      ;Defined in the object library
endif

DEF_NEOPROPERTYGRID   textequ <DEF_NEOCONTROL>

NPGS_NODESCRIPTION    equ   BIT00                       ;Style: no area with the text of pHelp

;Types                                                   sdValue or pText
NPGT_CATEGORY         equ   0
NPGT_STRING           equ   1                           ;pText
NPGT_INTEGER          equ   2                           ;sdValue
NPGT_REAL4            equ   3                           ;sdValue = REAL4
NPGT_COLOR            equ   4                           ;sdValue = COLORREF
NPGT_BOOL             equ   5                           ;sdValue = 0 or 1
NPGT_LIST             equ   6                           ;sdValue = index
NPGT_FILE             equ   7                           ;pText
NPGT_PATH             equ   8                           ;pText
NPGT_CUSTOM           equ   9                           ;pText is shown, sdValue is free

;Flags
NPGF_READONLY         equ   BIT00
NPGF_COLLAPSED        equ   BIT01                       ;Category
NPGF_MIXED            equ   BIT02
NPGF_HEX              equ   BIT03                       ;Show an integer as hexadecimal number

;Messages, wParam = ID
NPGM_INSERT           equ   WM_USER + 1                 ;lParam -> NEOPROPERTY
NPGM_DELETEALL        equ   WM_USER + 2
NPGM_GETCOUNT         equ   WM_USER + 3
NPGM_SETVALUE         equ   WM_USER + 4                 ;lParam = value
NPGM_GETVALUE         equ   WM_USER + 5
;lParam -> text, for all types but not a list
NPGM_SETTEXT          equ   WM_USER + 6
NPGM_GETTEXT          equ   WM_USER + 7                 ;lParam -> buffer, NEO_TEXT_MAX characters
NPGM_SETFLAGS         equ   WM_USER + 8                 ;lParam = NPGF_xxx
NPGM_GETFLAGS         equ   WM_USER + 9
NPGM_SETSEL           equ   WM_USER + 10
NPGM_GETSEL           equ   WM_USER + 11
NPGM_SETSPLIT         equ   WM_USER + 12                ;wParam = part of the names in 1/1000
NPGM_GETSPLIT         equ   WM_USER + 13
NPGM_EDIT             equ   WM_USER + 14
NPGM_ENDEDIT          equ   WM_USER + 15                ;wParam = TRUE: take the value

WM_NEO_DROPEND        equ   WM_USER + 50                ;Private message

;Notifications
NPGN_CHANGING         equ   -3101
NPGN_CHANGED          equ   -3102
NPGN_SELCHANGED       equ   -3103
NPGN_BROWSE           equ   -3104

NEOPROPERTY struct
  dID         DWORD     ?
  dType       DWORD     ?                               ;NPGT_xxx
  dFlags      DWORD     ?                               ;NPGF_xxx
  sdValue     SDWORD    ?
  sdMin       SDWORD    ?
  sdMax       SDWORD    ?
  pName       PSTRING   ?
  pHelp       PSTRING   ?                               ;Description or NULL
  pText       PSTRING   ?
  pOptions    POINTER   ?
  lParam      LPARAM    ?                               ;Value of the application
NEOPROPERTY ends
PNEOPROPERTY typedef ptr NEOPROPERTY

NMNEOPROPERTY struct
  Hdr         NMHDR     <>
  dID         DWORD     ?                               ;-1 = nothing is selected
  dType       DWORD     ?
  lParam      LPARAM    ?
  pText       PSTRING   ?
  sdValue     SDWORD    ?
NMNEOPROPERTY ends

NEO_PROP_ROW struct                                     ;Private
  pNext       POINTER   ?                               ;-> NEO_PROP_ROW
  pName       PSTRING   ?
  pHelp       PSTRING   ?
  pText       PSTRING   ?
  pOptions    POINTER   ?
  lParam      LPARAM    ?
  dID         DWORD     ?
  dType       DWORD     ?
  dFlags      DWORD     ?
  sdValue     SDWORD    ?
  sdMin       SDWORD    ?
  sdMax       SDWORD    ?
  dRow        DWORD     ?                               ;-1 = in a closed category
NEO_PROP_ROW ends
PNEO_PROP_ROW typedef ptr NEO_PROP_ROW

; --------------------------------------------------------------------------------------------------
; Object:     NeoPropertyGrid
; Purpose:    Implement a list of names and values that the user can change.
; Notes:      - NPGM_INSERT adds a category or a property at the end. A property belongs to the last category.
;             - Texts are copied. IDs are numbers of the application, a category needs one too if it is used.
;             - The type of a property decides what the user gets: a text field, a check box, a drop-down, the
;               color palette or a dialog. NPGT_LIST: pOptions -> texts, each with a zero, then an empty one.
;               NPGT_FILE: pOptions -> filter like OPENFILENAME. NPGT_CUSTOM: the parent does it in NPGN_BROWSE.
;             - sdMin and sdMax limit an integer if they are different. NPGF_MIXED shows no value, for several
;               objects with different values. It goes away with the next change.
;             - WM_NOTIFY with NMNEOPROPERTY: NPGN_CHANGING (return TRUE = refuse it), NPGN_CHANGED,
;               NPGN_SELCHANGED and NPGN_BROWSE (return TRUE = no dialog of the control).
;             - Keyboard: Enter or F2 changes a value, a typed character starts a text, Alt + Down or F4 opens a list
;               or dialog, the space bar toggles. Left and Right close and open a category.
;             - The program needs NeoEdit, NeoComboBox and NeoColorComboBox for the types that use them, and the
;               libraries ComDlg32, Shell32 and Ole32.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoPropertyGrid", WS_TABSTOP, x, y, w, h

Object NeoPropertyGrid, NeoPropertyGridID, NeoScrollView
  RedefineMethod    Done
  VirtualMethod     DeleteAll
  VirtualMethod     FindRow,          DWORD
  VirtualMethod     RowAt,            DWORD
  VirtualMethod     IsEditable,       PNEO_PROP_ROW
  VirtualMethod     HasButton,        PNEO_PROP_ROW
  VirtualMethod     GetListText,      PNEO_PROP_ROW, DWORD
  VirtualMethod     GetValueText,     PNEO_PROP_ROW, PSTRING
  VirtualMethod     TakeText,         PNEO_PROP_ROW, PSTRING, POINTER
  VirtualMethod     SetValue,         PNEO_PROP_ROW, SDWORD, PSTRING
  VirtualMethod     NotifyRow,        DWORD, PNEO_PROP_ROW, SDWORD, PSTRING
  VirtualMethod     ChangeUser,       PNEO_PROP_ROW, SDWORD, PSTRING
  RedefineMethod    EditDone,         PSTRING
  VirtualMethod     BeginEdit,        PNEO_PROP_ROW, DWORD
  VirtualMethod     OpenDialog,       PNEO_PROP_ROW
  VirtualMethod     OpenDrop,         PNEO_PROP_ROW, PRECT
  StaticMethod      DropProc,         DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  VirtualMethod     EndDrop,          DWORD
  VirtualMethod     BuildRows
  RedefineMethod    Layout
  RedefineMethod    Scrolled
  RedefineMethod    GetRowCount
  RedefineMethod    GetFootHeight
  VirtualMethod     GetBoldFont
  VirtualMethod     NewFont
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  VirtualMethod     GetSplitX
  VirtualMethod     GetValueRect,     PNEO_PROP_ROW, PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     IsAtSplit,        SDWORD, SDWORD
  VirtualMethod     SelectRow,        PNEO_PROP_ROW, DWORD
  VirtualMethod     Expand,           PNEO_PROP_ROW, DWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  VirtualMethod     SetSplit,         DWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    OnGetDlgCode,     WPARAM, LPARAM
  RedefineMethod    OnChar,           WPARAM, LPARAM
  RedefineMethod    SearchText,       PSTRING, DWORD
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  RedefineMethod    PaintRows
  VirtualMethod     PaintRow,         PNEO_PROP_ROW
  RedefineMethod    Paint,            PRECT
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnDropEnd,      WM_NEO_DROPEND
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnInsert,       NPGM_INSERT
  VirtualEvent      OnDeleteAll,    NPGM_DELETEALL
  VirtualEvent      OnGetCount,     NPGM_GETCOUNT
  VirtualEvent      OnSetValue,     NPGM_SETVALUE
  VirtualEvent      OnGetValue,     NPGM_GETVALUE
  VirtualEvent      OnSetPropText,  NPGM_SETTEXT
  VirtualEvent      OnGetPropText,  NPGM_GETTEXT
  VirtualEvent      OnSetFlags,     NPGM_SETFLAGS
  VirtualEvent      OnGetFlags,     NPGM_GETFLAGS
  VirtualEvent      OnSetSel,       NPGM_SETSEL
  VirtualEvent      OnGetSel,       NPGM_GETSEL
  VirtualEvent      OnSetSplit,     NPGM_SETSPLIT
  VirtualEvent      OnGetSplit,     NPGM_GETSPLIT
  VirtualEvent      OnEdit,         NPGM_EDIT
  VirtualEvent      OnEndEdit,      NPGM_ENDEDIT

  Embed             Rows,           Collection          ;Visible rows, not owned
  DefineVariable    pFirst,         POINTER,    NULL    ;-> NEO_PROP_ROW
  DefineVariable    pLast,          POINTER,    NULL
  DefineVariable    dCount,         DWORD,      0       ;Categories and properties
  DefineVariable    pSelected,      POINTER,    NULL    ;-> NEO_PROP_ROW
  DefineVariable    pEditRow,       POINTER,    NULL    ;Row of the text field
  DefineVariable    pDropRow,       POINTER,    NULL    ;Row of the drop-down
  DefineVariable    hDrop,          HWND,       0
  DefineVariable    dSplit,         DWORD,      450     ;Part of the names in 1/1000
  DefineVariable    dSplitting,     DWORD,      FALSE   ;The line is moved
  DefineVariable    hBoldFont,      HFONT,      0       ;Created when it is needed

  RedefineVariable  pClassName,     offset szNeoPropertyGridClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_PROP_INDENT       equ   22                          ;Metrics at 96 DPI
NEO_PROP_BUTTON       equ   24
NEO_PROP_CHECK        equ   16
NEO_PROP_SPLIT        equ   3
NEO_PROP_GAP          equ   6
NPB_LIST              equ   1                           ;HasButton
NPB_DIALOG            equ   2

CStr szNeoPropCombo,  "OAC_NeoComboBox"
CStr szNeoPropColor,  "OAC_NeoColorComboBox"

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.BeginEdit
; Purpose:    Change a value: toggle it, open a list, a dialog or a text field.
; Arguments:  Arg1: -> NEO_PROP_ROW or NULL.
;             Arg2: TRUE = open the dialog of a file or folder, FALSE = text field.
; Return:     Nothing.

Method NeoPropertyGrid.BeginEdit, uses xbx xdi xsi, pRow:PNEO_PROP_ROW, dDialog:DWORD
  local Rct:RECT, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  OCall xsi.EndDrop, TRUE
  OCall xsi.IsEditable, xbx
  .if eax != FALSE
    OCall xsi.ShowRow, [xbx].dRow
    OCall xsi.GetValueRect, xbx, addr Rct
    mov eax, [xbx].dType
    .if eax == NPGT_BOOL
      xor edi, edi
      .if [xbx].sdValue == 0
        inc edi
      .endif
      OCall xsi.ChangeUser, xbx, edi, NULL              ;Last call, it can destroy the object
    .elseif eax == NPGT_LIST || eax == NPGT_COLOR
      OCall xsi.OpenDrop, xbx, addr Rct
    .elseif eax == NPGT_CUSTOM || (dDialog != FALSE && eax >= NPGT_FILE)
      OCall xsi.OpenDialog, xbx                         ;Last call, it can destroy the object
    .else
      OCall xsi.HasButton, xbx
      .if eax != 0
        OCall xsi.Scale, NEO_PROP_BUTTON
        sub Rct.right, eax
      .endif
      mov eax, Rct.right
      sub eax, Rct.left
      .if SDWORD ptr eax > 0
        OCall xsi.GetValueText, xbx, addr cText
        mov ebx, $32($OCall(xsi.Scale, NEO_VIEW_RING))  ;Its focus ring is outside of the cell
        GrowRect Rct, ebx
        OCall xsi.EditLabel, addr Rct, addr cText
        m2m [xsi].pEditRow, pRow, xax
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.BuildRows
; Purpose:    Collect the visible rows.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.BuildRows, uses xbx xdi xsi
  SetObject xsi
  OCall [xsi].Rows::Collection.DeleteAll
  mov xbx, [xsi].pFirst
  assume xbx:ptr NEO_PROP_ROW
  xor edi, edi                                          ;TRUE = the category is closed
  .while xbx != NULL
    mov [xbx].dRow, -1
    .if [xbx].dType == NPGT_CATEGORY
      xor edi, edi
      .if [xbx].dFlags & NPGF_COLLAPSED
        inc edi
      .endif
      m2m [xbx].dRow, [xsi].Rows.dCount, eax
      OCall [xsi].Rows::Collection.Insert, xbx
    .elseif edi == FALSE
      m2m [xbx].dRow, [xsi].Rows.dCount, eax
      OCall [xsi].Rows::Collection.Insert, xbx
    .endif
    mov xbx, [xbx].pNext
  .endw
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.ChangeUser
; Purpose:    The user has entered a value: ask the parent and take it.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: Value.
;             Arg3: -> Text or NULL.
; Return:     Nothing.

Method NeoPropertyGrid.ChangeUser, uses xbx xdi xsi, pRow:PNEO_PROP_ROW, sdValue:SDWORD, pText:PSTRING
  local hGrid:HWND, dRowID:DWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pRow
  m2m dRowID, [xbx].NEO_PROP_ROW.dID, eax
  m2m hGrid, [xsi].hWnd, xax
  .if pText != NULL
    invoke StrCCopy, addr cText, pText, NEO_TEXT_MAX - 1
    lea xax, cText
    mov pText, xax
  .endif
  OCall xsi.NotifyRow, NPGN_CHANGING, xbx, sdValue, pText
  mov edi, eax
  invoke IsWindow, hGrid                                ;The parent can destroy the object
  .if eax != FALSE
    .if edi != FALSE
      invoke MessageBeep, MB_ICONWARNING
    .else
      OCall xsi.FindRow, dRowID                         ;Or the property
      .if xax == xbx
        OCall xsi.SetValue, xbx, sdValue, pText
        OCall xsi.NotifyAccess
        OCall xsi.NotifyRow, NPGN_CHANGED, xbx, sdValue, pText ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.DeleteAll
; Purpose:    Remove all categories and properties.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.DeleteAll, uses xbx xsi
  local pNext:POINTER

  SetObject xsi
  OCall xsi.EndDrop, FALSE
  OCall xsi.EndEdit, FALSE
  mov xbx, [xsi].pFirst
  m2z [xsi].pFirst
  m2z [xsi].pLast
  m2z [xsi].pSelected
  m2z [xsi].dCount
  .if [xsi].Rows.pItems != NULL
    OCall [xsi].Rows::Collection.DeleteAll
  .endif
  .while xbx != NULL
    m2m pNext, [xbx].NEO_PROP_ROW.pNext, xax
    invoke StrDispose, [xbx].NEO_PROP_ROW.pName
    invoke StrDispose, [xbx].NEO_PROP_ROW.pHelp
    invoke StrDispose, [xbx].NEO_PROP_ROW.pText
    .if [xbx].NEO_PROP_ROW.pOptions != NULL
      MemFree [xbx].NEO_PROP_ROW.pOptions
    .endif
    MemFree xbx
    mov xbx, pNext
  .endw
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoPropertyGrid.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  OCall xsi.Update
  mov eax, sdValue
  dec eax
  mov xbx, $OCall(xsi.RowAt, eax)
  mov eax, dAction
  .if xbx == NULL
    mov eax, NAR_INVALID
    ExitMethod
  .elseif eax == NAX_SELECT
    OCall xsi.SelectRow, xbx, TRUE
  .elseif eax == NAX_SHOW
    OCall xsi.ShowRow, [xbx].NEO_PROP_ROW.dRow
  .elseif eax == NAX_EXPAND
    OCall xsi.Expand, xbx, TRUE
  .elseif eax == NAX_COLLAPSE
    OCall xsi.Expand, xbx, FALSE
  .elseif eax == NAX_INVOKE || eax == NAX_TOGGLE
    OCall xsi.IsEditable, xbx
    .if eax == FALSE
      mov eax, NAR_DISABLED
      ExitMethod
    .endif
    OCall xsi.SelectRow, xbx, TRUE
    OCall xsi.BeginEdit, xbx, FALSE                     ;Last call, it can destroy the object
  .else
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  mov eax, NAR_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.Done, uses xsi
  SetObject xsi
  OCall xsi.DeleteAll
  OCall [xsi].Rows::Collection.DeleteAll                ;The rows are not objects
  OCall [xsi].Rows::Collection.Done
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.DropProc
; Purpose:    Window procedure of the drop-down. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: ID.
;             Arg5: -> NeoPropertyGrid.
; Return:     xax = Result of the message.

Method NeoPropertyGrid.DropProc, uses xbx, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                                 xID:UINT_PTR, xRefData:DWORD_PTR
  mov xbx, xRefData
  mov eax, uMsg
  .if eax == WM_NCDESTROY
    invoke RemoveWindowSubclass, pSelf, $MethodAddr(NeoPropertyGrid.DropProc), xID
  .elseif eax == WM_GETDLGCODE
    mov eax, DLGC_WANTALLKEYS                           ;Enter and Esc too
    ExitMethod
  .elseif eax == WM_KILLFOCUS
    invoke PostMessage, [xbx].$Obj(NeoPropertyGrid).hWnd, WM_NEO_DROPEND, 0, 0
  .elseif eax == WM_KEYDOWN && (wParam == VK_ESCAPE || wParam == VK_RETURN)
    ;The list is closed first, the next key closes the control
    invoke PostMessage, [xbx].$Obj(NeoPropertyGrid).hWnd, WM_NEO_DROPEND, 0, 0
  .endif
  invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.EditDone
; Purpose:    The text control is closed.
; Arguments:  Arg1: -> New text or NULL.
; Return:     Nothing.

Method NeoPropertyGrid.EditDone, uses xbx xsi, pText:PSTRING
  local sdValue:SDWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, [xsi].pEditRow
  m2z [xsi].pEditRow
  .if xbx != NULL && pText != NULL
    OCall xsi.GetValueText, xbx, addr cText
    invoke StrComp, addr cText, pText
    .if eax != 0
      m2z sdValue
      OCall xsi.TakeText, xbx, pText, addr sdValue
      .if eax == FALSE
        invoke MessageBeep, MB_ICONWARNING
      .else
        mov xdx, pText
        mov eax, [xbx].NEO_PROP_ROW.dType
        .if eax == NPGT_INTEGER || eax == NPGT_REAL4 || eax == NPGT_COLOR
          xor edx, edx
        .endif
        mov pText, xdx
        OCall xsi.ChangeUser, xbx, sdValue, pText
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.EndDrop
; Purpose:    Close the drop-down.
; Arguments:  Arg1: TRUE = take its value.
; Return:     Nothing.

Method NeoPropertyGrid.EndDrop, uses xbx xdi xsi, dAccept:DWORD
  local sdValue:SDWORD, hFocus:HWND

  SetObject xsi
  mov xdi, [xsi].hDrop
  .if xdi != 0
    m2z [xsi].hDrop                                     ;The loss of the focus comes here too
    mov xbx, [xsi].pDropRow
    m2z [xsi].pDropRow
    .if [xbx].NEO_PROP_ROW.dType == NPGT_LIST
      invoke SendMessage, xdi, CB_GETCURSEL, 0, 0
    .else
      invoke SendMessage, xdi, BM_GETCOLOR, 0, 0
    .endif
    mov sdValue, eax
    invoke GetFocus
    .if xax == xdi
      invoke SetFocus, [xsi].hWnd
    .endif
    invoke DestroyWindow, xdi
    OCall xsi.Invalidate
    mov eax, sdValue
    .if dAccept != FALSE
      .if eax != [xbx].NEO_PROP_ROW.sdValue || ([xbx].NEO_PROP_ROW.dFlags & NPGF_MIXED)
        .if eax != -1
          OCall xsi.ChangeUser, xbx, sdValue, NULL      ;Last call, it can destroy the object
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Expand
; Purpose:    Open or close a category.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: TRUE = open it.
; Return:     Nothing.

Method NeoPropertyGrid.Expand, uses xbx xsi, pRow:PNEO_PROP_ROW, dOpen:DWORD
  SetObject xsi
  mov xbx, pRow
  .if xbx != NULL
    .if [xbx].NEO_PROP_ROW.dType == NPGT_CATEGORY
      OCall xsi.EndEdit, TRUE
      OCall xsi.EndDrop, TRUE
      or [xbx].NEO_PROP_ROW.dFlags, NPGF_COLLAPSED
      .if dOpen != FALSE
        and [xbx].NEO_PROP_ROW.dFlags, not NPGF_COLLAPSED
      .endif
      OCall xsi.Changed
      OCall xsi.Update
      mov xcx, [xsi].pSelected
      .if xcx != NULL && [xcx].NEO_PROP_ROW.dRow == -1
        OCall xsi.SelectRow, xbx, TRUE                  ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.FindRow
; Purpose:    Find a property.
; Arguments:  Arg1: ID.
; Return:     xax -> NEO_PROP_ROW or NULL.

Method NeoPropertyGrid.FindRow,, dPropID:DWORD
  SetObject xcx
  mov edx, dPropID
  mov xax, [xcx].pFirst
  .while xax != NULL
    .break .if [xax].NEO_PROP_ROW.dID == edx
    mov xax, [xax].NEO_PROP_ROW.pNext
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetAccess
; Purpose:    Describe the control and its rows for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoPropertyGrid.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[2*NEO_TEXT_MAX]:CHR, cValue[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  OCall xsi.Update
  m2m [xbx].dParts, [xsi].Rows.dCount, eax
  mov xdi, [xsi].pSelected
  .if [xbx].dPart == 0
    .if [xbx].pName != NULL
      or [xbx].dFlags, NAF_NAME
      OCall xsi.GetLabelName, [xbx].pName
    .endif
    mov [xbx].dType, UIA_TreeControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    .if xdi != NULL
      mov eax, [xdi].NEO_PROP_ROW.dRow
      inc eax
      mov [xbx].sdValue, eax
      and [xbx].dFlags, not NAF_FOCUSED                 ;The row has it
    .endif
  .else
    mov [xbx].dType, UIA_TreeItemControlTypeId
    mov [xbx].dPatterns, NAP_SELECT
    mov eax, [xbx].dPart
    dec eax
    OCall xsi.RowAt, eax
    .if xax != NULL
      .if xax == xdi
        mov [xbx].sdValue, BST_CHECKED
      .else
        and [xbx].dFlags, not NAF_FOCUSED
      .endif
      mov xdi, xax
      mov [xbx].dLevel, 2
      ;Position among the categories, or among the properties of the category
      xor ecx, ecx
      xor edx, edx
      mov xax, [xsi].pFirst
      .while xax != NULL
        .if [xdi].NEO_PROP_ROW.dType == NPGT_CATEGORY
          .if [xax].NEO_PROP_ROW.dType == NPGT_CATEGORY
            inc ecx
          .endif
        .elseif [xax].NEO_PROP_ROW.dType == NPGT_CATEGORY
          .break .if edx != 0
          xor ecx, ecx
        .else
          inc ecx
        .endif
        .if xax == xdi
          mov edx, ecx
        .endif
        mov xax, [xax].NEO_PROP_ROW.pNext
      .endw
      mov [xbx].dSetPos, edx
      mov [xbx].dSetSize, ecx
      .if [xdi].NEO_PROP_ROW.dType == NPGT_CATEGORY
        mov [xbx].dLevel, 1
        or [xbx].dPatterns, NAP_EXPAND
        .if !([xdi].NEO_PROP_ROW.dFlags & NPGF_COLLAPSED)
          or [xbx].dFlags, NAF_EXPANDED
        .endif
      .elseif [xdi].NEO_PROP_ROW.dType == NPGT_BOOL
        or [xbx].dPatterns, NAP_TOGGLE
        .if [xdi].NEO_PROP_ROW.sdValue != 0
          mov [xbx].sdMin, BST_CHECKED
        .endif
      .else
        OCall xsi.IsEditable, xdi
        .if eax != FALSE
          or [xbx].dPatterns, NAP_INVOKE                ;Opens the text field, list or dialog
        .endif
      .endif
      OCall xsi.GetRowRect, [xdi].NEO_PROP_ROW.dRow, addr [xbx].Bounds
      .if eax == FALSE
        or [xbx].dFlags, NAF_OFFSCREEN
      .endif
      .if [xbx].pName != NULL
        ;Name and value
        invoke StrCCopy, addr cText, [xdi].NEO_PROP_ROW.pName, NEO_TEXT_MAX - 3
        .if [xdi].NEO_PROP_ROW.dType != NPGT_CATEGORY && [xdi].NEO_PROP_ROW.dType != NPGT_BOOL
          invoke StrCat, addr cText, $OfsCStr(": ")
          OCall xsi.GetValueText, xdi, addr cValue
          invoke StrCat, addr cText, addr cValue
          mov cText[255*sizeof(CHR)], 0                 ;Size of pName
        .endif
        DCall NULL::NeoControl.CopyAccessText, [xbx].pName, addr cText
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetBoldFont
; Purpose:    Return the font of the categories.
; Arguments:  None.
; Return:     xax = Font HANDLE.

Method NeoPropertyGrid.GetBoldFont, uses xsi
  local Font:LOGFONT

  SetObject xsi
  .if [xsi].hBoldFont == 0
    OCall xsi.OnGetFont, 0, 0
    mov xdx, xax
    invoke GetObject, xdx, sizeof(LOGFONT), addr Font
    mov Font.lfWeight, FW_BOLD
    mov [xsi].hBoldFont, $invoke(CreateFontIndirect, addr Font)
  .endif
  mov xax, [xsi].hBoldFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetFootHeight
; Purpose:    Return the height of the description.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoPropertyGrid.GetFootHeight, uses xbx xsi
  SetObject xsi
  xor eax, eax
  .if !([xsi].dStyle & NPGS_NODESCRIPTION)
    OCall xsi.GetTextHeight
    lea ebx, [eax + 2*eax]                              ;Name and 2 lines of text
    OCall xsi.Scale, 3*NEO_PROP_GAP
    add eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetListText
; Purpose:    Return a text of a list.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: Index.
; Return:     xax -> Text or NULL if the index is too large.

Method NeoPropertyGrid.GetListText, uses xbx xdi, pRow:PNEO_PROP_ROW, dIndex:DWORD
  mov edi, dIndex
  mov xbx, pRow
  mov xbx, [xbx].NEO_PROP_ROW.pOptions
  .if xbx == NULL
    xor eax, eax
    ExitMethod
  .endif
  .while edi != 0 && CHR ptr [xbx] != 0
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax + sizeof(CHR)]
    dec edi
  .endw
  mov xax, xbx
  .if CHR ptr [xbx] == 0
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetRowCount
; Purpose:    Return the number of rows.
; Arguments:  None.
; Return:     eax = Number of rows.

Method NeoPropertyGrid.GetRowCount
  SetObject xcx
  mov eax, [xcx].Rows.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetSplitX
; Purpose:    Return the position of the line between names and values.
; Arguments:  None.
; Return:     eax = X position in client coordinates.

Method NeoPropertyGrid.GetSplitX
  SetObject xcx
  mov eax, [xcx].View.right
  sub eax, [xcx].View.left
  mul [xcx].dSplit
  mov ecx, 1000
  div ecx
  mov xcx, pSelf
  add eax, [xcx].View.left
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetValueRect
; Purpose:    Return the area of a value.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = FALSE if the row is not visible.

Method NeoPropertyGrid.GetValueRect, uses xbx xdi xsi, pRow:PNEO_PROP_ROW, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  mov xdi, pRow
  OCall xsi.GetRowRect, [xdi].NEO_PROP_ROW.dRow, xbx
  mov edi, eax
  .if eax != FALSE
    mov eax, [xbx].RECT.top                             ;Complete height, also at the lower border
    add eax, [xsi].dRowHeight
    mov [xbx].RECT.bottom, eax
    OCall xsi.GetSplitX
    inc eax
    mov [xbx].RECT.left, eax
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.GetValueText
; Purpose:    Write a value as a text.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: -> Buffer with NEO_TEXT_MAX characters.
; Return:     Nothing.

Method NeoPropertyGrid.GetValueText, uses xbx xdi xsi, pRow:PNEO_PROP_ROW, pBuffer:PSTRING
  SetObject xsi
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  mov eax, [xbx].dType
  .if [xbx].dFlags & NPGF_MIXED
    ;Several objects with different values: nothing to show
  .elseif eax == NPGT_INTEGER
    .if [xbx].dFlags & NPGF_HEX
      invoke wsprintf, xdi, $OfsCStr("0x%X"), [xbx].sdValue
    .else
      invoke wsprintf, xdi, $OfsCStr("%i"), [xbx].sdValue
    .endif
  .elseif eax == NPGT_REAL4
    fld REAL4 ptr [xbx].sdValue
    invoke St0ToStr, xdi, 0, 4, f_NOR or f_TRIM
    fstp st(0)
  .elseif eax == NPGT_COLOR
    mov ecx, [xbx].sdValue
    movzx eax, cl
    shl eax, 16
    mov ah, ch
    shr ecx, 16
    mov al, cl
    invoke wsprintf, xdi, $OfsCStr("#%06X"), eax
  .elseif eax == NPGT_BOOL
    mov xdx, $OfsCStr("Off")
    .if [xbx].sdValue != 0
      mov xdx, $OfsCStr("On")
    .endif
    invoke StrCopy, xdi, xdx
  .elseif eax == NPGT_LIST
    OCall xsi.GetListText, xbx, [xbx].sdValue
    .if xax != NULL
      invoke StrCCopy, xdi, xax, NEO_TEXT_MAX - 1
    .endif
  .elseif [xbx].pText != NULL
    invoke StrCCopy, xdi, [xbx].pText, NEO_TEXT_MAX - 1
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.HasButton
; Purpose:    Return the sign at the right end of a value.
; Arguments:  Arg1: -> NEO_PROP_ROW.
; Return:     eax = 0, NPB_LIST or NPB_DIALOG.

Method NeoPropertyGrid.HasButton,, pRow:PNEO_PROP_ROW
  mov xdx, pRow
  mov ecx, [xdx].NEO_PROP_ROW.dType
  xor eax, eax
  .if ecx == NPGT_LIST || ecx == NPGT_COLOR
    mov eax, NPB_LIST
  .elseif ecx == NPGT_FILE || ecx == NPGT_PATH || ecx == NPGT_CUSTOM
    mov eax, NPB_DIALOG
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.IsAtSplit
; Purpose:    Find out if a position is on the line between names and values.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = TRUE if it is there.

Method NeoPropertyGrid.IsAtSplit, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  xor ebx, ebx
  OCall xsi.PartAt, sdX, sdY
  dec eax
  OCall xsi.RowAt, eax
  .if xax != NULL
    .if [xax].NEO_PROP_ROW.dType != NPGT_CATEGORY
      OCall xsi.GetSplitX
      sub eax, sdX
      cdq
      xor eax, edx
      sub eax, edx
      mov ebx, eax
      OCall xsi.Scale, NEO_PROP_SPLIT
      .if ebx <= eax
        mov ebx, TRUE
      .else
        xor ebx, ebx
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.IsEditable
; Purpose:    Find out if the user can change a property.
; Arguments:  Arg1: -> NEO_PROP_ROW or NULL.
; Return:     eax = TRUE if possible.

Method NeoPropertyGrid.IsEditable,, pRow:PNEO_PROP_ROW
  SetObject xcx
  mov xdx, pRow
  xor eax, eax
  .if xdx != NULL && !([xcx].dCtlState & NEOS_DISABLED)
    .if [xdx].NEO_PROP_ROW.dType != NPGT_CATEGORY && !([xdx].NEO_PROP_ROW.dFlags & NPGF_READONLY)
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Layout
; Purpose:    Arrange everything.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.Layout, uses xsi
  SetObject xsi
  .if [xsi].BarH.hWnd != 0
    mov [xsi].dDirty, FALSE
    OCall xsi.BuildRows
    ACall xsi.Layout
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.NewFont
; Purpose:    The font has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.NewFont, uses xsi
  SetObject xsi
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.NotifyRow
; Purpose:    Send a notification about a property.
; Arguments:  Arg1: NPGN_xxx.
;             Arg2: -> NEO_PROP_ROW or NULL.
;             Arg3: Value.
;             Arg4: -> Text or NULL.
; Return:     eax = Result of the parent.

Method NeoPropertyGrid.NotifyRow, uses xbx xsi, dCode:DWORD, pRow:PNEO_PROP_ROW, sdValue:SDWORD, pText:PSTRING
  local Info:NMNEOPROPERTY

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMNEOPROPERTY)
  mov xbx, pRow
  mov Info.dID, -1
  .if xbx != NULL
    m2m Info.dID, [xbx].NEO_PROP_ROW.dID, eax
    m2m Info.dType, [xbx].NEO_PROP_ROW.dType, eax
    m2m Info.lParam, [xbx].NEO_PROP_ROW.lParam, xax
  .endif
  m2m Info.sdValue, sdValue, eax
  m2m Info.pText, pText, xax
  OCall xsi.SendNotify, addr Info, dCode                ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnChar
; Purpose:    Event procedure for WM_CHAR message. A character starts a text field, otherwise it searches.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].pSelected
  .if wParam > ' ' && xbx != NULL
    OCall xsi.IsEditable, xbx
    .if eax != FALSE
      mov ecx, [xbx].NEO_PROP_ROW.dType
      .if ecx == NPGT_STRING || ecx == NPGT_INTEGER || ecx == NPGT_REAL4 || ecx == NPGT_FILE || ecx == NPGT_PATH
        OCall xsi.BeginEdit, xbx, FALSE
        .if [xsi].hEdit != 0
          invoke PostMessage, [xsi].hEdit, WM_CHAR, wParam, lParam ;It replaces the selected text
        .endif
        xor eax, eax
        ExitMethod
      .endif
    .endif
  .endif
  ACall xsi.OnChar, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. It comes from the drop-down.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnCommand,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  movzx eax, wParam.DOUBLEWORD.HiWrd
  .if xdx != 0 && xdx == [xcx].hDrop
    .if eax == CBN_CLOSEUP || eax == CCBN_SELCHANGE
      mov xdx, [xcx].pDropRow
      ;CBN_SELCHANGE has the same number, the list is still open then
      .if eax == CBN_CLOSEUP || [xdx].NEO_PROP_ROW.dType == NPGT_COLOR
        invoke PostMessage, [xcx].hWnd, WM_NEO_DROPEND, 0, 0
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Rows::Collection.Init, xsi, 64, 256, COL_MAX_CAPACITY
  or [xsi].dNoBars, NVB_NOHORZ
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnDeleteAll
; Purpose:    Event procedure for NPGM_DELETEALL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnDeleteAll,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.DeleteAll
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndDrop, FALSE
  OCall xsi.EndEdit, FALSE
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, TRUE
  OCall xsi.EndDrop, TRUE
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnDropEnd
; Purpose:    Event procedure for WM_NEO_DROPEND message. The drop-down has lost the focus or its list is closed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnDropEnd, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hDrop != 0
    invoke GetAncestor, [xsi].hWnd, GA_ROOT
    invoke IsWindowEnabled, xax
    .if eax != FALSE                                    ;FALSE = the color dialog is open
      OCall xsi.EndDrop, TRUE                           ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnEdit
; Purpose:    Event procedure for NPGM_EDIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnEdit, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    OCall xsi.Update
    OCall xsi.SelectRow, xbx, TRUE
    OCall xsi.BeginEdit, xbx, TRUE                      ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnEndEdit
; Purpose:    Event procedure for NPGM_ENDEDIT message. wParam = TRUE takes the value.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnEndEdit, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndDrop, DWORD ptr wParam
  OCall xsi.EndEdit, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetCount
; Purpose:    Event procedure for NPGM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPropertyGrid.OnGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Enter opens an editor.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoPropertyGrid.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xdx, lParam
  .if xdx != NULL
    .if [xdx].MSG.message == WM_KEYDOWN && [xdx].MSG.wParam == VK_RETURN
      or eax, DLGC_WANTMESSAGE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetFlags
; Purpose:    Event procedure for NPGM_GETFLAGS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = NPGF_xxx.

Method NeoPropertyGrid.OnGetFlags,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindRow, DWORD ptr wParam
  .if xax != NULL
    mov eax, [xax].NEO_PROP_ROW.dFlags
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetPropText
; Purpose:    Event procedure for NPGM_GETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the property exists.

Method NeoPropertyGrid.OnGetPropText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    OCall xsi.GetValueText, xbx, lParam
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetSel
; Purpose:    Event procedure for NPGM_GETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = ID or -1.

Method NeoPropertyGrid.OnGetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, [xcx].pSelected
  mov eax, -1
  .if xdx != NULL
    mov eax, [xdx].NEO_PROP_ROW.dID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetSplit
; Purpose:    Event procedure for NPGM_GETSPLIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPropertyGrid.OnGetSplit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dSplit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnGetValue
; Purpose:    Event procedure for NPGM_GETVALUE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPropertyGrid.OnGetValue,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindRow, DWORD ptr wParam
  .if xax != NULL
    mov eax, [xax].NEO_PROP_ROW.sdValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnInsert
; Purpose:    Event procedure for NPGM_INSERT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoPropertyGrid.OnInsert, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr NEOPROPERTY
  .if [xbx].dType > NPGT_CUSTOM || [xbx].pName == NULL
    xor eax, eax
    ExitMethod
  .endif
  MemAlloc sizeof(NEO_PROP_ROW), MEM_INIT_ZERO
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  assume xdi:ptr NEO_PROP_ROW
  m2m [xdi].dID, [xbx].dID, eax
  m2m [xdi].dType, [xbx].dType, eax
  m2m [xdi].dFlags, [xbx].dFlags, eax
  m2m [xdi].sdValue, [xbx].sdValue, eax
  m2m [xdi].sdMin, [xbx].sdMin, eax
  m2m [xdi].sdMax, [xbx].sdMax, eax
  m2m [xdi].lParam, [xbx].lParam, xax
  mov [xdi].dRow, -1
  mov [xdi].pName, $invoke(StrNew, [xbx].pName)
  .if [xbx].pHelp != NULL
    mov [xdi].pHelp, $invoke(StrNew, [xbx].pHelp)
  .endif
  .if [xbx].pText != NULL
    mov [xdi].pText, $invoke(StrNew, [xbx].pText)
  .endif
  .if [xbx].pOptions != NULL
    ;Texts up to an empty one
    mov xax, [xbx].pOptions
    .while CHR ptr [xax] != 0
      .repeat
        add xax, sizeof(CHR)
      .until CHR ptr [xax] == 0
      add xax, sizeof(CHR)
    .endw
    add xax, sizeof(CHR)
    sub xax, [xbx].pOptions
    mov dLength, eax
    MemAlloc dLength
    mov [xdi].pOptions, xax
    .if xax != NULL
      invoke MemClone, xax, [xbx].pOptions, dLength
    .endif
  .endif
  mov xax, [xsi].pLast
  .if xax == NULL
    mov [xsi].pFirst, xdi
  .else
    mov [xax].NEO_PROP_ROW.pNext, xdi
  .endif
  mov [xsi].pLast, xdi
  inc [xsi].dCount
  OCall xsi.Changed
  mov eax, TRUE
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  .if [xsi].Rows.dCount == 0
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, [xsi].pSelected
  xor edi, edi
  .if xbx != NULL
    mov edi, [xbx].NEO_PROP_ROW.dRow
  .endif
  mov eax, DWORD ptr wParam
  .if eax == VK_HOME || xbx == NULL
    xor edi, edi
  .elseif eax == VK_END
    mov edi, [xsi].Rows.dCount
    dec edi
  .elseif eax == VK_UP
    .if edi != 0
      dec edi
    .endif
  .elseif eax == VK_DOWN
    inc edi
  .elseif eax == VK_PRIOR
    OCall xsi.GetPageRows
    sub edi, eax
    .if CARRY?
      xor edi, edi
    .endif
  .elseif eax == VK_NEXT
    OCall xsi.GetPageRows
    add edi, eax
  .else
    .if [xbx].NEO_PROP_ROW.dType == NPGT_CATEGORY
      .if eax == VK_LEFT || eax == VK_SUBTRACT
        OCall xsi.Expand, xbx, FALSE
      .elseif eax == VK_RIGHT || eax == VK_ADD
        OCall xsi.Expand, xbx, TRUE
      .elseif eax == VK_RETURN || eax == VK_SPACE
        mov eax, [xbx].NEO_PROP_ROW.dFlags
        and eax, NPGF_COLLAPSED
        OCall xsi.Expand, xbx, eax
      .endif
    .elseif eax == VK_RETURN || eax == VK_F2
      OCall xsi.BeginEdit, xbx, FALSE                   ;Last call, it can destroy the object
    .elseif eax == VK_F4
      OCall xsi.BeginEdit, xbx, TRUE                    ;Last call, it can destroy the object
    .elseif eax == VK_SPACE
      .if [xbx].NEO_PROP_ROW.dType == NPGT_BOOL || [xbx].NEO_PROP_ROW.dType == NPGT_LIST || \
          [xbx].NEO_PROP_ROW.dType == NPGT_COLOR
        OCall xsi.BeginEdit, xbx, TRUE                  ;Last call, it can destroy the object
      .endif
    .elseif eax == VK_LEFT
      ;Go to the category
      .while edi != 0
        dec edi
        OCall xsi.RowAt, edi
        .if [xax].NEO_PROP_ROW.dType == NPGT_CATEGORY
          OCall xsi.SelectRow, xax, TRUE                ;Last call, it can destroy the object
          .break
        .endif
      .endw
    .endif
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].Rows.dCount
  dec eax
  uMin edi, eax, edi
  OCall xsi.RowAt, edi
  OCall xsi.SelectRow, xax, TRUE                        ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = TRUE if the cursor was set.

Method NeoPropertyGrid.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  movzx eax, lParam.DOUBLEWORD.LoWrd
  mov xcx, wParam
  .if eax == HTCLIENT && xcx == [xsi].hWnd
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    mov eax, [xsi].dSplitting
    .if eax == FALSE
      OCall xsi.IsAtSplit, Pnt.x, Pnt.y
    .endif
    .if eax != FALSE
      invoke LoadCursor, 0, IDC_SIZEWE
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetFlags
; Purpose:    Event procedure for NPGM_SETFLAGS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the property exists.

Method NeoPropertyGrid.OnSetFlags, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    m2m [xbx].NEO_PROP_ROW.dFlags, DWORD ptr lParam, eax
    OCall xsi.Changed
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetPropText
; Purpose:    Event procedure for NPGM_SETTEXT message. The parent is not notified.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the text is possible.

Method NeoPropertyGrid.OnSetPropText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local sdValue:SDWORD

  SetObject xsi
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    m2m sdValue, [xbx].NEO_PROP_ROW.sdValue, eax
    .if lParam != NULL
      OCall xsi.TakeText, xbx, lParam, addr sdValue
      .if eax == FALSE
        ExitMethod
      .endif
    .endif
    OCall xsi.SetValue, xbx, sdValue, lParam
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetSel
; Purpose:    Event procedure for NPGM_SETSEL message. The category is opened.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnSetSel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, TRUE
  OCall xsi.EndDrop, TRUE
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    OCall xsi.Update
    .if [xbx].NEO_PROP_ROW.dRow == -1
      xor edx, edx                                      ;Last category before the property
      mov xax, [xsi].pFirst
      .while xax != xbx
        .if [xax].NEO_PROP_ROW.dType == NPGT_CATEGORY
          mov xdx, xax
        .endif
        mov xax, [xax].NEO_PROP_ROW.pNext
      .endw
      OCall xsi.Expand, xdx, TRUE
    .endif
  .endif
  OCall xsi.SelectRow, xbx, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetSplit
; Purpose:    Event procedure for NPGM_SETSPLIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPropertyGrid.OnSetSplit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetSplit, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSetValue
; Purpose:    Event procedure for NPGM_SETVALUE message. The parent is not notified.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the property exists.

Method NeoPropertyGrid.OnSetValue, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.FindRow, DWORD ptr wParam)
  .if xbx != NULL
    OCall xsi.SetValue, xbx, SDWORD ptr lParam, [xbx].NEO_PROP_ROW.pText
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt + Down opens the list or the dialog.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result.

Method NeoPropertyGrid.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ;Always, otherwise Alt opens the menu
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYDOWN, wParam, lParam
  .if wParam == VK_DOWN
    OCall xsi.BeginEdit, [xsi].pSelected, TRUE          ;Last call, it can destroy the object
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OpenDialog
; Purpose:    Let the parent or a dialog of Windows find a value.
; Arguments:  Arg1: -> NEO_PROP_ROW.
; Return:     Nothing.

Method NeoPropertyGrid.OpenDialog, uses xbx xdi xsi, pRow:PNEO_PROP_ROW
  local hGrid:HWND, hRoot:HWND, dDone:DWORD, Info:OPENFILENAME, Folder:BROWSEINFO
  local cPath[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  m2m hGrid, [xsi].hWnd, xax
  mov hRoot, $invoke(GetAncestor, hGrid, GA_ROOT)
  OCall xsi.NotifyRow, NPGN_BROWSE, xbx, [xbx].sdValue, [xbx].pText
  mov edi, eax
  invoke IsWindow, hGrid
  .if eax == FALSE || edi != FALSE
    ExitMethod
  .endif
  m2z dDone
  mov cPath[0], 0
  .if [xbx].dType == NPGT_FILE
    .if [xbx].pText != NULL
      invoke StrCCopy, addr cPath, [xbx].pText, NEO_TEXT_MAX - 1
    .endif
    invoke MemZero, addr Info, sizeof(OPENFILENAME)
    mov Info.lStructSize, sizeof(OPENFILENAME)
    m2m Info.hwndOwner, hRoot, xax
    m2m Info.lpstrFilter, [xbx].pOptions, xax
    lea xax, cPath
    mov Info.lpstrFile, xax
    mov Info.nMaxFile, NEO_TEXT_MAX
    mov Info.Flags, OFN_EXPLORER or OFN_HIDEREADONLY or OFN_PATHMUSTEXIST or OFN_NOCHANGEDIR
    invoke GetOpenFileName, addr Info
    mov dDone, eax
  .elseif [xbx].dType == NPGT_PATH
    invoke MemZero, addr Folder, sizeof(BROWSEINFO)
    m2m Folder.hwndOwner, hRoot, xax
    m2m Folder.lpszTitle, [xbx].pName, xax
    mov Folder.ulFlags, BIF_RETURNONLYFSDIRS or 40h     ;BIF_NEWDIALOGSTYLE
    invoke SHBrowseForFolder, addr Folder
    .if xax != NULL
      mov xdi, xax
      invoke SHGetPathFromIDList, xdi, addr cPath
      mov dDone, eax
      invoke CoTaskMemFree, xdi
    .endif
  .endif
  invoke IsWindow, hGrid
  .if eax != FALSE
    invoke SetFocus, hGrid
    .if dDone != FALSE
      OCall xsi.ChangeUser, xbx, 0, addr cPath          ;Last call, it can destroy the object
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.OpenDrop
; Purpose:    Show a drop-down in the row and open it.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: -> RECT of the value.
; Return:     Nothing.

Method NeoPropertyGrid.OpenDrop, uses xbx xdi xsi, pRow:PNEO_PROP_ROW, pRect:PRECT
  local Rct:RECT, dIndex:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, NEO_VIEW_RING))        ;Its focus ring is outside of the cell
  GrowRect Rct, ebx
  mov eax, Rct.left
  sub Rct.right, eax
  mov eax, Rct.top
  sub Rct.bottom, eax
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  mov xax, offset szNeoPropColor
  .if [xbx].dType == NPGT_LIST
    mov xax, offset szNeoPropCombo
  .endif
  invoke CreateWindowEx, 0, xax, NULL, WS_CHILD or WS_VISIBLE or CBS_DROPDOWNLIST, \
                         Rct.left, Rct.top, Rct.right, Rct.bottom, [xsi].hWnd, 2, hInstance, NULL
  .if xax != 0                                          ;0 = the program doesn't have this control
    mov xdi, xax
    mov [xsi].hDrop, xdi
    mov [xsi].pDropRow, xbx
    OCall xsi.OnGetFont, 0, 0
    invoke SendMessage, xdi, WM_SETFONT, xax, FALSE
    .if [xbx].dType == NPGT_LIST
      m2z dIndex
      .while TRUE
        OCall xsi.GetListText, xbx, dIndex
        .break .if xax == NULL
        invoke SendMessage, xdi, CB_ADDSTRING, 0, xax
        inc dIndex
      .endw
      mov eax, [xbx].sdValue
      .if [xbx].dFlags & NPGF_MIXED
        mov eax, -1
      .endif
      if TARGET_BITNESS eq 64
        cdqe
      endif
      invoke SendMessage, xdi, CB_SETCURSEL, xax, 0
    .else
      mov eax, [xbx].sdValue
      invoke SendMessage, xdi, BM_SETCOLOR, 0, xax
    .endif
    invoke SetWindowSubclass, xdi, $MethodAddr(NeoPropertyGrid.DropProc), 1, xsi
    invoke SetFocus, xdi
    invoke SendMessage, xdi, WM_KEYDOWN, VK_F4, 0
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Paint
; Purpose:    Paint frame, rows and description.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoPropertyGrid.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, sdPad:SDWORD, sdHeight:SDWORD

  SetObject xsi
  ACall xsi.Paint, pRect
  mov xbx, [xsi].pSelected
  mov sdHeight, $32($OCall(xsi.GetFootHeight))
  .if eax != 0
    CloneRect Rct, [xsi].View, xax
    mov eax, [xsi].sdBarWidth
    add Rct.right, eax
    mov eax, Rct.bottom
    mov Rct.top, eax
    mov edi, eax
    OCall xsi.Scale, 1
    add eax, Rct.top
    mov Rct.bottom, eax
    OCall xsi.GetColor, NTC_BORDER_DISABLED
    OCall xsi.FillBox, addr Rct, 0, eax
    invoke GdiFlush
    .if xbx != NULL
      mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
      add Rct.left, eax
      sub Rct.right, eax
      OCall xsi.Scale, NEO_PROP_GAP
      add eax, edi
      mov Rct.top, eax
      mov eax, sdHeight
      add eax, edi
      mov Rct.bottom, eax
      mov eax, NTC_TEXT
      .if [xsi].dCtlState & NEOS_DISABLED
        mov eax, NTC_TEXT_DISABLED
      .endif
      OCall xsi.GetColor, eax
      invoke SetTextColor, [xsi].Canvas.hDC, eax
      invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
      OCall xsi.GetBoldFont
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      invoke DrawText, [xsi].Canvas.hDC, [xbx].NEO_PROP_ROW.pName, -1, addr Rct, \
                       DT_SINGLELINE or DT_NOPREFIX or DT_END_ELLIPSIS
      .if [xbx].NEO_PROP_ROW.pHelp != NULL
        OCall xsi.GetTextHeight
        add Rct.top, eax
        OCall xsi.Scale, NEO_PROP_GAP/2
        add Rct.top, eax
        OCall xsi.OnGetFont, 0, 0
        invoke SelectObject, [xsi].Canvas.hDC, xax
        invoke DrawText, [xsi].Canvas.hDC, [xbx].NEO_PROP_ROW.pHelp, -1, addr Rct, \
                         DT_WORDBREAK or DT_NOPREFIX or DT_END_ELLIPSIS or DT_EDITCONTROL
      .endif
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PaintRow
; Purpose:    Paint a category or a property.
; Arguments:  Arg1: -> NEO_PROP_ROW.
; Return:     Nothing.

Method NeoPropertyGrid.PaintRow, uses xbx xdi xsi, pRow:PNEO_PROP_ROW
  local Row:RECT, Rct:RECT, dRowState:DWORD, sdPixel:SDWORD, sdSplit:SDWORD, dClrText:COLORREF
  local sdPad:SDWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  OCall xsi.GetRowRect, [xbx].dRow, addr Row
  .if eax == FALSE
    ExitMethod
  .endif
  mov eax, Row.top
  add eax, [xsi].dRowHeight
  mov Row.bottom, eax
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
  mov sdSplit, $32($OCall(xsi.GetSplitX))
  m2z dRowState
  .if xbx == [xsi].pSelected
    or dRowState, NVR_SELECTED or NVR_FOCUS
  .endif
  mov eax, [xbx].dRow
  inc eax
  .if eax == [xsi].dHotPart && [xsi].dPanning == FALSE
    or dRowState, NVR_HOT
  .endif

  .if [xbx].dType == NPGT_CATEGORY
    ;Arrow and bold text on the complete width
    mov dClrText, $32($OCall(xsi.PaintBox, addr Row, dRowState))
    CloneRect Rct, Row, xax
    OCall xsi.Scale, NEO_PROP_INDENT
    add eax, Rct.left
    mov Rct.right, eax
    mov edi, NEO_ARROW_DOWN
    .if [xbx].dFlags & NPGF_COLLAPSED
      mov edi, NEO_ARROW_RIGHT
    .endif
    OCall xsi.DrawArrow, addr Rct, edi, dClrText
    m2m Rct.left, Rct.right, eax
    m2m Rct.right, Row.right, eax
    OCall xsi.GetBoldFont
    mov xdi, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetTextColor, [xsi].Canvas.hDC, dClrText
    invoke DrawText, [xsi].Canvas.hDC, [xbx].pName, -1, addr Rct, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke SelectObject, [xsi].Canvas.hDC, xdi
    .if !([xbx].dFlags & NPGF_COLLAPSED)
      ;Upper line of the first value
      invoke GdiFlush
      mov edi, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
      mov eax, Row.bottom
      sub eax, sdPixel
      mov Row.top, eax
      m2m Row.left, sdSplit, eax
      OCall xsi.FillBox, addr Row, 0, edi
    .endif
    ExitMethod
  .endif

  ;Name
  CloneRect Rct, Row, xax
  m2m Rct.right, sdSplit, eax
  mov dClrText, $32($OCall(xsi.PaintBox, addr Rct, dRowState))
  .if ([xbx].dFlags & NPGF_READONLY) && !(dRowState & NVR_SELECTED)
    mov dClrText, $32($OCall(xsi.GetColor, NTC_TEXT_DISABLED))
  .endif
  OCall xsi.Scale, NEO_PROP_INDENT
  add Rct.left, eax
  mov eax, sdPad
  sub Rct.right, eax
  invoke SetTextColor, [xsi].Canvas.hDC, dClrText
  invoke DrawText, [xsi].Canvas.hDC, [xbx].pName, -1, addr Rct, \
                   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS

  ;Lines: beside the name and below the row
  invoke GdiFlush
  mov edi, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
  CloneRect Rct, Row, xax
  mov eax, sdSplit
  mov Rct.left, eax
  add eax, sdPixel
  mov Rct.right, eax
  OCall xsi.FillBox, addr Rct, 0, edi
  CloneRect Rct, Row, xax
  mov eax, Rct.bottom
  sub eax, sdPixel
  mov Rct.top, eax
  m2m Rct.left, sdSplit, eax
  OCall xsi.FillBox, addr Rct, 0, edi

  ;Value
  CloneRect Rct, Row, xax
  mov eax, sdSplit
  add eax, sdPad
  mov Rct.left, eax
  mov eax, sdPixel
  sub Rct.bottom, eax
  mov eax, NTC_TEXT
  .if ([xsi].dCtlState & NEOS_DISABLED) || ([xbx].dFlags & NPGF_READONLY)
    mov eax, NTC_TEXT_DISABLED
  .endif
  mov dClrText, $32($OCall(xsi.GetColor, eax))
  OCall xsi.IsEditable, xbx
  mov edi, eax
  .if eax != FALSE && dRowState != 0
    ;Sign for a list or a dialog
    OCall xsi.HasButton, xbx
    .if eax != 0
      mov edi, eax
      m2m Row.left, Rct.right, ecx
      OCall xsi.Scale, NEO_PROP_BUTTON
      sub Row.left, eax
      mov ecx, Row.left
      sub ecx, sdPixel
      mov Rct.right, ecx
      .if edi == NPB_LIST
        OCall xsi.DrawArrow, addr Row, NEO_ARROW_DOWN, dClrText
      .else
        ;Three dots
        mov eax, Row.left
        add eax, Row.right
        sar eax, 1
        mov ecx, sdPixel
        lea ecx, [ecx + 4*ecx]                          ;5 pixels from dot to dot
        sub eax, ecx
        sub eax, sdPixel
        mov Row.left, eax
        mov eax, Row.top
        add eax, Row.bottom
        sar eax, 1
        mov Row.top, eax
        add eax, sdPixel
        add eax, sdPixel
        mov Row.bottom, eax
        mov edi, 3
        .repeat
          mov eax, Row.left
          add eax, sdPixel
          add eax, sdPixel
          mov Row.right, eax
          OCall xsi.FillBox, addr Row, sdPixel, dClrText
          mov ecx, sdPixel
          lea ecx, [ecx + 4*ecx]
          add Row.left, ecx
          dec edi
        .until ZERO?
      .endif
    .endif
  .endif
  .if [xbx].dType == NPGT_BOOL
    ;Check box
    CloneRect Row, Rct, xax
    OCall xsi.Scale, NEO_PROP_CHECK
    mov edi, eax
    add eax, Row.left
    mov Row.right, eax
    mov eax, Row.top
    add eax, Row.bottom
    sub eax, edi
    sar eax, 1
    mov Row.top, eax
    add eax, edi
    mov Row.bottom, eax
    mov edi, BST_UNCHECKED
    .if [xbx].dFlags & NPGF_MIXED
      mov edi, BST_INDETERMINATE
    .elseif [xbx].sdValue != 0
      mov edi, BST_CHECKED
    .endif
    OCall xsi.PaintCheck, addr Row, edi, 0
  .else
    .if [xbx].dType == NPGT_COLOR && !([xbx].dFlags & NPGF_MIXED)
      ;Color field
      CloneRect Row, Rct, xax
      OCall xsi.Scale, NEO_PROP_CHECK
      mov edi, eax
      add eax, Row.left
      mov Row.right, eax
      add eax, sdPad
      mov Rct.left, eax
      mov eax, Row.top
      add eax, Row.bottom
      sub eax, edi
      sar eax, 1
      mov Row.top, eax
      add eax, edi
      mov Row.bottom, eax
      OCall xsi.GetColor, NTC_BORDER
      OCall xsi.FillBox, addr Row, sdPixel, eax
      mov edi, sdPixel
      neg edi
      GrowRect Row, edi
      OCall xsi.FillBox, addr Row, 0, [xbx].sdValue
      invoke GdiFlush
    .endif
    OCall xsi.GetValueText, xbx, addr cText
    invoke SetTextColor, [xsi].Canvas.hDC, dClrText
    invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PaintRows
; Purpose:    Paint the rows.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.PaintRows, uses xbx xdi xsi
  SetObject xsi
  OCall xsi.GetPageRows
  add eax, [xsi].dTopRow
  inc eax
  mov edi, eax
  mov ebx, [xsi].dTopRow
  .while ebx <= edi
    OCall xsi.RowAt, ebx
    .break .if xax == NULL
    OCall xsi.PaintRow, xax
    inc ebx
  .endw
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Row + 1, the number of rows + 1 for the free area, or NEO_PART_NONE.

Method NeoPropertyGrid.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov eax, sdY
  mov ecx, sdX
  .if SDWORD ptr eax < [xsi].View.top || SDWORD ptr eax >= [xsi].View.bottom || \
      SDWORD ptr ecx < [xsi].View.left || SDWORD ptr ecx >= [xsi].View.right || [xsi].dRowHeight == 0
    mov eax, NEO_PART_NONE
  .else
    sub eax, [xsi].View.top
    xor edx, edx
    div [xsi].dRowHeight
    add eax, [xsi].dTopRow
    .if eax > [xsi].Rows.dCount
      mov eax, [xsi].Rows.dCount
    .endif
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.PartCancel
  SetObject xcx
  m2z [xcx].dSplitting
  mov [xcx].dPanning, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PartDrag
; Purpose:    The line between names and values is moved, or a finger scrolls.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoPropertyGrid.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dSplitting != FALSE
    mov eax, sdX
    sub eax, [xsi].View.left
    mov ecx, [xsi].View.right
    sub ecx, [xsi].View.left
    .if SDWORD ptr ecx > 0
      sMax eax, 0, eax
      mov edx, 1000
      mul edx
      div ecx                                           ;ecx is still the width
      OCall xsi.SetSplit, eax
    .endif
  .else
    OCall xsi.IsTouchInput
    .if eax != FALSE
      OCall xsi.PanMove, sdX, sdY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PartPress
; Purpose:    A mouse button or finger was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoPropertyGrid.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.EndDrop, TRUE
  OCall xsi.PanStart, sdX, sdY
  mov [xsi].dSplitting, $32($OCall(xsi.IsAtSplit, sdX, sdY))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = still on the part.
; Return:     Nothing.

Method NeoPropertyGrid.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local hGrid:HWND, Rct:RECT

  SetObject xsi
  m2m hGrid, [xsi].hWnd, xax
  .if [xsi].dSplitting != FALSE
    m2z [xsi].dSplitting
  .elseif [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
    OCall xsi.Invalidate
  .elseif dInside != FALSE
    mov eax, dPart
    dec eax
    mov xbx, $OCall(xsi.RowAt, eax)
    .if xbx != NULL
      OCall xsi.SelectRow, xbx, TRUE
      invoke IsWindow, hGrid                            ;The parent can destroy the object
      .if eax == FALSE || xbx != [xsi].pSelected
        ExitMethod
      .endif
      .if [xbx].NEO_PROP_ROW.dType == NPGT_CATEGORY
        OCall xsi.Scale, NEO_PROP_INDENT
        add eax, [xsi].View.left
        .if SDWORD ptr eax > [xsi].sdDragX
          mov [xsi].dClickPart, NEO_PART_NONE           ;Each click on the arrow counts
          mov eax, TRUE
        .else
          OCall xsi.IsDoubleClick, dPart
        .endif
        .if eax != FALSE
          mov eax, [xbx].NEO_PROP_ROW.dFlags
          and eax, NPGF_COLLAPSED
          OCall xsi.Expand, xbx, eax                    ;Last call, it can destroy the object
        .endif
      .else
        OCall xsi.GetValueRect, xbx, addr Rct
        mov eax, [xsi].sdDragX
        .if SDWORD ptr eax >= Rct.left
          ;A click on the sign at the right opens the dialog
          OCall xsi.Scale, NEO_PROP_BUTTON
          mov ecx, Rct.right
          sub ecx, eax
          xor edx, edx
          .if SDWORD ptr ecx <= [xsi].sdDragX
            inc edx
          .endif
          mov edi, edx
          OCall xsi.BeginEdit, xbx, edi                 ;Last call, it can destroy the object
        .else
          OCall xsi.IsDoubleClick, dPart
          .if eax != FALSE
            OCall xsi.BeginEdit, xbx, TRUE              ;Last call, it can destroy the object
          .endif
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.RowAt
; Purpose:    Return a visible row.
; Arguments:  Arg1: Index.
; Return:     xax -> NEO_PROP_ROW or NULL.

Method NeoPropertyGrid.RowAt,, dRow:DWORD
  SetObject xcx
  mov edx, dRow
  xor eax, eax
  .if edx < [xcx].Rows.dCount
    mov xax, [xcx].Rows.pItems
    mov xax, [xax + sizeof(POINTER)*xdx]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Scrolled
; Purpose:    The visible part has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.Scrolled
  SetObject xcx
  OCall xcx.EndDrop, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.SearchText
; Purpose:    Select the next property that starts with a text.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE = start after the selected row, FALSE = with it.
; Return:     Nothing.

Method NeoPropertyGrid.SearchText, uses xbx xdi xsi, pText:PSTRING, dNext:DWORD
  local dLength:DWORD, pRow:POINTER

  SetObject xsi
  mov dLength, $32($invoke(StrLength, pText))
  mov ebx, -1
  mov xcx, [xsi].pSelected
  .if xcx != NULL
    mov ebx, [xcx].NEO_PROP_ROW.dRow
    .if dNext == FALSE
      dec ebx
    .endif
  .endif
  mov edi, [xsi].Rows.dCount
  .while edi != 0
    dec edi
    inc ebx
    .if ebx >= [xsi].Rows.dCount
      xor ebx, ebx
    .endif
    mov pRow, $OCall(xsi.RowAt, ebx)
    invoke StrCIComp, [xax].NEO_PROP_ROW.pName, pText, dLength
    .if eax == 0
      OCall xsi.SelectRow, pRow, TRUE                   ;Last call, it can destroy the object
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.SelectRow
; Purpose:    Select a row.
; Arguments:  Arg1: -> NEO_PROP_ROW or NULL.
;             Arg2: TRUE = tell it the parent.
; Return:     Nothing.

Method NeoPropertyGrid.SelectRow, uses xbx xsi, pRow:PNEO_PROP_ROW, dNotify:DWORD
  local dPart:DWORD, dFocused:DWORD

  SetObject xsi
  mov xbx, pRow
  .if xbx != NULL
    OCall xsi.ShowRow, [xbx].NEO_PROP_ROW.dRow
  .endif
  .if xbx != [xsi].pSelected
    mov [xsi].pSelected, xbx
    OCall xsi.Invalidate
    .if xbx != NULL
      mov eax, [xbx].NEO_PROP_ROW.dRow
      inc eax
      mov dPart, eax
      mov eax, [xsi].dCtlState
      and eax, NEOS_FOCUSED
      mov dFocused, eax
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, dPart, dFocused
    .endif
    .if dNotify != FALSE
      OCall xsi.NotifyRow, NPGN_SELCHANGED, xbx, 0, NULL ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.SetSplit
; Purpose:    Set the part of the names.
; Arguments:  Arg1: 1/1000 of the width, it is limited.
; Return:     Nothing.

Method NeoPropertyGrid.SetSplit, uses xsi, dValue:DWORD
  SetObject xsi
  mov eax, dValue
  uMax eax, 100, eax
  uMin eax, 900, eax
  mov [xsi].dSplit, eax
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.SetValue
; Purpose:    Change a value without a notification.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: Value, for all types with a number.
;             Arg3: -> Text for the types with a text, otherwise NULL.
; Return:     Nothing.

Method NeoPropertyGrid.SetValue, uses xbx xsi, pRow:PNEO_PROP_ROW, sdValue:SDWORD, pText:PSTRING
  SetObject xsi
  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  and [xbx].dFlags, not NPGF_MIXED
  m2m [xbx].sdValue, sdValue, eax
  .if [xbx].dType == NPGT_STRING || [xbx].dType >= NPGT_FILE
    mov xax, pText
    .if xax != [xbx].pText || xax == NULL
      invoke StrDispose, [xbx].pText
      m2z [xbx].pText
      .if pText != NULL
        mov [xbx].pText, $invoke(StrNew, pText)
      .endif
    .endif
  .endif
  OCall xsi.Invalidate
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.TakeText
; Purpose:    Read a value from a text.
; Arguments:  Arg1: -> NEO_PROP_ROW.
;             Arg2: -> Text.
;             Arg3: -> SDWORD that receives the value.
; Return:     eax = FALSE if the text is not possible.

Method NeoPropertyGrid.TakeText, uses xbx xdi, pRow:PNEO_PROP_ROW, pText:PSTRING, pValue:POINTER
  local cText[NEO_TEXT_MAX]:CHR, cRaw[NEO_TEXT_MAX]:CHR

  mov xbx, pRow
  assume xbx:ptr NEO_PROP_ROW
  invoke StrCCopy, addr cRaw, pText, NEO_TEXT_MAX - 1
  invoke StrLRTrim, addr cText, addr cRaw
  mov eax, [xbx].dType
  .if eax == NPGT_INTEGER || eax == NPGT_COLOR
    xor edx, edx
    .if cText[0] == '0' && (cText[1*sizeof(CHR)] == 'x' || cText[1*sizeof(CHR)] == 'X')
      mov edx, 2
    .elseif cText[0] == '#'
      mov edx, 1
    .endif
    .if edx != 0
      ;Hexadecimal number
      lea xdi, [cText + sizeof(CHR)*xdx]
      xor ecx, ecx
      xor edx, edx                                      ;Number of digits
      .while TRUE
        movzx eax, CHR ptr [xdi]
        .break .if eax == 0
        .if eax >= '0' && eax <= '9'
          sub eax, '0'
        .else
          or eax, 20h
          .if eax < 'a' || eax > 'f'
            xor edx, edx
            .break
          .endif
          sub eax, 'a' - 10
        .endif
        shl ecx, 4
        or ecx, eax
        inc edx
        add xdi, sizeof(CHR)
      .endw
      .if edx == 0 || edx > 8
        xor eax, eax
        ExitMethod
      .endif
      .if [xbx].dType == NPGT_COLOR
        bswap ecx                                       ;RRGGBB => COLORREF
        shr ecx, 8
      .endif
      mov eax, ecx
    .else
      invoke dec2dword, addr cText
      .if ecx != 0 || cText[0] == 0
        xor eax, eax
        ExitMethod
      .endif
    .endif
    .if [xbx].dType == NPGT_INTEGER
      mov ecx, [xbx].sdMin
      .if ecx != [xbx].sdMax && (SDWORD ptr eax < ecx || SDWORD ptr eax > [xbx].sdMax)
        xor eax, eax
        ExitMethod
      .endif
    .endif
    mov xdx, pValue
    mov [xdx], eax
  .elseif eax == NPGT_REAL4
    lea xdx, cText
    .while CHR ptr [xdx] != 0
      .if CHR ptr [xdx] == ','                          ;Decimal separator of many countries
        mov CHR ptr [xdx], '.'
      .endif
      add xdx, sizeof(CHR)
    .endw
    .if cText[0] == 0 || $32($invoke(StrLength, addr cText)) > 19
      xor eax, eax
      ExitMethod
    .endif
    fnclex                                              ;StrToSt0 checks the sticky exception flags
    invoke StrToSt0, addr cText
    .if eax != f_OK
      fstp st(0)
      xor eax, eax
      ExitMethod
    .endif
    mov xdx, pValue
    fstp REAL4 ptr [xdx]
  .endif
  mov eax, TRUE
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPropertyGrid.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoPropertyGridClass, $MethodAddr(NeoPropertyGrid.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPropertyGrid.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPropertyGrid.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoPropertyGridID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
