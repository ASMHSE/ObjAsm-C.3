; ==================================================================================================
; Title:      Radio_Globals.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Global definitions of the application.
; ==================================================================================================


include Radio_Shared.inc

MAX_URL_CHARS     equ   1024                            ;Buffer sizes in characters, ZTC included
MAX_NAME_CHARS    equ   128
MAX_TITLE_CHARS   equ   256
MAX_COUNTRY_CHARS equ   48
MAX_STYLE_CHARS   equ   32
MAX_STATIONS      equ   2000

;Messages posted by RadioPlayer and RadioFinder to their notification window
WM_RADIO_OPENED   equ   WM_APP + 1                      ;wParam = request number, lParam = stream
WM_RADIO_FAILED   equ   WM_APP + 2                      ;wParam = request number, lParam = error
WM_RADIO_META     equ   WM_APP + 3                      ;wParam = stream: new title
WM_RADIO_END      equ   WM_APP + 4                      ;wParam = stream: connection closed
WM_RADIO_STALL    equ   WM_APP + 5                      ;wParam = stream: stalled or resumed
WM_FINDER_DONE    equ   WM_APP + 7                      ;wParam = request number, lParam -> FINDER_JOB
WM_FINDER_TEST    equ   WM_APP + 8                      ;wParam = request number, lParam = test number
WM_MORE_FOUND     equ   WM_APP + 9                      ;wParam -> SEARCH_JOB, lParam -> FOUND_STATION
WM_MORE_DONE      equ   WM_APP + 10                     ;lParam -> SEARCH_JOB
WM_MORE_TEST      equ   WM_APP + 11                     ;wParam = request number, lParam = test number
WM_OUT_CHANGED    equ   WM_APP + 12                     ;The sound devices have changed
WM_CAST_FOUND     equ   WM_APP + 13                     ;lParam -> CAST_SEARCH
WM_CAST_CHECKED   equ   WM_APP + 14                     ;lParam -> CAST_CHECK
WM_CAST_NEWS      equ   WM_APP + 15                     ;lParam -> CAST_NEWS
WM_CAST_SELECT    equ   WM_APP + 16                     ;wParam = index of the TV, -1 = PC
WM_SONG_NEWS      equ   WM_APP + 17                     ;lParam -> SONG_NEWS
WM_LIST_PROBLEM   equ   WM_APP + 18                     ;The station list could not be read
WM_RADIO_SLOW     equ   WM_APP + 19                     ;wParam = request number: collecting the first data
WM_APP_LAYOUT     equ   WM_APP + 6                      ;Adjust the list columns

LIST_OK           equ   0                               ;State of the station list at the start
LIST_MISSING      equ   1                               ;No Radio.ini and no Radio_Stations.ini
LIST_DAMAGED      equ   2                               ;Radio_Stations.ini is not complete
LIST_NOT_COPIED   equ   3                               ;Radio.ini could not be made

;Touch mode, see RadioTouch.inc
TP_POINTERUPDATE  equ   0245h                           ;Windows 8 and later
TP_POINTERDOWN    equ   0246h
TP_POINTERUP      equ   0247h
TP_POINTERLOST    equ   024Ch                           ;WM_POINTERCAPTURECHANGED
TP_QUERYSTATUS    equ   02CCh                           ;WM_TABLET_QUERYSYSTEMGESTURESTATUS
TP_NO_GESTURES    equ   10019h                          ;No press and hold, no feedback, no flicks

.data
align 4
dTouchDpi         dd    0                               ;DPI of the touch mode, 0 = normal mode. See RadioTouch.inc
align @WordSize
hTouchHeld        HWND      0                           ;Button or slider while a finger holds it
.code
TouchPix          proto :DWORD

;Dialogs of the touch mode, see RadioTouchDlg.inc
DT_ADDRESS        equ   0
DT_EQ             equ   1
DT_OUT            equ   2
DT_SONGS          equ   3
DT_TIMER          equ   4
DT_ABOUT          equ   5
DlgTouch          proto :HWND, :DWORD
BarSpace          proto :DWORD
BarAttach         proto :HWND, :DWORD

;Wide scroll bars, see RadioScroll.inc
BAR_LIST          equ   0                               ;The lists of the main window
BAR_DROP          equ   1                               ;Open list of a combobox
BAR_OUT           equ   2                               ;Dialogs
BAR_SONGS         equ   3
BAR_ABOUT         equ   4
BAR_COUNT         equ   5
