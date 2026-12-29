; ==================================================================================================
; Title:      RadioDisplay.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioDisplay object: station, title, status and spectrum of the player.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - It draws on the owner drawn static control of the main dialog.
; ==================================================================================================


RD_BARS           equ   24                              ;Spectrum bars

RD_CLR_BACK       equ   $RGB(27,36,48)
RD_CLR_STATION    equ   $RGB(255,255,255)
RD_CLR_ARTIST     equ   $RGB(235,240,245)
RD_CLR_TITLE      equ   $RGB(200,210,220)
RD_CLR_STATUS     equ   $RGB(70,205,190)
RD_CLR_BAR        equ   $RGB(70,205,190)
RD_CLR_BAR_OFF    equ   $RGB(48,62,79)
RD_CLR_ARROW      equ   $RGB(126,147,168)

RD_BUTTON         equ   20                              ;Size of the arrow at 96 DPI
RD_BTN_MARGIN     equ   7                               ;Distance to the right edge
RD_BTN_GAP        equ   3                               ;Between the buttons
RD_BTN_SPACE      equ   22                              ;Taken from the texts
RD_MUTED_CY       equ   22                              ;Height of "Muted", taken from the bars

RD_TOUCH_BUTTON   equ   52                              ;The same in the touch mode
RD_TOUCH_GAP      equ   8                               ;Between buttons and edges
RD_TOUCH_BARS     equ   112                             ;Highest bar
RD_CLR_SIGN       equ   $RGB(220,230,239)

RD_BTN_NONE       equ   0                               ;Buttons of the display
RD_BTN_FOLD       equ   1                               ;Arrow
RD_BTN_MUTE       equ   2                               ;Loudspeaker, only in the compact view

RD_ZOOM           equ   4                               ;The arrow is drawn larger, for smooth edges


; --------------------------------------------------------------------------------------------------
; Object:     RadioDisplay
; Purpose:    Show the state of the player.

Object RadioDisplay,, Primer
  RedefineMethod    Done
  VirtualMethod     Draw,           HDC, PRECT                  ;Destination, -> rectangle
  StaticMethod      DrawButton,     HDC, DWORD, DWORD, DWORD    ;DC, width, bottom, DPI
  StaticMethod      DrawMute,       HDC, DWORD                  ;DC, DPI
  StaticMethod      DropFonts
  VirtualMethod     GetTip,         POINTER                     ;-> NMTTDISPINFO
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, static control
  StaticMethod      OnButton,       DWORD                       ;Position as in lParam
  StaticMethod      SetButton,      DWORD, DWORD                ;Button under the mouse, pressed button
  StaticMethod      SetMute,        DWORD                       ;TRUE = muted
  VirtualMethod     SetNote,        PSTRING                     ;Shown in place of the status
  VirtualMethod     SetSpectrum,    POINTER                     ;-> 512 REAL4 or NULL
  VirtualMethod     SetStation,     PSTRING
  VirtualMethod     SetStatus,      PSTRING
  VirtualMethod     SetTimer,       PSTRING                     ;Right of the status, may be empty
  VirtualMethod     SetTitle,       PSTRING, PSTRING            ;-> Artist, -> song
  StaticMethod      SetTipArea,     PRECT                       ;-> Rectangle of the texts
  StaticMethod      Update

  DefineVariable    hWnd,           HWND,       0
  DefineVariable    hFontStation,   HFONT,      0
  DefineVariable    hFontArtist,    HFONT,      0
  DefineVariable    hFontText,      HFONT,      0
  DefineVariable    hFontStatus,    HFONT,      0               ;Only in the touch mode
  DefineVariable    hTip,           HWND,       0               ;Shows texts that do not fit
  DefineVariable    dCut,           DWORD,      FALSE           ;TRUE = a text does not fit
  DefineVariable    TipRct,         RECT,       {}
  DefineVariable    dCompact,       DWORD,      FALSE           ;The arrow points down
  DefineVariable    dHot,           DWORD,      RD_BTN_NONE
  DefineVariable    dDown,          DWORD,      RD_BTN_NONE
  DefineVariable    BtnRct,         RECT,       {}
  DefineVariable    MuteRct,        RECT,       {}              ;Empty in the full view
  DefineVariable    dMuted,         DWORD,      FALSE
  DefineVariable    dFocus,         DWORD,      FALSE           ;TRUE = the keyboard uses the loudspeaker
  DefineVariable    dTipView,       DWORD,      FALSE           ;View of the tooltips
  DefineVariable    hIcon,          HICON,      0               ;Loudspeaker
  DefineVariable    dIconID,        DWORD,      0
  DefineVariable    cNote,          CHR,        MAX_NAME_CHARS dup(0)
  DefineVariable    dFontDpi,       DWORD,      0               ;DPI of both fonts
  DefineVariable    dBars,          DWORD,      RD_BARS dup(0)  ;Bar heights [0..100]
  DefineVariable    cStation,       CHR,        MAX_NAME_CHARS dup(0)
  DefineVariable    cArtist,        CHR,        MAX_TITLE_CHARS dup(0)
  DefineVariable    cSong,          CHR,        MAX_TITLE_CHARS dup(0)
  DefineVariable    cStatus,        CHR,        MAX_NAME_CHARS dup(0)
  DefineVariable    cTimer,         CHR,        MAX_TIMER_CHARS dup(0)
  DefineVariable    cTip,           CHR,        MAX_NAME_CHARS + 2*MAX_TITLE_CHARS + 8 dup(0)
ObjectEnd


% include &ObjPath&DpiSupport.inc

DisplayText       proto :HDC, :PSTRING, :PRECT, :DWORD

.const
;Last FFT bin of each bar, about logarithmic up to 16 kHz (1 bin = 43 Hz at 44.1 kHz)
BarBins   dd  1, 2, 3, 4, 5, 6, 8, 10, 13, 16, 20, 25, 32, 40, 50, 62, 78, 97, 121, 151, 189, 236, 295, 370
r4Scale   REAL4 300.0
CStr szRdMuted, "Muted"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  DisplayText
; Purpose:    Draw a text, with an ellipsis if it does not fit.
; Arguments:  Arg1: DC.
;             Arg2: -> Text.
;             Arg3: -> RECT.
;             Arg4: DT_SINGLELINE or DT_WORDBREAK or DT_EDITCONTROL.
; Return:     eax = TRUE if it does not fit.

DisplayText proc uses xbx xdi hDC:HDC, pText:PSTRING, pRect:PRECT, dFormat:DWORD
  local Rct:RECT, dCalc:DWORD

  mov xbx, pRect
  mov edi, dFormat
  or edi, DT_NOPREFIX
  s2s Rct, RECT ptr [xbx], xax, xcx, xdx, xmm0, xmm1
  mov dCalc, edi
  or dCalc, DT_CALCRECT
  invoke DrawText, hDC, pText, -1, addr Rct, dCalc
  or edi, DT_END_ELLIPSIS
  invoke DrawText, hDC, pText, -1, xbx, edi
  xor eax, eax
  mov ecx, Rct.right
  mov edx, Rct.bottom
  .if SDWORD ptr ecx > [xbx].RECT.right || SDWORD ptr edx > [xbx].RECT.bottom
    inc eax
  .endif
  ret
DisplayText endp

; ==================================================================================================
;    RadioDisplay implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method RadioDisplay.Done, uses xsi
  SetObject xsi
  OCall xsi.DropFonts
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.Draw
; Purpose:    Draw the display. A memory DC is used to avoid flicker.
; Arguments:  Arg1: Destination DC.
;             Arg2: -> RECT.
; Return:     Nothing.

Method RadioDisplay.Draw, uses xbx xdi xsi, hDC:HDC, pRect:PRECT
  local hMemDC:HDC, hBmp:HBITMAP, hPrevBmp:HANDLE, hPrevFont:HANDLE
  local cLine[MAX_QUERY_CHARS]:CHR, dLine:DWORD
  local Rct:RECT, BarRct:RECT, dWidth:DWORD, dHeight:DWORD, dDpi:DWORD
  local dMargin:DWORD, dBarStep:DWORD, dBarWidth:DWORD, dBarMax:DWORD, dBarLeft:DWORD, dBarBottom:DWORD
  local TimRct:RECT, dCyStation:DWORD, dCyArtist:DWORD, dCyText:DWORD, dTextLeft:DWORD, dTextTop:DWORD
  local dTextStation:DWORD, dTextLine:DWORD, dTextStatus:DWORD, dTextBottom:DWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov dWidth, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov dHeight, eax

  mov dDpi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  mov dCyStation, 24                                    ;Font heights
  mov dCyArtist, 15
  mov dCyText, 14
  mov dTextLeft, 14                                     ;Positions, see Radio.rc
  mov dTextTop, 12
  mov dTextStation, 34                                  ;Heights of the lines
  mov dTextLine, 21
  mov dTextStatus, 20
  mov dTextBottom, 14
  .if dTouchDpi != 0
    m2m dDpi, dTouchDpi, eax
    mov dCyStation, 28
    mov dCyArtist, 18
    mov dCyText, 17
    mov dTextLeft, 18
    mov dTextTop, 14
    mov dTextStation, 43
    mov dTextLine, 25
    mov dTextStatus, 23
  .endif
  mov eax, dDpi
  .if eax != [xsi].dFontDpi
    OCall xsi.DropFonts
    m2m [xsi].dFontDpi, dDpi, eax
    invoke MulDiv, dCyStation, dDpi, 96
    neg eax
    invoke CreateFont, eax, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                       DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
    mov [xsi].hFontStation, xax
    invoke MulDiv, dCyArtist, dDpi, 96
    neg eax
    invoke CreateFont, eax, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                       DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
    mov [xsi].hFontArtist, xax
    invoke MulDiv, dCyText, dDpi, 96
    neg eax
    invoke CreateFont, eax, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                       DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
    mov [xsi].hFontText, xax
    .if dTouchDpi != 0
      invoke MulDiv, 16, dDpi, 96
      neg eax
      invoke CreateFont, eax, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, \
                         DEFAULT_PITCH or FF_SWISS, $OfsCStr("Segoe UI")
      mov [xsi].hFontStatus, xax
    .endif
  .endif

  mov hMemDC, $invoke(CreateCompatibleDC, hDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hDC, dWidth, dHeight)
  mov hPrevBmp, $invoke(SelectObject, hMemDC, hBmp)

  m2z Rct.left
  m2z Rct.top
  m2m Rct.right, dWidth, eax
  m2m Rct.bottom, dHeight, eax
  invoke SetDCBrushColor, hMemDC, RD_CLR_BACK
  invoke GetStockObject, DC_BRUSH
  mov xdi, xax                                          ;xdi = brush for all rectangles
  invoke FillRect, hMemDC, addr Rct, xdi

  ;Spectrum on the right side
  mov dMargin, $32($invoke(MulDiv, 14, dDpi, 96))
  mov dBarStep, $32($invoke(MulDiv, 6, dDpi, 96))
  mov dBarWidth, $32($invoke(MulDiv, 4, dDpi, 96))
  mov eax, dBarStep
  imul eax, eax, RD_BARS
  mov ecx, dWidth
  sub ecx, dMargin
  sub ecx, eax
  mov dBarLeft, ecx
  invoke MulDiv, RD_BTN_SPACE, dDpi, 96
  sub dBarLeft, eax
  mov eax, dHeight
  sub eax, dMargin
  mov dBarBottom, eax
  sub eax, dMargin
  mov dBarMax, eax
  .if [xsi].dMuted != FALSE
    invoke MulDiv, RD_MUTED_CY, dDpi, 96
    sub dBarMax, eax
  .endif
  .if dTouchDpi != 0                                    ;24 bars, right side at 76, bottom at 18
    mov dBarStep, $32($invoke(MulDiv, 7, dDpi, 96))
    mov ecx, eax
    imul ecx, ecx, RD_BARS - 1
    add ecx, dBarWidth
    mov dBarLeft, ecx
    invoke MulDiv, 76, dDpi, 96
    add eax, dBarLeft
    mov ecx, dWidth
    sub ecx, eax
    mov dBarLeft, ecx
    invoke MulDiv, 18, dDpi, 96
    mov ecx, dHeight
    sub ecx, eax
    mov dBarBottom, ecx
    mov eax, 10
    .if [xsi].dMuted != FALSE
      mov eax, 36
    .endif
    invoke MulDiv, eax, dDpi, 96
    mov ecx, dBarBottom
    sub ecx, eax
    mov dBarMax, ecx
    invoke MulDiv, RD_TOUCH_BARS, dDpi, 96
    .if SDWORD ptr eax < dBarMax
      mov dBarMax, eax
    .endif
  .endif
  xor ebx, ebx
  .while ebx < RD_BARS
    mov eax, ebx
    imul eax, dBarStep
    add eax, dBarLeft
    mov BarRct.left, eax
    add eax, dBarWidth
    mov BarRct.right, eax
    m2m BarRct.bottom, dBarBottom, eax
    invoke MulDiv, [xsi].dBars[xbx*sizeof(DWORD)], dBarMax, 100
    .if eax == 0
      invoke SetDCBrushColor, hMemDC, RD_CLR_BAR_OFF
      mov eax, dBarWidth
      shr eax, 1                                        ;A thin base line
    .else
      mov BarRct.top, eax
      mov ecx, RD_CLR_BAR
      .if [xsi].dMuted != FALSE
        mov ecx, RD_CLR_ARROW                           ;It plays, but nobody hears it
      .endif
      mov eax, ecx
      invoke SetDCBrushColor, hMemDC, eax
      mov eax, BarRct.top
    .endif
    mov ecx, dBarBottom
    sub ecx, eax
    mov BarRct.top, ecx
    invoke FillRect, hMemDC, addr BarRct, xdi
    inc ebx
  .endw

  mov eax, dBarBottom
  .if dTouchDpi != 0
    invoke MulDiv, RD_TOUCH_GAP, dDpi, 96
    mov ecx, dHeight
    sub ecx, eax
    mov eax, ecx
  .endif
  OCall xsi.DrawButton, hMemDC, dWidth, eax, dDpi
  OCall xsi.DrawMute, hMemDC, dDpi

  ;Texts on the left side
  invoke SetBkMode, hMemDC, TRANSPARENT
  .if [xsi].dMuted != FALSE                             ;Over the bars, at the right
    mov hPrevFont, $invoke(SelectObject, hMemDC, [xsi].hFontArtist)
    m2m TimRct.left, dBarLeft, eax
    mov eax, BarRct.right
    mov TimRct.right, eax
    invoke MulDiv, 10, dDpi, 96
    mov TimRct.top, eax
    invoke MulDiv, 30, dDpi, 96
    mov TimRct.bottom, eax
    invoke SetTextColor, hMemDC, RD_CLR_ARTIST
    mov pTrFormat, $invoke(AppTrStr, offset szRdMuted)
    invoke DrawText, hMemDC, pTrFormat, -1, addr TimRct, DT_SINGLELINE or DT_RIGHT or DT_NOPREFIX or DT_NOCLIP
    invoke SelectObject, hMemDC, hPrevFont
  .endif
  mov hPrevFont, $invoke(SelectObject, hMemDC, [xsi].hFontStation)
  mov Rct.left, $32($invoke(MulDiv, dTextLeft, dDpi, 96))
  mov Rct.top, $32($invoke(MulDiv, dTextTop, dDpi, 96))
  mov eax, dBarLeft
  sub eax, dMargin
  mov Rct.right, eax
  mov ebx, $32($invoke(MulDiv, dTextStation, dDpi, 96))
  add ebx, Rct.top
  mov Rct.bottom, ebx
  invoke SetTextColor, hMemDC, RD_CLR_STATION
  invoke DisplayText, hMemDC, addr [xsi].cStation, addr Rct, DT_SINGLELINE
  mov [xsi].dCut, eax
  mov Rct.top, ebx
  invoke MulDiv, dTextBottom, dDpi, 96
  mov ecx, dHeight
  sub ecx, eax
  mov Rct.bottom, ecx
  mov dTextBottom, ecx                                  ;Now the position
  invoke MulDiv, dTextStatus, dDpi, 96
  sub Rct.bottom, eax                                   ;The last line is for the status
  mov dLine, $32($invoke(MulDiv, dTextLine, dDpi, 96))
  .if [xsi].cArtist[0] == 0                             ;Not separated: as many lines as there are
    invoke SelectObject, hMemDC, [xsi].hFontText
    invoke SetTextColor, hMemDC, RD_CLR_TITLE
    invoke DisplayText, hMemDC, addr [xsi].cSong, addr Rct, DT_WORDBREAK or DT_EDITCONTROL
    or [xsi].dCut, eax
  .else
    mov eax, Rct.bottom
    sub eax, Rct.top
    mov ecx, dLine
    add ecx, ecx
    .if SDWORD ptr eax >= ecx
      invoke SelectObject, hMemDC, [xsi].hFontArtist
      invoke SetTextColor, hMemDC, RD_CLR_ARTIST
      invoke DisplayText, hMemDC, addr [xsi].cArtist, addr Rct, DT_SINGLELINE
      or [xsi].dCut, eax
      mov eax, dLine
      add Rct.top, eax
      invoke SelectObject, hMemDC, [xsi].hFontText
      invoke SetTextColor, hMemDC, RD_CLR_TITLE
      invoke DisplayText, hMemDC, addr [xsi].cSong, addr Rct, DT_SINGLELINE
      or [xsi].dCut, eax
    .else                                               ;Low monitor: only one line left
      invoke TitleJoin, addr [xsi].cArtist, $OfsCStr(" - "), addr [xsi].cSong, addr cLine
      invoke SelectObject, hMemDC, [xsi].hFontText
      invoke SetTextColor, hMemDC, RD_CLR_TITLE
      invoke DisplayText, hMemDC, addr cLine, addr Rct, DT_SINGLELINE
      or [xsi].dCut, eax
    .endif
  .endif

  invoke SetTextColor, hMemDC, RD_CLR_STATUS
  .if [xsi].hFontStatus != 0
    invoke SelectObject, hMemDC, [xsi].hFontStatus
  .endif
  m2m Rct.top, Rct.bottom, eax
  m2m Rct.bottom, dTextBottom, eax
  lea xbx, [xsi].cStatus
  .if [xsi].cNote[0] != 0
    lea xbx, [xsi].cNote
  .endif
  .if [xsi].cTimer[0] != 0                              ;At the right side, the status gets the rest
    .if [xsi].hFontStatus == 0
      invoke SelectObject, hMemDC, [xsi].hFontText
    .endif
    invoke SetRectEmpty, addr TimRct
    invoke DrawText, hMemDC, addr [xsi].cTimer, -1, addr TimRct, DT_SINGLELINE or DT_NOPREFIX or DT_CALCRECT
    mov eax, Rct.right
    sub eax, TimRct.right
    mov TimRct.left, eax
    m2m TimRct.right, Rct.right, ecx
    m2m TimRct.top, Rct.top, ecx
    m2m TimRct.bottom, Rct.bottom, ecx
    mov Rct.right, eax
    invoke MulDiv, 10, dDpi, 96
    sub Rct.right, eax
    invoke SetTextColor, hMemDC, RD_CLR_BAR
    invoke DrawText, hMemDC, addr [xsi].cTimer, -1, addr TimRct, DT_SINGLELINE or DT_BOTTOM or DT_NOPREFIX
    invoke SetTextColor, hMemDC, RD_CLR_STATUS
  .endif
  invoke DrawText, hMemDC, xbx, -1, addr Rct, \
                   DT_SINGLELINE or DT_BOTTOM or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke SelectObject, hMemDC, hPrevFont

  m2z Rct.left
  m2z Rct.top
  OCall xsi.SetTipArea, addr Rct
  mov xbx, pRect
  invoke BitBlt, hDC, [xbx].RECT.left, [xbx].RECT.top, dWidth, dHeight, hMemDC, 0, 0, SRCCOPY
  invoke SelectObject, hMemDC, hPrevBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hMemDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.DrawButton
; Purpose:    Draw the arrow that folds the window and remember its place.
; Arguments:  Arg1: DC.
;             Arg2: Width of the display.
;             Arg3: Bottom of the arrow.
;             Arg4: DPI.
; Return:     Nothing.

Method RadioDisplay.DrawButton, uses xbx xdi xsi, hDC:HDC, dWidth:DWORD, dBottom:DWORD, dDpi:DWORD
  local hZoomDC:HDC, hBmp:HBITMAP, hPrevBmp:HANDLE, hPen:HANDLE, hPrevPen:HANDLE, dSize:DWORD, Rct:RECT
  local Points[3]:POINT, Log:LOGBRUSH, dColor:DWORD, dBack:DWORD, dTip:DWORD, dPen:DWORD

  SetObject xsi
  mov ebx, RD_BUTTON
  mov edi, RD_BTN_MARGIN
  .if dTouchDpi != 0
    mov ebx, RD_TOUCH_BUTTON
    mov edi, RD_TOUCH_GAP
  .endif
  mov dSize, $32($invoke(MulDiv, ebx, dDpi, 96))
  invoke MulDiv, edi, dDpi, 96
  mov ecx, dWidth
  sub ecx, eax
  mov [xsi].BtnRct.right, ecx
  sub ecx, dSize
  mov [xsi].BtnRct.left, ecx
  mov ecx, dBottom
  mov [xsi].BtnRct.bottom, ecx
  sub ecx, dSize
  mov [xsi].BtnRct.top, ecx

  mov dColor, RD_CLR_ARROW
  mov dBack, RD_CLR_BACK
  .if dTouchDpi != 0                                    ;Always visible as a button
    mov dColor, RD_CLR_SIGN
    mov dBack, RD_CLR_BAR_OFF
  .endif
  .if [xsi].dHot == RD_BTN_FOLD
    mov dColor, RD_CLR_STATION
    mov dBack, RD_CLR_BAR_OFF
    .if [xsi].dDown == RD_BTN_FOLD
      mov dColor, RD_CLR_BACK
      mov dBack, RD_CLR_BAR
    .endif
  .endif

  mov ebx, dSize
  imul ebx, ebx, RD_ZOOM                                ;ebx = size of the large drawing
  mov hZoomDC, $invoke(CreateCompatibleDC, hDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hDC, ebx, ebx)
  mov hPrevBmp, $invoke(SelectObject, hZoomDC, hBmp)
  m2z Rct.left
  m2z Rct.top
  mov Rct.right, ebx
  mov Rct.bottom, ebx
  invoke SetDCBrushColor, hZoomDC, dBack
  mov xdi, $invoke(GetStockObject, DC_BRUSH)
  invoke FillRect, hZoomDC, addr Rct, xdi

  ;Arrow on a grid of 20 units, up: 5,12  10,7  15,12
  mov edi, 12
  mov dTip, 7
  .if [xsi].dCompact != FALSE
    mov edi, 8
    mov dTip, 13
  .endif
  mov Points[0*sizeof(POINT)].x, $32($invoke(MulDiv, ebx, 5, 20))
  mov Points[1*sizeof(POINT)].x, $32($invoke(MulDiv, ebx, 10, 20))
  mov Points[2*sizeof(POINT)].x, $32($invoke(MulDiv, ebx, 15, 20))
  mov Points[0*sizeof(POINT)].y, $32($invoke(MulDiv, ebx, edi, 20))
  mov Points[2*sizeof(POINT)].y, eax
  mov Points[1*sizeof(POINT)].y, $32($invoke(MulDiv, ebx, dTip, 20))
  mov dPen, $32($invoke(MulDiv, ebx, 2, 20))
  mov Log.lbStyle, BS_SOLID
  m2m Log.lbColor, dColor, eax
  m2z Log.lbHatch
  mov hPen, $invoke(ExtCreatePen, PS_GEOMETRIC or PS_SOLID or PS_ENDCAP_ROUND or PS_JOIN_ROUND, dPen, addr Log, 0, NULL)
  mov hPrevPen, $invoke(SelectObject, hZoomDC, hPen)
  invoke Polyline, hZoomDC, addr Points, 3
  invoke SelectObject, hZoomDC, hPrevPen
  invoke DeleteObject, hPen

  invoke SetStretchBltMode, hDC, HALFTONE
  invoke SetBrushOrgEx, hDC, 0, 0, NULL
  invoke StretchBlt, hDC, [xsi].BtnRct.left, [xsi].BtnRct.top, dSize, dSize, hZoomDC, 0, 0, ebx, ebx, SRCCOPY
  invoke SelectObject, hZoomDC, hPrevBmp
  invoke DeleteObject, hBmp
  invoke DeleteDC, hZoomDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.DrawMute
; Purpose:    Draw the loudspeaker over the arrow and remember its place. The full view has its own button.
; Arguments:  Arg1: DC.
;             Arg2: DPI.
; Return:     Nothing.

Method RadioDisplay.DrawMute, uses xbx xdi xsi, hDC:HDC, dDpi:DWORD
  local dGap:DWORD, dIcon:DWORD, pID:POINTER, Rct:RECT

  SetObject xsi
  .if [xsi].dCompact == FALSE
    invoke SetRectEmpty, addr [xsi].MuteRct
    ExitMethod
  .endif
  mov ebx, RD_BTN_GAP
  .if dTouchDpi != 0
    mov ebx, RD_TOUCH_GAP
  .endif
  mov dGap, $32($invoke(MulDiv, ebx, dDpi, 96))
  s2s [xsi].MuteRct, [xsi].BtnRct, xax, xcx, xdx, xmm0, xmm1
  mov eax, [xsi].BtnRct.top
  sub eax, dGap
  mov [xsi].MuteRct.bottom, eax
  sub eax, [xsi].BtnRct.bottom
  add eax, [xsi].BtnRct.top
  mov ecx, [xsi].BtnRct.top
  sub ecx, dGap
  add ecx, [xsi].BtnRct.top
  sub ecx, [xsi].BtnRct.bottom
  mov [xsi].MuteRct.top, ecx

  mov dIcon, IDI_MENU_LIGHT + RXI_SOUND
  .if [xsi].dMuted != FALSE
    mov dIcon, IDI_MENU_LIGHT + RXI_MUTE
  .endif
  mov ebx, RD_CLR_BACK
  .if dTouchDpi != 0
    mov ebx, RD_CLR_BAR_OFF
  .endif
  .if [xsi].dHot == RD_BTN_MUTE
    mov ebx, RD_CLR_BAR_OFF
    .if [xsi].dDown == RD_BTN_MUTE
      mov ebx, RD_CLR_BAR
      sub dIcon, IDI_MENU_LIGHT - IDI_MENU              ;Dark on the bright color
    .endif
  .endif
  invoke SetDCBrushColor, hDC, ebx
  mov xdi, $invoke(GetStockObject, DC_BRUSH)
  invoke FillRect, hDC, addr [xsi].MuteRct, xdi

  mov ebx, RXM_ICON_SIZE
  .if dTouchDpi != 0
    mov ebx, 24
  .endif
  mov ebx, $32($invoke(MulDiv, ebx, dDpi, 96))
  mov eax, dIcon
  .if eax != [xsi].dIconID
    .if [xsi].hIcon != 0
      invoke DestroyIcon, [xsi].hIcon
      mov [xsi].hIcon, 0
    .endif
    m2m [xsi].dIconID, dIcon, eax
    mov pID, xax
    invoke LoadIconWithScaleDown, hInstance, pID, ebx, ebx, addr [xsi].hIcon
  .endif
  .if [xsi].hIcon != 0
    mov eax, [xsi].MuteRct.right
    sub eax, [xsi].MuteRct.left
    sub eax, ebx
    sar eax, 1
    mov Rct.left, eax
    mov Rct.top, eax
    mov eax, [xsi].MuteRct.left
    add Rct.left, eax
    mov eax, [xsi].MuteRct.top
    add Rct.top, eax
    invoke DrawIconEx, hDC, Rct.left, Rct.top, [xsi].hIcon, ebx, ebx, 0, 0, DI_NORMAL
  .endif
  .if [xsi].dFocus != FALSE
    invoke SetDCBrushColor, hDC, RD_CLR_STATUS
    invoke FrameRect, hDC, addr [xsi].MuteRct, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.DropFonts
; Purpose:    Release the fonts and the icon.
; Arguments:  None.
; Return:     Nothing.

Method RadioDisplay.DropFonts, uses xsi
  SetObject xsi
  .if [xsi].hFontStation != 0
    invoke DeleteObject, [xsi].hFontStation
    mov [xsi].hFontStation, 0
  .endif
  .if [xsi].hFontArtist != 0
    invoke DeleteObject, [xsi].hFontArtist
    mov [xsi].hFontArtist, 0
  .endif
  .if [xsi].hFontText != 0
    invoke DeleteObject, [xsi].hFontText
    mov [xsi].hFontText, 0
  .endif
  .if [xsi].hFontStatus != 0
    invoke DeleteObject, [xsi].hFontStatus
    mov [xsi].hFontStatus, 0
  .endif
  .if [xsi].hIcon != 0
    invoke DestroyIcon, [xsi].hIcon
    mov [xsi].hIcon, 0
  .endif
  m2z [xsi].dIconID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.GetTip
; Purpose:    Return the whole text for the tooltip, or nothing if all is visible.
; Arguments:  Arg1: -> NMTTDISPINFO.
; Return:     Nothing.

Method RadioDisplay.GetTip, uses xbx xsi, pInfo:POINTER
  SetObject xsi
  mov xbx, pInfo
  m2z [xsi].cTip[0]
  .if [xbx].NMHDR.idFrom == 2                           ;Arrow
    .if [xsi].dCompact == FALSE
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Compact view (F11)")
    .else
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Full view (F11)")
    .endif
  .elseif [xbx].NMHDR.idFrom != 1                       ;Loudspeaker: here or beside the slider
    xor eax, eax
    .if [xbx].NMHDR.idFrom != 3                         ;Buttons are known by their HANDLE
      invoke GetDlgCtrlID, HWND ptr [xbx].NMHDR.idFrom
    .endif
    .if eax == IDC_BTN_VOL_DOWN
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Volume down")
    .elseif eax == IDC_BTN_VOL_UP
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Volume up")
    .elseif [xsi].dMuted != FALSE
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Unmute (Ctrl+M)")
    .else
      invoke AppTrCopy, addr [xsi].cTip, $OfsCStr("Mute (Ctrl+M)")
    .endif
  .elseif [xsi].dCut != FALSE
    invoke StrCopy, addr [xsi].cTip, addr [xsi].cStation
    .if [xsi].cArtist[0] != 0
      invoke StrCat, addr [xsi].cTip, $OfsCStr(13, 10)
      invoke StrCat, addr [xsi].cTip, addr [xsi].cArtist
    .endif
    .if [xsi].cSong[0] != 0
      invoke StrCat, addr [xsi].cTip, $OfsCStr(13, 10)
      invoke StrCat, addr [xsi].cTip, addr [xsi].cSong
    .endif
  .endif
  lea xax, [xsi].cTip
  mov [xbx].NMTTDISPINFO.lpszText, xax
  m2z [xbx].NMTTDISPINFO.hinst
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Owner drawn static control.
; Return:     Nothing.

Method RadioDisplay.Init, uses xbx xsi, pOwner:POINTER, hStatic:HWND
  local Tool:TOOLINFO

  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].hWnd, hStatic, xax
  invoke GetParent, hStatic
  mov xbx, xax
  invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("tooltips_class32"), NULL, \
                         WS_POPUP or TTS_ALWAYSTIP or TTS_NOPREFIX, CW_USEDEFAULT, CW_USEDEFAULT, \
                         CW_USEDEFAULT, CW_USEDEFAULT, xbx, 0, hInstance, NULL
  mov [xsi].hTip, xax
  .if xax != 0
    invoke MemZero, addr Tool, sizeof(Tool)
    mov Tool.cbSize, sizeof(Tool)
    mov Tool.uFlags, TTF_SUBCLASS                       ;The static control lets the mouse through
    mov Tool.hwnd, xbx
    mov Tool.uId, 1
    mov Tool.lpszText, LPSTR_TEXTCALLBACK
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    mov Tool.uId, 2                                     ;Arrow
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    mov Tool.uId, 3                                     ;Loudspeaker
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    mov Tool.uFlags, TTF_SUBCLASS or TTF_IDISHWND       ;  and the button beside the slider
    mov Tool.uId, $invoke(GetDlgItem, xbx, IDC_BTN_MUTE)
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    mov Tool.uId, $invoke(GetDlgItem, xbx, IDC_BTN_VOL_DOWN)
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    mov Tool.uId, $invoke(GetDlgItem, xbx, IDC_BTN_VOL_UP)
    invoke SendMessage, [xsi].hTip, TTM_ADDTOOL, 0, addr Tool
    invoke SendMessage, [xsi].hTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioDisplay.OnButton, SetButton, SetNote
; Purpose:    State of the buttons, short text in place of the status.
; Arguments:  OnButton:  Arg1: Position as in the lParam of the mouse messages.
;             SetButton: Arg1: Button under the mouse. Arg2: Pressed button.
;             SetNote:   Arg1: -> Text, empty = status again.
; Return:     OnButton: eax = RD_BTN_xxx.

Method RadioDisplay.OnButton, uses xsi, dPos:DWORD
  SetObject xsi
  mov edx, dPos
  movsx ecx, dx
  sar edx, 16
  xor eax, eax
  .if SDWORD ptr ecx >= [xsi].BtnRct.left && SDWORD ptr ecx < [xsi].BtnRct.right && \
      SDWORD ptr edx >= [xsi].BtnRct.top && SDWORD ptr edx < [xsi].BtnRct.bottom
    mov eax, RD_BTN_FOLD
  .elseif SDWORD ptr ecx >= [xsi].MuteRct.left && SDWORD ptr ecx < [xsi].MuteRct.right && \
      SDWORD ptr edx >= [xsi].MuteRct.top && SDWORD ptr edx < [xsi].MuteRct.bottom && [xsi].dCompact != FALSE
    mov eax, RD_BTN_MUTE
  .endif
MethodEnd

Method RadioDisplay.SetButton, uses xsi, dIsHot:DWORD, dIsDown:DWORD
  SetObject xsi
  mov eax, dIsHot
  mov ecx, dIsDown
  .if eax != [xsi].dHot || ecx != [xsi].dDown
    mov [xsi].dHot, eax
    mov [xsi].dDown, ecx
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
MethodEnd

Method RadioDisplay.SetMute, uses xsi, dOn:DWORD
  SetObject xsi
  m2m [xsi].dMuted, dOn, eax
  .if [xsi].hTip != 0
    invoke SendMessage, [xsi].hTip, TTM_POP, 0, 0       ;"Mute" or "Unmute"
  .endif
  OCall xsi.Update
MethodEnd

Method RadioDisplay.SetNote, uses xsi, pText:PSTRING
  SetObject xsi
  invoke AppTrStr, pText
  invoke StrCCopy, addr [xsi].cNote, xax, MAX_NAME_CHARS - 1
  OCall xsi.Update
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.SetSpectrum
; Purpose:    Set the bars. They rise at once and fall slowly.
; Arguments:  Arg1: -> 512 REAL4 values, or NULL for silence.
; Return:     eax = TRUE if at least one bar is visible.

Method RadioDisplay.SetSpectrum, uses xbx xdi xsi, pData:POINTER
  local dVisible:DWORD, dChanged:DWORD

  SetObject xsi
  m2z dVisible
  m2z dChanged
  mov xdi, pData
  mov edx, 1                                            ;Current bin, bin 0 is the DC part
  xor ebx, ebx
  .while ebx < RD_BARS
    xor eax, eax
    .if xdi != NULL
      xorps xmm0, xmm0
      lea xcx, BarBins
      mov ecx, [xcx + xbx*sizeof(DWORD)]
      .while edx <= ecx
        maxss xmm0, REAL4 ptr [xdi + xdx*sizeof(REAL4)]
        inc edx
      .endw
      sqrtss xmm0, xmm0                                 ;Make the quiet parts visible
      mulss xmm0, r4Scale
      cvttss2si eax, xmm0
      .if eax > 100
        mov eax, 100
      .endif
    .endif
    mov ecx, [xsi].dBars[xbx*sizeof(DWORD)]
    .if ecx > 6
      sub ecx, 6
    .else
      xor ecx, ecx
    .endif
    .if eax < ecx
      mov eax, ecx
    .endif
    .if eax != [xsi].dBars[xbx*sizeof(DWORD)]
      mov [xsi].dBars[xbx*sizeof(DWORD)], eax
      mov dChanged, TRUE
    .endif
    or dVisible, eax
    inc ebx
  .endw
  .if dChanged != FALSE
    invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  .endif
  xor eax, eax
  .if dVisible != 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioDisplay.SetStation, SetStatus, SetTimer, SetTitle
; Purpose:    Set one of the texts.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method RadioDisplay.SetStation, uses xsi, pText:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].cStation, pText, MAX_NAME_CHARS - 1
  OCall xsi.Update
MethodEnd

Method RadioDisplay.SetStatus, uses xsi, pText:PSTRING
  SetObject xsi
  mov pText, $invoke(AppTrStr, pText)
  invoke StrComp, addr [xsi].cStatus, pText
  .if eax != 0                                          ;Called by the timer with the same text
    invoke StrCCopy, addr [xsi].cStatus, pText, MAX_NAME_CHARS - 1
    OCall xsi.Update
  .endif
MethodEnd

Method RadioDisplay.SetTimer, uses xsi, pText:PSTRING
  SetObject xsi
  invoke StrComp, addr [xsi].cTimer, pText
  .if eax != 0
    invoke StrCCopy, addr [xsi].cTimer, pText, MAX_TIMER_CHARS - 1
    OCall xsi.Update
  .endif
MethodEnd

Method RadioDisplay.SetTitle, uses xsi, pArtist:PSTRING, pSong:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].cArtist, pArtist, MAX_TITLE_CHARS - 1
  invoke StrCCopy, addr [xsi].cSong, pSong, MAX_TITLE_CHARS - 1
  .if [xsi].hTip != 0
    invoke SendMessage, [xsi].hTip, TTM_POP, 0, 0       ;It would show the old text
  .endif
  OCall xsi.Update
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.SetTipArea
; Purpose:    Tell the tooltip where the texts are. The display is at the origin of the dialog.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method RadioDisplay.SetTipArea, uses xbx xsi, pRect:PRECT
  local Tool:TOOLINFO

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  mov ecx, [xbx].RECT.bottom
  mov edx, [xsi].dCompact
  .if [xsi].hTip != 0 && (eax != [xsi].TipRct.right || ecx != [xsi].TipRct.bottom || edx != [xsi].dTipView)
    mov [xsi].dTipView, edx
    s2s [xsi].TipRct, RECT ptr [xbx], xax, xcx, xdx, xmm0, xmm1
    invoke MemZero, addr Tool, sizeof(Tool)
    mov Tool.cbSize, sizeof(Tool)
    invoke GetParent, [xsi].hWnd
    mov Tool.hwnd, xax
    mov Tool.uId, 1
    s2s Tool.rect, RECT ptr [xbx], xax, xcx, xdx, xmm0, xmm1
    invoke SendMessage, [xsi].hTip, TTM_NEWTOOLRECT, 0, addr Tool
    mov Tool.uId, 2
    s2s Tool.rect, [xsi].BtnRct, xax, xcx, xdx, xmm0, xmm1
    invoke SendMessage, [xsi].hTip, TTM_NEWTOOLRECT, 0, addr Tool
    mov Tool.uId, 3
    s2s Tool.rect, [xsi].MuteRct, xax, xcx, xdx, xmm0, xmm1
    invoke SendMessage, [xsi].hTip, TTM_NEWTOOLRECT, 0, addr Tool
    mov eax, [xbx].RECT.right
    invoke SendMessage, [xsi].hTip, TTM_SETMAXTIPWIDTH, 0, xax  ;Several lines
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioDisplay.Update
; Purpose:    Repaint and give the static control the same text, for screen readers.
; Arguments:  None.
; Return:     Nothing.

Method RadioDisplay.Update, uses xbx xsi
  local cText[2*MAX_NAME_CHARS + MAX_QUERY_CHARS + 8]:CHR, cLine[MAX_QUERY_CHARS]:CHR

  SetObject xsi
  invoke StrCCopy, addr cText, addr [xsi].cStation, lengthof(cText) - 1
  invoke StrCCat, addr cText, $OfsCStr(" | "), lengthof(cText)
  invoke TitleJoin, addr [xsi].cArtist, $OfsCStr(" - "), addr [xsi].cSong, addr cLine
  invoke StrCCat, addr cText, addr cLine, lengthof(cText)
  invoke StrCCat, addr cText, $OfsCStr(" | "), lengthof(cText)
  lea xbx, [xsi].cStatus
  .if [xsi].cNote[0] != 0
    lea xbx, [xsi].cNote
  .endif
  invoke StrCCat, addr cText, xbx, lengthof(cText)
  .if [xsi].cTimer[0] != 0
    invoke StrCCat, addr cText, $OfsCStr(" | "), lengthof(cText)
    invoke StrCCat, addr cText, addr [xsi].cTimer, lengthof(cText)
  .endif
  .if [xsi].dMuted != FALSE
    invoke StrCCat, addr cText, $OfsCStr(" | "), lengthof(cText)
    invoke AppTrStr, offset szRdMuted
    invoke StrCCat, addr cText, xax, lengthof(cText)
  .endif
  invoke SetWindowText, [xsi].hWnd, addr cText
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
MethodEnd
