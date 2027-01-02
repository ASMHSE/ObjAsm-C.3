; ==================================================================================================
; Title:      NeoSheet.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSheet objects.
; Notes:      Version C.1.0, January 2027
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSheetClass, "OAC_NeoSheet"
else
  externdef szNeoSheetClass:CHR                         ;Defined in the object library
endif

DEF_NEOSHEET          textequ <DEF_NEOCONTROL>

NSH_TEXT_MAX          equ   1024                        ;Longest text of a cell, with the zero

;Format of a cell, 0 = standard
NSF_TYPE              equ   0000000Fh                   ;How numbers are shown:
NSF_GENERAL           equ   0                           ;  as they are
NSF_FIXED             equ   1                           ;  with the number of decimals
NSF_THOUSANDS         equ   2                           ;  also with commas
NSF_PERCENT           equ   3
NSF_DATE              equ   4                           ;  days since 1899-12-30, short date of Windows
NSF_TIME              equ   5
NSF_DATETIME          equ   6
NSF_DECIMALS          equ   000000F0h                   ;Decimals*NSF_DECIMAL
NSF_DECIMAL           equ   10h
NSF_ALIGN             equ   00000300h                   ;0 = numbers right, texts left
NSF_LEFT              equ   00000100h
NSF_CENTER            equ   00000200h
NSF_RIGHT             equ   00000300h
NSF_BOLD              equ   00000400h
NSF_ITALIC            equ   00000800h
NSF_UNDERLINE         equ   00001000h
NSF_TEXTCOLOR         equ   00FF0000h                   ;Color number shl 16, 0 = color of the theme
NSF_BACKCOLOR         equ   0FF000000h                  ;Color number shl 24
NSF_ALL               equ   0FFFF1FFFh

;Numbers of the first colors. All of them can be changed with NSHM_SETCOLOR
NSHC_BLACK            equ   1
NSHC_WHITE            equ   2
NSHC_GRAY             equ   3
NSHC_RED              equ   4
NSHC_ORANGE           equ   5
NSHC_YELLOW           equ   6
NSHC_GREEN            equ   7
NSHC_BLUE             equ   8
NSHC_PURPLE           equ   9
NSHC_LIGHTGRAY        equ   10
NSHC_LIGHTRED         equ   11
NSHC_LIGHTORANGE      equ   12
NSHC_LIGHTYELLOW      equ   13
NSHC_LIGHTGREEN       equ   14
NSHC_LIGHTBLUE        equ   15
NSHC_COUNT            equ   16

;Messages, besides NGDM_xxx, WM_COPY, WM_CUT, WM_PASTE, WM_CLEAR and WM_UNDO
NSHM_SETSIZE          equ   WM_USER + 70                ;wParam = rows, lParam = columns
NSHM_GETSHEET         equ   WM_USER + 71                ;Return: -> CalcSheet. Only in the same process
NSHM_SETFORMAT        equ   WM_USER + 72                ;Selected cells: wParam = bits to change,
                                                        ;  lParam = NSF_xxx
NSHM_GETFORMAT        equ   WM_USER + 73                ;Return: NSF_xxx of the current cell
NSHM_SETFIXED         equ   WM_USER + 74                ;wParam = rows, lParam = columns
NSHM_INSERT           equ   WM_USER + 75                ;Selected rows, wParam = TRUE: columns
NSHM_DELETE           equ   WM_USER + 76                ;Selected rows, wParam = TRUE: columns
NSHM_SETSOURCE        equ   WM_USER + 77                ;Current cell, lParam -> text or formula.
                                                        ;  Return: FALSE = refused
NSHM_GETSOURCE        equ   WM_USER + 78                ;wParam = size in characters, lParam -> buffer
NSHM_FILL             equ   WM_USER + 79                ;First row of the range into the others,
                                                        ;  wParam = TRUE: first column
NSHM_REDO             equ   WM_USER + 80
NSHM_CANUNDO          equ   WM_USER + 81                ;wParam = TRUE: NSHM_REDO is possible
NSHM_STORE            equ   WM_USER + 82                ;lParam -> Stream. Only in the same process
NSHM_LOAD             equ   WM_USER + 83                ;lParam -> Stream. Return: FALSE = error
NSHM_SETCOLOR         equ   WM_USER + 84                ;wParam = 1 to 255, lParam = COLORREF
NSHM_CLEARALL         equ   WM_USER + 85                ;New empty sheet

;Notifications with WM_NOTIFY, besides NGDN_xxx
NSHN_FIRST            equ   -2830
NSHN_ERROR            equ   NSHN_FIRST - 0              ;lParam -> NEO_SHEET_ERROR: wrong formula

NEO_SHEET_ERROR struct
  hdr         NMHDR     {}
  dRow        DWORD     ?
  dColumn     DWORD     ?
  pText       PSTRING   ?                               ;-> Typed text
  dError      DWORD     ?                               ;CALC_ERR_xxx
  dPos        DWORD     ?                               ;Position of the error in the text
NEO_SHEET_ERROR ends
PNEO_SHEET_ERROR typedef ptr NEO_SHEET_ERROR


; --------------------------------------------------------------------------------------------------
; Object:     NeoSheet
; Purpose:    Implement a spreadsheet.
; Notes:      - It is a NeoGrid that gets its texts from a CalcSheet. See CalcSheet.inc for the
;               formulas. The cells belong to the control, LVM_SETITEMTEXT has no effect.
;             - Column letters and row numbers belong to the control, don't use LVM_INSERTCOLUMN and
;               LVM_INSERTITEM but NSHM_SETSIZE. Columns can't be moved with the mouse.
;             - A click on a letter or a number selects the column or the row, a click on the corner
;               everything. The line beside a letter changes the width, a double click fits it.
;             - While a formula is typed, a click on a cell inserts its name, a movement with the
;               mouse a range.
;             - Keyboard, besides that of NeoGrid: Ctrl+Y redo, Ctrl+D fill down, Ctrl+R fill right,
;               Ctrl+Plus and Ctrl+Minus insert and delete rows, or columns if whole ones are
;               selected. Ctrl+Z goes back step by step.
;             - Copying takes the formulas and formats along, other programs get the shown texts.
;             - A date typed as 2027-01-31 or in the short format of Windows gets NSF_DATE.
;             - Notifications: NGDN_CHANGING, NGDN_CHANGED and NGDN_EDITING have the typed text, with
;               NSH_TEXT_MAX characters. NGDN_SELCHANGED. A wrong formula sends NSHN_ERROR and keeps
;               the text field open. NGDN_CELLTYPE and NGDN_BUTTON are not sent.
;             - After changing cells with the CalcSheet object call InvalidateRect. These changes
;               can't be undone.
;             - NGDS_READONLY works, NGDS_APPEND and NGDM_SORT don't.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoSheet", LVS_REPORT | WS_TABSTOP, x, y, w, h

Object NeoSheet, NeoSheetID, NeoGrid
  RedefineMethod    AddUndo,        DWORD, DWORD, PSTRING
  RedefineMethod    CellAt,         SDWORD, SDWORD, PPOINT, DWORD
  RedefineMethod    ChangeCell,     DWORD, DWORD, PSTRING
  RedefineMethod    ClearRange
  RedefineMethod    ClearUndo
  RedefineMethod    CopyRange
  RedefineMethod    Done
  RedefineMethod    EditCell,       PSTRING
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetColumnRect,  DWORD, DWORD, PRECT
  RedefineMethod    GetDisp,        DWORD, DWORD, DWORD, POINTER, PSTRING
  RedefineMethod    GetExtent
  RedefineMethod    GetHeadHeight
  RedefineMethod    GetRowCount
  RedefineMethod    GetRowRect,     DWORD, PRECT
  RedefineMethod    GetText,        DWORD, DWORD, PSTRING
  RedefineMethod    Layout
  RedefineMethod    LeaveEdit
  RedefineMethod    MeasureColumn,  DWORD
  RedefineMethod    OnCaptureChanged, WPARAM, LPARAM
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnCut,          WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnLButtonDown,  WPARAM, LPARAM
  RedefineMethod    OnLButtonUp,    WPARAM, LPARAM
  RedefineMethod    OnMouseMove,    WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PaintRows
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    PasteText
  RedefineMethod    PutBlock,       PSTRING
  RedefineMethod    Scrolled
  RedefineMethod    SetCellText,    DWORD, DWORD, PSTRING
  RedefineMethod    ShowCell,       DWORD, DWORD
  RedefineMethod    ShowRow,        DWORD
  RedefineMethod    Startup
  RedefineMethod    TakeEdit
  RedefineMethod    TakeStyle,      DWORD
  RedefineMethod    Undo
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddStep,        DWORD, DWORD, DWORD
  VirtualMethod     ChangeFormat,   DWORD, DWORD, DWORD
  VirtualMethod     DropSteps,      POINTER
  VirtualMethod     FillRange,      DWORD
  VirtualMethod     FindColumn,     SDWORD
  VirtualMethod     FitNumber,      PCALC_CELL, SDWORD, PSTRING
  VirtualMethod     FollowCut,      POINTER, DWORD, DWORD
  VirtualMethod     FormatCell,     PCALC_CELL, PSTRING
  VirtualMethod     FormatRange,    DWORD, DWORD
  VirtualMethod     GetCellFont,    DWORD
  VirtualMethod     IsReadOnlyAll
  VirtualMethod     LoadAll,        $ObjPtr(Stream)
  VirtualMethod     MoveLines,      DWORD, DWORD, SDWORD
  VirtualMethod     PaintColumns
  VirtualMethod     PaintNumbers
  VirtualMethod     PaintPane,      PRECT, DWORD, DWORD, DWORD, DWORD
  VirtualMethod     PaintText,      DWORD, DWORD, DWORD
  VirtualMethod     PasteCells
  VirtualMethod     PointCell,      SDWORD, SDWORD, DWORD
  VirtualMethod     PutCell,        DWORD, DWORD, PSTRING
  VirtualMethod     Redo
  VirtualMethod     SelectLines,    DWORD, DWORD, DWORD
  VirtualMethod     SetFixed,       DWORD, DWORD
  VirtualMethod     SetSize,        DWORD, DWORD
  VirtualMethod     ShiftLines,     DWORD, SDWORD
  VirtualMethod     StoreAll,       $ObjPtr(Stream)
  VirtualMethod     SwapStep,       POINTER, DWORD

  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnShtCanUndo,   NSHM_CANUNDO
  VirtualEvent      OnShtClearAll,  NSHM_CLEARALL
  VirtualEvent      OnShtDelete,    NSHM_DELETE
  VirtualEvent      OnShtFill,      NSHM_FILL
  VirtualEvent      OnShtGetFormat, NSHM_GETFORMAT
  VirtualEvent      OnShtGetSheet,  NSHM_GETSHEET
  VirtualEvent      OnShtGetSource, NSHM_GETSOURCE
  VirtualEvent      OnShtInsert,    NSHM_INSERT
  VirtualEvent      OnShtLoad,      NSHM_LOAD
  VirtualEvent      OnShtRedo,      NSHM_REDO
  VirtualEvent      OnShtSetColor,  NSHM_SETCOLOR
  VirtualEvent      OnShtSetFixed,  NSHM_SETFIXED
  VirtualEvent      OnShtSetFormat, NSHM_SETFORMAT
  VirtualEvent      OnShtSetSize,   NSHM_SETSIZE
  VirtualEvent      OnShtSetSource, NSHM_SETSOURCE
  VirtualEvent      OnShtStore,     NSHM_STORE

  Embed             Sheet,          CalcSheet
  DefineVariable    pLefts,         POINTER,    NULL    ;-> SDWORD for each column: left side
  DefineVariable    dLefts,         DWORD,      0       ;Number of columns in pLefts
  DefineVariable    dFixRows,       DWORD,      0       ;NSHM_SETFIXED
  DefineVariable    dFixCols,       DWORD,      0
  DefineVariable    dTopFix,        DWORD,      0       ;Shown now, 0 if the window is too small
  DefineVariable    dLeftFix,       DWORD,      0
  DefineVariable    sdHeadW,        SDWORD,     0       ;Width of the row numbers
  DefineVariable    sdHeadH,        SDWORD,     0       ;Height of the letters
  DefineVariable    sdFixW,         SDWORD,     0       ;Size of the fixed cells
  DefineVariable    sdFixH,         SDWORD,     0
  DefineVariable    dInLayout,      DWORD,      FALSE
  DefineVariable    RealView,       RECT,       {}      ;View while Paint uses the whole area
  DefineVariable    dHeadPart,      DWORD,      0       ;Pressed letter, number or line
  DefineVariable    dHeadStart,     DWORD,      0       ;First selected column or row
  DefineVariable    sdHeadDragX,    SDWORD,     0
  DefineVariable    sdHeadWidth,    SDWORD,     0
  DefineVariable    dCopying,       DWORD,      FALSE   ;GetText returns the shown text
  DefineVariable    dCutting,       DWORD,      FALSE
  DefineVariable    dCutNumber,     DWORD,      0       ;Clipboard number of the last cut cells
  DefineVariable    dErrorPos,      DWORD,      -1      ;Error in the text field
  DefineVariable    dPointing,      DWORD,      FALSE   ;The mouse inserts a name into the text field
  DefineVariable    dPointStart,    DWORD,      0       ;Place of this name
  DefineVariable    dPointLen,      DWORD,      0
  DefineVariable    Point1,         POINT,      {}      ;First and last cell
  DefineVariable    Point2,         POINT,      {}
  DefineVariable    pFirstStep,     POINTER,    NULL    ;Undo: list of NEO_SHEET_STEP
  DefineVariable    pLastStep,      POINTER,    NULL
  DefineVariable    pCurStep,       POINTER,    NULL    ;Last one that isn't undone
  DefineVariable    dAction,        DWORD,      0       ;Number of the last action
  DefineVariable    dNewAction,     DWORD,      TRUE    ;The next step belongs to a new action
  DefineVariable    dStepMem,       DWORD,      0       ;Bytes used by the list
  DefineVariable    hBaseFont,      HFONT,      0       ;hFonts were made from it
  DefineVariable    hFonts,         HFONT,      8 dup(0);Bold, italic, underlined
  DefineVariable    dColors,        COLORREF,   256 dup(0)

  RedefineVariable  pClassName,     offset szNeoSheetClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NSH_ROWS              equ   1000                        ;Size of a new sheet
NSH_COLS              equ   26
NSH_COL_WIDTH         equ   80                          ;at 96 DPI
NSH_COL_MIN           equ   8
NSH_COL_LIMIT         equ   1024                        ;Each column has an item in the header
NSH_GRIP              equ   4
NSH_FRAME             equ   2                           ;Frame of the current cell
NSH_BACK              equ   30                          ;Columns that are searched for a long text
NSH_STEP_MEM          equ   64*1024*1024                ;Older actions are forgotten
NSH_MAGIC             equ   3148534Eh                   ;"NSH1"

;Parts outside of the cells
NSP_HEAD              equ   0C0000000h
NSP_CORNER            equ   0C0000000h
NSP_COLUMN            equ   0C1000000h                  ;+ position
NSP_LINE              equ   0C2000000h                  ;+ position, right side of a column
NSP_ROW               equ   0D0000000h                  ;+ row
NSP_KIND              equ   0FF000000h

;Types of a step
NSS_CELL              equ   0                           ;Text and format
NSS_INSERT            equ   1                           ;Rows or columns
NSS_DELETE            equ   2

PNEO_SHEET_STEP typedef ptr NEO_SHEET_STEP
NEO_SHEET_STEP struct
  pPrev       POINTER   ?
  pNext       POINTER   ?
  dAction     DWORD     ?
  dType       DWORD     ?                               ;NSS_xxx
  dRow        DWORD     ?                               ;NSS_INSERT, NSS_DELETE: first one
  dColumn     DWORD     ?                               ;  TRUE = columns
  dFormat     DWORD     ?                               ;  Number
  dSize       DWORD     ?                               ;Bytes
  pText       PSTRING   ?                               ;The other text of the cell
  pImage      POINTER   ?                               ;NSS_DELETE: -> MemoryStream, sheet before
NEO_SHEET_STEP ends

NSH_BLOCK struct                                        ;Clipboard
  dRows       DWORD     ?
  dCols       DWORD     ?
  dTop        DWORD     ?                               ;Place of the first cell
  dLeft       DWORD     ?
  dCut        DWORD     ?
NSH_BLOCK ends                                          ;Then for each cell: format, length, text

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  CStr szNeoSheetClip,  "ObjAsm NeoSheet W"
else
  CStr szNeoSheetClip,  "ObjAsm NeoSheet A"
endif

.const
align 8
r8NshTen              REAL8     10.0
r8NshHundred          REAL8     100.0
r8NshLimit            REAL8     999999999999999.0
r8NshDayTicks         REAL8     864000000000.0          ;100 ns
r8NshBaseDay          REAL8     109205.0                ;Days from 1601-01-01 to 1899-12-30
r8NshLastDay          REAL8     2958466.0               ;9999-12-31 + 1

dNshColors            COLORREF  0, 0000000h, 0FFFFFFh, 808080h, 2020C8h, 0070E0h, 00C0F0h, 408020h
                      COLORREF  0C06010h, 0A03070h, 0D9D9D9h, 0C8C8FAh, 0B0D8FCh, 0A8F2FEh, 0C0ECC8h
                      COLORREF  0F8DCC0h

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  NshName
; Purpose:    Write the letters of a column.
; Arguments:  Arg1: -> Buffer, at least 4 characters.
;             Arg2: Column.
; Return:     xax -> Terminating zero.

NshName proc uses xbx xdi, pBuffer:PSTRING, dColumn:DWORD
  local cName[CALC_NUM_LEN]:CHR

  ;CalcWriteRef writes "A1"
  invoke CalcWriteRef, addr cName, dColumn, 0
  lea xbx, cName
  mov xdi, pBuffer
  .while CHR ptr [xbx] > '9'
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      mov ax, [xbx]
      mov [xdi], ax
    else
      mov al, [xbx]
      mov [xdi], al
    endif
    add xbx, sizeof(CHR)
    add xdi, sizeof(CHR)
  .endw
  mov CHR ptr [xdi], 0
  mov xax, xdi
  ret
NshName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NshToTime
; Purpose:    Convert days since 1899-12-30.
; Arguments:  Arg1: -> REAL8.
;             Arg2: -> SYSTEMTIME.
; Return:     eax = FALSE if there is no such date.

NshToTime proc uses xbx, pNumber:POINTER, pTime:POINTER
  local FTime:FILETIME

  mov xbx, pNumber
  fld REAL8 ptr [xbx]
  fld r8NshLastDay
  fcomip st(0), st(1)
  .if CARRY? || ZERO?
    fstp st(0)
    xor eax, eax
    ret
  .endif
  fadd r8NshBaseDay
  ftst
  fnstsw ax
  sahf
  .if CARRY?
    fstp st(0)
    xor eax, eax
    ret
  .endif
  fmul r8NshDayTicks
  fistp QWORD ptr FTime
  add FTime.dwLowDateTime, 5000000                      ;Round to seconds
  adc FTime.dwHighDateTime, 0
  invoke FileTimeToSystemTime, addr FTime, pTime
  ret
NshToTime endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NshReadDate
; Purpose:    Read a date like 2027-01-31 or in the order of Windows, 31.1.2027 or 1/31/2027.
; Arguments:  Arg1: -> Text.
;             Arg2: -> Buffer for the days since 1899-12-30, CALC_NUM_LEN characters.
; Return:     eax = TRUE if the whole text is a date.

NshReadDate proc uses xbx xdi xsi, pText:PSTRING, pBuffer:PSTRING
  local dParts[3]:DWORD, dSign:DWORD, dFirstLen:DWORD, dDigits:DWORD, cOrder[8]:CHR
  local Time:SYSTEMTIME, FTime:FILETIME, sdDays:SDWORD, dYear:DWORD, dMonth:DWORD, dDay:DWORD

  mov xbx, pText
  m2z dSign
  xor edi, edi
  .while edi < 3
    xor esi, esi
    m2z dDigits
    .while CHR ptr [xbx] >= '0' && CHR ptr [xbx] <= '9'
      movzx eax, CHR ptr [xbx]
      imul esi, esi, 10
      lea esi, [esi + eax - '0']
      inc dDigits
      add xbx, sizeof(CHR)
    .endw
    .if dDigits == 0 || dDigits > 4
      xor eax, eax
      ret
    .endif
    .if edi == 0
      m2m dFirstLen, dDigits, eax
    .endif
    lea xax, dParts
    mov DWORD ptr [xax + sizeof(DWORD)*xdi], esi
    inc edi
    movzx eax, CHR ptr [xbx]
    .if edi == 1
      .if eax != '.' && eax != '-' && eax != '/'
        xor eax, eax
        ret
      .endif
      mov dSign, eax
    .elseif edi == 2
      .if eax != dSign
        xor eax, eax
        ret
      .endif
    .elseif eax != 0
      xor eax, eax
      ret
    .endif
    add xbx, sizeof(CHR)
  .endw

  ;Order of the parts
  mov esi, 2                                            ;Year first
  .if dFirstLen < 3
    mov cOrder[0], '0'
    invoke GetLocaleInfo, LOCALE_USER_DEFAULT, 21h, addr cOrder, 8 ;LOCALE_IDATE
    movzx esi, cOrder[0]
    sub esi, '0'
    .if dDigits < 3 && esi != 2
      .if dParts[8] < 50
        add dParts[8], 2000
      .else
        add dParts[8], 1900
      .endif
    .endif
  .endif
  .if esi == 2
    m2m dYear, dParts[0], eax
    m2m dMonth, dParts[4], eax
    m2m dDay, dParts[8], eax
  .else
    m2m dYear, dParts[8], eax
    m2m dMonth, dParts[4], eax
    m2m dDay, dParts[0], eax
    .if esi == 0
      m2m dMonth, dParts[0], eax
      m2m dDay, dParts[4], eax
    .endif
  .endif
  .if dYear < 1900
    xor eax, eax
    ret
  .endif
  invoke MemZero, addr Time, sizeof(SYSTEMTIME)
  mov eax, dYear
  mov Time.wYear, ax
  mov eax, dMonth
  mov Time.wMonth, ax
  mov eax, dDay
  mov Time.wDay, ax
  invoke SystemTimeToFileTime, addr Time, addr FTime
  .if eax == FALSE
    ret
  .endif
  invoke FileTimeToSystemTime, addr FTime, addr Time    ;February 30 must not become March 2
  movzx eax, Time.wDay
  .if eax != dDay
    xor eax, eax
    ret
  .endif
  fild QWORD ptr FTime
  fdiv r8NshDayTicks
  fsub r8NshBaseDay
  fistp sdDays
  .if sdDays < 0
    xor eax, eax
    ret
  .endif
  invoke udword2dec, pBuffer, sdDays
  mov eax, TRUE
  ret
NshReadDate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NshFixed
; Purpose:    Write a number with a fixed number of decimals.
; Arguments:  Arg1: -> REAL8.
;             Arg2: Format, NSF_xxx.
;             Arg3: -> Buffer, at least CALC_NUM_LEN characters.
; Return:     eax = FALSE if the number is too large.

NshFixed proc uses xbx xdi xsi, pNumber:POINTER, dFormat:DWORD, pBuffer:PSTRING
  local bBCD[16]:BYTE, dDecimals:DWORD, dMinus:DWORD, dStarted:DWORD

  mov xbx, pNumber
  mov xdi, pBuffer
  fld REAL8 ptr [xbx]
  mov eax, dFormat
  and eax, NSF_DECIMALS
  shr eax, 4
  mov dDecimals, eax
  mov ecx, dFormat
  and ecx, NSF_TYPE
  .if ecx == NSF_PERCENT
    fmul r8NshHundred
  .endif
  mov ecx, eax
  .while ecx != 0
    fmul r8NshTen
    dec ecx
  .endw
  m2z dMinus
  ftst
  fnstsw ax
  sahf
  .if CARRY?
    inc dMinus
    fabs
  .endif
  fld r8NshLimit
  fcomip st(0), st(1)
  .if CARRY?
    fstp st(0)
    xor eax, eax
    ret
  .endif
  fbstp TBYTE ptr bBCD

  ;No sign for zero
  xor eax, eax
  xor ecx, ecx
  .while ecx < 9
    or al, bBCD[xcx]
    inc ecx
  .endw
  .if eax == 0
    m2z dMinus
  .endif
  .if dMinus != FALSE
    mov CHR ptr [xdi], '-'
    add xdi, sizeof(CHR)
  .endif
  m2z dStarted
  mov esi, 17                                           ;18 digits, the last one is the first
  .while SDWORD ptr esi >= 0
    mov ecx, esi
    shr ecx, 1
    movzx eax, bBCD[xcx]
    .if esi & 1
      shr eax, 4
    .endif
    and eax, 15
    .if eax != 0 || esi <= dDecimals
      inc dStarted
    .endif
    .if dStarted != 0
      add eax, '0'
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        mov [xdi], ax
      else
        mov [xdi], al
      endif
      add xdi, sizeof(CHR)
      mov eax, esi
      sub eax, dDecimals
      .if ZERO? && esi != 0
        mov CHR ptr [xdi], '.'
        add xdi, sizeof(CHR)
      .elseif SDWORD ptr eax > 0
        mov ecx, dFormat
        and ecx, NSF_TYPE
        .if ecx == NSF_THOUSANDS
          xor edx, edx
          mov ecx, 3
          div ecx
          .if edx == 0
            mov CHR ptr [xdi], ','
            add xdi, sizeof(CHR)
          .endif
        .endif
      .endif
    .endif
    dec esi
  .endw
  mov ecx, dFormat
  and ecx, NSF_TYPE
  .if ecx == NSF_PERCENT
    mov CHR ptr [xdi], '%'
    add xdi, sizeof(CHR)
  .endif
  mov CHR ptr [xdi], 0
  mov eax, TRUE
  ret
NshFixed endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NshFreeStep
; Purpose:    Release a step of the undo list.
; Arguments:  Arg1: -> NEO_SHEET_STEP.
; Return:     Nothing.

NshFreeStep proc uses xbx, pStep:POINTER
  mov xbx, pStep
  .if [xbx].NEO_SHEET_STEP.pText != NULL
    invoke StrDispose, [xbx].NEO_SHEET_STEP.pText
  .endif
  .if [xbx].NEO_SHEET_STEP.pImage != NULL
    Destroy [xbx].NEO_SHEET_STEP.pImage::MemoryStream
  .endif
  MemFree xbx
  ret
NshFreeStep endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.AddStep
; Purpose:    Keep the present state of a cell, or of the sheet, for Undo.
; Arguments:  Arg1: NSS_xxx.
;             Arg2: Row.
;             Arg3: Column.
; Return:     xax -> NEO_SHEET_STEP or NULL.

Method NeoSheet.AddStep, uses xbx xdi xsi, dType:DWORD, dRow:DWORD, dColumn:DWORD
  local dSize:DWORD

  SetObject xsi
  ;Undone actions are forgotten now
  .while TRUE
    mov xbx, [xsi].pLastStep
    .break .if xbx == [xsi].pCurStep
    mov xdi, [xbx].NEO_SHEET_STEP.pPrev
    mov eax, [xbx].NEO_SHEET_STEP.dSize
    sub [xsi].dStepMem, eax
    mov [xsi].pLastStep, xdi
    .if xdi == NULL
      m2z [xsi].pFirstStep
    .else
      m2z [xdi].NEO_SHEET_STEP.pNext
    .endif
    invoke NshFreeStep, xbx
  .endw
  .if [xsi].dNewAction != FALSE
    m2z [xsi].dNewAction
    inc [xsi].dAction
  .endif

  MemAlloc sizeof(NEO_SHEET_STEP), MEM_INIT_ZERO
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  m2m [xbx].NEO_SHEET_STEP.dAction, [xsi].dAction, eax
  m2m [xbx].NEO_SHEET_STEP.dType, dType, eax
  m2m [xbx].NEO_SHEET_STEP.dRow, dRow, eax
  m2m [xbx].NEO_SHEET_STEP.dColumn, dColumn, eax
  mov dSize, sizeof(NEO_SHEET_STEP)
  .if dType == NSS_CELL
    OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, dColumn
    mov [xbx].NEO_SHEET_STEP.dFormat, eax
    OCall [xsi].Sheet::CalcSheet.GetSource, dRow, dColumn
    mov xdi, xax
    .if CHR ptr [xdi] != 0
      invoke StrSize, xdi
      add dSize, eax
      mov [xbx].NEO_SHEET_STEP.pText, $invoke(StrNew, xdi)
    .endif
  .elseif dType == NSS_DELETE
    mov xdi, $New(MemoryStream)
    .if xdi != NULL
      OCall xdi::MemoryStream.Init, xsi, 0, 65536, 7FFFFFFFh
      mov [xbx].NEO_SHEET_STEP.pImage, xdi
      OCall xsi.StoreAll, xdi
      mov eax, [xdi].$Obj(MemoryStream).dCurrSize
      add dSize, eax
    .endif
  .endif

  ;Insert it at the end
  m2m [xbx].NEO_SHEET_STEP.dSize, dSize, eax
  add [xsi].dStepMem, eax
  mov xax, [xsi].pLastStep
  mov [xbx].NEO_SHEET_STEP.pPrev, xax
  .if xax == NULL
    mov [xsi].pFirstStep, xbx
  .else
    mov [xax].NEO_SHEET_STEP.pNext, xbx
  .endif
  mov [xsi].pLastStep, xbx
  mov [xsi].pCurStep, xbx

  ;Forget old actions, but not this one
  .while [xsi].dStepMem > NSH_STEP_MEM
    mov xdi, [xsi].pFirstStep
    mov eax, [xdi].NEO_SHEET_STEP.dAction
    .break .if eax == [xsi].dAction
    OCall xsi.DropSteps, xdi
  .endw
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.AddUndo
; Purpose:    Not used here, see AddStep.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Text.
; Return:     Nothing.

Method NeoSheet.AddUndo,, dRow:DWORD, dColumn:DWORD, pText:PSTRING

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.CellAt
; Purpose:    Find the cell at a position.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
;             Arg3: -> POINT for column and row, -1 = none.
;             Arg4: TRUE = the nearest cell if there is none, also one that has to be shown first.
; Return:     eax = TRUE if there is a cell.

Method NeoSheet.CellAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pCell:PPOINT, dNearest:DWORD
  local sdCellsTop:SDWORD, sdCellsLeft:SDWORD

  SetObject xsi
  mov xbx, pCell
  mov [xbx].POINT.x, -1
  mov [xbx].POINT.y, -1
  OCall xsi.Update
  .if [xsi].dRowHeight == 0 || [xsi].dCount == 0 || [xsi].dLefts == 0
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].View.top
  sub eax, [xsi].sdFixH
  mov sdCellsTop, eax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdFixW
  mov sdCellsLeft, eax
  mov eax, sdY
  mov ecx, sdX
  .if dNearest == FALSE
    .if SDWORD ptr eax < sdCellsTop || SDWORD ptr eax >= [xsi].View.bottom || \
        SDWORD ptr ecx < sdCellsLeft || SDWORD ptr ecx >= [xsi].View.right
      xor eax, eax
      ExitMethod
    .endif
  .endif

  ;Row
  .if SDWORD ptr eax >= sdCellsTop && SDWORD ptr eax < [xsi].View.top
    sub eax, sdCellsTop
    xor edx, edx
    div [xsi].dRowHeight
  .else
    sub eax, [xsi].View.top
    .if SDWORD ptr eax < 0                              ;Above: round to the row before
      add eax, [xsi].sdHeadH
      add eax, [xsi].sdFixH
      .if SDWORD ptr eax > 0
        xor eax, eax
      .endif
      sub eax, [xsi].dRowHeight
    .endif
    cdq
    idiv [xsi].dRowHeight
    add eax, [xsi].dTopRow
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    add eax, [xsi].dTopFix
  .endif
  .if eax >= [xsi].dCount
    .if dNearest == FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov eax, [xsi].dCount
    dec eax
  .endif
  mov [xbx].POINT.y, eax

  ;Column
  mov edi, sdX
  sub edi, sdCellsLeft
  mov ecx, sdX
  .if SDWORD ptr ecx < sdCellsLeft || SDWORD ptr ecx >= [xsi].View.left
    add edi, [xsi].sdLeft
  .endif
  mov xcx, [xsi].pLefts
  mov eax, [xsi].dLefts
  .if dNearest == FALSE && SDWORD ptr edi >= SDWORD ptr [xcx + sizeof(SDWORD)*xax]
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.FindColumn, edi
  mov [xbx].POINT.x, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ChangeCell
; Purpose:    Change a cell for the user. The parent is asked and informed.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> New text.
; Return:     eax = FALSE if the text is not possible here.

Method NeoSheet.ChangeCell, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local cText[NSH_TEXT_MAX]:CHR, cDate[CALC_NUM_LEN]:CHR, Info:NEO_SHEET_ERROR, hGrid:HWND

  SetObject xsi
  OCall xsi.IsReadOnly, dRow, dColumn
  .if eax != FALSE
    xor eax, eax
    ExitMethod
  .endif
  invoke StrCCopy, addr cText, pText, NSH_TEXT_MAX - 1
  OCall [xsi].Sheet::CalcSheet.GetSource, dRow, dColumn
  mov xdi, xax
  invoke StrComp, addr cText, xdi
  .if eax == 0
    mov eax, TRUE
    ExitMethod
  .endif
  m2m hGrid, [xsi].hWnd, xax
  OCall xsi.TellCell, NGDN_CHANGING, dRow, dColumn, addr cText
  mov ebx, eax
  invoke IsWindow, hGrid
  .if eax == FALSE || ebx != FALSE
    xor eax, eax
    ExitMethod
  .endif

  ;A date is a number with a format
  invoke NshReadDate, addr cText, addr cDate
  .if eax != FALSE
    OCall xsi.PutCell, dRow, dColumn, addr cDate
    mov ebx, eax
    OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, dColumn
    mov edi, eax
    and eax, NSF_TYPE
    .if eax != NSF_DATE && eax != NSF_DATETIME
      and edi, not NSF_TYPE
      or edi, NSF_DATE
      OCall xsi.ChangeFormat, dRow, dColumn, edi
    .endif
  .else
    OCall xsi.PutCell, dRow, dColumn, addr cText
    mov ebx, eax
  .endif
  .if ebx != CALC_OK
    m2m [xsi].dErrorPos, [xsi].Sheet.dErrorPos, eax
    mov Info.dPos, eax
    mov Info.dError, ebx
    m2m Info.dRow, dRow, eax
    m2m Info.dColumn, dColumn, eax
    lea xax, cText
    mov Info.pText, xax
    OCall xsi.SendNotify, addr Info, NSHN_ERROR         ;Last call, it can destroy the object
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.Invalidate
  OCall xsi.TellCell, NGDN_CHANGED, dRow, dColumn, addr cText
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ChangeFormat
; Purpose:    Change the format of a cell and keep the old one for Undo.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: NSF_xxx.
; Return:     Nothing.

Method NeoSheet.ChangeFormat, uses xbx xsi, dRow:DWORD, dColumn:DWORD, dFormat:DWORD
  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, dColumn
  .if eax != dFormat
    OCall xsi.AddStep, NSS_CELL, dRow, dColumn
    OCall [xsi].Sheet::CalcSheet.SetFormat, dRow, dColumn, dFormat
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ClearRange
; Purpose:    Remove the texts of the selected cells. The formats stay.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.ClearRange, uses xsi
  SetObject xsi
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  ACall xsi.ClearRange
  OCall [xsi].Sheet::CalcSheet.EndUpdate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ClearUndo
; Purpose:    A new action starts. The older ones stay.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.ClearUndo
  SetObject xcx
  mov [xcx].dNewAction, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.CopyRange
; Purpose:    Copy the selected cells to the clipboard, as text and with formulas and formats.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.CopyRange, uses xbx xdi xsi
  local Range:NEO_GRID_RANGE, dSize:DWORD, hMem:HANDLE, dRow:DWORD, dCol:DWORD, dDone:DWORD, pText:POINTER

  SetObject xsi
  mov [xsi].dCopying, TRUE
  ACall xsi.CopyRange
  mov [xsi].dCopying, FALSE
  mov dDone, eax
  .if eax == FALSE
    ExitMethod
  .endif
  OCall xsi.GetRange, addr Range

  ;Size
  mov dSize, sizeof(NSH_BLOCK)
  mov ebx, Range.dTop
  .while ebx <= Range.dBottom
    mov edi, Range.dLeft
    .while edi <= Range.dRight
      OCall [xsi].Sheet::CalcSheet.GetSource, ebx, edi
      invoke StrSize, xax
      add eax, 2*sizeof(DWORD)
      add dSize, eax
      inc edi
    .endw
    inc ebx
  .endw
  mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, dSize)
  .if xax != 0
    mov xdi, $invoke(GlobalLock, hMem)
    mov eax, Range.dBottom
    sub eax, Range.dTop
    inc eax
    mov [xdi].NSH_BLOCK.dRows, eax
    mov eax, Range.dRight
    sub eax, Range.dLeft
    inc eax
    mov [xdi].NSH_BLOCK.dCols, eax
    m2m [xdi].NSH_BLOCK.dTop, Range.dTop, eax
    m2m [xdi].NSH_BLOCK.dLeft, Range.dLeft, eax
    m2m [xdi].NSH_BLOCK.dCut, [xsi].dCutting, eax
    add xdi, sizeof(NSH_BLOCK)
    m2m dRow, Range.dTop, eax
    .while TRUE
      mov eax, dRow
      .break .if eax > Range.dBottom
      m2m dCol, Range.dLeft, eax
      .while TRUE
        mov eax, dCol
        .break .if eax > Range.dRight
        OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, dCol
        mov DWORD ptr [xdi], eax
        OCall [xsi].Sheet::CalcSheet.GetSource, dRow, dCol
        mov pText, xax
        mov ebx, $32($invoke(StrSize, pText))
        mov DWORD ptr [xdi + sizeof(DWORD)], ebx
        add xdi, 2*sizeof(DWORD)
        invoke MemClone, xdi, pText, ebx
        add xdi, xbx
        inc dCol
      .endw
      inc dRow
    .endw
    invoke GlobalUnlock, hMem
    invoke OpenClipboard, [xsi].hWnd
    .if eax != FALSE
      mov ebx, $32($invoke(RegisterClipboardFormat, offset szNeoSheetClip))
      invoke SetClipboardData, ebx, hMem                ;Now it belongs to Windows
      .if xax != 0
        m2z hMem
      .endif
      invoke CloseClipboard
    .endif
    .if hMem != 0
      invoke GlobalFree, hMem
    .endif
  .endif
  mov eax, dDone
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.Done, uses xbx xdi xsi
  SetObject xsi
  OCall xsi.DropSteps, NULL
  xor ebx, ebx
  .while ebx < 8
    lea xdi, [xsi].hFonts
    lea xdi, [xdi + sizeof(HANDLE)*xbx]
    .if HFONT ptr [xdi] != 0
      invoke DeleteObject, HFONT ptr [xdi]
      m2z HFONT ptr [xdi]
    .endif
    inc ebx
  .endw
  .if [xsi].pLefts != NULL
    MemFree [xsi].pLefts
    m2z [xsi].pLefts
  .endif
  OCall [xsi].Sheet::CalcSheet.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.DropSteps
; Purpose:    Forget the oldest action or everything.
; Arguments:  Arg1: -> First NEO_SHEET_STEP or NULL = everything.
; Return:     Nothing.

Method NeoSheet.DropSteps, uses xbx xdi xsi, pStep:POINTER
  local dOld:DWORD, dAll:DWORD

  SetObject xsi
  m2z dAll
  mov xbx, [xsi].pFirstStep
  .if pStep == NULL
    inc dAll
    m2z [xsi].pCurStep
  .endif
  .if xbx != NULL
    m2m dOld, [xbx].NEO_SHEET_STEP.dAction, eax
    .while xbx != NULL
      mov eax, [xbx].NEO_SHEET_STEP.dAction
      .break .if eax != dOld && dAll == FALSE
      mov xdi, [xbx].NEO_SHEET_STEP.pNext
      mov eax, [xbx].NEO_SHEET_STEP.dSize
      sub [xsi].dStepMem, eax
      invoke NshFreeStep, xbx
      mov xbx, xdi
    .endw
  .endif
  mov [xsi].pFirstStep, xbx
  .if xbx == NULL
    m2z [xsi].pLastStep
  .else
    m2z [xbx].NEO_SHEET_STEP.pPrev
  .endif
  mov [xsi].dNewAction, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.EditCell
; Purpose:    Change the current cell. The formula is shown.
; Arguments:  Arg1: -> Text that replaces the old one or NULL.
; Return:     Nothing.

Method NeoSheet.EditCell, uses xbx xdi xsi, pStart:PSTRING
  local Rct:RECT, hGrid:HWND, cText[NSH_TEXT_MAX]:CHR, r8Value:REAL8, Time:SYSTEMTIME

  SetObject xsi
  OCall xsi.EndEdit, TRUE
  mov ebx, [xsi].dFocus
  mov edi, [xsi].dCol
  .if [xsi].hEdit != 0 || ebx >= [xsi].dCount || edi >= [xsi].Header.Items.dCount
    ExitMethod
  .endif
  OCall xsi.IsReadOnly, ebx, edi
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    ExitMethod
  .endif
  OCall xsi.SetCell, ebx, edi, FALSE                    ;Only this cell, visible
  .if pStart != NULL
    invoke StrCCopy, addr cText, pStart, NSH_TEXT_MAX - 1
  .else
    OCall [xsi].Sheet::CalcSheet.GetSource, ebx, edi
    invoke StrCCopy, addr cText, xax, NSH_TEXT_MAX - 1
    ;A number with the format of a date
    .if cText[0] != 0 && cText[0] != '='
      OCall [xsi].Sheet::CalcSheet.GetFormat, ebx, edi
      and eax, NSF_TYPE
      .if eax == NSF_DATE
        OCall [xsi].Sheet::CalcSheet.GetCell, ebx, edi
        .if [xax].CALC_CELL.Value.dType == CVT_NUMBER
          fld [xax].CALC_CELL.Value.r8Number
          fld st(0)
          frndint
          fcomip st(0), st(1)                           ;Without time
          fstp r8Value
          .if ZERO?
            invoke NshToTime, addr r8Value, addr Time
            .if eax != FALSE
              invoke GetDateFormat, LOCALE_USER_DEFAULT, 0, addr Time, $OfsCStr("yyyy-MM-dd"), addr cText, 80
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  m2m hGrid, [xsi].hWnd, xax
  OCall xsi.TellCell, NGDN_EDITING, ebx, edi, addr cText
  mov Rct.left, eax
  invoke IsWindow, hGrid
  .if eax == FALSE
    ExitMethod
  .endif
  .if Rct.left != FALSE
    invoke MessageBeep, MB_OK
    ExitMethod
  .endif
  .if ebx >= [xsi].dCount || ebx != [xsi].dFocus || [xsi].hEdit != 0
    ExitMethod                                          ;The parent changed the rows or the cell
  .endif

  OCall xsi.GetColumnRect, ebx, edi, addr Rct
  OCall xsi.Scale, 1
  sub Rct.right, eax                                    ;Not over the lines
  sub Rct.bottom, eax
  OCall xsi.Scale, 160                                  ;Space for a formula
  add eax, Rct.left
  sMax Rct.right, eax, eax
  sMin eax, [xsi].View.right, eax
  mov Rct.right, eax
  mov ecx, [xsi].View.left
  sub ecx, [xsi].sdFixW
  sMax Rct.left, ecx, eax
  mov Rct.left, eax
  OCall xsi.Scale, NEO_VIEW_RING                        ;The focus ring is outside of the cell
  sub Rct.left, eax
  sub Rct.top, eax
  add Rct.right, eax
  add Rct.bottom, eax
  mov [xsi].dEditCol, edi
  m2z [xsi].dPointing
  m2z [xsi].dPointLen
  OCall xsi.EditLabel, addr Rct, addr cText
  .if xax != 0
    mov xbx, xax
    m2m [xsi].dEditItem, [xsi].dFocus, eax
    invoke SetWindowSubclass, xbx, $MethodAddr(NeoGrid.EditKeyProc), 2, xsi
    invoke SendMessage, xbx, EM_LIMITTEXT, NSH_TEXT_MAX - 1, 0
    invoke SendMessage, xbx, EM_SETSEL, NSH_TEXT_MAX, NSH_TEXT_MAX
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FillRange
; Purpose:    Copy the first row or column of the selected range into the others.
; Arguments:  Arg1: TRUE = first column to the right, FALSE = first row down.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.FillRange, uses xbx xdi xsi, dRight:DWORD
  local Range:NEO_GRID_RANGE, dRow:DWORD, dCol:DWORD, sdRows:SDWORD, sdCols:SDWORD, pNew:POINTER, dFormat:DWORD

  SetObject xsi
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.GetRange, addr Range
  .if eax == FALSE
    ExitMethod
  .endif
  ;One row or column: copy the one before
  .if dRight == FALSE
    mov eax, Range.dTop
    .if eax == Range.dBottom
      .if eax == 0
        ExitMethod
      .endif
      dec Range.dTop
    .endif
  .else
    mov eax, Range.dLeft
    .if eax == Range.dRight
      .if eax == 0
        ExitMethod
      .endif
      dec Range.dLeft
    .endif
  .endif
  OCall xsi.ClearUndo
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  mov ebx, Range.dTop
  .while ebx <= Range.dBottom
    mov edi, Range.dLeft
    .while edi <= Range.dRight
      m2m dRow, Range.dTop, eax
      mov dCol, edi
      .if dRight != FALSE
        mov dRow, ebx
        m2m dCol, Range.dLeft, eax
      .endif
      mov eax, ebx
      sub eax, dRow
      mov sdRows, eax
      mov ecx, edi
      sub ecx, dCol
      mov sdCols, ecx
      .if eax != 0 || ecx != 0
        OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, dCol
        mov dFormat, eax
        OCall [xsi].Sheet::CalcSheet.GetSource, dRow, dCol
        OCall [xsi].Sheet::CalcSheet.MoveFormula, xax, sdRows, sdCols
        .if xax != NULL
          mov pNew, xax
          OCall xsi.ChangeCell, ebx, edi, pNew
          invoke StrDispose, pNew
          OCall xsi.ChangeFormat, ebx, edi, dFormat
        .endif
      .endif
      inc edi
    .endw
    inc ebx
  .endw
  OCall [xsi].Sheet::CalcSheet.EndUpdate
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FindColumn
; Purpose:    Find a column.
; Arguments:  Arg1: Distance from the left side of the first column.
; Return:     eax = Column, the nearest one if there is none.

Method NeoSheet.FindColumn, uses xsi, sdPos:SDWORD
  SetObject xsi
  xor ecx, ecx
  mov xdx, [xsi].pLefts
  .if xdx != NULL
    .while TRUE
      lea eax, [ecx + 1]
      .break .if eax >= [xsi].dLefts
      mov eax, SDWORD ptr [xdx + sizeof(SDWORD)*xcx + sizeof(SDWORD)]
      .break .if SDWORD ptr eax > sdPos
      inc ecx
    .endw
  .endif
  mov eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FitNumber
; Purpose:    Write a number without a format with fewer decimals, so that it fits into the cell.
; Arguments:  Arg1: -> CALC_CELL.
;             Arg2: Width in pixels.
;             Arg3: -> CHR[NEO_TEXT_MAX] with the whole number. It gets the new text.
; Return:     eax = TRUE if there is such a text.

Method NeoSheet.FitNumber, uses xbx xdi xsi, pCell:PCALC_CELL, sdWidth:SDWORD, pBuffer:PSTRING
  local dDecimals:DWORD, dFormat:DWORD, TextSize:POINT

  SetObject xsi
  mov xbx, pCell
  mov xdi, pBuffer
  .if [xbx].CALC_CELL.dFormat & NSF_TYPE
    xor eax, eax
    ExitMethod
  .endif
  .while CHR ptr [xdi] != 0
    .if CHR ptr [xdi] == 'E'                            ;Very large or very small
      xor eax, eax
      ExitMethod
    .endif
    add xdi, sizeof(CHR)
  .endw
  mov dDecimals, 10
  .while dDecimals != 0
    dec dDecimals
    mov eax, dDecimals
    shl eax, 4
    or eax, NSF_FIXED
    mov dFormat, eax
    invoke NshFixed, addr [xbx].CALC_CELL.Value.r8Number, dFormat, pBuffer
    .if eax != FALSE
      invoke StrLength, pBuffer
      mov xdi, pBuffer
      lea xdi, [xdi + sizeof(CHR)*xax]
      .if dDecimals != 0
        .while CHR ptr [xdi - sizeof(CHR)] == '0'
          sub xdi, sizeof(CHR)
        .endw
        .if CHR ptr [xdi - sizeof(CHR)] == '.'
          sub xdi, sizeof(CHR)
        .endif
        mov CHR ptr [xdi], 0
      .endif
      sub xdi, pBuffer
      if sizeof(CHR) eq 2
        shr edi, 1
      endif
      invoke GetTextExtentPoint32, [xsi].Canvas.hDC, pBuffer, edi, addr TextSize
      mov eax, TextSize.x
      .if SDWORD ptr eax <= sdWidth
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FollowCut
; Purpose:    Adapt the formulas to cells that were cut and have a new place now.
; Arguments:  Arg1: -> NSH_BLOCK.
;             Arg2: New first row.
;             Arg3: New first column.
; Return:     Nothing.

Method NeoSheet.FollowCut, uses xbx xdi xsi, pBlock:POINTER, dTop:DWORD, dLeft:DWORD
  local Old:CALC_RANGE, Used:CALC_RANGE, sdRows:SDWORD, sdCols:SDWORD, pNew:POINTER, pCell:POINTER

  SetObject xsi
  mov xbx, pBlock
  mov eax, [xbx].NSH_BLOCK.dTop
  mov Old.dTop, eax
  add eax, [xbx].NSH_BLOCK.dRows
  dec eax
  mov Old.dBottom, eax
  mov eax, [xbx].NSH_BLOCK.dLeft
  mov Old.dLeft, eax
  add eax, [xbx].NSH_BLOCK.dCols
  dec eax
  mov Old.dRight, eax
  mov eax, dTop
  sub eax, Old.dTop
  mov sdRows, eax
  mov eax, dLeft
  sub eax, Old.dLeft
  mov sdCols, eax
  OCall [xsi].Sheet::CalcSheet.GetUsedRange, addr Used
  .if eax != FALSE
    mov ebx, Used.dTop
    .while ebx <= Used.dBottom
      mov edi, Used.dLeft
      .while edi <= Used.dRight
        OCall [xsi].Sheet::CalcSheet.GetCell, ebx, edi
        .if xax != NULL && [xax].CALC_CELL.pCode != NULL
          mov pCell, xax
          OCall [xsi].Sheet::CalcSheet.FollowMove, pCell, addr Old, sdRows, sdCols
          .if xax != NULL
            mov pNew, xax
            OCall xsi.PutCell, ebx, edi, pNew
            invoke StrDispose, pNew
          .endif
        .endif
        inc edi
      .endw
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FormatCell
; Purpose:    Write the value of a cell with its format.
; Arguments:  Arg1: -> CALC_CELL.
;             Arg2: -> CHR[NEO_TEXT_MAX].
; Return:     Nothing.

Method NeoSheet.FormatCell, uses xbx xdi xsi, pCell:PCALC_CELL, pBuffer:PSTRING
  local Time:SYSTEMTIME, dType:DWORD

  mov xbx, pCell
  mov xdi, pBuffer
  mov eax, [xbx].CALC_CELL.dFormat
  and eax, NSF_TYPE
  mov dType, eax
  .if eax != NSF_GENERAL && [xbx].CALC_CELL.Value.dType == CVT_NUMBER
    .if eax <= NSF_PERCENT
      invoke NshFixed, addr [xbx].CALC_CELL.Value.r8Number, [xbx].CALC_CELL.dFormat, xdi
      .if eax != FALSE
        ExitMethod
      .endif
    .else
      invoke NshToTime, addr [xbx].CALC_CELL.Value.r8Number, addr Time
      .if eax != FALSE
        mov CHR ptr [xdi], 0
        .if dType != NSF_TIME
          invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_SHORTDATE, addr Time, NULL, xdi, 80
          invoke StrLength, xdi
          lea xdi, [xdi + sizeof(CHR)*xax]
          .if dType == NSF_DATETIME
            mov CHR ptr [xdi], ' '
            add xdi, sizeof(CHR)
          .endif
        .endif
        .if dType != NSF_DATE
          invoke GetTimeFormat, LOCALE_USER_DEFAULT, 0, addr Time, NULL, xdi, 80
        .endif
        ExitMethod
      .endif
    .endif
  .endif
  invoke CalcShow, xbx, xdi, NEO_TEXT_MAX
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.FormatRange
; Purpose:    Change the format of the selected cells.
; Arguments:  Arg1: Bits to change.
;             Arg2: NSF_xxx.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.FormatRange, uses xbx xdi xsi, dMask:DWORD, dFormat:DWORD
  local Range:NEO_GRID_RANGE

  SetObject xsi
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.GetRange, addr Range
  .if eax != FALSE
    OCall xsi.ClearUndo
    mov eax, dMask
    and dFormat, eax
    not dMask
    mov ebx, Range.dTop
    .while ebx <= Range.dBottom
      mov edi, Range.dLeft
      .while edi <= Range.dRight
        OCall [xsi].Sheet::CalcSheet.GetFormat, ebx, edi
        and eax, dMask
        or eax, dFormat
        mov Range.dTop, eax
        OCall xsi.ChangeFormat, ebx, edi, Range.dTop
        inc edi
      .endw
      inc ebx
    .endw
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetAccess
; Purpose:    Describe the control or a cell for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoSheet.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[NEO_TEXT_MAX]:CHR, cName[NEO_TEXT_MAX + CALC_NUM_LEN]:CHR, dRow:DWORD, dCol:DWORD, Rct:RECT

  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov eax, [xbx].NEO_ACCESS_INFO.dPart
  mov ecx, [xsi].Header.Items.dCount
  .if eax != 0 && ecx != 0
    dec eax
    xor edx, edx
    div ecx
    mov dRow, eax
    mov dCol, edx
    .if eax < [xsi].dCount
      .if eax < [xsi].dTopFix || edx < [xsi].dLeftFix   ;Fixed cells are outside of View
        OCall xsi.GetColumnRect, dRow, dCol, addr Rct
        OCall xsi.GetRowRect, dRow, addr [xbx].NEO_ACCESS_INFO.Bounds
        .if eax != FALSE
          invoke IntersectRect, addr [xbx].NEO_ACCESS_INFO.Bounds, addr Rct, addr [xbx].NEO_ACCESS_INFO.Bounds
          .if eax != FALSE
            and [xbx].NEO_ACCESS_INFO.dFlags, not NAF_OFFSCREEN
          .endif
        .endif
      .endif
      .if [xbx].NEO_ACCESS_INFO.pName != NULL
        ;"B3: text"
        mov eax, dRow
        shl eax, CALC_COL_BITS
        add eax, dCol
        mov edi, eax
        invoke CalcWriteRef, addr cName, edi, 0
        mov cText[0], 0
        OCall [xsi].Sheet::CalcSheet.GetCell, dRow, dCol
        .if xax != NULL
          mov xdi, xax
          OCall xsi.FormatCell, xdi, addr cText
        .endif
        .if cText[0] != 0
          invoke StrCat, addr cName, $OfsCStr(": ")
          invoke StrCat, addr cName, addr cText
        .endif
        lea xdi, cName
        DCall NULL::NeoControl.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, xdi
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetCellFont
; Purpose:    Get the font for a format.
; Arguments:  Arg1: NSF_BOLD, NSF_ITALIC and NSF_UNDERLINE.
; Return:     xax = HFONT. It belongs to the control.

Method NeoSheet.GetCellFont, uses xbx xdi xsi, dFormat:DWORD
  local hBase:HFONT, Font:LOGFONT

  SetObject xsi
  OCall xsi.OnGetFont, 0, 0
  mov hBase, xax
  .if xax == 0 || xax != [xsi].hBaseFont                ;Other font or DPI
    mov [xsi].hBaseFont, xax
    xor ebx, ebx
    .while ebx < 8
      lea xdi, [xsi].hFonts
      lea xdi, [xdi + sizeof(HANDLE)*xbx]
      .if HFONT ptr [xdi] != 0
        invoke DeleteObject, HFONT ptr [xdi]
        m2z HFONT ptr [xdi]
      .endif
      inc ebx
    .endw
  .endif
  mov ebx, dFormat
  and ebx, NSF_BOLD or NSF_ITALIC or NSF_UNDERLINE
  shr ebx, 10
  mov xax, hBase
  .if ebx != 0
    lea xdi, [xsi].hFonts
    lea xdi, [xdi + sizeof(HANDLE)*xbx]
    .if HFONT ptr [xdi] == 0
      invoke GetObject, hBase, sizeof(LOGFONT), addr Font
      .if ebx & 1
        mov Font.lfWeight, FW_BOLD
      .endif
      .if ebx & 2
        mov Font.lfItalic, TRUE
      .endif
      .if ebx & 4
        mov Font.lfUnderline, TRUE
      .endif
      invoke CreateFontIndirect, addr Font
      mov HFONT ptr [xdi], xax
    .endif
    mov xax, HFONT ptr [xdi]
    .if xax == 0
      mov xax, hBase
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetColumnRect
; Purpose:    Get the area of a cell. It can be outside of the visible area.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoSheet.GetColumnRect, uses xbx xdi xsi, dIndex:DWORD, dSub:DWORD, pRect:PRECT
  SetObject xsi
  OCall xsi.Update
  mov xbx, pRect
  invoke MemZero, xbx, sizeof(RECT)
  mov edi, dSub
  .if [xsi].pLefts != NULL && edi < [xsi].dLefts
    mov eax, [xsi].View.left
    sub eax, [xsi].sdFixW
    .if edi >= [xsi].dLeftFix
      sub eax, [xsi].sdLeft
    .endif
    mov xdx, [xsi].pLefts
    mov ecx, eax
    add eax, SDWORD ptr [xdx + sizeof(SDWORD)*xdi]
    add ecx, SDWORD ptr [xdx + sizeof(SDWORD)*xdi + sizeof(SDWORD)]
    mov [xbx].RECT.left, eax
    mov [xbx].RECT.right, ecx
  .endif
  mov eax, dIndex
  mov ecx, [xsi].View.top
  .if eax < [xsi].dTopFix
    sub ecx, [xsi].sdFixH
  .else
    sub eax, [xsi].dTopFix
    sub eax, [xsi].dTopRow
  .endif
  imul eax, [xsi].dRowHeight
  add eax, ecx
  mov [xbx].RECT.top, eax
  add eax, [xsi].dRowHeight
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetDisp
; Purpose:    Get the shown text of a cell.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: LVIF_xxx.
;             Arg4: -> LVITEM.
;             Arg5: -> CHR[NEO_TEXT_MAX] or NULL.
; Return:     Nothing.

Method NeoSheet.GetDisp, uses xbx xdi xsi, dIndex:DWORD, dSub:DWORD, dMask:DWORD, pItem:POINTER, pBuffer:PSTRING
  SetObject xsi
  mov xbx, pItem
  invoke MemZero, xbx, sizeof(LVITEM)
  m2m [xbx].LVITEM.mask_, dMask, eax
  m2m [xbx].LVITEM.iItem, dIndex, eax
  m2m [xbx].LVITEM.iSubItem, dSub, eax
  mov [xbx].LVITEM.iImage, I_IMAGENONE
  mov xdi, pBuffer
  .if xdi != NULL
    mov [xbx].LVITEM.pszText, xdi
    mov [xbx].LVITEM.cchTextMax, NEO_TEXT_MAX
    mov CHR ptr [xdi], 0
    OCall [xsi].Sheet::CalcSheet.GetCell, dIndex, dSub
    .if xax != NULL
      OCall xsi.FormatCell, xax, xdi
    .endif
  .endif
  OCall xsi.GetState, dIndex
  mov [xbx].LVITEM.state, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetExtent
; Purpose:    Get the width of the columns that move.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoSheet.GetExtent, uses xbx xsi
  SetObject xsi
  OCall [xsi].Header::NeoHeader.GetTotalWidth
  sub eax, [xsi].sdFixW
  .if [xsi].dInLayout != FALSE                          ;View has the whole width there
    add eax, [xsi].sdHeadW
    add eax, [xsi].sdFixW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetHeadHeight
; Purpose:    Get the height of the letters and the fixed rows.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoSheet.GetHeadHeight
  SetObject xcx
  mov eax, [xcx].sdHeadH
  add eax, [xcx].sdFixH
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetRowCount
; Purpose:    Get the number of rows that move.
; Arguments:  None.
; Return:     eax = Number.

Method NeoSheet.GetRowCount
  SetObject xcx
  mov eax, [xcx].dCount
  sub eax, [xcx].dTopFix
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetRowRect
; Purpose:    Get the visible area of a row.
; Arguments:  Arg1: Row.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the row is visible.

Method NeoSheet.GetRowRect, uses xbx xsi, dRow:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetColumnRect, dRow, 0, xbx
  mov eax, [xsi].View.left
  sub eax, [xsi].sdFixW
  mov [xbx].RECT.left, eax
  m2m [xbx].RECT.right, [xsi].View.right, eax
  mov ecx, [xsi].View.top
  mov eax, dRow
  .if eax < [xsi].dTopFix
    sub ecx, [xsi].sdFixH
  .endif
  mov eax, [xbx].RECT.top
  .if SDWORD ptr eax < ecx || SDWORD ptr eax >= [xsi].View.bottom
    invoke MemZero, xbx, sizeof(RECT)
    xor eax, eax
  .else
    sMin [xbx].RECT.bottom, [xsi].View.bottom, eax
    mov [xbx].RECT.bottom, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.GetText
; Purpose:    Get the text of a cell to change it. Dates are shown as dates.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> CHR[NEO_TEXT_MAX]. Longer texts are cut, see EditCell.
; Return:     Nothing.

Method NeoSheet.GetText, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, pBuffer:PSTRING
  SetObject xsi
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  OCall [xsi].Sheet::CalcSheet.GetCell, dRow, dColumn
  .if xax != NULL
    mov xbx, xax
    .if [xsi].dCopying != FALSE
      OCall xsi.FormatCell, xbx, xdi
    .elseif [xbx].CALC_CELL.pText != NULL
      invoke StrCCopy, xdi, [xbx].CALC_CELL.pText, NEO_TEXT_MAX - 1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.IsReadOnlyAll
; Purpose:    Test if the user can change something.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.IsReadOnlyAll
  SetObject xcx
  xor eax, eax
  .if ([xcx].dStyle & NGDS_READONLY) || ([xcx].dCtlState & NEOS_DISABLED)
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Layout
; Purpose:    Compute the area of the cells that move and arrange the scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.Layout, uses xbx xdi xsi
  local Rct:RECT, dCols:DWORD, sdHeight:SDWORD, cDigits[16]:CHR

  SetObject xsi
  ;Left sides of the columns
  mov eax, [xsi].Header.Items.dCount
  mov dCols, eax
  inc eax
  shl eax, 2
  mov ebx, eax
  MemFree [xsi].pLefts, MEM_SAFE_FREE
  MemAlloc ebx, MEM_INIT_ZERO
  mov [xsi].pLefts, xax
  m2z [xsi].dLefts
  .if xax == NULL
    ExitMethod
  .endif
  m2m [xsi].dLefts, dCols, ecx
  xor ebx, ebx
  xor edi, edi
  .while ebx < dCols
    OCall [xsi].Header::NeoHeader.GetItem, ebx
    add edi, [xax].NEO_HEADER_ITEM.sdWidth
    inc ebx
    mov xax, [xsi].pLefts
    mov SDWORD ptr [xax + sizeof(SDWORD)*xbx], edi
  .endw

  ;Row numbers and letters
  mov ebx, $32($OCall(xsi.GetRowHeight))
  mov sdHeight, ebx
  mov [xsi].sdHeadH, ebx
  invoke udword2dec, addr cDigits, [xsi].dCount
  lea xax, cDigits
  .while CHR ptr [xax] != 0
    mov CHR ptr [xax], '0'
    add xax, sizeof(CHR)
  .endw
  mov edi, $32($OCall(xsi.GetTextWidth, addr cDigits))
  OCall xsi.Scale, 2*NEO_VIEW_PADDING + 2
  add edi, eax
  mov [xsi].sdHeadW, edi

  ;Fixed cells, if at least the same space is left for the others
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov eax, [xsi].dFixRows
  .if eax >= [xsi].dCount
    xor eax, eax
  .endif
  mov [xsi].dTopFix, eax
  imul eax, sdHeight
  mov [xsi].sdFixH, eax
  add eax, eax
  add eax, [xsi].sdHeadH
  .if SDWORD ptr eax > Rct.bottom
    m2z [xsi].dTopFix
    m2z [xsi].sdFixH
  .endif
  mov eax, [xsi].dFixCols
  .if eax >= dCols
    xor eax, eax
  .endif
  mov [xsi].dLeftFix, eax
  mov xcx, [xsi].pLefts
  mov eax, SDWORD ptr [xcx + sizeof(SDWORD)*xax]
  mov [xsi].sdFixW, eax
  add eax, eax
  add eax, [xsi].sdHeadW
  .if SDWORD ptr eax > Rct.right
    m2z [xsi].dLeftFix
    m2z [xsi].sdFixW
  .endif

  ;The scrollbars see the whole width, see GetExtent
  mov [xsi].dInLayout, TRUE
  ACall xsi.Layout
  mov [xsi].dInLayout, FALSE
  mov eax, [xsi].View.left
  add eax, [xsi].sdHeadW
  add eax, [xsi].sdFixW
  sMin eax, [xsi].View.right, eax
  mov [xsi].View.left, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.LeaveEdit
; Purpose:    Take the text of the text control and close it. An error is marked.
; Arguments:  None.
; Return:     eax = FALSE if the text is refused, the text control stays open then, or if the grid was
;             destroyed.

Method NeoSheet.LeaveEdit, uses xbx xsi
  SetObject xsi
  mov [xsi].dErrorPos, -1
  ACall xsi.LeaveEdit
  .if eax == FALSE
    invoke IsWindow, [xsi].hWnd
    .if eax != FALSE && [xsi].hEdit != 0 && [xsi].dErrorPos != -1
      mov ebx, [xsi].dErrorPos
      invoke SendMessage, [xsi].hEdit, EM_SETSEL, xbx, xbx
    .endif
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.LoadAll
; Purpose:    Load a sheet.
; Arguments:  Arg1: -> Stream.
; Return:     eax = FALSE if it is not a sheet.

Method NeoSheet.LoadAll, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local dRows:DWORD, dCols:DWORD, sdScale:SDWORD, LUT:$Obj(DesLUT), DInfo:DESER_INFO

  SetObject xsi
  mov xdi, pStream
  OCall xdi::Stream.BinRead32
  .if eax != NSH_MAGIC
    xor eax, eax
    ExitMethod
  .endif
  mov dRows, $32($OCall(xdi::Stream.BinRead32))
  mov dCols, $32($OCall(xdi::Stream.BinRead32))
  OCall xsi.SetSize, dRows, dCols
  .if eax == FALSE
    ExitMethod
  .endif
  mov [xsi].dFixRows, $32($OCall(xdi::Stream.BinRead32))
  mov [xsi].dFixCols, $32($OCall(xdi::Stream.BinRead32))
  mov sdScale, $32($OCall(xsi.Scale, 960))
  xor ebx, ebx
  .while ebx < dCols
    OCall xdi::Stream.BinRead32
    invoke MulDiv, eax, sdScale, 9600
    mov dRows, eax
    OCall [xsi].Header::NeoHeader.SetWidth, ebx, dRows
    inc ebx
  .endw
  New LUT::DesLUT
  OCall LUT::DesLUT.Init, NULL, 10, 10, 1000
  lea xax, LUT
  mov DInfo.pDesLUT, xax
  OCall [xsi].Sheet::CalcSheet.Load, xdi, addr DInfo
  mov ebx, eax
  OCall LUT::DesLUT.Done
  OCall xsi.Changed
  xor eax, eax
  .if ebx == 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.MeasureColumn
; Purpose:    Get the width that a column needs for its texts.
; Arguments:  Arg1: Column.
; Return:     eax = Width in pixels.

Method NeoSheet.MeasureColumn, uses xbx xdi xsi, dSub:DWORD
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, cText[NEO_TEXT_MAX]:CHR, dRow:DWORD, dLength:DWORD
  local Range:CALC_RANGE

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  xor edi, edi
  m2z Range.dTop
  m2z Range.dBottom
  OCall [xsi].Sheet::CalcSheet.GetUsedRange, addr Range
  m2m dRow, Range.dTop, eax
  .while TRUE
    mov eax, dRow
    .break .if eax > Range.dBottom
    OCall [xsi].Sheet::CalcSheet.GetCell, dRow, dSub
    .if xax != NULL && [xax].CALC_CELL.Value.dType != CVT_EMPTY
      mov xbx, xax
      OCall xsi.FormatCell, xbx, addr cText
      OCall xsi.GetCellFont, [xbx].CALC_CELL.dFormat
      invoke SelectObject, hDC, xax
      mov dLength, $32($invoke(StrLength, addr cText))
      m2z TextSize.x
      invoke GetTextExtentPoint32, hDC, addr cText, dLength, addr TextSize
      sMax edi, TextSize.x, edi
    .endif
    inc dRow
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  .if edi == 0
    OCall xsi.Scale, NSH_COL_WIDTH
  .else
    OCall xsi.Scale, 2*NEO_VIEW_PADDING + 2
    add eax, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.MoveLines
; Purpose:    Insert or delete rows or columns.
; Arguments:  Arg1: TRUE = columns.
;             Arg2: First one.
;             Arg3: > 0: insert, < 0: delete.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.MoveLines, uses xbx xdi xsi, dColumns:DWORD, dFirst:DWORD, sdNumber:SDWORD
  local dRows:DWORD, dCols:DWORD

  SetObject xsi
  OCall xsi.EndEdit, TRUE
  .if [xsi].hEdit != 0
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  m2m dRows, [xsi].dCount, eax
  m2m dCols, [xsi].Header.Items.dCount, eax
  .if sdNumber > 0                                      ;The sheet becomes larger
    mov eax, sdNumber
    .if dColumns == FALSE
      add dRows, eax
    .else
      add dCols, eax
    .endif
    .if dRows > CALC_ROWS || dCols > NSH_COL_LIMIT
      invoke MessageBeep, MB_OK
      xor eax, eax
      ExitMethod
    .endif
  .endif
  OCall xsi.ClearUndo
  .if sdNumber > 0
    .if dColumns == FALSE
      OCall [xsi].Sheet::CalcSheet.InsertRows, dFirst, sdNumber
    .else
      OCall [xsi].Sheet::CalcSheet.InsertCols, dFirst, sdNumber
    .endif
    .if eax != CALC_OK
      invoke MessageBeep, MB_OK
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.AddStep, NSS_INSERT, dFirst, dColumns
    .if xax != NULL
      m2m [xax].NEO_SHEET_STEP.dFormat, sdNumber, ecx
    .endif
    OCall xsi.SetSize, dRows, dCols
  .else
    OCall xsi.AddStep, NSS_DELETE, dFirst, dColumns     ;Keeps the whole sheet
    mov ebx, sdNumber
    neg ebx
    .if xax != NULL
      mov [xax].NEO_SHEET_STEP.dFormat, ebx
    .endif
    .if dColumns == FALSE
      OCall [xsi].Sheet::CalcSheet.DeleteRows, dFirst, ebx
    .else
      OCall [xsi].Sheet::CalcSheet.DeleteCols, dFirst, ebx
    .endif
  .endif
  .if dColumns != FALSE
    OCall xsi.ShiftLines, dFirst, sdNumber
  .endif
  OCall xsi.Invalidate
  OCall [xsi].Sheet::CalcSheet.GetSource, [xsi].dFocus, [xsi].dCol
  mov xbx, xax
  OCall xsi.TellCell, NGDN_CHANGED, [xsi].dFocus, [xsi].dCol, xbx ;Last call, it can destroy the object
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnCaptureChanged
; Purpose:    Event procedure for WM_CAPTURECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnCaptureChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dPointing
  ACall xsi.OnCaptureChanged, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.Init, xsi
  invoke MemClone, addr [xsi].dColors, offset dNshColors, NSHC_COUNT*sizeof(COLORREF)
  ACall xsi.OnCreate, wParam, lParam
  OCall xsi.SetSize, NSH_ROWS, NSH_COLS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnCut
; Purpose:    Event procedure for WM_CUT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnCut, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].dCutting, TRUE
  OCall xsi.CopyRange
  mov [xsi].dCutting, FALSE
  .if eax != FALSE                                      ;Otherwise the texts would be lost
    OCall xsi.ClearRange
    mov [xsi].dCutNumber, $32($invoke(GetClipboardSequenceNumber))
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnKeyDown, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Range:NEO_GRID_RANGE, dColumns:DWORD, sdNumber:SDWORD

  SetObject xsi
  OCall xsi.GetModifiers
  .if eax & NVK_CONTROL
    mov edi, DWORD ptr wParam
    .if edi == 'Y'
      OCall xsi.Redo
      xor eax, eax
      ExitMethod
    .elseif edi == 'D' || edi == 'R'
      sub edi, 'D'                                      ;FALSE = down
      OCall xsi.FillRange, edi
      xor eax, eax
      ExitMethod
    .elseif edi == VK_ADD || edi == VK_SUBTRACT || edi == VK_OEM_PLUS || edi == VK_OEM_MINUS
      OCall xsi.GetRange, addr Range
      .if eax != FALSE
        m2z dColumns
        mov ecx, [xsi].dCount
        dec ecx
        .if Range.dTop == 0 && ecx == Range.dBottom     ;Whole columns
          inc dColumns
        .endif
        .if edi == VK_ADD || edi == VK_OEM_PLUS
          OCall xsi.OnShtInsert, dColumns, 0
        .else
          OCall xsi.OnShtDelete, dColumns, 0
        .endif
      .endif
      xor eax, eax
      ExitMethod
    .endif
  .endif
  .if wParam == VK_SPACE                                ;There are no check boxes
    xor eax, eax
    ExitMethod
  .endif
  ACall xsi.OnKeyDown, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.PointCell, Pnt.x, Pnt.y, TRUE
  .if eax != FALSE                                      ;The text control keeps the focus
    mov [xsi].dPointing, TRUE
    invoke SetCapture, [xsi].hWnd
    xor eax, eax
  .else
    ACall xsi.OnLButtonDown, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPointing != FALSE
    m2z [xsi].dPointing
    invoke ReleaseCapture
    xor eax, eax
  .else
    ACall xsi.OnLButtonUp, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].dPointing != FALSE
    PntS2Pnt Pnt, lParam
    OCall xsi.PointCell, Pnt.x, Pnt.y, FALSE
    xor eax, eax
  .else
    ACall xsi.OnMouseMove, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoSheet.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if lParam.DOUBLEWORD.LoWrd == HTCLIENT && !([xsi].dCtlState & NEOS_DISABLED)
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    and eax, NSP_KIND
    .if eax == NSP_LINE
      invoke LoadCursor, 0, IDC_SIZEWE
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtCanUndo
; Purpose:    Event procedure for NSHM_CANUNDO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtCanUndo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, [xcx].pCurStep
  .if wParam != FALSE                                   ;The step after it
    .if xdx != NULL
      mov xdx, [xdx].NEO_SHEET_STEP.pNext
    .else
      mov xdx, [xcx].pFirstStep
    .endif
  .endif
  xor eax, eax
  .if xdx != NULL
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtClearAll
; Purpose:    Event procedure for NSHM_CLEARALL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero.

Method NeoSheet.OnShtClearAll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall [xsi].Sheet::CalcSheet.Clear
  OCall xsi.DropSteps, NULL
  OCall xsi.SetFixed, 0, 0
  OCall xsi.SetSize, 1, 1
  OCall xsi.SetSize, NSH_ROWS, NSH_COLS
  OCall [xsi].Header::NeoHeader.SetWidth, 0, $32($OCall(xsi.Scale, NSH_COL_WIDTH))
  OCall xsi.SetCell, 0, 0, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtDelete
; Purpose:    Event procedure for NSHM_DELETE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtDelete, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Range:NEO_GRID_RANGE, sdNumber:SDWORD

  SetObject xsi
  OCall xsi.GetRange, addr Range
  .if eax != FALSE
    mov ecx, Range.dBottom
    sub ecx, Range.dTop
    mov ebx, Range.dTop
    .if wParam != FALSE
      mov ecx, Range.dRight
      sub ecx, Range.dLeft
      mov ebx, Range.dLeft
    .endif
    inc ecx
    neg ecx
    mov sdNumber, ecx
    OCall xsi.MoveLines, DWORD ptr wParam, ebx, sdNumber
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtFill
; Purpose:    Event procedure for NSHM_FILL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtFill,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FillRange, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtGetFormat
; Purpose:    Event procedure for NSHM_GETFORMAT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = NSF_xxx.

Method NeoSheet.OnShtGetFormat, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.GetFormat, [xsi].dFocus, [xsi].dCol
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtGetSheet
; Purpose:    Event procedure for NSHM_GETSHEET message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax -> CalcSheet.

Method NeoSheet.OnShtGetSheet,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  lea xax, [xcx].Sheet
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtGetSource
; Purpose:    Event procedure for NSHM_GETSOURCE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length of the whole text.

Method NeoSheet.OnShtGetSource, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.GetSource, [xsi].dFocus, [xsi].dCol
  mov xbx, xax
  mov eax, DWORD ptr wParam
  .if eax != 0
    dec eax
    invoke StrCCopy, lParam, xbx, eax
  .endif
  invoke StrLength, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtInsert
; Purpose:    Event procedure for NSHM_INSERT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtInsert, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Range:NEO_GRID_RANGE, sdNumber:SDWORD

  SetObject xsi
  OCall xsi.GetRange, addr Range
  .if eax != FALSE
    mov ecx, Range.dBottom
    sub ecx, Range.dTop
    mov ebx, Range.dTop
    .if wParam != FALSE
      mov ecx, Range.dRight
      sub ecx, Range.dLeft
      mov ebx, Range.dLeft
    .endif
    inc ecx
    mov sdNumber, ecx
    OCall xsi.MoveLines, DWORD ptr wParam, ebx, sdNumber
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtLoad
; Purpose:    Event procedure for NSHM_LOAD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE if it is not a sheet.

Method NeoSheet.OnShtLoad, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.DropSteps, NULL
  OCall xsi.LoadAll, lParam
  mov ebx, eax
  OCall xsi.SetCell, 0, 0, FALSE
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtRedo
; Purpose:    Event procedure for NSHM_REDO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtRedo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Redo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtSetColor
; Purpose:    Event procedure for NSHM_SETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtSetColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if wParam != 0 && wParam < 256
    mov eax, DWORD ptr wParam
    mov ecx, DWORD ptr lParam
    lea xdx, [xsi].dColors
    mov COLORREF ptr [xdx + sizeof(COLORREF)*xax], ecx
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtSetFixed
; Purpose:    Event procedure for NSHM_SETFIXED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoSheet.OnShtSetFixed,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetFixed, DWORD ptr wParam, DWORD ptr lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtSetFormat
; Purpose:    Event procedure for NSHM_SETFORMAT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtSetFormat,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FormatRange, DWORD ptr wParam, DWORD ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtSetSize
; Purpose:    Event procedure for NSHM_SETSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.OnShtSetSize,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetSize, DWORD ptr wParam, DWORD ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtSetSource
; Purpose:    Event procedure for NSHM_SETSOURCE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE if the text is refused.

Method NeoSheet.OnShtSetSource, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.ClearUndo
  OCall xsi.ChangeCell, [xsi].dFocus, [xsi].dCol, lParam ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.OnShtStore
; Purpose:    Event procedure for NSHM_STORE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoSheet.OnShtStore, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, TRUE
  OCall xsi.StoreAll, lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Paint
; Purpose:    Paint the control.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoSheet.Paint, uses xsi, pRect:PRECT
  SetObject xsi
  ;The frame and the clipping are those of the whole area with letters and numbers, see PaintRows
  CloneRect [xsi].RealView, [xsi].View, xax
  mov eax, [xsi].sdHeadW
  add eax, [xsi].sdFixW
  sub [xsi].View.left, eax
  mov eax, [xsi].sdHeadH
  add eax, [xsi].sdFixH
  sub [xsi].View.top, eax
  ACall xsi.Paint, pRect
  CloneRect [xsi].View, [xsi].RealView, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PaintColumns
; Purpose:    Paint the letters of the columns.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.PaintColumns, uses xbx xdi xsi
  local Area:RECT, Rct:RECT, Box:RECT, Range:NEO_GRID_RANGE, cName[8]:CHR, dPass:DWORD, sdPixel:SDWORD

  SetObject xsi
  OCall xsi.GetRange, addr Range
  .if eax == FALSE
    mov Range.dLeft, -1
    m2z Range.dRight
  .endif
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  m2z dPass
  .while dPass < 2                                      ;Columns that move, fixed columns
    CloneRect Area, [xsi].View, xax
    mov eax, [xsi].View.top
    sub eax, [xsi].sdFixH
    mov Area.bottom, eax
    sub eax, [xsi].sdHeadH
    mov Area.top, eax
    mov edi, [xsi].sdLeft
    add edi, [xsi].sdFixW
    mov edi, $32($OCall(xsi.FindColumn, edi))
    .if dPass == 1
      m2m Area.right, Area.left, eax
      sub eax, [xsi].sdFixW
      mov Area.left, eax
      xor edi, edi
      .break .if [xsi].dLeftFix == 0
    .endif
    lea xbx, Area
    OCall [xsi].Canvas::PixelCanvas.PushClip, xbx
    .if eax == FALSE
        .break
    .endif
    m2z [xsi].Canvas.Clip.Origin.x
    m2z [xsi].Canvas.Clip.Origin.y
    invoke SaveDC, [xsi].Canvas.hDC
    invoke IntersectClipRect, [xsi].Canvas.hDC, [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, \
                                                        [xbx].RECT.bottom
    .while edi < [xsi].dLefts
      .break .if dPass == 1 && edi >= [xsi].dLeftFix
      OCall xsi.GetColumnRect, 0, edi, addr Rct
      m2m Rct.top, Area.top, eax
      m2m Rct.bottom, Area.bottom, eax
      mov eax, Rct.left
      .break .if SDWORD ptr eax >= Area.right
      mov ebx, NTC_TEXT
      invoke GdiFlush
      mov eax, edi
      add eax, NSP_COLUMN
      .if edi >= Range.dLeft && edi <= Range.dRight
        mov ebx, NTC_TEXT_PRESSED
        OCall xsi.GetColor, NTC_FACE_PRESSED
        OCall xsi.FillBox, addr Rct, 0, eax
      .elseif eax == [xsi].dHotPart
        mov ebx, NTC_TEXT_HOT
        OCall xsi.GetColor, NTC_FACE_HOT
        OCall xsi.FillBox, addr Rct, 0, eax
      .endif
      .if [xsi].dCtlState & NEOS_DISABLED
        mov ebx, NTC_TEXT_DISABLED
      .endif
      CloneRect Box, Rct, xax
      mov eax, Box.right
      sub eax, sdPixel
      mov Box.left, eax
      OCall xsi.GetColor, NTC_BORDER_DISABLED
      OCall xsi.FillBox, addr Box, 0, eax
      OCall xsi.GetColor, ebx
      mov ebx, eax
      invoke SetTextColor, [xsi].Canvas.hDC, ebx
      invoke NshName, addr cName, edi
      invoke DrawText, [xsi].Canvas.hDC, addr cName, -1, addr Rct, \
                       DT_SINGLELINE or DT_CENTER or DT_VCENTER or DT_NOPREFIX
      inc edi
    .endw
    invoke RestoreDC, [xsi].Canvas.hDC, -1
    invoke GdiFlush
    OCall [xsi].Canvas::PixelCanvas.PopClip
    inc dPass
  .endw

  ;Line to the cells
  CloneRect Rct, [xsi].View, xax
  mov eax, [xsi].sdFixW
  add eax, [xsi].sdHeadW
  sub Rct.left, eax
  mov eax, [xsi].View.top
  sub eax, [xsi].sdFixH
  mov Rct.bottom, eax
  sub eax, sdPixel
  mov Rct.top, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PaintNumbers
; Purpose:    Paint the numbers of the rows.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.PaintNumbers, uses xbx xdi xsi
  local Area:RECT, Rct:RECT, Box:RECT, Range:NEO_GRID_RANGE, cNumber[16]:CHR, dPass:DWORD, sdPixel:SDWORD

  SetObject xsi
  OCall xsi.GetRange, addr Range
  .if eax == FALSE
    mov Range.dTop, -1
    m2z Range.dBottom
  .endif
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  m2z dPass
  .while dPass < 2                                      ;Rows that move, fixed rows
    CloneRect Area, [xsi].View, xax
    mov eax, [xsi].View.left
    sub eax, [xsi].sdFixW
    mov Area.right, eax
    sub eax, [xsi].sdHeadW
    mov Area.left, eax
    mov edi, [xsi].dTopRow
    add edi, [xsi].dTopFix
    .if dPass == 1
      m2m Area.bottom, Area.top, eax
      sub eax, [xsi].sdFixH
      mov Area.top, eax
      xor edi, edi
      .break .if [xsi].dTopFix == 0
    .endif
    lea xbx, Area
    OCall [xsi].Canvas::PixelCanvas.PushClip, xbx
    .if eax == FALSE
        .break
    .endif
    m2z [xsi].Canvas.Clip.Origin.x
    m2z [xsi].Canvas.Clip.Origin.y
    invoke SaveDC, [xsi].Canvas.hDC
    invoke IntersectClipRect, [xsi].Canvas.hDC, [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, \
                                                        [xbx].RECT.bottom
    .while edi < [xsi].dCount
      .break .if dPass == 1 && edi >= [xsi].dTopFix
      OCall xsi.GetColumnRect, edi, 0, addr Rct
      m2m Rct.left, Area.left, eax
      m2m Rct.right, Area.right, eax
      mov eax, Rct.top
      .break .if SDWORD ptr eax >= Area.bottom
      mov ebx, NTC_TEXT
      invoke GdiFlush
      mov eax, edi
      add eax, NSP_ROW
      .if edi >= Range.dTop && edi <= Range.dBottom
        mov ebx, NTC_TEXT_PRESSED
        OCall xsi.GetColor, NTC_FACE_PRESSED
        OCall xsi.FillBox, addr Rct, 0, eax
      .elseif eax == [xsi].dHotPart
        mov ebx, NTC_TEXT_HOT
        OCall xsi.GetColor, NTC_FACE_HOT
        OCall xsi.FillBox, addr Rct, 0, eax
      .endif
      .if [xsi].dCtlState & NEOS_DISABLED
        mov ebx, NTC_TEXT_DISABLED
      .endif
      CloneRect Box, Rct, xax
      mov eax, Box.bottom
      sub eax, sdPixel
      mov Box.top, eax
      OCall xsi.GetColor, NTC_BORDER_DISABLED
      OCall xsi.FillBox, addr Box, 0, eax
      OCall xsi.GetColor, ebx
      mov ebx, eax
      invoke SetTextColor, [xsi].Canvas.hDC, ebx
      lea ebx, [edi + 1]
      invoke udword2dec, addr cNumber, ebx
      invoke DrawText, [xsi].Canvas.hDC, addr cNumber, -1, addr Rct, \
                       DT_SINGLELINE or DT_CENTER or DT_VCENTER or DT_NOPREFIX
      inc edi
    .endw
    invoke RestoreDC, [xsi].Canvas.hDC, -1
    invoke GdiFlush
    OCall [xsi].Canvas::PixelCanvas.PopClip
    inc dPass
  .endw

  ;Line to the cells
  CloneRect Rct, [xsi].View, xax
  mov eax, [xsi].sdFixH
  add eax, [xsi].sdHeadH
  sub Rct.top, eax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdFixW
  mov Rct.right, eax
  sub eax, sdPixel
  mov Rct.left, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PaintPane
; Purpose:    Paint cells that move together.
; Arguments:  Arg1: -> RECT, client coordinates.
;             Arg2: First row.
;             Arg3: Row after the last one.
;             Arg4: First column.
;             Arg5: Column after the last one.
; Return:     Nothing.

Method NeoSheet.PaintPane, uses xbx xdi xsi, pArea:PRECT, dTop:DWORD, dBottom:DWORD, dLeft:DWORD, dRight:DWORD
  local Rct:RECT, Box:RECT, Range:NEO_GRID_RANGE, dActive:DWORD, sdPixel:SDWORD, dClrFace:COLORREF, dFill:DWORD
  local dLimit:DWORD, dMin:DWORD

  SetObject xsi
  mov xbx, pArea
  OCall [xsi].Canvas::PixelCanvas.PushClip, xbx
  .if eax == FALSE
    ExitMethod
  .endif
  m2z [xsi].Canvas.Clip.Origin.x
  m2z [xsi].Canvas.Clip.Origin.y
  invoke SaveDC, [xsi].Canvas.hDC
  invoke IntersectClipRect, [xsi].Canvas.hDC, [xbx].RECT.left, [xbx].RECT.top, [xbx].RECT.right, \
                            [xbx].RECT.bottom
  mov dActive, $32($OCall(xsi.GetRange, addr Range))
  mov sdPixel, $32($OCall(xsi.Scale, 1))

  ;Backgrounds
  mov ebx, dTop
  .while ebx < dBottom
    mov edi, dLeft
    .while edi < dRight
      m2z dFill
      .if dActive != FALSE && ebx >= Range.dTop && ebx <= Range.dBottom && edi >= Range.dLeft && \
          edi <= Range.dRight && (ebx != [xsi].dFocus || edi != [xsi].dCol)
        OCall xsi.GetColor, NTC_SELECTION
        mov dClrFace, eax
        inc dFill
      .else
        OCall [xsi].Sheet::CalcSheet.GetFormat, ebx, edi
        shr eax, 24
        .if eax != 0
          lea xcx, [xsi].dColors
          m2m dClrFace, COLORREF ptr [xcx + sizeof(COLORREF)*xax], edx
          inc dFill
        .endif
      .endif
      .if dFill != FALSE
        OCall xsi.GetColumnRect, ebx, edi, addr Rct
        OCall xsi.FillBox, addr Rct, 0, dClrFace
      .endif
      inc edi
    .endw
    inc ebx
  .endw

  ;Lines
  .if [xsi].dExStyle & LVS_EX_GRIDLINES
    mov dClrFace, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
    mov ebx, dTop
    .while ebx < dBottom
      OCall xsi.GetColumnRect, ebx, dLeft, addr Rct
      mov xax, pArea
      m2m Rct.left, [xax].RECT.left, ecx
      m2m Rct.right, [xax].RECT.right, ecx
      mov xcx, [xsi].pLefts                             ;Not beside the last column
      mov eax, dRight
      .if eax == [xsi].dLefts
        mov edi, eax
        dec edi
        OCall xsi.GetColumnRect, ebx, edi, addr Box
        sMin Rct.right, Box.right, eax
        mov Rct.right, eax
      .endif
      mov eax, Rct.bottom
      sub eax, sdPixel
      mov Rct.top, eax
      OCall xsi.FillBox, addr Rct, 0, dClrFace
      inc ebx
    .endw
    mov edi, dLeft
    .while edi < dRight
      OCall xsi.GetColumnRect, dTop, edi, addr Rct
      mov ebx, dBottom
      dec ebx
      OCall xsi.GetColumnRect, ebx, edi, addr Box
      m2m Rct.bottom, Box.bottom, eax
      mov eax, Rct.right
      sub eax, sdPixel
      mov Rct.left, eax
      OCall xsi.FillBox, addr Rct, 0, dClrFace
      inc edi
    .endw
  .endif

  ;Frame of the current cell
  mov ebx, [xsi].dFocus
  mov edi, [xsi].dCol
  .if dActive != FALSE && !([xsi].dCtlState & NEOS_DISABLED) && ebx >= dTop && ebx < dBottom && \
      edi >= dLeft && edi < dRight
    OCall xsi.GetColumnRect, ebx, edi, addr Rct
    mov eax, sdPixel
    sub Rct.right, eax
    sub Rct.bottom, eax
    mov eax, NTC_BORDER
    .if ([xsi].dCtlState & NEOS_FOCUSED) || [xsi].hEdit != 0
      mov eax, NTC_ACCENT
    .endif
    OCall xsi.GetColor, eax
    OCall xsi.FillBox, addr Rct, 0, eax
    OCall [xsi].Sheet::CalcSheet.GetFormat, ebx, edi
    shr eax, 24
    .if eax != 0
      lea xcx, [xsi].dColors
      mov eax, COLORREF ptr [xcx + sizeof(COLORREF)*xax]
      mov dClrFace, eax
    .else
      mov eax, [xsi].dClrBack
      .if eax == NEO_CLR_DEFAULT
        OCall xsi.GetColor, NTC_FACE
      .endif
      mov dClrFace, eax
    .endif
    mov ebx, $32($OCall(xsi.Scale, -NSH_FRAME))
    GrowRect Rct, ebx
    OCall xsi.FillBox, addr Rct, 0, dClrFace
  .endif

  ;Texts. Without scrolling a long text can go from the fixed columns into the others
  m2m dLimit, dRight, eax
  m2m dMin, [xsi].dLeftFix, ecx
  .if [xsi].sdLeft == 0
    m2z dMin
    .if eax == ecx
      add eax, NSH_BACK
      uMin eax, [xsi].dLefts, eax
      mov dLimit, eax
    .endif
  .endif
  mov ebx, dTop
  .while ebx < dBottom
    ;A long text can begin at the left side of the area
    mov edi, dLeft
    .if edi > dMin
      mov eax, edi
      sub eax, dMin
      .if eax > NSH_BACK
        mov eax, NSH_BACK
      .endif
      mov ecx, edi
      sub ecx, eax
      mov dFill, ecx
      .while edi > dFill
        dec edi
        OCall [xsi].Sheet::CalcSheet.GetCell, ebx, edi
        .if xax != NULL && [xax].CALC_CELL.Value.dType != CVT_EMPTY
          OCall xsi.PaintText, ebx, edi, dLimit
          .break
        .endif
      .endw
    .endif
    mov edi, dLeft
    .while edi < dRight
      OCall xsi.PaintText, ebx, edi, dLimit
      inc edi
    .endw
    inc ebx
  .endw
  invoke RestoreDC, [xsi].Canvas.hDC, -1
  invoke GdiFlush
  OCall [xsi].Canvas::PixelCanvas.PopClip
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PaintRows
; Purpose:    Paint the letters, the numbers and the cells.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.PaintRows, uses xbx xdi xsi
  local Rct:RECT, dRow:DWORD, dLastRow:DWORD, dCol:DWORD, dLastCol:DWORD

  SetObject xsi
  CloneRect [xsi].View, [xsi].RealView, xax
  OCall xsi.PaintColumns
  OCall xsi.PaintNumbers

  ;First and last cells that move
  mov eax, [xsi].dTopRow
  add eax, [xsi].dTopFix
  mov dRow, eax
  mov ebx, eax
  OCall xsi.GetPageRows
  lea eax, [eax + ebx + 2]
  uMin eax, [xsi].dCount, eax
  mov dLastRow, eax
  mov edi, [xsi].sdLeft
  add edi, [xsi].sdFixW
  mov dCol, $32($OCall(xsi.FindColumn, edi))
  add edi, [xsi].View.right
  sub edi, [xsi].View.left
  OCall xsi.FindColumn, edi
  inc eax
  mov dLastCol, eax

  OCall xsi.PaintPane, addr [xsi].View, dRow, dLastRow, dCol, dLastCol
  CloneRect Rct, [xsi].View, xax
  .if [xsi].dTopFix != 0
    mov eax, [xsi].View.top
    mov Rct.bottom, eax
    sub eax, [xsi].sdFixH
    mov Rct.top, eax
    OCall xsi.PaintPane, addr Rct, 0, [xsi].dTopFix, dCol, dLastCol
  .endif
  .if [xsi].dLeftFix != 0
    CloneRect Rct, [xsi].View, xax
    mov eax, [xsi].View.left
    mov Rct.right, eax
    sub eax, [xsi].sdFixW
    mov Rct.left, eax
    OCall xsi.PaintPane, addr Rct, dRow, dLastRow, 0, [xsi].dLeftFix
    .if [xsi].dTopFix != 0
      mov eax, [xsi].View.top
      mov Rct.bottom, eax
      sub eax, [xsi].sdFixH
      mov Rct.top, eax
      OCall xsi.PaintPane, addr Rct, 0, [xsi].dTopFix, 0, [xsi].dLeftFix
    .endif
  .endif

  ;Lines beside the fixed cells
  invoke GdiFlush
  mov ebx, $32($OCall(xsi.Scale, 1))
  .if [xsi].dTopFix != 0
    CloneRect Rct, [xsi].View, xax
    mov eax, [xsi].sdFixW
    sub Rct.left, eax
    mov eax, Rct.top
    mov Rct.bottom, eax
    sub eax, ebx
    mov Rct.top, eax
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif
  .if [xsi].dLeftFix != 0
    CloneRect Rct, [xsi].View, xax
    mov eax, [xsi].sdFixH
    sub Rct.top, eax
    mov eax, Rct.left
    mov Rct.right, eax
    sub eax, ebx
    mov Rct.left, eax
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PaintText
; Purpose:    Paint the text of a cell. A long text uses the empty cells on its right side.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: Column after the last one of the area.
; Return:     Nothing.

Method NeoSheet.PaintText, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, dRight:DWORD
  local Rct:RECT, Line:RECT, TextSize:POINT, dFlags:DWORD, dFormat:DWORD, dLength:DWORD, sdPad:SDWORD
  local dNumber:DWORD, sdPixel:SDWORD, dClrFace:COLORREF, Range:NEO_GRID_RANGE, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.GetCell, dRow, dColumn
  .if xax == NULL || [xax].CALC_CELL.Value.dType == CVT_EMPTY
    ExitMethod
  .endif
  mov xbx, xax
  m2m dFormat, [xbx].CALC_CELL.dFormat, eax
  OCall xsi.FormatCell, xbx, addr cText

  ;Alignment
  m2z dNumber
  mov dFlags, DT_LEFT
  mov ecx, dFormat
  and ecx, NSF_ALIGN
  mov eax, [xbx].CALC_CELL.Value.dType
  .if eax == CVT_NUMBER
    inc dNumber
  .endif
  .if ecx == NSF_RIGHT || (ecx == 0 && eax == CVT_NUMBER)
    mov dFlags, DT_RIGHT
  .elseif ecx == NSF_CENTER || (ecx == 0 && (eax == CVT_BOOL || eax == CVT_ERROR))
    mov dFlags, DT_CENTER
  .endif

  ;Color
  mov eax, dFormat
  and eax, NSF_TEXTCOLOR
  shr eax, 16
  .if [xsi].dCtlState & NEOS_DISABLED
    OCall xsi.GetColor, NTC_TEXT_DISABLED
  .elseif eax != 0
    lea xcx, [xsi].dColors
    mov eax, COLORREF ptr [xcx + sizeof(COLORREF)*xax]
  .else
    OCall xsi.GetRange, addr Range
    mov eax, dRow
    mov ecx, dColumn
    .if eax >= Range.dTop && eax <= Range.dBottom && ecx >= Range.dLeft && ecx <= Range.dRight && \
        (eax != [xsi].dFocus || ecx != [xsi].dCol)
      mov eax, NTC_TEXT                                 ;On the color of the selection
      mov xcx, [xsi].pTheme
      .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_HIGHCONTRAST
        mov eax, NTC_TEXT_PRESSED
      .endif
      OCall xsi.GetColor, eax
    .else
      mov eax, dFormat
      shr eax, 24
      .if eax != 0
        ;Black or white, which is better on the color of the cell
        lea xcx, [xsi].dColors
        mov eax, COLORREF ptr [xcx + sizeof(COLORREF)*xax]
        movzx ecx, al
        movzx edx, ah
        shr eax, 16
        and eax, 0FFh
        imul ecx, ecx, 3
        imul edx, edx, 6
        add ecx, edx
        add ecx, eax
        xor eax, eax
        .if ecx < 1280
          mov eax, 0FFFFFFh
        .endif
      .else
        mov eax, [xsi].dClrText
        .if eax == NEO_CLR_DEFAULT
          OCall xsi.GetColor, NTC_TEXT
        .endif
      .endif
    .endif
  .endif
  mov edi, eax
  invoke SetTextColor, [xsi].Canvas.hDC, edi

  OCall xsi.GetCellFont, dFormat
  mov xdi, xax
  invoke SelectObject, [xsi].Canvas.hDC, xdi
  OCall xsi.GetColumnRect, dRow, dColumn, addr Rct
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  sub Rct.right, eax
  sub Rct.bottom, eax
  mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
  add Rct.left, eax
  sub Rct.right, eax
  mov eax, Rct.left
  .if SDWORD ptr eax >= Rct.right
    ExitMethod
  .endif
  mov dLength, $32($invoke(StrLength, addr cText))
  m2z TextSize.x
  invoke GetTextExtentPoint32, [xsi].Canvas.hDC, addr cText, dLength, addr TextSize
  mov edi, Rct.right
  sub edi, Rct.left
  .if edi >= TextSize.x
    or dFlags, DT_NOCLIP                                ;The last character can be a little wider
  .else
    .if dNumber != FALSE
      OCall xsi.FitNumber, xbx, edi, addr cText
    .endif
    .if dNumber != FALSE && eax != FALSE
      or dFlags, DT_NOCLIP
    .elseif dNumber != FALSE                            ;A cut number would be wrong
      mov cText[0], '#'
      mov cText[sizeof(CHR)], 0
      invoke GetTextExtentPoint32, [xsi].Canvas.hDC, addr cText, 1, addr TextSize
      mov eax, edi
      xor edx, edx
      .if TextSize.x != 0
        div TextSize.x
      .endif
      .if eax > 200
        mov eax, 200
      .endif
      .if eax == 0
        inc eax
      .endif
      lea xcx, cText
      .repeat
        mov CHR ptr [xcx], '#'
        add xcx, sizeof(CHR)
        dec eax
      .until ZERO?
      mov CHR ptr [xcx], 0
    .elseif dFlags == DT_LEFT
      ;Color behind the lines between the cells
      mov eax, [xsi].dClrBack
      .if eax == NEO_CLR_DEFAULT
        OCall xsi.GetColor, NTC_FACE
      .endif
      mov dClrFace, eax
      CloneRect Line, Rct, xax
      mov edi, dColumn
      .while TRUE
        inc edi
        .break .if edi >= dRight
        mov eax, Rct.right
        sub eax, Rct.left
        .break .if SDWORD ptr eax >= TextSize.x
        OCall [xsi].Sheet::CalcSheet.GetCell, dRow, edi
        .break .if xax != NULL && [xax].CALC_CELL.Value.dType != CVT_EMPTY
        mov ebx, edi
        dec ebx
        mov eax, dRow
        .if eax != [xsi].dFocus || (edi != [xsi].dCol && ebx != [xsi].dCol)
          OCall [xsi].Sheet::CalcSheet.GetFormat, dRow, edi
          shr eax, 24
          .if eax == 0
            OCall xsi.GetRange, addr Range
            mov eax, dRow
            .if eax < Range.dTop || eax > Range.dBottom || edi < Range.dLeft || ebx > Range.dRight
              OCall xsi.GetColumnRect, dRow, ebx, addr Line
              mov eax, Line.right
              sub eax, sdPixel
              mov Line.left, eax
              mov eax, sdPixel
              sub Line.bottom, eax
              invoke GdiFlush
              OCall xsi.FillBox, addr Line, 0, dClrFace
            .endif
          .endif
        .endif
        OCall xsi.GetColumnRect, dRow, edi, addr Line
        mov eax, Line.right
        sub eax, sdPixel
        sub eax, sdPad
        mov Rct.right, eax
      .endw
    .endif
  .endif
  or dFlags, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS or DT_NOPREFIX
  invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, dFlags
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PartAt
; Purpose:    Get the part at a position.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
; Return:     eax = Cell, NSP_xxx or NEO_PART_NONE.

Method NeoSheet.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local sdCellsTop:SDWORD, sdCellsLeft:SDWORD, Cell:POINT, sdGrip:SDWORD

  SetObject xsi
  OCall xsi.Update
  mov eax, [xsi].View.top
  sub eax, [xsi].sdFixH
  mov sdCellsTop, eax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdFixW
  mov sdCellsLeft, eax
  mov eax, sdY
  mov ecx, sdX
  .if SDWORD ptr eax < sdCellsTop && SDWORD ptr ecx < sdCellsLeft
    mov eax, NSP_CORNER
  .elseif SDWORD ptr eax < sdCellsTop && [xsi].dLefts != 0
    mov edi, ecx
    sub edi, sdCellsLeft
    .if SDWORD ptr ecx >= [xsi].View.left
      add edi, [xsi].sdLeft
    .endif
    mov ebx, $32($OCall(xsi.FindColumn, edi))
    mov sdGrip, $32($OCall(xsi.Scale, NSH_GRIP))
    mov xcx, [xsi].pLefts
    mov eax, SDWORD ptr [xcx + sizeof(SDWORD)*xbx + sizeof(SDWORD)]
    sub eax, edi                                        ;Distance to the right side
    .if SDWORD ptr eax < 0
      neg eax
      .if SDWORD ptr eax <= sdGrip
        lea eax, [ebx + NSP_LINE]
      .else
        mov eax, NEO_PART_NONE                          ;Beside the last column
      .endif
      ExitMethod
    .endif
    .if SDWORD ptr eax <= sdGrip
      lea eax, [ebx + NSP_LINE]
      ExitMethod
    .endif
    sub edi, SDWORD ptr [xcx + sizeof(SDWORD)*xbx]      ;Distance to the left side
    .if SDWORD ptr edi < sdGrip && ebx != 0
      lea eax, [ebx + NSP_LINE - 1]
      ExitMethod
    .endif
    lea eax, [ebx + NSP_COLUMN]
  .elseif SDWORD ptr ecx < sdCellsLeft && SDWORD ptr eax < [xsi].View.bottom
    mov ebx, sdCellsLeft
    OCall xsi.CellAt, ebx, sdY, addr Cell, FALSE
    .if eax == FALSE
      mov eax, NEO_PART_NONE
    .else
      mov eax, Cell.y
      add eax, NSP_ROW
    .endif
  .else
    OCall xsi.CellAt, sdX, sdY, addr Cell, FALSE
    .if eax != FALSE
      mov eax, Cell.y
      mul [xsi].dLefts
      add eax, Cell.x
      inc eax
    .else
      mov eax, [xsi].dCount                             ;The free area
      mul [xsi].dLefts
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PartDrag
; Purpose:    The pressed mouse moves.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
; Return:     Nothing.

Method NeoSheet.PartDrag, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Cell:POINT

  SetObject xsi
  mov ebx, [xsi].dHeadPart
  .if [xsi].dPressedPart < NSP_HEAD
    ACall xsi.PartDrag, sdX, sdY
  .elseif ebx >= NSP_ROW
    mov edi, [xsi].View.left
    OCall xsi.CellAt, edi, sdY, addr Cell, TRUE
    mov ecx, Cell.y
    .if eax != FALSE && ecx != [xsi].dFocus
      OCall xsi.SelectLines, FALSE, [xsi].dHeadStart, Cell.y
      OCall xsi.ShowRow, Cell.y
    .endif
  .elseif ebx >= NSP_LINE
    and ebx, not NSP_KIND
    mov edi, [xsi].sdHeadWidth
    add edi, sdX
    sub edi, [xsi].sdHeadDragX
    OCall xsi.Scale, NSH_COL_MIN
    sMax edi, eax, edi
    OCall [xsi].Header::NeoHeader.SetWidth, ebx, edi
  .elseif ebx >= NSP_COLUMN
    mov edi, [xsi].View.top
    OCall xsi.CellAt, sdX, edi, addr Cell, TRUE
    mov ecx, Cell.x
    .if eax != FALSE && ecx != [xsi].dCol
      OCall xsi.SelectLines, TRUE, [xsi].dHeadStart, Cell.x
      mov ebx, [xsi].dTopRow
      add ebx, [xsi].dTopFix
      OCall xsi.ShowCell, ebx, Cell.x
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PartPress
; Purpose:    A cell, a letter, a number or a line is pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position, client coordinates.
;             Arg3: Y position.
; Return:     Nothing.

Method NeoSheet.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2z [xsi].dHeadPart
  .if dPart < NSP_HEAD
    ACall xsi.PartPress, dPart, sdX, sdY
    ExitMethod
  .endif
  m2m [xsi].dHeadPart, dPart, eax
  m2m [xsi].sdHeadDragX, sdX, eax
  mov ebx, dPart
  mov edi, ebx
  and edi, NSP_KIND
  and ebx, not NSP_KIND                                 ;Column or row
  .if dPart >= NSP_ROW
    OCall xsi.GetModifiers
    .if !(eax & NVK_SHIFT)
      mov [xsi].dHeadStart, ebx
    .else
      m2m [xsi].dHeadStart, [xsi].dMark, eax
    .endif
    OCall xsi.SelectLines, FALSE, [xsi].dHeadStart, ebx
  .elseif edi == NSP_COLUMN
    OCall xsi.GetModifiers
    .if !(eax & NVK_SHIFT)
      mov [xsi].dHeadStart, ebx
    .else
      m2m [xsi].dHeadStart, [xsi].dMarkCol, eax
    .endif
    OCall xsi.SelectLines, TRUE, [xsi].dHeadStart, ebx
  .elseif edi == NSP_LINE
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      OCall xsi.FitColumn, ebx, FALSE
      m2z [xsi].dHeadPart
    .else
      OCall [xsi].Header::NeoHeader.GetItem, ebx
      m2m [xsi].sdHeadWidth, [xax].NEO_HEADER_ITEM.sdWidth, ecx
    .endif
  .else
    OCall xsi.SelectAll, LVIS_SELECTED, LVIS_SELECTED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PartRelease
; Purpose:    A part is released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still there.
; Return:     Nothing.

Method NeoSheet.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  m2z [xsi].dHeadPart
  .if dPart < NSP_HEAD
    ACall xsi.PartRelease, dPart, dInside
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PasteCells
; Purpose:    Put copied cells with their formulas and formats into the sheet.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.PasteCells, uses xbx xdi xsi
  local Range:NEO_GRID_RANGE, pBlock:POINTER, pIndex:POINTER, dSize:DWORD, dCells:DWORD, pNew:POINTER
  local dRows:DWORD, dCols:DWORD, dRow:DWORD, dCol:DWORD, sdRows:SDWORD, sdCols:SDWORD, dFailed:DWORD

  SetObject xsi
  m2z pBlock
  invoke OpenClipboard, [xsi].hWnd
  .if eax != FALSE
    mov ebx, $32($invoke(RegisterClipboardFormat, offset szNeoSheetClip))
    mov xdi, $invoke(GetClipboardData, ebx)
    .if xdi != 0
      mov dSize, $32($invoke(GlobalSize, xdi))
      mov xbx, $invoke(GlobalLock, xdi)
      .if xbx != NULL
        MemAlloc dSize
        mov pBlock, xax
        .if xax != NULL
          invoke MemClone, pBlock, xbx, dSize
        .endif
        invoke GlobalUnlock, xdi
      .endif
    .endif
    invoke CloseClipboard
  .endif
  OCall xsi.GetRange, addr Range
  .if pBlock == NULL || eax == FALSE
    MemFree pBlock, MEM_SAFE_FREE
    ExitMethod
  .endif

  ;Places of the cells in the block
  mov xbx, pBlock
  m2m dRows, [xbx].NSH_BLOCK.dRows, eax
  m2m dCols, [xbx].NSH_BLOCK.dCols, ecx
  mul ecx
  mov dCells, eax
  shl eax, $Log2(sizeof(POINTER))
  mov dSize, eax
  MemAlloc dSize
  .if xax == NULL
    MemFree pBlock
    ExitMethod
  .endif
  mov pIndex, xax
  add xbx, sizeof(NSH_BLOCK)
  xor edi, edi
  .while edi < dCells
    mov xax, pIndex
    mov POINTER ptr [xax + sizeof(POINTER)*xdi], xbx
    mov eax, DWORD ptr [xbx + sizeof(DWORD)]
    lea xbx, [xbx + xax + 2*sizeof(DWORD)]
    inc edi
  .endw

  ;A range is filled if the block fits into it
  mov eax, Range.dBottom
  sub eax, Range.dTop
  inc eax
  xor edx, edx
  div dRows
  mov ebx, edx
  mov eax, Range.dRight
  sub eax, Range.dLeft
  inc eax
  xor edx, edx
  div dCols
  .if ebx != 0 || edx != 0
    mov eax, Range.dTop
    add eax, dRows
    dec eax
    mov Range.dBottom, eax
    mov eax, Range.dLeft
    add eax, dCols
    dec eax
    mov Range.dRight, eax
  .endif

  ;Cut cells would be lost if there is no space for them
  mov eax, Range.dBottom
  mov ecx, Range.dRight
  .if eax >= [xsi].dCount || ecx >= [xsi].Header.Items.dCount
    MemFree pIndex
    MemFree pBlock
    invoke MessageBeep, MB_OK
    ExitMethod
  .endif

  m2z dFailed
  OCall xsi.ClearUndo
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  m2m dRow, Range.dTop, eax
  .while TRUE
    mov eax, dRow
    .break .if eax > Range.dBottom
    .if eax >= [xsi].dCount
      inc dFailed
      .break
    .endif
    m2m dCol, Range.dLeft, eax
    .while TRUE
      mov eax, dCol
      .break .if eax > Range.dRight
      .if eax >= [xsi].Header.Items.dCount
        inc dFailed
        .break
      .endif
      sub eax, Range.dLeft
      xor edx, edx
      div dCols
      mov edi, edx
      mov eax, dRow
      sub eax, Range.dTop
      xor edx, edx
      div dRows
      mov ecx, edx                                      ;Row and column in the block
      mov eax, dRow
      sub eax, ecx
      mov xbx, pBlock
      sub eax, [xbx].NSH_BLOCK.dTop
      mov sdRows, eax
      mov eax, dCol
      sub eax, edi
      sub eax, [xbx].NSH_BLOCK.dLeft
      mov sdCols, eax
      .if [xbx].NSH_BLOCK.dCut != FALSE                 ;Moved cells keep their references
        m2z sdRows
        m2z sdCols
      .endif
      mov eax, ecx
      mul dCols
      add eax, edi
      mov xcx, pIndex
      mov xbx, POINTER ptr [xcx + sizeof(POINTER)*xax]
      OCall [xsi].Sheet::CalcSheet.MoveFormula, addr [xbx + 2*sizeof(DWORD)], sdRows, sdCols
      .if xax != NULL
        mov pNew, xax
        OCall xsi.ChangeCell, dRow, dCol, pNew
        .if eax == FALSE
          inc dFailed
        .endif
        invoke StrDispose, pNew
        OCall xsi.ChangeFormat, dRow, dCol, DWORD ptr [xbx]
      .endif
      inc dCol
    .endw
    inc dRow
  .endw
  mov xbx, pBlock
  .if [xbx].NSH_BLOCK.dCut != FALSE && dFailed == 0 && [xsi].dCutNumber != 0
    invoke GetClipboardSequenceNumber
    .if eax == [xsi].dCutNumber                         ;Cut from this sheet, first time
      m2z [xsi].dCutNumber
      OCall xsi.FollowCut, xbx, Range.dTop, Range.dLeft
    .endif
  .endif
  OCall [xsi].Sheet::CalcSheet.EndUpdate
  MemFree pIndex
  MemFree pBlock

  ;The changed cells are selected
  mov ecx, [xsi].dCount
  dec ecx
  uMin Range.dBottom, ecx, eax
  mov Range.dBottom, eax
  mov ecx, [xsi].Header.Items.dCount
  dec ecx
  uMin Range.dRight, ecx, eax
  mov Range.dRight, eax
  OCall xsi.SetCell, Range.dBottom, Range.dRight, FALSE
  OCall xsi.SetCell, Range.dTop, Range.dLeft, TRUE
  OCall xsi.Invalidate
  .if dFailed != 0
    invoke MessageBeep, MB_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PasteText
; Purpose:    Put the content of the clipboard into the cells.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.PasteText, uses xbx xsi
  SetObject xsi
  OCall xsi.IsReadOnlyAll
  .if eax != FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  mov ebx, $32($invoke(RegisterClipboardFormat, offset szNeoSheetClip))
  invoke IsClipboardFormatAvailable, ebx
  .if eax != FALSE
    OCall xsi.PasteCells
  .else
    ACall xsi.PasteText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PointCell
; Purpose:    Insert the name of a cell or a range into the formula in the text control.
; Arguments:  Arg1: X position, client coordinates.
;             Arg2: Y position.
;             Arg3: TRUE = first cell, FALSE = the mouse moves.
; Return:     eax = FALSE if there is no place for a name.

Method NeoSheet.PointCell, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, dStart:DWORD
  local cText[NSH_TEXT_MAX]:CHR, cName[2*CALC_NUM_LEN]:CHR, dFrom:DWORD, dTo:DWORD, Cell:POINT
  local dKey1:DWORD, dKey2:DWORD

  SetObject xsi
  .if [xsi].hEdit == 0 || [xsi].dTaking != FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov eax, dStart
  xor eax, TRUE
  mov ebx, eax
  OCall xsi.CellAt, sdX, sdY, addr Cell, ebx
  .if eax == FALSE
    ExitMethod
  .endif
  .if dStart != FALSE
    invoke GetWindowText, [xsi].hEdit, addr cText, NSH_TEXT_MAX
    .if cText[0] != '='
      xor eax, eax
      ExitMethod
    .endif
    invoke SendMessage, [xsi].hEdit, EM_GETSEL, addr dFrom, addr dTo
    mov eax, [xsi].dPointStart
    mov ecx, [xsi].dPointLen
    add eax, ecx
    .if ecx != 0 && eax == dFrom && eax == dTo
      m2m dFrom, [xsi].dPointStart, eax                 ;Another cell instead of the last one
    .else
      mov ebx, dFrom
      .while ebx != 0
        dec ebx
        movzx eax, cText[sizeof(CHR)*xbx]
        .break .if eax != ' '
      .endw
      .if eax != '=' && eax != '(' && eax != ',' && eax != ';' && eax != ':' && eax != '+' && \
          eax != '-' && eax != '*' && eax != '/' && eax != '^' && eax != '&' && eax != '<' && eax != '>'
        xor eax, eax
        ExitMethod
      .endif
      m2m [xsi].dPointStart, dFrom, eax
      mov eax, dTo
      sub eax, dFrom
      mov [xsi].dPointLen, eax
    .endif
    m2m [xsi].Point1.x, Cell.x, eax
    m2m [xsi].Point1.y, Cell.y, eax
  .else
    mov eax, Cell.x
    mov ecx, Cell.y
    .if eax == [xsi].Point2.x && ecx == [xsi].Point2.y
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  m2m [xsi].Point2.x, Cell.x, eax
  m2m [xsi].Point2.y, Cell.y, eax

  sMin [xsi].Point1.y, Cell.y, eax
  shl eax, CALC_COL_BITS
  sMin [xsi].Point1.x, Cell.x, ecx
  add eax, ecx
  mov dKey1, eax
  sMax [xsi].Point1.y, Cell.y, eax
  shl eax, CALC_COL_BITS
  sMax [xsi].Point1.x, Cell.x, ecx
  add eax, ecx
  mov dKey2, eax
  invoke CalcWriteRef, addr cName, dKey1, 0
  mov ecx, dKey2
  .if ecx != dKey1
    mov CHR ptr [xax], ':'
    add xax, sizeof(CHR)
    mov xbx, xax
    invoke CalcWriteRef, xbx, dKey2, 0
  .endif
  mov ebx, [xsi].dPointStart
  mov edi, ebx
  add edi, [xsi].dPointLen
  invoke SendMessage, [xsi].hEdit, EM_SETSEL, xbx, xdi
  invoke SendMessage, [xsi].hEdit, EM_REPLACESEL, TRUE, addr cName
  mov [xsi].dPointLen, $32($invoke(StrLength, addr cName))
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PutBlock
; Purpose:    Put a text with tabs and line ends into the cells, starting at the first selected one.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method NeoSheet.PutBlock, uses xsi, pBlock:PSTRING
  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  ACall xsi.PutBlock, pBlock
  OCall [xsi].Sheet::CalcSheet.EndUpdate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.PutCell
; Purpose:    Change a cell and keep the old text for Undo.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Text.
; Return:     eax = CALC_OK or CALC_ERR_xxx.

Method NeoSheet.PutCell, uses xbx xdi xsi, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local pStep:POINTER

  SetObject xsi
  OCall [xsi].Sheet::CalcSheet.GetSource, dRow, dColumn
  invoke StrComp, xax, pText
  .if eax == 0
    ExitMethod
  .endif
  ;The step is only kept if the text is possible
  OCall xsi.AddStep, NSS_CELL, dRow, dColumn
  mov pStep, xax
  OCall [xsi].Sheet::CalcSheet.SetCell, dRow, dColumn, pText
  mov ebx, eax
  .if ebx != CALC_OK && pStep != NULL
    mov xdi, pStep
    mov eax, [xdi].NEO_SHEET_STEP.dSize
    sub [xsi].dStepMem, eax
    mov xax, [xdi].NEO_SHEET_STEP.pPrev
    mov [xsi].pLastStep, xax
    mov [xsi].pCurStep, xax
    .if xax == NULL
      m2z [xsi].pFirstStep
    .else
      m2z [xax].NEO_SHEET_STEP.pNext
    .endif
    invoke NshFreeStep, xdi
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Redo
; Purpose:    Do the last undone action again.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.Redo, uses xbx xdi xsi
  local dOld:DWORD, dRow:DWORD, dPos:DWORD

  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.IsReadOnlyAll
  xor eax, TRUE
  mov xbx, [xsi].pFirstStep
  mov xcx, [xsi].pCurStep
  .if xcx != NULL
    mov xbx, [xcx].NEO_SHEET_STEP.pNext
  .endif
  .if xbx == NULL || eax == FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  m2m dOld, [xbx].NEO_SHEET_STEP.dAction, eax
  mov [xsi].dNewAction, TRUE
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  .while xbx != NULL
    mov eax, [xbx].NEO_SHEET_STEP.dAction
    .break .if eax != dOld
    OCall xsi.SwapStep, xbx, TRUE
    m2m dRow, [xbx].NEO_SHEET_STEP.dRow, eax
    m2m dPos, [xbx].NEO_SHEET_STEP.dColumn, eax
    .if [xbx].NEO_SHEET_STEP.dType != NSS_CELL
      m2z dPos
      .if [xbx].NEO_SHEET_STEP.dColumn != FALSE
        m2m dPos, dRow, eax
        m2m dRow, [xsi].dFocus, eax
      .endif
    .endif
    mov [xsi].pCurStep, xbx
    mov xbx, [xbx].NEO_SHEET_STEP.pNext
  .endw
  OCall [xsi].Sheet::CalcSheet.EndUpdate
  OCall xsi.Invalidate
  OCall xsi.SetCell, dRow, dPos, FALSE
  OCall [xsi].Sheet::CalcSheet.GetSource, [xsi].dFocus, [xsi].dCol
  mov xbx, xax
  OCall xsi.TellCell, NGDN_CHANGED, [xsi].dFocus, [xsi].dCol, xbx ;Last call, it can destroy the object
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Scrolled
; Purpose:    The view has moved. The header of the list stays hidden.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.Scrolled, uses xsi
  SetObject xsi
  .if [xsi].Header.hWnd != 0
    invoke ShowWindow, [xsi].Header.hWnd, SW_HIDE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.SelectLines
; Purpose:    Select whole rows or columns. The view does not move.
; Arguments:  Arg1: TRUE = columns.
;             Arg2: First one.
;             Arg3: Last one, the current cell is there.
; Return:     Nothing.

Method NeoSheet.SelectLines, uses xbx xdi xsi, dColumns:DWORD, dFirst:DWORD, dLast:DWORD
  SetObject xsi
  mov ebx, [xsi].dCount
  mov edi, [xsi].Header.Items.dCount
  .if ebx != 0 && edi != 0
    .if dColumns != FALSE
      dec ebx
      mov [xsi].dMark, ebx
      m2m [xsi].dMarkCol, dFirst, eax
      m2m [xsi].dCol, dLast, eax
      xor ebx, ebx
    .else
      dec edi
      mov [xsi].dMarkCol, edi
      m2m [xsi].dMark, dFirst, eax
      m2z [xsi].dCol
      mov ebx, dLast
    .endif
    .if ebx != [xsi].dFocus
      OCall xsi.ChangeState, ebx, LVIS_FOCUSED, LVIS_FOCUSED
    .endif
    OCall xsi.Invalidate
    OCall xsi.TellFocus
    OCall xsi.TellCell, NGDN_SELCHANGED, [xsi].dFocus, [xsi].dCol, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.SetCellText
; Purpose:    The texts belong to the CalcSheet.
; Arguments:  Arg1: Row.
;             Arg2: Column.
;             Arg3: -> Text.
; Return:     eax = FALSE.

Method NeoSheet.SetCellText,, dIndex:DWORD, dSub:DWORD, pText:PSTRING
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.SetFixed
; Purpose:    Keep the first rows and columns visible.
; Arguments:  Arg1: Rows.
;             Arg2: Columns.
; Return:     Nothing.

Method NeoSheet.SetFixed, uses xsi, dRows:DWORD, dCols:DWORD
  SetObject xsi
  m2m [xsi].dFixRows, dRows, eax
  m2m [xsi].dFixCols, dCols, eax
  m2z [xsi].dTopRow
  m2z [xsi].sdLeft
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.SetSize
; Purpose:    Change the number of rows and columns. Cells outside stay in the CalcSheet.
; Arguments:  Arg1: Rows.
;             Arg2: Columns.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.SetSize, uses xbx xdi xsi, dRows:DWORD, dCols:DWORD
  local Column:LVCOLUMN, cName[8]:CHR

  SetObject xsi
  .if dRows == 0 || dRows > CALC_ROWS || dCols == 0 || dCols > NSH_COL_LIMIT
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.EndEdit, FALSE
  mov ebx, dRows
  .if ebx != [xsi].dCount
    OCall xsi.OnSetCount, ebx, LVSICF_NOSCROLL
  .endif
  invoke MemZero, addr Column, sizeof(LVCOLUMN)
  mov Column.mask_, LVCF_TEXT or LVCF_WIDTH
  mov Column.cx_, $32($OCall(xsi.Scale, NSH_COL_WIDTH))
  lea xax, cName
  mov Column.pszText, xax
  .while TRUE
    mov ebx, [xsi].Header.Items.dCount
    .break .if ebx >= dCols
    invoke NshName, addr cName, ebx
    OCall xsi.OnInsertColumn, ebx, addr Column
    .break .if eax == -1
  .endw
  .while TRUE
    mov ebx, [xsi].Header.Items.dCount
    .break .if ebx <= dCols
    dec ebx
    OCall xsi.OnDeleteColumn, ebx, 0
    .break .if eax == FALSE
  .endw
  .if [xsi].dFocus == -1
    OCall xsi.ChangeState, 0, LVIS_FOCUSED, LVIS_FOCUSED
    m2z [xsi].dMark
  .endif
  OCall xsi.Changed
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ShiftLines
; Purpose:    Move the widths of the columns.
; Arguments:  Arg1: First column.
;             Arg2: > 0: inserted, < 0: deleted.
; Return:     Nothing.

Method NeoSheet.ShiftLines, uses xbx xdi xsi, dFirst:DWORD, sdNumber:SDWORD
  local sdDefault:SDWORD, dCols:DWORD

  SetObject xsi
  mov sdDefault, $32($OCall(xsi.Scale, NSH_COL_WIDTH))
  m2m dCols, [xsi].Header.Items.dCount, eax
  .if sdNumber > 0
    mov ebx, dCols
    .while ebx > dFirst
      dec ebx
      mov edi, ebx
      sub edi, sdNumber
      .if SDWORD ptr edi >= dFirst
        OCall [xsi].Header::NeoHeader.GetItem, edi
        mov edi, [xax].NEO_HEADER_ITEM.sdWidth
      .else
        mov edi, sdDefault
      .endif
      OCall [xsi].Header::NeoHeader.SetWidth, ebx, edi
    .endw
  .else
    mov ebx, dFirst
    .while ebx < dCols
      mov edi, ebx
      sub edi, sdNumber
      .if edi < dCols
        OCall [xsi].Header::NeoHeader.GetItem, edi
        mov edi, [xax].NEO_HEADER_ITEM.sdWidth
      .else
        mov edi, sdDefault
      .endif
      OCall [xsi].Header::NeoHeader.SetWidth, ebx, edi
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ShowCell
; Purpose:    Scroll until a cell is visible.
; Arguments:  Arg1: Row.
;             Arg2: Column.
; Return:     Nothing.

Method NeoSheet.ShowCell, uses xbx xsi, dRow:DWORD, dPos:DWORD
  SetObject xsi
  OCall xsi.Update
  mov eax, dPos
  .if eax < [xsi].dLeftFix
    OCall xsi.ShowRow, dRow
  .else
    ACall xsi.ShowCell, dRow, dPos
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.ShowRow
; Purpose:    Scroll until a row is completely visible.
; Arguments:  Arg1: Row.
; Return:     Nothing.

Method NeoSheet.ShowRow, uses xsi, dRow:DWORD
  SetObject xsi
  OCall xsi.Update
  mov eax, dRow
  .if eax >= [xsi].dTopFix                              ;The fixed rows are always visible
    sub eax, [xsi].dTopFix
    ACall xsi.ShowRow, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSheet.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSheetClass, $MethodAddr(NeoSheet.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.StoreAll
; Purpose:    Save the sheet.
; Arguments:  Arg1: -> Stream.
; Return:     Nothing.

Method NeoSheet.StoreAll, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local sdScale:SDWORD

  SetObject xsi
  mov xdi, pStream
  OCall xdi::Stream.BinWrite32, NSH_MAGIC
  OCall xdi::Stream.BinWrite32, [xsi].dCount
  OCall xdi::Stream.BinWrite32, [xsi].Header.Items.dCount
  OCall xdi::Stream.BinWrite32, [xsi].dFixRows
  OCall xdi::Stream.BinWrite32, [xsi].dFixCols
  mov sdScale, $32($OCall(xsi.Scale, 960))
  xor ebx, ebx
  .while ebx < [xsi].Header.Items.dCount                ;Widths in 1/10 pixel at 96 DPI
    OCall [xsi].Header::NeoHeader.GetItem, ebx
    invoke MulDiv, [xax].NEO_HEADER_ITEM.sdWidth, 9600, sdScale
    OCall xdi::Stream.BinWrite32, eax
    inc ebx
  .endw
  OCall [xsi].Sheet::CalcSheet.Store, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.SwapStep
; Purpose:    Undo a step or do it again.
; Arguments:  Arg1: -> NEO_SHEET_STEP.
;             Arg2: TRUE = again.
; Return:     Nothing.

Method NeoSheet.SwapStep, uses xbx xdi xsi, pStep:POINTER, dRedo:DWORD
  local pOld:PSTRING, dOldFormat:DWORD, sdNumber:SDWORD

  SetObject xsi
  mov xbx, pStep
  assume xbx:ptr NEO_SHEET_STEP
  mov eax, [xbx].dType
  .if eax == NSS_CELL
    OCall [xsi].Sheet::CalcSheet.GetFormat, [xbx].dRow, [xbx].dColumn
    mov dOldFormat, eax
    OCall [xsi].Sheet::CalcSheet.GetSource, [xbx].dRow, [xbx].dColumn
    mov xdi, xax
    m2z pOld
    .if CHR ptr [xdi] != 0
      mov pOld, $invoke(StrNew, xdi)
    .endif
    OCall [xsi].Sheet::CalcSheet.SetCell, [xbx].dRow, [xbx].dColumn, [xbx].pText
    OCall [xsi].Sheet::CalcSheet.SetFormat, [xbx].dRow, [xbx].dColumn, [xbx].dFormat
    .if [xbx].pText != NULL
      invoke StrDispose, [xbx].pText
    .endif
    m2m [xbx].pText, pOld, xax
    m2m [xbx].dFormat, dOldFormat, eax
  .else
    m2m sdNumber, [xbx].dFormat, eax
    .if (dRedo == FALSE && [xbx].dType == NSS_INSERT) || (dRedo != FALSE && [xbx].dType == NSS_DELETE)
      neg sdNumber
    .endif
    .if [xbx].dType == NSS_INSERT || dRedo != FALSE
      .if [xbx].dColumn == FALSE
        .if sdNumber < 0
          mov edi, [xbx].dFormat
          OCall [xsi].Sheet::CalcSheet.DeleteRows, [xbx].dRow, edi
        .else
          OCall [xsi].Sheet::CalcSheet.InsertRows, [xbx].dRow, [xbx].dFormat
        .endif
      .else
        .if sdNumber < 0
          mov edi, [xbx].dFormat
          OCall [xsi].Sheet::CalcSheet.DeleteCols, [xbx].dRow, edi
        .else
          OCall [xsi].Sheet::CalcSheet.InsertCols, [xbx].dRow, [xbx].dFormat
        .endif
        OCall xsi.ShiftLines, [xbx].dRow, sdNumber
      .endif
      .if [xbx].dType == NSS_INSERT                     ;The sheet has become larger
        mov edi, [xsi].dCount
        mov eax, [xsi].Header.Items.dCount
        .if [xbx].dColumn == FALSE
          add edi, sdNumber
        .else
          add eax, sdNumber
        .endif
        mov sdNumber, eax
        OCall xsi.SetSize, edi, sdNumber
      .endif
    .elseif [xbx].pImage != NULL
      mov xdi, [xbx].pImage
      m2z [xdi].$Obj(MemoryStream).dPosition
      OCall xsi.LoadAll, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.TakeEdit
; Purpose:    Store the text of the text control and close it.
; Arguments:  None.
; Return:     eax = FALSE if the text is refused, the text control stays open then.

Method NeoSheet.TakeEdit, uses xbx xdi xsi
  local cText[NSH_TEXT_MAX]:CHR

  SetObject xsi
  .if [xsi].hEdit == 0 || [xsi].dEditing != FALSE
    mov eax, TRUE
    ExitMethod
  .endif
  .if [xsi].dTaking != FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov edi, TRUE
  mov eax, [xsi].dEditItem
  .if eax < [xsi].dCount
    mov xbx, [xsi].hWnd
    mov [xsi].dTaking, TRUE                             ;A message of the parent takes the focus away
    m2z [xsi].dCloseEdit
    mov [xsi].dErrorPos, -1
    invoke GetWindowText, [xsi].hEdit, addr cText, NSH_TEXT_MAX
    OCall xsi.ClearUndo
    mov edi, $32($OCall(xsi.ChangeCell, [xsi].dEditItem, [xsi].dEditCol, addr cText))
    invoke IsWindow, xbx
    .if eax == FALSE
      mov eax, TRUE
      ExitMethod
    .endif
    m2z [xsi].dTaking
    .if edi == FALSE
      invoke MessageBeep, MB_OK
      mov edi, [xsi].dCloseEdit                         ;The parent removed the row, for example
    .endif
  .endif
  .if edi != FALSE
    OCall xsi.EndEdit, FALSE
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.TakeStyle
; Purpose:    Take over the window style.
; Arguments:  Arg1: Window style.
; Return:     Nothing.

Method NeoSheet.TakeStyle, uses xsi, dNewStyle:DWORD
  SetObject xsi
  mov eax, dNewStyle
  and eax, not NGDS_APPEND
  or eax, LVS_OWNERDATA                                 ;The rows have no own texts
  ACall xsi.TakeStyle, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.Undo
; Purpose:    Take back the last action.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoSheet.Undo, uses xbx xdi xsi
  local dOld:DWORD, dRow:DWORD, dPos:DWORD

  SetObject xsi
  OCall xsi.EndEdit, FALSE
  xor ebx, ebx
  OCall xsi.IsReadOnlyAll
  xor eax, TRUE
  mov xbx, [xsi].pCurStep
  .if xbx == NULL || eax == FALSE
    invoke MessageBeep, MB_OK
    xor eax, eax
    ExitMethod
  .endif
  m2m dOld, [xbx].NEO_SHEET_STEP.dAction, eax
  mov [xsi].dNewAction, TRUE
  OCall [xsi].Sheet::CalcSheet.BeginUpdate
  .while xbx != NULL
    mov eax, [xbx].NEO_SHEET_STEP.dAction
    .break .if eax != dOld
    OCall xsi.SwapStep, xbx, FALSE
    m2m dRow, [xbx].NEO_SHEET_STEP.dRow, eax
    m2m dPos, [xbx].NEO_SHEET_STEP.dColumn, eax
    .if [xbx].NEO_SHEET_STEP.dType != NSS_CELL
      m2z dPos
      .if [xbx].NEO_SHEET_STEP.dColumn != FALSE
        m2m dPos, dRow, eax
        m2m dRow, [xsi].dFocus, eax
      .endif
    .endif
    mov xbx, [xbx].NEO_SHEET_STEP.pPrev
    mov [xsi].pCurStep, xbx
  .endw
  OCall [xsi].Sheet::CalcSheet.EndUpdate
  OCall xsi.Invalidate
  OCall xsi.SetCell, dRow, dPos, FALSE
  OCall [xsi].Sheet::CalcSheet.GetSource, [xsi].dFocus, [xsi].dCol
  mov xbx, xax
  OCall xsi.TellCell, NGDN_CHANGED, [xsi].dFocus, [xsi].dCol, xbx ;Last call, it can destroy the object
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSheet.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSheet.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSheetID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
