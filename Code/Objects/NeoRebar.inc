; ==================================================================================================
; Title:      NeoRebar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoRebar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoRebarClass, "OAC_NeoRebar"
else
  externdef szNeoRebarClass:CHR                             ;Defined in the object library
endif

DEF_NEOREBAR          textequ <DEF_NEOCONTROL>

ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

NEO_REBAR_CHEVRON     equ   10000h                      ;Bit of a part: button for the hidden rest

NEO_REBAR_BAND struct
  lParam      LPARAM    ?                               ;Value of the application
  hChild      HWND      ?
  pText       PSTRING   ?                               ;NULL or copy
  dStyle      DWORD     ?                               ;RBBS_xxx
  dClrFore    COLORREF  ?
  dClrBack    COLORREF  ?
  sdImage     SDWORD    ?                               ;-1 = none
  dMinWidth   DWORD     ?                               ;Of the child
  dMinHeight  DWORD     ?
  dHeight     DWORD     ?                               ;RBBS_VARIABLEHEIGHT
  dMaxHeight  DWORD     ?
  dIntegral   DWORD     ?
  dIdeal      DWORD     ?                               ;Wanted width of the child
  dHeader     DWORD     ?                               ;RBBIM_HEADERSIZE, -1 = automatic
  dID         DWORD     ?
  dWanted     DWORD     ?                               ;Wanted width of the band
  sdWidth     SDWORD    ?                               ;Used width
  dRow        DWORD     ?
  dChevron    DWORD     ?                               ;TRUE = the chevron is visible
  Bounds      RECT      {}                              ;Client coordinates, empty if it is hidden
  Child       RECT      {}
NEO_REBAR_BAND ends
PNEO_REBAR_BAND typedef ptr NEO_REBAR_BAND

; --------------------------------------------------------------------------------------------------
; Object:     NeoRebar
; Purpose:    Implement a bar with bands, each with a child window, that the user can move.
; Notes:      - Messages, notifications and styles like the rebar of Windows, ReBarWindow32: RB_xxx, RBN_xxx,
;               RBS_xxx, RBBS_xxx.
;             - The user moves a band with its gripper, inside of the row or to another one. A click on the
;               gripper makes the band small or large.
;             - RBBS_USECHEVRON shows a button if the child has less space than its ideal width.
;             - RBN_HEIGHTCHANGE tells the parent to arrange its content again.
;             - A toolbar in a band needs CCS_NORESIZE, CCS_NOPARENTALIGN and CCS_NODIVIDER.
;             - Not supported: vertical bars, background bitmaps, RBN_AUTOSIZE, RBN_MINMAX, RBN_AUTOBREAK,
;               RB_SETCOLORSCHEME, RB_SETPALETTE.
;             - Part n of the control is band n - 1.

Object NeoRebar, NeoRebarID, NeoBar
  VirtualMethod     GetBand,          DWORD
  VirtualMethod     HasGripper,       PNEO_REBAR_BAND
  VirtualMethod     GetHeader,        PNEO_REBAR_BAND
  VirtualMethod     GetMinimum,       PNEO_REBAR_BAND
  VirtualMethod     PlaceBands,       DWORD
  VirtualMethod     MeasureRow,       DWORD
  VirtualMethod     PlaceRow,         DWORD, DWORD, SDWORD, DWORD
  VirtualMethod     IsInRow,          PNEO_REBAR_BAND, DWORD
  RedefineMethod    GetBarSize,       PPOINT
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    Arrange
  VirtualMethod     PutBand,          PNEO_REBAR_BAND, POINTER
  VirtualMethod     FreeBand,         DWORD
  VirtualMethod     NotifyBand,       DWORD, DWORD
  VirtualMethod     KeepWidths
  VirtualMethod     SetLeft,          DWORD, SDWORD
  VirtualMethod     MoveBand,         DWORD, DWORD, DWORD
  VirtualMethod     DragBand,         SDWORD, SDWORD
  VirtualMethod     IsAlone,          DWORD
  VirtualMethod     Resize,           DWORD, DWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     IsHeader,         DWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  VirtualMethod     EndDrag
  RedefineMethod    PartRelease,      DWORD, DWORD
  VirtualMethod     PushChevron,      DWORD, LPARAM
  RedefineMethod    RightClick,       LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintBand,        DWORD
  RedefineMethod    Done
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnInsertBand,   RB_INSERTBAND
  VirtualEvent      OnDeleteBand,   RB_DELETEBAND
  VirtualEvent      OnSetBand,      RB_SETBANDINFO
  VirtualEvent      OnGetBand,      RB_GETBANDINFO
  VirtualEvent      OnGetBarInfo,   RB_GETBARINFO
  VirtualEvent      OnSetBarInfo,   RB_SETBARINFO
  VirtualEvent      OnBandCount,    RB_GETBANDCOUNT
  VirtualEvent      OnRowCount,     RB_GETROWCOUNT
  VirtualEvent      OnRowHeight,    RB_GETROWHEIGHT
  VirtualEvent      OnBarHeight,    RB_GETBARHEIGHT
  VirtualEvent      OnIdToIndex,    RB_IDTOINDEX
  VirtualEvent      OnGetRect,      RB_GETRECT
  VirtualEvent      OnGetBorders,   RB_GETBANDBORDERS
  VirtualEvent      OnHitTest,      RB_HITTEST
  VirtualEvent      OnShowBand,     RB_SHOWBAND
  VirtualEvent      OnMoveBand,     RB_MOVEBAND
  VirtualEvent      OnMinimize,     RB_MINIMIZEBAND
  VirtualEvent      OnMaximize,     RB_MAXIMIZEBAND
  VirtualEvent      OnSetWidth,     WM_USER + 44
  VirtualEvent      OnPushChevron,  RB_PUSHCHEVRON
  VirtualEvent      OnBeginDrag,    RB_BEGINDRAG
  VirtualEvent      OnDragMove,     RB_DRAGMOVE
  VirtualEvent      OnEndDrag,      RB_ENDDRAG
  VirtualEvent      OnSizeToRect,   RB_SIZETORECT
  VirtualEvent      OnGetBkColor,   RB_GETBKCOLOR
  VirtualEvent      OnSetBkColor,   RB_SETBKCOLOR
  VirtualEvent      OnGetTextColor, RB_GETTEXTCOLOR
  VirtualEvent      OnSetTextColor, RB_SETTEXTCOLOR

  Embed             Bands,          DataCollection      ;NEO_REBAR_BAND
  DefineVariable    hImages,        HIMAGELIST, 0
  DefineVariable    dClrBack,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrText,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dRows,          DWORD,      0
  DefineVariable    dBarSize,       DWORD,      0       ;Height of all rows
  DefineVariable    dSentSize,      DWORD,      0       ;Height of the last RBN_HEIGHTCHANGE
  DefineVariable    dDragBand,      DWORD,      -1      ;Band that the user holds
  DefineVariable    dDragMode,      DWORD,      0       ;1 = it was moved
  DefineVariable    sdDragX,        SDWORD,     0       ;Position inside of the band
  DefineVariable    DragStart,      POINT,      {}
  DefineVariable    dDropPart,      DWORD,      0       ;Its chevron is open
  DefineVariable    dTakeBreak,     DWORD,      FALSE   ;See MoveBand

  RedefineVariable  pClassName,     offset szNeoRebarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_REBAR_GRIP        equ   12                          ;Width of the gripper at 96 DPI
NEO_REBAR_GAP         equ   4
NEO_REBAR_SPACE       equ   2                           ;Above and below the child
NEO_REBAR_ROW         equ   22                          ;Smallest height of a row
NEO_REBAR_EMPTY       equ   4                           ;Height without bands
NEO_REBAR_CHEVRONSIZE equ   18
NEO_REBAR_SWAP        equ   20                          ;Distance to the far border of a neighbor

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.Arrange
; Purpose:    Place the child windows.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.Arrange, uses xbx xdi xsi
  local Rct:RECT, Info:NMREBARCHILDSIZE, dSize:DWORD
  local hDefer:XWORD, Old:RECT, dFlags:DWORD, dMoved:DWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov dSize, $32($OCall(xsi.PlaceBands, Rct.right))
  m2z dMoved
  mov hDefer, $invoke(BeginDeferWindowPos, [xsi].Bands.dCount)
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    mov xdi, $OCall(xsi.GetBand, ebx)
    assume xdi:ptr NEO_REBAR_BAND
    .if [xdi].hChild != 0
      .ifBitSet [xdi].dStyle, RBBS_HIDDEN
        invoke ShowWindow, [xdi].hChild, SW_HIDE
      .else
        mov Info.uBand, ebx
        m2m Info.wID, [xdi].dID, eax
        CloneRect Info.rcChild, [xdi].Child, xax
        CloneRect Info.rcBand, [xdi].Bounds, xax
        OCall xsi.SendNotify, addr Info, RBN_CHILDSIZE  ;The parent can change the place
        mov eax, Info.rcChild.left
        sub Info.rcChild.right, eax
        mov eax, Info.rcChild.top
        sub Info.rcChild.bottom, eax
        ;Nothing to do if it is at its place
        mov dFlags, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
        invoke GetWindowRect, [xdi].hChild, addr Old
        invoke MapWindowPoints, HWND_DESKTOP, [xsi].hWnd, addr Old, 2
        mov eax, Old.left
        sub Old.right, eax
        mov ecx, Old.top
        sub Old.bottom, ecx
        mov edx, Old.right
        .if eax == Info.rcChild.left && ecx == Info.rcChild.top && edx == Info.rcChild.right
          mov eax, Old.bottom
          .if eax == Info.rcChild.bottom
            or dFlags, SWP_NOMOVE or SWP_NOSIZE
          .endif
        .endif
        .ifBitClr dFlags, SWP_NOMOVE
          inc dMoved
        .endif
        .if hDefer != 0
          mov hDefer, $invoke(DeferWindowPos, hDefer, [xdi].hChild, 0, Info.rcChild.left, Info.rcChild.top, \
                                              Info.rcChild.right, Info.rcChild.bottom, dFlags)
        .else
          invoke SetWindowPos, [xdi].hChild, 0, Info.rcChild.left, Info.rcChild.top, \
                               Info.rcChild.right, Info.rcChild.bottom, dFlags
        .endif
      .endif
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw
  .if hDefer != 0
    invoke EndDeferWindowPos, hDefer
  .endif
  OCall xsi.Invalidate
  .if [xsi].dDragMode != 0 && dMoved != 0
    ;While a band is dragged the bar and its windows are painted at once, not one after the other
    invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_ALLCHILDREN
  .endif
  mov eax, dSize
  .if eax != [xsi].dSentSize
    mov [xsi].dSentSize, eax
    OCall xsi.SendNotify, NULL, RBN_HEIGHTCHANGE        ;The parent arranges its content
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoRebar.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov ebx, sdValue
  dec ebx
  .if dAction == NAX_INVOKE && ebx < [xsi].Bands.dCount
    OCall xsi.PushChevron, ebx, 0                       ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.Done, uses xsi
  SetObject xsi
  .while [xsi].Bands.dCount != 0
    OCall xsi.FreeBand, 0
  .endw
  OCall [xsi].Bands::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.DragBand
; Purpose:    Move the band that the user holds.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoRebar.DragBand, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local dOther:DWORD, sdMiddle:SDWORD

  SetObject xsi
  mov ebx, [xsi].dDragBand
  mov xdi, $OCall(xsi.GetBand, ebx)
  .if xdi == NULL
    ExitMethod
  .endif
  mov eax, sdY
  .if SDWORD ptr eax >= [xdi].NEO_REBAR_BAND.Bounds.top && \
      SDWORD ptr eax < [xdi].NEO_REBAR_BAND.Bounds.bottom
    ;Same row: change places with a neighbor or change the widths
    .ifBitClr [xsi].dStyle, RBS_FIXEDORDER
      .if ebx != 0
        lea eax, [ebx - 1]
        mov dOther, eax
        OCall xsi.GetBand, eax
        mov ecx, [xax].NEO_REBAR_BAND.dRow
        .if ecx == [xdi].NEO_REBAR_BAND.dRow && !([xax].NEO_REBAR_BAND.dStyle & RBBS_HIDDEN)
          mov ecx, [xax].NEO_REBAR_BAND.Bounds.left
          mov sdMiddle, ecx
          OCall xsi.Scale, NEO_REBAR_SWAP
          add eax, sdMiddle
          .if SDWORD ptr eax > sdX
            OCall xsi.KeepWidths
            mov [xsi].dTakeBreak, TRUE
            OCall xsi.MoveBand, ebx, dOther, FALSE
            m2m [xsi].dDragBand, dOther, eax
            OCall xsi.Align
            ExitMethod
          .endif
        .endif
      .endif
      lea eax, [ebx + 1]
      mov dOther, eax
      OCall xsi.GetBand, eax
      .if xax != NULL
        mov ecx, [xax].NEO_REBAR_BAND.dRow
        .if ecx == [xdi].NEO_REBAR_BAND.dRow && !([xax].NEO_REBAR_BAND.dStyle & RBBS_HIDDEN)
          mov ecx, [xax].NEO_REBAR_BAND.Bounds.right
          mov sdMiddle, ecx
          OCall xsi.Scale, NEO_REBAR_SWAP
          sub sdMiddle, eax
          mov eax, sdX
          .if SDWORD ptr eax > sdMiddle
            OCall xsi.KeepWidths
            OCall xsi.MoveBand, ebx, dOther, FALSE
            m2m [xsi].dDragBand, dOther, eax
            OCall xsi.Align
            ExitMethod
          .endif
        .endif
      .endif
    .endif
    mov eax, sdX
    sub eax, [xsi].sdDragX
    OCall xsi.SetLeft, ebx, eax
    OCall xsi.Align
  .elseif !([xsi].dStyle & RBS_FIXEDORDER)
    ;Another row: behind the bands on the left side of the mouse
    mov eax, sdY
    .if SDWORD ptr eax < 0 || SDWORD ptr eax >= [xsi].dBarSize
      ;A new row above or below, if the band isn't alone in the first or in the last one
      OCall xsi.IsAlone, ebx
      .if eax == FALSE
        mov eax, sdY
        .if SDWORD ptr eax < 0
          OCall xsi.GetBand, 0
          BitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_BREAK
          OCall xsi.MoveBand, ebx, 0, FALSE
          OCall xsi.GetBand, 1
          BitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_BREAK
          m2z [xsi].dDragBand
        .else
          mov eax, [xsi].Bands.dCount
          dec eax
          mov dOther, eax
          OCall xsi.MoveBand, ebx, dOther, TRUE
          m2m [xsi].dDragBand, dOther, eax
        .endif
        OCall xsi.Align
      .endif
    .else
      mov dOther, -1
      xor edi, edi
      .while edi < [xsi].Bands.dCount
        .if edi != ebx
          OCall xsi.GetBand, edi
          mov ecx, sdY
          .if SDWORD ptr ecx >= [xax].NEO_REBAR_BAND.Bounds.top && \
              SDWORD ptr ecx < [xax].NEO_REBAR_BAND.Bounds.bottom
            mov dOther, edi
          .endif
        .endif
        inc edi
      .endw
      .if dOther != -1
        ;Behind the last band of this row
        mov eax, dOther
        .if eax < ebx
          inc eax
        .endif
        mov dOther, eax
        OCall xsi.MoveBand, ebx, dOther, FALSE
        m2m [xsi].dDragBand, dOther, eax
        OCall xsi.GetBand, eax
        m2z [xax].NEO_REBAR_BAND.dWanted
        OCall xsi.Align
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.EndDrag
; Purpose:    Finish the movement of a band.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.EndDrag, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].dDragBand
  mov eax, [xsi].dDragMode
  mov [xsi].dDragBand, -1
  m2z [xsi].dDragMode
  .if ebx != -1 && eax != 0
    OCall xsi.KeepWidths
    OCall xsi.NotifyBand, RBN_ENDDRAG, ebx
    OCall xsi.SendNotify, NULL, RBN_LAYOUTCHANGED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.FreeBand
; Purpose:    Remove a band. The child window stays, it is hidden.
; Arguments:  Arg1: Index of the band.
; Return:     Nothing.

Method NeoRebar.FreeBand, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.GetBand, dIndex
  .if xax != NULL
    mov xbx, xax
    invoke StrDispose, [xbx].NEO_REBAR_BAND.pText
    .if [xbx].NEO_REBAR_BAND.hChild != 0
      invoke IsWindow, [xbx].NEO_REBAR_BAND.hChild
      .if eax != FALSE
        invoke ShowWindow, [xbx].NEO_REBAR_BAND.hChild, SW_HIDE
      .endif
    .endif
    OCall [xsi].Bands::DataCollection.DisposeAt, dIndex
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetAccess
; Purpose:    Describe the control or a band for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoRebar.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  m2m [xbx].dParts, [xsi].Bands.dCount, eax
  mov edi, [xbx].dPart
  .if edi == 0
    mov [xbx].dType, UIA_PaneControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_HORIZONTAL
  .else
    dec edi
    mov [xbx].dType, UIA_PaneControlTypeId
    OCall xsi.GetBand, edi
    .if xax != NULL
      CloneRect [xbx].Bounds, [xax].NEO_REBAR_BAND.Bounds, xcx
      .if [xax].NEO_REBAR_BAND.dStyle & RBBS_HIDDEN
        or [xbx].dFlags, NAF_OFFSCREEN
      .endif
      .if [xax].NEO_REBAR_BAND.dChevron != FALSE
        mov [xbx].dPatterns, NAP_INVOKE                 ;It opens the chevron
      .endif
      mov xdi, [xax].NEO_REBAR_BAND.pText
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetBand
; Purpose:    Return a band.
; Arguments:  Arg1: Index of the band.
; Return:     xax -> NEO_REBAR_BAND or NULL.

Method NeoRebar.GetBand,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  xor eax, eax
  .if edx < [xcx].Bands.dCount
    OCall [xcx].Bands::DataCollection.ItemAt, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetBarSize
; Purpose:    Compute the size of the bar.
; Arguments:  Arg1: -> POINT, in: space of the parent, out: size.
; Return:     Nothing.

Method NeoRebar.GetBarSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.PlaceBands, [xbx].POINT.x
  mov [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetHeader
; Purpose:    Return the width of gripper, image and text of a band.
; Arguments:  Arg1: -> NEO_REBAR_BAND.
; Return:     eax = Width in pixels.

Method NeoRebar.GetHeader, uses xbx xdi xsi, pBand:PNEO_REBAR_BAND
  local hDC:HDC, hPrevFont:HFONT, Rct:RECT, ImageSize:POINT

  SetObject xsi
  mov xbx, pBand
  assume xbx:ptr NEO_REBAR_BAND
  .if [xbx].dHeader != -1
    mov eax, [xbx].dHeader
    ExitMethod
  .endif
  mov edi, $32($OCall(xsi.Scale, NEO_REBAR_GAP))
  OCall xsi.HasGripper, xbx
  .if eax != FALSE
    OCall xsi.Scale, NEO_REBAR_GRIP
    mov edi, eax
  .endif
  .if [xbx].sdImage >= 0 && [xsi].hImages != 0
    OCall xsi.GetImageSize, [xsi].hImages, addr ImageSize
    add edi, ImageSize.x
    OCall xsi.Scale, NEO_REBAR_GAP
    add edi, eax
  .endif
  .if [xbx].pText != NULL && !([xbx].dStyle & RBBS_HIDETITLE)
    invoke MemZero, addr Rct, sizeof(RECT)
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke DrawText, hDC, [xbx].pText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
    add edi, Rct.right
    OCall xsi.Scale, NEO_REBAR_GAP
    add edi, eax
  .endif
  assume xbx:NOTHING
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetIdealSize
; Purpose:    Return the best size of the bar for its width.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoRebar.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local Rct:RECT

  SetObject xsi
  mov xbx, pSize
  invoke GetClientRect, [xsi].hWnd, addr Rct
  m2m [xbx].POINT.x, Rct.right, eax
  OCall xsi.PlaceBands, Rct.right
  mov [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.GetMinimum
; Purpose:    Return the smallest width of a band.
; Arguments:  Arg1: -> NEO_REBAR_BAND.
; Return:     eax = Width in pixels.

Method NeoRebar.GetMinimum, uses xbx xdi xsi, pBand:PNEO_REBAR_BAND
  SetObject xsi
  mov xbx, pBand
  mov edi, $32($OCall(xsi.GetHeader, xbx))
  add edi, [xbx].NEO_REBAR_BAND.dMinWidth
  OCall xsi.Scale, NEO_REBAR_GAP
  add eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.HasGripper
; Purpose:    Find out if a band can be moved with the mouse.
; Arguments:  Arg1: -> NEO_REBAR_BAND.
; Return:     eax = TRUE if it has a gripper.

Method NeoRebar.HasGripper,, pBand:PNEO_REBAR_BAND
  SetObject xcx
  mov xdx, pBand
  mov eax, [xdx].NEO_REBAR_BAND.dStyle
  .if eax & RBBS_GRIPPERALWAYS
    mov eax, TRUE
  .elseif (eax & (RBBS_NOGRIPPER or RBBS_FIXEDSIZE)) || [xcx].Bands.dCount < 2
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.IsAlone
; Purpose:    Find out if a band is the only one in its row and this is the last or the first row.
; Arguments:  Arg1: Index of the band.
; Return:     eax = TRUE if a new row makes no sense.

Method NeoRebar.IsAlone, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  mov xdi, $OCall(xsi.GetBand, dIndex)
  mov edi, [xdi].NEO_REBAR_BAND.dRow
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    .if ebx != dIndex
      OCall xsi.GetBand, ebx
      OCall xsi.IsInRow, xax, edi
      .if eax != FALSE
        xor eax, eax
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.IsHeader
; Purpose:    Find out if a position is on gripper, image or text of a band.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
; Return:     eax = TRUE if the band can be moved there.

Method NeoRebar.IsHeader, uses xdi xsi, dPart:DWORD, sdX:SDWORD
  SetObject xsi
  mov eax, dPart
  dec eax
  mov xdi, $OCall(xsi.GetBand, eax)
  .if xdi != NULL
    mov eax, [xdi].NEO_REBAR_BAND.Child.left
    .if SDWORD ptr eax > sdX
      OCall xsi.HasGripper, xdi
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.IsInRow
; Purpose:    Find out if a band is visible in a row.
; Arguments:  Arg1: -> NEO_REBAR_BAND.
;             Arg2: Row.
; Return:     eax = TRUE if it is there.

Method NeoRebar.IsInRow,, pBand:PNEO_REBAR_BAND, dRow:DWORD
  mov xdx, pBand
  xor eax, eax
  mov ecx, dRow
  .if ecx == [xdx].NEO_REBAR_BAND.dRow && !([xdx].NEO_REBAR_BAND.dStyle & RBBS_HIDDEN)
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.KeepWidths
; Purpose:    The present widths are the wanted ones.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.KeepWidths, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    OCall xsi.GetBand, ebx
    .ifBitClr [xax].NEO_REBAR_BAND.dStyle, RBBS_HIDDEN
      m2m [xax].NEO_REBAR_BAND.dWanted, [xax].NEO_REBAR_BAND.sdWidth, ecx
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.MeasureRow
; Purpose:    Return the height of a row.
; Arguments:  Arg1: Row.
; Return:     eax = Height in pixels.

Method NeoRebar.MeasureRow, uses xbx xdi xsi, dRow:DWORD
  SetObject xsi
  mov edi, $32($OCall(xsi.Scale, NEO_REBAR_ROW))
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    OCall xsi.GetBand, ebx
    mov ecx, [xax].NEO_REBAR_BAND.dRow
    .if ecx == dRow && !([xax].NEO_REBAR_BAND.dStyle & RBBS_HIDDEN)
      mov ecx, [xax].NEO_REBAR_BAND.dMinHeight
      .ifBitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_VARIABLEHEIGHT
        uMax ecx, [xax].NEO_REBAR_BAND.dHeight, ecx
      .endif
      uMax edi, ecx, edi
    .endif
    inc ebx
  .endw
  OCall xsi.Scale, NEO_REBAR_SPACE
  lea eax, [edi + 2*eax]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.MoveBand
; Purpose:    Move a band to another place. The row that it leaves stays as it is.
; Arguments:  Arg1: Index of the band.
;             Arg2: New index.
;             Arg3: TRUE = it starts a new row.
; Return:     Nothing.

Method NeoRebar.MoveBand, uses xbx xdi xsi, dFrom:DWORD, dTo:DWORD, dBreak:DWORD
  SetObject xsi
  mov xbx, $OCall(xsi.GetBand, dFrom)
  .if xbx != NULL
    .ifBitSet [xbx].NEO_REBAR_BAND.dStyle, RBBS_BREAK
      ;The next band is the first one of the row now
      mov eax, dFrom
      inc eax
      OCall xsi.GetBand, eax
      .if xax != NULL
        BitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_BREAK
      .endif
    .endif
    BitClr [xbx].NEO_REBAR_BAND.dStyle, RBBS_BREAK
    OCall [xsi].Bands::DataCollection.DeleteAt, dFrom
    uMin dTo, [xsi].Bands.dCount, edi
    .if dBreak != FALSE
      BitSet [xbx].NEO_REBAR_BAND.dStyle, RBBS_BREAK
    .else
      OCall xsi.GetBand, edi
      .if xax != NULL
        .ifBitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_BREAK
          .if [xsi].dTakeBreak != FALSE                 ;Before the first band of a row
            BitClr [xax].NEO_REBAR_BAND.dStyle, RBBS_BREAK
            BitSet [xbx].NEO_REBAR_BAND.dStyle, RBBS_BREAK
          .endif
        .endif
      .endif
    .endif
    m2z [xsi].dTakeBreak
    OCall [xsi].Bands::DataCollection.InsertAt, edi, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.NotifyBand
; Purpose:    Send WM_NOTIFY with NMREBAR to the parent.
; Arguments:  Arg1: RBN_xxx.
;             Arg2: Index of the band.
; Return:     eax = Result of the parent.

Method NeoRebar.NotifyBand, uses xsi, dCode:DWORD, dIndex:DWORD
  local Info:NMREBAR

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMREBAR)
  m2m Info.uBand, dIndex, eax
  OCall xsi.GetBand, dIndex
  .if xax != NULL
    mov Info.dwMask, RBNM_ID or RBNM_STYLE or RBNM_LPARAM
    m2m Info.fStyle, [xax].NEO_REBAR_BAND.dStyle, ecx
    m2m Info.wID, [xax].NEO_REBAR_BAND.dID, ecx
    m2m Info.lParam, [xax].NEO_REBAR_BAND.lParam, xcx
  .endif
  OCall xsi.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnBandCount
; Purpose:    Event procedure for RB_GETBANDCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of bands.

Method NeoRebar.OnBandCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Bands.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnBarHeight
; Purpose:    Event procedure for RB_GETBARHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoRebar.OnBarHeight,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dBarSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnBeginDrag
; Purpose:    Event procedure for RB_BEGINDRAG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnBeginDrag, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    m2m [xsi].dDragBand, DWORD ptr wParam, ecx
    mov [xsi].dDragMode, 1
    m2z [xsi].sdDragX
    OCall xsi.NotifyBand, RBN_BEGINDRAG, DWORD ptr wParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Bands::DataCollection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE      ;Tab reaches the child windows
  or eax, WS_EX_CONTROLPARENT
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE, xax
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE        ;It doesn't paint behind them
  or eax, WS_CLIPCHILDREN
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnDeleteBand
; Purpose:    Event procedure for RB_DELETEBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnDeleteBand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    OCall xsi.NotifyBand, RBN_DELETINGBAND, DWORD ptr wParam
    OCall xsi.FreeBand, DWORD ptr wParam
    OCall xsi.Align
    OCall xsi.NotifyBand, RBN_DELETEDBAND, -1
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnDragMove
; Purpose:    Event procedure for RB_DRAGMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnDragMove,, wParam:WPARAM, lParam:LPARAM
  local sdX:SDWORD, sdY:SDWORD

  SetObject xcx
  movsx eax, lParam.DOUBLEWORD.LoWrd
  movsx edx, lParam.DOUBLEWORD.HiWrd
  mov sdX, eax
  mov sdY, edx
  .if [xcx].dDragBand != -1
    OCall xcx.DragBand, sdX, sdY
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnEndDrag
; Purpose:    Event procedure for RB_ENDDRAG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnEndDrag,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.EndDrag
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetBand
; Purpose:    Event procedure for RB_GETBANDINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnGetBand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.GetBand, DWORD ptr wParam)
  .if xbx != NULL
    mov xdi, lParam
    assume xbx:ptr NEO_REBAR_BAND, xdi:ptr REBARBANDINFO
    .if [xdi].fMask & RBBIM_STYLE
      m2m [xdi].fStyle, [xbx].dStyle, eax
    .endif
    .if [xdi].fMask & RBBIM_COLORS
      m2m [xdi].clrFore, [xbx].dClrFore, eax
      m2m [xdi].clrBack, [xbx].dClrBack, eax
    .endif
    .if ([xdi].fMask & RBBIM_TEXT) && [xdi].lpText != NULL && [xdi].cch != 0
      mov xax, [xdi].lpText
      mov CHR ptr [xax], 0
      .if [xbx].pText != NULL
        mov eax, [xdi].cch
        dec eax
        mov dLength, eax
        invoke StrCCopy, [xdi].lpText, [xbx].pText, dLength
      .endif
    .endif
    .if [xdi].fMask & RBBIM_IMAGE
      m2m [xdi].iImage, [xbx].sdImage, eax
    .endif
    .if [xdi].fMask & RBBIM_CHILD
      m2m [xdi].hwndChild, [xbx].hChild, xax
    .endif
    .if [xdi].fMask & RBBIM_CHILDSIZE
      m2m [xdi].cxMinChild, [xbx].dMinWidth, eax
      m2m [xdi].cyMinChild, [xbx].dMinHeight, eax
      .ifBitSet [xbx].dStyle, RBBS_VARIABLEHEIGHT
        m2m [xdi].cyChild, [xbx].dHeight, eax
        m2m [xdi].cyMaxChild, [xbx].dMaxHeight, eax
        m2m [xdi].cyIntegral, [xbx].dIntegral, eax
      .endif
    .endif
    .if [xdi].fMask & RBBIM_SIZE
      mov eax, [xbx].sdWidth
      .if eax == 0
        mov eax, [xbx].dWanted
      .endif
      mov [xdi].cx_, eax
    .endif
    .if [xdi].fMask & RBBIM_ID
      m2m [xdi].wID, [xbx].dID, eax
    .endif
    .if [xdi].fMask & RBBIM_IDEALSIZE
      m2m [xdi].cxIdeal, [xbx].dIdeal, eax
    .endif
    .if [xdi].fMask & RBBIM_LPARAM
      m2m [xdi].lParam, [xbx].lParam, xax
    .endif
    .if [xdi].fMask & RBBIM_HEADERSIZE
      OCall xsi.GetHeader, xbx
      mov [xdi].cxHeader, eax
    .endif
    .if [xdi].fMask & 1000h                             ;RBBIM_CHEVRONLOCATION
      CloneRect [xdi].rcChevronLocation, [xbx].Bounds, xax
      m2m [xdi].rcChevronLocation.left, [xbx].Child.right, eax
    .endif
    .if [xdi].fMask & 2000h                             ;RBBIM_CHEVRONSTATE
      mov ecx, 8000h                                    ;STATE_SYSTEM_INVISIBLE
      .if [xbx].dChevron != FALSE
        xor ecx, ecx
      .endif
      mov [xdi].uChevronState, ecx
    .endif
    assume xbx:NOTHING, xdi:NOTHING
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetBarInfo
; Purpose:    Event procedure for RB_GETBARINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoRebar.OnGetBarInfo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  .if [xdx].REBARINFO.fMask & RBIM_IMAGELIST
    m2m [xdx].REBARINFO.himl, [xcx].hImages, xax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetBkColor
; Purpose:    Event procedure for RB_GETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoRebar.OnGetBkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrBack
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetBorders
; Purpose:    Event procedure for RB_GETBANDBORDERS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnGetBorders, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    OCall xsi.GetHeader, xax
    mov [xbx].RECT.left, eax
    OCall xsi.Scale, NEO_REBAR_GAP
    mov [xbx].RECT.right, eax
    OCall xsi.Scale, NEO_REBAR_SPACE
    mov [xbx].RECT.top, eax
    mov [xbx].RECT.bottom, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetRect
; Purpose:    Event procedure for RB_GETRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnGetRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    CloneRect RECT ptr [xbx], [xax].NEO_REBAR_BAND.Bounds, xcx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnGetTextColor
; Purpose:    Event procedure for RB_GETTEXTCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoRebar.OnGetTextColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnHitTest
; Purpose:    Event procedure for RB_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoRebar.OnHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdGrip:SDWORD

  SetObject xsi
  mov xbx, lParam
  OCall xsi.PartAt, [xbx].RBHITTESTINFO.pt.x, [xbx].RBHITTESTINFO.pt.y
  mov [xbx].RBHITTESTINFO.flags, RBHT_NOWHERE
  .if eax != 0
    mov edi, eax
    and edi, 0FFFFh
    dec edi
    .if eax & NEO_REBAR_CHEVRON
      mov [xbx].RBHITTESTINFO.flags, RBHT_CHEVRON
    .else
      mov [xbx].RBHITTESTINFO.flags, RBHT_CLIENT
      OCall xsi.IsHeader, eax, [xbx].RBHITTESTINFO.pt.x
      .if eax != FALSE
        mov [xbx].RBHITTESTINFO.flags, RBHT_CAPTION
        OCall xsi.Scale, NEO_REBAR_GRIP
        mov sdGrip, eax
        OCall xsi.GetBand, edi
        mov ecx, [xax].NEO_REBAR_BAND.Bounds.left
        add ecx, sdGrip
        .if SDWORD ptr ecx > [xbx].RBHITTESTINFO.pt.x
          mov [xbx].RBHITTESTINFO.flags, RBHT_GRABBER
        .endif
      .endif
    .endif
    mov eax, edi
  .else
    mov eax, -1
  .endif
  mov [xbx].RBHITTESTINFO.iBand, eax
  if TARGET_BITNESS eq 64
    cdqe
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnIdToIndex
; Purpose:    Event procedure for RB_IDTOINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoRebar.OnIdToIndex, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    OCall xsi.GetBand, ebx
    mov ecx, [xax].NEO_REBAR_BAND.dID
    .if ecx == DWORD ptr wParam
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov xax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnInsertBand
; Purpose:    Event procedure for RB_INSERTBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnInsertBand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MemAlloc sizeof(NEO_REBAR_BAND), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    mov [xbx].NEO_REBAR_BAND.sdImage, -1
    mov [xbx].NEO_REBAR_BAND.dHeader, -1
    mov [xbx].NEO_REBAR_BAND.dClrFore, NEO_CLR_DEFAULT
    mov [xbx].NEO_REBAR_BAND.dClrBack, NEO_CLR_DEFAULT
    OCall xsi.PutBand, xbx, lParam
    mov eax, DWORD ptr wParam
    uMin eax, [xsi].Bands.dCount, edi
    OCall [xsi].Bands::DataCollection.InsertAt, edi, xbx
    OCall xsi.Align
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnMaximize
; Purpose:    Event procedure for RB_MAXIMIZEBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnMaximize,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Resize, DWORD ptr wParam, TRUE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnMinimize
; Purpose:    Event procedure for RB_MINIMIZEBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnMinimize,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Resize, DWORD ptr wParam, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnMoveBand
; Purpose:    Event procedure for RB_MOVEBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnMoveBand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  mov ecx, DWORD ptr lParam
  .if eax < [xsi].Bands.dCount && ecx < [xsi].Bands.dCount
    mov edx, eax
    OCall xsi.MoveBand, edx, DWORD ptr lParam, FALSE
    OCall xsi.Align
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnPushChevron
; Purpose:    Event procedure for RB_PUSHCHEVRON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRebar.OnPushChevron,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.PushChevron, DWORD ptr wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnRowCount
; Purpose:    Event procedure for RB_GETROWCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoRebar.OnRowCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dRows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnRowHeight
; Purpose:    Event procedure for RB_GETROWHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height of the row of a band.

Method NeoRebar.OnRowHeight,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetBand, DWORD ptr wParam
  .if xax != NULL
    mov ecx, [xax].NEO_REBAR_BAND.Bounds.bottom
    sub ecx, [xax].NEO_REBAR_BAND.Bounds.top
    mov eax, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetBand
; Purpose:    Event procedure for RB_SETBANDINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnSetBand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    OCall xsi.PutBand, xax, lParam
    OCall xsi.Align
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetBarInfo
; Purpose:    Event procedure for RB_SETBARINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoRebar.OnSetBarInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdx, lParam
  .if [xdx].REBARINFO.fMask & RBIM_IMAGELIST
    m2m [xsi].hImages, [xdx].REBARINFO.himl, xax
    OCall xsi.Align
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetBkColor
; Purpose:    Event procedure for RB_SETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoRebar.OnSetBkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrBack
  m2m [xsi].dClrBack, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoRebar.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hWnd && lParam.DOUBLEWORD.LoWrd == HTCLIENT
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax != 0 && !(eax & NEO_REBAR_CHEVRON)
      OCall xsi.IsHeader, eax, Pnt.x
      .if eax != FALSE
        invoke LoadCursor, 0, IDC_SIZEWE
        invoke SetCursor, xax
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetTextColor
; Purpose:    Event procedure for RB_SETTEXTCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoRebar.OnSetTextColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrText
  m2m [xsi].dClrText, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSetWidth
; Purpose:    Event procedure for RB_SETBANDWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnSetWidth, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    m2m [xax].NEO_REBAR_BAND.dWanted, DWORD ptr lParam, ecx
    OCall xsi.Align
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnShowBand
; Purpose:    Event procedure for RB_SHOWBAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoRebar.OnShowBand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetBand, DWORD ptr wParam
  .if xax != NULL
    .if DWORD ptr lParam != FALSE
      BitClr [xax].NEO_REBAR_BAND.dStyle, RBBS_HIDDEN
    .else
      BitSet [xax].NEO_REBAR_BAND.dStyle, RBBS_HIDDEN
    .endif
    OCall xsi.Align
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.OnSizeToRect
; Purpose:    Event procedure for RB_SIZETORECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoRebar.OnSizeToRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  mov xbx, lParam
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov ecx, [xbx].RECT.bottom
  sub ecx, [xbx].RECT.top
  mov sdX, eax
  mov sdY, ecx
  invoke SetWindowPos, [xsi].hWnd, 0, [xbx].RECT.left, [xbx].RECT.top, sdX, sdY, \
                       SWP_NOZORDER or SWP_NOACTIVATE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoRebar.Paint, uses xbx xdi xsi, pRect:PRECT
  local hPrevFont:HFONT, Rct:RECT, sdPixel:SDWORD, dClr:COLORREF

  SetObject xsi
  mov xbx, pRect
  .if [xsi].dClrBack != NEO_CLR_DEFAULT && [xsi].dClrBack != CLR_NONE
    OCall xsi.FillBox, xbx, 0, [xsi].dClrBack
  .endif
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov dClr, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
  .ifBitClr [xsi].dStyle, CCS_NODIVIDER
    CloneRect Rct, RECT ptr [xbx], xax
    mov eax, Rct.bottom
    sub eax, sdPixel
    mov Rct.top, eax
    OCall xsi.FillBox, addr Rct, 0, dClr
  .endif
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor edi, edi
  .while edi < [xsi].Bands.dCount
    mov xbx, $OCall(xsi.GetBand, edi)
    .ifBitClr [xbx].NEO_REBAR_BAND.dStyle, RBBS_HIDDEN
      .ifBitSet [xsi].dStyle, RBS_BANDBORDERS
        invoke GdiFlush
        CloneRect Rct, [xbx].NEO_REBAR_BAND.Bounds, xax
        .if Rct.top != 0                                ;Line above the row
          mov eax, Rct.top
          add eax, sdPixel
          mov Rct.bottom, eax
          OCall xsi.FillBox, addr Rct, 0, dClr
          m2m Rct.bottom, [xbx].NEO_REBAR_BAND.Bounds.bottom, eax
        .endif
        .if Rct.left != 0
          mov eax, Rct.left
          add eax, sdPixel
          mov Rct.right, eax
          OCall xsi.FillBox, addr Rct, 0, dClr
        .endif
      .endif
      OCall xsi.PaintBand, edi
    .endif
    inc edi
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PaintBand
; Purpose:    Paint gripper, image, text and chevron of a band.
; Arguments:  Arg1: Index of the band.
; Return:     Nothing.

Method NeoRebar.PaintBand, uses xbx xdi xsi, dIndex:DWORD
  local Rct:RECT, Box:RECT, dClr:COLORREF, ImageSize:POINT, sdX:SDWORD, sdDot:SDWORD
  local dFace:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.GetBand, dIndex)
  assume xbx:ptr NEO_REBAR_BAND
  CloneRect Rct, [xbx].Bounds, xax
  invoke GdiFlush
  .if [xbx].dClrBack != NEO_CLR_DEFAULT && [xbx].dClrBack != CLR_NONE
    OCall xsi.FillBox, addr Rct, 0, [xbx].dClrBack
  .endif
  mov eax, Rct.left
  mov sdX, eax
  OCall xsi.HasGripper, xbx
  .if eax != FALSE
    ;A column of dots. The accent color shows which band is under the mouse
    mov ecx, NTC_BORDER
    mov eax, dIndex
    .if eax == [xsi].dDragBand && [xsi].dDragMode != 0
      mov ecx, NTC_ACCENT
    .else
      inc eax
      .if eax == [xsi].dHotPart
        mov ecx, NTC_TEXT
      .endif
    .endif
    mov eax, ecx
    mov dClr, $32($OCall(xsi.GetColor, eax))
    mov sdDot, $32($OCall(xsi.Scale, 2))
    mov eax, Rct.left
    mov ecx, sdDot
    shl ecx, 1
    add eax, ecx
    mov Box.left, eax
    add eax, sdDot
    mov Box.right, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sar eax, 1
    mov ecx, sdDot
    imul ecx, ecx, 5
    sub eax, ecx
    mov Box.top, eax
    mov edi, 5
    .while edi != 0
      mov eax, Box.top
      add eax, sdDot
      mov Box.bottom, eax
      OCall xsi.FillBox, addr Box, 0, dClr
      mov eax, sdDot
      shl eax, 1
      add Box.top, eax
      dec edi
    .endw
    OCall xsi.Scale, NEO_REBAR_GRIP
    add sdX, eax
  .else
    OCall xsi.Scale, NEO_REBAR_GAP
    add sdX, eax
  .endif

  .if [xbx].sdImage >= 0 && [xsi].hImages != 0
    OCall xsi.GetImageSize, [xsi].hImages, addr ImageSize
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, ImageSize.y
    sar eax, 1
    mov edi, eax
    OCall xsi.PaintImage, [xsi].hImages, [xbx].sdImage, sdX, edi, FALSE
    OCall xsi.Scale, NEO_REBAR_GAP
    add eax, ImageSize.x
    add sdX, eax
  .endif

  .if [xbx].pText != NULL && !([xbx].dStyle & RBBS_HIDETITLE)
    mov eax, [xbx].dClrFore
    .if eax == NEO_CLR_DEFAULT || eax == CLR_NONE
      mov eax, [xsi].dClrText
      .if eax == NEO_CLR_DEFAULT || eax == CLR_NONE
        OCall xsi.GetColor, NTC_TEXT
      .endif
    .endif
    mov dClr, eax
    invoke SetTextColor, [xsi].Canvas.hDC, dClr
    CloneRect Box, Rct, xax
    m2m Box.left, sdX, eax
    .if [xbx].hChild != 0
      m2m Box.right, [xbx].Child.left, eax
    .endif
    invoke DrawText, [xsi].Canvas.hDC, [xbx].pText, -1, addr Box, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX
    invoke GdiFlush
  .endif

  .if [xbx].dChevron != FALSE
    CloneRect Box, Rct, xax
    m2m Box.left, [xbx].Child.right, eax
    mov edi, $32($OCall(xsi.Scale, 2))
    add Box.top, edi
    sub Box.bottom, edi
    mov dFace, -1
    mov dClr, NTC_TEXT
    mov eax, dIndex
    inc eax
    mov ecx, eax
    or ecx, NEO_REBAR_CHEVRON
    .if eax == [xsi].dDropPart || (ecx == [xsi].dPressedPart && ecx == [xsi].dHotPart)
      mov dFace, NTC_FACE_PRESSED
      mov dClr, NTC_TEXT_PRESSED
    .elseif ecx == [xsi].dHotPart
      mov dFace, NTC_FACE_HOT
      mov dClr, NTC_TEXT_HOT
    .endif
    .if dFace != -1
      mov dFace, $32($OCall(xsi.GetColor, dFace))
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
      OCall xsi.FillBox, addr Box, edi, dFace
    .endif
    mov dClr, $32($OCall(xsi.GetColor, dClr))
    mov edi, $32($OCall(xsi.Scale, 2))
    sub Box.left, edi
    sub Box.right, edi
    OCall xsi.DrawArrow, addr Box, NEO_ARROW_RIGHT, dClr
    shl edi, 1
    add Box.left, edi
    add Box.right, edi
    OCall xsi.DrawArrow, addr Box, NEO_ARROW_RIGHT, dClr
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoRebar.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    mov xdi, $OCall(xsi.GetBand, ebx)
    mov ecx, sdX
    mov edx, sdY
    assume xdi:ptr NEO_REBAR_BAND
    .if SDWORD ptr ecx >= [xdi].Bounds.left && SDWORD ptr ecx < [xdi].Bounds.right && \
        SDWORD ptr edx >= [xdi].Bounds.top && SDWORD ptr edx < [xdi].Bounds.bottom
      lea eax, [ebx + 1]
      .if [xdi].dChevron != FALSE && SDWORD ptr ecx >= [xdi].Child.right
        or eax, NEO_REBAR_CHEVRON
      .endif
      ExitMethod
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PartCancel
; Purpose:    The mouse capture was lost.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.PartCancel, uses xsi
  SetObject xsi
  OCall xsi.EndDrag
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PartDrag
; Purpose:    The mouse was moved with the pressed button.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoRebar.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  local sdLimit:SDWORD

  SetObject xsi
  .if [xsi].dDragBand != -1
    .if [xsi].dDragMode == 0
      mov sdLimit, $32($OCall(xsi.Scale, 4))
      mov eax, sdX
      sub eax, [xsi].DragStart.x
      cdq
      xor eax, edx
      sub eax, edx
      mov ecx, eax
      mov eax, sdY
      sub eax, [xsi].DragStart.y
      cdq
      xor eax, edx
      sub eax, edx
      .if SDWORD ptr eax > sdLimit || SDWORD ptr ecx > sdLimit
        OCall xsi.NotifyBand, RBN_BEGINDRAG, [xsi].dDragBand
        .if eax == FALSE
          mov [xsi].dDragMode, 1
        .else
          mov [xsi].dDragBand, -1
        .endif
      .endif
    .endif
    .if [xsi].dDragMode != 0
      OCall xsi.DragBand, sdX, sdY
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PartPress
; Purpose:    The mouse button was pressed on a part.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoRebar.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov [xsi].dDragBand, -1
  m2z [xsi].dDragMode
  .ifBitClr dPart, NEO_REBAR_CHEVRON
    OCall xsi.IsHeader, dPart, sdX
    .if eax != FALSE
      mov ebx, dPart
      dec ebx
      mov [xsi].dDragBand, ebx
      OCall xsi.GetBand, ebx
      mov ecx, sdX
      sub ecx, [xax].NEO_REBAR_BAND.Bounds.left
      mov [xsi].sdDragX, ecx
      m2m [xsi].DragStart.x, sdX, eax
      m2m [xsi].DragStart.y, sdY, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoRebar.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local dMoved:DWORD, dDouble:DWORD

  SetObject xsi
  mov ebx, dPart
  and ebx, 0FFFFh
  dec ebx
  .ifBitSet dPart, NEO_REBAR_CHEVRON
    .if dInside != FALSE
      OCall xsi.PushChevron, ebx, 0                     ;Last call, it can destroy the object
    .endif
  .else
    m2m dMoved, [xsi].dDragMode, eax
    mov edi, [xsi].dDragBand
    OCall xsi.EndDrag
    .if dMoved == 0 && edi != -1 && dInside != FALSE
      ;A click changes between a small and a large band
      mov dDouble, $32($OCall(xsi.IsDoubleClick, dPart))
      .if !([xsi].dStyle & RBS_DBLCLKTOGGLE) || dDouble != FALSE
        mov xdi, $OCall(xsi.GetBand, ebx)
        OCall xsi.GetMinimum, xdi
        xor ecx, ecx
        .if eax == [xdi].NEO_REBAR_BAND.sdWidth
          inc ecx
        .endif
        mov eax, ecx
        mov edi, eax
        OCall xsi.Resize, ebx, edi
        OCall xsi.SendNotify, NULL, RBN_LAYOUTCHANGED
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PlaceBands
; Purpose:    Compute the places of the bands.
; Arguments:  Arg1: Width of the bar in pixels.
; Return:     eax = Height of the bar.

Method NeoRebar.PlaceBands, uses xbx xdi xsi, dBarWidth:DWORD
  local dRow:DWORD, dUsed:DWORD, dHighest:DWORD, sdY:SDWORD, dFirst:DWORD, dMin:DWORD, dRowHeight:DWORD

  SetObject xsi
  ;Rows
  m2z dRow
  m2z dUsed
  mov dFirst, TRUE
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    mov xdi, $OCall(xsi.GetBand, ebx)
    assume xdi:ptr NEO_REBAR_BAND
    invoke MemZero, addr [xdi].Bounds, sizeof(RECT)
    invoke MemZero, addr [xdi].Child, sizeof(RECT)
    m2z [xdi].dChevron
    m2z [xdi].sdWidth
    .ifBitClr [xdi].dStyle, RBBS_HIDDEN
      mov dMin, $32($OCall(xsi.GetMinimum, xdi))
      add eax, dUsed
      .if dFirst == FALSE && (([xdi].dStyle & RBBS_BREAK) || eax > dBarWidth)
        inc dRow
        m2z dUsed
      .endif
      m2z dFirst
      m2m [xdi].dRow, dRow, eax
      mov eax, dMin
      add dUsed, eax
      .ifBitClr [xdi].dStyle, RBBS_FIXEDSIZE
        uMax eax, [xdi].dWanted, eax
      .else
        uMax eax, [xdi].dWanted, eax
      .endif
      mov [xdi].sdWidth, eax
    .endif
    assume xdi:NOTHING
    inc ebx
  .endw
  mov eax, dRow
  .if dFirst == FALSE
    inc eax
  .endif
  mov [xsi].dRows, eax

  ;Heights
  m2z dHighest
  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= [xsi].dRows
    OCall xsi.MeasureRow, dRow
    uMax eax, dHighest, eax
    mov dHighest, eax
    inc dRow
  .endw

  ;Places
  m2z sdY
  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= [xsi].dRows
    OCall xsi.MeasureRow, dRow
    .ifBitClr [xsi].dStyle, RBS_VARHEIGHT
      mov eax, dHighest
    .endif
    mov dRowHeight, eax
    OCall xsi.PlaceRow, dRow, dBarWidth, sdY, dRowHeight
    mov eax, dRowHeight
    add sdY, eax
    inc dRow
  .endw
  mov eax, sdY
  .if eax == 0
    OCall xsi.Scale, NEO_REBAR_EMPTY
  .endif
  mov [xsi].dBarSize, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PlaceRow
; Purpose:    Compute the places of the bands of a row.
; Arguments:  Arg1: Row.
;             Arg2: Width of the bar.
;             Arg3: Y position of the row.
;             Arg4: Height of the row.
; Return:     Nothing.

Method NeoRebar.PlaceRow, uses xbx xdi xsi, dRow:DWORD, dBarWidth:DWORD, sdY:SDWORD, dRowHeight:DWORD
  local sdRest:SDWORD, sdX:SDWORD, dLast:DWORD, sdHeight:SDWORD, dGap:DWORD

  SetObject xsi
  ;Rest of the width
  m2m sdRest, dBarWidth, eax
  mov dLast, -1
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    mov xdi, $OCall(xsi.GetBand, ebx)
    OCall xsi.IsInRow, xdi, dRow
    .if eax != FALSE
      mov eax, [xdi].NEO_REBAR_BAND.sdWidth
      sub sdRest, eax
      .if !([xdi].NEO_REBAR_BAND.dStyle & RBBS_FIXEDSIZE) || dLast == -1
        mov dLast, ebx
      .endif
    .endif
    inc ebx
  .endw
  .if sdRest > 0                                        ;The last band gets it
    .if dLast != -1
      OCall xsi.GetBand, dLast
      mov ecx, sdRest
      add [xax].NEO_REBAR_BAND.sdWidth, ecx
    .endif
  .else
    ;The bands on the right side get smaller first
    mov ebx, [xsi].Bands.dCount
    .while ebx != 0 && sdRest < 0
      dec ebx
      mov xdi, $OCall(xsi.GetBand, ebx)
      OCall xsi.IsInRow, xdi, dRow
      .if eax != FALSE
        OCall xsi.GetMinimum, xdi
        sub eax, [xdi].NEO_REBAR_BAND.sdWidth           ;Negative: space that it can give
        sMax eax, sdRest, eax
        .if SDWORD ptr eax < 0
          add [xdi].NEO_REBAR_BAND.sdWidth, eax
          sub sdRest, eax
        .endif
      .endif
    .endw
  .endif

  mov dGap, $32($OCall(xsi.Scale, NEO_REBAR_GAP))
  m2z sdX
  xor ebx, ebx
  .while ebx < [xsi].Bands.dCount
    mov xdi, $OCall(xsi.GetBand, ebx)
    OCall xsi.IsInRow, xdi, dRow
    .if eax != FALSE
      assume xdi:ptr NEO_REBAR_BAND
      mov eax, sdX
      mov [xdi].Bounds.left, eax
      add eax, [xdi].sdWidth
      mov [xdi].Bounds.right, eax
      mov sdX, eax
      mov eax, sdY
      mov [xdi].Bounds.top, eax
      add eax, dRowHeight
      mov [xdi].Bounds.bottom, eax

      ;Child window
      OCall xsi.GetHeader, xdi
      add eax, [xdi].Bounds.left
      mov [xdi].Child.left, eax
      mov ecx, [xdi].Bounds.right
      sub ecx, dGap
      sub ecx, eax                                      ;Space for the child
      .if ([xdi].dStyle & RBBS_USECHEVRON) && SDWORD ptr ecx < [xdi].dIdeal
        mov [xdi].dChevron, TRUE
        mov ecx, [xdi].Bounds.right
        mov [xdi].Child.right, ecx
        OCall xsi.Scale, NEO_REBAR_CHEVRONSIZE
        sub [xdi].Child.right, eax
      .else
        mov ecx, [xdi].Bounds.right
        sub ecx, dGap
        mov [xdi].Child.right, ecx
      .endif
      sMax [xdi].Child.right, [xdi].Child.left, eax
      mov [xdi].Child.right, eax
      mov ecx, [xdi].dMinHeight
      .ifBitSet [xdi].dStyle, RBBS_VARIABLEHEIGHT
        uMax ecx, [xdi].dHeight, ecx
        mov eax, dRowHeight
        sub eax, dGap
        .if [xdi].dMaxHeight != 0
          uMin eax, [xdi].dMaxHeight, eax
        .endif
        uMax ecx, eax, ecx
      .endif
      mov sdHeight, ecx
      mov eax, [xdi].Bounds.top
      .ifBitClr [xdi].dStyle, RBBS_TOPALIGN
        add eax, [xdi].Bounds.bottom
        sub eax, sdHeight
        sar eax, 1
      .endif
      mov [xdi].Child.top, eax
      add eax, sdHeight
      mov [xdi].Child.bottom, eax
      assume xdi:NOTHING
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PushChevron
; Purpose:    Tell the parent to show the hidden part of a band.
; Arguments:  Arg1: Index of the band.
;             Arg2: Value for the parent.
; Return:     Nothing.

Method NeoRebar.PushChevron, uses xbx xdi xsi, dIndex:DWORD, lParamNM:LPARAM
  local Info:NMREBARCHEVRON

  SetObject xsi
  mov xbx, $OCall(xsi.GetBand, dIndex)
  .if xbx != NULL
    mov xdi, [xsi].hWnd
    m2m Info.uBand, dIndex, eax
    m2m Info.wID, [xbx].NEO_REBAR_BAND.dID, eax
    m2m Info.lParam, [xbx].NEO_REBAR_BAND.lParam, xax
    m2m Info.lParamNM, lParamNM, xax
    CloneRect Info.rc, [xbx].NEO_REBAR_BAND.Bounds, xax
    m2m Info.rc.left, [xbx].NEO_REBAR_BAND.Child.right, eax
    mov eax, dIndex
    inc eax
    mov [xsi].dDropPart, eax
    invoke RedrawWindow, xdi, NULL, NULL, RDW_INVALIDATE or RDW_UPDATENOW
    OCall xsi.SendNotify, addr Info, RBN_CHEVRONPUSHED
    invoke IsWindow, xdi
    .if eax != FALSE
      m2z [xsi].dDropPart
      OCall xsi.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.PutBand
; Purpose:    Copy the values of a REBARBANDINFO to a band.
; Arguments:  Arg1: -> NEO_REBAR_BAND.
;             Arg2: -> REBARBANDINFO.
; Return:     Nothing.

Method NeoRebar.PutBand, uses xbx xdi xsi, pBand:PNEO_REBAR_BAND, pInfo:POINTER
  SetObject xsi
  mov xbx, pBand
  mov xdi, pInfo
  assume xbx:ptr NEO_REBAR_BAND, xdi:ptr REBARBANDINFO
  .if [xdi].fMask & RBBIM_STYLE
    m2m [xbx].dStyle, [xdi].fStyle, eax
  .endif
  .if [xdi].fMask & RBBIM_COLORS
    m2m [xbx].dClrFore, [xdi].clrFore, eax
    m2m [xbx].dClrBack, [xdi].clrBack, eax
  .endif
  .if [xdi].fMask & RBBIM_TEXT
    invoke StrDispose, [xbx].pText
    m2z [xbx].pText
    mov xax, [xdi].lpText
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov [xbx].pText, $invoke(StrNew, xax)
      .endif
    .endif
  .endif
  .if [xdi].fMask & RBBIM_IMAGE
    m2m [xbx].sdImage, [xdi].iImage, eax
  .endif
  .if [xdi].fMask & RBBIM_CHILD
    mov xax, [xdi].hwndChild
    .if xax != [xbx].hChild
      .if [xbx].hChild != 0
        invoke IsWindow, [xbx].hChild
        .if eax != FALSE
          invoke ShowWindow, [xbx].hChild, SW_HIDE
        .endif
      .endif
      m2m [xbx].hChild, [xdi].hwndChild, xax
      .if xax != 0
        invoke SetParent, xax, [xsi].hWnd
      .endif
    .endif
  .endif
  .if [xdi].fMask & RBBIM_CHILDSIZE
    m2m [xbx].dMinWidth, [xdi].cxMinChild, eax
    m2m [xbx].dMinHeight, [xdi].cyMinChild, eax
    .ifBitSet [xbx].dStyle, RBBS_VARIABLEHEIGHT
      .if [xdi].cyChild != -1
        m2m [xbx].dHeight, [xdi].cyChild, eax
      .endif
      m2m [xbx].dMaxHeight, [xdi].cyMaxChild, eax
      m2m [xbx].dIntegral, [xdi].cyIntegral, eax
    .endif
  .endif
  .if [xdi].fMask & RBBIM_SIZE
    m2m [xbx].dWanted, [xdi].cx_, eax
  .endif
  .if [xdi].fMask & RBBIM_ID
    m2m [xbx].dID, [xdi].wID, eax
  .endif
  .if [xdi].fMask & RBBIM_IDEALSIZE
    m2m [xbx].dIdeal, [xdi].cxIdeal, eax
  .endif
  .if [xdi].fMask & RBBIM_LPARAM
    m2m [xbx].lParam, [xdi].lParam, xax
  .endif
  .if [xdi].fMask & RBBIM_HEADERSIZE
    m2m [xbx].dHeader, [xdi].cxHeader, eax
  .endif
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.Resize
; Purpose:    Give a band as much space as possible or as little as possible.
; Arguments:  Arg1: Index of the band.
;             Arg2: TRUE = maximize, FALSE = minimize, 2 = the ideal width.
; Return:     Nothing.

Method NeoRebar.Resize, uses xbx xdi xsi, dIndex:DWORD, dMode:DWORD
  local dRow:DWORD, dSpace:DWORD

  SetObject xsi
  mov xdi, $OCall(xsi.GetBand, dIndex)
  .if xdi != NULL
    m2m dRow, [xdi].NEO_REBAR_BAND.dRow, eax
    OCall xsi.KeepWidths
    .if dMode == FALSE
      OCall xsi.GetMinimum, xdi
      mov ecx, [xdi].NEO_REBAR_BAND.dWanted
      sub ecx, eax
      mov dSpace, ecx
      mov [xdi].NEO_REBAR_BAND.dWanted, eax
      ;The neighbor gets the space
      .if dIndex != 0
        mov eax, dIndex
        dec eax
        OCall xsi.GetBand, eax
        mov ecx, [xax].NEO_REBAR_BAND.dRow
        .if ecx == dRow
          mov ecx, dSpace
          add [xax].NEO_REBAR_BAND.dWanted, ecx
        .endif
      .endif
    .else
      m2z dSpace
      xor ebx, ebx
      .while ebx < [xsi].Bands.dCount
        .if ebx != dIndex
          mov xdi, $OCall(xsi.GetBand, ebx)
          OCall xsi.IsInRow, xdi, dRow
          .if eax != FALSE
            OCall xsi.GetMinimum, xdi
            mov ecx, [xdi].NEO_REBAR_BAND.dWanted
            sub ecx, eax
            add dSpace, ecx
            mov [xdi].NEO_REBAR_BAND.dWanted, eax
          .endif
        .endif
        inc ebx
      .endw
      OCall xsi.GetBand, dIndex
      mov ecx, dSpace
      add [xax].NEO_REBAR_BAND.dWanted, ecx
    .endif
    OCall xsi.Align
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.RightClick
; Purpose:    Tell the parent that the right mouse button was used.
; Arguments:  Arg1: Position, lParam of the mouse message.
; Return:     eax = TRUE if the parent has done everything.

Method NeoRebar.RightClick, uses xsi, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.PartAt, Pnt.x, Pnt.y
  and eax, 0FFFFh
  dec eax
  if TARGET_BITNESS eq 64
    cdqe
  endif
  OCall xsi.SendMouse, NM_RCLICK, xax, 0, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.SetLeft
; Purpose:    Move the left border of a band inside of its row.
; Arguments:  Arg1: Index of the band.
;             Arg2: X position in client coordinates.
; Return:     Nothing.

Method NeoRebar.SetLeft, uses xbx xdi xsi, dIndex:DWORD, sdX:SDWORD
  local dRow:DWORD, sdDelta:SDWORD, dMin:DWORD

  SetObject xsi
  OCall xsi.KeepWidths
  mov xdi, $OCall(xsi.GetBand, dIndex)
  m2m dRow, [xdi].NEO_REBAR_BAND.dRow, eax
  mov eax, sdX
  sub eax, [xdi].NEO_REBAR_BAND.Bounds.left
  mov sdDelta, eax
  .if SDWORD ptr eax < 0
    ;The bands on the left side give space, the next one first. This band gets it
    mov ebx, dIndex
    .while ebx != 0 && sdDelta < 0
      dec ebx
      mov xdi, $OCall(xsi.GetBand, ebx)
      OCall xsi.IsInRow, xdi, dRow
      .if eax != FALSE
        mov dMin, $32($OCall(xsi.GetMinimum, xdi))
        sub eax, [xdi].NEO_REBAR_BAND.sdWidth
        sMax eax, sdDelta, eax
        .if SDWORD ptr eax < 0
          add [xdi].NEO_REBAR_BAND.dWanted, eax
          sub sdDelta, eax
          neg eax
          mov dMin, eax
          OCall xsi.GetBand, dIndex
          mov ecx, dMin
          add [xax].NEO_REBAR_BAND.dWanted, ecx
        .endif
      .endif
    .endw
  .elseif SDWORD ptr eax > 0
    ;This band and those on the right side give space to the one on the left side
    mov ebx, dIndex
    .while ebx < [xsi].Bands.dCount && sdDelta > 0
      mov xdi, $OCall(xsi.GetBand, ebx)
      OCall xsi.IsInRow, xdi, dRow
      .if eax != FALSE
        mov dMin, $32($OCall(xsi.GetMinimum, xdi))
        mov eax, [xdi].NEO_REBAR_BAND.sdWidth
        sub eax, dMin
        sMin eax, sdDelta, eax
        .if SDWORD ptr eax > 0
          sub [xdi].NEO_REBAR_BAND.dWanted, eax
          sub sdDelta, eax
          mov dMin, eax
          mov ecx, dIndex
          .while ecx != 0
            dec ecx
            mov sdX, ecx
            mov xdi, $OCall(xsi.GetBand, sdX)
            OCall xsi.IsInRow, xdi, dRow
            .if eax != FALSE
              mov ecx, dMin
              add [xdi].NEO_REBAR_BAND.dWanted, ecx
              .break
            .endif
            mov ecx, sdX
          .endw
        .endif
      .endif
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoRebar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoRebarClass, $MethodAddr(NeoRebar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRebar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoRebar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoRebarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
