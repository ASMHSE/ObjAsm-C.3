; ==================================================================================================
; Title:      NeoDatePicker.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDatePicker objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDatePickerClass, "OAC_NeoDatePicker"
else
  externdef szNeoDatePickerClass:CHR                        ;Defined in the object library
endif

DEF_NEODATEPICKER     textequ <DEF_NEOCONTROL>

NEO_DATE_FORMAT       equ   128                         ;Characters of a format
NEO_DATE_ELEMENTS     equ   32

;Parts of the control
NDP_PART_CHECK        equ   1
NDP_PART_DROP         equ   2
NDP_PART_UP           equ   3
NDP_PART_DOWN         equ   4
NDP_PART_TEXT         equ   5
NDP_PART_FIELD        equ   6                           ;First element of the format

;The format is divided into elements
NEO_DATE_ELEMENT struct
  dKind       DWORD     ?                               ;Letter of the format, 0 = text
  dLength     DWORD     ?                               ;Number of letters
  dText       DWORD     ?                               ;Position in cParts
  sdLeft      SDWORD    ?                               ;Client coordinates
  sdRight     SDWORD    ?
NEO_DATE_ELEMENT ends

; --------------------------------------------------------------------------------------------------
; Object:     NeoDropCalendar
; Purpose:    Implement the calendar of a NeoDatePicker.

Object NeoDropCalendar, NeoDropCalendarID, NeoMonthCal
  RedefineMethod    SendNotify,     POINTER, DWORD

  RedefineVariable  dInPopup,       TRUE
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoDatePicker
; Purpose:    Implement a field for a date or a time with a calendar that drops down.
; Notes:      - Messages, notifications and styles like the date and time picker of Windows,
;               SysDateTimePick32: DTM_xxx, DTN_xxx, DTS_xxx.
;             - Formats: d, dd, ddd, dddd, M to MMMM, y, yy, yyyy, h, hh, H, HH, m, mm, s, ss, t, tt, text in
;               quotes and X fields of the application (DTN_FORMAT, DTN_FORMATQUERY, DTN_WMKEYDOWN).
;             - Keys: Left/Right = field, Up/Down = count, digits, Home/End = limits, F4 or Alt+Down = calendar,
;               the first letter of a month, A and P for the half of the day, Space = check box.
;             - While the calendar is open it gets the keys. Esc brings back the date from before.
;             - DTS_APPCANPARSE is not supported.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoDatePicker", WS_TABSTOP, x, y, w, h

Object NeoDatePicker, NeoDatePickerID, NeoControl
  StaticMethod      CompareTimes,     PSYSTEMTIME, PSYSTEMTIME
  VirtualMethod     Clamp,            PSYSTEMTIME
  VirtualMethod     Change,           PSYSTEMTIME, DWORD, DWORD
  VirtualMethod     ShowValue
  VirtualMethod     GetDefFormat,     PSTRING
  VirtualMethod     ParseFormat
  VirtualMethod     GetElement,       DWORD
  VirtualMethod     GetElementText,   DWORD, PSTRING
  VirtualMethod     IsField,          DWORD
  VirtualMethod     Measure
  VirtualMethod     GetPartRect,      DWORD, PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    GetIdealSize,     PPOINT
  VirtualMethod     GetFieldValue,    DWORD, PDWORD, PDWORD
  StaticMethod      GetMonthDays,     DWORD
  VirtualMethod     SetFieldValue,    DWORD, DWORD
  VirtualMethod     SelectField,      DWORD
  VirtualMethod     MoveField,        SDWORD, SDWORD
  VirtualMethod     Step,             SDWORD
  VirtualMethod     AskKey,           DWORD
  VirtualMethod     EndTyping
  VirtualMethod     TypeDigit,        DWORD
  VirtualMethod     TypeLetter,       DWORD
  VirtualMethod     SetNone,          DWORD
  VirtualMethod     CalendarNotify,   DWORD
  VirtualMethod     DropDown
  VirtualMethod     CloseUp
  VirtualMethod     Toggle
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    PartCancel
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintButton,      DWORD, DWORD
  VirtualMethod     PaintCheck
  RedefineMethod    Done
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnEnable,         WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  RedefineMethod    OnSetText,        WPARAM, LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnChar,         WM_CHAR
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnPopupEnd,     WM_NEO_POPUPEND
  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  VirtualEvent      OnGetTime,      DTM_GETSYSTEMTIME
  VirtualEvent      OnSetTime,      DTM_SETSYSTEMTIME
  VirtualEvent      OnGetRange,     DTM_GETRANGE
  VirtualEvent      OnSetRange,     DTM_SETRANGE
  VirtualEvent      OnSetFormat,    DTM_SETFORMAT
  VirtualEvent      OnSetCalColor,  DTM_SETMCCOLOR
  VirtualEvent      OnGetCalColor,  DTM_GETMCCOLOR
  VirtualEvent      OnGetCal,       DTM_GETMONTHCAL
  VirtualEvent      OnSetCalFont,   DTM_SETMCFONT
  VirtualEvent      OnGetCalFont,   DTM_GETMCFONT
  VirtualEvent      OnSetCalStyle,  DTM_SETMCSTYLE
  VirtualEvent      OnGetCalStyle,  DTM_GETMCSTYLE
  VirtualEvent      OnCloseCal,     DTM_CLOSEMONTHCAL
  VirtualEvent      OnGetIdeal,     DTM_GETIDEALSIZE
  VirtualEvent      OnGetInfo,      DTM_GETDATETIMEPICKERINFO

  Embed             Popup,          NeoPopup
  Embed             Cal,            NeoDropCalendar
  DefineVariable    Date,           SYSTEMTIME, {}      ;Date and time
  DefineVariable    PrevDate,       SYSTEMTIME, {}      ;Before the calendar was opened
  DefineVariable    MinDate,        SYSTEMTIME, {}
  DefineVariable    MaxDate,        SYSTEMTIME, {}
  DefineVariable    dRange,         DWORD,      0       ;GDTR_xxx
  DefineVariable    dState,         DWORD,      GDT_VALID;GDT_xxx
  DefineVariable    dPrevState,     DWORD,      GDT_VALID
  ;Element with the keyboard, -1 = none or the check box
  DefineVariable    dField,         DWORD,      -1
  DefineVariable    dNumber,        DWORD,      0       ;Digits that were typed
  DefineVariable    dTyped,         DWORD,      0       ;How many
  DefineVariable    dElements,      DWORD,      0
  DefineVariable    dUserFormat,    DWORD,      FALSE   ;DTM_SETFORMAT
  DefineVariable    sdWheel,        SDWORD,     0
  DefineVariable    Elements,       NEO_DATE_ELEMENT,NEO_DATE_ELEMENTS dup({})
  DefineVariable    cFormat,        CHR,        NEO_DATE_FORMAT dup(0)
  DefineVariable    cParts,         CHR,        NEO_DATE_FORMAT*2 dup(0);Texts of the elements

  RedefineVariable  pClassName,     offset szNeoDatePickerClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NDP_BUTTON            equ   22                          ;Width of the arrow at 96 DPI
NDP_CHECK             equ   16                          ;Check box
NDP_TIMER_REPEAT      equ   1

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDropCalendar.SendNotify
; Purpose:    Give the notifications to the date picker, not to the popup.
; Arguments:  Arg1: -> Notification or NULL.
;             Arg2: MCN_xxx.
; Return:     Nothing.

Method NeoDropCalendar.SendNotify, uses xbx xdi xsi, pHeader:POINTER, dCode:DWORD
  SetObject xsi
  mov xdi, [xsi].pOwner
  .if dCode == MCN_GETDAYSTATE                          ;The parent of the date picker knows it
    mov xbx, pHeader
    m2m [xbx].NMHDR.hwndFrom, [xsi].hWnd, xax
    m2m [xbx].NMHDR.code, dCode, eax
    m2z [xbx].NMHDR.idFrom
    invoke GetParent, [xdi].$Obj(NeoDatePicker).hWnd
    mov xdx, xax
    invoke SendMessage, xdx, WM_NOTIFY, 0, xbx
  .else
    ;Last call, it can destroy the object
    OCall xdi::NeoDatePicker.CalendarNotify, dCode
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.AskKey
; Purpose:    Let the parent window handle a key for a field of its own (DTN_WMKEYDOWN).
; Arguments:  Arg1: Virtual key.
; Return:     Nothing.

Method NeoDatePicker.AskKey, uses xsi, dKey:DWORD
  local Info:NMDATETIMEWMKEYDOWN

  SetObject xsi
  OCall xsi.GetElement, [xsi].dField
  mov eax, [xax].NEO_DATE_ELEMENT.dText
  lea xdx, [xsi].cParts
  lea xax, [xdx + sizeof(CHR)*xax]
  mov Info.pszFormat, xax
  m2m Info.nVirtKey, dKey, eax
  invoke MemClone, addr Info.st_, addr [xsi].Date, sizeof(SYSTEMTIME)
  OCall xsi.SendNotify, addr Info, DTN_WMKEYDOWN
  ;Last call, it can destroy the object
  OCall xsi.Change, addr Info.st_, GDT_VALID, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.CalendarNotify
; Purpose:    The calendar has a new selection.
; Arguments:  Arg1: MCN_xxx.
; Return:     Nothing.

Method NeoDatePicker.CalendarNotify, uses xbx xsi, dCode:DWORD
  local NewDate:SYSTEMTIME, hThis:HWND

  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    .if dCode == MCN_SELCHANGE || dCode == MCN_SELECT
      m2m hThis, [xsi].hWnd, xax
      invoke MemClone, addr NewDate, addr [xsi].Date, sizeof(SYSTEMTIME)
      DCall NULL::NeoMonthCal.DayToDate, [xsi].Cal.sdSelFirst, addr NewDate
      OCall xsi.Change, addr NewDate, GDT_VALID, TRUE
      invoke IsWindow, hThis
      .if eax != FALSE && dCode == MCN_SELECT
        OCall xsi.CloseUp                       ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Change
; Purpose:    Set a new date and time.
; Arguments:  Arg1: -> SYSTEMTIME.
;             Arg2: GDT_VALID or GDT_NONE.
;             Arg3: TRUE = tell the parent window.
; Return:     Nothing.

Method NeoDatePicker.Change, uses xbx xsi, pDate:PSYSTEMTIME, dNewState:DWORD, dNotify:DWORD
  local NewDate:SYSTEMTIME, Info:NMDATETIMECHANGE

  SetObject xsi
  invoke MemClone, addr NewDate, pDate, sizeof(SYSTEMTIME)
  OCall xsi.Clamp, addr NewDate
  DCall NULL::NeoDatePicker.CompareTimes, addr NewDate, addr [xsi].Date
  mov ecx, dNewState
  .if eax != 0 || ecx != [xsi].dState
    mov [xsi].dState, ecx
    invoke MemClone, addr [xsi].Date, addr NewDate, sizeof(SYSTEMTIME)
    .if [xsi].dState != GDT_VALID
      mov [xsi].dField, -1
    .endif
    OCall xsi.ShowValue
    .if dNotify != FALSE
      invoke MemZero, addr Info, sizeof(NMDATETIMECHANGE)
      m2m Info.dwFlags, [xsi].dState, eax
      .if eax == GDT_VALID
        invoke MemClone, addr Info.st_, addr [xsi].Date, sizeof(SYSTEMTIME)
      .endif
      ;Last call, it can destroy the object
      OCall xsi.SendNotify, addr Info, DTN_DATETIMECHANGE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Clamp
; Purpose:    Bring a date into the range and compute the day of the week.
; Arguments:  Arg1: -> SYSTEMTIME.
; Return:     Nothing.

Method NeoDatePicker.Clamp, uses xbx xsi, pDate:PSYSTEMTIME
  SetObject xsi
  .if [xsi].dRange & GDTR_MIN
    DCall NULL::NeoDatePicker.CompareTimes, pDate, addr [xsi].MinDate
    .if SDWORD ptr eax < 0
      invoke MemClone, pDate, addr [xsi].MinDate, sizeof(SYSTEMTIME)
    .endif
  .endif
  .if [xsi].dRange & GDTR_MAX
    DCall NULL::NeoDatePicker.CompareTimes, pDate, addr [xsi].MaxDate
    .if SDWORD ptr eax > 0
      invoke MemClone, pDate, addr [xsi].MaxDate, sizeof(SYSTEMTIME)
    .endif
  .endif
  mov ebx, $32($DCall(NULL::NeoMonthCal.DateToDay, pDate))
  DCall NULL::NeoMonthCal.DayToDate, ebx, pDate         ;Sets the day of the week
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.CloseUp
; Purpose:    Close the calendar.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.CloseUp, uses xsi
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    OCall [xsi].Popup::NeoPopup.Close
    OCall xsi.Invalidate
    ;Last call, it can destroy the object
    OCall xsi.SendNotify, NULL, DTN_CLOSEUP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.CompareTimes
; Purpose:    Compare two dates with their time. pSelf is not used.
; Arguments:  Arg1: -> First SYSTEMTIME.
;             Arg2: -> Second SYSTEMTIME.
; Return:     eax = -1, 0 or 1.

Method NeoDatePicker.CompareTimes,, pTime1:PSYSTEMTIME, pTime2:PSYSTEMTIME
  local FileTime1:FILETIME, FileTime2:FILETIME

  invoke SystemTimeToFileTime, pTime1, addr FileTime1
  invoke SystemTimeToFileTime, pTime2, addr FileTime2
  invoke CompareFileTime, addr FileTime1, addr FileTime2
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part, not used.
; Return:     eax = NAR_xxx.

Method NeoDatePicker.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_EXPAND
    .if [xsi].Popup.dOpen == FALSE
      invoke PostMessage, [xsi].hWnd, WM_KEYDOWN, VK_F4, 0
    .endif
    mov eax, NAR_OK
  .elseif dAction == NAX_COLLAPSE
    invoke PostMessage, [xsi].hWnd, WM_NEO_POPUPEND, 0, 0
    mov eax, NAR_OK
  .elseif dAction == NAX_TOGGLE
    xor eax, eax
    .if [xsi].dState == GDT_VALID
      mov eax, TRUE
    .endif
    OCall xsi.SetNone, eax
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.Done, uses xsi
  SetObject xsi
  OCall [xsi].Cal::NeoDropCalendar.Done
  OCall [xsi].Popup::NeoPopup.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.DropDown
; Purpose:    Open the calendar.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.DropDown, uses xbx xdi xsi
  local Rct:RECT, CalSize:POINT, Range[2]:SYSTEMTIME, dRing:DWORD

  SetObject xsi
  .if [xsi].Popup.dOpen == FALSE && !([xsi].dCtlState & NEOS_DISABLED) && !([xsi].dStyle & DTS_UPDOWN)
    OCall xsi.EndTyping
    invoke MemClone, addr [xsi].PrevDate, addr [xsi].Date, sizeof(SYSTEMTIME)
    m2m [xsi].dPrevState, [xsi].dState, eax
    mov xax, [xsi].pTheme
    .if xax != [xsi].Popup.pTheme
      OCall [xsi].Popup::NeoPopup.SetTheme, xax
      OCall [xsi].Cal::NeoDropCalendar.SetTheme, [xsi].pTheme
    .endif
    invoke MemClone, addr Range, addr [xsi].MinDate, sizeof(SYSTEMTIME)
    invoke MemClone, addr Range[sizeof(SYSTEMTIME)], addr [xsi].MaxDate, sizeof(SYSTEMTIME)
    OCall [xsi].Cal::NeoDropCalendar.OnSetRange, [xsi].dRange, addr Range
    mov [xsi].Cal.dView, MCMV_MONTH
    OCall [xsi].Cal::NeoDropCalendar.OnSetCurSel, 0, addr [xsi].Date

    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov dRing, $32($OCall(xsi.Scale, NEO_POPUP_RING))
    mov ebx, eax
    neg ebx
    GrowRect Rct, ebx
    OCall [xsi].Cal::NeoDropCalendar.GetIdealSize, addr CalSize
    mov eax, dRing                                      ;The ring is outside of the popup
    shl eax, 1
    sub CalSize.x, eax
    sub CalSize.y, eax
    .if [xsi].dStyle & DTS_RIGHTALIGN
      mov eax, Rct.right
      sub eax, CalSize.x
      mov Rct.left, eax
    .endif
    OCall [xsi].Popup::NeoPopup.Open, addr Rct, CalSize.x, CalSize.y
    OCall xsi.Invalidate
    ;Last call, it can destroy the object
    OCall xsi.SendNotify, NULL, DTN_DROPDOWN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.EndTyping
; Purpose:    Use the digits that were typed. A wrong number is ignored.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.EndTyping, uses xbx xdi xsi
  local dMin:DWORD, dMax:DWORD

  SetObject xsi
  .if [xsi].dTyped != 0
    mov ebx, [xsi].dNumber
    mov edi, [xsi].dField
    m2z [xsi].dTyped
    m2z [xsi].dNumber
    OCall xsi.Invalidate
    OCall xsi.GetFieldValue, edi, addr dMin, addr dMax
    OCall xsi.GetElement, edi
    mov ecx, [xax].NEO_DATE_ELEMENT.dKind
    .if ecx == "y" && ebx < 100                         ;Short year: 1950 to 2049
      add ebx, 1900
      .if ebx < 1950
        add ebx, 100
      .endif
    .elseif ecx == "h"                                  ;The half of the day stays
      .if ebx == 12
        xor ebx, ebx
      .elseif ebx > 12
        mov ebx, -1
      .endif
      .if ebx != -1 && [xsi].Date.wHour >= 12
        add ebx, 12
      .endif
    .endif
    .if ebx >= dMin && ebx <= dMax
      OCall xsi.SetFieldValue, edi, ebx                       ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoDatePicker.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_SpinnerControlTypeId
  or [xbx].dPatterns, NAP_VALUE                         ;The window text
  or [xbx].dFlags, NAF_READONLY
  .if !([xsi].dStyle & DTS_UPDOWN)
    mov [xbx].dType, UIA_ComboBoxControlTypeId
    or [xbx].dPatterns, NAP_EXPAND
    .if [xsi].Popup.dOpen != FALSE
      or [xbx].dFlags, NAF_EXPANDED
    .endif
  .endif
  .if [xsi].dStyle & DTS_SHOWNONE
    or [xbx].dPatterns, NAP_TOGGLE
    .if [xsi].dState == GDT_VALID
      mov [xbx].sdValue, BST_CHECKED
    .endif
  .endif
  .if [xbx].pName != NULL
    or [xbx].dFlags, NAF_NAME
    OCall xsi.GetLabelName, [xbx].pName
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetDefFormat
; Purpose:    Return the format of Windows for the style of the control.
; Arguments:  Arg1: -> Buffer with NEO_DATE_FORMAT characters.
; Return:     Nothing.

Method NeoDatePicker.GetDefFormat, uses xbx xdi xsi, pBuffer:PSTRING
  SetObject xsi
  mov ebx, [xsi].dStyle
  and ebx, 0Ch
  mov eax, LOCALE_SSHORTDATE
  .if ebx == 8                                          ;DTS_TIMEFORMAT without DTS_UPDOWN
    mov eax, LOCALE_STIMEFORMAT
  .elseif ebx == DTS_LONGDATEFORMAT
    mov eax, LOCALE_SLONGDATE
  .endif
  invoke GetLocaleInfo, LOCALE_USER_DEFAULT, eax, pBuffer, NEO_DATE_FORMAT
  .if ebx == DTS_SHORTDATECENTURYFORMAT
    ;Replace yy by yyyy
    invoke StrPos, pBuffer, $OfsCStr("yy")
    .if xax != NULL && CHR ptr [xax + 2*sizeof(CHR)] != "y"
      mov xbx, xax
      invoke StrLength, xbx
      lea edi, [eax - 1]                                ;Characters after yy with the zero
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        shl edi, 1
      endif
      invoke MemShift, addr [xbx + 4*sizeof(CHR)], addr [xbx + 2*sizeof(CHR)], edi
      mov CHR ptr [xbx + 2*sizeof(CHR)], "y"
      mov CHR ptr [xbx + 3*sizeof(CHR)], "y"
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetElement
; Purpose:    Return an element of the format.
; Arguments:  Arg1: Number of the element.
; Return:     xax -> NEO_DATE_ELEMENT.

Method NeoDatePicker.GetElement,, dIndex:DWORD
  SetObject xcx
  mov eax, dIndex
  imul eax, eax, sizeof(NEO_DATE_ELEMENT)
  lea xdx, [xcx].Elements
  add xax, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetElementText
; Purpose:    Return the text of an element.
; Arguments:  Arg1: Number of the element.
;             Arg2: -> Buffer with 128 characters.
; Return:     Nothing.

Method NeoDatePicker.GetElementText, uses xbx xdi xsi, dIndex:DWORD, pBuffer:PSTRING
  local pFormat:PSTRING, Info:NMDATETIMEFORMAT, cDigits[8]:CHR, dNumber:DWORD

  SetObject xsi
  mov xbx, $OCall(xsi.GetElement, dIndex)
  assume xbx:ptr NEO_DATE_ELEMENT
  mov eax, [xbx].dText
  lea xdx, [xsi].cParts
  lea xax, [xdx + sizeof(CHR)*xax]
  mov pFormat, xax
  mov xdx, pBuffer
  mov CHR ptr [xdx], 0
  mov edi, [xbx].dKind
  mov eax, dIndex
  .if eax == [xsi].dField && [xsi].dTyped != 0          ;Digits that were typed
    invoke StrCopy, addr cDigits, $OfsCStr("%.0u")        ;With leading zeros
    mov eax, [xsi].dTyped
    add BYTE ptr cDigits[2*sizeof(CHR)], al
    invoke wsprintf, pBuffer, addr cDigits, [xsi].dNumber
  .elseif edi == 0
    invoke StrCCopy, pBuffer, pFormat, 127
  .elseif edi == "X"
    invoke MemZero, addr Info, sizeof(NMDATETIMEFORMAT)
    m2m Info.pszFormat, pFormat, xax
    lea xax, Info.szDisplay
    mov Info.pszDisplay, xax
    invoke MemClone, addr Info.st_, addr [xsi].Date, sizeof(SYSTEMTIME)
    OCall xsi.SendNotify, addr Info, DTN_FORMAT
    .if Info.pszDisplay != NULL
      invoke StrCCopy, pBuffer, Info.pszDisplay, 127
    .endif
  .elseif edi == "d" || edi == "M" || edi == "y" || edi == "g"
    invoke GetDateFormat, LOCALE_USER_DEFAULT, 0, addr [xsi].Date, pFormat, pBuffer, 128
  .else
    invoke GetTimeFormat, LOCALE_USER_DEFAULT, 0, addr [xsi].Date, pFormat, pBuffer, 128
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetFieldValue
; Purpose:    Return the number of a field and its limits.
; Arguments:  Arg1: Number of the element.
;             Arg2: -> Smallest number.
;             Arg3: -> Largest number.
; Return:     eax = Number.

Method NeoDatePicker.GetFieldValue, uses xbx xdi xsi, dIndex:DWORD, pMin:PDWORD, pMax:PDWORD
  SetObject xsi
  OCall xsi.GetElement, dIndex
  mov ebx, [xax].NEO_DATE_ELEMENT.dKind
  mov xdx, pMin
  mov xdi, pMax
  mov DWORD ptr [xdx], 0
  mov DWORD ptr [xdi], 0
  xor eax, eax
  .if ebx == "d"
    mov DWORD ptr [xdx], 1
    movzx eax, [xsi].Date.wYear
    movzx ecx, [xsi].Date.wMonth
    imul eax, eax, 12
    lea ebx, [eax + ecx - 1]
    DCall NULL::NeoDatePicker.GetMonthDays, ebx
    mov [xdi], eax
    movzx eax, [xsi].Date.wDay
  .elseif ebx == "M"
    mov DWORD ptr [xdx], 1
    mov DWORD ptr [xdi], 12
    movzx eax, [xsi].Date.wMonth
  .elseif ebx == "y"
    mov DWORD ptr [xdx], 1752
    mov DWORD ptr [xdi], 9999
    movzx eax, [xsi].Date.wYear
  .elseif ebx == "h" || ebx == "H"
    mov DWORD ptr [xdi], 23
    movzx eax, [xsi].Date.wHour
  .elseif ebx == "m"
    mov DWORD ptr [xdi], 59
    movzx eax, [xsi].Date.wMinute
  .elseif ebx == "s"
    mov DWORD ptr [xdi], 59
    movzx eax, [xsi].Date.wSecond
  .elseif ebx == "t"
    mov DWORD ptr [xdi], 1
    .if [xsi].Date.wHour >= 12
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetIdealSize
; Purpose:    Return the size for the whole text.
; Arguments:  Arg1: -> POINT.
; Return:     Nothing.

Method NeoDatePicker.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, Rct:RECT

  SetObject xsi
  OCall xsi.Measure
  OCall xsi.GetPartRect, NDP_PART_TEXT, addr Rct
  mov edi, Rct.left
  mov ebx, [xsi].dElements
  .if ebx != 0
    dec ebx
    OCall xsi.GetElement, ebx
    mov edi, [xax].NEO_DATE_ELEMENT.sdRight
  .endif
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextExtentPoint32, hDC, $OfsCStr("0"), 1, addr TextSize
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov xbx, pSize
  OCall xsi.Scale, NDP_BUTTON + NEO_POPUP_RING + 8
  add eax, edi
  mov [xbx].POINT.x, eax
  OCall xsi.Scale, 2*NEO_POPUP_RING + 8
  add eax, TextSize.y
  mov [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetMonthDays
; Purpose:    Return the number of days of a month. pSelf is not used.
; Arguments:  Arg1: Month = year*12 + month - 1.
; Return:     eax = 28 to 31.

Method NeoDatePicker.GetMonthDays, uses xbx, dMonth:DWORD
  mov ebx, $32($DCall(NULL::NeoMonthCal.MonthToDay, dMonth))
  inc dMonth
  DCall NULL::NeoMonthCal.MonthToDay, dMonth
  sub eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.GetPartRect
; Purpose:    Return the area of a part.
; Arguments:  Arg1: NDP_PART_xxx.
;             Arg2: -> RECT, empty if there is no such part.
; Return:     Nothing.

Method NeoDatePicker.GetPartRect, uses xbx xdi xsi, dPart:DWORD, pRect:PRECT
  local dRing:DWORD, sdHeight:SDWORD

  SetObject xsi
  mov xbx, pRect
  assume xbx:ptr RECT
  invoke GetClientRect, [xsi].hWnd, xbx
  mov edi, $32($OCall(xsi.Scale, NEO_POPUP_RING + 1))
  mov eax, [xbx].bottom
  mov sdHeight, eax
  add [xbx].left, edi
  add [xbx].top, edi
  sub [xbx].right, edi
  sub [xbx].bottom, edi
  mov edi, dPart
  OCall xsi.Scale, NDP_BUTTON
  .if edi == NDP_PART_DROP || edi == NDP_PART_UP || edi == NDP_PART_DOWN
    mov ecx, [xbx].right
    sub ecx, eax
    mov [xbx].left, ecx
    .if [xsi].dStyle & DTS_UPDOWN
      mov eax, sdHeight
      shr eax, 1
      .if edi == NDP_PART_UP
        mov [xbx].bottom, eax
      .elseif edi == NDP_PART_DOWN
        mov [xbx].top, eax
      .else
        m2z [xbx].top                                   ;Empty
        m2z [xbx].bottom
      .endif
    .elseif edi != NDP_PART_DROP
      m2z [xbx].top                                   ;Empty
      m2z [xbx].bottom
    .endif
  .elseif edi == NDP_PART_CHECK
    OCall xsi.Scale, NDP_CHECK
    mov edi, eax
    OCall xsi.Scale, 5
    add eax, [xbx].left
    mov [xbx].left, eax
    add eax, edi
    mov [xbx].right, eax
    mov eax, sdHeight
    sub eax, edi
    sar eax, 1
    mov [xbx].top, eax
    add eax, edi
    mov [xbx].bottom, eax
    .if !([xsi].dStyle & DTS_SHOWNONE)
      m2z [xbx].top                                   ;Empty
      m2z [xbx].bottom
    .endif
  .elseif edi == NDP_PART_TEXT
    sub [xbx].right, eax
    OCall xsi.Scale, 6
    add [xbx].left, eax
    .if [xsi].dStyle & DTS_SHOWNONE
      OCall xsi.Scale, NDP_CHECK + 5
      add [xbx].left, eax
    .endif
  .elseif edi >= NDP_PART_FIELD
    sub edi, NDP_PART_FIELD
    OCall xsi.GetElement, edi
    m2m [xbx].left, [xax].NEO_DATE_ELEMENT.sdLeft, ecx
    m2m [xbx].right, [xax].NEO_DATE_ELEMENT.sdRight, ecx
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.IsField
; Purpose:    Check if an element can be changed.
; Arguments:  Arg1: Number of the element.
; Return:     eax = TRUE or FALSE.

Method NeoDatePicker.IsField, uses xsi, dIndex:DWORD
  SetObject xsi
  xor eax, eax
  mov ecx, dIndex
  .if ecx < [xsi].dElements && [xsi].dState == GDT_VALID
    OCall xsi.GetElement, dIndex
    mov ecx, [xax].NEO_DATE_ELEMENT.dKind
    mov edx, [xax].NEO_DATE_ELEMENT.dLength
    mov eax, TRUE
    .if ecx == 0 || ecx == "g" || (ecx == "d" && edx > 2) ;The name of the day follows the date
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Measure
; Purpose:    Compute the positions of the elements.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.Measure, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, sdX:SDWORD, cPart[128]:CHR, Rct:RECT
  local Info:NMDATETIMEFORMATQUERY, dChars:DWORD

  SetObject xsi
  OCall xsi.GetPartRect, NDP_PART_TEXT, addr Rct
  m2m sdX, Rct.left, eax
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  xor edi, edi
  .while edi < [xsi].dElements
    OCall xsi.GetElementText, edi, addr cPart
    mov dChars, $32($invoke(StrLength, addr cPart))
    m2z TextSize.x
    invoke GetTextExtentPoint32, hDC, addr cPart, dChars, addr TextSize
    mov xbx, $OCall(xsi.GetElement, edi)
    .if [xbx].NEO_DATE_ELEMENT.dKind == "X"
      invoke MemZero, addr Info, sizeof(NMDATETIMEFORMATQUERY)
      mov eax, [xbx].NEO_DATE_ELEMENT.dText
      lea xdx, [xsi].cParts
      lea xax, [xdx + sizeof(CHR)*xax]
      mov Info.pszFormat, xax
      m2m Info.szMax.cx_, TextSize.x, eax
      OCall xsi.SendNotify, addr Info, DTN_FORMATQUERY
      m2m TextSize.x, Info.szMax.cx_, eax
    .endif
    mov eax, sdX
    mov [xbx].NEO_DATE_ELEMENT.sdLeft, eax
    add eax, TextSize.x
    mov [xbx].NEO_DATE_ELEMENT.sdRight, eax
    mov sdX, eax
    inc edi
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.MoveField
; Purpose:    Go to the next field.
; Arguments:  Arg1: Field to start with.
;             Arg2: 1 = next, -1 = previous.
; Return:     Nothing.

Method NeoDatePicker.MoveField, uses xbx xdi xsi, sdStart:SDWORD, sdStep:SDWORD
  SetObject xsi
  mov ebx, sdStart
  mov edi, [xsi].dElements
  inc edi
  .while edi != 0
    add ebx, sdStep
    .if SDWORD ptr ebx < -1
      mov ebx, [xsi].dElements
      dec ebx
    .elseif ebx != -1 && ebx >= [xsi].dElements
      mov ebx, -1
    .endif
    .if ebx == -1
      mov eax, [xsi].dStyle
      and eax, DTS_SHOWNONE
    .else
      OCall xsi.IsField, ebx
    .endif
    .if eax != FALSE
      OCall xsi.SelectField, ebx
      ExitMethod
    .endif
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if [xsi].Popup.dOpen == FALSE
    .if ebx == VK_SPACE && [xsi].dField == -1
      xor eax, eax
      .if [xsi].dState == GDT_VALID
        mov eax, TRUE
      .endif
      OCall xsi.SetNone, eax                       ;Last call, it can destroy the object
    .elseif ebx >= "0" && ebx <= "9"
      sub ebx, "0"
      OCall xsi.TypeDigit, ebx                       ;Last call, it can destroy the object
    .elseif ebx == "." || ebx == "/" || ebx == ":" || ebx == "," || ebx == "-"
      ;Last call, it can destroy the object
      OCall xsi.MoveField, [xsi].dField, 1
    .elseif ebx > " "
      OCall xsi.TypeLetter, ebx                       ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnCloseCal
; Purpose:    Event procedure for DTM_CLOSEMONTHCAL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnCloseCal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseUp                       ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  OCall [xsi].Popup::NeoPopup.Init, xsi, [xsi].hWnd
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  OCall [xsi].Cal::NeoDropCalendar.Init, xsi, [xsi].Popup.hWnd, addr Def
  m2m [xsi].Popup.hContent, [xsi].Cal.hWnd, xax
  mov eax, [xsi].dStyle
  and eax, 0Ch
  .if eax == 8                                          ;Time
    or [xsi].dStyle, DTS_UPDOWN
  .endif
  invoke GetLocalTime, addr [xsi].Date
  OCall xsi.ParseFormat
  OCall xsi.ShowValue
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  ACall xsi.OnEnable, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetCal
; Purpose:    Event procedure for DTM_GETMONTHCAL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE of the calendar if it is open.

Method NeoDatePicker.OnGetCal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].Popup.dOpen != FALSE
    mov xax, [xcx].Cal.hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetCalColor
; Purpose:    Event procedure for DTM_GETMCCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoDatePicker.OnGetCalColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall [xcx].Cal::NeoDropCalendar.OnGetColor, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetCalFont
; Purpose:    Event procedure for DTM_GETMCFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Font HANDLE.

Method NeoDatePicker.OnGetCalFont,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].Cal.hWnd, WM_GETFONT, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetCalStyle
; Purpose:    Event procedure for DTM_GETMCSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MCS_xxx.

Method NeoDatePicker.OnGetCalStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Cal.dStyle
  and eax, 0FFFFh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoDatePicker.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xcx, lParam
  .if xcx != NULL && [xsi].Popup.dOpen != FALSE
    .if [xcx].MSG.message == WM_KEYDOWN
      .if [xcx].MSG.wParam == VK_RETURN || [xcx].MSG.wParam == VK_ESCAPE
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetIdeal
; Purpose:    Event procedure for DTM_GETIDEALSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDatePicker.OnGetIdeal,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetIdealSize, lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetInfo
; Purpose:    Event procedure for DTM_GETDATETIMEPICKERINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDatePicker.OnGetInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  .if xbx != NULL
    .if [xbx].DATETIMEPICKERINFO.cbSize == sizeof(DATETIMEPICKERINFO)
      invoke MemZero, addr [xbx + sizeof(DWORD)], sizeof(DATETIMEPICKERINFO) - sizeof(DWORD)
      OCall xsi.GetPartRect, NDP_PART_CHECK, addr [xbx].DATETIMEPICKERINFO.rcCheck
      OCall xsi.GetPartRect, NDP_PART_DROP, addr [xbx].DATETIMEPICKERINFO.rcButton
      .if ([xsi].dStyle & DTS_SHOWNONE) && [xsi].dState == GDT_VALID
        mov [xbx].DATETIMEPICKERINFO.stateCheck, 10h    ;STATE_SYSTEM_CHECKED
      .endif
      .if [xsi].dStyle & DTS_UPDOWN
        mov [xbx].DATETIMEPICKERINFO.stateButton, 8000h ;STATE_SYSTEM_INVISIBLE
      .elseif [xsi].Popup.dOpen != FALSE
        mov [xbx].DATETIMEPICKERINFO.stateButton, 8     ;STATE_SYSTEM_PRESSED
        m2m [xbx].DATETIMEPICKERINFO.hwndDropDown, [xsi].Cal.hWnd, xax
      .endif
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetRange
; Purpose:    Event procedure for DTM_GETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = GDTR_xxx.

Method NeoDatePicker.OnGetRange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if lParam != 0
    invoke MemZero, lParam, 2*sizeof(SYSTEMTIME)
    .if [xsi].dRange & GDTR_MIN
      invoke MemClone, lParam, addr [xsi].MinDate, sizeof(SYSTEMTIME)
    .endif
    .if [xsi].dRange & GDTR_MAX
      mov xdx, lParam
      add xdx, sizeof(SYSTEMTIME)
      invoke MemClone, xdx, addr [xsi].MaxDate, sizeof(SYSTEMTIME)
    .endif
  .endif
  mov eax, [xsi].dRange
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnGetTime
; Purpose:    Event procedure for DTM_GETSYSTEMTIME message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = GDT_VALID or GDT_NONE.

Method NeoDatePicker.OnGetTime, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndTyping
  .if [xsi].dState == GDT_VALID && lParam != 0
    invoke MemClone, lParam, addr [xsi].Date, sizeof(SYSTEMTIME)
  .endif
  mov eax, [xsi].dState
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dMin:DWORD, dMax:DWORD

  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if [xsi].Popup.dOpen != FALSE
    .if ebx == VK_ESCAPE                                ;The date as it was before
      OCall [xsi].Popup::NeoPopup.Close
      OCall xsi.Invalidate
      OCall xsi.Change, addr [xsi].PrevDate, [xsi].dPrevState, TRUE
      ;Last call, it can destroy the object
      OCall xsi.SendNotify, NULL, DTN_CLOSEUP
    .elseif ebx == VK_F4
      OCall xsi.CloseUp                       ;Last call, it can destroy the object
    .else
      ;Last call, it can destroy the object
      OCall [xsi].Cal::NeoDropCalendar.OnKeyDown, wParam, lParam
    .endif
  .else
    mov edi, [xsi].dField
    .if ebx == VK_F4
      OCall xsi.DropDown                       ;Last call, it can destroy the object
    .elseif ebx == VK_LEFT
      OCall xsi.MoveField, edi, -1                       ;Last call, it can destroy the object
    .elseif ebx == VK_RIGHT
      OCall xsi.MoveField, edi, 1                       ;Last call, it can destroy the object
    .elseif ebx == VK_UP || ebx == VK_ADD
      OCall xsi.Step, 1                       ;Last call, it can destroy the object
    .elseif ebx == VK_DOWN || ebx == VK_SUBTRACT
      OCall xsi.Step, -1                       ;Last call, it can destroy the object
    .elseif ebx == VK_HOME || ebx == VK_END
      OCall xsi.EndTyping
      OCall xsi.IsField, edi
      .if eax != FALSE
        OCall xsi.GetFieldValue, edi, addr dMin, addr dMax
        OCall xsi.GetElement, edi
        .if [xax].NEO_DATE_ELEMENT.dKind == "X"
          OCall xsi.AskKey, ebx                       ;Last call, it can destroy the object
        .else
          mov eax, dMin
          .if ebx == VK_END
            mov eax, dMax
          .endif
          ;Last call, it can destroy the object
          OCall xsi.SetFieldValue, edi, eax
        .endif
      .endif
    .elseif edi != -1
      OCall xsi.IsField, edi
      .if eax != FALSE
        OCall xsi.GetElement, edi
        .if [xax].NEO_DATE_ELEMENT.dKind == "X"
          OCall xsi.AskKey, ebx                       ;Last call, it can destroy the object
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp
  OCall xsi.EndTyping
  ACall xsi.OnKillFocus, wParam, lParam
  ;Last call, it can destroy the object
  OCall xsi.SendNotify, NULL, NM_KILLFOCUS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    OCall [xsi].Cal::NeoDropCalendar.OnMouseWheel, wParam, lParam
  .elseif ([xsi].dCtlState & NEOS_FOCUSED) && [xsi].dField != -1
    movsx eax, wParam.DOUBLEWORD.HiWrd
    add [xsi].sdWheel, eax
    mov eax, [xsi].sdWheel
    cdq
    mov ecx, WHEEL_DELTA
    idiv ecx
    mov [xsi].sdWheel, edx
    .if eax != 0
      sar eax, 31                                       ;-1 or 0
      or eax, 1
      OCall xsi.Step, eax                       ;Last call, it can destroy the object
    .endif
  .else
    OCall xsi.DefProc, WM_MOUSEWHEEL, wParam, lParam    ;To the parent window
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnPopupEnd
; Purpose:    Event procedure for WM_NEO_POPUPEND message. There was a click outside of the calendar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnPopupEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseUp
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetCalColor
; Purpose:    Event procedure for DTM_SETMCCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoDatePicker.OnSetCalColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall [xcx].Cal::NeoDropCalendar.OnSetColor, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetCalFont
; Purpose:    Event procedure for DTM_SETMCFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnSetCalFont,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].Cal.hWnd, WM_SETFONT, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetCalStyle
; Purpose:    Event procedure for DTM_SETMCSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous style.

Method NeoDatePicker.OnSetCalStyle, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].Cal.dStyle
  mov eax, DWORD ptr lParam
  and eax, 0FFFFh and not MCS_MULTISELECT
  or eax, WS_CHILD or WS_VISIBLE
  invoke SetWindowLongPtr, [xsi].Cal.hWnd, GWL_STYLE, xax
  mov eax, ebx
  and eax, 0FFFFh
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  .if [xsi].dField == -1 && !([xsi].dStyle & DTS_SHOWNONE)
    OCall xsi.MoveField, -1, 1
  .endif
  ;Last call, it can destroy the object
  OCall xsi.SendNotify, NULL, NM_SETFOCUS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetFormat
; Purpose:    Event procedure for DTM_SETFORMAT message. lParam = 0 for the format of the style.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDatePicker.OnSetFormat, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dUserFormat, FALSE
  .if lParam != 0
    mov xcx, lParam
    .if CHR ptr [xcx] != 0
      invoke StrCCopy, addr [xsi].cFormat, lParam, NEO_DATE_FORMAT - 1
      mov [xsi].dUserFormat, TRUE
    .endif
  .endif
  OCall xsi.ParseFormat
  .if [xsi].dCtlState & NEOS_FOCUSED
    OCall xsi.MoveField, -1, 1
  .endif
  OCall xsi.ShowValue
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetRange
; Purpose:    Event procedure for DTM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDatePicker.OnSetRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local SwapDate:SYSTEMTIME

  SetObject xsi
  mov xbx, lParam
  .if wParam & GDTR_MIN
    DCall NULL::NeoMonthCal.IsDate, xbx
    .if eax == FALSE
      ExitMethod
    .endif
    invoke MemClone, addr [xsi].MinDate, xbx, sizeof(SYSTEMTIME)
  .endif
  .if wParam & GDTR_MAX
    DCall NULL::NeoMonthCal.IsDate, addr [xbx + sizeof(SYSTEMTIME)]
    .if eax == FALSE
      ExitMethod
    .endif
    invoke MemClone, addr [xsi].MaxDate, addr [xbx + sizeof(SYSTEMTIME)], sizeof(SYSTEMTIME)
  .endif
  mov eax, DWORD ptr wParam
  and eax, GDTR_MIN or GDTR_MAX
  mov [xsi].dRange, eax
  .if eax == GDTR_MIN or GDTR_MAX
    DCall NULL::NeoDatePicker.CompareTimes, addr [xsi].MinDate, addr [xsi].MaxDate
    .if SDWORD ptr eax > 0                              ;Wrong order
      invoke MemClone, addr SwapDate, addr [xsi].MinDate, sizeof(SYSTEMTIME)
      invoke MemClone, addr [xsi].MinDate, addr [xsi].MaxDate, sizeof(SYSTEMTIME)
      invoke MemClone, addr [xsi].MaxDate, addr SwapDate, sizeof(SYSTEMTIME)
    .endif
  .endif
  OCall xsi.Change, addr [xsi].Date, [xsi].dState, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message. The text is always the date.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = CB_ERR.

Method NeoDatePicker.OnSetText,, wParam:WPARAM, lParam:LPARAM
  mov xax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSetTime
; Purpose:    Event procedure for DTM_SETSYSTEMTIME message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDatePicker.OnSetTime, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dTyped
  .if wParam == GDT_VALID && lParam != 0
    DCall NULL::NeoMonthCal.IsDate, lParam
    .if eax != FALSE
      OCall xsi.Change, lParam, GDT_VALID, FALSE
      mov eax, TRUE
    .endif
  .elseif wParam == GDT_NONE && ([xsi].dStyle & DTS_SHOWNONE)
    OCall xsi.Change, addr [xsi].Date, GDT_NONE, FALSE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnStyleChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == GWL_STYLE
    mov xax, lParam
    mov eax, [xax].STYLESTRUCT.styleNew
    mov ecx, eax
    and ecx, 0Ch
    .if ecx == 8
      or eax, DTS_UPDOWN
    .endif
    mov [xsi].dStyle, eax
    .if !(eax & DTS_SHOWNONE)
      mov [xsi].dState, GDT_VALID
    .endif
    OCall xsi.ParseFormat
    OCall xsi.ShowValue
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt+Up/Down opens or closes the calendar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result.

Method NeoDatePicker.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam      ;Always, otherwise Alt opens the menu
  .if wParam == VK_DOWN || wParam == VK_UP
    OCall xsi.Toggle                                    ;Last call, it can destroy the object
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.OnTimer
; Purpose:    Event procedure for WM_TIMER message. An arrow is held down.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDatePicker.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dPressedPart
  .if ebx != NDP_PART_UP && ebx != NDP_PART_DOWN
    invoke KillTimer, [xsi].hWnd, NDP_TIMER_REPEAT
  .else
    invoke SetTimer, [xsi].hWnd, NDP_TIMER_REPEAT, 60, NULL
    .if ebx == [xsi].dHotPart
      mov eax, 1
      .if ebx == NDP_PART_DOWN
        mov eax, -1
      .endif
      OCall xsi.Step, eax                       ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Paint
; Purpose:    Paint the control.
; Arguments:  Arg1: -> RECT of the client area.
; Return:     Nothing.

Method NeoDatePicker.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, TextRect:RECT, cText[128]:CHR, dRadius:DWORD, hPrevFont:HFONT, dClrText:DWORD, dClrBorder:DWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.Measure
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_POPUP_RING))
  GrowRect Rct, ebx
  mov dClrBorder, NTC_BORDER
  mov dClrText, NTC_TEXT
  mov edi, NTC_FACE
  .if [xsi].dCtlState & NEOS_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    mov edi, NTC_FACE_DISABLED
  .elseif [xsi].dHotPart != NEO_PART_NONE || [xsi].Popup.dOpen != FALSE
    mov dClrBorder, NTC_BORDER_HOT
  .endif
  OCall xsi.GetFrameColor, dClrBorder
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, $32($OCall(xsi.Scale, -1))
  GrowRect Rct, ebx
  add dRadius, ebx
  OCall xsi.GetColor, edi
  OCall xsi.FillBox, addr Rct, dRadius, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

  ;Buttons
  .if [xsi].dStyle & DTS_UPDOWN
    OCall xsi.PaintButton, NDP_PART_UP, NEO_ARROW_UP
    OCall xsi.PaintButton, NDP_PART_DOWN, NEO_ARROW_DOWN
  .else
    OCall xsi.PaintButton, NDP_PART_DROP, NEO_ARROW_DOWN
  .endif
  .if [xsi].dStyle & DTS_SHOWNONE
    OCall xsi.PaintCheck
  .endif

  ;Text
  .if [xsi].dState != GDT_VALID
    mov dClrText, NTC_TEXT_DISABLED
  .endif
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  OCall xsi.GetPartRect, NDP_PART_TEXT, addr TextRect
  xor edi, edi
  .while edi < [xsi].dElements
    mov xbx, $OCall(xsi.GetElement, edi)
    CloneRect Rct, TextRect, xax
    m2m Rct.left, [xbx].NEO_DATE_ELEMENT.sdLeft, eax
    sMin [xbx].NEO_DATE_ELEMENT.sdRight, TextRect.right, eax
    mov Rct.right, eax
    .if SDWORD ptr eax > Rct.left
      OCall xsi.GetElementText, edi, addr cText
      mov ebx, dClrText
      .if edi == [xsi].dField && ([xsi].dCtlState & NEOS_FOCUSED) && [xsi].Popup.dOpen == FALSE
        invoke GdiFlush
        OCall xsi.Scale, 3
        add Rct.top, eax
        sub Rct.bottom, eax
        OCall xsi.Scale, 1
        sub Rct.left, eax
        add Rct.right, eax
        OCall xsi.Scale, 2
        mov ebx, eax
        OCall xsi.GetColor, NTC_ACCENT
        OCall xsi.FillBox, addr Rct, ebx, eax
        CloneRect Rct, TextRect, xax
        OCall xsi.GetElement, edi
        m2m Rct.left, [xax].NEO_DATE_ELEMENT.sdLeft, ecx
        m2m Rct.right, TextRect.right, ecx
        mov ebx, NTC_ACCENT_TEXT
      .endif
      OCall xsi.GetColor, ebx
      invoke SetTextColor, [xsi].Canvas.hDC, eax
      invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, \
                       DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX
    .endif
    inc edi
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PaintButton
; Purpose:    Paint an arrow.
; Arguments:  Arg1: NDP_PART_xxx.
;             Arg2: NEO_ARROW_xxx.
; Return:     Nothing.

Method NeoDatePicker.PaintButton, uses xbx xdi xsi, dPart:DWORD, dArrow:DWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetPartRect, dPart, addr Rct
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
      OCall xsi.GetColor, ebx
      mov ebx, eax
      OCall xsi.Scale, NEO_RADIUS - 1
      OCall xsi.FillBox, addr Rct, eax, ebx
    .endif
  .endif
  OCall xsi.GetColor, edi
  OCall xsi.DrawArrow, addr Rct, dArrow, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PaintCheck
; Purpose:    Paint the check box.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.PaintCheck, uses xbx xdi xsi
  local Rct:RECT, Box:RECT, dClrFace:DWORD, dClrBorder:DWORD, dClrMark:DWORD

  SetObject xsi
  OCall xsi.GetPartRect, NDP_PART_CHECK, addr Box
  CloneRect Rct, Box, xax
  mov dClrFace, NTC_FACE
  mov dClrBorder, NTC_BORDER
  mov dClrMark, NTC_ACCENT_TEXT
  .if [xsi].dCtlState & NEOS_DISABLED
    mov dClrFace, NTC_FACE_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    mov dClrMark, NTC_TEXT_DISABLED
  .elseif [xsi].dState == GDT_VALID
    mov dClrFace, NTC_ACCENT
    mov dClrBorder, NTC_ACCENT
  .endif
  .if [xsi].dField == -1 && ([xsi].dCtlState & NEOS_FOCUSED) && [xsi].Popup.dOpen == FALSE
    ;Ring around the box
    mov ebx, $32($OCall(xsi.Scale, 2))
    GrowRect Rct, ebx
    mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
    OCall xsi.GetFocusColor
    OCall xsi.FillBox, addr Rct, edi, eax
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    add edi, ebx
    OCall xsi.GetColor, NTC_FACE
    OCall xsi.FillBox, addr Rct, edi, eax
    CloneRect Rct, Box, xax
  .endif
  mov xdx, [xsi].pTheme
  .if dClrFace == NTC_ACCENT && ([xdx].$Obj(NeoTheme).dState & NTS_EDGES)
    mov dClrFace, NTC_FACE                              ;A dark mark on the normal face
    mov dClrBorder, NTC_BORDER
    mov dClrMark, NTC_TEXT
  .endif
  mov edi, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
  OCall xsi.GetColor, dClrBorder
  OCall xsi.FillBox, addr Rct, edi, eax
  mov ebx, $32($OCall(xsi.Scale, -1))
  GrowRect Rct, ebx
  add edi, ebx
  OCall xsi.GetColor, dClrFace
  OCall xsi.FillBox, addr Rct, edi, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN
  .if [xsi].dState == GDT_VALID
    OCall xsi.GetColor, dClrMark
    OCall xsi.DrawCheckMark, addr Box, BST_CHECKED, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.ParseFormat
; Purpose:    Divide the format into texts and fields.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.ParseFormat, uses xbx xdi xsi
  local cFormat[NEO_DATE_FORMAT]:CHR, pElement:POINTER, dFill:DWORD, dQuoted:DWORD, dLast:DWORD

  SetObject xsi
  .if [xsi].dUserFormat != FALSE
    invoke StrCCopy, addr cFormat, addr [xsi].cFormat, NEO_DATE_FORMAT - 1
  .else
    OCall xsi.GetDefFormat, addr cFormat
  .endif
  ;Each element gets a text of its own in cParts
  lea xbx, cFormat
  mov [xsi].dElements, 0
  m2z dFill
  m2z dQuoted
  mov dLast, -1                                         ;Kind of the last element
  .while [xsi].dElements < NEO_DATE_ELEMENTS && dFill < NEO_DATE_FORMAT*2 - 2
    movzx eax, CHR ptr [xbx]
    .break .if eax == 0
    add xbx, sizeof(CHR)
    .if eax == "'"
      .if CHR ptr [xbx] == "'"                          ;Two of them are one in the text
        add xbx, sizeof(CHR)
      .else
        xor dQuoted, 1
        .continue
      .endif
    .endif
    mov edi, eax
    xor ecx, ecx
    .if dQuoted == FALSE
      .if eax == "d" || eax == "M" || eax == "y" || eax == "h" || eax == "H" || eax == "m" || \
          eax == "s" || eax == "t" || eax == "X" || eax == "g"
        mov ecx, eax
      .endif
    .endif
    .if ecx != dLast
      ;Start a new element
      .if dLast != -1
        inc dFill                                       ;Keep the zero
      .endif
      mov dLast, ecx
      mov eax, [xsi].dElements
      imul eax, eax, sizeof(NEO_DATE_ELEMENT)
      lea xdx, [xsi].Elements
      add xdx, xax
      mov pElement, xdx
      mov [xdx].NEO_DATE_ELEMENT.dKind, ecx
      mov [xdx].NEO_DATE_ELEMENT.dLength, 0
      m2m [xdx].NEO_DATE_ELEMENT.dText, dFill, eax
      inc [xsi].dElements
    .endif
    mov xdx, pElement
    inc [xdx].NEO_DATE_ELEMENT.dLength
    mov ecx, dFill
    lea xdx, [xsi].cParts
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov [xdx + sizeof(CHR)*xcx], di
      mov CHR ptr [xdx + sizeof(CHR)*xcx + sizeof(CHR)], 0
    else
      mov eax, edi
      mov [xdx + xcx], al
      mov CHR ptr [xdx + xcx + 1], 0
    endif
    inc dFill
  .endw
  mov [xsi].dField, -1
  m2z [xsi].dTyped
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NDP_PART_xxx or NEO_PART_NONE.

Method NeoDatePicker.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, Rct:RECT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke IsPntInRect, addr Pnt, addr Rct
  .if eax == FALSE
    mov eax, NEO_PART_NONE
    ExitMethod
  .endif
  mov ebx, NDP_PART_CHECK
  .while ebx <= NDP_PART_DOWN
    OCall xsi.GetPartRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  ;The nearest field
  mov edi, NDP_PART_TEXT
  xor ebx, ebx
  .while ebx < [xsi].dElements
    OCall xsi.IsField, ebx
    .if eax != FALSE
      OCall xsi.GetElement, ebx
      mov ecx, [xax].NEO_DATE_ELEMENT.sdLeft
      .if edi == NDP_PART_TEXT || SDWORD ptr ecx <= sdX
        lea edi, [ebx + NDP_PART_FIELD]
      .endif
    .endif
    inc ebx
  .endw
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.PartCancel
  SetObject xcx
  invoke KillTimer, [xcx].hWnd, NDP_TIMER_REPEAT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PartPress
; Purpose:    A mouse button or finger was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoDatePicker.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, dPart
  .if ebx == NDP_PART_CHECK
    OCall xsi.SelectField, -1
    xor eax, eax
    .if [xsi].dState == GDT_VALID
      mov eax, TRUE
    .endif
    OCall xsi.SetNone, eax                       ;Last call, it can destroy the object
  .elseif ebx == NDP_PART_DROP
    OCall xsi.Toggle                       ;Last call, it can destroy the object
  .elseif ebx == NDP_PART_UP || ebx == NDP_PART_DOWN
    .if [xsi].dField == -1
      OCall xsi.MoveField, -1, 1
    .endif
    invoke SetTimer, [xsi].hWnd, NDP_TIMER_REPEAT, 500, NULL
    mov eax, 1
    .if ebx == NDP_PART_DOWN
      mov eax, -1
    .endif
    OCall xsi.Step, eax                       ;Last call, it can destroy the object
  .elseif ebx >= NDP_PART_FIELD && ebx != NEO_PART_NONE
    sub ebx, NDP_PART_FIELD
    OCall xsi.SelectField, ebx                       ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if it is still on the part.
; Return:     Nothing.

Method NeoDatePicker.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  invoke KillTimer, [xcx].hWnd, NDP_TIMER_REPEAT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.SelectField
; Purpose:    Give the keyboard to a field.
; Arguments:  Arg1: Number of the element. -1 = the check box.
; Return:     Nothing.

Method NeoDatePicker.SelectField, uses xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.EndTyping
  mov eax, dIndex
  .if eax != [xsi].dField
    mov [xsi].dField, eax
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.SetFieldValue
; Purpose:    Change the number of a field.
; Arguments:  Arg1: Number of the element.
;             Arg2: Number within the limits.
; Return:     Nothing.

Method NeoDatePicker.SetFieldValue, uses xbx xdi xsi, dIndex:DWORD, dValue:DWORD
  local NewDate:SYSTEMTIME

  SetObject xsi
  invoke MemClone, addr NewDate, addr [xsi].Date, sizeof(SYSTEMTIME)
  OCall xsi.GetElement, dIndex
  mov ebx, [xax].NEO_DATE_ELEMENT.dKind
  mov eax, dValue
  .if ebx == "d"
    mov NewDate.wDay, ax
  .elseif ebx == "M"
    mov NewDate.wMonth, ax
  .elseif ebx == "y"
    mov NewDate.wYear, ax
  .elseif ebx == "h" || ebx == "H"
    mov NewDate.wHour, ax
  .elseif ebx == "m"
    mov NewDate.wMinute, ax
  .elseif ebx == "s"
    mov NewDate.wSecond, ax
  .elseif ebx == "t"
    movzx ecx, NewDate.wHour
    .if eax != 0 && ecx < 12
      add NewDate.wHour, 12
    .elseif eax == 0 && ecx >= 12
      sub NewDate.wHour, 12
    .endif
  .endif
  ;The month can be shorter now
  movzx eax, NewDate.wYear
  movzx ecx, NewDate.wMonth
  imul eax, eax, 12
  lea ebx, [eax + ecx - 1]
  DCall NULL::NeoDatePicker.GetMonthDays, ebx
  .if ax < NewDate.wDay
    mov NewDate.wDay, ax
  .endif
  ;Last call, it can destroy the object
  OCall xsi.Change, addr NewDate, GDT_VALID, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.SetNone
; Purpose:    Mark or clear the check box.
; Arguments:  Arg1: TRUE = there is no date.
; Return:     Nothing.

Method NeoDatePicker.SetNone, uses xsi, dNone:DWORD
  SetObject xsi
  .if [xsi].dStyle & DTS_SHOWNONE
    OCall xsi.EndTyping
    mov eax, GDT_VALID
    .if dNone != FALSE
      mov eax, GDT_NONE
    .endif
    ;Last call, it can destroy the object
    OCall xsi.Change, addr [xsi].Date, eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.ShowValue
; Purpose:    The value or the format has changed: update the window text and the display.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.ShowValue, uses xbx xsi
  local cText[256]:CHR, cPart[128]:CHR

  SetObject xsi
  mov CHR ptr cText[0], 0
  xor ebx, ebx
  .while ebx < [xsi].dElements
    OCall xsi.GetElementText, ebx, addr cPart
    invoke StrCCat, addr cText, addr cPart, lengthof cText - 1
    inc ebx
  .endw
  OCall xsi.DefProc, WM_SETTEXT, 0, addr cText
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Step
; Purpose:    Count the field up or down. It starts again after the last number.
; Arguments:  Arg1: 1 or -1.
; Return:     Nothing.

Method NeoDatePicker.Step, uses xbx xdi xsi, sdStep:SDWORD
  local dMin:DWORD, dMax:DWORD

  SetObject xsi
  OCall xsi.EndTyping
  mov edi, [xsi].dField
  OCall xsi.IsField, edi
  .if eax != FALSE
    OCall xsi.GetElement, edi
    .if [xax].NEO_DATE_ELEMENT.dKind == "X"
      mov eax, VK_UP
      .if sdStep == -1
        mov eax, VK_DOWN
      .endif
      OCall xsi.AskKey, eax                       ;Last call, it can destroy the object
    .else
      mov ebx, $32($OCall(xsi.GetFieldValue, edi, addr dMin, addr dMax))
      add ebx, sdStep
      .if SDWORD ptr ebx > dMax
        mov ebx, dMin
      .elseif SDWORD ptr ebx < dMin
        mov ebx, dMax
      .endif
      OCall xsi.SetFieldValue, edi, ebx                       ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Toggle
; Purpose:    Open or close the calendar.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.Toggle
  SetObject xcx
  .if [xcx].Popup.dOpen == FALSE
    OCall xcx.DropDown
  .else
    OCall xcx.CloseUp
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.TypeDigit
; Purpose:    Add a digit to the number of the field.
; Arguments:  Arg1: 0 to 9.
; Return:     Nothing.

Method NeoDatePicker.TypeDigit, uses xbx xdi xsi, dDigit:DWORD
  SetObject xsi
  OCall xsi.IsField, [xsi].dField
  .if eax != FALSE
    OCall xsi.GetElement, [xsi].dField
    mov ecx, [xax].NEO_DATE_ELEMENT.dKind
    mov edx, [xax].NEO_DATE_ELEMENT.dLength
    .if ecx != "t" && ecx != "X"
      mov ebx, 2                                        ;Largest number of digits
      mov edi, 59                                       ;Largest number
      .if ecx == "y"
        mov edi, 99
        .if edx > 2
          mov ebx, 4
          mov edi, 9999
        .endif
      .elseif ecx == "d"
        mov edi, 31
      .elseif ecx == "M" || ecx == "h"
        mov edi, 12
      .elseif ecx == "H"
        mov edi, 23
      .endif
      imul eax, [xsi].dNumber, 10
      add eax, dDigit
      mov [xsi].dNumber, eax
      inc [xsi].dTyped
      OCall xsi.Invalidate
      imul eax, [xsi].dNumber, 10
      .if [xsi].dTyped >= ebx || (eax > edi && ebx == 2)
        OCall xsi.EndTyping                       ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.TypeLetter
; Purpose:    A letter selects the month or the half of the day.
; Arguments:  Arg1: Character.
; Return:     Nothing.

Method NeoDatePicker.TypeLetter, uses xbx xdi xsi, dLetter:DWORD
  local cName[80]:CHR, dCount:DWORD

  SetObject xsi
  OCall xsi.IsField, [xsi].dField
  .if eax != FALSE
    OCall xsi.GetElement, [xsi].dField
    mov ecx, [xax].NEO_DATE_ELEMENT.dKind
    mov edx, [xax].NEO_DATE_ELEMENT.dLength
    mov eax, dLetter
    invoke CharUpper, xax
    movzx eax, ax
    mov dLetter, eax
    OCall xsi.GetElement, [xsi].dField
    mov ecx, [xax].NEO_DATE_ELEMENT.dKind
    mov edx, [xax].NEO_DATE_ELEMENT.dLength
    .if ecx == "t"
      .if dLetter == "A"
        ;Last call, it can destroy the object
        OCall xsi.SetFieldValue, [xsi].dField, 0
      .elseif dLetter == "P"
        ;Last call, it can destroy the object
        OCall xsi.SetFieldValue, [xsi].dField, 1
      .endif
    .elseif ecx == "M" && edx > 2
      movzx ebx, [xsi].Date.wMonth
      mov dCount, 12
      .while dCount != 0
        inc ebx
        .if ebx > 12
          mov ebx, 1
        .endif
        lea edi, [ebx + LOCALE_SMONTHNAME1 - 1]
        invoke GetLocaleInfo, LOCALE_USER_DEFAULT, edi, addr cName, lengthof cName
        movzx eax, CHR ptr cName[0]
        invoke CharUpper, xax
        movzx eax, ax
        .if eax == dLetter
          ;Last call, it can destroy the object
          OCall xsi.SetFieldValue, [xsi].dField, ebx
          ExitMethod
        .endif
        dec dCount
      .endw
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDatePicker.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDatePickerClass, $MethodAddr(NeoDatePicker.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDatePicker.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDatePicker.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDatePickerID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
