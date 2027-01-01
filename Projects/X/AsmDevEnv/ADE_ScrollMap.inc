; ==================================================================================================
; Title:      ADE_ScrollMap.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: code map that is shown while the vertical
;             scrollbar of an Editor is used, and marks on this scrollbar.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             - Map: one layered popup window for all Editors (hSmWnd). It covers the right side of the
;               EditorView while the thumb is dragged, the scrollbar is clicked or the mouse rests on
;               it. A line is SM_LINE_H pixels high, a character SM_CHAR_W pixel wide (at 96 DPI).
;             - The map is drawn into a 32 bit DIB, only the lines that are visible in it.
;             - The mouse beside the thumb shows the map of that place without scrolling. Click or drag
;               in the map scrolls the Editor.
;             - Marks: breakpoint, bookmark, change marker (line mark in the output pane) from left to
;               right like in the selection bar and with the same width.
;             - Folded (hidden) lines are not shown, like on the scrollbar.
;             - Word wrap: all positions count screen rows, like on the scrollbar. The map shows the
;               lines broken at the same places as in the Editor (SmRowStep).
;             - ADE.ini [Application] ScrollMap = On, Off (map only, the marks are always shown).
; ==================================================================================================


SM_COLS             equ   110                           ;Characters shown of each line
SM_CHAR_W           equ   1                             ;Pixels at 96 DPI
SM_LINE_H           equ   2
SM_ALPHA            equ   245                           ;Opacity of the window
SM_FADE_IN          equ   60                            ;Per timer tick
SM_FADE_OUT         equ   35
SM_PERIOD           equ   30                            ;ms
SM_DWELL            equ   250                           ;ms, mouse on the scrollbar before the map comes
SM_IDLE             equ   3000                          ;ms, mouse rests on the scrollbar => map goes
SM_LINGER           equ   300                           ;ms, after the mouse has left
SM_LINGER_SCROLL    equ   700                           ;ms, after scrolling
SM_TIMER            equ   1
SM_NONE             equ   -1

SMO_NONE            equ   0                             ;SmOver
SMO_BAR             equ   1
SMO_MAP             equ   2

;Marks of the scrollbar
SBM_ROWS            equ   4096                          ;Max. height of the scrollbar
SBM_BREAKPOINT      equ   BIT00
SBM_BOOKMARK        equ   BIT01
SBM_SAVED           equ   BIT02
SBM_DIRTY           equ   BIT03
SBM_LINEMARK_SHIFT  equ   4                             ;Bits 4..7: index of the LINEMARK + 1
SBM_TIMER           equ   5AD0h                         ;Timer ID on the scrollbar window
SBM_PERIOD          equ   120                           ;ms, delay of the update after a change
SBM_SUBCLASS_ID     equ   1

SBM_DATA struct
  dPending          DWORD     ?                         ;The timer runs
  dRows             DWORD     ?                         ;Used rows of bRow
  bRow              BYTE      SBM_ROWS dup(?)           ;SBM_xxx of each pixel row between the arrows
SBM_DATA ends

SmMarkGet           proto :POINTER, :POINTER
SmMarkColor         proto :POINTER, :DWORD
SbmFill             proto :HDC, :PRECT, :POINTER, :DWORD
SmRowFind           proto :DWORD

.const
CStr szScrollMap,       "ScrollMap"
CStr szScrollMapClass,  "ADE_ScrollMap"

.data
align ALIGN_DATA
hSmWnd              HWND      0
hSmDC               HDC       0
hSmBmp              HBITMAP   0
hSmPrvBmp           HBITMAP   0
pSmBits             POINTER   NULL
pSmDisplay          POINTER   NULL                      ;-> EditorDisplay that the map belongs to
dSmEnabled          DWORD     SM_NONE                   ;ADE.ini ScrollMap, SM_NONE = not read yet
dSmVisible          DWORD     FALSE
dSmArmed            DWORD     FALSE                     ;The mouse is on the scrollbar, not shown yet
dSmArmTime          DWORD     0
dSmUntil            DWORD     0                         ;Tick count when the map goes
dSmMoveTime         DWORD     0                         ;Last movement of the mouse
dSmAlpha            DWORD     0
dSmTarget           DWORD     0
dSmDrag             DWORD     FALSE                     ;Drag in the map
sdSmGrab            SDWORD    0                         ;  distance of the mouse to the frame
SmMousePt           POINT     {-1, -1}
SmRect              RECT      {0, 0, 0, 0}              ;Screen RECT of the EditorView
sdSmW               SDWORD    0                         ;Size of the map
sdSmH               SDWORD    0
sdSmLineH           SDWORD    0
sdSmCharW           SDWORD    0
sdSmBpX             SDWORD    0                         ;Columns: breakpoint, bookmark, change, text
sdSmBmX             SDWORD    0
sdSmChX             SDWORD    0
sdSmTextX           SDWORD    0
sdSmMarkW           SDWORD    0                         ;Width of the breakpoint and change marks
sdSmBoxW            SDWORD    0                         ;Width of the bookmarks
sdSmCount           SDWORD    0                         ;Visible lines of the Editor
sdSmPage            SDWORD    0
sdSmTop             SDWORD    0
sdSmOff             SDWORD    0                         ;Scroll position of the map in pixels
sdSmPeekY           SDWORD    SM_NONE                   ;Mouse on the track, SM_NONE = follow the Editor
sdSmPeekLine        SDWORD    SM_NONE
dSmBack             DWORD     0                         ;Colors in the format of the DIB
dSmCol              DWORD     0                         ;Column of SmRun
dSmTab              DWORD     4
dSmColMax           DWORD     SM_COLS                   ;SmRun draws up to this column
pSmWrapView         POINTER   NULL                      ;-> EditorView if it is wrapped
pSmRowEnd           POINTER   NULL                      ;-> Char where the next row begins
pSmText             POINTER   NULL                      ;Wrapped line
dSmTextLen          DWORD     0
dSmRowNext          DWORD     0                         ;Char index and column of the next row
dSmRowNextCol       DWORD     0
dSmRowCol           DWORD     0                         ;Column of the row begin
sdSmRowY            SDWORD    0                         ;Distance to the first row of the line

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  SmMix
; Purpose:    Mix 2 colors.
; Arguments:  Arg1: Back color.
;             Arg2: Color.
;             Arg3: Weight of Arg2, 0..256.
; Return:     eax = Color.

SmMix proc dBack:DWORD, dColor:DWORD, dWeight:DWORD
  local dRB:DWORD

  mov eax, dColor
  and eax, 00FF00FFh
  imul eax, dWeight
  mov ecx, dBack
  and ecx, 00FF00FFh
  mov edx, 256
  sub edx, dWeight
  imul ecx, edx
  add eax, ecx
  shr eax, 8
  and eax, 00FF00FFh
  mov dRB, eax
  mov eax, dColor
  and eax, 0000FF00h
  imul eax, dWeight
  mov ecx, dBack
  and ecx, 0000FF00h
  imul ecx, edx
  add eax, ecx
  shr eax, 8
  and eax, 0000FF00h
  or eax, dRB
  ret
SmMix endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmDibColor
; Purpose:    COLORREF => color of the DIB.

SmDibColor proc dColor:COLORREF
  mov eax, dColor
  bswap eax
  shr eax, 8
  ret
SmDibColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmFill
; Purpose:    Fill a rectangle of the map, clipped.
; Arguments:  Arg1..4: Position and size.
;             Arg5: Color of the DIB.
;             Arg6: Weight, 256 = opaque.
; Return:     Nothing.

SmFill proc uses xbx xdi xsi sdX:SDWORD, sdY:SDWORD, sdW:SDWORD, sdH:SDWORD, dColor:DWORD, dWeight:DWORD
  local sdRight:SDWORD, sdBottom:SDWORD

  mov eax, sdX
  add eax, sdW
  sMin eax, sdSmW, eax
  mov sdRight, eax
  mov eax, sdY
  add eax, sdH
  sMin eax, sdSmH, eax
  mov sdBottom, eax
  .if SDWORD ptr sdX < 0
    mov sdX, 0
  .endif
  .if SDWORD ptr sdY < 0
    mov sdY, 0
  .endif
  mov esi, sdY
  .while SDWORD ptr esi < sdBottom
    mov eax, esi
    imul eax, sdSmW
    add eax, sdX
    lea xdi, [4*xax]
    add xdi, pSmBits
    mov ebx, sdX
    .while SDWORD ptr ebx < sdRight
      .if dWeight == 256
        mov eax, dColor
      .else
        mov eax, [xdi]
        invoke SmMix, eax, dColor, dWeight
      .endif
      mov [xdi], eax
      add xdi, 4
      inc ebx
    .endw
    inc esi
  .endw
  ret
SmFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmRowStep
; Purpose:    Word wrap: continue on the next row of the line (SmRun).
; Arguments:  Arg1: Y position of the line in the map.
; Return:     Nothing. Below the map dSmColMax is set to 0, this ends the line.

SmRowStep proc sdY:SDWORD
  m2m dSmRowCol, dSmRowNextCol, eax
  mov eax, sdSmLineH
  add sdSmRowY, eax
  invoke SmRowFind, dSmRowNext
  mov eax, sdY
  add eax, sdSmRowY
  .if SDWORD ptr eax >= sdSmH
    mov dSmColMax, 0
  .endif
  ret
SmRowStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmRowFind
; Purpose:    Word wrap: find the end of the row that begins at a char index (column dSmRowCol).
; Arguments:  Arg1: Char index.
; Return:     Nothing. pSmRowEnd = NULL if it is the last row.

SmRowFind proc uses xbx dStart:DWORD
  mov xbx, pSmWrapView
  invoke WrapNextRow, pSmText, dSmTextLen, dStart, dSmRowCol, \
                      [xbx].$Obj(EditorView).dWrapCols, [xbx].$Obj(EditorView).dWrapTabWidth
  mov dSmRowNext, eax
  mov dSmRowNextCol, edx
  .if eax >= dSmTextLen
    mov pSmRowEnd, NULL
  .else
    shl eax, (sizeof(CHR) - 1)
    add xax, pSmText
    mov pSmRowEnd, xax
  .endif
  ret
SmRowFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmRun
; Purpose:    Draw characters of a line in one color.
; Arguments:  Arg1: -> Text.
;             Arg2: Number of characters.
;             Arg3: Y position in the map.
;             Arg4: COLORREF.
;             Arg5: Weight of the color, 0..256.
; Return:     Nothing. dSmCol is the column after the text.

SmRun proc uses xbx xdi xsi pText:POINTER, dCount:DWORD, sdY:SDWORD, dColor:COLORREF, dWeight:DWORD
  local dStrong:DWORD, dWeak:DWORD, dRow:DWORD, dCh:DWORD

  invoke SmDibColor, dColor
  mov dStrong, eax
  mov ecx, dWeight
  shr ecx, 2
  mov dWeak, ecx
  invoke SmMix, dSmBack, dStrong, dWeak
  mov dWeak, eax
  invoke SmMix, dSmBack, dStrong, dWeight
  mov dStrong, eax

  mov xsi, pText
  .while dCount != 0
    mov eax, dSmCol
    .break .if eax >= dSmColMax
    .if xsi == pSmRowEnd
      invoke SmRowStep, sdY
      .continue
    .endif
    movzx eax, CHR ptr [xsi]
    .if eax == TAB
      mov eax, dSmCol
      xor edx, edx
      div dSmTab
      mov eax, dSmTab
      sub eax, edx
      add dSmCol, eax
    .else
      .if eax > " "
        m2z dRow
        .while TRUE
          mov eax, dRow
          .break .if eax >= sdSmLineH
          add eax, sdY
          add eax, sdSmRowY
          .if SDWORD ptr eax >= 0 && SDWORD ptr eax < sdSmH
            imul eax, sdSmW
            mov ecx, dSmCol
            sub ecx, dSmRowCol
            imul ecx, sdSmCharW
            add ecx, sdSmTextX
            mov edx, ecx
            add edx, sdSmCharW
            .if SDWORD ptr edx <= sdSmW
              add eax, ecx
              lea xdi, [4*xax]
              add xdi, pSmBits
              ;The last pixel row is weak: space between the lines
              mov eax, dRow
              inc eax
              .if eax == sdSmLineH
                mov eax, dWeak
              .else
                mov eax, dStrong
              .endif
              mov ecx, sdSmCharW
              .while ecx != 0
                mov [xdi], eax
                add xdi, 4
                dec ecx
              .endw
            .endif
          .endif
          inc dRow
        .endw
      .endif
      inc dSmCol
    .endif
    add xsi, sizeof(CHR)
    dec dCount
  .endw
  ret
SmRun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmLine
; Purpose:    Draw the text of a line with the colors of EditorLine.Draw.
; Arguments:  Arg1: -> EditorLine.
;             Arg2: -> EditorResources.
;             Arg3: Y position in the map.
; Return:     Nothing.

SM_TEXT             equ   205                           ;Weights
SM_COMMENT          equ   130

SmLine proc uses xbx xdi xsi pLine:POINTER, pRes:POINTER, sdY:SDWORD
  local dIndex:DWORD, dLen:DWORD, dCount:DWORD, dColor:COLORREF, dRegular:COLORREF, dComment:COLORREF
  local dQuote:DWORD, pText:POINTER

  mov xsi, pLine
  mov xdi, [xsi].$Obj(EditorLine).pBuffer
  .if xdi == NULL
    ret
  .endif
  m2m dLen, [xsi].$Obj(EditorLine).dLength, eax
  m2z dIndex
  m2z dSmCol
  .if pSmWrapView != NULL
    mov pSmText, xdi
    m2m dSmTextLen, dLen, eax
    m2z dSmRowCol
    m2z sdSmRowY
    mov dSmColMax, 7FFFFFFFh                            ;All columns, each row is clipped
    invoke SmRowFind, 0
  .endif
  mov xcx, pRes
  m2m dRegular, [xcx].$Obj(EditorResources).EditorTextRegular.ForeColor, eax
  m2m dComment, [xcx].$Obj(EditorResources).EditorTextComment.ForeColor, eax
  .ifBitSet [xcx].$Obj(EditorResources).dFlags, ERF_NO_SYNTAX_COLORS
    invoke SmRun, xdi, dLen, sdY, dRegular, SM_TEXT
    ret
  .endif
  .if [xsi].$Obj(EditorLine).dCommentIn != 0            ;Inside a multiline comment
    invoke SmRun, xdi, dLen, sdY, dComment, SM_COMMENT
    ret
  .endif

  .while TRUE
    mov eax, dSmCol
    .break .if eax >= dSmColMax
    mov eax, dIndex
    .break .if eax >= dLen
    lea xbx, [xdi + sizeof(CHR)*xax]
    mov pText, xbx
    mov ebx, 1                                          ;ebx = number of chars
    mov xdx, pText
    movzx eax, CHR ptr [xdx]
    .if eax == ";"
      mov eax, dLen
      sub eax, dIndex
      mov dCount, eax
      invoke SmRun, pText, dCount, sdY, dComment, SM_COMMENT
      .break
    .endif
    m2m dColor, dRegular, ecx
    GetCharType eax, ecx
    .ifBitSet ecx, CHR_QUOTE
      mov dQuote, eax
      mov xdx, pText
      .while TRUE
        mov eax, dIndex
        add eax, ebx
        .break .if eax >= dLen
        movzx eax, CHR ptr [xdx + sizeof(CHR)*xbx]
        inc ebx
        .break .if eax == dQuote
      .endw
      mov xcx, pRes
      m2m dColor, [xcx].$Obj(EditorResources).EditorTextQuote.ForeColor, eax

    .elseif (ecx & CHR_WORD) || eax == "."
      .while TRUE
        mov eax, dIndex
        add eax, ebx
        .break .if eax >= dLen
        mov xdx, pText
        movzx eax, CHR ptr [xdx + sizeof(CHR)*xbx]
        GetCharType eax, ecx
        .break .if !(ecx & CHR_WORD)
        inc ebx
      .endw
      mov xdx, pText
      movzx eax, CHR ptr [xdx]
      .if eax >= "0" && eax <= "9"
        mov xcx, pRes
        m2m dColor, [xcx].$Obj(EditorResources).EditorTextNumber.ForeColor, eax
      .else
        mov xsi, pRes
        OCall [xsi].$Obj(EditorResources).Keywords::KeywordCollection.Find, pText, ebx
        .if xax != NULL
          mov xcx, [xax].KEYWORD.pGroup
          m2m dColor, [xcx].DRAW_ATTR.ForeColor, eax
        .endif
      .endif
    .endif
    mov dCount, ebx
    invoke SmRun, pText, dCount, sdY, dColor, SM_TEXT
    add dIndex, ebx
  .endw
  ret
SmLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmBarTrack
; Purpose:    Get the area of the scrollbar between the arrows.
; Arguments:  Arg1: Scrollbar window HANDLE.
;             Arg2: -> SCROLLBARINFO.
; Return:     eax = Height of the track. xyThumbTop, xyThumbBottom: thumb in client coordinates.

SmBarTrack proc hBar:HWND, pInfo:POINTER
  mov xax, pInfo
  mov [xax].SCROLLBARINFO.cbSize, sizeof(SCROLLBARINFO)
  invoke SendMessage, hBar, SBM_GETSCROLLBARINFO, 0, pInfo
  .if eax != 0
    mov xcx, pInfo
    mov eax, [xcx].SCROLLBARINFO.rcScrollBar.bottom
    sub eax, [xcx].SCROLLBARINFO.rcScrollBar.top
    sub eax, [xcx].SCROLLBARINFO.dxyLineButton
    sub eax, [xcx].SCROLLBARINFO.dxyLineButton
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
  .endif
  ret
SmBarTrack endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmMetrics
; Purpose:    Get the position of the Editor and calculate which part of the file the map shows.
; Arguments:  None (pSmDisplay).
; Return:     Nothing.

SmMetrics proc uses xbx xsi
  local Info:SCROLLBARINFO, sdTrack:SDWORD, sdRange:SDWORD, sdMaxTop:SDWORD

  mov xsi, pSmDisplay
  OCall [xsi].$Obj(EditorDisplay).View::EditorView.GetCodeData, \
        [xsi].$Obj(EditorDisplay).View.FirstVisChar.dLineIndex
  lea xbx, [xsi].$Obj(EditorDisplay).View
  invoke EvVisTop, xbx
  mov sdSmTop, eax
  invoke EvVisCount, xbx
  mov sdSmCount, eax
  mov eax, [xsi].$Obj(EditorDisplay).View.dLineMaxFullVis
  .if eax == 0
    inc eax
  .endif
  mov sdSmPage, eax

  mov sdSmPeekLine, SM_NONE
  .if sdSmPeekY != SM_NONE
    invoke SmBarTrack, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, addr Info
    mov sdTrack, eax
    .if eax != 0
      mov eax, sdSmPeekY
      sub eax, Info.dxyLineButton
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      invoke MulDiv, eax, sdSmCount, sdTrack
      mov ecx, sdSmCount
      dec ecx
      sMin eax, ecx, eax
      mov sdSmPeekLine, eax
    .endif
  .endif

  mov eax, sdSmCount
  imul eax, sdSmLineH
  sub eax, sdSmH
  .if SDWORD ptr eax <= 0                               ;The whole file fits
    m2z sdSmOff
    ret
  .endif
  mov sdRange, eax
  .if sdSmPeekLine != SM_NONE
    ;The line is beside the mouse
    mov eax, sdSmPeekLine
    imul eax, sdSmLineH
    sub eax, sdSmPeekY
  .else
    mov eax, sdSmCount
    sub eax, sdSmPage
    .if SDWORD ptr eax < 1
      mov eax, 1
    .endif
    mov sdMaxTop, eax
    invoke MulDiv, sdRange, sdSmTop, sdMaxTop
  .endif
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif SDWORD ptr eax > sdRange
    mov eax, sdRange
  .endif
  mov sdSmOff, eax
  ret
SmMetrics endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmFrameY
; Purpose:    Y position of the frame (visible part of the Editor).

SmFrameY proc
  mov eax, sdSmTop
  imul eax, sdSmLineH
  sub eax, sdSmOff
  ret
SmFrameY endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmRender
; Purpose:    Draw the map into the DIB and update the window.
; Arguments:  None.
; Return:     Nothing.

SmRender proc uses xbx xdi xsi
  local dContrast:DWORD, dAccent:DWORD, sdY:SDWORD, dLow:DWORD, dHigh:DWORD, dFirst:DWORD, dMarkH:DWORD
  local dColor:DWORD, sdFrameY:SDWORD, sdFrameH:SDWORD, pRes:POINTER, pEditor:POINTER, sdBoxH:SDWORD
  local sdPos:SDWORD

  .if pSmBits == NULL || pSmDisplay == NULL
    ret
  .endif
  invoke SmMetrics
  mov xsi, pSmDisplay
  ;Word wrap of this View
  xor ecx, ecx
  .if [xsi].$Obj(EditorDisplay).View.pWrapTab != NULL
    lea xcx, [xsi].$Obj(EditorDisplay).View
  .endif
  mov pSmWrapView, xcx
  mov pSmRowEnd, NULL
  mov dSmColMax, SM_COLS
  m2z dSmRowCol
  m2z sdSmRowY
  m2m pEditor, [xsi].$Obj(EditorDisplay).pOwner, xax
  mov xdi, [xsi].$Obj(EditorDisplay).pResources
  mov pRes, xdi
  mov eax, [xdi].$Obj(EditorResources).dTabWidth
  .if eax == 0
    inc eax
  .endif
  mov dSmTab, eax

  ;Background: the one of the Editor, a little lighter (darker)
  invoke AdeContrastText, [xdi].$Obj(EditorResources).EditorBG.Color
  mov dContrast, eax
  mov dAccent, 0000005FB8h                              ;RGB, frame on a light background
  .if eax != 0
    mov dAccent, 008FD3FFh
  .endif
  invoke SmDibColor, [xdi].$Obj(EditorResources).EditorBG.Color
  mov dSmBack, eax
  invoke SmMix, dSmBack, dContrast, 16
  mov dSmBack, eax
  invoke SmFill, 0, 0, sdSmW, sdSmH, dSmBack, 256

  ;First line of the map: binary search over the number of visible lines above
  mov eax, sdSmOff
  xor edx, edx
  div sdSmLineH
  mov dFirst, eax
  mov xbx, pEditor
  m2z dLow
  m2m dHigh, [xbx].$Obj(Editor).Lines.dCount, eax
  .if pSmWrapView != NULL
    invoke EvWrapFind, pSmWrapView, dFirst
    mov dLow, eax
    mov dHigh, eax                                      ;Found
  .endif
  .while TRUE
    mov eax, dLow
    .break .if eax >= dHigh
    add eax, dHigh
    shr eax, 1
    mov edi, eax
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    mov ecx, [xax].$Obj(EditorLine).dVisIndex
    .if ecx < dFirst
      inc edi
      mov dLow, edi
    .else
      mov dHigh, edi
    .endif
  .endw

  mov eax, sdSmLineH
  inc eax
  mov dMarkH, eax                                       ;1 pixel more, so single lines are visible
  mov edi, dLow
  .while edi < [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, edi
    mov xsi, xax
    inc edi
    .ifBitSet [xsi].$Obj(EditorLine).dFlags, ELF_HIDDEN
      .continue
    .endif
    mov eax, [xsi].$Obj(EditorLine).dVisIndex
    .if pSmWrapView != NULL
      lea eax, [edi - 1]
      invoke EvWrapLineTop, pSmWrapView, eax
    .endif
    imul eax, sdSmLineH
    sub eax, sdSmOff
    mov sdY, eax
    .break .if SDWORD ptr eax >= sdSmH
    invoke SmLine, xsi, pRes, sdY

    invoke SmMarkGet, pRes, xsi
    .if eax != 0
      mov dColor, eax                                   ;SBM_xxx
      .ifBitSet eax, SBM_BREAKPOINT
        invoke SmMarkColor, pRes, SBM_BREAKPOINT
        invoke SmFill, sdSmBpX, sdY, sdSmMarkW, dMarkH, eax, 256
      .endif
      .ifBitSet dColor, SBM_BOOKMARK
        invoke SmMarkColor, pRes, SBM_BOOKMARK
        invoke SmFill, sdSmBmX, sdY, sdSmBoxW, dMarkH, eax, 256
      .endif
      mov eax, dColor
      and eax, NOT (SBM_BREAKPOINT or SBM_BOOKMARK)
      .if eax != 0
        invoke SmMarkColor, pRes, eax
        invoke SmFill, sdSmChX, sdY, sdSmMarkW, dMarkH, eax, 256
      .endif
    .endif
  .endw

  ;Frame around the part that the Editor shows
  mov sdFrameY, $32($invoke(SmFrameY))
  mov eax, sdSmPage
  imul eax, sdSmLineH
  mov sdFrameH, eax
  invoke SmFill, 0, sdFrameY, sdSmW, sdFrameH, dAccent, 48
  invoke SmFill, 0, sdFrameY, sdSmW, 1, dAccent, 256
  mov eax, sdFrameY
  add eax, sdFrameH
  dec eax
  mov sdPos, eax
  invoke SmFill, 0, sdPos, sdSmW, 1, dAccent, 256
  invoke SmFill, 0, sdFrameY, 1, sdFrameH, dAccent, 256
  mov eax, sdSmW
  dec eax
  mov sdPos, eax
  invoke SmFill, sdPos, sdFrameY, 1, sdFrameH, dAccent, 256

  ;Line beside the mouse
  .if sdSmPeekLine != SM_NONE
    mov eax, sdSmPeekLine
    imul eax, sdSmLineH
    sub eax, sdSmOff
    mov sdPos, eax
    invoke SmFill, 0, sdPos, sdSmW, sdSmLineH, 00FF5C8Ah, 256
  .endif

  invoke InvalidateRect, hSmWnd, NULL, FALSE
  ret
SmRender endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmMarkGet
; Purpose:    Get the marks of a line.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> EditorLine.
; Return:     eax = SBM_xxx.

SmMarkGet proc uses xbx xdi xsi pRes:POINTER, pLine:POINTER
  mov xdi, pRes
  mov xsi, pLine
  xor ebx, ebx
  .ifBitSet [xsi].$Obj(EditorLine).dDbgMark, DBGM_BREAKPOINT
    or ebx, SBM_BREAKPOINT
  .endif
  .if [xsi].$Obj(EditorLine).dBookmark != 0
    or ebx, SBM_BOOKMARK
  .endif
  ;The colors can be switched off in ADE.ini
  .ifBitSet [xsi].$Obj(EditorLine).dFlags, ELF_SAVED_LINE_CURR
    .if [xdi].$Obj(EditorResources).hBrushChangeSaved != 0
      or ebx, SBM_SAVED
    .endif
  .elseIfBitSet [xsi].$Obj(EditorLine).dFlags, ELF_DIRTY_LINE_CURR
    .if [xdi].$Obj(EditorResources).hBrushChangeDirty != 0
      or ebx, SBM_DIRTY
    .endif
  .endif
  .if [xdi].$Obj(EditorResources).dLineMarkCount != 0
    invoke LineMarkFind, xdi, xsi
    .if xax != NULL && [xax].LINEMARK.hStripeBrush != 0
      sub xax, [xdi].$Obj(EditorResources).pLineMarks
      xor edx, edx
      mov ecx, sizeof(LINEMARK)
      div ecx
      inc eax
      .if eax <= 15
        shl eax, SBM_LINEMARK_SHIFT
        or ebx, eax
      .endif
    .endif
  .endif
  mov eax, ebx
  ret
SmMarkGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmMarkColor
; Purpose:    Get the color of a mark.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: SBM_xxx (one kind; line mark before change marker).
; Return:     eax = Color in the format of the DIB.

SmMarkColor proc uses xbx pRes:POINTER, dMark:DWORD
  local LB:LOGBRUSH

  mov xbx, pRes
  mov eax, dMark
  shr eax, SBM_LINEMARK_SHIFT
  .if eax != 0
    dec eax
    imul eax, eax, sizeof(LINEMARK)
    add xax, [xbx].$Obj(EditorResources).pLineMarks
    mov xax, [xax].LINEMARK.hStripeBrush
    m2z LB.lbColor
    mov xcx, xax
    invoke GetObject, xcx, sizeof(LOGBRUSH), addr LB
    mov eax, LB.lbColor
  .else
    mov eax, dMark
    .if eax & SBM_BREAKPOINT
      mov eax, DBG_CLR_BP
    .elseif eax & SBM_BOOKMARK
      mov eax, [xbx].$Obj(EditorResources).dBookmarkBackColor
    .elseif eax & SBM_SAVED
      mov eax, [xbx].$Obj(EditorResources).dClrChangeSaved
    .else
      mov eax, [xbx].$Obj(EditorResources).dClrChangeDirty
    .endif
  .endif
  mov dMark, eax
  invoke SmDibColor, dMark
  ret
SmMarkColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmFree
; Purpose:    Release the DIB.

SmFree proc
  .if hSmDC != 0
    invoke SelectObject, hSmDC, hSmPrvBmp
    invoke DeleteObject, hSmBmp
    invoke DeleteDC, hSmDC
    mov hSmDC, 0
    mov hSmBmp, 0
    mov pSmBits, NULL
  .endif
  ret
SmFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmPlace
; Purpose:    Calculate the layout of the map and place its window over the EditorView.
; Arguments:  None (pSmDisplay).
; Return:     eax = TRUE if there is enough room.

SmPlace proc uses xbx xdi xsi
  local BmpInfo:BITMAPINFO, sdW:SDWORD, sdH:SDWORD, sdPosX:SDWORD, dGap:DWORD

  mov xsi, pSmDisplay
  mov xdi, [xsi].$Obj(EditorDisplay).pResources
  invoke GetWindowRect, [xsi].$Obj(EditorDisplay).View.hWnd, addr SmRect

  invoke AdeScale, SM_LINE_H
  uMax eax, 2, eax
  mov sdSmLineH, eax
  invoke AdeScale, SM_CHAR_W
  uMax eax, 1, eax
  mov sdSmCharW, eax
  ;The marks have the width of those in the selection bar
  m2m sdSmMarkW, [xsi].$Obj(EditorDisplay).View.dMarkWidth, eax
  m2m sdSmBoxW, [xsi].$Obj(EditorDisplay).View.dBoxSize, eax
  invoke AdeScale, 2
  mov dGap, eax
  mov sdSmBpX, eax
  add eax, sdSmMarkW
  add eax, dGap
  mov sdSmBmX, eax
  add eax, sdSmBoxW
  add eax, dGap
  mov sdSmChX, eax
  add eax, sdSmMarkW
  add eax, dGap
  add eax, dGap
  mov sdSmTextX, eax
  mov ecx, sdSmCharW
  imul ecx, ecx, SM_COLS
  add eax, ecx
  add eax, dGap
  mov sdW, eax

  ;Max. 40 % of the width
  mov eax, SmRect.right
  sub eax, SmRect.left
  imul eax, eax, 2
  xor edx, edx
  mov ecx, 5
  div ecx
  sMin eax, sdW, eax
  mov sdW, eax
  mov ecx, SmRect.bottom
  sub ecx, SmRect.top
  mov sdH, ecx
  .if SDWORD ptr eax < 40 || SDWORD ptr ecx < 40
    xor eax, eax
    ret
  .endif

  mov eax, sdW
  mov ecx, sdH
  .if eax != sdSmW || ecx != sdSmH || pSmBits == NULL
    invoke SmFree
    m2m sdSmW, sdW, eax
    m2m sdSmH, sdH, eax
    invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
    mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
    m2m BmpInfo.bmiHeader.biWidth, sdW, eax
    mov eax, sdH
    neg eax
    mov BmpInfo.bmiHeader.biHeight, eax                 ;Top-down
    mov BmpInfo.bmiHeader.biPlanes, 1
    mov BmpInfo.bmiHeader.biBitCount, 32
    mov BmpInfo.bmiHeader.biCompression, BI_RGB
    invoke CreateCompatibleDC, 0
    mov hSmDC, xax
    invoke CreateDIBSection, hSmDC, addr BmpInfo, DIB_RGB_COLORS, addr pSmBits, NULL, 0
    .if xax == 0 || pSmBits == NULL
      invoke DeleteDC, hSmDC
      mov hSmDC, 0
      mov pSmBits, NULL
      xor eax, eax
      ret
    .endif
    mov hSmBmp, xax
    invoke SelectObject, hSmDC, hSmBmp
    mov hSmPrvBmp, xax
  .endif

  mov eax, SmRect.right
  sub eax, sdW
  mov sdPosX, eax
  invoke SetWindowPos, hSmWnd, HWND_TOP, sdPosX, SmRect.top, sdW, sdH, SWP_NOACTIVATE
  mov eax, TRUE
  ret
SmPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmHide
; Purpose:    Hide the map at once.

SmHide proc
  .if hSmWnd != 0
    invoke KillTimer, hSmWnd, SM_TIMER
    invoke ShowWindow, hSmWnd, SW_HIDE
  .endif
  mov dSmVisible, FALSE
  mov dSmArmed, FALSE
  mov dSmDrag, FALSE
  mov dSmAlpha, 0
  mov dSmTarget, 0
  mov sdSmPeekY, SM_NONE
  ret
SmHide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmShow
; Purpose:    Show the map or draw it again.
; Arguments:  Arg1: Y position of the mouse on the scrollbar or SM_NONE = follow the Editor.
; Return:     Nothing.

SmShow proc sdPeekY:SDWORD
  m2m sdSmPeekY, sdPeekY, eax
  .if dSmVisible == FALSE
    invoke SmPlace
    .if eax == FALSE
      invoke SmHide
      ret
    .endif
    invoke SetLayeredWindowAttributes, hSmWnd, 0, 0, LWA_ALPHA
    mov dSmAlpha, 0
    mov dSmVisible, TRUE
    mov dSmArmed, FALSE
    invoke SmRender
    invoke SetWindowPos, hSmWnd, HWND_TOP, 0, 0, 0, 0, \
                         SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_SHOWWINDOW
    invoke SetTimer, hSmWnd, SM_TIMER, SM_PERIOD, NULL
  .else
    invoke SmRender
  .endif
  mov dSmTarget, SM_ALPHA
  invoke UpdateWindow, hSmWnd
  ret
SmShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmOver
; Purpose:    Find out if the mouse is on the scrollbar or on the map.
; Arguments:  None.
; Return:     eax = SMO_xxx.

SmOver proc uses xbx
  mov xbx, $invoke(GetCapture)
  .if xbx == 0
    mov xbx, $invoke(WindowFromPoint, SmMousePt)
  .endif
  xor eax, eax
  .if xbx != 0
    .if xbx == hSmWnd
      mov eax, SMO_MAP
    .else
      mov xcx, pSmDisplay
      .if xbx == [xcx].$Obj(EditorDisplay).ScrollBarVert.hWnd
        mov eax, SMO_BAR
      .endif
    .endif
  .endif
  ret
SmOver endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmPeek
; Purpose:    Position for the map if the mouse is on the track beside the thumb.
; Arguments:  None (SmMousePt).
; Return:     eax = Y position on the scrollbar or SM_NONE.

SmPeek proc uses xsi
  local Info:SCROLLBARINFO, sdY:SDWORD, sdEnd:SDWORD

  mov xsi, pSmDisplay
  invoke SmBarTrack, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, addr Info
  add eax, Info.dxyLineButton
  mov sdEnd, eax
  mov eax, SmMousePt.y
  sub eax, Info.rcScrollBar.top
  mov sdY, eax
  .if SDWORD ptr eax < Info.dxyLineButton || SDWORD ptr eax >= sdEnd
    mov eax, SM_NONE
  .elseif SDWORD ptr eax >= Info.xyThumbTop && SDWORD ptr eax < Info.xyThumbBottom
    mov eax, SM_NONE
  .endif
  ret
SmPeek endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmTick
; Purpose:    Timer: show, hide, fade and follow the Editor and the mouse.

SmTick proc uses xbx xdi xsi
  local Pnt:POINT, Rct:RECT, dNow:DWORD, dOver:DWORD, sdPeek:SDWORD, dRedraw:DWORD

  mov xsi, pSmDisplay
  .if xsi == NULL
    invoke SmHide
    ret
  .endif
  invoke IsWindowVisible, [xsi].$Obj(EditorDisplay).View.hWnd
  .if eax != 0
    invoke GetActiveWindow
  .endif
  .if xax == 0
    invoke SmHide
    ret
  .endif

  mov dNow, $32($invoke(GetTickCount))
  invoke GetCursorPos, addr Pnt
  mov eax, Pnt.x
  mov ecx, Pnt.y
  .if eax != SmMousePt.x || ecx != SmMousePt.y
    mov SmMousePt.x, eax
    mov SmMousePt.y, ecx
    m2m dSmMoveTime, dNow, eax
  .endif
  mov dOver, $32($invoke(SmOver))

  .if dSmVisible == FALSE
    .if dOver != SMO_BAR
      invoke SmHide                                     ;The mouse was only passing by
      ret
    .endif
    mov eax, dNow
    sub eax, dSmArmTime
    .if eax >= SM_DWELL
      mov eax, dNow
      add eax, SM_LINGER
      mov dSmUntil, eax
      m2m dSmMoveTime, dNow, eax
      invoke SmPeek
      invoke SmShow, eax
    .endif
    ret
  .endif

  ;Stay while the mouse is used here
  mov xbx, $invoke(GetCapture)
  mov edi, FALSE
  .if xbx != 0 && dOver != SMO_NONE
    mov edi, TRUE
  .elseif dOver == SMO_MAP
    mov edi, TRUE
  .elseif dOver == SMO_BAR
    mov eax, dNow
    sub eax, dSmMoveTime
    .if eax < SM_IDLE
      mov edi, TRUE
    .endif
  .endif
  .if edi != FALSE
    mov eax, dNow
    add eax, SM_LINGER
    mov ecx, eax
    sub ecx, dSmUntil
    .if SDWORD ptr ecx > 0
      mov dSmUntil, eax
    .endif
    mov dSmTarget, SM_ALPHA
  .else
    mov eax, dNow
    sub eax, dSmUntil
    .if SDWORD ptr eax >= 0
      mov dSmTarget, 0
    .endif
  .endif

  ;Place beside the mouse. The map stays there while the mouse goes from the scrollbar into the map.
  m2m sdPeek, sdSmPeekY, eax
  .if xbx != 0
    mov sdPeek, SM_NONE
  .elseif dOver == SMO_BAR
    mov sdPeek, $32($invoke(SmPeek))
  .endif

  mov dRedraw, FALSE
  invoke GetWindowRect, [xsi].$Obj(EditorDisplay).View.hWnd, addr Rct
  invoke MemComp, addr Rct, addr SmRect, sizeof(RECT)
  .if eax != 0
    invoke SmPlace
    .if eax == FALSE
      invoke SmHide
      ret
    .endif
    mov dRedraw, TRUE
  .endif
  lea xdi, [xsi].$Obj(EditorDisplay).View
  invoke EvVisTop, xdi
  .if eax != sdSmTop
    mov dRedraw, TRUE
  .endif
  invoke EvVisCount, xdi
  mov ecx, sdPeek
  .if eax != sdSmCount || ecx != sdSmPeekY
    mov dRedraw, TRUE
  .endif
  .if dRedraw != FALSE
    m2m sdSmPeekY, sdPeek, eax
    invoke SmRender
  .endif

  ;Fade
  mov eax, dSmAlpha
  .if eax != dSmTarget
    .if eax < dSmTarget
      add eax, SM_FADE_IN
      uMin eax, dSmTarget, eax
    .else
      sub eax, SM_FADE_OUT
      .if SDWORD ptr eax < SDWORD ptr dSmTarget
        mov eax, dSmTarget
      .endif
    .endif
    mov dSmAlpha, eax
    .if eax == 0
      invoke SmHide
      ret
    .endif
    invoke SetLayeredWindowAttributes, hSmWnd, 0, al, LWA_ALPHA
  .endif
  ret
SmTick endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmScrollTo
; Purpose:    Scroll the Editor.
; Arguments:  Arg1: Visible line for the top.
; Return:     Nothing.

SmScrollTo proc uses xsi sdLine:SDWORD
  local dDiff:DWORD

  mov xsi, pSmDisplay
  mov eax, sdSmCount
  sub eax, sdSmPage
  sMin eax, sdLine, eax
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dDiff, eax
  lea xsi, [xsi].$Obj(EditorDisplay).View
  invoke EvVisTop, xsi
  mov xsi, pSmDisplay
  mov ecx, eax
  mov eax, dDiff
  sub eax, ecx
  .if eax != 0
    .if SDWORD ptr eax > 0
      mov dDiff, eax
      OCall [xsi].$Obj(EditorDisplay).View::EditorView.ScrollVisPageDown, dDiff
    .else
      neg eax
      mov dDiff, eax
      OCall [xsi].$Obj(EditorDisplay).View::EditorView.ScrollVisPageUp, dDiff
    .endif
    OCall [xsi].$Obj(EditorDisplay).View::EditorView.CaretSet
    invoke RedrawWindow, [xsi].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
  .endif
  invoke SmShow, SM_NONE
  ret
SmScrollTo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmDragTo
; Purpose:    Mouse move while the frame is dragged.
; Arguments:  Arg1: New Y position of the frame.
; Return:     Nothing.

SmDragTo proc sdY:SDWORD
  local sdWay:SDWORD, sdMaxTop:SDWORD

  .if SDWORD ptr sdY < 0
    mov sdY, 0
  .endif
  mov eax, sdSmCount
  sub eax, sdSmPage
  .if SDWORD ptr eax < 1
    ret
  .endif
  mov sdMaxTop, eax
  ;Way of the frame for the whole file
  mov eax, sdSmCount
  imul eax, sdSmLineH
  sMin eax, sdSmH, eax
  mov ecx, sdSmPage
  imul ecx, sdSmLineH
  sub eax, ecx
  .if SDWORD ptr eax < 1
    mov eax, 1
  .endif
  mov sdWay, eax
  invoke MulDiv, sdY, sdMaxTop, sdWay
  invoke SmScrollTo, eax
  ret
SmDragTo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollMapProc
; Purpose:    Window procedure of the map. It never activates.

ScrollMapProc proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT, sdY:SDWORD, sdHalf:SDWORD

  .if uMsg == WM_PAINT
    invoke BeginPaint, hWnd, addr PS
    mov xbx, xax
    .if hSmDC != 0
      invoke BitBlt, xbx, 0, 0, sdSmW, sdSmH, hSmDC, 0, 0, SRCCOPY
    .endif
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
    ret
  .elseif uMsg == WM_TIMER
    invoke SmTick
    xor eax, eax
    ret
  .elseif uMsg == WM_ERASEBKGND
    mov eax, 1
    ret
  .elseif uMsg == WM_MOUSEACTIVATE
    mov eax, MA_NOACTIVATE
    ret
  .elseif uMsg == WM_LBUTTONDOWN
    .if pSmDisplay != NULL && dSmVisible != FALSE
      movsx eax, WORD ptr lParam[2]
      mov sdY, eax
      mov ebx, $32($invoke(SmFrameY))
      mov ecx, sdSmPage
      imul ecx, sdSmLineH
      add ecx, ebx
      mov eax, sdY
      .if SDWORD ptr eax < SDWORD ptr ebx || SDWORD ptr eax >= SDWORD ptr ecx
        ;Beside the frame: go to this line
        add eax, sdSmOff
        cdq
        idiv sdSmLineH
        mov ecx, sdSmPage
        shr ecx, 1
        sub eax, ecx
        invoke SmScrollTo, eax
        mov ebx, $32($invoke(SmFrameY))
      .endif
      mov eax, sdY
      sub eax, ebx
      mov sdSmGrab, eax
      mov dSmDrag, TRUE
      invoke SetCapture, hWnd
    .endif
    xor eax, eax
    ret
  .elseif uMsg == WM_MOUSEMOVE
    .if dSmDrag != FALSE
      movsx eax, WORD ptr lParam[2]
      sub eax, sdSmGrab
      invoke SmDragTo, eax
    .endif
    xor eax, eax
    ret
  .elseif uMsg == WM_LBUTTONUP
    .if dSmDrag != FALSE
      mov dSmDrag, FALSE
      invoke ReleaseCapture
    .endif
    xor eax, eax
    ret
  .elseif uMsg == WM_CAPTURECHANGED
    mov dSmDrag, FALSE
  .elseif uMsg == WM_MOUSEWHEEL || uMsg == WM_MOUSEHWHEEL
    mov xcx, pSmDisplay
    .if xcx != NULL
      invoke SendMessage, [xcx].$Obj(EditorDisplay).View.hWnd, uMsg, wParam, lParam
      ret
    .endif
  .elseif uMsg == WM_DESTROY
    invoke KillTimer, hWnd, SM_TIMER
    invoke SmFree
    mov dSmVisible, FALSE
    mov hSmWnd, 0
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
ScrollMapProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmPrepare
; Purpose:    Check if the map can be shown for a Display and create the window.
; Arguments:  Arg1: -> EditorDisplay.
; Return:     eax = TRUE if the map can be shown.

SmPrepare proc uses xbx xsi pDisplay:POINTER
  local WC:WNDCLASSEX, cBuffer[16]:CHR

  .if dSmEnabled == SM_NONE
    mov dSmEnabled, TRUE
    invoke GetPrivateProfileString, addr szAppSection, addr szScrollMap, addr szTouchOn, \
                                    addr cBuffer, lengthof cBuffer, $ObjTmpl(Application).pIniFile
    invoke lstrcmpi, addr cBuffer, addr szTouchOff
    .if eax == 0
      mov dSmEnabled, FALSE
    .endif
  .endif
  .if dSmEnabled == FALSE
    xor eax, eax
    ret
  .endif
  mov xsi, pDisplay
  .if xsi != pSmDisplay
    invoke SmHide
    mov pSmDisplay, xsi
  .endif

  ;Nothing to scroll => no map
  lea xbx, [xsi].$Obj(EditorDisplay).View
  invoke EvVisCount, xbx
  .if eax <= [xsi].$Obj(EditorDisplay).View.dLineMaxFullVis
    xor eax, eax
    ret
  .endif

  .if hSmWnd == 0
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof(WNDCLASSEX)
    m2m WC.lpfnWndProc, offset ScrollMapProc, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    m2m WC.lpszClassName, offset szScrollMapClass, xax
    invoke RegisterClassEx, addr WC                     ;Fails harmlessly the second time
    invoke CreateWindowEx, WS_EX_LAYERED or WS_EX_NOACTIVATE or WS_EX_TOOLWINDOW, \
                           offset szScrollMapClass, NULL, WS_POPUP, 0, 0, 10, 10, \
                           $ObjTmpl(Application).hWnd, 0, hInstance, NULL
    mov hSmWnd, xax
    .if xax == 0
      ret
    .endif
  .endif
  mov eax, TRUE
  ret
SmPrepare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollMapScrolled
; Purpose:    The user has scrolled with the vertical scrollbar.
; Arguments:  Arg1: -> EditorDisplay.
; Return:     Nothing.

ScrollMapScrolled proc pDisplay:POINTER
  invoke SmPrepare, pDisplay
  .if eax != FALSE
    invoke GetTickCount
    mov dSmMoveTime, eax
    add eax, SM_LINGER_SCROLL
    mov dSmUntil, eax
    invoke SmShow, SM_NONE
  .endif
  ret
ScrollMapScrolled endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SbmCalc
; Purpose:    Collect the marks of all lines for the scrollbar.
; Arguments:  Arg1: -> EditorDisplay.
;             Arg2: -> SBM_DATA (result).
; Return:     Nothing.

SbmCalc proc uses xbx xdi xsi pDisplay:POINTER, pData:POINTER
  local Info:SCROLLBARINFO, dRows:DWORD, dCount:DWORD, dMark:DWORD, dIndex:DWORD, dVis:DWORD
  local pWrapView:POINTER

  mov xdi, pData
  invoke MemZero, xdi, sizeof(SBM_DATA)
  mov xsi, pDisplay
  invoke SmBarTrack, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, addr Info
  .if eax > SBM_ROWS
    mov eax, SBM_ROWS
  .endif
  mov dRows, eax
  mov [xdi].SBM_DATA.dRows, eax
  mov xbx, [xsi].$Obj(EditorDisplay).pOwner
  invoke EditorVisCountsUpdate, xbx
  m2m dCount, [xbx].$Obj(Editor).dVisLineCount, eax
  mov pWrapView, NULL
  .if [xsi].$Obj(EditorDisplay).View.pWrapTab != NULL
    lea xax, [xsi].$Obj(EditorDisplay).View
    mov pWrapView, xax
    invoke EvWrapSync, pWrapView
    invoke EvVisCount, pWrapView
    mov dCount, eax
  .endif
  .if dRows == 0 || dCount == 0
    ret
  .endif
  mov xsi, [xsi].$Obj(EditorDisplay).pResources
  .ColForEach [xbx].$Obj(Editor).Lines, dIndex
    m2m dVis, [xax].$Obj(EditorLine).dVisIndex, ecx
    invoke SmMarkGet, xsi, xax
    .if eax != 0
      mov dMark, eax
      .if pWrapView != NULL
        invoke EvWrapLineTop, pWrapView, dIndex
        mov dVis, eax
      .endif
      mov eax, dVis
      .if eax >= dCount
        mov eax, dCount
        dec eax
      .endif
      mul dRows
      div dCount
      lea xcx, [xdi].SBM_DATA.bRow
      add xcx, xax
      mov eax, dMark
      .if eax >= BIT00 SHL SBM_LINEMARK_SHIFT           ;Only one line mark per row
        and BYTE ptr [xcx], (1 SHL SBM_LINEMARK_SHIFT) - 1
      .endif
      or BYTE ptr [xcx], al
    .endif
  .ColNext
  ret
SbmCalc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SbmDraw
; Purpose:    Draw the marks over the scrollbar.
; Arguments:  Arg1: -> EditorDisplay.
;             Arg2: HDC of the scrollbar.
; Return:     Nothing.

SbmDraw proc uses xbx xdi xsi pDisplay:POINTER, hDC:HDC
  local Info:SCROLLBARINFO, sdWidth:SDWORD, sdMarkW:SDWORD, dMarkH:DWORD, Rct:RECT, pRes:POINTER, dMarks:DWORD
  local sdBoxW:SDWORD

  mov xsi, pDisplay
  mov xdi, [xsi].$Obj(EditorDisplay).pScrollMarks
  .if xdi == NULL
    ret
  .endif
  m2m pRes, [xsi].$Obj(EditorDisplay).pResources, xax
  invoke SmBarTrack, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, addr Info
  mov eax, Info.rcScrollBar.right
  sub eax, Info.rcScrollBar.left
  mov sdWidth, eax
  ;Same width as in the selection bar, max. 1/3 of the scrollbar
  xor edx, edx
  mov ecx, 3
  div ecx
  sMin eax, [xsi].$Obj(EditorDisplay).View.dMarkWidth, eax
  mov sdMarkW, eax
  shl eax, 1
  mov ecx, sdWidth
  sub ecx, eax
  sub ecx, 2
  sMin ecx, [xsi].$Obj(EditorDisplay).View.dBoxSize, ecx
  mov sdBoxW, ecx
  mov dMarkH, $32($invoke(AdeScale, 3))

  xor ebx, ebx
  .while ebx < [xdi].SBM_DATA.dRows
    lea xax, [xdi].SBM_DATA.bRow
    movzx eax, BYTE ptr [xax + xbx]
    .if eax != 0
      mov dMarks, eax
      mov eax, Info.dxyLineButton
      add eax, ebx
      mov Rct.top, eax
      add eax, dMarkH
      mov Rct.bottom, eax
      .ifBitSet dMarks, SBM_BOOKMARK
        mov eax, sdWidth
        sub eax, sdBoxW
        shr eax, 1
        mov Rct.left, eax
        add eax, sdBoxW
        mov Rct.right, eax
        invoke SbmFill, hDC, addr Rct, pRes, SBM_BOOKMARK
      .endif
      .ifBitSet dMarks, SBM_BREAKPOINT
        mov Rct.left, 0
        m2m Rct.right, sdMarkW, eax
        invoke SbmFill, hDC, addr Rct, pRes, SBM_BREAKPOINT
      .endif
      ;Not saved before saved
      mov eax, dMarks
      and eax, NOT (SBM_BREAKPOINT or SBM_BOOKMARK)
      .if eax != 0
        .if eax & SBM_DIRTY
          and eax, NOT SBM_SAVED
        .endif
        mov dMarks, eax
        mov eax, sdWidth
        mov Rct.right, eax
        sub eax, sdMarkW
        mov Rct.left, eax
        invoke SbmFill, hDC, addr Rct, pRes, dMarks
      .endif
    .endif
    inc ebx
  .endw
  ret
SbmDraw endp

SbmFill proc hDC:HDC, pRect:PRECT, pRes:POINTER, dMark:DWORD
  invoke SmMarkColor, pRes, dMark
  invoke SmDibColor, eax                                ;=> COLORREF
  invoke SetDCBrushColor, hDC, eax
  invoke GetStockObject, DC_BRUSH
  invoke FillRect, hDC, pRect, xax
  ret
SbmFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollMarksChanged
; Purpose:    The text or its marks may have changed: compare the marks a little later.
; Arguments:  Arg1: -> EditorDisplay.
; Return:     Nothing.

ScrollMarksChanged proc pDisplay:POINTER
  mov xcx, pDisplay
  mov xax, [xcx].$Obj(EditorDisplay).pScrollMarks
  .if xax != NULL && [xax].SBM_DATA.dPending == FALSE
    mov [xax].SBM_DATA.dPending, TRUE
    invoke SetTimer, [xcx].$Obj(EditorDisplay).ScrollBarVert.hWnd, SBM_TIMER, SBM_PERIOD, NULL
  .endif
  ret
ScrollMarksChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollBarProc
; Purpose:    Subclass procedure of the vertical scrollbar. dwRefData -> EditorDisplay.

ScrollBarProc proc uses xbx xdi xsi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  local PS:PAINTSTRUCT, Rct:RECT, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP, pNew:POINTER, Pnt:POINT

  mov xsi, dwRefData
  .if uMsg == WM_PAINT && wParam == 0
    ;Scrollbar and marks in one step: no flicker
    invoke BeginPaint, hWnd, addr PS
    mov xbx, xax
    invoke GetClientRect, hWnd, addr Rct
    .if xbx != 0 && Rct.right != 0 && Rct.bottom != 0
      mov hMemDC, $invoke(CreateCompatibleDC, xbx)
      mov hBmp, $invoke(CreateCompatibleBitmap, xbx, Rct.right, Rct.bottom)
      mov hPrvBmp, $invoke(SelectObject, hMemDC, hBmp)
      invoke DefSubclassProc, hWnd, WM_PRINTCLIENT, hMemDC, PRF_CLIENT
      invoke SbmDraw, xsi, hMemDC
      invoke BitBlt, xbx, 0, 0, Rct.right, Rct.bottom, hMemDC, 0, 0, SRCCOPY
      invoke SelectObject, hMemDC, hPrvBmp
      invoke DeleteObject, hBmp
      invoke DeleteDC, hMemDC
    .endif
    invoke EndPaint, hWnd, addr PS
    xor eax, eax
    ret

  .elseif uMsg == WM_TIMER && wParam == SBM_TIMER
    invoke KillTimer, hWnd, SBM_TIMER
    mov xdi, [xsi].$Obj(EditorDisplay).pScrollMarks
    .if xdi != NULL
      mov [xdi].SBM_DATA.dPending, FALSE
      MemAlloc sizeof(SBM_DATA)
      .if xax != NULL
        mov pNew, xax
        invoke SbmCalc, xsi, pNew
        invoke MemComp, xdi, pNew, sizeof(SBM_DATA)
        .if eax != 0
          mov xax, pNew
          mov [xsi].$Obj(EditorDisplay).pScrollMarks, xax
          mov pNew, xdi
          invoke InvalidateRect, hWnd, NULL, FALSE
          .if dSmVisible != FALSE && pSmDisplay == xsi
            invoke SmRender
          .endif
        .endif
        MemFree pNew
      .endif
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_SIZE
    invoke ScrollMarksChanged, xsi

  .elseif uMsg == WM_MOUSEMOVE
    .if dSmVisible == FALSE && dSmArmed == FALSE
      ;Windows also sends this message if the mouse was not moved
      invoke GetCursorPos, addr Pnt
      mov eax, Pnt.x
      mov ecx, Pnt.y
      .if eax != SmMousePt.x || ecx != SmMousePt.y
        invoke SmPrepare, xsi
        .if eax != FALSE
          mov dSmArmed, TRUE
          mov dSmArmTime, $32($invoke(GetTickCount))
          invoke SetTimer, hSmWnd, SM_TIMER, SM_PERIOD, NULL
        .endif
      .endif
    .endif

  .elseif uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset ScrollBarProc, SBM_SUBCLASS_ID
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
ScrollBarProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollMapAttach
; Purpose:    Connect a new EditorDisplay (its scrollbar exists).
; Arguments:  Arg1: -> EditorDisplay.
; Return:     Nothing.

ScrollMapAttach proc uses xsi pDisplay:POINTER
  mov xsi, pDisplay
  MemAlloc sizeof(SBM_DATA)
  mov [xsi].$Obj(EditorDisplay).pScrollMarks, xax
  .if xax != NULL
    invoke MemZero, xax, sizeof(SBM_DATA)
  .endif
  invoke SetWindowSubclass, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, offset ScrollBarProc, \
                            SBM_SUBCLASS_ID, xsi
  invoke ScrollMarksChanged, xsi
  ret
ScrollMapAttach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScrollMapDetach
; Purpose:    An EditorDisplay is destroyed.
; Arguments:  Arg1: -> EditorDisplay.
; Return:     Nothing.

ScrollMapDetach proc uses xsi pDisplay:POINTER
  mov xsi, pDisplay
  .if xsi == pSmDisplay
    invoke SmHide
    mov pSmDisplay, NULL
  .endif
  invoke IsWindow, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd
  .if eax != FALSE
    invoke KillTimer, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, SBM_TIMER
    invoke RemoveWindowSubclass, [xsi].$Obj(EditorDisplay).ScrollBarVert.hWnd, offset ScrollBarProc, \
                                 SBM_SUBCLASS_ID
  .endif
  .if [xsi].$Obj(EditorDisplay).pScrollMarks != NULL
    MemFree [xsi].$Obj(EditorDisplay).pScrollMarks
    mov [xsi].$Obj(EditorDisplay).pScrollMarks, NULL
  .endif
  ret
ScrollMapDetach endp
