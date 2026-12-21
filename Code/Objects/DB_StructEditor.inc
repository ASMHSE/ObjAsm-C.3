; ==================================================================================================
; Title:      DB_StructEditor.inc
; Author:     G. Friedrich
; Version:    C.2.1
; Purpose:    ObjAsm Database DB_StructEditor object.
; Notes:      Version C.1.1, August 2019
;             - Initial release.
;             Version C.2.0, December 2026
;             - Owner drawn lines. Each DB_StructEditorLine keeps its values in memory (Model).
;               Only one set of real controls exists. It is placed over the selected line; all
;               other lines are painted (double buffered) to look like the controls.
;               Resizing and scrolling no longer depend on the number of fields.
;             - Keyboard: Up/Down in the name and index fields move to the previous/next line.
;             Version C.2.1, December 2026
;             - Per monitor DPI: the ComboBox button and UpDown widths use the DPI of the control
;               (GetSystemMetricsForDpi, 16 px at 96 dpi). On WM_DPICHANGED_AFTERPARENT the pixel
;               metrics are rescaled, the dialog font is taken again (or a rescaled copy is used)
;               and the layout is recalculated. The icon box cache is keyed by icon and size.
; ==================================================================================================


SEL_FLAG_INIT           equ   BIT00     ;Control is initializing, nofications are ignored
SEL_FLAG_SELECTED       equ   BIT01
SEL_FLAG_DATA_LOSS      equ   BIT02
SEL_FLAG_CHANGES_SAVED  equ   BIT03
SEL_FLAG_INDEX_REBUILD  equ   BIT04     ;Index complete rebuild required after data mutation

SEL_FLAG_CHANGE_POS     equ   BIT08
SEL_FLAG_CHANGE_NAME    equ   BIT09
SEL_FLAG_CHANGE_TYPE    equ   BIT10
SEL_FLAG_CHANGE_LENGTH  equ   BIT11
SEL_FLAG_CHANGE_PARAM   equ   BIT12
SEL_FLAG_CHANGE_INDEX   equ   BIT13     ;Index file name changed
SEL_FLAG_CHANGE_DATA    equ   SEL_FLAG_CHANGE_NAME or SEL_FLAG_CHANGE_TYPE or \
                              SEL_FLAG_CHANGE_LENGTH or SEL_FLAG_CHANGE_PARAM
SEL_FLAG_CHANGE_ANY     equ   SEL_FLAG_CHANGE_DATA or SEL_FLAG_CHANGE_POS or SEL_FLAG_CHANGE_INDEX

;Enable state of the line items (SEL_MODEL.dEnaMask)
SEL_ENA_NAME            equ   BIT00
SEL_ENA_TYPE            equ   BIT01
SEL_ENA_LENGTH          equ   BIT02
SEL_ENA_PARAM           equ   BIT03
SEL_ENA_INDEX           equ   BIT04

SEL_LENGTH_CHARS        equ   8
SEL_PARAM_CHARS         equ   16

;Content of the line controls. It replaces the per line windows.
SEL_MODEL struct
  bName         CHRA      DB_FIELD_NAME_SIZE dup (?)    ;Name edit (ANSI)
  bType         BYTE      ?                             ;Type combo (FDT_xxx)
  cLength       CHR       SEL_LENGTH_CHARS dup (?)      ;Length edit
  cParam        CHR       SEL_PARAM_CHARS dup (?)       ;Param edit
  pIndex        PSTRING   ?                             ;Index edit or NULL
  dEnaMask      DWORD     ?                             ;SEL_ENA_xxx
SEL_MODEL ends

Object DB_StructEditorLine, DB_StructEditorLineID, Primer
  VirtualMethod     CtlsEnable,         DWORD
  VirtualMethod     CtlsGet,            $ObjPtr(DB_Field)
  VirtualMethod     CtlsRead
  VirtualMethod     CtlsSet,            $ObjPtr(DB_Field), DWORD
  VirtualMethod     CtlsSetDefaults
  VirtualMethod     CtlsSetStandards
  VirtualMethod     CheckChanges
  VirtualMethod     DisableParam
  VirtualMethod     DisplayInfo
  RedefineMethod    Done
  VirtualMethod     GetEditor
  VirtualMethod     GetIndexText,       PSTRING, DWORD
  VirtualMethod     GetIndexTextA,      PSTRINGA, DWORD
  VirtualMethod     GetNameA,           PSTRINGA, DWORD
  RedefineMethod    Init,               $ObjPtr(Collection)
  VirtualMethod     Refresh
  VirtualMethod     SetIndexText,       PSTRING
  VirtualMethod     SetParam,           PSTRING
  VirtualMethod     ShowBalloon,        POINTER

  DefineVariable    dFlags,             DWORD,      0
  DefineVariable    Model,              SEL_MODEL,  {}

  DefineVariable    dPrvFieldPos,       DWORD,      -1        ;From DB_StructEditorDlg.dAppendIndex
  DefineVariable    pPrvFieldIndex,     $ObjPtr(DB_Index), NULL
  DefineVariable    MutationInfo,       FIELD_MUTATION,  {}
ObjectEnd


Object DB_StructEditor, DB_StructEditorID, WinPrimer
  VirtualMethod     CtlsEnable,         DWORD
  VirtualMethod     CtlsGet,            $ObjPtr(DB_Table)
  VirtualMethod     CtlsInit
  VirtualMethod     CtlsMove
  VirtualMethod     CtlsRead
  VirtualMethod     CtlsSet,            $ObjPtr(DB_Table)
  VirtualMethod     Dispatch,           HWND, DWORD, WPARAM, LPARAM
  RedefineMethod    Done
  VirtualMethod     EnsureVisible,      $ObjPtr(DB_StructEditorLine)
  RedefineMethod    Init,               POINTER, HWND
  VirtualMethod     InitRes,            HWND
  VirtualMethod     LoadControls
  VirtualMethod     MoveSelection,      SDWORD
  VirtualMethod     PlaceControls
  VirtualMethod     Select,             $ObjPtr(DB_StructEditorLine)
  StaticMethod      Startup
  VirtualMethod     StoreControls
  VirtualMethod     ThemesClose
  VirtualMethod     ThemesOpen
  VirtualMethod     WndProc,            DWORD, WPARAM, LPARAM

  ;Events
  StaticEvent       OnCommand,          WM_COMMAND
  StaticEvent       OnCreate,           WM_CREATE
  StaticEvent       OnDpiChanged,       WM_DPICHANGED_AFTERPARENT
  StaticEvent       OnEnable,           WM_ENABLE
  StaticEvent       OnEraseBkgnd,       WM_ERASEBKGND
  StaticEvent       OnLButtonDown,      WM_LBUTTONDOWN
  StaticEvent       OnMouseWheel,       WM_MOUSEWHEEL
  StaticEvent       OnPaint,            WM_PAINT
  StaticEvent       OnVScroll,          WM_VSCROLL
  StaticEvent       OnSize,             WM_SIZE
  RedefineMethod    OnThemeChanged,     WPARAM, LPARAM      ;WinPrimer event

  DefineVariable    dAllowErase,        DWORD,      0
  DefineVariable    hDWP,               HANDLE,     0

  ;UI elements
  Embed             EditorLines,        Collection
  DefineVariable    hFont,              HFONT,      0
  DefineVariable    hOwnFont,           HFONT,      0       ;DPI rescaled copy of the parent font
  DefineVariable    dDpi,               DWORD,      96      ;DPI of the control
  DefineVariable    hInfoBrush,         HBRUSH,     0
  DefineVariable    pSelEditorLine,     $ObjPtr(DB_StructEditorLine),   NULL
  DefineVariable    hSelected,          HICON,      0
  DefineVariable    hSelGreen,          HICON,      0
  DefineVariable    hSelYellow,         HICON,      0
  DefineVariable    hSelRed,            HICON,      0
  DefineVariable    hUnselected,        HICON,      0
  DefineVariable    hUnselGreen,        HICON,      0
  DefineVariable    hUnselYellow,       HICON,      0
  DefineVariable    hUnselRed,          HICON,      0

  ;The one set of real controls, placed over the selected line
  DefineVariable    hEdtFieldName,      HWND,       0
  DefineVariable    hCboFieldType,      HWND,       0
  DefineVariable    hEdtFieldLength,    HWND,       0
  DefineVariable    hUdcFieldLength,    HWND,       0
  DefineVariable    hEdtFieldParam,     HWND,       0
  DefineVariable    hUdcFieldParam,     HWND,       0
  DefineVariable    hEdtFieldIndex,     HWND,       0

  ;Painting
  DefineVariable    hThemeEdit,         HANDLE,     0
  DefineVariable    hThemeCombo,        HANDLE,     0
  DefineVariable    hThemeSpin,         HANDLE,     0
  DefineVariable    dEnabled,           DWORD,      TRUE
  DefineVariable    dEdtTextX,          DWORD,      0       ;Text offset inside a drawn EDIT
  DefineVariable    dEdtTextY,          DWORD,      0
  DefineVariable    dCboHeight,         DWORD,      0       ;Height of the closed ComboBox
  DefineVariable    dCboBtnWidth,       DWORD,      0       ;Width of the drop down button
  DefineVariable    dSpinWidth,         DWORD,      0       ;Width of an UpDown control
  DefineVariable    CboItemRect,        RECT,       {}      ;ComboBox text rect (COMBOBOXINFO)
  DefineVariable    CboBtnRect,         RECT,       {}      ;ComboBox button rect (COMBOBOXINFO)

  ;Metrics
  DefineVariable    DlgBaseUnit,        POINT,      {0,0}
  DefineVariable    ViewOrigin,         POINT,      {0,0}   ;Pixel offset from 0,0
  DefineVariable    ViewExtent,         POINT,      {0,0}   ;Size of content in pixel
  DefineVariable    ScrollPage,         POINT,      {0,0}   ;Chars and Lines to (page)scroll
  DefineVariable    CtlSize,            POINT,      {0,0}   ;This control size
  DefineVariable    InfoSize,           POINT,      {0, CTL_HEIGHT_EDIT}
  DefineVariable    EdtSize,            POINT,      {0, CTL_HEIGHT_EDIT}    ;Edit control size
  DefineVariable    Margin,             POINT,      {CTL_MARGIN_HORZ, CTL_MARGIN_VERT}
  DefineVariable    Separation,         POINT,      {CTL_SEPARATION_HORZ, CTL_SEPARATION_VERT}
  DefineVariable    dFldNameWidth,      DWORD,      95      ;They will be converted
  DefineVariable    dFldTypeWidth,      DWORD,      80      ;to pixel in CtlsInit
  DefineVariable    dFldLengthWidth,    DWORD,      35      ;
  DefineVariable    dFldParamWidth,     DWORD,      55
  DefineVariable    sdPosX1,            SDWORD,     0       ;Info icon
  DefineVariable    sdPosX2,            SDWORD,     0       ;Name
  DefineVariable    sdPosX3,            SDWORD,     0       ;Type
  DefineVariable    sdPosX4,            SDWORD,     0       ;Length
  DefineVariable    sdPosX5,            SDWORD,     0       ;Param
  DefineVariable    sdPosX6,            SDWORD,     0       ;Index
ObjectEnd


if IMPLEMENT

% include &ObjPath&DpiSupport.inc

; ==================================================================================================
; Helpers
; ==================================================================================================

SEL_CTRLS_PER_LINE  equ   6                             ;Don't include UpDown controls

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
CTLID_FieldName     equ   20010
CTLID_FieldType     equ   20011
CTLID_FieldLength   equ   20000                         ;UpDown
CTLID_FieldParam    equ   20001                         ;UpDown
CTLID_EdtLength     equ   20012
CTLID_EdtParam      equ   20013
CTLID_FieldIndex    equ   20014

; --------------------------------------------------------------------------------------------------
; Procedure:  SEL_FindStdFieldInfo
; Purpose:    Search a field type in StdFieldLookupTable.
; Arguments:  Arg1: Field type (FDT_xxx).
; Return:     xax -> STD_FIELD_INFO or NULL if the type is unknown.

SEL_FindStdFieldInfo proc bType:BYTE
  mov dl, bType
  mov xax, offset(StdFieldLookupTable)
  .while [xax].STD_FIELD_INFO.bType != 0
    .if [xax].STD_FIELD_INFO.bType == dl
      ret
    .endif
    add xax, sizeof(STD_FIELD_INFO)
  .endw
  xor eax, eax
  ret
SEL_FindStdFieldInfo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEL_DrawEdit
; Purpose:    Paint something that looks like an EDIT control with WS_EX_CLIENTEDGE.
; Arguments:  Arg1: -> DB_StructEditor.
;             Arg2: Device context.
;             Arg3: -> RECT.
;             Arg4: Enabled flag.
;             Arg5: -> Text (may be NULL).
;             Arg6: TRUE if the text is ANSI.
; Return:     Nothing.

SEL_DrawEdit proc uses xbx xsi pEditor:POINTER, hDC:HDC, pRect:ptr RECT, dEnabled:DWORD, \
                               pText:POINTER, dAnsi:DWORD
  local TRect:RECT, dState:DWORD

  mov xsi, pEditor
  assume xsi:$ObjPtr(DB_StructEditor)
  mov xbx, pRect

  ;Border first, then the background inside the 1 pixel border. A real EDIT uses COLOR_WINDOW,
  ;or the WM_CTLCOLORSTATIC brush of its parent (DefWindowProc => COLOR_BTNFACE) when disabled.
  .if [xsi].hThemeEdit != 0
    .if dEnabled != FALSE
      mov dState, EPSN_NORMAL
    .else
      mov dState, EPSN_DISABLED
    .endif
    invoke DrawThemeBackground, [xsi].hThemeEdit, hDC, EP_EDITBORDER_NOSCROLL, dState, xbx, NULL
    s2s TRect, RECT ptr [xbx], xax, xcx
    invoke InflateRect, addr TRect, -1, -1
  .else
    invoke DrawEdge, hDC, xbx, EDGE_SUNKEN, BF_RECT
    s2s TRect, RECT ptr [xbx], xax, xcx
    invoke InflateRect, addr TRect, -2, -2
  .endif
  .if dEnabled != FALSE
    invoke GetSysColorBrush, COLOR_WINDOW
  .else
    invoke GetSysColorBrush, COLOR_BTNFACE
  .endif
  invoke FillRect, hDC, addr TRect, xax

  mov xax, pText
  .if xax != NULL
    .if dEnabled != FALSE
      invoke GetSysColor, COLOR_WINDOWTEXT
    .else
      invoke GetSysColor, COLOR_GRAYTEXT
    .endif
    invoke SetTextColor, hDC, eax
    ;Same position as the formatting rectangle of the real EDIT control
    mov eax, [xbx].RECT.left
    add eax, [xsi].dEdtTextX
    mov TRect.left, eax
    mov eax, [xbx].RECT.top
    add eax, [xsi].dEdtTextY
    mov TRect.top, eax
    mov eax, [xbx].RECT.right
    sub eax, [xsi].dEdtTextX
    mov TRect.right, eax
    m2m TRect.bottom, [xbx].RECT.bottom, eax
    .if dAnsi != FALSE
      invoke DrawTextA, hDC, pText, -1, addr TRect, DT_SINGLELINE or DT_LEFT or DT_TOP or DT_NOPREFIX
    .else
      invoke DrawText, hDC, pText, -1, addr TRect, DT_SINGLELINE or DT_LEFT or DT_TOP or DT_NOPREFIX
    .endif
  .endif
  assume xsi:NOTHING
  ret
SEL_DrawEdit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEL_DrawSpin
; Purpose:    Paint an EDIT with an UpDown control attached on the right side.
; Arguments:  Arg1: -> DB_StructEditor.
;             Arg2: Device context.
;             Arg3: -> RECT of the cell (EDIT before the UpDown was attached).
;             Arg4: Enabled flag.
;             Arg5: -> Text (may be NULL).
; Return:     Nothing.

SEL_DrawSpin proc uses xbx xsi pEditor:POINTER, hDC:HDC, pRect:ptr RECT, dEnabled:DWORD, \
                               pText:POINTER
  local ERect:RECT, URect:RECT, DRect:RECT, dState:DWORD

  mov xsi, pEditor
  assume xsi:$ObjPtr(DB_StructEditor)
  mov xbx, pRect

  ;Buddy: the cell without the UpDown (same geometry as DB_StructEditor.PlaceControls)
  s2s ERect, RECT ptr [xbx], xax, xcx
  mov eax, [xsi].dSpinWidth
  sub ERect.right, eax
  invoke SEL_DrawEdit, xsi, hDC, addr ERect, dEnabled, pText, FALSE

  ;UpDown: right side of the cell
  s2s URect, RECT ptr [xbx], xax, xcx
  m2m URect.left, ERect.right, eax

  ;Upper and lower half
  s2s DRect, URect, xax, xcx
  mov eax, URect.bottom
  sub eax, URect.top
  shr eax, 1
  add eax, URect.top
  mov DRect.bottom, eax
  mov URect.top, eax

  .if [xsi].hThemeSpin != 0
    .if dEnabled != FALSE
      mov dState, UPS_NORMAL
    .else
      mov dState, UPS_DISABLED
    .endif
    invoke DrawThemeBackground, [xsi].hThemeSpin, hDC, SPNP_UP, dState, addr DRect, NULL
    .if dEnabled != FALSE
      mov dState, DNS_NORMAL
    .else
      mov dState, DNS_DISABLED
    .endif
    invoke DrawThemeBackground, [xsi].hThemeSpin, hDC, SPNP_DOWN, dState, addr URect, NULL
  .else
    .if dEnabled != FALSE
      mov dState, DFCS_SCROLLUP
    .else
      mov dState, DFCS_SCROLLUP or DFCS_INACTIVE
    .endif
    invoke DrawFrameControl, hDC, addr DRect, DFC_SCROLL, dState
    .if dEnabled != FALSE
      mov dState, DFCS_SCROLLDOWN
    .else
      mov dState, DFCS_SCROLLDOWN or DFCS_INACTIVE
    .endif
    invoke DrawFrameControl, hDC, addr URect, DFC_SCROLL, dState
  .endif
  assume xsi:NOTHING
  ret
SEL_DrawSpin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEL_DrawCombo
; Purpose:    Paint something that looks like a CBS_DROPDOWNLIST ComboBox.
; Arguments:  Arg1: -> DB_StructEditor.
;             Arg2: Device context.
;             Arg3: -> RECT.
;             Arg4: Enabled flag.
;             Arg5: Field type.
; Return:     Nothing.

SEL_DrawCombo proc uses xbx xsi pEditor:POINTER, hDC:HDC, pRect:ptr RECT, dEnabled:DWORD, \
                                bType:BYTE
  local BRect:RECT, TRect:RECT, dState:DWORD, bTypeStr[2]:CHR

  mov xsi, pEditor
  assume xsi:$ObjPtr(DB_StructEditor)
  mov xbx, pRect
  ;Button rect from COMBOBOXINFO of the real control (same width)
  mov eax, [xbx].RECT.left
  mov ecx, eax
  add eax, [xsi].CboBtnRect.left
  mov BRect.left, eax
  add ecx, [xsi].CboBtnRect.right
  mov BRect.right, ecx
  mov eax, [xbx].RECT.top
  mov ecx, eax
  add eax, [xsi].CboBtnRect.top
  mov BRect.top, eax
  add ecx, [xsi].CboBtnRect.bottom
  mov BRect.bottom, ecx

  .if [xsi].hThemeCombo != 0
    .if dEnabled != FALSE
      mov dState, CBRO_NORMAL
    .else
      mov dState, CBRO_DISABLED
    .endif
    invoke DrawThemeBackground, [xsi].hThemeCombo, hDC, CP_READONLY, dState, xbx, NULL
    .if dEnabled != FALSE
      mov dState, CBXSR_NORMAL
    .else
      mov dState, CBXSR_DISABLED
    .endif
    invoke DrawThemeBackground, [xsi].hThemeCombo, hDC, CP_DROPDOWNBUTTONRIGHT, dState, \
                                addr BRect, NULL
  .else
    .if dEnabled != FALSE
      invoke GetSysColorBrush, COLOR_WINDOW
    .else
      invoke GetSysColorBrush, COLOR_BTNFACE
    .endif
    invoke FillRect, hDC, xbx, xax
    invoke DrawEdge, hDC, xbx, EDGE_SUNKEN, BF_RECT
    .if dEnabled != FALSE
      mov dState, DFCS_SCROLLCOMBOBOX
    .else
      mov dState, DFCS_SCROLLCOMBOBOX or DFCS_INACTIVE
    .endif
    invoke DrawFrameControl, hDC, addr BRect, DFC_SCROLL, dState
  .endif

  ;Text
  .if dEnabled != FALSE
    invoke GetSysColor, COLOR_WINDOWTEXT
  .else
    invoke GetSysColor, COLOR_GRAYTEXT
  .endif
  invoke SetTextColor, hDC, eax
  ;The ComboBox draws the text at rcItem + 2 (rcItem deflated by 1, text at +1)
  mov eax, [xbx].RECT.left
  mov ecx, eax
  add eax, [xsi].CboItemRect.left
  add eax, 2
  mov TRect.left, eax
  add ecx, [xsi].CboItemRect.right
  dec ecx
  mov TRect.right, ecx
  mov eax, [xbx].RECT.top
  mov ecx, eax
  add eax, [xsi].CboItemRect.top
  add eax, 2
  mov TRect.top, eax
  mov ecx, [xbx].RECT.bottom                            ;Down to the frame: rcItem is too low for
  sub ecx, 2                                            ;  the descenders (g, p, q)
  mov TRect.bottom, ecx
  invoke SEL_FindStdFieldInfo, bType
  .if xax != NULL
    mov xdx, [xax].STD_FIELD_INFO.pDesc                 ;32 bit: addr TRect overwrites eax
    invoke DrawText, hDC, xdx, -1, addr TRect, \
                     DT_SINGLELINE or DT_LEFT or DT_TOP or DT_NOPREFIX
  .else
    movzx eax, bType
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov bTypeStr[0], ax
    else
      mov bTypeStr[0], al
    endif
    m2z bTypeStr[sizeof(CHR)]
    invoke DrawText, hDC, addr bTypeStr, -1, addr TRect, \
                     DT_SINGLELINE or DT_LEFT or DT_TOP or DT_NOPREFIX
  .endif
  assume xsi:NOTHING
  ret
SEL_DrawCombo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SEL_GetIconBox
; Purpose:    Return the bounding box of the visible pixels of an icon drawn at a given size.
;             The result is cached, since the information icons never change.
; Arguments:  Arg1: Icon handle.
;             Arg2: Drawing width.
;             Arg3: Drawing height.
; Return:     xax -> RECT (empty if the icon has no visible pixels) or NULL on failure.

SEL_ICON_BOX struct
  hIco      HICON     ?
  dWidth    DWORD     ?                                 ;Size the box was computed for
  dHeight   DWORD     ?
  Box       RECT      <>
SEL_ICON_BOX ends

SEL_ICON_CACHE_SIZE equ 16                              ;8 icons at 2 sizes (DPIs)

.data?
SEL_IconCache   SEL_ICON_BOX  SEL_ICON_CACHE_SIZE dup (<>)
.code

SEL_GetIconBox proc uses xbx xdi xsi hIcon:HICON, dWidth:DWORD, dHeight:DWORD
  local BMI:BITMAPINFO, pBitsB:POINTER, pBitsW:POINTER, hMemDC:HDC
  local hBmpB:HBITMAP, hBmpW:HBITMAP, hPrevBmp:HGDIOBJ, dCount:DWORD
  local dTmp:DWORD, dMin:DWORD, dMax:DWORD

  ;Cache lookup
  mov xdi, offset SEL_IconCache
  xor ebx, ebx
  .while ebx < SEL_ICON_CACHE_SIZE
    mov xax, hIcon
    .if [xdi].SEL_ICON_BOX.hIco == xax
      mov eax, dWidth
      .if [xdi].SEL_ICON_BOX.dWidth == eax
        mov eax, dHeight
        .if [xdi].SEL_ICON_BOX.dHeight == eax
          lea xax, [xdi].SEL_ICON_BOX.Box
          ret
        .endif
      .endif
    .endif
    .break .if [xdi].SEL_ICON_BOX.hIco == 0
    add xdi, sizeof(SEL_ICON_BOX)
    inc ebx
  .endw
  .if ebx == SEL_ICON_CACHE_SIZE
    xor eax, eax
    ret
  .endif

  ;New entry, empty box
  m2m [xdi].SEL_ICON_BOX.hIco, hIcon, xax
  m2m [xdi].SEL_ICON_BOX.dWidth, dWidth, eax
  m2m [xdi].SEL_ICON_BOX.dHeight, dHeight, eax
  m2m [xdi].SEL_ICON_BOX.Box.left, dWidth, eax
  m2m [xdi].SEL_ICON_BOX.Box.top, dHeight, eax
  mov [xdi].SEL_ICON_BOX.Box.right, 0
  mov [xdi].SEL_ICON_BOX.Box.bottom, 0

  ;Draw the icon on a black and on a white 32 bpp DIB. A pixel that looks the same on both is
  ;opaque. Only opaque, coloured (saturated) pixels belong to the indicator bar.
  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.bmiHeader.biWidth, dWidth, eax
  mov eax, dHeight
  neg eax                                               ;Top-down
  mov BMI.bmiHeader.biHeight, eax
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  mov BMI.bmiHeader.biSizeImage, 0
  mov BMI.bmiHeader.biXPelsPerMeter, 0
  mov BMI.bmiHeader.biYPelsPerMeter, 0
  mov BMI.bmiHeader.biClrUsed, 0
  mov BMI.bmiHeader.biClrImportant, 0
  mov eax, dWidth
  mul dHeight
  mov dCount, eax

  mov hMemDC, $invoke(CreateCompatibleDC, 0)
  .if xax == 0
    jmp @@Done
  .endif
  mov pBitsB, NULL
  mov pBitsW, NULL
  mov hBmpB, $invoke(CreateDIBSection, hMemDC, addr BMI, DIB_RGB_COLORS, addr pBitsB, 0, 0)
  mov hBmpW, $invoke(CreateDIBSection, hMemDC, addr BMI, DIB_RGB_COLORS, addr pBitsW, 0, 0)
  .if hBmpB != 0 && hBmpW != 0 && pBitsB != NULL && pBitsW != NULL
    ;Black background
    mov hPrevBmp, $invoke(SelectObject, hMemDC, hBmpB)
    mov ecx, dCount
    mov xsi, pBitsB
    .while ecx != 0
      mov DWORD ptr [xsi], 0
      add xsi, 4
      dec ecx
    .endw
    invoke DrawIconEx, hMemDC, 0, 0, hIcon, dWidth, dHeight, 0, NULL, DI_NORMAL
    ;White background
    invoke SelectObject, hMemDC, hBmpW
    mov ecx, dCount
    mov xsi, pBitsW
    .while ecx != 0
      mov DWORD ptr [xsi], 00FFFFFFh
      add xsi, 4
      dec ecx
    .endw
    invoke DrawIconEx, hMemDC, 0, 0, hIcon, dWidth, dHeight, 0, NULL, DI_NORMAL
    invoke GdiFlush
    invoke SelectObject, hMemDC, hPrevBmp

    mov xsi, pBitsB
    mov xdx, pBitsW
    xor ebx, ebx                                        ;ebx = y
    .while ebx < dHeight
      xor ecx, ecx                                      ;ecx = x
      .while ecx < dWidth
        ;Opaque? Each channel may differ at most 48 between both drawings
        movzx eax, BYTE ptr [xsi]
        mov dTmp, eax
        movzx eax, BYTE ptr [xdx]
        sub eax, dTmp
        cmp eax, 48
        ja @@Next
        movzx eax, BYTE ptr [xsi + 1]
        mov dTmp, eax
        movzx eax, BYTE ptr [xdx + 1]
        sub eax, dTmp
        cmp eax, 48
        ja @@Next
        movzx eax, BYTE ptr [xsi + 2]
        mov dTmp, eax
        movzx eax, BYTE ptr [xdx + 2]
        sub eax, dTmp
        cmp eax, 48
        ja @@Next
        ;Saturated? max - min >= 64 (grey and black pixels are not part of the bar)
        movzx eax, BYTE ptr [xsi]
        mov dMax, eax
        mov dMin, eax
        movzx eax, BYTE ptr [xsi + 1]
        mov dTmp, eax
        mov eax, dMax
        .if dTmp > eax
          m2m dMax, dTmp, eax
        .endif
        mov eax, dMin
        .if dTmp < eax
          m2m dMin, dTmp, eax
        .endif
        movzx eax, BYTE ptr [xsi + 2]
        mov dTmp, eax
        mov eax, dMax
        .if dTmp > eax
          m2m dMax, dTmp, eax
        .endif
        mov eax, dMin
        .if dTmp < eax
          m2m dMin, dTmp, eax
        .endif
        mov eax, dMax
        sub eax, dMin
        cmp eax, 64
        jb @@Next
        .if SDWORD ptr ecx < [xdi].SEL_ICON_BOX.Box.left
          mov [xdi].SEL_ICON_BOX.Box.left, ecx
        .endif
        .if SDWORD ptr ebx < [xdi].SEL_ICON_BOX.Box.top
          mov [xdi].SEL_ICON_BOX.Box.top, ebx
        .endif
        lea eax, [ecx + 1]
        .if SDWORD ptr eax > [xdi].SEL_ICON_BOX.Box.right
          mov [xdi].SEL_ICON_BOX.Box.right, eax
        .endif
        lea eax, [ebx + 1]
        .if SDWORD ptr eax > [xdi].SEL_ICON_BOX.Box.bottom
          mov [xdi].SEL_ICON_BOX.Box.bottom, eax
        .endif
@@Next:
        add xsi, 4
        add xdx, 4
        inc ecx
      .endw
      inc ebx
    .endw
  .endif
  .if hBmpB != 0
    invoke DeleteObject, hBmpB
  .endif
  .if hBmpW != 0
    invoke DeleteObject, hBmpW
  .endif
  invoke DeleteDC, hMemDC

@@Done:
  lea xax, [xdi].SEL_ICON_BOX.Box
  ret
SEL_GetIconBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SelEdtSubclassProc
; Purpose:    Keyboard navigation between lines from the name and index EDIT controls.
; Arguments:  Standard SUBCLASSPROC arguments. dwRefData -> DB_StructEditor.
; Return:     Message result.

SelEdtSubclassProc proc hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, \
                        uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset SelEdtSubclassProc, uIdSubclass
  .elseif uMsg == WM_KEYDOWN
    invoke GetKeyState, VK_CONTROL
    .if !(ax & 8000h)
      invoke GetKeyState, VK_MENU
      .if !(ax & 8000h)
        mov xax, wParam
        .if eax == VK_UP
          OCall dwRefData::DB_StructEditor.MoveSelection, -1
          invoke SendMessage, hWnd, EM_SETSEL, 0, -1
          xor eax, eax
          ret
        .elseif eax == VK_DOWN
          OCall dwRefData::DB_StructEditor.MoveSelection, 1
          invoke SendMessage, hWnd, EM_SETSEL, 0, -1
          xor eax, eax
          ret
        .endif
      .endif
    .endif
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
SelEdtSubclassProc endp


; ==================================================================================================
; DB_StructEditorLine
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsEnable
; Purpose:    Set the enable state of the line items.
; Arguments:  Arg1: TRUE or FALSE
; Return:     Nothing.

Method DB_StructEditorLine.CtlsEnable, uses xdi xsi, dState:DWORD
;  DbgText "DB_StructEditorLine.CtlsEnable"
  SetObject xsi
  xor edi, edi                                          ;edi = enable mask
  .if dState != FALSE
    or edi, SEL_ENA_NAME or SEL_ENA_TYPE
    invoke SEL_FindStdFieldInfo, [xsi].Model.bType
    .if xax == NULL
      or edi, SEL_ENA_LENGTH or SEL_ENA_INDEX
    .else
      .if [xax].STD_FIELD_INFO.bLength == 0
        or edi, SEL_ENA_LENGTH
      .endif
      .ifBitSet [xax].STD_FIELD_INFO.bFlags, SFF_HAS_PARAM
        .ifBitSet [xax].STD_FIELD_INFO.bFlags, SFF_READ_ONLY
          .ifBitSet [xax].STD_FIELD_INFO.bFlags, SFF_WRITE_SETUP
            .if [xsi].dPrvFieldPos == -1                ;Check if the Field was appended
              or edi, SEL_ENA_PARAM
            .endif
          .endif
        .else
          or edi, SEL_ENA_PARAM
        .endif
      .endif
      .ifBitClr [xax].STD_FIELD_INFO.bFlags, SSF_NO_INDEX
        or edi, SEL_ENA_INDEX
      .endif
    .endif
  .endif
  mov [xsi].Model.dEnaMask, edi
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsGet
; Purpose:    Get xActxxx values and put them in the xPrvxxx object members and in the DB_Field.
; Arguments:  Arg1: -> DB_Field.
; Return:     Nothing.

Method DB_StructEditorLine.CtlsGet, uses xbx xsi, pField:$ObjPtr(DB_Field)
;  DbgText "DB_StructEditorLine.CtlsGet"
  SetObject xsi
  mov xbx, pField

  ;Get the field position
  mov [xsi].dPrvFieldPos, $32($OCall([xsi].pOwner::Collection.IndexOf, xsi))

  ;Get the field name (11 bytes, filled with zeros)
  s2s [xsi].MutationInfo.bPrvName, [xsi].MutationInfo.bActName, xax, xcx
  s2s [xbx].$Obj(DB_Field).Descriptor.bName, [xsi].MutationInfo.bActName, xax, xcx

  ;Get the field type
  mov al, [xsi].MutationInfo.bActType
  mov [xsi].MutationInfo.bPrvType, al
  mov [xbx].$Obj(DB_Field).Descriptor.bType, al

  ;Get the field length
  mov al, [xsi].MutationInfo.bActLength
  mov [xsi].MutationInfo.bPrvLength, al
  mov [xbx].$Obj(DB_Field).Descriptor.bLength, al

  ;Get the field parameter, e.g. Decimals or AutoIncrement
  mov eax, [xsi].MutationInfo.dActParam
  .if [xsi].MutationInfo.bActType == FDT_NUMERIC
    mov [xbx].$Obj(DB_Field).Descriptor.bDecimals, al
    m2z [xbx].$Obj(DB_Field).Descriptor.dAutoIncrement
  .elseif [xbx].$Obj(DB_Field).Descriptor.bType == FDT_AUTOINC
    m2z [xbx].$Obj(DB_Field).Descriptor.bDecimals
    mov [xbx].$Obj(DB_Field).Descriptor.dAutoIncrement, eax
  .else
    m2z [xbx].$Obj(DB_Field).Descriptor.bDecimals
    m2z [xbx].$Obj(DB_Field).Descriptor.dAutoIncrement
  .endif
  mov [xsi].MutationInfo.dPrvParam, eax

  .ifBitSet [xsi].dFlags, SEL_FLAG_CHANGE_ANY
    BitClr [xsi].dFlags, SEL_FLAG_CHANGE_DATA or SEL_FLAG_CHANGE_POS or SEL_FLAG_DATA_LOSS
    .ifBitClr [xsi].dFlags, SEL_FLAG_CHANGE_INDEX
      BitSet [xsi].dFlags, SEL_FLAG_CHANGES_SAVED
    .endif
    OCall xsi.DisplayInfo                               ;Update the info box
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsRead
; Purpose:    Validate the line content and put the values in the xActxxx object members.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.CtlsRead, uses xbx xdi xsi
  local cBuffer[LOCAL_BUFFER_SIZE]:CHR, bDwordBuffer[11]:CHRA, hEditor:HWND, dChanged:DWORD

;  DbgText "DB_StructEditorLine.CtlsRead"
  SetObject xsi
  lea xdi, cBuffer
  mov dChanged, FALSE
  OCall xsi.GetEditor
  mov xax, [xax].$Obj(DB_StructEditor).hWnd
  mov hEditor, xax

  ;Get the field type
  m2m [xsi].MutationInfo.bActType, [xsi].Model.bType, al

  ;Get the field length
  invoke dec2dword, addr [xsi].Model.cLength
  mov ebx, eax
  and ebx, 0FFh
  .if [xsi].MutationInfo.bActType == FDT_CHAR_WIDE
    .ifBitSet bl, BIT00
      MessageText textequ <Invalid length in WIDE Char field >
      FillTextA cBuffer, <%MessageText>
      invoke StrCCopyA, addr [xdi + @SizeStr(%MessageText)], addr [xsi].Model.bName, \
                        DB_FIELD_NAME_LENGTH
      invoke StrCatA, xdi, $OfsCStrA(".", 10, 13, "Increasing length by 1.")
      invoke MessageBoxA, hEditor, xdi, $OfsCStrA("Error"), MB_ICONWARNING or MB_OK
      inc ebx
      invoke dword2dec, addr [xsi].Model.cLength, ebx
      mov dChanged, TRUE
    .endif
  .else
    .if bl == 0
      MessageText textequ <Invalid length in field >
      FillTextA cBuffer, <%MessageText>
      invoke StrCCopyA, addr [xdi + @SizeStr(%MessageText)], addr [xsi].Model.bName, \
                        DB_FIELD_NAME_LENGTH
      invoke StrCatA, xdi, $OfsCStrA(".", 10, 13, "Correcting to length 1.")
      invoke MessageBoxA, hEditor, xdi, $OfsCStrA("Error"), MB_ICONWARNING or MB_OK
      invoke dword2dec, addr [xsi].Model.cLength, 1
      mov bl, 1
      mov dChanged, TRUE
    .endif
  .endif
  mov [xsi].MutationInfo.bActLength, bl

  ;Get the field parameter, e.g. Decimals or AutoIncrement
  invoke dec2dword, addr [xsi].Model.cParam
  mov [xsi].MutationInfo.dActParam, eax
  .if [xsi].MutationInfo.bActType == FDT_NUMERIC
    ;Check that Decimals is not larger than the field length - 2
    mov cl, [xsi].MutationInfo.bActLength
    dec cl
    .if al != 0 && cl <= al
      movzx eax, [xsi].MutationInfo.bActLength
      .if eax <= 2
        xor eax, eax
      .else
        sub eax, 2
      .endif
      mov [xsi].MutationInfo.dActParam, eax
      mov ebx, eax
      invoke dword2dec, addr [xsi].Model.cParam, ebx
      invoke dword2decA, addr bDwordBuffer, ebx
      mov dChanged, TRUE

      MessageText textequ <Invalid decimals in NUMERIC field >
      FillTextA cBuffer, <%MessageText>
      invoke StrCCopyA, addr [xdi + @SizeStr(%MessageText)], addr [xsi].Model.bName, \
                        DB_FIELD_NAME_LENGTH
      invoke StrECatA, xdi, $OfsCStrA(".", 10, 13, "Correcting to ")
      mov xcx, xax
      invoke StrECopyA, xcx, addr bDwordBuffer
      FillStringA [xax], < decimal place(s).>
      invoke MessageBoxA, hEditor, xdi, $OfsCStrA("Error"), MB_ICONWARNING or MB_OK
    .endif
  .endif

  ;Get the field name (11 bytes, filled with zeros)
  lea xdi, [xsi].MutationInfo.bActName
  invoke StrCCopyA, xdi, addr [xsi].Model.bName, DB_FIELD_NAME_LENGTH
  invoke StrLRTrimA, xdi, xdi
  ;Fill the rest of the field with zeros.
  invoke StrLengthA, xdi
  .if eax < DB_FIELD_NAME_LENGTH
    mov ecx, DB_FIELD_NAME_SIZE
    sub ecx, eax
    add xdi, xax
    xor eax, eax
    rep stosb
  .endif

  .if dChanged != FALSE
    OCall xsi.Refresh
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsSet
; Purpose:    Set the line content and fill the "prv" members.
; Arguments:  Arg1: -> DB_Field.
;             Arg2: Field index.
; Return:     Nothing.

Method DB_StructEditorLine.CtlsSet, uses xbx xsi, pField:$ObjPtr(DB_Field), dFieldIndex:DWORD
;  DbgText "DB_StructEditorLine.CtlsSet"
  SetObject xsi
  mov xbx, pField

  m2m [xsi].dPrvFieldPos, dFieldIndex, eax

  ;Set the field name (11 bytes, filled with zeros)
  invoke MemClone, addr [xsi].Model.bName, addr [xbx].$Obj(DB_Field).Descriptor.bName, \
                   DB_FIELD_NAME_SIZE
  m2z [xsi].Model.bName[DB_FIELD_NAME_LENGTH]
  s2s [xsi].MutationInfo.bPrvName, [xbx].$Obj(DB_Field).Descriptor.bName, xax, xcx

  ;Set the field type
  m2m [xsi].Model.bType, [xbx].$Obj(DB_Field).Descriptor.bType, al
  m2m [xsi].MutationInfo.bPrvType, [xbx].$Obj(DB_Field).Descriptor.bType, al

  ;Set the field length
  movzx eax, [xbx].$Obj(DB_Field).Descriptor.bLength
  invoke dword2dec, addr [xsi].Model.cLength, eax
  m2m [xsi].MutationInfo.bPrvLength, [xbx].$Obj(DB_Field).Descriptor.bLength, al

  ;Set the field parameter, like Decimals or AutoIncrement
  .if [xbx].$Obj(DB_Field).Descriptor.bType == FDT_NUMERIC
    movzx eax, [xbx].$Obj(DB_Field).Descriptor.bDecimals
    mov [xsi].MutationInfo.dPrvParam, eax
    invoke dword2dec, addr [xsi].Model.cParam, eax
  .elseif [xbx].$Obj(DB_Field).Descriptor.bType == FDT_AUTOINC
    mov eax, [xbx].$Obj(DB_Field).Descriptor.dAutoIncrement
    mov [xsi].MutationInfo.dPrvParam, eax
    invoke dword2dec, addr [xsi].Model.cParam, eax
  .else
    m2z [xsi].Model.cParam[0]
    m2z [xsi].MutationInfo.dPrvParam
  .endif

  ;Set the field Index
  mov xcx, [xbx].$Obj(DB_Field).pIndex
  mov [xsi].pPrvFieldIndex, xcx
  .if xcx != NULL
    OCall xsi.SetIndexText, [xcx].$Obj(DB_Index).pFileName
  .else
    OCall xsi.SetIndexText, NULL
  .endif

  ;Set formating information
  mov xcx, [xbx].$Obj(DB_Field).pOwner                  ;xcx -> Fields collection
  mov xdx, [xcx].$Obj(Collection).pOwner                ;xdx -> DB_Table
  m2m [xsi].MutationInfo.pAppSetup, [xdx].$Obj(DB_Table).pAppSetup, xax

  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsSetDefaults
; Purpose:    Set the line content and xPrvxxx members with default values.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.CtlsSetDefaults, uses xsi
;  DbgText "DB_StructEditorLine.CtlsSetDefaults"
  SetObject xsi
  mov [xsi].dPrvFieldPos, -1                            ;New Field marker

  OCall [xsi].pOwner::Collection.IndexOf, xsi
  inc eax
  invoke wsprintfA, addr [xsi].Model.bName, $OfsCStrA("Field_%03u"), eax

  ;Set the field type
  mov [xsi].Model.bType, FDT_CHAR_ANSI

  ;Set the field length
  mov [xsi].MutationInfo.bPrvLength, 1
  invoke dword2dec, addr [xsi].Model.cLength, 1

  ;Set the field parameter, like Decimals or AutoIncrement
  mov [xsi].MutationInfo.dPrvParam, 0

  ;Set the field Index
  mov [xsi].pPrvFieldIndex, NULL

  OCall xsi.CtlsEnable, TRUE                            ;Refreshes the line
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CtlsSetStandards
; Purpose:    Set the line with standard field values for the current field type.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.CtlsSetStandards, uses xdi xsi
;  DbgText "DB_StructEditorLine.CtlsSetStandards"
  SetObject xsi

  mov xdi, $invoke(SEL_FindStdFieldInfo, [xsi].Model.bType)
  .if xdi != NULL
    .if [xdi].STD_FIELD_INFO.bLength == 0
      movzx edx, [xsi].MutationInfo.bPrvLength
    .else
      movzx edx, [xdi].STD_FIELD_INFO.bLength
    .endif
    invoke dword2dec, addr [xsi].Model.cLength, edx

    .ifBitSet [xdi].STD_FIELD_INFO.bFlags, SFF_HAS_PARAM
      invoke dword2dec, addr [xsi].Model.cParam, [xsi].MutationInfo.dPrvParam
    .else
      m2z [xsi].Model.cParam[0]
    .endif

    .ifBitSet [xdi].STD_FIELD_INFO.bFlags, SSF_NO_INDEX
      OCall xsi.SetIndexText, NULL
    .else
      mov xcx, [xsi].pPrvFieldIndex
      .if xcx == NULL
        OCall xsi.SetIndexText, NULL
      .else
        OCall xsi.SetIndexText, [xcx].$Obj(DB_Index).pFileName
      .endif
    .endif
  .endif
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.CheckChanges
; Purpose:    Verify if there are changes in the line and set the flags accordingly.
; Arguments:  None.
; Return:     eax = TRUE if there are changes, otherwise FALSE.

Method DB_StructEditorLine.CheckChanges, uses xbx xsi
  local cBuffer[LOCAL_BUFFER_SIZE]:CHR

;  DbgText "DB_StructEditorLine.CheckChanges"
  SetObject xsi
  lea xbx, cBuffer
  OCall [xsi].pOwner::Collection.IndexOf, xsi
  .if eax == [xsi].dPrvFieldPos
    BitClr [xsi].dFlags, SEL_FLAG_CHANGE_POS
  .else
    BitSet [xsi].dFlags, SEL_FLAG_CHANGE_POS
  .endif

  invoke StrCCopyA, xbx, addr [xsi].Model.bName, DB_FIELD_NAME_LENGTH
  invoke StrLRTrimA, xbx, xbx
  invoke StrCompA, xbx, addr [xsi].MutationInfo.bPrvName
  .if eax == 0
    BitClr [xsi].dFlags, SEL_FLAG_CHANGE_NAME
  .else
    BitSet [xsi].dFlags, SEL_FLAG_CHANGE_NAME
  .endif

  mov al, [xsi].Model.bType
  .if al == [xsi].MutationInfo.bPrvType
    BitClr [xsi].dFlags, SEL_FLAG_CHANGE_TYPE
  .else
    BitSet [xsi].dFlags, SEL_FLAG_CHANGE_TYPE
  .endif

  .ifBitSet [xsi].Model.dEnaMask, SEL_ENA_LENGTH
    invoke dec2dword, addr [xsi].Model.cLength
    .if al == [xsi].MutationInfo.bPrvLength
      BitClr [xsi].dFlags, SEL_FLAG_CHANGE_LENGTH
    .else
      BitSet [xsi].dFlags, SEL_FLAG_CHANGE_LENGTH
    .endif
  .endif

  .ifBitSet [xsi].Model.dEnaMask, SEL_ENA_PARAM
    invoke dec2dword, addr [xsi].Model.cParam
    .if eax == [xsi].MutationInfo.dPrvParam
      BitClr [xsi].dFlags, SEL_FLAG_CHANGE_PARAM
    .else
      BitSet [xsi].dFlags, SEL_FLAG_CHANGE_PARAM
    .endif
  .endif

  OCall xsi.GetIndexText, xbx, lengthof(cBuffer)
  invoke StrLRTrim, xbx, xbx
  mov xcx, [xsi].pPrvFieldIndex
  .if xcx == NULL
    .if CHR ptr [xbx] == 0
      BitClr [xsi].dFlags, SEL_FLAG_CHANGE_INDEX
    .else
      BitSet [xsi].dFlags, SEL_FLAG_CHANGE_INDEX
    .endif
  .else
    invoke StrComp, [xcx].$Obj(DB_Index).pFileName, xbx
    .if eax == 0
      BitClr [xsi].dFlags, SEL_FLAG_CHANGE_INDEX
    .else
      BitSet [xsi].dFlags, SEL_FLAG_CHANGE_INDEX
    .endif
  .endif

  mov ecx, [xsi].dFlags
  xor eax, eax
  test ecx, SEL_FLAG_CHANGE_ANY
  setnz al
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.DisableParam
; Purpose:    Disable the parameter item.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.DisableParam, uses xsi
  SetObject xsi
  BitClr [xsi].Model.dEnaMask, SEL_ENA_PARAM
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.DisplayInfo
; Purpose:    Repaint the information icon on the left side of the editor line.
;             The icon is chosen in DB_StructEditor.OnPaint from dFlags.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.DisplayInfo
  SetObject xcx
  OCall xcx.GetEditor
  invoke InvalidateRect, [xax].$Obj(DB_StructEditor).hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.Done
; Purpose:    Finalize the DB_StructEditorLine object.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].Model.pIndex
  m2z [xsi].Model.pIndex
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.GetEditor
; Purpose:    Return the owning DB_StructEditor.
; Arguments:  None.
; Return:     xax -> DB_StructEditor.

Method DB_StructEditorLine.GetEditor
  SetObject xcx
  mov xdx, [xcx].pOwner                                 ;xdx -> EditorLines
  mov xax, [xdx].$Obj(Collection).pOwner                ;xax -> DB_StructEditor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.GetIndexText
; Purpose:    Copy the index file name of the line.
; Arguments:  Arg1: -> Destination buffer or NULL.
;             Arg2: Buffer size in characters.
; Return:     eax = Length of the index file name in characters.

Method DB_StructEditorLine.GetIndexText, uses xbx xsi, pBuffer:PSTRING, dChars:DWORD
  SetObject xsi
  mov xax, pBuffer
  .if xax != NULL && dChars != 0
    m2z CHR ptr [xax]
  .endif
  xor ebx, ebx
  mov xax, [xsi].Model.pIndex
  .if xax != NULL
    mov ebx, $32($invoke(StrLength, [xsi].Model.pIndex))
    .if pBuffer != NULL && dChars > 1
      mov eax, dChars
      dec eax
      invoke StrCCopy, pBuffer, [xsi].Model.pIndex, eax
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.GetIndexTextA
; Purpose:    Copy the index file name of the line as ANSI string.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Buffer size in bytes.
; Return:     eax = Length of the index file name.

Method DB_StructEditorLine.GetIndexTextA, uses xbx xsi, pBuffer:PSTRINGA, dSize:DWORD
  SetObject xsi
  mov xax, pBuffer
  m2z CHRA ptr [xax]
  xor ebx, ebx
  .if [xsi].Model.pIndex != NULL
    if TARGET_STR_TYPE eq STR_TYPE_ANSI
      mov eax, dSize
      dec eax
      invoke StrCCopyA, pBuffer, [xsi].Model.pIndex, eax
    else
      invoke WideCharToMultiByte, CP_ACP, 0, [xsi].Model.pIndex, -1, pBuffer, dSize, NULL, NULL
      mov xax, pBuffer
      mov ecx, dSize
      m2z CHRA ptr [xax + xcx - 1]
    endif
    mov ebx, $32($invoke(StrLengthA, pBuffer))
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.GetNameA
; Purpose:    Copy the field name of the line (ANSI).
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: Buffer size in bytes.
; Return:     Nothing.

Method DB_StructEditorLine.GetNameA, uses xsi, pBuffer:PSTRINGA, dSize:DWORD
  SetObject xsi
  mov eax, dSize
  .if eax != 0
    dec eax
    .if eax > DB_FIELD_NAME_LENGTH
      mov eax, DB_FIELD_NAME_LENGTH
    .endif
    invoke StrCCopyA, pBuffer, addr [xsi].Model.bName, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.Init
; Purpose:    Initialize the DB_StructEditorLine object.
; Arguments:  Arg1: -> Collection of the DB_StructEditor
; Return:     Nothing.

Method DB_StructEditorLine.Init, uses xsi, pOwner:$ObjPtr(Collection)
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke MemZero, addr [xsi].Model, sizeof(SEL_MODEL)
  mov [xsi].Model.bType, FDT_CHAR_ANSI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.Refresh
; Purpose:    Show the line content. If the line carries the real controls, they are reloaded.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditorLine.Refresh, uses xsi
  SetObject xsi
  OCall xsi.GetEditor
  .if xax != NULL
    .if [xax].$Obj(DB_StructEditor).pSelEditorLine == xsi
      OCall xax::DB_StructEditor.LoadControls
      OCall xsi.GetEditor
    .endif
    invoke InvalidateRect, [xax].$Obj(DB_StructEditor).hWnd, NULL, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.SetIndexText
; Purpose:    Replace the index file name of the line.
; Arguments:  Arg1: -> String or NULL.
; Return:     Nothing.

Method DB_StructEditorLine.SetIndexText, uses xsi, pText:PSTRING
  SetObject xsi
  invoke StrDispose, [xsi].Model.pIndex
  m2z [xsi].Model.pIndex
  mov xax, pText
  .if xax != NULL
    .if CHR ptr [xax] != 0
      mov [xsi].Model.pIndex, $invoke(StrNew, pText)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.SetParam
; Purpose:    Set the parameter text.
; Arguments:  Arg1: -> String.
; Return:     Nothing.

Method DB_StructEditorLine.SetParam, uses xsi, pText:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].Model.cParam, pText, SEL_PARAM_CHARS - 1
  OCall xsi.Refresh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditorLine.ShowBalloon
; Purpose:    Show a balloon tip on the field name. Only possible on the selected line.
; Arguments:  Arg1: -> EDITBALLOONTIP.
; Return:     Nothing.

Method DB_StructEditorLine.ShowBalloon, uses xsi, pEBT:POINTER
  SetObject xsi
  OCall xsi.GetEditor
  .if [xax].$Obj(DB_StructEditor).pSelEditorLine == xsi
    invoke SendMessage, [xax].$Obj(DB_StructEditor).hEdtFieldName, EM_SHOWBALLOONTIP, 0, pEBT
  .endif
MethodEnd



; ==================================================================================================
; DB_StructEditor
; ==================================================================================================

CStr szDB_StructEditorClass, "DB_StructEditor"

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsEnable
; Purpose:    Set the enable state of the lines.
; Arguments:  Arg1: TRUE or FALSE
; Return:     Nothing.

Method DB_StructEditor.CtlsEnable, uses xbx xsi, dState:DWORD
  SetObject xsi
  m2m [xsi].dEnabled, dState, eax
  xor ebx, ebx
  .while ebx < [xsi].EditorLines.dCount
    OCall [xsi].EditorLines::Collection.ItemAt, ebx
    OCall xax::DB_StructEditorLine.CtlsEnable, dState
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsGet
; Purpose:    Get the content of the editor lines and put it into the table fields.
; Arguments:  Arg1: -> DB_Table.
; Return:     eax = Error code.

Method DB_StructEditor.CtlsGet, uses xbx xdi xsi, pTable:$ObjPtr(DB_Table)
  local pEditorLine:$ObjPtr(DB_StructEditorLine), pField:$ObjPtr(DB_Field)
  local dOffset:DWORD, dHeaderLen:DWORD

;  DbgText "DB_StructEditor.CtlsGet"
  SetObject xsi
  OCall xsi.StoreControls
  mov xdi, pTable
  OCall [xdi].$Obj(DB_Table).Fields::Collection.DisposeAll

  xor ebx, ebx
  mov dOffset, 1                                        ;Deletion mark
  mov dHeaderLen, sizeof(DB_DATAFILE_DESCRIPTOR) + 1    ;+ Termination mark
  .while ebx < [xsi].EditorLines.dCount
    mov pEditorLine, $OCall([xsi].EditorLines::Collection.ItemAt, ebx)
    New DB_Field
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, DB_OUT_OF_MEMORY
      DbgWarning "DB_StructEditor.CtlsGet: out of memory creating a DB_Field", offset(szDbgObjErr)
      ExitMethod
    .else
      mov pField, xax
      OCall pField::DB_Field.Init, addr [xdi].$Obj(DB_Table).Fields, dOffset
      OCall pEditorLine::DB_StructEditorLine.CtlsRead
      OCall pEditorLine::DB_StructEditorLine.CtlsGet, pField
      OCall [xdi].$Obj(DB_Table).Fields::Collection.Insert, pField    ;xax = pField
      movzx ecx, [xax].$Obj(DB_Field).Descriptor.bLength
      add dOffset, ecx
      add dHeaderLen, sizeof(DB_FIELD_DESCRIPTOR)
      inc ebx
    .endif
  .endw

  BitSet [xdi].$Obj(DB_Table).dFlags, DBT_HEADER_CHANGED
  mov eax, dOffset
  mov [xdi].$Obj(DB_Table).Descriptor.wRecordLen, ax
  mov ecx, dHeaderLen
  mov [xdi].$Obj(DB_Table).Descriptor.wHeaderLen, cx

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsInit
; Purpose:    Initialize the metrics and the real controls.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.CtlsInit, uses xbx xsi
  local hParent:HWND, hDC:HDC, hPrevFont:HFONT, WRect:RECT, URect:RECT, Pnt:POINT
  local CBI:COMBOBOXINFO

  SetObject xsi
  mov hParent, $invoke(GetParent, [xsi].hWnd)
  mov [xsi].hFont, $invoke(SendMessage, hParent, WM_GETFONT, 0, 0)
  mov hDC, $invoke(GetDC, hParent)
  mov hPrevFont, $invoke(SelectObject, hDC, [xsi].hFont)

  ;Translate the control metrics from DLU to pixel.
  invoke GetDlgBaseUnits, hDC                           ;eax = DBUX, ecx = DBUY
  mov ebx, eax

  mov [xsi].Margin.x,        $Dlu2PixX([xsi].Margin.x,     ebx)
  mov [xsi].Margin.y,        $Dlu2PixY([xsi].Margin.y,     ecx)
  mov [xsi].Separation.x,    $Dlu2PixX([xsi].Separation.x, ebx)
  mov [xsi].Separation.y,    $Dlu2PixY([xsi].Separation.y, ecx)
  mov [xsi].EdtSize.y,       $Dlu2PixY([xsi].EdtSize.y,    ecx)

  mov [xsi].InfoSize.y,      $Dlu2PixY([xsi].InfoSize.y,   ecx)
  mov [xsi].InfoSize.x,      eax                        ;Same as height

  mov [xsi].dFldNameWidth,   $Dlu2PixX([xsi].dFldNameWidth,   ebx)
  mov [xsi].dFldTypeWidth,   $Dlu2PixX([xsi].dFldTypeWidth,   ebx)
  mov [xsi].dFldLengthWidth, $Dlu2PixX([xsi].dFldLengthWidth, ebx)
  mov [xsi].dFldParamWidth,  $Dlu2PixX([xsi].dFldParamWidth,  ebx)

  ;Load some resources
  mov [xsi].hSelected,    $invoke(LoadImage, hInstance, $OfsCStr("ICON_SEL"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hSelGreen,    $invoke(LoadImage, hInstance, $OfsCStr("ICON_SEL_GREEN"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hSelYellow,   $invoke(LoadImage, hInstance, $OfsCStr("ICON_SEL_YELLOW"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hSelRed,      $invoke(LoadImage, hInstance, $OfsCStr("ICON_SEL_RED"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hUnselected,  $invoke(LoadImage, hInstance, $OfsCStr("ICON_USEL"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hUnselGreen,  $invoke(LoadImage, hInstance, $OfsCStr("ICON_USEL_GREEN"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hUnselYellow, $invoke(LoadImage, hInstance, $OfsCStr("ICON_USEL_YELLOW"), \
                                             IMAGE_ICON, 0, 0, 0)
  mov [xsi].hUnselRed,    $invoke(LoadImage, hInstance, $OfsCStr("ICON_USEL_RED"), \
                                             IMAGE_ICON, 0, 0, 0)

  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, hParent, hDC

  ;Set the font of the real controls
  invoke SendMessage, [xsi].hEdtFieldName,   WM_SETFONT, [xsi].hFont, FALSE
  invoke SendMessage, [xsi].hCboFieldType,   WM_SETFONT, [xsi].hFont, FALSE
  invoke SendMessage, [xsi].hEdtFieldLength, WM_SETFONT, [xsi].hFont, FALSE
  invoke SendMessage, [xsi].hEdtFieldParam,  WM_SETFONT, [xsi].hFont, FALSE
  invoke SendMessage, [xsi].hEdtFieldIndex,  WM_SETFONT, [xsi].hFont, FALSE

  ;Measure where the real EDIT draws its text: client origin + formatting rectangle
  invoke SetWindowPos, [xsi].hEdtFieldIndex, NULL, 0, 0, 100, [xsi].EdtSize.y, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOMOVE
  invoke GetWindowRect, [xsi].hEdtFieldIndex, addr WRect
  mov Pnt.x, 0
  mov Pnt.y, 0
  invoke ClientToScreen, [xsi].hEdtFieldIndex, addr Pnt
  invoke SendMessage, [xsi].hEdtFieldIndex, EM_GETRECT, 0, addr URect
  mov eax, Pnt.x
  sub eax, WRect.left
  add eax, URect.left
  mov [xsi].dEdtTextX, eax
  mov eax, Pnt.y
  sub eax, WRect.top
  add eax, URect.top
  mov [xsi].dEdtTextY, eax
  mov [xsi].dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov [xsi].dCboBtnWidth, $32($invoke(DpiGetSystemMetric, SM_CXVSCROLL, [xsi].dDpi))

  ;Measure the closed ComboBox with the width it gets in each line
  invoke SetWindowPos, [xsi].hCboFieldType, NULL, 0, 0, [xsi].dFldTypeWidth, 200, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOMOVE
  invoke GetWindowRect, [xsi].hCboFieldType, addr WRect
  mov eax, WRect.bottom
  sub eax, WRect.top
  .if eax == 0 || eax > 100
    mov eax, [xsi].EdtSize.y
  .endif
  mov [xsi].dCboHeight, eax
  mov CBI.cbSize, sizeof(COMBOBOXINFO)
  invoke GetComboBoxInfo, [xsi].hCboFieldType, addr CBI
  .if eax != FALSE
    s2s [xsi].CboItemRect, CBI.rcItem, xax, xcx
    s2s [xsi].CboBtnRect, CBI.rcButton, xax, xcx
  .else
    ;Best guess
    mov ecx, [xsi].dFldTypeWidth
    mov edx, [xsi].dCboHeight
    mov [xsi].CboBtnRect.right, ecx
    sub ecx, [xsi].dCboBtnWidth
    mov [xsi].CboBtnRect.left, ecx
    mov [xsi].CboBtnRect.top, 0
    mov [xsi].CboBtnRect.bottom, edx
    mov [xsi].CboItemRect.left, 3
    mov [xsi].CboItemRect.top, 3
    dec ecx
    mov [xsi].CboItemRect.right, ecx
    sub edx, 3
    mov [xsi].CboItemRect.bottom, edx
  .endif

  ;UpDown width (16 px at 96 DPI, like the default of msctls_updown32)
  mov [xsi].dSpinWidth, $32($invoke(DpiScale, 16, [xsi].dDpi))

  OCall xsi.ThemesOpen
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsMove
; Purpose:    Recalculate the layout, update the scrollbar, place the real controls and repaint.
;             The cost does not depend on the number of fields.
; Arguments:  None
; Return:     Nothing.

Method DB_StructEditor.CtlsMove, uses xsi
  local ScrollInfo:SCROLLINFO

;  DbgText "DB_StructEditor.CtlsMove"
  SetObject xsi

  ;Calulate the horizontal positions
  xor eax, eax
  mov [xsi].sdPosX1, eax
  add eax, [xsi].InfoSize.x
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX2, eax
  add eax, [xsi].dFldNameWidth
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX3, eax
  add eax, [xsi].dFldTypeWidth
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX4, eax
  add eax, [xsi].dFldLengthWidth
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX5, eax
  add eax, [xsi].dFldParamWidth
  add eax, [xsi].Separation.x
  mov [xsi].sdPosX6, eax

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

  OCall xsi.PlaceControls
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsRead
; Purpose:    Validate all lines and put their values into the Actxxx members.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.CtlsRead, uses xbx xsi
  SetObject xsi
  OCall xsi.StoreControls
  xor ebx, ebx
  .while ebx < [xsi].EditorLines.dCount
    OCall [xsi].EditorLines::Collection.ItemAt, ebx
    OCall xax::DB_StructEditorLine.CtlsRead
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.CtlsSet
; Purpose:    Create the editor lines from the table fields.
; Arguments:  Arg1: -> DB_Table.
; Return:     Nothing.

Method DB_StructEditor.CtlsSet, uses xbx xdi xsi, pTable:$ObjPtr(DB_Table)
  local pEditorLine:$ObjPtr(DB_StructEditorLine)

  SetObject xsi
  .if [xsi].pSelEditorLine != NULL                      ;The lines are disposed below
    OCall xsi.Select, NULL
  .endif
  OCall [xsi].EditorLines::Collection.DisposeAll
  mov xdi, pTable
  xor ebx, ebx
  .while ebx < [xdi].$Obj(DB_Table).Fields.dCount
    New DB_StructEditorLine
    .if xax == NULL
      OCall xsi.ErrorReport, NULL, DB_OUT_OF_MEMORY
      DbgWarning "DB_StructEditor.Set: out of memory creating a DB_StructEditorLine", \
                  offset(szDbgObjErr)
      .break
    .endif
    mov pEditorLine, xax
    OCall pEditorLine::DB_StructEditorLine.Init, addr [xsi].EditorLines
    mov xax, pEditorLine
    BitSet [xax].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_INIT
    OCall [xdi].$Obj(DB_Table).Fields::Collection.ItemAt, ebx
    OCall pEditorLine::DB_StructEditorLine.CtlsSet, xax, ebx
    OCall pEditorLine::DB_StructEditorLine.CtlsEnable, [xsi].dEnabled
    OCall [xsi].EditorLines::Collection.Insert, pEditorLine

    mov xcx, pEditorLine
    BitClr [xcx].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_CHANGE_ANY or \
                                                   SEL_FLAG_DATA_LOSS or SEL_FLAG_INIT
    inc ebx
  .endw
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.Dispatch
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Window handle.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the message.

Method DB_StructEditor.Dispatch, uses xsi, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg
  SetObject xsi
  DispatchEvent <DefWindowProc, hWnd>                   ;xsi -> Object instance
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.Done
; Purpose:    Finalize the DB_StructEditor object.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.Done, uses xsi
  SetObject xsi
  .if [xsi].hOwnFont != 0
    invoke DeleteObject, [xsi].hOwnFont
  .endif
  mov [xsi].pSelEditorLine, NULL
  OCall xsi.ThemesClose
  OCall [xsi].EditorLines::Collection.Done
  invoke DestroyIcon, [xsi].hSelected
  invoke DestroyIcon, [xsi].hSelRed
  invoke DestroyIcon, [xsi].hSelYellow
  invoke DestroyIcon, [xsi].hSelGreen
  invoke DestroyIcon, [xsi].hUnselected
  invoke DestroyIcon, [xsi].hUnselRed
  invoke DestroyIcon, [xsi].hUnselYellow
  invoke DestroyIcon, [xsi].hUnselGreen
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.EnsureVisible
; Purpose:    Scroll so that a line is completely visible.
; Arguments:  Arg1: -> DB_StructEditorLine.
; Return:     Nothing.

Method DB_StructEditor.EnsureVisible, uses xsi, pEditorLine:$ObjPtr(DB_StructEditorLine)
  SetObject xsi
  .if pEditorLine != NULL
    OCall [xsi].EditorLines::Collection.IndexOf, pEditorLine
    .if eax < [xsi].EditorLines.dCount
      imul eax, [xsi].Separation.y
      add eax, [xsi].ViewOrigin.y                       ;eax = line top
      .if SDWORD ptr eax < 0
        sub [xsi].ViewOrigin.y, eax
        OCall xsi.CtlsMove
      .else
        add eax, [xsi].EdtSize.y                        ;eax = line bottom
        .if SDWORD ptr eax > [xsi].CtlSize.y
          sub eax, [xsi].CtlSize.y
          sub [xsi].ViewOrigin.y, eax
          OCall xsi.CtlsMove
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.Init
; Purpose:    Initialize the DB_StructEditor object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     xax = hWnd or 0 if failed.

Method DB_StructEditor.Init, uses xsi, pOwner:POINTER, hParent:HWND
;  DbgText "DB_StructEditor.Init"

  SetObject xsi
  ACall xsi.Init, pOwner, 0

  ;Create DB_StructEditor Window
  invoke CreateWindowEx, 0, offset(szDB_StructEditorClass), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_CLIPCHILDREN or WS_VSCROLL, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                         hParent, NULL, hInstance, pSelf
  .if xax != 0
    mov [xsi].hWnd, xax
    invoke ShowWindow, [xsi].hWnd, SW_SHOWDEFAULT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.InitRes
; Purpose:    Initialize the Button object from a resource.
; Arguments:  Arg1: Button window handle.
; Return:     Nothing.

Method DB_StructEditor.InitRes,, hWnd:HWND
;  DbgText "DB_StructEditor.InitRes"
  SetObject xcx
  ?mov xdx, hWnd
  mov [xcx].hWnd, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.LoadControls
; Purpose:    Load the real controls with the content of the selected line.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.LoadControls, uses xbx xdi xsi
  local bTypeStr[2]:CHRA, dOldFlags:DWORD

  SetObject xsi
  mov xbx, [xsi].pSelEditorLine
  .if xbx != NULL
    assume xbx:$ObjPtr(DB_StructEditorLine)
    ;Suppress the notifications caused by setting the content
    m2m dOldFlags, [xbx].dFlags, eax
    BitSet [xbx].dFlags, SEL_FLAG_INIT

    invoke SetWindowLongPtr, [xsi].hEdtFieldName,   GWLP_USERDATA, xbx
    invoke SetWindowLongPtr, [xsi].hCboFieldType,   GWLP_USERDATA, xbx
    invoke SetWindowLongPtr, [xsi].hEdtFieldLength, GWLP_USERDATA, xbx
    invoke SetWindowLongPtr, [xsi].hEdtFieldParam,  GWLP_USERDATA, xbx
    invoke SetWindowLongPtr, [xsi].hEdtFieldIndex,  GWLP_USERDATA, xbx

    invoke SetWindowTextA, [xsi].hEdtFieldName, addr [xbx].Model.bName
    mov al, [xbx].Model.bType
    mov bTypeStr[0], al
    m2z bTypeStr[1]
    invoke SendMessageA, [xsi].hCboFieldType, CB_SELECTSTRING, -1, addr bTypeStr
    .if eax == CB_ERR
      invoke SendMessage, [xsi].hCboFieldType, CB_SETCURSEL, -1, 0
    .endif
    invoke SetWindowText, [xsi].hEdtFieldLength, addr [xbx].Model.cLength
    invoke SetWindowText, [xsi].hEdtFieldParam, addr [xbx].Model.cParam
    mov xax, [xbx].Model.pIndex
    .if xax == NULL
      lea xax, bTypeStr                                 ;Any empty string
      m2z bTypeStr[0]
      m2z bTypeStr[1]
    .endif
    invoke SetWindowText, [xsi].hEdtFieldIndex, xax

    mov edi, [xbx].Model.dEnaMask
    xor eax, eax
    test edi, SEL_ENA_NAME
    setnz al
    invoke EnableWindow, [xsi].hEdtFieldName, eax
    xor eax, eax
    test edi, SEL_ENA_TYPE
    setnz al
    invoke EnableWindow, [xsi].hCboFieldType, eax
    xor eax, eax
    test edi, SEL_ENA_LENGTH
    setnz al
    invoke EnableWindow, [xsi].hEdtFieldLength, eax
    xor eax, eax
    test edi, SEL_ENA_LENGTH
    setnz al
    invoke EnableWindow, [xsi].hUdcFieldLength, eax
    xor eax, eax
    test edi, SEL_ENA_PARAM
    setnz al
    invoke EnableWindow, [xsi].hEdtFieldParam, eax
    xor eax, eax
    test edi, SEL_ENA_PARAM
    setnz al
    invoke EnableWindow, [xsi].hUdcFieldParam, eax
    xor eax, eax
    test edi, SEL_ENA_INDEX
    setnz al
    invoke EnableWindow, [xsi].hEdtFieldIndex, eax

    ;Restore the INIT flag state
    mov eax, dOldFlags
    and eax, SEL_FLAG_INIT
    BitClr [xbx].dFlags, SEL_FLAG_INIT
    or [xbx].dFlags, eax
    assume xbx:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.MoveSelection
; Purpose:    Select the line above or below the selected line (keyboard navigation).
; Arguments:  Arg1: Line delta.
; Return:     Nothing.

Method DB_StructEditor.MoveSelection, uses xsi, sdDelta:SDWORD
  SetObject xsi
  .if [xsi].pSelEditorLine != NULL
    OCall [xsi].EditorLines::Collection.IndexOf, [xsi].pSelEditorLine
    add eax, sdDelta
    .if SDWORD ptr eax >= 0 && eax < [xsi].EditorLines.dCount
      OCall [xsi].EditorLines::Collection.ItemAt, eax
      OCall xsi.Select, xax
      OCall xsi.EnsureVisible, [xsi].pSelEditorLine
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_StructEditor.OnCommand"
  SetObject xsi
  mov xax, wParam
  shr eax, 16
  mov edi, eax                                          ;edi = notification code
  .if di == CBN_SELCHANGE
    invoke GetWindowLongPtr, lParam, GWLP_USERDATA      ;xax -> DB_StructEditorLine
    .if xax != NULL
      .ifBitClr [xax].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_INIT
        mov xbx, xax
        OCall xsi.StoreControls
        OCall xbx::DB_StructEditorLine.CtlsSetStandards   ;Check standard field content
        OCall xbx::DB_StructEditorLine.CtlsEnable, [xsi].dEnabled ;Set enable state
        OCall xbx::DB_StructEditorLine.CheckChanges
        OCall xbx::DB_StructEditorLine.DisplayInfo
      .endif
    .endif
  .elseif di == EN_CHANGE
    invoke GetWindowLongPtr, lParam, GWLP_USERDATA      ;xax -> DB_StructEditorLine
    .if xax != NULL
      .ifBitClr [xax].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_INIT
        mov xbx, xax
        OCall xsi.StoreControls
        OCall xbx::DB_StructEditorLine.CheckChanges
        OCall xbx::DB_StructEditorLine.DisplayInfo
      .endif
    .endif
  .endif

  .if di == EN_SETFOCUS || di == CBN_SETFOCUS
    invoke GetWindowLongPtr, lParam, GWLP_USERDATA      ;xax -> DB_StructEditorLine
    .if xax != NULL
      OCall xsi.Select, xax
      OCall xsi.EnsureVisible, [xsi].pSelEditorLine
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnCreate
; Purpose:    Event procedure for WM_CREATE message. Creates the one set of real controls.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero to continue the window creation process and -1 to stop it.
; Note:       Avoid setting CtlIDs that equals IDOK and IDCANCEL.
;             If used and the control is disabled, these messages are no longer sent!

Method DB_StructEditor.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_StructEditor.OnCreate"
  SetObject xsi
  OCall [xsi].EditorLines::Collection.Init, xsi, 10, 10, COL_MAX_CAPACITY
  mov [xsi].dEnabled, TRUE

  invoke CreateWindowExA, WS_EX_CLIENTEDGE, $OfsCStrA("EDIT"), NULL, \
                          WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or ES_AUTOHSCROLL, \
                          0, 0, 0, 0, [xsi].hWnd, CTLID_FieldName, hInstance, 0
  mov [xsi].hEdtFieldName, xax
  invoke SendMessage, [xsi].hEdtFieldName, EM_LIMITTEXT, DB_FIELD_NAME_LENGTH, 0
  invoke SetWindowSubclass, [xsi].hEdtFieldName, offset SelEdtSubclassProc, 0, xsi

  invoke CreateWindowEx, 0, $OfsCStr("COMBOBOX"), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or WS_VSCROLL or \
                         CBS_DROPDOWNLIST, \
                         0, 0, 100, 200, [xsi].hWnd, CTLID_FieldType, hInstance, 0
  mov [xsi].hCboFieldType, xax
  invoke SendMessage, [xsi].hCboFieldType, CB_SETEXTENDEDUI, TRUE, 0
  ;Load the Field type ComboBox
  mov xbx, offset(StdFieldLookupTable)
  .while [xbx].STD_FIELD_INFO.bType != 0
    invoke SendMessage, [xsi].hCboFieldType, CB_ADDSTRING, 0, [xbx].STD_FIELD_INFO.pDesc
    add xbx, sizeof(STD_FIELD_INFO)
  .endw

  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("EDIT"), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or ES_AUTOHSCROLL or ES_NUMBER,\
                         0, 0, 20, 20, [xsi].hWnd, CTLID_EdtLength, hInstance, 0
  mov [xsi].hEdtFieldLength, xax
  invoke SendMessage, [xsi].hEdtFieldLength, EM_LIMITTEXT, 3, 0

  invoke CreateWindowEx, WS_EX_LEFT, $OfsCStr("msctls_updown32"), NULL, \
                         WS_CHILD or UDS_SETBUDDYINT or UDS_NOTHOUSANDS or \
                         UDS_ARROWKEYS or UDS_HOTTRACK,\
                         0, 0, 0, 0, [xsi].hWnd, CTLID_FieldLength, hInstance, 0
  mov [xsi].hUdcFieldLength, xax
  ;Without UDS_ALIGNxxx the buddy is not resized or moved. PlaceControls does it.
  invoke SendMessage, [xsi].hUdcFieldLength, UDM_SETBUDDY, [xsi].hEdtFieldLength, 0
  invoke SendMessage, [xsi].hUdcFieldLength, UDM_SETBASE, 10, 0
  invoke SendMessage, [xsi].hUdcFieldLength, UDM_SETRANGE32, 0, 255

  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("EDIT"), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or ES_AUTOHSCROLL or ES_NUMBER,\
                         0, 0, 20, 20, [xsi].hWnd, CTLID_EdtParam, hInstance, 0
  mov [xsi].hEdtFieldParam, xax
  invoke SendMessage, [xsi].hEdtFieldParam, EM_LIMITTEXT, 11, 0

  invoke CreateWindowEx, WS_EX_LEFT, $OfsCStr("msctls_updown32"), NULL, \
                         WS_CHILD or UDS_SETBUDDYINT or UDS_NOTHOUSANDS or \
                         UDS_ARROWKEYS or UDS_HOTTRACK,\
                         0, 0, 0, 0, [xsi].hWnd, CTLID_FieldParam, hInstance, 0
  mov [xsi].hUdcFieldParam, xax
  invoke SendMessage, [xsi].hUdcFieldParam, UDM_SETBUDDY, [xsi].hEdtFieldParam, 0
  invoke SendMessage, [xsi].hUdcFieldParam, UDM_SETBASE, 10, 0
  invoke SendMessage, [xsi].hUdcFieldParam, UDM_SETRANGE32, 0, 7FFFFFFFh

  invoke CreateWindowEx, WS_EX_CLIENTEDGE, $OfsCStr("EDIT"), NULL, \
                         WS_CHILD or WS_CLIPSIBLINGS or WS_TABSTOP or ES_AUTOHSCROLL,\
                         0, 0, 0, 0, [xsi].hWnd, CTLID_FieldIndex, hInstance, 0
  mov [xsi].hEdtFieldIndex, xax
  invoke SendMessage, [xsi].hEdtFieldIndex, EM_LIMITTEXT, MAX_PATH, 0   ;Set a reasonable limit
  invoke SetWindowSubclass, [xsi].hEdtFieldIndex, offset SelEdtSubclassProc, 0, xsi

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message. The pixel metrics are rescaled
;             to the new DPI, the font of the parent dialog is taken again (or rescaled if the
;             parent kept it) and the layout is recalculated.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method DB_StructEditor.OnDpiChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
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
    invoke DpiRescale, [xsi].InfoSize.x, dOldDpi, [xsi].dDpi
    mov [xsi].InfoSize.x, eax
    invoke DpiRescale, [xsi].InfoSize.y, dOldDpi, [xsi].dDpi
    mov [xsi].InfoSize.y, eax
    invoke DpiRescale, [xsi].dFldNameWidth, dOldDpi, [xsi].dDpi
    mov [xsi].dFldNameWidth, eax
    invoke DpiRescale, [xsi].dFldTypeWidth, dOldDpi, [xsi].dDpi
    mov [xsi].dFldTypeWidth, eax
    invoke DpiRescale, [xsi].dFldLengthWidth, dOldDpi, [xsi].dDpi
    mov [xsi].dFldLengthWidth, eax
    invoke DpiRescale, [xsi].dFldParamWidth, dOldDpi, [xsi].dDpi
    mov [xsi].dFldParamWidth, eax
    invoke DpiRescale, [xsi].dEdtTextX, dOldDpi, [xsi].dDpi
    mov [xsi].dEdtTextX, eax
    invoke DpiRescale, [xsi].dEdtTextY, dOldDpi, [xsi].dDpi
    mov [xsi].dEdtTextY, eax
    invoke DpiRescale, [xsi].dCboHeight, dOldDpi, [xsi].dDpi
    mov [xsi].dCboHeight, eax
    invoke DpiRescale, [xsi].CboItemRect.left, dOldDpi, [xsi].dDpi
    mov [xsi].CboItemRect.left, eax
    invoke DpiRescale, [xsi].CboItemRect.top, dOldDpi, [xsi].dDpi
    mov [xsi].CboItemRect.top, eax
    invoke DpiRescale, [xsi].CboItemRect.right, dOldDpi, [xsi].dDpi
    mov [xsi].CboItemRect.right, eax
    invoke DpiRescale, [xsi].CboItemRect.bottom, dOldDpi, [xsi].dDpi
    mov [xsi].CboItemRect.bottom, eax
    invoke DpiRescale, [xsi].CboBtnRect.left, dOldDpi, [xsi].dDpi
    mov [xsi].CboBtnRect.left, eax
    invoke DpiRescale, [xsi].CboBtnRect.top, dOldDpi, [xsi].dDpi
    mov [xsi].CboBtnRect.top, eax
    invoke DpiRescale, [xsi].CboBtnRect.right, dOldDpi, [xsi].dDpi
    mov [xsi].CboBtnRect.right, eax
    invoke DpiRescale, [xsi].CboBtnRect.bottom, dOldDpi, [xsi].dDpi
    mov [xsi].CboBtnRect.bottom, eax
    invoke DpiRescale, [xsi].ViewOrigin.y, dOldDpi, [xsi].dDpi
    mov [xsi].ViewOrigin.y, eax
    mov [xsi].dCboBtnWidth, $32($invoke(DpiGetSystemMetric, SM_CXVSCROLL, [xsi].dDpi))
    mov [xsi].dSpinWidth, $32($invoke(DpiScale, 16, [xsi].dDpi))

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
    invoke SendMessage, [xsi].hEdtFieldName,   WM_SETFONT, [xsi].hFont, FALSE
    invoke SendMessage, [xsi].hCboFieldType,   WM_SETFONT, [xsi].hFont, FALSE
    invoke SendMessage, [xsi].hEdtFieldLength, WM_SETFONT, [xsi].hFont, FALSE
    invoke SendMessage, [xsi].hEdtFieldParam,  WM_SETFONT, [xsi].hFont, FALSE
    invoke SendMessage, [xsi].hEdtFieldIndex,  WM_SETFONT, [xsi].hFont, FALSE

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
; Method:     DB_StructEditor.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnEnable,, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_StructEditor.OnEnable"
  SetObject xcx
  mov xax, wParam
  OCall xcx.CtlsEnable, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message.
;             Nothing is erased here. OnPaint paints the complete client area.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Non zero if handled.

Method DB_StructEditor.OnEraseBkgnd,, wParam:WPARAM, lParam:LPARAM
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message. Selects the clicked line and puts the
;             focus on the clicked item.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnLButtonDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdX:SDWORD, sdY:SDWORD, hTarget:HWND, dDropDown:DWORD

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
  mov xbx, $OCall([xsi].EditorLines::Collection.ItemAt, eax)  ;xbx -> DB_StructEditorLine
  .if xbx != [xsi].pSelEditorLine
    OCall xsi.Select, xbx
  .endif
  OCall xsi.EnsureVisible, xbx

  ;Find the item under the mouse
  mov dDropDown, FALSE
  mov edi, [xbx].$Obj(DB_StructEditorLine).Model.dEnaMask
  mov eax, sdX
  .if SDWORD ptr eax >= [xsi].sdPosX6 && (edi & SEL_ENA_INDEX)
    m2m hTarget, [xsi].hEdtFieldIndex, xax
  .elseif SDWORD ptr eax >= [xsi].sdPosX5 && (edi & SEL_ENA_PARAM)
    m2m hTarget, [xsi].hEdtFieldParam, xax
  .elseif SDWORD ptr eax >= [xsi].sdPosX4 && (edi & SEL_ENA_LENGTH)
    m2m hTarget, [xsi].hEdtFieldLength, xax
  .elseif SDWORD ptr eax >= [xsi].sdPosX3 && (edi & SEL_ENA_TYPE)
    m2m hTarget, [xsi].hCboFieldType, xax
    mov dDropDown, TRUE
  .elseif (edi & SEL_ENA_NAME)
    m2m hTarget, [xsi].hEdtFieldName, xax
  .else
    jmp @@Exit
  .endif

  invoke GetParent, [xsi].hWnd
  invoke SendMessage, xax, WM_NEXTDLGCTL, hTarget, TRUE
  .if dDropDown != FALSE
    invoke SendMessage, hTarget, CB_SHOWDROPDOWN, TRUE, 0
  .endif

@@Exit:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method DB_StructEditor.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
;  DbgText "DB_StructEditor.OnMouseWheel"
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
; Method:     DB_StructEditor.OnPaint
; Purpose:    Event procedure for WM_PAINT message. Paints all visible lines into a memory
;             bitmap and copies it to the screen in one step (no flicker).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnPaint, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, CRect:RECT, LRect:RECT
  local hDC:HDC, hMemDC:HDC, hBmp:HBITMAP, hPrevBmp:HBITMAP, hPrevFont:HFONT
  local hBgBrush:HBRUSH, dLine:DWORD, sdLineTop:SDWORD, dMask:DWORD, hIcon:HICON
  local hFrameBrush:HBRUSH, dEnabled:DWORD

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

  ;Background like the parent dialog
  invoke GetParent, [xsi].hWnd
  invoke SendMessage, xax, WM_CTLCOLORSTATIC, hMemDC, [xsi].hWnd
  .if xax == 0
    invoke GetSysColorBrush, COLOR_BTNFACE
  .endif
  mov hBgBrush, xax
  invoke FillRect, hMemDC, addr CRect, hBgBrush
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
    mov xbx, $OCall([xsi].EditorLines::Collection.ItemAt, dLine)  ;xbx -> DB_StructEditorLine
    assume xbx:$ObjPtr(DB_StructEditorLine)
    m2m dMask, [xbx].Model.dEnaMask, eax

    ;Information icon
    .ifBitSet [xbx].dFlags, SEL_FLAG_SELECTED
      .ifBitSet [xbx].dFlags, SEL_FLAG_DATA_LOSS
        mov xax, [xsi].hSelRed
      .elseIfBitSet [xbx].dFlags, SEL_FLAG_CHANGE_ANY   ;Check first for these changes
        mov xax, [xsi].hSelYellow
      .elseIfBitSet [xbx].dFlags, SEL_FLAG_CHANGES_SAVED ;And finally for SEL_FLAG_CHANGES_SAVED
        mov xax, [xsi].hSelGreen
      .else
        mov xax, [xsi].hSelected
      .endif
    .else
      .ifBitSet [xbx].dFlags, SEL_FLAG_DATA_LOSS
        mov xax, [xsi].hUnselRed
      .elseIfBitSet [xbx].dFlags, SEL_FLAG_CHANGE_ANY
        mov xax, [xsi].hUnselYellow
      .elseIfBitSet [xbx].dFlags, SEL_FLAG_CHANGES_SAVED
        mov xax, [xsi].hUnselGreen
      .else
        mov xax, [xsi].hUnselected
      .endif
    .endif
    mov hIcon, xax
    .if xax != 0
      invoke DrawIconEx, hMemDC, [xsi].sdPosX1, sdLineTop, hIcon, [xsi].InfoSize.x, \
                         [xsi].InfoSize.y, 0, NULL, DI_NORMAL
      ;Dark grey frame on the edge of the coloured indicator bar, for better contrast
      invoke SEL_GetIconBox, hIcon, [xsi].InfoSize.x, [xsi].InfoSize.y
      .if xax != NULL
        mov ecx, [xax].RECT.right
        .if SDWORD ptr ecx > [xax].RECT.left
          mov ecx, [xax].RECT.left
          add ecx, [xsi].sdPosX1
          mov LRect.left, ecx
          mov ecx, [xax].RECT.right
          add ecx, [xsi].sdPosX1
          mov LRect.right, ecx
          mov ecx, [xax].RECT.top
          add ecx, sdLineTop
          mov LRect.top, ecx
          mov ecx, [xax].RECT.bottom
          add ecx, sdLineTop
          mov LRect.bottom, ecx
          invoke GetStockObject, DC_BRUSH
          mov hFrameBrush, xax
          invoke SetDCBrushColor, hMemDC, 00404040h
          invoke FrameRect, hMemDC, addr LRect, hFrameBrush
        .endif
      .endif
    .endif

    ;The selected line is covered by the real controls
    .if xbx != [xsi].pSelEditorLine
      m2m LRect.top, sdLineTop, eax
      add eax, [xsi].EdtSize.y
      mov LRect.bottom, eax

      ;Name
      m2m LRect.left, [xsi].sdPosX2, eax
      add eax, [xsi].dFldNameWidth
      mov LRect.right, eax
      xor eax, eax
      test dMask, SEL_ENA_NAME
      setnz al
      mov dEnabled, eax
      invoke SEL_DrawEdit, xsi, hMemDC, addr LRect, dEnabled, addr [xbx].Model.bName, TRUE

      ;Index
      m2m LRect.left, [xsi].sdPosX6, eax
      add eax, [xsi].EdtSize.x
      mov LRect.right, eax
      .if SDWORD ptr [xsi].EdtSize.x > 0
        xor eax, eax
        test dMask, SEL_ENA_INDEX
        setnz al
        mov dEnabled, eax
        invoke SEL_DrawEdit, xsi, hMemDC, addr LRect, dEnabled, [xbx].Model.pIndex, FALSE
      .endif

      ;Length
      m2m LRect.left, [xsi].sdPosX4, eax
      add eax, [xsi].dFldLengthWidth
      mov LRect.right, eax
      xor eax, eax
      test dMask, SEL_ENA_LENGTH
      setnz al
      mov dEnabled, eax
      invoke SEL_DrawSpin, xsi, hMemDC, addr LRect, dEnabled, addr [xbx].Model.cLength

      ;Param
      m2m LRect.left, [xsi].sdPosX5, eax
      add eax, [xsi].dFldParamWidth
      mov LRect.right, eax
      xor eax, eax
      test dMask, SEL_ENA_PARAM
      setnz al
      mov dEnabled, eax
      invoke SEL_DrawSpin, xsi, hMemDC, addr LRect, dEnabled, addr [xbx].Model.cParam

      ;Type
      m2m LRect.left, [xsi].sdPosX3, eax
      add eax, [xsi].dFldTypeWidth
      mov LRect.right, eax
      mov eax, sdLineTop
      add eax, [xsi].dCboHeight
      mov LRect.bottom, eax
      xor eax, eax
      test dMask, SEL_ENA_TYPE
      setnz al
      mov dEnabled, eax
      invoke SEL_DrawCombo, xsi, hMemDC, addr LRect, dEnabled, [xbx].Model.bType
    .endif
    assume xbx:NOTHING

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
; Method:     DB_StructEditor.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter. wParam = SIZE_xxx
;             Arg2: Second message parameter. lParam = POINTS containing client area size.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  local NewCtlSize:POINT

;  DbgText "DB_StructEditor.OnSize"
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
    .else
      xor ecx, ecx
    .endif
    mov [xsi].ViewExtent.y, ecx

    ;Calculate the X size of the last edit control.
    mov edx, [xsi].CtlSize.x
    sub edx, [xsi].Margin.x
    .if ecx > [xsi].CtlSize.y
      sub edx, [xsi].Margin.x
    .endif
    mov eax, [xsi].Separation.x
    imul eax, SEL_CTRLS_PER_LINE - 1
    sub edx, eax
    sub edx, [xsi].InfoSize.x
    sub edx, [xsi].dFldNameWidth
    sub edx, [xsi].dFldTypeWidth
    sub edx, [xsi].dFldLengthWidth
    sub edx, [xsi].dFldParamWidth
    mov [xsi].EdtSize.x, edx

    OCall xsi.CtlsMove

    xor eax, eax
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnThemeChanged
; Purpose:    Event procedure for WM_THEMECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnThemeChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnThemeChanged, wParam, lParam
  OCall xsi.ThemesClose
  OCall xsi.ThemesOpen
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method DB_StructEditor.OnVScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  local ScrollInfo:SCROLLINFO

;  DbgText "DB_StructEditor.OnVScroll"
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
; Method:     DB_StructEditor.PlaceControls
; Purpose:    Move the real controls over the selected line or hide them.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.PlaceControls, uses xbx xsi
  local sdTop:SDWORD, sdIndexW:SDWORD, sdEdtW:SDWORD, sdUdcX:SDWORD

  SetObject xsi
  .if [xsi].hEdtFieldName == 0
    ExitMethod
  .endif
  mov xax, [xsi].pSelEditorLine
  .if xax == NULL
    mov ebx, SW_HIDE
    invoke ShowWindow, [xsi].hEdtFieldName, ebx
    invoke ShowWindow, [xsi].hCboFieldType, ebx
    invoke ShowWindow, [xsi].hEdtFieldLength, ebx
    invoke ShowWindow, [xsi].hUdcFieldLength, ebx
    invoke ShowWindow, [xsi].hEdtFieldParam, ebx
    invoke ShowWindow, [xsi].hUdcFieldParam, ebx
    invoke ShowWindow, [xsi].hEdtFieldIndex, ebx
  .else
    OCall [xsi].EditorLines::Collection.IndexOf, [xsi].pSelEditorLine
    imul eax, [xsi].Separation.y
    add eax, [xsi].ViewOrigin.y
    mov sdTop, eax
    mov eax, [xsi].EdtSize.x
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdIndexW, eax

    mov ebx, SWP_NOZORDER or SWP_NOACTIVATE or SWP_NOOWNERZORDER or SWP_SHOWWINDOW
    invoke BeginDeferWindowPos, SEL_CTRLS_PER_LINE + 2
    mov [xsi].hDWP, xax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hEdtFieldName, NULL, [xsi].sdPosX2, sdTop, \
                           [xsi].dFldNameWidth, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hCboFieldType, NULL, [xsi].sdPosX3, sdTop, \
                           [xsi].dFldTypeWidth, 200, ebx
    mov [xsi].hDWP, xax

    ;Length: EDIT + UpDown on its right side (same geometry as SEL_DrawSpin)
    mov eax, [xsi].dFldLengthWidth
    sub eax, [xsi].dSpinWidth
    mov sdEdtW, eax
    add eax, [xsi].sdPosX4
    mov sdUdcX, eax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hEdtFieldLength, NULL, [xsi].sdPosX4, sdTop, \
                           sdEdtW, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hUdcFieldLength, NULL, sdUdcX, sdTop, \
                           [xsi].dSpinWidth, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax

    ;Param
    mov eax, [xsi].dFldParamWidth
    sub eax, [xsi].dSpinWidth
    mov sdEdtW, eax
    add eax, [xsi].sdPosX5
    mov sdUdcX, eax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hEdtFieldParam, NULL, [xsi].sdPosX5, sdTop, \
                           sdEdtW, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax
    invoke DeferWindowPos, [xsi].hDWP, [xsi].hUdcFieldParam, NULL, sdUdcX, sdTop, \
                           [xsi].dSpinWidth, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax

    invoke DeferWindowPos, [xsi].hDWP, [xsi].hEdtFieldIndex, NULL, [xsi].sdPosX6, sdTop, \
                           sdIndexW, [xsi].EdtSize.y, ebx
    mov [xsi].hDWP, xax
    invoke EndDeferWindowPos, [xsi].hDWP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.Select
; Purpose:    Select a new DB_StructEditorLine. The previous is deselected.
;             The real controls move to the selected line.
; Arguments:  Arg1: -> DB_StructEditorLine or NULL.
; Return:     Nothing.

Method DB_StructEditor.Select, uses xbx xsi, pEditorLine:$ObjPtr(DB_StructEditorLine)
;  DbgText "DB_StructEditor.Select"
  SetObject xsi
  mov xbx, pEditorLine
  .if xbx != [xsi].pSelEditorLine
    .if [xsi].pSelEditorLine != NULL
      OCall xsi.StoreControls
      mov xcx, [xsi].pSelEditorLine
      BitClr [xcx].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_SELECTED
      OCall [xsi].pSelEditorLine::DB_StructEditorLine.CheckChanges
      OCall [xsi].pSelEditorLine::DB_StructEditorLine.DisplayInfo
    .endif
    mov [xsi].pSelEditorLine, xbx
    .if xbx != NULL
      BitSet [xbx].$Obj(DB_StructEditorLine).dFlags, SEL_FLAG_SELECTED
      OCall xsi.LoadControls
    .endif
    OCall xsi.PlaceControls
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif

  ;Notify parent to update its own controls
  invoke GetParent, [xsi].hWnd
  invoke SendMessage, xax, WM_COMMAND, IDC_STRUC_EDT, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.Startup
; Purpose:    Register the DB_StructEditor object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.Startup
  local WC:WNDCLASSEX

;  DbgText "DB_StructEditor.Startup"
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, 0
  m2m WC.lpfnWndProc, $MethodAddr(DB_StructEditor.WndProc), xdx
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, edx
  mov WC.hbrBackground, 0
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset(szDB_StructEditorClass), xdx
  m2z WC.hIcon
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.StoreControls
; Purpose:    Copy the content of the real controls into the selected line.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.StoreControls, uses xbx xsi
  local cBuffer[LOCAL_BUFFER_SIZE]:CHR, bTypeStr[4]:CHRA

  SetObject xsi
  mov xbx, [xsi].pSelEditorLine
  .if xbx != NULL && [xsi].hEdtFieldName != 0
    assume xbx:$ObjPtr(DB_StructEditorLine)
    invoke GetWindowTextA, [xsi].hEdtFieldName, addr [xbx].Model.bName, DB_FIELD_NAME_SIZE

    invoke SendMessage, [xsi].hCboFieldType, CB_GETCURSEL, 0, 0
    .if eax != CB_ERR
      m2z bTypeStr[0]
      invoke GetWindowTextA, [xsi].hCboFieldType, addr bTypeStr, 2  ;First character + ZTC
      mov al, bTypeStr[0]
      .if al != 0
        mov [xbx].Model.bType, al
      .endif
    .endif

    invoke GetWindowText, [xsi].hEdtFieldLength, addr [xbx].Model.cLength, SEL_LENGTH_CHARS
    invoke GetWindowText, [xsi].hEdtFieldParam, addr [xbx].Model.cParam, SEL_PARAM_CHARS

    m2z cBuffer[0]
    invoke GetWindowText, [xsi].hEdtFieldIndex, addr cBuffer, lengthof(cBuffer)
    OCall xbx::DB_StructEditorLine.SetIndexText, addr cBuffer
    assume xbx:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.ThemesClose
; Purpose:    Release the visual style handles.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.ThemesClose, uses xsi
  SetObject xsi
  .if [xsi].hThemeEdit != 0
    invoke CloseThemeData, [xsi].hThemeEdit
    m2z [xsi].hThemeEdit
  .endif
  .if [xsi].hThemeCombo != 0
    invoke CloseThemeData, [xsi].hThemeCombo
    m2z [xsi].hThemeCombo
  .endif
  .if [xsi].hThemeSpin != 0
    invoke CloseThemeData, [xsi].hThemeSpin
    m2z [xsi].hThemeSpin
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.ThemesOpen
; Purpose:    Open the visual style handles used to draw the inactive lines.
;             If visual styles are off, the handles stay 0 and classic drawing is used.
; Arguments:  None.
; Return:     Nothing.

Method DB_StructEditor.ThemesOpen, uses xsi
  SetObject xsi
  mov [xsi].hThemeEdit,  $invoke(OpenThemeData, [xsi].hWnd, $OfsCStrW("Edit"))
  mov [xsi].hThemeCombo, $invoke(OpenThemeData, [xsi].hWnd, $OfsCStrW("Combobox"))
  mov [xsi].hThemeSpin,  $invoke(OpenThemeData, [xsi].hWnd, $OfsCStrW("Spin"))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DB_StructEditor.WindowProc
; Purpose:    Processing of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = The value is the result of the message processing and depends on the message ID.
; Note:       Window HANDLE is passed in pSelf (hidden argument).

Method DB_StructEditor.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
;  DbgMessage uMsg, "DB_StructEditor.WndProc"

  .if uMsg == WM_NCCREATE
    mov xax, lParam
    .if [xax].CREATESTRUCT.lpCreateParams == NULL
      ;If lpCreateParams is 0, then it is a resource call => Create new object instance
      mov xsi, $New(DB_StructEditor)
      OCall xax::DB_StructEditor.InitRes, pSelf
    .else
      ;Init call
      mov xsi, [xax].CREATESTRUCT.lpCreateParams
      m2m [xsi].$Obj(DB_StructEditor).hWnd, pSelf, xdx
    .endif
    invoke SetWindowLongPtr, pSelf, GWLP_USERDATA, xsi
    OCall xsi::DB_StructEditor.Dispatch, pSelf, uMsg, wParam, lParam
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWL_USERDATA wasn't set,
    .if xax == NULL                                     ;GetWindowLong returns NULL
      invoke DefWindowProc, pSelf, uMsg, wParam, lParam
    .else
      OCall xax::DB_StructEditor.Dispatch, pSelf, uMsg, wParam, lParam
    .endif
  .endif
MethodEnd

endif
