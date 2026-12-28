; ==================================================================================================
; Title:      NeoMonthCal.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoMonthCal objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoMonthCalClass, "OAC_NeoMonthCal"
else
  externdef szNeoMonthCalClass:CHR                          ;Defined in the object library
endif

DEF_NEOMONTHCAL       textequ <DEF_NEOCONTROL>

ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

NEO_CAL_MAX           equ   12                          ;Largest number of calendars
NEO_CAL_CELLS         equ   42                          ;Days of a calendar, 6 weeks
NEO_CAL_ZOOMED        equ   12                          ;Months, years or decades of a calendar

;Parts of the control
NMC_PART_PREV         equ   1
NMC_PART_NEXT         equ   2
NMC_PART_TITLE        equ   3                           ;Title of the first calendar
NMC_PART_TODAY        equ   4
;First cell, the other titles follow the cells
NMC_PART_CELL         equ   5

;State of a cell
NMF_TRAILING          equ   BIT00                       ;It belongs to the period before or after
NMF_HIDDEN            equ   BIT01
NMF_DISABLED          equ   BIT02                       ;Outside of the range
NMF_SELECTED          equ   BIT03
NMF_TODAY             equ   BIT04
NMF_FOCUS             equ   BIT05
NMF_BOLD              equ   BIT06                       ;MCM_SETDAYSTATE

;A date is a number of days, a month is year*12 + month - 1
NEO_CAL_CELL struct
  sdFirst     SDWORD    ?                               ;First day of the cell
  sdLast      SDWORD    ?                               ;Last day, the same one if the cell is a day
  ;Number that is shown, or the month (1 to 12)
  dValue      DWORD     ?
  dFlags      DWORD     ?                               ;NMF_xxx
  Bounds      RECT      {}                              ;Client coordinates
NEO_CAL_CELL ends
PNEO_CAL_CELL typedef ptr NEO_CAL_CELL

NMC_FIRST_DAY         equ   640103                      ;14.09.1752
NMC_LAST_DAY          equ   3652365                     ;31.12.9999

; --------------------------------------------------------------------------------------------------
; Object:     NeoMonthCal
; Purpose:    Implement a calendar for the selection of a day or of several days.
; Notes:      - Messages, notifications and styles like the month calendar of Windows, SysMonthCal32: MCM_xxx,
;               MCN_xxx, MCS_xxx. A click on the title shows months, years and decades.
;             - As many calendars are shown as fit into the window, up to 12. If the window is too small for
;               one, the cells get smaller.
;             - Names of days and months, first day of the week and numbers of the weeks come from Windows.
;             - Keys: arrows, Page Up/Down = month, with Ctrl = year, Home/End, Ctrl+Up/Down = change the view,
;               Enter = MCN_SELECT. Shift extends the selection with MCS_MULTISELECT.
;             - Dates from 1752 to 9999, only the Gregorian calendar.
;             - MCM_GETCALENDARBORDER and MCM_SETCALENDARBORDER are not supported.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoMonthCal", WS_TABSTOP, x, y, w, h

Object NeoMonthCal, NeoMonthCalID, NeoControl
  StaticMethod      DateToDay,        PSYSTEMTIME
  StaticMethod      DayToDate,        SDWORD, PSYSTEMTIME
  StaticMethod      MonthToDay,       DWORD
  StaticMethod      DayToMonth,       SDWORD
  StaticMethod      AddMonths,        SDWORD, SDWORD
  StaticMethod      GetToday
  VirtualMethod     GetMetrics,       PPOINT
  VirtualMethod     GetInset
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    Layout
  VirtualMethod     GetCalRect,       DWORD, PRECT
  VirtualMethod     GetCellCount
  VirtualMethod     GetPartRect,      DWORD, PRECT
  VirtualMethod     GetCell,          DWORD, PNEO_CAL_CELL
  VirtualMethod     GetGridStart,     SDWORD
  VirtualMethod     GetPeriod,        DWORD
  VirtualMethod     GetStep
  VirtualMethod     FindCell,         SDWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     AskDayState
  VirtualMethod     ShowMonth,        SDWORD
  VirtualMethod     ShowDay,          SDWORD
  VirtualMethod     Navigate,         SDWORD, DWORD
  VirtualMethod     SetView,          DWORD
  VirtualMethod     Select,           SDWORD, SDWORD, DWORD
  VirtualMethod     SendSelect,       DWORD
  VirtualMethod     TellFocus
  VirtualMethod     MoveTo,           SDWORD, DWORD
  VirtualMethod     Extend,           SDWORD
  VirtualMethod     GoToday
  VirtualMethod     ZoomIn,           SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,      DWORD, DWORD
  VirtualMethod     PressPart,        DWORD
  VirtualMethod     GetPartColor,     DWORD, DWORD
  VirtualMethod     DrawCell,         PSTRING, PRECT, COLORREF
  VirtualMethod     PaintFace,        PRECT, DWORD
  VirtualMethod     GetTitle,         DWORD, PSTRING
  VirtualMethod     GetCellText,      PNEO_CAL_CELL, PSTRING
  VirtualMethod     PaintCell,        DWORD
  VirtualMethod     PaintNames,       DWORD
  RedefineMethod    Paint,            PRECT
  VirtualMethod     GetTodayText,     PSTRING
  VirtualMethod     GetBoldFont
  VirtualMethod     NewFont
  RedefineMethod    Done
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  VirtualMethod     PutDate,          SDWORD, DWORD, PSYSTEMTIME
  StaticMethod      IsDate,           PSYSTEMTIME
  VirtualMethod     SelectDates,      PSYSTEMTIME, PSYSTEMTIME
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  VirtualEvent      OnGetCurSel,    MCM_GETCURSEL
  VirtualEvent      OnSetCurSel,    MCM_SETCURSEL
  VirtualEvent      OnGetSelRange,  MCM_GETSELRANGE
  VirtualEvent      OnSetSelRange,  MCM_SETSELRANGE
  VirtualEvent      OnGetMaxSel,    MCM_GETMAXSELCOUNT
  VirtualEvent      OnSetMaxSel,    MCM_SETMAXSELCOUNT
  VirtualEvent      OnGetMonthRange,MCM_GETMONTHRANGE
  VirtualEvent      OnSetDayState,  MCM_SETDAYSTATE
  VirtualEvent      OnGetMinRect,   MCM_GETMINREQRECT
  VirtualEvent      OnSetColor,     MCM_SETCOLOR
  VirtualEvent      OnGetColor,     MCM_GETCOLOR
  VirtualEvent      OnSetToday,     MCM_SETTODAY
  VirtualEvent      OnGetToday,     MCM_GETTODAY
  VirtualEvent      OnHitTest,      MCM_HITTEST
  VirtualEvent      OnSetFirstDay,  MCM_SETFIRSTDAYOFWEEK
  VirtualEvent      OnGetFirstDay,  MCM_GETFIRSTDAYOFWEEK
  VirtualEvent      OnGetRange,     MCM_GETRANGE
  VirtualEvent      OnSetRange,     MCM_SETRANGE
  VirtualEvent      OnGetDelta,     MCM_GETMONTHDELTA
  VirtualEvent      OnSetDelta,     MCM_SETMONTHDELTA
  VirtualEvent      OnGetTodayWidth,MCM_GETMAXTODAYWIDTH
  VirtualEvent      OnGetView,      MCM_GETCURRENTVIEW
  VirtualEvent      OnSetView,      MCM_SETCURRENTVIEW
  VirtualEvent      OnGetCalCount,  MCM_GETCALENDARCOUNT
  VirtualEvent      OnGetCalID,     MCM_GETCALID
  VirtualEvent      OnGetGridInfo,  MCM_GETCALENDARGRIDINFO
  VirtualEvent      OnSizeRect,     MCM_SIZERECTTOMIN

  DefineVariable    dMonth,         DWORD,      0       ;First calendar: year*12 + month - 1
  DefineVariable    dView,          DWORD,      MCMV_MONTH;MCMV_xxx
  DefineVariable    dCals,          DWORD,      1       ;Number of calendars
  DefineVariable    dCalCols,       DWORD,      1
  DefineVariable    dCalRows,       DWORD,      1
  DefineVariable    dWeekCols,      DWORD,      7       ;8 with the numbers of the weeks
  DefineVariable    Origin,         POINT,      {}      ;Position of the first calendar
  DefineVariable    CellSize,       POINT,      {}      ;Size of a day
  DefineVariable    CalSize,        POINT,      {}      ;Size of a calendar
  DefineVariable    sdGap,          SDWORD,     0       ;Space between the calendars
  DefineVariable    sdTitleMore,    SDWORD,     0       ;The title is higher than a cell
  DefineVariable    sdSelFirst,     SDWORD,     0       ;Number of days
  DefineVariable    sdSelLast,      SDWORD,     0
  DefineVariable    sdFocusDay,     SDWORD,     0
  DefineVariable    sdAnchor,       SDWORD,     0       ;Start of the selection
  DefineVariable    sdToday,        SDWORD,     0
  DefineVariable    dUserToday,     DWORD,      FALSE   ;MCM_SETTODAY
  DefineVariable    sdMinDay,       SDWORD,     NMC_FIRST_DAY
  DefineVariable    sdMaxDay,       SDWORD,     NMC_LAST_DAY
  DefineVariable    dRange,         DWORD,      0       ;GDTR_xxx
  DefineVariable    dMaxSel,        DWORD,      7
  DefineVariable    dDelta,         DWORD,      0       ;0 = all calendars
  DefineVariable    dFirstDay,      DWORD,      0       ;0 = Monday
  DefineVariable    dUserFirst,     DWORD,      0
  DefineVariable    SelTime,        SYSTEMTIME, 2 dup({});Time of the selected days
  DefineVariable    DayState,       DWORD,      (NEO_CAL_MAX + 2) dup(0);Bold days for each month
  DefineVariable    Colors,         COLORREF,   6 dup(CLR_NONE);MCSC_xxx
  DefineVariable    hBoldFont,      HFONT,      0
  DefineVariable    sdWheel,        SDWORD,     0
  DefineVariable    dAsked,         DWORD,      FALSE   ;MCN_GETDAYSTATE was sent
  DefineVariable    dDragging,      DWORD,      FALSE
  DefineVariable    dInPopup,       DWORD,      FALSE   ;Used by a NeoDatePicker

  RedefineVariable  pClassName,     offset szNeoMonthCalClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NMC_RING              equ   3                           ;Space for the focus ring at 96 DPI
NMC_INSET             equ   5                           ;Space around the calendars
NMC_GAP               equ   12                          ;Space between the calendars
NMC_TITLE_MORE        equ   4
NMC_TOUCH             equ   40                          ;Size of a cell in touch mode
NMC_TIMER_REPEAT      equ   1
NMC_TIMER_TODAY       equ   2

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.AddMonths
; Purpose:    Move a day by some months. The day is corrected if the month is shorter. pSelf is not used.
; Arguments:  Arg1: Number of days.
;             Arg2: Number of months.
; Return:     eax = Number of days.

Method NeoMonthCal.AddMonths, uses xbx xdi, sdDay:SDWORD, sdMonths:SDWORD
  local Date:SYSTEMTIME

  DCall NULL::NeoMonthCal.DayToDate, sdDay, addr Date
  mov ebx, $32($DCall(NULL::NeoMonthCal.DayToMonth, sdDay))
  add ebx, sdMonths
  sMax ebx, 1601*12, ebx
  sMin ebx, 9999*12 + 11, ebx
  mov edi, $32($DCall(NULL::NeoMonthCal.MonthToDay, ebx))
  inc ebx
  DCall NULL::NeoMonthCal.MonthToDay, ebx
  dec eax                                               ;Last day of the month
  movzx ecx, Date.wDay
  lea edi, [edi + ecx - 1]
  sMin eax, edi, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.AskDayState
; Purpose:    Ask the parent window for the bold days (MCS_DAYSTATE).
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.AskDayState, uses xbx xdi xsi
  local Info:NMDAYSTATE

  SetObject xsi
  .ifBitSet [xsi].dStyle, MCS_DAYSTATE
    .if [xsi].dView == MCMV_MONTH && [xsi].dMonth != 0
      invoke MemZero, addr [xsi].DayState, sizeof(DWORD)*(NEO_CAL_MAX + 2)
      invoke MemZero, addr Info, sizeof(NMDAYSTATE)
      mov ebx, [xsi].dMonth
      dec ebx
      mov ebx, $32($DCall(NULL::NeoMonthCal.MonthToDay, ebx))
      DCall NULL::NeoMonthCal.DayToDate, ebx, addr Info.stStart
      mov eax, [xsi].dCals
      add eax, 2
      mov Info.cDayState, eax
      lea xax, [xsi].DayState
      mov Info.prgDayState, xax
      OCall xsi.SendNotify, addr Info, MCN_GETDAYSTATE
      lea xdi, [xsi].DayState
      mov xax, Info.prgDayState
      .if xax != NULL && xax != xdi                     ;The parent has its own array
        mov ecx, [xsi].dCals
        add ecx, 2
        shl ecx, 2
        mov ebx, ecx
        invoke MemClone, xdi, Info.prgDayState, ebx
      .endif
      OCall xsi.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.DateToDay
; Purpose:    Convert a date to a number of days. pSelf is not used.
; Arguments:  Arg1: -> SYSTEMTIME.
; Return:     eax = Number of days.

Method NeoMonthCal.DateToDay, uses xbx, pDate:PSYSTEMTIME
  local dYear:DWORD, dMonth:DWORD

  mov xbx, pDate
  movzx eax, [xbx].SYSTEMTIME.wYear
  movzx ecx, [xbx].SYSTEMTIME.wMonth
  .if ecx <= 2                                          ;A year from March to February
    dec eax
    add ecx, 12
  .endif
  mov dYear, eax
  sub ecx, 3
  mov dMonth, ecx
  ;365*year + year/4 - year/100 + year/400 + (153*month + 2)/5 + day
  imul ecx, eax, 365
  shr eax, 2
  add ecx, eax
  mov eax, dYear
  xor edx, edx
  push xcx
  mov ecx, 100
  div ecx
  pop xcx
  sub ecx, eax
  shr eax, 2
  add ecx, eax
  movzx eax, [xbx].SYSTEMTIME.wDay
  add ecx, eax
  mov dYear, ecx
  imul eax, dMonth, 153
  add eax, 2
  xor edx, edx
  mov ecx, 5
  div ecx
  add eax, dYear
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.DayToDate
; Purpose:    Convert a number of days to a date. pSelf is not used.
; Arguments:  Arg1: Number of days.
;             Arg2: -> SYSTEMTIME, the time is not changed.
; Return:     Nothing.

Method NeoMonthCal.DayToDate, uses xbx xdi, sdDay:SDWORD, pDate:PSYSTEMTIME
  local dEra:DWORD, dRest:DWORD, dYear:DWORD

  mov xbx, pDate
  assume xbx:ptr SYSTEMTIME
  mov eax, sdDay
  add eax, 2
  xor edx, edx
  mov ecx, 7
  div ecx
  mov [xbx].wDayOfWeek, dx                              ;0 = Sunday
  mov eax, sdDay
  dec eax
  xor edx, edx
  mov ecx, 146097                                       ;Days in 400 years
  div ecx
  mov dEra, eax
  mov dRest, edx
  ;Year = (rest - rest/1460 + rest/36524 - rest/146096)/365
  mov edi, edx
  mov eax, edx
  xor edx, edx
  mov ecx, 1460
  div ecx
  sub edi, eax
  mov eax, dRest
  xor edx, edx
  mov ecx, 36524
  div ecx
  add edi, eax
  .if dRest == 146096
    dec edi
  .endif
  mov eax, edi
  xor edx, edx
  mov ecx, 365
  div ecx
  mov dYear, eax
  ;Day of the year = rest - (365*year + year/4 - year/100)
  imul ecx, eax, 365
  mov edi, dRest
  sub edi, ecx
  mov ecx, eax
  shr ecx, 2
  sub edi, ecx
  xor edx, edx
  mov ecx, 100
  div ecx
  add edi, eax
  ;Month = (5*day + 2)/153, it starts with March
  lea eax, [edi + 4*edi + 2]
  xor edx, edx
  mov ecx, 153
  div ecx
  push xax
  imul eax, eax, 153
  add eax, 2
  xor edx, edx
  mov ecx, 5
  div ecx
  sub edi, eax
  inc edi
  mov [xbx].wDay, di
  pop xax
  imul ecx, dEra, 400
  add ecx, dYear
  add eax, 3
  .if eax > 12
    sub eax, 12
    inc ecx
  .endif
  mov [xbx].wMonth, ax
  mov [xbx].wYear, cx
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.DayToMonth
; Purpose:    Return the month of a day. pSelf is not used.
; Arguments:  Arg1: Number of days.
; Return:     eax = year*12 + month - 1.

Method NeoMonthCal.DayToMonth,, sdDay:SDWORD
  local Date:SYSTEMTIME

  DCall NULL::NeoMonthCal.DayToDate, sdDay, addr Date
  movzx eax, Date.wYear
  imul eax, eax, 12
  movzx ecx, Date.wMonth
  lea eax, [eax + ecx - 1]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx, with NAX_NEXTSEL a part.

Method NeoMonthCal.DoAccess, uses xbx xdi xsi, dAction:DWORD, sdValue:SDWORD
  local Cell:NEO_CAL_CELL, dCells:DWORD

  SetObject xsi
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov dCells, eax
  mov ebx, sdValue
  mov edi, ebx
  sub edi, NMC_PART_CELL
  mov eax, dAction
  .if eax == NAX_NEXTSEL
    .if SDWORD ptr edi < -1
      mov edi, -1
    .endif
    inc edi
    .while edi < dCells
      OCall xsi.GetCell, edi, addr Cell
      .if (Cell.dFlags & NMF_SELECTED) && !(Cell.dFlags & NMF_HIDDEN)
        lea eax, [edi + NMC_PART_CELL]
        ExitMethod
      .endif
      inc edi
    .endw
    xor eax, eax
  .elseif eax == NAX_INVOKE && ebx != 0 && (edi >= dCells)
    OCall xsi.PressPart, ebx
    mov eax, NAR_OK
  .elseif (eax == NAX_SELECT || eax == NAX_ADDSEL) && edi < dCells
    OCall xsi.GetCell, edi, addr Cell
    .if Cell.dFlags & (NMF_HIDDEN or NMF_DISABLED)
      mov eax, NAR_INVALID
    .else
      mov eax, dAction
      sub eax, NAX_SELECT
      mov ebx, eax                                      ;FALSE = only this one
      .if [xsi].dView == MCMV_MONTH
        OCall xsi.MoveTo, Cell.sdFirst, ebx
        OCall xsi.SendSelect, MCN_SELECT
      .else
        OCall xsi.ZoomIn, Cell.sdFirst
      .endif
      mov eax, NAR_OK
    .endif
  .elseif eax == NAX_SHOW
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.Done, uses xsi
  SetObject xsi
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.DrawCell
; Purpose:    Draw a text in the center of an area.
; Arguments:  Arg1: -> Text.
;             Arg2: -> RECT.
;             Arg3: Color.
; Return:     Nothing.

Method NeoMonthCal.DrawCell, uses xsi, pText:PSTRING, pRect:PRECT, dColor:COLORREF
  SetObject xsi
  invoke SetTextColor, [xsi].Canvas.hDC, dColor
  invoke DrawText, [xsi].Canvas.hDC, pText, -1, pRect, \
                   DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX or DT_NOCLIP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Extend
; Purpose:    Select from the anchor to a day, up to the largest number of days.
; Arguments:  Arg1: Number of days.
; Return:     Nothing.

Method NeoMonthCal.Extend, uses xbx xdi xsi, sdDay:SDWORD
  SetObject xsi
  mov ebx, sdDay
  mov edi, [xsi].sdAnchor
  mov ecx, [xsi].dMaxSel
  dec ecx
  mov eax, edi
  add eax, ecx
  sMin ebx, eax, ebx
  mov eax, edi
  sub eax, ecx
  sMax ebx, eax, ebx
  mov [xsi].sdFocusDay, ebx
  OCall xsi.Invalidate
  .if SDWORD ptr ebx < edi
    OCall xsi.Select, ebx, edi, MCN_SELCHANGE
  .else
    OCall xsi.Select, edi, ebx, MCN_SELCHANGE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.FindCell
; Purpose:    Return the cell that shows a day.
; Arguments:  Arg1: Number of days.
; Return:     eax = Number of the cell or -1.

Method NeoMonthCal.FindCell, uses xbx xdi xsi, sdDay:SDWORD
  local Cell:NEO_CAL_CELL

  SetObject xsi
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov edi, eax
  xor ebx, ebx
  .while ebx < edi
    OCall xsi.GetCell, ebx, addr Cell
    mov eax, sdDay
    .if SDWORD ptr eax >= Cell.sdFirst && SDWORD ptr eax <= Cell.sdLast && !(Cell.dFlags & NMF_HIDDEN)
      .if !(Cell.dFlags & NMF_TRAILING) || [xsi].dCals == 1
        mov eax, ebx
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetAccess
; Purpose:    Describe the control or a part for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoMonthCal.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local Cell:NEO_CAL_CELL, Date:SYSTEMTIME, cText[128]:CHR, dCells:DWORD

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov dCells, eax
  add eax, [xsi].dCals
  add eax, NMC_PART_CELL - 2
  mov [xbx].dParts, eax
  .if [xbx].dPart == 0
    .if [xbx].pName != NULL
      or [xbx].dFlags, NAF_NAME
      OCall xsi.GetLabelName, [xbx].pName
    .endif
    mov [xbx].dType, UIA_CalendarControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    .ifBitSet [xsi].dStyle, MCS_MULTISELECT
      or [xbx].dFlags, NAF_MULTISELECT
    .endif
    OCall xsi.FindCell, [xsi].sdFocusDay
    .if eax != -1
      add eax, NMC_PART_CELL
      mov [xbx].sdValue, eax
      and [xbx].dFlags, not NAF_FOCUSED                 ;The cell has it
    .endif
  .else
    mov CHR ptr cText[0], 0
    mov eax, [xbx].dPart
    sub eax, NMC_PART_CELL
    .if SDWORD ptr eax >= 0 && eax < dCells
      mov [xbx].dType, UIA_DataItemControlTypeId
      mov [xbx].dPatterns, NAP_SELECT
      mov edi, eax
      OCall xsi.GetCell, edi, addr Cell
      CloneRect [xbx].Bounds, Cell.Bounds, xax
      .if Cell.dFlags & NMF_SELECTED
        mov [xbx].sdValue, BST_CHECKED
      .endif
      .if !(Cell.dFlags & NMF_FOCUS)
        and [xbx].dFlags, not NAF_FOCUSED
      .endif
      .if Cell.dFlags & NMF_DISABLED
        and [xbx].dFlags, not NAF_ENABLED
      .endif
      .if Cell.dFlags & NMF_HIDDEN
        or [xbx].dFlags, NAF_OFFSCREEN
      .elseif [xsi].dView == MCMV_MONTH
        invoke MemZero, addr Date, sizeof(SYSTEMTIME)
        DCall NULL::NeoMonthCal.DayToDate, Cell.sdFirst, addr Date
        invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_LONGDATE, addr Date, NULL, addr cText, 128
      .elseif [xsi].dView == MCMV_YEAR
        invoke MemZero, addr Date, sizeof(SYSTEMTIME)
        DCall NULL::NeoMonthCal.DayToDate, Cell.sdFirst, addr Date
        invoke GetDateFormat, LOCALE_USER_DEFAULT, 8, addr Date, NULL, addr cText, 128
      .else
        OCall xsi.GetCellText, addr Cell, addr cText
      .endif
    .else
      mov [xbx].dType, UIA_ButtonControlTypeId
      mov [xbx].dPatterns, NAP_INVOKE
      and [xbx].dFlags, not NAF_FOCUSED
      OCall xsi.GetPartRect, [xbx].dPart, addr [xbx].Bounds
      mov eax, [xbx].dPart
      .if eax == NMC_PART_PREV
        invoke StrCopy, addr cText, $OfsCStr("Previous")
      .elseif eax == NMC_PART_NEXT
        invoke StrCopy, addr cText, $OfsCStr("Next")
      .elseif eax == NMC_PART_TODAY
        .ifBitSet [xsi].dStyle, MCS_NOTODAY
          or [xbx].dFlags, NAF_OFFSCREEN
        .endif
        OCall xsi.GetTodayText, addr cText
      .else
        xor edi, edi
        .if eax != NMC_PART_TITLE
          sub eax, dCells
          lea edi, [eax - NMC_PART_CELL + 1]
        .endif
        OCall xsi.GetTitle, edi, addr cText
      .endif
    .endif
    .if [xbx].pName != NULL
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, addr cText
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetBoldFont
; Purpose:    Return the font for bold days.
; Arguments:  None.
; Return:     xax = Font HANDLE.

Method NeoMonthCal.GetBoldFont, uses xsi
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
; Method:     NeoMonthCal.GetCalRect
; Purpose:    Return the area of a calendar.
; Arguments:  Arg1: Number of the calendar.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoMonthCal.GetCalRect, uses xbx, dCal:DWORD, pRect:PRECT
  SetObject xcx
  mov xbx, pRect
  mov eax, dCal
  xor edx, edx
  div [xcx].dCalCols                                    ;eax = row, edx = column
  push xax
  mov eax, [xcx].CalSize.x
  add eax, [xcx].sdGap
  imul eax, edx
  add eax, [xcx].Origin.x
  mov [xbx].RECT.left, eax
  add eax, [xcx].CalSize.x
  mov [xbx].RECT.right, eax
  pop xax
  mov edx, [xcx].CalSize.y
  add edx, [xcx].sdGap
  imul eax, edx
  add eax, [xcx].Origin.y
  mov [xbx].RECT.top, eax
  add eax, [xcx].CalSize.y
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetCell
; Purpose:    Return dates, state and area of a cell.
; Arguments:  Arg1: Number of the cell, all calendars together.
;             Arg2: -> NEO_CAL_CELL.
; Return:     Nothing.

Method NeoMonthCal.GetCell, uses xbx xdi xsi, dCell:DWORD, pCell:PNEO_CAL_CELL
  local dCal:DWORD, dIndex:DWORD, dStart:DWORD, sdStart:SDWORD, sdEnd:SDWORD, Date:SYSTEMTIME

  SetObject xsi
  mov xbx, pCell
  assume xbx:ptr NEO_CAL_CELL
  m2z [xbx].dFlags
  mov ecx, $32($OCall(xsi.GetCellCount))
  mov eax, dCell
  xor edx, edx
  div ecx
  mov dCal, eax
  mov dIndex, edx
  OCall xsi.GetCalRect, dCal, addr [xbx].Bounds

  .if [xsi].dView == MCMV_MONTH
    mov edi, [xsi].dMonth
    add edi, dCal
    mov sdStart, $32($DCall(NULL::NeoMonthCal.MonthToDay, edi))
    inc edi
    DCall NULL::NeoMonthCal.MonthToDay, edi
    dec eax
    mov sdEnd, eax
    mov edi, $32($OCall(xsi.GetGridStart, sdStart))
    add edi, dIndex
    mov [xbx].sdFirst, edi
    mov [xbx].sdLast, edi
    .if SDWORD ptr edi < sdStart || SDWORD ptr edi > sdEnd
      or [xbx].dFlags, NMF_TRAILING
      ;Only the first and the last calendar show days of other months
      .if [xsi].dStyle & MCS_NOTRAILINGDATES
        or [xbx].dFlags, NMF_HIDDEN
      .elseif SDWORD ptr edi < sdStart && dCal != 0
        or [xbx].dFlags, NMF_HIDDEN
      .else
        mov eax, dCal
        inc eax
        .if SDWORD ptr edi > sdEnd && eax != [xsi].dCals
          or [xbx].dFlags, NMF_HIDDEN
        .endif
      .endif
    .else
      ;Bold?
      mov ecx, edi
      sub ecx, sdStart
      mov edx, dCal
      lea xax, [xsi].DayState
      mov eax, DWORD ptr [xax + sizeof(DWORD)*xdx + sizeof(DWORD)]
      shr eax, cl
      .if eax & 1
        or [xbx].dFlags, NMF_BOLD
      .endif
    .endif
    DCall NULL::NeoMonthCal.DayToDate, edi, addr Date
    movzx eax, Date.wDay
    mov [xbx].dValue, eax

    ;Area
    mov eax, dIndex
    xor edx, edx
    mov ecx, 7
    div ecx                                             ;eax = week, edx = day of the week
    add edx, [xsi].dWeekCols
    sub edx, 7
    imul edx, [xsi].CellSize.x
    add edx, [xbx].Bounds.left
    mov [xbx].Bounds.left, edx
    add edx, [xsi].CellSize.x
    mov [xbx].Bounds.right, edx
    add eax, 2
    imul eax, [xsi].CellSize.y
    add eax, [xsi].sdTitleMore
    add eax, [xbx].Bounds.top
    mov [xbx].Bounds.top, eax
    add eax, [xsi].CellSize.y
    mov [xbx].Bounds.bottom, eax

  .else
    ;Months of a cell and of a calendar
    mov dStart, $32($OCall(xsi.GetPeriod, dCal))
    mov edi, 1
    .if [xsi].dView == MCMV_DECADE
      mov edi, 12
    .elseif [xsi].dView == MCMV_CENTURY
      mov edi, 120
    .endif
    mov eax, dIndex
    .if [xsi].dView != MCMV_YEAR
      ;The first and the last cell belong to the decade or century before and after
      .if eax == 0 || eax == NEO_CAL_ZOOMED - 1
        or [xbx].dFlags, NMF_TRAILING
      .endif
      dec eax
    .endif
    imul eax, edi
    add eax, dStart
    mov dStart, eax
    .if SDWORD ptr eax < 1601*12 || SDWORD ptr eax > 9999*12 + 11
      or [xbx].dFlags, NMF_HIDDEN or NMF_DISABLED
      mov dStart, 1601*12
    .endif
    mov [xbx].sdFirst, $32($DCall(NULL::NeoMonthCal.MonthToDay, dStart))
    mov eax, dStart
    add eax, edi
    DCall NULL::NeoMonthCal.MonthToDay, eax
    dec eax
    mov [xbx].sdLast, eax
    mov eax, dStart
    xor edx, edx
    mov ecx, 12
    div ecx
    .if [xsi].dView == MCMV_YEAR
      lea eax, [edx + 1]
    .endif
    mov [xbx].dValue, eax

    ;Area: 3 rows with 4 cells
    mov eax, [xbx].Bounds.top
    add eax, [xsi].CellSize.y
    add eax, [xsi].sdTitleMore
    mov [xbx].Bounds.top, eax
    mov ecx, [xbx].Bounds.bottom
    sub ecx, eax
    mov sdEnd, ecx                                      ;Height
    mov eax, dIndex
    shr eax, 2
    mov edi, eax
    imul eax, sdEnd
    xor edx, edx
    mov ecx, 3
    div ecx
    mov sdStart, eax
    lea eax, [edi + 1]
    imul eax, sdEnd
    xor edx, edx
    mov ecx, 3
    div ecx
    add eax, [xbx].Bounds.top
    mov [xbx].Bounds.bottom, eax
    mov eax, sdStart
    add [xbx].Bounds.top, eax
    mov edi, dIndex
    and edi, 3
    mov eax, [xsi].CalSize.x
    imul eax, edi
    shr eax, 2
    inc edi
    mov ecx, [xsi].CalSize.x
    imul ecx, edi
    shr ecx, 2
    add ecx, [xbx].Bounds.left
    mov [xbx].Bounds.right, ecx
    add [xbx].Bounds.left, eax
  .endif

  ;State
  mov ecx, [xbx].sdFirst
  mov edx, [xbx].sdLast
  .if SDWORD ptr edx < [xsi].sdMinDay || SDWORD ptr ecx > [xsi].sdMaxDay
    or [xbx].dFlags, NMF_DISABLED
  .endif
  .if SDWORD ptr edx >= [xsi].sdSelFirst && SDWORD ptr ecx <= [xsi].sdSelLast
    or [xbx].dFlags, NMF_SELECTED
  .endif
  .if SDWORD ptr edx >= [xsi].sdToday && SDWORD ptr ecx <= [xsi].sdToday
    or [xbx].dFlags, NMF_TODAY
  .endif
  .if SDWORD ptr edx >= [xsi].sdFocusDay && SDWORD ptr ecx <= [xsi].sdFocusDay
    or [xbx].dFlags, NMF_FOCUS
  .endif
  .if [xbx].dFlags & NMF_TRAILING
    .if [xsi].dView != MCMV_MONTH || [xsi].dCals > 1    ;Shown twice
      and [xbx].dFlags, not (NMF_SELECTED or NMF_FOCUS or NMF_TODAY)
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetCellCount
; Purpose:    Return the number of cells of a calendar in the current view.
; Arguments:  None.
; Return:     eax = Number of cells.

Method NeoMonthCal.GetCellCount
  SetObject xcx
  mov eax, NEO_CAL_CELLS
  .if [xcx].dView != MCMV_MONTH
    mov eax, NEO_CAL_ZOOMED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetCellText
; Purpose:    Return the text of a cell.
; Arguments:  Arg1: -> NEO_CAL_CELL.
;             Arg2: -> Buffer with 80 characters.
; Return:     Nothing.

Method NeoMonthCal.GetCellText, uses xbx xsi, pCell:PNEO_CAL_CELL, pBuffer:PSTRING
  local dLast:DWORD

  SetObject xsi
  mov xbx, pCell
  .if [xsi].dView == MCMV_YEAR
    mov ebx, [xbx].NEO_CAL_CELL.dValue
    add ebx, LOCALE_SABBREVMONTHNAME1 - 1
    invoke GetLocaleInfo, LOCALE_USER_DEFAULT, ebx, pBuffer, 80
  .elseif [xsi].dView == MCMV_CENTURY
    mov ebx, [xbx].NEO_CAL_CELL.dValue
    mov dLast, ebx
    add dLast, 9
    invoke wsprintf, pBuffer, $OfsCStr("%u-", 13, 10, "%u"), ebx, dLast
  .else
    invoke wsprintf, pBuffer, $OfsCStr("%u"), [xbx].NEO_CAL_CELL.dValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetGridStart
; Purpose:    Return the first day in the grid of a month.
; Arguments:  Arg1: First day of the month.
; Return:     eax = Number of days.

Method NeoMonthCal.GetGridStart,, sdFirst:SDWORD
  SetObject xcx
  mov eax, sdFirst
  inc eax                                               ;Monday = 0
  sub eax, [xcx].dFirstDay
  xor edx, edx
  mov ecx, 7
  div ecx
  .if edx == 0
    mov edx, 7                                          ;At least one day of the month before
  .endif
  mov eax, sdFirst
  sub eax, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetIdealSize
; Purpose:    Return the size for one calendar.
; Arguments:  Arg1: -> POINT.
; Return:     Nothing.

Method NeoMonthCal.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local Cell:POINT

  SetObject xsi
  OCall xsi.GetMetrics, addr Cell
  mov xbx, pSize
  mov edi, $32($OCall(xsi.GetInset))
  shl edi, 1
  mov ecx, 7
  .ifBitSet [xsi].dStyle, MCS_WEEKNUMBERS
    inc ecx
  .endif
  imul ecx, Cell.x
  add ecx, edi
  mov [xbx].POINT.x, ecx
  mov ecx, 8                                            ;Title, names of the days, 6 weeks
  .ifBitClr [xsi].dStyle, MCS_NOTODAY
    inc ecx
  .endif
  imul ecx, Cell.y
  add ecx, edi
  mov [xbx].POINT.y, ecx
  OCall xsi.Scale, NMC_TITLE_MORE
  add [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetInset
; Purpose:    Return the space between the window border and the calendars.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoMonthCal.GetInset
  SetObject xcx
  OCall xcx.Scale, NMC_INSET + 4                        ;Focus ring and frame
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetMetrics
; Purpose:    Compute the wanted size of a cell.
; Arguments:  Arg1: -> POINT.
; Return:     eax = Height of a line of text.

Method NeoMonthCal.GetMetrics, uses xbx xdi xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextExtentPoint32, hDC, $OfsCStr("00"), 2, addr TextSize
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov xbx, pSize
  OCall xsi.Scale, 14
  add eax, TextSize.x
  mov [xbx].POINT.x, eax
  OCall xsi.Scale, 6
  add eax, TextSize.y
  mov [xbx].POINT.y, eax
  mov xcx, [xsi].pTheme
  .if xcx != NULL
    .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
      OCall xsi.Scale, NMC_TOUCH
      mov edi, eax
      sMax [xbx].POINT.x, edi, ecx
      mov [xbx].POINT.x, ecx
      sMax [xbx].POINT.y, edi, ecx
      mov [xbx].POINT.y, ecx
    .endif
  .endif
  mov eax, TextSize.y
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetPartColor
; Purpose:    Return a color of MCM_SETCOLOR or of the theme.
; Arguments:  Arg1: MCSC_xxx.
;             Arg2: NTC_xxx.
; Return:     eax = Color.

Method NeoMonthCal.GetPartColor,, dIndex:DWORD, dColor:DWORD
  SetObject xcx
  mov edx, dIndex
  lea xax, [xcx].Colors
  mov eax, COLORREF ptr [xax + sizeof(COLORREF)*xdx]
  .if eax == CLR_NONE || ([xcx].dCtlState & NEOS_DISABLED)
    OCall xcx.GetColor, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetPartRect
; Purpose:    Return the area of a button, of a title or of the line of today.
; Arguments:  Arg1: Part.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoMonthCal.GetPartRect, uses xbx xdi xsi, dPart:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  mov eax, dPart
  .if eax == NMC_PART_PREV || eax == NMC_PART_NEXT || eax == NMC_PART_TITLE
    xor edi, edi
    .if eax == NMC_PART_NEXT                            ;At the end of the first line
      mov edi, [xsi].dCalCols
      dec edi
    .endif
    OCall xsi.GetCalRect, edi, xbx
  .elseif eax == NMC_PART_TODAY
    OCall xsi.GetCalRect, 0, xbx
    mov eax, [xsi].CalSize.y
    add eax, [xsi].sdGap
    imul eax, [xsi].dCalRows
    sub eax, [xsi].sdGap
    add eax, [xbx].RECT.top
    mov [xbx].RECT.top, eax
    add eax, [xsi].CellSize.y
    mov [xbx].RECT.bottom, eax
    .ifBitSet [xsi].dStyle, MCS_NOTODAY
      m2z [xbx].RECT.top                                ;Empty
      m2z [xbx].RECT.bottom
    .endif
    ExitMethod
  .else
    OCall xsi.GetCellCount
    imul eax, [xsi].dCals
    mov edi, dPart
    sub edi, eax
    sub edi, NMC_PART_CELL - 1
    OCall xsi.GetCalRect, edi, xbx
  .endif
  mov eax, [xbx].RECT.top
  add eax, [xsi].CellSize.y
  add eax, [xsi].sdTitleMore
  mov [xbx].RECT.bottom, eax
  mov ecx, [xsi].CellSize.x
  mov eax, dPart
  .if eax == NMC_PART_PREV
    add ecx, [xbx].RECT.left
    mov [xbx].RECT.right, ecx
  .elseif eax == NMC_PART_NEXT
    mov eax, [xbx].RECT.right
    sub eax, ecx
    mov [xbx].RECT.left, eax
  .else
    add [xbx].RECT.left, ecx
    sub [xbx].RECT.right, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetPeriod
; Purpose:    Return the first month of a calendar in the current view.
; Arguments:  Arg1: Number of the calendar.
; Return:     eax = year*12 + month - 1.

Method NeoMonthCal.GetPeriod, uses xbx, dCal:DWORD
  SetObject xcx
  OCall xcx.GetStep
  mov ebx, eax
  SetObject xcx
  mov eax, [xcx].dMonth
  xor edx, edx
  div ebx
  add eax, dCal
  imul eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetStep
; Purpose:    Return the number of months that a calendar shows in the current view.
; Arguments:  None.
; Return:     eax = Number of months.

Method NeoMonthCal.GetStep
  SetObject xcx
  mov edx, [xcx].dView
  mov eax, 1
  .if edx == MCMV_YEAR
    mov eax, 12
  .elseif edx == MCMV_DECADE
    mov eax, 120
  .elseif edx == MCMV_CENTURY
    mov eax, 1200
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetTitle
; Purpose:    Return the title of a calendar.
; Arguments:  Arg1: Number of the calendar.
;             Arg2: -> Buffer with 80 characters.
; Return:     Nothing.

Method NeoMonthCal.GetTitle, uses xbx xdi xsi, dCal:DWORD, pBuffer:PSTRING
  local Date:SYSTEMTIME, dYear:DWORD

  SetObject xsi
  mov ebx, $32($OCall(xsi.GetPeriod, dCal))
  .if [xsi].dView == MCMV_MONTH
    mov edi, $32($DCall(NULL::NeoMonthCal.MonthToDay, ebx))
    invoke MemZero, addr Date, sizeof(SYSTEMTIME)
    DCall NULL::NeoMonthCal.DayToDate, edi, addr Date
    invoke GetDateFormat, LOCALE_USER_DEFAULT, 8, addr Date, NULL, pBuffer, 80 ;DATE_YEARMONTH
  .else
    mov eax, ebx
    xor edx, edx
    mov ecx, 12
    div ecx
    mov dYear, eax
    .if [xsi].dView == MCMV_YEAR
      invoke wsprintf, pBuffer, $OfsCStr("%u"), dYear
    .else
      mov ebx, eax
      add ebx, 9
      .if [xsi].dView == MCMV_CENTURY
        add ebx, 90
      .endif
      invoke wsprintf, pBuffer, $OfsCStr("%u - %u"), dYear, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetToday
; Purpose:    Return the current date. pSelf is not used.
; Arguments:  None.
; Return:     eax = Number of days.

Method NeoMonthCal.GetToday
  local Date:SYSTEMTIME

  invoke GetLocalTime, addr Date
  DCall NULL::NeoMonthCal.DateToDay, addr Date
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GetTodayText
; Purpose:    Return the text of the last line.
; Arguments:  Arg1: -> Buffer with 128 characters.
; Return:     Nothing.

Method NeoMonthCal.GetTodayText, uses xsi, pBuffer:PSTRING
  local Date:SYSTEMTIME, cDate[80]:CHR

  SetObject xsi
  invoke MemZero, addr Date, sizeof(SYSTEMTIME)
  DCall NULL::NeoMonthCal.DayToDate, [xsi].sdToday, addr Date
  invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_SHORTDATE, addr Date, NULL, addr cDate, 80
  invoke wsprintf, pBuffer, $OfsCStr("Today: %s"), addr cDate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.GoToday
; Purpose:    Select the current day.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.GoToday, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].sdToday
  .if SDWORD ptr ebx >= [xsi].sdMinDay && SDWORD ptr ebx <= [xsi].sdMaxDay
    OCall xsi.SetView, MCMV_MONTH
    OCall xsi.ShowDay, ebx
    mov [xsi].sdFocusDay, ebx
    mov [xsi].sdAnchor, ebx
    OCall xsi.Select, ebx, ebx, MCN_SELCHANGE
    OCall xsi.SendSelect, MCN_SELECT                    ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.IsDate
; Purpose:    Check a date. pSelf is not used.
; Arguments:  Arg1: -> SYSTEMTIME.
; Return:     eax = TRUE if it is valid.

Method NeoMonthCal.IsDate,, pDate:PSYSTEMTIME
  local FileTime:FILETIME, Date:SYSTEMTIME, dDay:DWORD

  invoke SystemTimeToFileTime, pDate, addr FileTime
  .if eax != FALSE                                      ;Wine accepts the 29th of February each year
    invoke MemClone, addr Date, pDate, sizeof(SYSTEMTIME)
    DCall NULL::NeoMonthCal.DateToDay, addr Date
    movzx ecx, Date.wDay
    mov dDay, ecx
    mov edx, eax
    DCall NULL::NeoMonthCal.DayToDate, edx, addr Date
    movzx ecx, Date.wDay
    xor eax, eax
    .if ecx == dDay
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Layout
; Purpose:    Find out how many calendars fit and arrange them.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.Layout, uses xbx xdi xsi
  local CRect:RECT, Cell:POINT, Space:POINT, sdInset:SDWORD, dPrevCals:DWORD, dLines:DWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  m2m dPrevCals, [xsi].dCals, eax
  OCall xsi.GetMetrics, addr Cell
  mov sdInset, $32($OCall(xsi.GetInset))
  mov ecx, eax
  shl ecx, 1
  mov eax, CRect.right
  sub eax, ecx
  mov Space.x, eax
  mov eax, CRect.bottom
  sub eax, ecx
  mov Space.y, eax
  mov [xsi].sdTitleMore, $32($OCall(xsi.Scale, NMC_TITLE_MORE))
  mov [xsi].sdGap, $32($OCall(xsi.Scale, NMC_GAP))
  mov [xsi].dWeekCols, 7
  .ifBitSet [xsi].dStyle, MCS_WEEKNUMBERS
    inc [xsi].dWeekCols
  .endif

  ;Columns
  mov ecx, [xsi].dWeekCols
  imul ecx, Cell.x
  mov eax, Space.x
  mov [xsi].dCalCols, 1
  .if SDWORD ptr eax > ecx
    add ecx, [xsi].sdGap
    add eax, [xsi].sdGap
    xor edx, edx
    div ecx
    uMin eax, NEO_CAL_MAX, eax
    mov [xsi].dCalCols, eax
  .elseif SDWORD ptr eax > 0
    xor edx, edx                                        ;A small window gets smaller cells
    div [xsi].dWeekCols
    mov Cell.x, eax
  .endif

  ;Rows
  mov ecx, Cell.y
  .ifBitSet [xsi].dStyle, MCS_NOTODAY
    xor ecx, ecx
  .endif
  mov eax, Space.y
  sub eax, ecx                                          ;Without the line of today
  mov ecx, Cell.y
  shl ecx, 3
  add ecx, [xsi].sdTitleMore
  mov [xsi].dCalRows, 1
  .if SDWORD ptr eax > ecx
    add ecx, [xsi].sdGap
    add eax, [xsi].sdGap
    xor edx, edx
    div ecx
    mov [xsi].dCalRows, eax
    mov eax, NEO_CAL_MAX
    xor edx, edx
    div [xsi].dCalCols
    uMin [xsi].dCalRows, eax, ecx
    mov [xsi].dCalRows, ecx
  .elseif SDWORD ptr eax > 0
    mov dLines, 9
    .ifBitSet [xsi].dStyle, MCS_NOTODAY
      dec dLines
    .endif
    mov eax, Space.y
    m2z [xsi].sdTitleMore
    xor edx, edx
    div dLines
    mov Cell.y, eax
  .endif
  .if [xsi].dInPopup != FALSE
    mov [xsi].dCalCols, 1
    mov [xsi].dCalRows, 1
  .endif
  mov eax, [xsi].dCalCols
  mul [xsi].dCalRows
  mov [xsi].dCals, eax
  .if eax == 1
    ;The cells of a single calendar grow with the window, up to half of their size
    mov eax, Cell.x
    shr eax, 1
    add eax, Cell.x
    mov ebx, eax
    mov eax, Space.x
    cdq
    idiv [xsi].dWeekCols
    sMin eax, ebx, eax
    sMax Cell.x, eax, ecx
    mov Cell.x, ecx
    mov eax, Cell.y
    shr eax, 1
    add eax, Cell.y
    mov ebx, eax
    mov ecx, 9
    .ifBitSet [xsi].dStyle, MCS_NOTODAY
      dec ecx
    .endif
    mov eax, Space.y
    sub eax, [xsi].sdTitleMore
    cdq
    idiv ecx
    sMin eax, ebx, eax
    sMax Cell.y, eax, ecx
    mov Cell.y, ecx
  .endif
  m2m [xsi].CellSize.x, Cell.x, eax
  m2m [xsi].CellSize.y, Cell.y, eax

  ;Center everything
  mov eax, [xsi].dWeekCols
  imul eax, Cell.x
  mov [xsi].CalSize.x, eax
  add eax, [xsi].sdGap
  imul eax, [xsi].dCalCols
  sub eax, [xsi].sdGap
  mov ecx, CRect.right
  sub ecx, eax
  sar ecx, 1
  mov [xsi].Origin.x, ecx
  mov eax, Cell.y
  shl eax, 3
  add eax, [xsi].sdTitleMore
  mov [xsi].CalSize.y, eax
  add eax, [xsi].sdGap
  imul eax, [xsi].dCalRows
  sub eax, [xsi].sdGap
  .ifBitClr [xsi].dStyle, MCS_NOTODAY
    add eax, Cell.y
  .endif
  mov ecx, CRect.bottom
  sub ecx, eax
  sar ecx, 1
  mov [xsi].Origin.y, ecx
  mov eax, dPrevCals
  .if eax != [xsi].dCals
    OCall xsi.AskDayState
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.MonthToDay
; Purpose:    Return the first day of a month. pSelf is not used.
; Arguments:  Arg1: Month = year*12 + month - 1.
; Return:     eax = Number of days.

Method NeoMonthCal.MonthToDay,, dMonth:DWORD
  local Date:SYSTEMTIME

  mov eax, dMonth
  xor edx, edx
  mov ecx, 12
  div ecx
  mov Date.wYear, ax
  inc edx
  mov Date.wMonth, dx
  mov Date.wDay, 1
  DCall NULL::NeoMonthCal.DateToDay, addr Date
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.MoveTo
; Purpose:    The keyboard goes to a day.
; Arguments:  Arg1: Number of days.
;             Arg2: TRUE = extend the selection.
; Return:     Nothing.

Method NeoMonthCal.MoveTo, uses xbx xdi xsi, sdDay:SDWORD, dExtend:DWORD
  SetObject xsi
  sMax sdDay, [xsi].sdMinDay, ebx
  sMin ebx, [xsi].sdMaxDay, ebx
  .if [xsi].dView != MCMV_MONTH
    mov [xsi].sdFocusDay, ebx
    OCall xsi.ShowDay, ebx
    OCall xsi.Invalidate
    OCall xsi.TellFocus
  .else
    OCall xsi.ShowDay, ebx
    .if dExtend == FALSE || !([xsi].dStyle & MCS_MULTISELECT)
      mov [xsi].sdAnchor, ebx
    .endif
    OCall xsi.Extend, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Navigate
; Purpose:    Show the next or previous period. The selection goes with it.
; Arguments:  Arg1: Number of steps.
;             Arg2: TRUE = steps of a calendar, FALSE = MCM_SETMONTHDELTA or all calendars.
; Return:     Nothing.

Method NeoMonthCal.Navigate, uses xbx xdi xsi, sdSteps:SDWORD, dSingle:DWORD
  local dPrevMonth:DWORD

  SetObject xsi
  mov ebx, $32($OCall(xsi.GetStep))
  .if dSingle == FALSE
    mov ecx, [xsi].dCals
    .if [xsi].dView == MCMV_MONTH && [xsi].dDelta != 0
      mov ecx, [xsi].dDelta
    .endif
    imul ebx, ecx
  .endif
  imul ebx, sdSteps
  m2m dPrevMonth, [xsi].dMonth, eax
  mov eax, [xsi].dMonth
  add eax, ebx
  OCall xsi.ShowMonth, eax
  .if eax != FALSE
    mov eax, [xsi].dMonth                               ;Movement within the range
    sub eax, dPrevMonth
    mov ebx, eax
    DCall NULL::NeoMonthCal.AddMonths, [xsi].sdFocusDay, ebx
    mov edi, eax
    sMax edi, [xsi].sdMinDay, edi
    sMin edi, [xsi].sdMaxDay, edi
    mov [xsi].sdFocusDay, edi
    .if [xsi].dView == MCMV_MONTH && !([xsi].dStyle & (MCS_NOSELCHANGEONNAV or MCS_MULTISELECT)) && \
        [xsi].dInPopup == FALSE
      OCall xsi.Select, edi, edi, MCN_SELCHANGE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.NewFont
; Purpose:    The font has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.NewFont, uses xsi
  SetObject xsi
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  OCall xsi.OnNeoLayout, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local cText[8]:CHR

  SetObject xsi
  invoke MemZero, addr cText, sizeof cText
  invoke GetLocaleInfo, LOCALE_USER_DEFAULT, LOCALE_IFIRSTDAYOFWEEK, addr cText, lengthof cText
  movzx eax, CHR ptr cText[0]
  sub eax, '0'
  .if eax < 7
    mov [xsi].dFirstDay, eax
  .endif
  mov ebx, $32($DCall(NULL::NeoMonthCal.GetToday))
  mov [xsi].sdToday, ebx
  mov [xsi].sdSelFirst, ebx
  mov [xsi].sdSelLast, ebx
  mov [xsi].sdFocusDay, ebx
  mov [xsi].sdAnchor, ebx
  invoke GetLocalTime, addr [xsi].SelTime
  invoke GetLocalTime, addr [xsi].SelTime[sizeof(SYSTEMTIME)]
  mov [xsi].dMonth, $32($DCall(NULL::NeoMonthCal.DayToMonth, ebx))
  invoke SetTimer, [xsi].hWnd, NMC_TIMER_TODAY, 60000, NULL
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetCalCount
; Purpose:    Event procedure for MCM_GETCALENDARCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoMonthCal.OnGetCalCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCals
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetCalID
; Purpose:    Event procedure for MCM_GETCALID message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = CAL_xxx.

Method NeoMonthCal.OnGetCalID,, wParam:WPARAM, lParam:LPARAM
  mov eax, 1                                            ;CAL_GREGORIAN, the only one
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetColor
; Purpose:    Event procedure for MCM_GETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color, CLR_NONE = color of the theme.

Method NeoMonthCal.OnGetColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, -1
  .if wParam < 6
    mov edx, DWORD ptr wParam
    lea xax, [xcx].Colors
    mov eax, COLORREF ptr [xax + sizeof(COLORREF)*xdx]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetCurSel
; Purpose:    Event procedure for MCM_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnGetCurSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if lParam != 0 && !([xsi].dStyle & MCS_MULTISELECT)
    OCall xsi.PutDate, [xsi].sdSelFirst, 0, lParam
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetDelta
; Purpose:    Event procedure for MCM_GETMONTHDELTA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoMonthCal.OnGetDelta,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dDelta
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Enter is needed to open a month or a year.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoMonthCal.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xcx, lParam
  .if xcx != NULL && [xsi].dView != MCMV_MONTH
    .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_RETURN
      or ebx, DLGC_WANTMESSAGE
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetFirstDay
; Purpose:    Event procedure for MCM_GETFIRSTDAYOFWEEK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = First day, 0 = Monday. High word = 1 if it was set.

Method NeoMonthCal.OnGetFirstDay,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dFirstDay
  or eax, [xcx].dUserFirst
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetGridInfo
; Purpose:    Event procedure for MCM_GETCALENDARGRIDINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnGetGridInfo, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Cell:NEO_CAL_CELL, Rct:RECT, cText[128]:CHR, sdStart:SDWORD

  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  .if xbx == NULL
    ExitMethod
  .endif
  assume xbx:ptr MCGRIDINFO
  mov edi, [xbx].iCalendar
  .if edi >= [xsi].dCals && [xbx].dwPart >= MCGIP_CALENDAR
    ExitMethod
  .endif
  mov CHR ptr cText[0], 0
  invoke MemZero, addr Cell, sizeof(NEO_CAL_CELL)
  mov eax, [xbx].dwPart
  .if eax == MCGIP_CALENDARCONTROL
    invoke GetClientRect, [xsi].hWnd, addr Rct
    mov edi, [xsi].dMonth
    mov Cell.sdFirst, $32($DCall(NULL::NeoMonthCal.MonthToDay, edi))
    add edi, [xsi].dCals
    DCall NULL::NeoMonthCal.MonthToDay, edi
    dec eax
    mov Cell.sdLast, eax
  .elseif eax == MCGIP_NEXT || eax == MCGIP_PREV || eax == MCGIP_FOOTER
    mov edx, NMC_PART_NEXT
    .if eax == MCGIP_PREV
      mov edx, NMC_PART_PREV
    .elseif eax == MCGIP_FOOTER
      mov edx, NMC_PART_TODAY
    .endif
    OCall xsi.GetPartRect, edx, addr Rct
    .if [xbx].dwPart == MCGIP_FOOTER
      OCall xsi.GetTodayText, addr cText
    .endif
  .else
    OCall xsi.GetCalRect, edi, addr Rct
    OCall xsi.GetTitle, edi, addr cText
    OCall xsi.GetPeriod, edi
    mov edi, eax
    mov Cell.sdFirst, $32($DCall(NULL::NeoMonthCal.MonthToDay, edi))
    OCall xsi.GetStep
    add edi, eax
    DCall NULL::NeoMonthCal.MonthToDay, edi
    dec eax
    mov Cell.sdLast, eax
    mov edx, Rct.top
    add edx, [xsi].CellSize.y
    add edx, [xsi].sdTitleMore
    mov eax, [xbx].dwPart
    .if eax == MCGIP_CALENDARHEADER
      mov Rct.bottom, edx
    .elseif eax == MCGIP_CALENDARBODY
      mov Rct.top, edx
    .elseif eax == MCGIP_CALENDARROW || eax == MCGIP_CALENDARCELL
      mov ecx, 7
      mov edx, 6
      .if [xsi].dView != MCMV_MONTH
        mov ecx, 4
        mov edx, 3
      .endif
      .if [xbx].iRow >= edx || (eax == MCGIP_CALENDARCELL && [xbx].iCol >= ecx)
        xor eax, eax                                    ;The names of the days have no date
        ExitMethod
      .endif
      mov edi, [xbx].iRow
      imul edi, ecx
      .if eax == MCGIP_CALENDARCELL
        add edi, [xbx].iCol
      .endif
      dec ecx
      mov Rct.top, ecx
      OCall xsi.GetCellCount
      imul eax, [xbx].iCalendar
      add edi, eax
      add Rct.top, edi                                  ;Last cell of the row
      OCall xsi.GetCell, edi, addr Cell
      .if [xbx].dwPart == MCGIP_CALENDARCELL
        OCall xsi.GetCellText, addr Cell, addr cText
        CloneRect Rct, Cell.Bounds, xax
      .else
        mov edi, Rct.top
        CloneRect Rct, Cell.Bounds, xax
        m2m sdStart, Cell.sdFirst, eax
        OCall xsi.GetCell, edi, addr Cell
        m2m Cell.sdFirst, sdStart, eax
        m2m Rct.right, Cell.Bounds.right, eax
      .endif
    .endif
  .endif
  mov eax, Cell.dFlags
  and eax, NMF_SELECTED
  .if eax != 0
    mov eax, TRUE
  .endif
  mov [xbx].bSelected, eax
  .if ([xbx].dwFlags & MCGIF_DATE) && Cell.sdFirst != 0
    invoke MemZero, addr [xbx].stStart, 2*sizeof(SYSTEMTIME)
    DCall NULL::NeoMonthCal.DayToDate, Cell.sdFirst, addr [xbx].stStart
    DCall NULL::NeoMonthCal.DayToDate, Cell.sdLast, addr [xbx].stEnd
  .endif
  .if [xbx].dwFlags & MCGIF_RECT
    CloneRect [xbx].rc, Rct, xax
  .endif
  .if ([xbx].dwFlags & MCGIF_NAME) && [xbx].pszName != NULL && [xbx].cchName != 0
    mov xdi, [xbx].cchName
    dec edi
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      invoke StrCCopyW, [xbx].pszName, addr cText, edi
    else
      inc edi
      invoke MultiByteToWideChar, CP_ACP, 0, addr cText, -1, [xbx].pszName, edi
    endif
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetMaxSel
; Purpose:    Event procedure for MCM_GETMAXSELCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoMonthCal.OnGetMaxSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMaxSel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetMinRect
; Purpose:    Event procedure for MCM_GETMINREQRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnGetMinRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local IdealSize:POINT

  SetObject xsi
  OCall xsi.GetIdealSize, addr IdealSize
  mov xbx, lParam
  xor eax, eax
  .if xbx != NULL
    m2z [xbx].RECT.left
    m2z [xbx].RECT.top
    m2m [xbx].RECT.right, IdealSize.x, eax
    m2m [xbx].RECT.bottom, IdealSize.y, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetMonthRange
; Purpose:    Event procedure for MCM_GETMONTHRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of months.

Method NeoMonthCal.OnGetMonthRange, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdFirst:SDWORD, sdLast:SDWORD

  SetObject xsi
  mov ebx, [xsi].dMonth
  mov edi, ebx
  add edi, [xsi].dCals
  mov sdFirst, $32($DCall(NULL::NeoMonthCal.MonthToDay, ebx))
  DCall NULL::NeoMonthCal.MonthToDay, edi
  dec eax
  mov sdLast, eax
  .if wParam == GMR_DAYSTATE                            ;With the days of other months
    mov sdFirst, $32($OCall(xsi.GetGridStart, sdFirst))
    dec edi
    mov edi, $32($DCall(NULL::NeoMonthCal.MonthToDay, edi))
    OCall xsi.GetGridStart, edi
    add eax, NEO_CAL_CELLS - 1
    mov sdLast, eax
  .endif
  mov xbx, lParam
  .if xbx != NULL
    invoke MemZero, xbx, 2*sizeof(SYSTEMTIME)
    DCall NULL::NeoMonthCal.DayToDate, sdFirst, xbx
    DCall NULL::NeoMonthCal.DayToDate, sdLast, addr [xbx + sizeof(SYSTEMTIME)]
  .endif
  mov eax, [xsi].dCals
  .if wParam == GMR_DAYSTATE
    add eax, 2
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetRange
; Purpose:    Event procedure for MCM_GETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = GDTR_xxx.

Method NeoMonthCal.OnGetRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx != NULL
    invoke MemZero, xbx, 2*sizeof(SYSTEMTIME)
    .if [xsi].dRange & GDTR_MIN
      DCall NULL::NeoMonthCal.DayToDate, [xsi].sdMinDay, xbx
    .endif
    .if [xsi].dRange & GDTR_MAX
      DCall NULL::NeoMonthCal.DayToDate, [xsi].sdMaxDay, addr [xbx + sizeof(SYSTEMTIME)]
    .endif
  .endif
  mov eax, [xsi].dRange
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetSelRange
; Purpose:    Event procedure for MCM_GETSELRANGE message. Only with MCS_MULTISELECT.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnGetSelRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  .if xbx != NULL
    OCall xsi.PutDate, [xsi].sdSelFirst, 0, xbx
    OCall xsi.PutDate, [xsi].sdSelLast, 1, addr [xbx + sizeof(SYSTEMTIME)]
    mov eax, [xsi].dStyle
    and eax, MCS_MULTISELECT
    shr eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetToday
; Purpose:    Event procedure for MCM_GETTODAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnGetToday, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if lParam != 0
    invoke MemZero, lParam, sizeof(SYSTEMTIME)
    DCall NULL::NeoMonthCal.DayToDate, [xsi].sdToday, lParam
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetTodayWidth
; Purpose:    Event procedure for MCM_GETMAXTODAYWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.

Method NeoMonthCal.OnGetTodayWidth, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, cText[128]:CHR

  SetObject xsi
  OCall xsi.GetTodayText, addr cText
  mov ebx, $32($invoke(StrLength, addr cText))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextExtentPoint32, hDC, addr cText, ebx, addr TextSize
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, $32($OCall(xsi.GetInset))
  shl ebx, 1
  mov eax, TextSize.x
  add eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnGetView
; Purpose:    Event procedure for MCM_GETCURRENTVIEW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoMonthCal.OnGetView,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dView
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnHitTest
; Purpose:    Event procedure for MCM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MCHT_xxx.

Method NeoMonthCal.OnHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT, Cell:NEO_CAL_CELL, dHit:DWORD, dCells:DWORD, dCal:DWORD, sdRow:SDWORD, sdCol:SDWORD

  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr MCHITTESTINFO
  m2m Pnt.x, [xbx].pt.x, eax
  m2m Pnt.y, [xbx].pt.y, eax
  mov dHit, MCHT_NOWHERE
  m2z dCal
  mov sdRow, -1
  mov sdCol, -1
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke IsPntInRect, addr Pnt, addr Rct
  .if eax != FALSE
    mov dHit, MCHT_CALENDARCONTROL
  .endif
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov dCells, eax
  OCall xsi.PartAt, Pnt.x, Pnt.y
  .if eax == NMC_PART_PREV
    mov dHit, MCHT_TITLEBTNPREV
    OCall xsi.GetPartRect, NMC_PART_PREV, addr Rct
  .elseif eax == NMC_PART_NEXT
    mov dHit, MCHT_TITLEBTNNEXT
    OCall xsi.GetPartRect, NMC_PART_NEXT, addr Rct
  .elseif eax == NMC_PART_TODAY
    mov dHit, MCHT_TODAYLINK
    OCall xsi.GetPartRect, NMC_PART_TODAY, addr Rct
  .else
    ;Which calendar?
    xor edi, edi
    .while edi < [xsi].dCals
      OCall xsi.GetCalRect, edi, addr Rct
      invoke IsPntInRect, addr Pnt, addr Rct
      .if eax != FALSE
        mov dCal, edi
        mov dHit, MCHT_CALENDARBK
        mov eax, Rct.top
        add eax, [xsi].CellSize.y
        add eax, [xsi].sdTitleMore
        .if SDWORD ptr eax > Pnt.y
          mov Rct.bottom, eax
          mov dHit, MCHT_TITLEBK
          ;The month is on the left side of the year
          mov eax, Rct.left
          add eax, Rct.right
          sar eax, 1
          mov ecx, [xsi].CellSize.x
          mov edx, eax
          sub edx, ecx
          add ecx, eax
          .if SDWORD ptr edx <= Pnt.x && SDWORD ptr ecx > Pnt.x
            mov dHit, MCHT_TITLEMONTH
            .if SDWORD ptr eax <= Pnt.x
              mov dHit, MCHT_TITLEYEAR
            .endif
          .endif
        .elseif [xsi].dView == MCMV_MONTH
          mov eax, Pnt.y
          sub eax, Rct.top
          sub eax, [xsi].sdTitleMore
          xor edx, edx
          div [xsi].CellSize.y
          sub eax, 2
          mov sdRow, eax
          mov eax, Pnt.x
          sub eax, Rct.left
          xor edx, edx
          div [xsi].CellSize.x
          mov ecx, [xsi].dWeekCols
          sub ecx, 7
          sub eax, ecx
          mov sdCol, eax
          .if sdRow == -1 && SDWORD ptr eax >= 0
            mov dHit, MCHT_CALENDARDAY
          .elseif eax == -1 && sdRow != -1
            mov dHit, MCHT_CALENDARWEEKNUM
          .endif
        .endif
        .break
      .endif
      inc edi
    .endw
    xor edi, edi
    .while edi < dCells
      OCall xsi.GetCell, edi, addr Cell
      .if !(Cell.dFlags & NMF_HIDDEN)
        invoke IsPntInRect, addr Pnt, addr Cell.Bounds
        .if eax != FALSE
          CloneRect Rct, Cell.Bounds, xax
          mov dHit, MCHT_CALENDARDATE
          .if Cell.dFlags & NMF_TRAILING
            mov dHit, MCHT_CALENDARDATENEXT
            mov ecx, $32($DCall(NULL::NeoMonthCal.DayToMonth, Cell.sdFirst))
            .if SDWORD ptr ecx < [xsi].dMonth
              mov dHit, MCHT_CALENDARDATEPREV
            .endif
          .endif
          invoke MemZero, addr [xbx].st_, sizeof(SYSTEMTIME)
          DCall NULL::NeoMonthCal.DayToDate, Cell.sdFirst, addr [xbx].st_
          .break
        .endif
      .endif
      inc edi
    .endw
  .endif
  m2m [xbx].uHit, dHit, eax
  .if [xbx].cbSize >= sizeof(MCHITTESTINFO)
    CloneRect [xbx].rc, Rct, xax
    m2m [xbx].iOffset, dCal, eax
    m2m [xbx].iRow, sdRow, eax
    m2m [xbx].iCol, sdCol, eax
  .endif
  assume xbx:NOTHING
  mov eax, dHit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dShift:DWORD, dCtrl:DWORD, sdStep:SDWORD

  SetObject xsi
  invoke GetKeyState, VK_SHIFT
  and eax, 8000h
  mov dShift, eax
  invoke GetKeyState, VK_CONTROL
  and eax, 8000h
  mov dCtrl, eax
  mov ebx, DWORD ptr wParam
  mov edi, [xsi].sdFocusDay
  .if dCtrl != 0 && ebx == VK_UP                        ;Longer period
    mov eax, [xsi].dView
    inc eax
    OCall xsi.SetView, eax
  .elseif dCtrl != 0 && ebx == VK_DOWN
    OCall xsi.ZoomIn, edi
  .elseif ebx == VK_RETURN || ebx == VK_SPACE
    .if [xsi].dView != MCMV_MONTH
      OCall xsi.ZoomIn, edi
    .elseif ebx == VK_RETURN || [xsi].dInPopup == FALSE
      OCall xsi.SendSelect, MCN_SELECT                  ;Last call, it can destroy the object
    .endif
  .elseif ebx == VK_PRIOR || ebx == VK_NEXT
    mov sdStep, $32($OCall(xsi.GetStep))
    .if dCtrl != 0
      mov sdStep, 12
      .if [xsi].dView != MCMV_MONTH
        mov sdStep, 1200
      .endif
    .endif
    .if ebx == VK_PRIOR
      neg sdStep
    .endif
    DCall NULL::NeoMonthCal.AddMonths, edi, sdStep
    OCall xsi.MoveTo, eax, dShift                       ;Last call, it can destroy the object
  .elseif ebx == VK_HOME || ebx == VK_END
    mov edi, $32($DCall(NULL::NeoMonthCal.DayToMonth, edi))
    mov sdStep, $32($OCall(xsi.GetStep))
    mov eax, edi
    xor edx, edx
    div sdStep
    mul sdStep
    .if ebx == VK_END
      add eax, sdStep
    .endif
    mov edi, eax
    DCall NULL::NeoMonthCal.MonthToDay, edi
    .if ebx == VK_END
      dec eax
    .endif
    OCall xsi.MoveTo, eax, dShift                       ;Last call, it can destroy the object
  .elseif ebx >= VK_LEFT && ebx <= VK_DOWN
    mov eax, 1
    .if ebx == VK_UP || ebx == VK_DOWN
      mov eax, 7
      .if [xsi].dView != MCMV_MONTH
        mov eax, 4
      .endif
    .endif
    .if ebx == VK_LEFT || ebx == VK_UP
      neg eax
    .endif
    .if [xsi].dView == MCMV_MONTH
      add edi, eax
    .else
      .if [xsi].dView == MCMV_DECADE
        imul eax, eax, 12
      .elseif [xsi].dView == MCMV_CENTURY
        imul eax, eax, 120
      .endif
      mov sdStep, eax
      mov edi, $32($DCall(NULL::NeoMonthCal.AddMonths, edi, sdStep))
    .endif
    OCall xsi.MoveTo, edi, dShift                       ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnKillFocus, wParam, lParam
  OCall xsi.Invalidate
  OCall xsi.SendNotify, NULL, NM_KILLFOCUS              ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. With Ctrl it changes the view.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, wParam.DOUBLEWORD.HiWrd
  add [xsi].sdWheel, eax
  mov eax, [xsi].sdWheel
  cdq
  mov ecx, WHEEL_DELTA
  idiv ecx
  mov [xsi].sdWheel, edx
  .if eax != 0 && !([xsi].dCtlState & NEOS_DISABLED)
    mov ebx, eax
    .if wParam & MK_CONTROL
      .if SDWORD ptr ebx < 0
        mov eax, [xsi].dView
        inc eax
        OCall xsi.SetView, eax
      .else
        OCall xsi.ZoomIn, [xsi].sdFocusDay
      .endif
    .else
      neg ebx
      OCall xsi.Navigate, ebx, FALSE                    ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetColor
; Purpose:    Event procedure for MCM_SETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color, CLR_NONE = color of the theme.

Method NeoMonthCal.OnSetColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, -1
  .if wParam < 6
    mov ecx, DWORD ptr wParam
    lea xdx, [xsi].Colors
    lea xdx, [xdx + sizeof(COLORREF)*xcx]
    mov ebx, COLORREF ptr [xdx]
    mov eax, DWORD ptr lParam
    .if eax == NEO_CLR_DEFAULT
      mov eax, CLR_NONE
    .endif
    mov COLORREF ptr [xdx], eax
    OCall xsi.Invalidate
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetCurSel
; Purpose:    Event procedure for MCM_SETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetCurSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if lParam != 0 && !([xsi].dStyle & MCS_MULTISELECT)
    OCall xsi.SelectDates, lParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetDayState
; Purpose:    Event procedure for MCM_SETDAYSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetDayState, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  xor eax, eax
  .if ebx != 0 && ebx <= NEO_CAL_MAX + 2 && lParam != 0
    shl ebx, 2
    invoke MemClone, addr [xsi].DayState, lParam, ebx
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetDelta
; Purpose:    Event procedure for MCM_SETMONTHDELTA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoMonthCal.OnSetDelta, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dDelta
  m2m [xsi].dDelta, DWORD ptr wParam, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetFirstDay
; Purpose:    Event procedure for MCM_SETFIRSTDAYOFWEEK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous first day, 0 = Monday.

Method NeoMonthCal.OnSetFirstDay, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dFirstDay
  .if lParam < 7
    m2m [xsi].dFirstDay, DWORD ptr lParam, eax
    mov [xsi].dUserFirst, 10000h                        ;Not the one of Windows
    OCall xsi.Invalidate
  .endif
  mov eax, ebx
  or eax, [xsi].dUserFirst
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  OCall xsi.Invalidate
  OCall xsi.TellFocus
  OCall xsi.SendNotify, NULL, NM_SETFOCUS               ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetMaxSel
; Purpose:    Event procedure for MCM_SETMAXSELCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetMaxSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if ([xcx].dStyle & MCS_MULTISELECT) && DWORD ptr wParam != 0
    m2m [xcx].dMaxSel, DWORD ptr wParam, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetRange
; Purpose:    Event procedure for MCM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx == NULL
    xor eax, eax
    ExitMethod
  .endif
  .if wParam & GDTR_MIN
    DCall NULL::NeoMonthCal.IsDate, xbx
    .if eax == FALSE
      ExitMethod
    .endif
  .endif
  .if wParam & GDTR_MAX
    DCall NULL::NeoMonthCal.IsDate, addr [xbx + sizeof(SYSTEMTIME)]
    .if eax == FALSE
      ExitMethod
    .endif
  .endif
  mov [xsi].sdMinDay, NMC_FIRST_DAY
  mov [xsi].sdMaxDay, NMC_LAST_DAY
  mov eax, DWORD ptr wParam
  and eax, GDTR_MIN or GDTR_MAX
  mov [xsi].dRange, eax
  .if eax & GDTR_MIN
    DCall NULL::NeoMonthCal.DateToDay, xbx
    sMax eax, NMC_FIRST_DAY, eax
    mov [xsi].sdMinDay, eax
  .endif
  .if [xsi].dRange & GDTR_MAX
    DCall NULL::NeoMonthCal.DateToDay, addr [xbx + sizeof(SYSTEMTIME)]
    mov [xsi].sdMaxDay, eax
  .endif
  mov eax, [xsi].sdMinDay
  .if SDWORD ptr eax > [xsi].sdMaxDay                   ;Wrong order
    m2m [xsi].sdMinDay, [xsi].sdMaxDay, ecx
    mov [xsi].sdMaxDay, eax
  .endif
  OCall xsi.Select, [xsi].sdSelFirst, [xsi].sdSelLast, 0
  m2m [xsi].sdFocusDay, [xsi].sdSelLast, eax
  m2m [xsi].sdAnchor, [xsi].sdSelFirst, eax
  OCall xsi.ShowDay, [xsi].sdSelFirst
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetSelRange
; Purpose:    Event procedure for MCM_SETSELRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetSelRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  .if xbx != NULL && ([xsi].dStyle & MCS_MULTISELECT)
    OCall xsi.SelectDates, xbx, addr [xbx + sizeof(SYSTEMTIME)]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetToday
; Purpose:    Event procedure for MCM_SETTODAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnSetToday, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if lParam == 0
    mov [xsi].dUserToday, FALSE
    DCall NULL::NeoMonthCal.GetToday
  .else
    mov [xsi].dUserToday, TRUE
    DCall NULL::NeoMonthCal.DateToDay, lParam
  .endif
  mov [xsi].sdToday, eax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSetView
; Purpose:    Event procedure for MCM_SETCURRENTVIEW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.OnSetView,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetView, DWORD ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnSizeRect
; Purpose:    Event procedure for MCM_SIZERECTTOMIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnSizeRect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local IdealSize:POINT, sdInset:SDWORD, sdFoot:SDWORD, Cell:POINT

  SetObject xsi
  ;The largest size below this one that is filled with calendars
  OCall xsi.GetIdealSize, addr IdealSize
  OCall xsi.GetMetrics, addr Cell
  mov sdInset, $32($OCall(xsi.GetInset))
  shl sdInset, 1
  m2m sdFoot, Cell.y, eax
  .ifBitSet [xsi].dStyle, MCS_NOTODAY
    m2z sdFoot
  .endif
  OCall xsi.Scale, NMC_GAP
  mov edi, eax
  mov xbx, lParam
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  sub eax, sdInset
  add eax, edi
  mov ecx, IdealSize.x
  sub ecx, sdInset
  add ecx, edi
  cdq
  idiv ecx
  sMax eax, 1, eax
  imul eax, ecx
  sub eax, edi
  add eax, sdInset
  add eax, [xbx].RECT.left
  mov [xbx].RECT.right, eax
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  sub eax, sdInset
  sub eax, sdFoot
  add eax, edi
  mov ecx, IdealSize.y
  sub ecx, sdInset
  sub ecx, sdFoot
  add ecx, edi
  cdq
  idiv ecx
  sMax eax, 1, eax
  imul eax, ecx
  sub eax, edi
  add eax, sdInset
  add eax, sdFoot
  add eax, [xbx].RECT.top
  mov [xbx].RECT.bottom, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnStyleChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == GWL_STYLE
    mov xax, lParam
    m2m [xsi].dStyle, [xax].STYLESTRUCT.styleNew, ecx
    OCall xsi.OnNeoLayout, 0, 0
    OCall xsi.AskDayState
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The button for the next month is held down, or a new day has begun.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMonthCal.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NMC_TIMER_REPEAT
    invoke SetTimer, [xsi].hWnd, NMC_TIMER_REPEAT, 150, NULL
    mov ebx, [xsi].dPressedPart
    .if ebx == [xsi].dHotPart
      .if ebx == NMC_PART_PREV || ebx == NMC_PART_NEXT
        OCall xsi.PressPart, ebx                        ;Last call, it can destroy the object
      .endif
    .endif
  .elseif [xsi].dUserToday == FALSE
    DCall NULL::NeoMonthCal.GetToday
    .if eax != [xsi].sdToday
      mov [xsi].sdToday, eax
      OCall xsi.Invalidate
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Paint
; Purpose:    Paint the control.
; Arguments:  Arg1: -> RECT of the client area.
; Return:     Nothing.

Method NeoMonthCal.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, cText[128]:CHR, dRadius:DWORD, hPrevFont:HFONT, dCells:DWORD, dPart:DWORD
  local Date:SYSTEMTIME, cDate[80]:CHR

  SetObject xsi
  .if [xsi].dMonth == 0
    ExitMethod
  .endif
  .if [xsi].dAsked == FALSE
    mov [xsi].dAsked, TRUE                              ;A dialog isn't ready when it creates the controls
    OCall xsi.AskDayState
  .endif
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  m2z dRadius
  .if [xsi].dInPopup == FALSE
    OCall xsi.PaintFocus, xbx
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  .endif
  mov ebx, $32($OCall(xsi.Scale, -NMC_RING))            ;In a popup it is outside of the window
  GrowRect Rct, ebx
  mov ebx, NTC_BORDER
  .if [xsi].dCtlState & NEOS_DISABLED
    mov ebx, NTC_BORDER_DISABLED
  .endif
  OCall xsi.GetFrameColor, ebx
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, $32($OCall(xsi.Scale, -1))
  GrowRect Rct, ebx
  .if dRadius != 0
    add dRadius, ebx
  .endif
  mov ebx, NTC_FACE
  .if [xsi].dCtlState & NEOS_DISABLED
    mov ebx, NTC_FACE_DISABLED
  .endif
  OCall xsi.GetPartColor, MCSC_BACKGROUND, ebx
  OCall xsi.FillBox, addr Rct, dRadius, eax

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov dCells, eax

  xor edi, edi
  .while edi < [xsi].dCals
    ;Background of MCM_SETCOLOR
    .if [xsi].Colors[sizeof(COLORREF)*MCSC_MONTHBK] != CLR_NONE
      OCall xsi.GetCalRect, edi, addr Rct
      OCall xsi.GetPartColor, MCSC_MONTHBK, NTC_FACE
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif
    .if [xsi].Colors[sizeof(COLORREF)*MCSC_TITLEBK] != CLR_NONE
      OCall xsi.GetCalRect, edi, addr Rct
      mov eax, Rct.top
      add eax, [xsi].CellSize.y
      add eax, [xsi].sdTitleMore
      mov Rct.bottom, eax
      OCall xsi.GetPartColor, MCSC_TITLEBK, NTC_FACE
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif

    ;Title
    mov dPart, NMC_PART_TITLE
    .if edi != 0
      mov eax, dCells
      lea eax, [eax + edi + NMC_PART_CELL - 1]
      mov dPart, eax
    .endif
    OCall xsi.GetPartRect, dPart, addr Rct
    mov ebx, $32($OCall(xsi.PaintFace, addr Rct, dPart))
    mov eax, dPart
    .if eax != [xsi].dHotPart && [xsi].Colors[sizeof(COLORREF)*MCSC_TITLETEXT] != CLR_NONE
      mov ebx, $32($OCall(xsi.GetPartColor, MCSC_TITLETEXT, NTC_TEXT))
    .endif
    OCall xsi.GetTitle, edi, addr cText
    OCall xsi.DrawCell, addr cText, addr Rct, ebx
    .if [xsi].dView == MCMV_MONTH
      OCall xsi.PaintNames, edi
    .endif
    inc edi
  .endw

  xor ebx, ebx
  .while ebx < dCells
    OCall xsi.PaintCell, ebx
    inc ebx
  .endw

  ;Arrows
  OCall xsi.GetPartRect, NMC_PART_PREV, addr Rct
  mov ebx, $32($OCall(xsi.PaintFace, addr Rct, NMC_PART_PREV))
  OCall xsi.DrawArrow, addr Rct, NEO_ARROW_LEFT, ebx
  OCall xsi.GetPartRect, NMC_PART_NEXT, addr Rct
  mov ebx, $32($OCall(xsi.PaintFace, addr Rct, NMC_PART_NEXT))
  OCall xsi.DrawArrow, addr Rct, NEO_ARROW_RIGHT, ebx

  ;Today
  .ifBitClr [xsi].dStyle, MCS_NOTODAY
    OCall xsi.GetPartRect, NMC_PART_TODAY, addr Rct
    mov ebx, $32($OCall(xsi.PaintFace, addr Rct, NMC_PART_TODAY))
    OCall xsi.GetTodayText, addr cText
    OCall xsi.DrawCell, addr cText, addr Rct, ebx
  .endif
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PaintCell
; Purpose:    Paint a cell.
; Arguments:  Arg1: Number of the cell, all calendars together.
; Return:     Nothing.

Method NeoMonthCal.PaintCell, uses xbx xdi xsi, dCell:DWORD
  local dFace:DWORD, BackColor:COLORREF, Mark:RECT
  local Cell:NEO_CAL_CELL, Rct:RECT, cText[80]:CHR, dClrText:DWORD, dRadius:DWORD, hPrevFont:HFONT

  SetObject xsi
  OCall xsi.GetCell, dCell, addr Cell
  .if !(Cell.dFlags & NMF_HIDDEN)
    OCall xsi.GetCellText, addr Cell, addr cText
    CloneRect Rct, Cell.Bounds, xax
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
    invoke GdiFlush
    xor edi, edi                                        ;Background
    mov dClrText, NTC_TEXT
    .if Cell.dFlags & NMF_TRAILING
      mov dClrText, NTC_TEXT_DISABLED
    .endif
    mov eax, dCell
    add eax, NMC_PART_CELL
    .if ([xsi].dCtlState & NEOS_DISABLED) || (Cell.dFlags & NMF_DISABLED)
      mov dClrText, NTC_TEXT_DISABLED
    .elseif Cell.dFlags & NMF_SELECTED
      .if ([xsi].dCtlState & NEOS_FOCUSED) || [xsi].dInPopup != FALSE
        mov edi, NTC_ACCENT
        .if eax == [xsi].dHotPart
          mov edi, NTC_ACCENT_HOT
        .endif
        mov dClrText, NTC_ACCENT_TEXT
      .else
        mov edi, NTC_SELECTION
        mov dClrText, NTC_TEXT_PRESSED
      .endif
    .elseif eax == [xsi].dHotPart
      mov edi, NTC_FACE_HOT
      mov dClrText, NTC_TEXT_HOT
    .endif

    ;Frame: focus or today
    mov ebx, NTC_COUNT
    .if (Cell.dFlags & NMF_TODAY) && !([xsi].dStyle & MCS_NOTODAYCIRCLE)
      mov ebx, NTC_ACCENT
    .endif
    .if (Cell.dFlags & NMF_FOCUS) && !([xsi].dCtlState & (NEOS_HIDEFOCUS or NEOS_DISABLED))
      .if [xsi].dInPopup != FALSE || ([xsi].dCtlState & NEOS_FOCUSED)
        mov ebx, NTC_FOCUS
      .endif
    .endif
    .if ebx == NTC_FOCUS
      OCall xsi.GetPartColor, MCSC_MONTHBK, NTC_FACE
      mov ecx, edi
      .if ecx == 0
        mov ecx, NTC_FACE
      .endif
      mov dFace, ecx
      mov BackColor, eax
      CloneRect Mark, Rct, xax
      mov ebx, $32($OCall(xsi.Scale, 2))                ;The days are small, use the space between them
      GrowRect Mark, ebx
      mov ebx, NTC_FOCUS
      OCall xsi.PaintFocusBox, addr Mark, dFace, BackColor
      .if eax != FALSE
        mov ebx, NTC_COUNT                              ;Frame and face are painted
        xor edi, edi
      .endif
    .endif
    .if ebx != NTC_COUNT
      .if ebx == NTC_FOCUS
        OCall xsi.GetFocusColor
      .else
        OCall xsi.GetColor, ebx
      .endif
      OCall xsi.FillBox, addr Rct, dRadius, eax
      mov ebx, $32($OCall(xsi.Scale, -1))
      GrowRect Rct, ebx
      add dRadius, ebx
      .if edi == NTC_ACCENT || edi == NTC_ACCENT_HOT    ;Make the frame visible on the accent color
        OCall xsi.GetPartColor, MCSC_MONTHBK, NTC_FACE
        OCall xsi.FillBox, addr Rct, dRadius, eax
        GrowRect Rct, ebx
        add dRadius, ebx
      .elseif edi == 0
        OCall xsi.GetPartColor, MCSC_MONTHBK, NTC_FACE
        OCall xsi.FillBox, addr Rct, dRadius, eax
      .endif
    .endif
    .if edi != 0
      OCall xsi.GetColor, edi
      OCall xsi.FillBox, addr Rct, dRadius, eax
    .endif

    mov hPrevFont, 0
    .if Cell.dFlags & NMF_BOLD
      OCall xsi.GetBoldFont
      mov xdx, xax
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xdx)
    .endif
    .if dClrText == NTC_TEXT
      OCall xsi.GetPartColor, MCSC_TEXT, NTC_TEXT
    .elseif (Cell.dFlags & NMF_TRAILING) && dClrText == NTC_TEXT_DISABLED
      OCall xsi.GetPartColor, MCSC_TRAILINGTEXT, NTC_TEXT_DISABLED
    .else
      OCall xsi.GetColor, dClrText
    .endif
    mov ebx, eax
    .if [xsi].dView == MCMV_CENTURY                     ;Two lines
      invoke SetTextColor, [xsi].Canvas.hDC, ebx
      OCall xsi.GetMetrics, addr Rct
      mov edi, Cell.Bounds.top
      add edi, Cell.Bounds.bottom
      sar edi, 1
      sub edi, eax
      mov Cell.Bounds.top, edi
      invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Cell.Bounds, \
                       DT_CENTER or DT_NOPREFIX or DT_NOCLIP
    .else
      OCall xsi.DrawCell, addr cText, addr Cell.Bounds, ebx
    .endif
    .if hPrevFont != 0
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PaintFace
; Purpose:    Paint the background of a part under the mouse.
; Arguments:  Arg1: -> RECT.
;             Arg2: Part.
; Return:     eax = Color of the text.

Method NeoMonthCal.PaintFace, uses xbx xdi xsi, pRect:PRECT, dPart:DWORD
  local dRadius:DWORD

  SetObject xsi
  mov edi, NTC_TEXT
  .if [xsi].dCtlState & NEOS_DISABLED
    mov edi, NTC_TEXT_DISABLED
  .else
    mov eax, dPart
    .if eax == [xsi].dHotPart
      mov ebx, NTC_FACE_HOT
      mov edi, NTC_TEXT_HOT
      .if eax == [xsi].dPressedPart
        mov ebx, NTC_FACE_PRESSED
        mov edi, NTC_TEXT_PRESSED
      .endif
      mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
      invoke GdiFlush
      OCall xsi.GetColor, ebx
      OCall xsi.FillBox, pRect, dRadius, eax
    .endif
  .endif
  OCall xsi.GetColor, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PaintNames
; Purpose:    Paint the names of the days and the numbers of the weeks.
; Arguments:  Arg1: Number of the calendar.
; Return:     Nothing.

Method NeoMonthCal.PaintNames, uses xbx xdi xsi, dCal:DWORD
  local CalRect:RECT, Rct:RECT, sdStart:SDWORD, dShift:DWORD, dRule:DWORD, dColor:COLORREF
  local Date:SYSTEMTIME, cText[80]:CHR

  SetObject xsi
  OCall xsi.GetCalRect, dCal, addr CalRect
  mov ebx, NTC_TEXT
  .if [xsi].dCtlState & NEOS_DISABLED
    mov ebx, NTC_TEXT_DISABLED
  .endif
  mov dColor, $32($OCall(xsi.GetPartColor, MCSC_TEXT, ebx))
  mov eax, CalRect.top
  add eax, [xsi].CellSize.y
  add eax, [xsi].sdTitleMore
  mov Rct.top, eax
  add eax, [xsi].CellSize.y
  mov Rct.bottom, eax
  mov eax, [xsi].dWeekCols
  sub eax, 7
  imul eax, [xsi].CellSize.x
  add eax, CalRect.left
  mov Rct.left, eax
  xor ebx, ebx
  .while ebx < 7
    mov eax, Rct.left
    add eax, [xsi].CellSize.x
    mov Rct.right, eax
    mov eax, ebx
    add eax, [xsi].dFirstDay
    xor edx, edx
    mov ecx, 7
    div ecx
    mov edi, edx
    add edx, 60h                                        ;LOCALE_SSHORTESTDAYNAME1 = Monday
    invoke GetLocaleInfo, LOCALE_USER_DEFAULT, edx, addr cText, lengthof cText
    .if eax == 0
      lea edx, [edi + LOCALE_SABBREVDAYNAME1]
      invoke GetLocaleInfo, LOCALE_USER_DEFAULT, edx, addr cText, lengthof cText
    .endif
    OCall xsi.DrawCell, addr cText, addr Rct, dColor
    m2m Rct.left, Rct.right, eax
    inc ebx
  .endw

  ;Line below the names
  invoke GdiFlush
  mov ebx, $32($OCall(xsi.Scale, 1))
  mov eax, Rct.bottom
  sub eax, ebx
  mov Rct.top, eax
  m2m Rct.left, CalRect.left, eax
  m2m Rct.right, CalRect.right, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax

  .if [xsi].dWeekCols > 7
    ;The rule of Windows: the week belongs to the year of its first, fourth or last day
    invoke GetLocaleInfo, LOCALE_USER_DEFAULT, LOCALE_IFIRSTWEEKOFYEAR, addr cText, lengthof cText
    mov dShift, 6
    .if CHR ptr cText[0] == '1'
      m2z dShift
    .elseif CHR ptr cText[0] == '2'
      mov dShift, 3
    .endif
    mov ebx, [xsi].dMonth
    add ebx, dCal
    mov ebx, $32($DCall(NULL::NeoMonthCal.MonthToDay, ebx))
    mov sdStart, $32($OCall(xsi.GetGridStart, ebx))
    mov eax, CalRect.left
    mov Rct.left, eax
    add eax, [xsi].CellSize.x
    mov Rct.right, eax
    mov edi, 6
    .while edi != 0
      m2m Rct.top, Rct.bottom, eax
      add eax, [xsi].CellSize.y
      mov Rct.bottom, eax
      mov ebx, sdStart
      add ebx, dShift
      DCall NULL::NeoMonthCal.DayToDate, ebx, addr Date
      mov Date.wMonth, 1
      mov Date.wDay, 1
      DCall NULL::NeoMonthCal.DateToDay, addr Date
      sub ebx, eax
      mov eax, ebx
      xor edx, edx
      mov ecx, 7
      div ecx
      inc eax
      invoke wsprintf, addr cText, $OfsCStr("%u"), eax
      OCall xsi.GetColor, NTC_TEXT_DISABLED
      mov ebx, eax
      OCall xsi.DrawCell, addr cText, addr Rct, ebx
      add sdStart, 7
      dec edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NMC_PART_xxx or NEO_PART_NONE.

Method NeoMonthCal.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, Rct:RECT, Cell:NEO_CAL_CELL, dCells:DWORD

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov ebx, NMC_PART_PREV
  .while ebx <= NMC_PART_TODAY
    OCall xsi.GetPartRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  OCall xsi.GetCellCount
  imul eax, [xsi].dCals
  mov dCells, eax
  xor ebx, ebx
  .while ebx < dCells
    OCall xsi.GetCell, ebx, addr Cell
    invoke IsPntInRect, addr Pnt, addr Cell.Bounds
    .if eax != FALSE
      .if Cell.dFlags & (NMF_HIDDEN or NMF_DISABLED)
        mov eax, NEO_PART_NONE
      .else
        lea eax, [ebx + NMC_PART_CELL]
      .endif
      ExitMethod
    .endif
    inc ebx
  .endw
  ;Titles of the other calendars
  mov edi, 1
  .while edi < [xsi].dCals
    mov ebx, dCells
    lea ebx, [ebx + edi + NMC_PART_CELL - 1]
    OCall xsi.GetPartRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
    inc edi
  .endw
  mov eax, NEO_PART_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.PartCancel, uses xsi
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NMC_TIMER_REPEAT
  mov [xsi].dDragging, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PartDrag
; Purpose:    The mouse selects several days.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoMonthCal.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Cell:NEO_CAL_CELL

  SetObject xsi
  .if [xsi].dDragging != FALSE
    mov ebx, $32($OCall(xsi.PartAt, sdX, sdY))
    sub ebx, NMC_PART_CELL
    OCall xsi.GetCellCount
    imul eax, [xsi].dCals
    .if SDWORD ptr ebx >= 0 && ebx < eax
      OCall xsi.GetCell, ebx, addr Cell
      .ifBitClr [xsi].dStyle, MCS_MULTISELECT
        m2m [xsi].sdAnchor, Cell.sdFirst, eax
      .endif
      mov eax, Cell.sdFirst
      .if eax != [xsi].sdFocusDay && !(Cell.dFlags & NMF_TRAILING)
        OCall xsi.Extend, Cell.sdFirst                  ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PartPress
; Purpose:    A mouse button or finger was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoMonthCal.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Cell:NEO_CAL_CELL

  SetObject xsi
  mov ebx, dPart
  mov [xsi].dDragging, FALSE
  .if ebx == NMC_PART_PREV || ebx == NMC_PART_NEXT
    invoke SetTimer, [xsi].hWnd, NMC_TIMER_REPEAT, 500, NULL
    mov eax, 1
    .if ebx == NMC_PART_PREV
      mov eax, -1
    .endif
    OCall xsi.Navigate, eax, FALSE                      ;Last call, it can destroy the object
  .elseif ebx >= NMC_PART_CELL && [xsi].dView == MCMV_MONTH
    OCall xsi.IsTouchInput
    .if eax == FALSE
      sub ebx, NMC_PART_CELL
      OCall xsi.GetCell, ebx, addr Cell
      OCall xsi.GetCellCount
      imul eax, [xsi].dCals
      .if ebx < eax && !(Cell.dFlags & NMF_TRAILING)
        mov [xsi].dDragging, TRUE
        invoke GetKeyState, VK_SHIFT
        .if !(eax & 8000h) || !([xsi].dStyle & MCS_MULTISELECT)
          m2m [xsi].sdAnchor, Cell.sdFirst, eax
        .endif
        OCall xsi.Extend, Cell.sdFirst                  ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if it is still on the part.
; Return:     Nothing.

Method NeoMonthCal.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  local Cell:NEO_CAL_CELL

  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NMC_TIMER_REPEAT
  mov ebx, dPart
  .if [xsi].dDragging != FALSE
    mov [xsi].dDragging, FALSE
    OCall xsi.SendSelect, MCN_SELECT                    ;Last call, it can destroy the object
  .elseif dInside != FALSE && ebx > NMC_PART_NEXT
    OCall xsi.PressPart, ebx                            ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PressPart
; Purpose:    Do what a click on a part does.
; Arguments:  Arg1: Part.
; Return:     Nothing.

Method NeoMonthCal.PressPart, uses xbx xsi, dPart:DWORD
  local Cell:NEO_CAL_CELL

  SetObject xsi
  mov ebx, dPart
  .if ebx == NMC_PART_PREV
    OCall xsi.Navigate, -1, FALSE                       ;Last call, it can destroy the object
  .elseif ebx == NMC_PART_NEXT
    OCall xsi.Navigate, 1, FALSE                        ;Last call, it can destroy the object
  .elseif ebx == NMC_PART_TODAY
    OCall xsi.GoToday                                   ;Last call, it can destroy the object
  .else
    OCall xsi.GetCellCount
    imul eax, [xsi].dCals
    add eax, NMC_PART_CELL
    .if ebx == NMC_PART_TITLE || ebx >= eax
      mov eax, [xsi].dView
      inc eax
      OCall xsi.SetView, eax                            ;Does nothing after the last view
    .else
      sub ebx, NMC_PART_CELL
      OCall xsi.GetCell, ebx, addr Cell
      .if [xsi].dView == MCMV_MONTH
        OCall xsi.MoveTo, Cell.sdFirst, FALSE
        OCall xsi.SendSelect, MCN_SELECT                ;Last call, it can destroy the object
      .else
        OCall xsi.ZoomIn, Cell.sdFirst
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.PutDate
; Purpose:    Return a day with the time of the last selection.
; Arguments:  Arg1: Number of days.
;             Arg2: 0 = first, 1 = last selected day.
;             Arg3: -> SYSTEMTIME.
; Return:     Nothing.

Method NeoMonthCal.PutDate, uses xbx xsi, sdDay:SDWORD, dIndex:DWORD, pDate:PSYSTEMTIME
  SetObject xsi
  mov eax, dIndex
  imul eax, eax, sizeof(SYSTEMTIME)
  lea xdx, [xsi].SelTime
  add xdx, xax
  invoke MemClone, pDate, xdx, sizeof(SYSTEMTIME)
  DCall NULL::NeoMonthCal.DayToDate, sdDay, pDate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Select
; Purpose:    Select one or more days.
; Arguments:  Arg1: First day.
;             Arg2: Last day.
;             Arg3: MCN_xxx for the parent window or 0.
; Return:     Nothing.

Method NeoMonthCal.Select, uses xbx xdi xsi, sdFirst:SDWORD, sdLast:SDWORD, dCode:DWORD
  SetObject xsi
  sMax sdFirst, [xsi].sdMinDay, ebx
  sMin ebx, [xsi].sdMaxDay, ebx
  sMax sdLast, [xsi].sdMinDay, edi
  sMin edi, [xsi].sdMaxDay, edi
  .if ebx != [xsi].sdSelFirst || edi != [xsi].sdSelLast
    mov [xsi].sdSelFirst, ebx
    mov [xsi].sdSelLast, edi
    OCall xsi.Invalidate
    OCall xsi.TellFocus
    .if dCode != 0
      OCall xsi.SendSelect, dCode                       ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.SelectDates
; Purpose:    Select days without a notification.
; Arguments:  Arg1: -> SYSTEMTIME of the first day.
;             Arg2: -> SYSTEMTIME of the last day.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.SelectDates, uses xbx xdi xsi, pFirst:PSYSTEMTIME, pLast:PSYSTEMTIME
  SetObject xsi
  DCall NULL::NeoMonthCal.IsDate, pFirst
  .if eax != FALSE
    DCall NULL::NeoMonthCal.IsDate, pLast
  .endif
  .if eax != FALSE
    mov ebx, $32($DCall(NULL::NeoMonthCal.DateToDay, pFirst))
    mov edi, $32($DCall(NULL::NeoMonthCal.DateToDay, pLast))
    .if SDWORD ptr edi < ebx
      xchg ebx, edi
      mov xax, pFirst
      m2m pFirst, pLast, xcx
      mov pLast, xax
    .endif
    mov eax, edi
    sub eax, ebx
    .if SDWORD ptr ebx < [xsi].sdMinDay || SDWORD ptr edi > [xsi].sdMaxDay || eax >= [xsi].dMaxSel
      xor eax, eax
    .else
      invoke MemClone, addr [xsi].SelTime, pFirst, sizeof(SYSTEMTIME)
      invoke MemClone, addr [xsi].SelTime[sizeof(SYSTEMTIME)], pLast, sizeof(SYSTEMTIME)
      mov [xsi].sdAnchor, ebx
      mov [xsi].sdFocusDay, edi
      OCall xsi.ShowDay, edi
      OCall xsi.Select, ebx, edi, 0
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.SendSelect
; Purpose:    Send the selection to the parent window.
; Arguments:  Arg1: MCN_SELCHANGE or MCN_SELECT.
; Return:     Nothing.

Method NeoMonthCal.SendSelect, uses xsi, dCode:DWORD
  local Info:NMSELCHANGE

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMSELCHANGE)
  OCall xsi.OnGetSelRange, 0, addr Info.stSelStart
  .ifBitClr [xsi].dStyle, MCS_MULTISELECT
    invoke MemZero, addr Info.stSelEnd, sizeof(SYSTEMTIME)
  .endif
  OCall xsi.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.SetView
; Purpose:    Show days, months, years or decades.
; Arguments:  Arg1: MCMV_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoMonthCal.SetView, uses xsi, dNewView:DWORD
  local Info:NMVIEWCHANGE

  SetObject xsi
  xor eax, eax
  .if dNewView <= MCMV_MAX
    mov eax, dNewView
    .if eax != [xsi].dView
      mov Info.dwNewView, eax
      m2m Info.dwOldView, [xsi].dView, ecx
      mov [xsi].dView, eax
      mov [xsi].dHotPart, NEO_PART_NONE
      .if eax == MCMV_MONTH
        OCall xsi.AskDayState
      .endif
      OCall xsi.Invalidate
      OCall xsi.SendNotify, addr Info, MCN_VIEWCHANGE
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.ShowDay
; Purpose:    Show the month of a day.
; Arguments:  Arg1: Number of days.
; Return:     Nothing.

Method NeoMonthCal.ShowDay, uses xbx xdi xsi, sdDay:SDWORD
  SetObject xsi
  mov ebx, $32($DCall(NULL::NeoMonthCal.DayToMonth, sdDay))
  mov edi, $32($OCall(xsi.GetPeriod, 0))
  .if SDWORD ptr ebx < edi
    OCall xsi.ShowMonth, ebx
  .else
    OCall xsi.GetStep
    imul eax, [xsi].dCals
    add edi, eax                                        ;First month that is not visible
    .if SDWORD ptr ebx >= edi
      OCall xsi.GetStep
      mov ecx, [xsi].dCals
      dec ecx
      imul ecx, eax
      sub ebx, ecx
      OCall xsi.ShowMonth, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.ShowMonth
; Purpose:    Show a month in the first calendar.
; Arguments:  Arg1: Month = year*12 + month - 1.
; Return:     eax = TRUE if the calendars have changed.

Method NeoMonthCal.ShowMonth, uses xbx xsi, sdNewMonth:SDWORD
  SetObject xsi
  mov ebx, $32($DCall(NULL::NeoMonthCal.DayToMonth, [xsi].sdMaxDay))
  sMin ebx, sdNewMonth, ebx
  DCall NULL::NeoMonthCal.DayToMonth, [xsi].sdMinDay
  sMax ebx, eax, ebx
  xor eax, eax
  .if ebx != [xsi].dMonth
    mov [xsi].dMonth, ebx
    OCall xsi.AskDayState
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.TellFocus
; Purpose:    Tell screen readers which cell has the focus.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.TellFocus, uses xbx xsi
  SetObject xsi
  .if ([xsi].dCtlState & NEOS_FOCUSED) || [xsi].dInPopup != FALSE
    OCall xsi.FindCell, [xsi].sdFocusDay
    .if eax != -1
      lea ebx, [eax + NMC_PART_CELL]
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.ZoomIn
; Purpose:    Show the period of a day with one step more detail.
; Arguments:  Arg1: Number of days.
; Return:     Nothing.

Method NeoMonthCal.ZoomIn, uses xbx xsi, sdDay:SDWORD
  SetObject xsi
  .if [xsi].dView != MCMV_MONTH
    mov ebx, $32($DCall(NULL::NeoMonthCal.DayToMonth, sdDay))
    OCall xsi.ShowMonth, ebx
    mov eax, [xsi].dView
    dec eax
    OCall xsi.SetView, eax
    ;The same day in the new month
    mov ebx, $32($DCall(NULL::NeoMonthCal.DayToMonth, [xsi].sdFocusDay))
    mov eax, [xsi].dMonth
    sub eax, ebx
    mov ebx, eax
    mov ebx, $32($DCall(NULL::NeoMonthCal.AddMonths, [xsi].sdFocusDay, ebx))
    sMax ebx, [xsi].sdMinDay, ebx
    sMin ebx, [xsi].sdMaxDay, ebx
    mov [xsi].sdFocusDay, ebx
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoMonthCal.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoMonthCalClass, $MethodAddr(NeoMonthCal.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMonthCal.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoMonthCal.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoMonthCalID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
