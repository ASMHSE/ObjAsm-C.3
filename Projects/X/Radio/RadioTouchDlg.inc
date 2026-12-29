; ==================================================================================================
; Title:      RadioTouchDlg.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio: the dialogs in the touch mode.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The dialogs come from the same templates as in the normal mode. Then DlgTouch gives their
;               controls other places, fonts and sizes. Each dialog has a table of DLG_CTL for it. In the
;               normal mode DlgTouch does nothing.
;             - The dialogs use the scale of the main window, dTouchDpi. It gets smaller on a low monitor.
;               A dialog that is not higher than 600 units always fits there.
;             - F9 closes the open dialogs and opens them again in the other mode, see DlgsAway. The modal
;               ones do not receive F9.
; ==================================================================================================


;Kinds of controls
TK_NONE           equ   0
TK_EDIT           equ   1
TK_SLIDER         equ   2
TK_LIST           equ   3
TK_COMBO          equ   4
TK_HIDE           equ   5
TK_STEP           equ   6                               ;Buttons minus and plus. They and the texts
TK_TEXT           equ   7                               ;  exist only in this mode

DLG_CTL struct
  wID             WORD      ?                           ;0 = end, then wWidth and wHeight are the client area
  wLeft           WORD      ?                           ;96 DPI
  wTop            WORD      ?
  wWidth          WORD      ?
  wHeight         WORD      ?
  bFont           BYTE      ?                           ;TF_xxx
  bKind           BYTE      ?                           ;TK_xxx
DLG_CTL ends

DLG_FRAME struct                                        ;Dialog that is opened again
  dOpen           DWORD     ?
  dRow            DWORD     ?                           ;Selected row
  Rct             RECT      <>                          ;Wanted place
  Now             POINT     <>                          ;Place after MoveWindowVisible
DLG_FRAME ends

.const
AdrTouch          DLG_CTL {IDC_ADR_LABEL,        16,  12, 528,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_ADR_TEXT,         16,  38, 528,  48, TF_17, TK_EDIT}
                  DLG_CTL {IDOK,                228, 104, 154,  56, TF_18B, TK_NONE}
                  DLG_CTL {IDCANCEL,            390, 104, 154,  56, TF_16, TK_NONE}
                  DLG_CTL {0,                     0,   0, 560, 176, TF_14, TK_NONE}

EqTouch           DLG_CTL {IDC_EQ_ON,            16,  12, 186,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_EQ_LABEL,        206,  26,  58,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_EQ_PRESET,       268,  12, 206, 484, TF_17, TK_COMBO}
                  DLG_CTL {IDC_EQ_RESET,        482,  12, 134,  48, TF_16, TK_NONE}
EQ_N = 0
repeat EQ_BANDS
                  DLG_CTL {IDC_EQ_VALUE + EQ_N,  16 + 60*EQ_N,  72, 60,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_EQ_SLIDER + EQ_N, 16 + 60*EQ_N,  96, 60, 300, TF_14, TK_SLIDER}
                  DLG_CTL {IDC_EQ_FREQ + EQ_N,   16 + 60*EQ_N, 398, 60,  22, TF_15, TK_NONE}
EQ_N = EQ_N + 1
endm
                  DLG_CTL {IDC_EQ_STATUS,        16, 432, 470,  66, TF_15, TK_NONE}
                  DLG_CTL {IDCANCEL,            494, 440, 122,  48, TF_16, TK_NONE}
                  DLG_CTL {0,                     0,   0, 632, 504, TF_14, TK_NONE}

OutTouch          DLG_CTL {IDC_OUT_LBL_LIST,     16,  12, 608,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_OUT_LIST,         16,  38, 608, 240, TF_16, TK_LIST}
                  DLG_CTL {IDC_OUT_LBL_VOLUME,   16, 300, 206,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_OUT_VOLUME,      226, 286, 338,  48, TF_14, TK_SLIDER}
                  DLG_CTL {IDC_OUT_PERCENT,     568, 298,  56,  24, TF_17, TK_NONE}
                  DLG_CTL {IDC_OUT_HINT,         16, 340, 608,  58, TF_14, TK_NONE}
                  DLG_CTL {IDC_OUT_SEARCH,       16, 405, 460,  42, TF_15, TK_NONE}
                  DLG_CTL {IDC_OUT_AGAIN,       484, 402, 140,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_OUT_LBL_ADDRESS,  16, 472, 210,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_OUT_ADDRESS,     230, 458, 170,  48, TF_17, TK_EDIT}
                  DLG_CTL {IDC_OUT_ADD,         408, 458,  90,  48, TF_16, TK_NONE}
                  DLG_CTL {IDCANCEL,            502, 522, 122,  48, TF_16, TK_NONE}
                  DLG_CTL {0,                     0,   0, 640, 582, TF_14, TK_NONE}

SongTouch         DLG_CTL {IDC_SONG_TEXT,        16,  12, 832,  22, TF_15, TK_NONE}
                  DLG_CTL {IDC_SONG_LIST,        16,  38, 832, 446, TF_16, TK_LIST}
                  DLG_CTL {IDC_SONG_COPY,        16, 496, 122,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_SONG_SEARCH,     146, 496, 170,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_SONG_CLEAR,      324, 496, 122,  48, TF_16, TK_NONE}
                  DLG_CTL {IDCANCEL,            726, 496, 122,  48, TF_16, TK_NONE}
                  DLG_CTL {0,                     0,   0, 864, 560, TF_14, TK_NONE}

TimerTouch        DLG_CTL {IDC_TMR_AFTER,        16,  12, 136,  48, TF_17, TK_NONE}
                  DLG_CTL {IDC_TMR_STEP,        156,  12,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_HOURS,       208,  12,  60,  48, TF_17, TK_EDIT}
                  DLG_CTL {IDC_TMR_STEP + 1,    272,  12,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_LBL_H,       326,  25,  36,  24, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_STEP + 2,    366,  12,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_MINUTES,     418,  12,  60,  48, TF_17, TK_EDIT}
                  DLG_CTL {IDC_TMR_STEP + 3,    482,  12,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_LBL_M,       536,  25,  40,  24, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_SPIN_H,        0,   0,   0,   0, TF_14, TK_HIDE}
                  DLG_CTL {IDC_TMR_SPIN_M,        0,   0,   0,   0, TF_14, TK_HIDE}
                  DLG_CTL {IDC_TMR_15,          156,  68,  98,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_30,          262,  68,  98,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_60,          368,  68,  98,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_90,          474,  68,  98,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_AT,           16, 124, 136,  48, TF_17, TK_NONE}
                  DLG_CTL {IDC_TMR_STEP + 4,    156, 124,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_STEP + 5,    208, 124,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_TEXT_H,      262, 137,  34,  24, TF_16, TK_TEXT}
                  DLG_CTL {IDC_TMR_TIME,        300, 124, 126,  48, TF_17, TK_NONE}
                  DLG_CTL {IDC_TMR_STEP + 6,    430, 124,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_STEP + 7,    482, 124,  48,  48, TF_14, TK_STEP}
                  DLG_CTL {IDC_TMR_TEXT_M,      536, 137,  40,  24, TF_16, TK_TEXT}
                  DLG_CTL {IDC_TMR_CLOSE,        16, 180, 556,  48, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_RESULT,       16, 236, 556,  24, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_STATE,        16, 262, 556,  24, TF_16, TK_NONE}
                  DLG_CTL {IDC_TMR_NOTE,         16, 294, 556,  60, TF_14, TK_NONE}
                  DLG_CTL {IDOK,                174, 370, 130,  56, TF_18B, TK_NONE}
                  DLG_CTL {IDC_TMR_CANCEL,      312, 370, 130,  56, TF_16, TK_NONE}
                  DLG_CTL {IDCANCEL,            450, 370, 122,  56, TF_16, TK_NONE}
                  DLG_CTL {0,                     0,   0, 588, 442, TF_14, TK_NONE}

AboutTouch        DLG_CTL {IDOK,                 16,  12, 132,  56, TF_18B, TK_NONE}
                  DLG_CTL {0,                     0,   0, 164,  80, TF_14, TK_NONE}  ;The distances for Fit

align @WordSize
DlgTables         POINTER AdrTouch, EqTouch, OutTouch, SongTouch, TimerTouch, AboutTouch  ;DT_xxx

.data
align 4
EqFrame           DLG_FRAME {}
OutFrame          DLG_FRAME {}
SongFrame         DLG_FRAME {}

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  BarSpace
; Purpose:    Return the width of the vertical scroll bar of a list in a dialog.
; Arguments:  Arg1: DPI of the dialog.
; Return:     eax = Pixels.

BarSpace proc dDpi:DWORD
  .if dTouchDpi != 0
    invoke TouchPix, BAR_WIDTH
  .else
    invoke DpiGetSystemMetric, SM_CXVSCROLL, dDpi
  .endif
  ret
BarSpace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgStep
; Purpose:    A button minus or plus of the stop timer was pressed or is still held. Hours and minutes
;             begin again at the end, like the small arrows of the normal mode.
; Arguments:  Arg1: Button HANDLE.
; Return:     eax = TRUE: there may be another step.

DlgStep proc uses xbx xdi xsi hButton:HWND
  local hCtl:HWND, STime:SYSTEMTIME, Note:NMHDR

  mov xbx, $invoke(GetParent, hButton)
  invoke GetDlgCtrlID, hButton
  sub eax, IDC_TMR_STEP
  mov esi, eax                                          ;Bit 0 = plus, 1 = minutes, 2 = time of day
  mov ecx, IDC_TMR_TIME
  .if !(esi & 4)
    mov ecx, IDC_TMR_SPIN_H
    .if esi & 2
      mov ecx, IDC_TMR_SPIN_M
    .endif
  .endif
  mov edi, ecx
  mov hCtl, $invoke(GetDlgItem, xbx, edi)
  .if esi & 4
    invoke SendMessage, hCtl, DTM_GETSYSTEMTIME, 0, addr STime
    movzx eax, STime.wHour
    .if esi & 2
      movzx eax, STime.wMinute
    .endif
  .else
    invoke SendMessage, hCtl, UDM_GETPOS32, 0, 0
  .endif
  mov ecx, 23
  .if esi & 2
    mov ecx, 59
  .endif
  .if esi & 1
    inc eax
    .if SDWORD ptr eax > ecx
      xor eax, eax
    .endif
  .else
    dec eax
    .if SDWORD ptr eax < 0
      mov eax, ecx
    .endif
  .endif
  mov edi, eax
  .if esi & 4
    .if esi & 2
      mov STime.wMinute, di
    .else
      mov STime.wHour, di
    .endif
    invoke SendMessage, hCtl, DTM_SETSYSTEMTIME, GDT_VALID, addr STime
    m2m Note.hwndFrom, hCtl, xax                        ;Windows only tells what the user does there
    mov Note.idFrom, IDC_TMR_TIME
    mov Note.code, DTN_DATETIMECHANGE
    invoke SendMessage, xbx, WM_NOTIFY, IDC_TMR_TIME, addr Note
  .else
    invoke SendMessage, hCtl, UDM_SETPOS32, 0, xdi      ;The edit control tells it to the dialog
  .endif
  mov eax, TRUE
  ret
DlgStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgTouchProc
; Purpose:    Subclass procedure of the dialogs in the touch mode.
; Arguments:  See SUBCLASSPROC. dData = DT_xxx.
; Return:     xax = Depends on the message.

DlgTouchProc proc uses xbx xdi hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  local Rct:RECT

  mov xbx, lParam
  .if uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset DlgTouchProc, uID
  .elseif uMsg == WM_DRAWITEM                           ;Preset of the equalizer
    invoke ComboDraw, xbx
    mov eax, TRUE
    ret
  .elseif uMsg == WM_NOTIFY && [xbx].NMHDR.code == NM_CUSTOMDRAW && \
          [xbx].NMHDR.idFrom >= IDC_TMR_STEP && [xbx].NMHDR.idFrom < IDC_TMR_TEXT_H
    mov edi, SD_MINUS
    .if [xbx].NMHDR.idFrom & 1
      mov edi, SD_PLUS
    .endif
    invoke SoundDraw, hWnd, xbx, edi
    .if eax != FALSE
      mov eax, CDRF_SKIPDEFAULT
    .endif
    ret
  .elseif uMsg == WM_APP_LAYOUT                         ;New DPI or fonts. The dialog does the rest
    invoke DlgTouch, hWnd, DWORD ptr dData
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    invoke GetWindowRect, hWnd, addr Rct
    invoke MoveWindowVisible, hWnd, Rct.left, Rct.top
    invoke RedrawWindow, hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
    xor eax, eax
    ret
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
DlgTouchProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgLayoutProc
; Purpose:    The fonts are new: tell it to an open dialog. Callback of EnumThreadWindows.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE: continue.

DlgLayoutProc proc hWnd:HWND, lParam:LPARAM
  local xData:DWORD_PTR

  invoke GetWindowSubclass, hWnd, offset DlgTouchProc, 1, addr xData
  .if eax != FALSE
    invoke SendMessage, hWnd, WM_APP_LAYOUT, 0, 0
  .endif
  mov eax, TRUE
  ret
DlgLayoutProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgMake
; Purpose:    Create a control that exists only in the touch mode. The language follows, see AppTrDialog.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: TK_STEP or TK_TEXT.
; Return:     xax = Control HANDLE.

DlgMake proc uses xbx xdi hDlg:HWND, dID:DWORD, dKind:DWORD
  mov edi, dID
  .if dKind == TK_STEP
    mov xbx, $invoke(CreateWindowEx, 0, $OfsCStr("Button"), NULL, WS_CHILD or WS_VISIBLE, 0, 0, 0, 0, hDlg, xdi, \
                                     hInstance, NULL)
    invoke SetWindowSubclass, xbx, offset VolumeProc, 1, NULL
    invoke TouchFeedback, xbx, TRUE
  .else
    lea xcx, $OfsCStr("h")
    .if edi == IDC_TMR_TEXT_M
      lea xcx, $OfsCStr("min")
    .endif
    mov xbx, xcx
    mov xbx, $invoke(CreateWindowEx, 0, $OfsCStr("Static"), xbx, WS_CHILD or WS_VISIBLE, 0, 0, 0, 0, hDlg, xdi, \
                                     hInstance, NULL)
  .endif
  mov xax, xbx
  ret
DlgMake endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgTouch
; Purpose:    Give a dialog the layout of the touch mode. In the normal mode it does nothing.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: DT_xxx.
; Return:     Nothing.

DlgTouch proc uses xbx xdi xsi hDlg:HWND, dDialog:DWORD
  local Pos[4]:DWORD, Wnd:RECT, Rct:RECT, dKind:DWORD, dValue:DWORD, hFont:HFONT

  .if dTouchDpi == 0
    ret
  .endif
  mov eax, dDialog
  lea xcx, DlgTables
  mov xbx, [xcx + sizeof(POINTER)*xax]
  assume xbx:ptr DLG_CTL
  .while TRUE
    xor esi, esi
    .while esi < 4
      movzx eax, WORD ptr [xbx + 2*xsi].wLeft
      invoke TouchPix, eax
      mov Pos[4*xsi], eax
      inc esi
    .endw
    .break .if [xbx].wID == 0
    movzx esi, [xbx].wID
    movzx eax, [xbx].bKind
    mov dKind, eax
    movzx eax, [xbx].bFont
    lea xcx, hTouchFonts
    mov xax, [xcx + sizeof(HFONT)*xax]
    mov hFont, xax
    mov xdi, $invoke(GetDlgItem, hDlg, esi)
    .if xdi == 0
      mov xdi, $invoke(DlgMake, hDlg, esi, dKind)
    .endif
    .if dKind == TK_HIDE
      invoke ShowWindow, xdi, SW_HIDE
    .else
      .if dKind == TK_EDIT
        invoke SetWindowSubclass, xdi, offset NameProc, 1, TRUE
      .elseif dKind == TK_SLIDER
        invoke SetWindowSubclass, xdi, offset SliderProc, 1, 0
        invoke TouchFeedback, xdi, TRUE
      .elseif dKind == TK_COMBO
        invoke GetWindowLong, xdi, GWL_STYLE
        .if !(eax & CBS_OWNERDRAWFIXED)
          mov xdi, $invoke(ComboAgain, xdi, TRUE)
          invoke SendMessage, xdi, CB_SETMINVISIBLE, EQ_CUSTOM + 1, 0  ;All presets
        .endif
      .elseif dKind == TK_LIST
        mov dValue, BAR_OUT
        .if esi == IDC_SONG_LIST
          mov dValue, BAR_SONGS
        .endif
        invoke BarAttach, xdi, dValue
        mov dValue, $32($invoke(TouchPix, TOUCH_ROW))
        invoke TouchRows, xdi, dValue
      .endif
      invoke SendMessage, xdi, WM_SETFONT, hFont, FALSE
      .if dKind == TK_COMBO
        mov dValue, $32($invoke(TouchPix, TOUCH_FIELD))
        invoke SendMessage, xdi, CB_SETITEMHEIGHT, 0, dValue
        invoke SendMessage, xdi, CB_SETITEMHEIGHT, -1, dValue
        invoke GetWindowRect, xdi, addr Rct             ;It adds its border
        mov eax, dValue
        add eax, eax
        sub eax, Rct.bottom
        add eax, Rct.top
        mov dValue, eax
        invoke SendMessage, xdi, CB_SETITEMHEIGHT, -1, dValue
      .endif
      invoke SetWindowPos, xdi, 0, Pos[0], Pos[4], Pos[8], Pos[12], \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_FRAMECHANGED
      .if esi == IDC_TMR_TIME                           ;Its small arrows
        invoke FindWindowEx, xdi, 0, $OfsCStr("msctls_updown32"), NULL
        invoke ShowWindow, xax, SW_HIDE
      .endif
    .endif
    add xbx, sizeof(DLG_CTL)
  .endw
  assume xbx:NOTHING

  invoke GetWindowRect, hDlg, addr Wnd
  invoke GetClientRect, hDlg, addr Rct
  mov eax, Wnd.right
  sub eax, Wnd.left
  sub eax, Rct.right
  add Pos[8], eax
  mov eax, Wnd.bottom
  sub eax, Wnd.top
  sub eax, Rct.bottom
  add Pos[12], eax
  invoke SetWindowPos, hDlg, 0, 0, 0, Pos[8], Pos[12], SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  mov edi, dDialog
  invoke SetWindowSubclass, hDlg, offset DlgTouchProc, 1, xdi
  ret
DlgTouch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgAway
; Purpose:    Remember place and selected row of an open dialog. If DlgBack had to move it and the user has
;             not moved it since, the wanted place stays.
; Arguments:  Arg1: -> DLG_FRAME.
;             Arg2: Dialog HANDLE, 0 = not open.
;             Arg3: ListView HANDLE or 0.
; Return:     eax = TRUE if it is open.

DlgAway proc uses xbx pFrame:POINTER, hDlg:HWND, hList:HWND
  local Rct:RECT

  mov xbx, pFrame
  xor eax, eax
  .if hDlg != 0
    mov [xbx].DLG_FRAME.dRow, $32($invoke(SendMessage, hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
    invoke GetWindowRect, hDlg, addr Rct
    mov eax, Rct.left
    mov ecx, Rct.top
    .if eax != [xbx].DLG_FRAME.Now.x || ecx != [xbx].DLG_FRAME.Now.y
      mov [xbx].DLG_FRAME.Rct.left, eax
      mov [xbx].DLG_FRAME.Rct.top, ecx
    .endif
    mov eax, TRUE
  .endif
  mov [xbx].DLG_FRAME.dOpen, eax
  ret
DlgAway endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DlgBack
; Purpose:    Restore place and selected row.
; Arguments:  Arg1: -> DLG_FRAME.
;             Arg2: Dialog HANDLE.
;             Arg3: ListView HANDLE or 0.
; Return:     Nothing.

DlgBack proc uses xbx pFrame:POINTER, hDlg:HWND, hList:HWND
  local Rct:RECT

  mov xbx, pFrame
  invoke MoveWindowVisible, hDlg, [xbx].DLG_FRAME.Rct.left, [xbx].DLG_FRAME.Rct.top
  invoke GetWindowRect, hDlg, addr Rct
  m2m [xbx].DLG_FRAME.Now.x, Rct.left, eax
  m2m [xbx].DLG_FRAME.Now.y, Rct.top, eax
  .if hList != 0 && [xbx].DLG_FRAME.dRow != -1
    invoke SelectItem, hList, [xbx].DLG_FRAME.dRow
  .endif
  ret
DlgBack endp

; --------------------------------------------------------------------------------------------------
; Methods:    Application.DlgsAway, DlgsBack
; Purpose:    Close the open dialogs before a change of the language or the mode, and open them again
;             at the same place.
; Arguments:  None.
; Return:     Nothing.

Method Application.DlgsAway, uses xsi
  SetObject xsi
  invoke DlgAway, offset EqFrame, [xsi].Equalizer.hWnd, 0
  .if eax != FALSE
    OCall [xsi].Equalizer::RadioEqualizer.DestroyDialog, 0
  .endif
  invoke DlgAway, offset OutFrame, [xsi].OutputDlg.hWnd, [xsi].OutputDlg.hList
  .if eax != FALSE
    OCall [xsi].OutputDlg::RadioOutputDlg.DestroyDialog, 0
  .endif
  invoke DlgAway, offset SongFrame, [xsi].History.hWnd, [xsi].History.hList
  .if eax != FALSE
    OCall [xsi].History::RadioHistory.DestroyDialog, 0
  .endif
MethodEnd

Method Application.DlgsBack, uses xsi
  SetObject xsi
  .if EqFrame.dOpen != FALSE
    OCall [xsi].Equalizer::RadioEqualizer.Open
    invoke DlgBack, offset EqFrame, [xsi].Equalizer.hWnd, 0
  .endif
  .if OutFrame.dOpen != FALSE
    OCall [xsi].OutputDlg::RadioOutputDlg.Open
    invoke DlgBack, offset OutFrame, [xsi].OutputDlg.hWnd, [xsi].OutputDlg.hList
  .endif
  .if SongFrame.dOpen != FALSE
    OCall [xsi].History::RadioHistory.Open
    invoke DlgBack, offset SongFrame, [xsi].History.hWnd, [xsi].History.hList
  .endif
MethodEnd
