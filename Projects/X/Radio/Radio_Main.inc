; ==================================================================================================
; Title:      Radio_Main.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object.
; ==================================================================================================


TIMER_ID          equ   1
TIMER_NOTE        equ   2                               ;Ends a short text in the status line
TIMER_STOP        equ   3                               ;Stop timer, see RadioSleep.inc
TIMER_WAKE        equ   4                               ;Continue after sleep
TIMER_SONG        equ   5                               ;Show the next song, see RadioTV.inc
TIMER_SONGS       equ   6                               ;Begin to read the titles
MAX_ENTRY_CHARS   equ   MAX_NAME_CHARS + MAX_URL_CHARS + MAX_COUNTRY_CHARS + MAX_STYLE_CHARS
TIMER_PERIOD      equ   40                              ;ms, for the spectrum and the buffering


;Sleep of the PC and stop timer, see RadioSleep.inc
WAKE_NONE         equ   0                               ;Application.dWake
WAKE_ASLEEP       equ   1                               ;Continue when the user is back
WAKE_TRYING       equ   2                               ;Connecting

WAKE_TIME         equ   60000                           ;ms: try to connect
WAKE_FIRST        equ   1500                            ;Delay of the first attempt
WAKE_NEXT         equ   3000                            ;  and of the others
WAKE_DEVICE       equ   15000                           ;Wait for a sound device that was there before
WAKE_NO_FIND      equ   90000                           ;No search of an address, the network may be off
CLOSE_TIME        equ   60000                           ;Longest time for the TV to stop before Radio closes
WARN_NOTE_TIME    equ   10000

STATION struct
  dSearched       DWORD     ?                           ;TRUE = already searched, see FindStart
  cName           CHR       MAX_NAME_CHARS dup(?)
  cURL            CHR       MAX_URL_CHARS dup(?)
  cCountry        CHR       MAX_COUNTRY_CHARS dup(?)    ;Full name, may be empty
  cStyle          CHR       MAX_STYLE_CHARS dup(?)      ;May be empty
  cKey            CHR       MAX_NAME_CHARS dup(?)       ;Normalized name for the filter
STATION ends
PSTATION typedef ptr STATION

VE_LOW            equ   1                               ;Application.dVolEnds: nothing to do for minus
VE_HIGH           equ   2                               ;  for plus

MAX_CTLS          equ   48
MAX_ORDER_CHARS   equ   512

CTL_BASE struct                                         ;Control as created, see RadioLayout.inc
  hCtl            HWND      ?
  dID             DWORD     ?
  Rct             RECT      <>                          ;Left, top, width, height
  dField          DWORD     ?                           ;Height of the closed combobox, otherwise 0
  dBorder         DWORD     ?                           ;Part of dField that is not the item
CTL_BASE ends

RADIO_LAYOUT struct                                     ;Table of the Dynamic Layout, see Window.inc
  Header          DL_HEADER <>
  Ctls            DL_CHILD_INFO MAX_CTLS dup(<>)        ;In the order of Bases
RADIO_LAYOUT ends

LAYOUT_RULE struct
  dID             DWORD     ?
  Change          RECT      <>                          ;Percent for left, top, width, height
LAYOUT_RULE ends

MAX_WND_SIZE      equ   20000                           ;Limit for the size in Radio.ini

LV_STATIONS       equ   0                               ;Lists, see RadioSort.inc
LV_FOUND          equ   1
LV_RESULTS        equ   2
LIST_COUNT        equ   3
LIST_COLS         equ   4                               ;Columns, LV_FOUND has only three

LIST_VIEW struct
  hList           HWND      ?
  dKind           DWORD     ?                           ;LV_xxx
  sdSort          SDWORD    ?                           ;Sorted column, -1 = own order
  dDown           DWORD     ?                           ;TRUE = descending
  dBusy           DWORD     ?                           ;> 0: the program changes the columns
  dWidths         DWORD     LIST_COLS dup(?)            ;Columns in 1/10000 of the list
LIST_VIEW ends


; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    Radio dialog.
; Note:       "Item" or "station index" is always the position in Stations and in Radio.ini, starting
;             with 0. The list is virtual (LVS_OWNERDATA) and shows only the stations that pass the
;             filter: pRows[row] = station index.

Object Application,, DlgApp
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init
  RedefineMethod    OnLButtonUp,    WPARAM, LPARAM
  RedefineMethod    OnMouseMove,    WPARAM, LPARAM
  RedefineMethod    OnSettingChange, WPARAM, LPARAM
  RedefineMethod    OnGetMinMaxInfo, WPARAM, LPARAM
  RedefineMethod    OnSize,         WPARAM, LPARAM
  RedefineMethod    Run

  StaticMethod      AddStation,     PFOUND_STATION, PSTRING     ;-> Station, -> country name
  StaticMethod      ApplyFilter
  StaticMethod      AutostartGet
  StaticMethod      AutostartSet,   DWORD                       ;TRUE = on
  StaticMethod      CastReady
  StaticMethod      CastStatus
  StaticMethod      CastStopped,    PSTRING                     ;-> Format with %s
  StaticMethod      ChoiceHide
  StaticMethod      ChoiceShow,     PFINDER_JOB
  StaticMethod      ChoiceUse
  StaticMethod      ClearFilter
  StaticMethod      FillFilter
  StaticMethod      FindCancel
  StaticMethod      FindStart,      DWORD, DWORD                ;Item, TRUE = asked by the user
  StaticMethod      FindUse,        PFINDER_JOB, DWORD          ;-> Job, station index
  StaticMethod      GetSelected
  StaticMethod      GetVolume
  StaticMethod      GetStation,     DWORD                       ;Item
  StaticMethod      ItemText,       DWORD, DWORD, PSTRING, DWORD  ;Item, column, -> buffer, chars
  StaticMethod      FitHeight,      PRECT                       ;-> Work area
  StaticMethod      Layout
  StaticMethod      LayoutControl,  POINTER                     ;-> CTL_BASE
  StaticMethod      LayoutFold,     PRECT, DWORD, PRECT         ;-> Window, new height, -> work area
  StaticMethod      LayoutInit
  StaticMethod      LayoutList,     SDWORD                      ;Change of the width
  StaticMethod      LayoutMeasure
  StaticMethod      LayoutLabels
  StaticMethod      LayoutAgain
  StaticMethod      LayoutRule
  StaticMethod      ListsMode
  StaticMethod      SetTouch,       DWORD                       ;TRUE = touch mode, see RadioTouch.inc
  StaticMethod      DlgsAway                                    ;See RadioTouchDlg.inc
  StaticMethod      DlgsBack
  StaticMethod      TouchApply
  StaticMethod      TouchFonts
  StaticMethod      TouchFormat,    POINTER, DWORD, PRECT       ;-> NMCUSTOMDRAW, row, -> column
  StaticMethod      TouchInit
  StaticMethod      TouchLabels
  StaticMethod      TouchList,      POINTER, DWORD              ;-> NMLVCUSTOMDRAW, LV_xxx
  StaticMethod      TouchMark
  StaticMethod      TouchNotify,    POINTER                     ;-> NMHDR
  StaticMethod      TouchPlaying,   DWORD, DWORD                ;LV_xxx, row
  StaticMethod      LangCue
  StaticMethod      LangInit
  StaticMethod      LangLists,      DWORD                       ;Previous language
  StaticMethod      LangMenu,       HMENU
  StaticMethod      LangSave
  StaticMethod      SetLanguage,    DWORD                       ;Index, see RadioLanguage.inc
  StaticMethod      LayoutMove,     DWORD, DWORD, DWORD         ;SIZE_xxx, width, height
  StaticMethod      ListUpdate
  StaticMethod      ListsInit
  StaticMethod      ListsSave
  StaticMethod      CurrentList
  StaticMethod      OnHeader,       POINTER                     ;-> NMHDR
  StaticMethod      SelectStation,  DWORD                       ;Station index
  StaticMethod      SortClick,      POINTER, DWORD              ;-> LIST_VIEW, column
  StaticMethod      SortCommand,    DWORD                       ;IDM_SORT_xxx
  StaticMethod      SortMenu,       HMENU
  StaticMethod      SortResults
  StaticMethod      SortRows
  StaticMethod      SortSet,        POINTER, SDWORD, DWORD      ;-> LIST_VIEW, column, descending
  StaticMethod      LoadStations
  StaticMethod      CountryPlace,   PSTRING                     ;-> Country name
  StaticMethod      CountryRank,    PSTRING                     ;-> Country name
  StaticMethod      AskTimer
  StaticMethod      CanFind
  StaticMethod      CastDetails,    PSTRING, PSTRING            ;-> Text, -> country code
  StaticMethod      IsActive
  StaticMethod      KeepAwake,      DWORD                       ;TRUE = on
  StaticMethod      SleepEnter
  StaticMethod      SongShow,       PSTRING                     ;-> Title of the station
  StaticMethod      SongsEnd,       DWORD                       ;TRUE = remove the song
  StaticMethod      SongsUpdate
  StaticMethod      SleepInit
  StaticMethod      SleepLeave,     DWORD                       ;TRUE = the user is there
  StaticMethod      TimerClose
  StaticMethod      TimerDue
  StaticMethod      TimerEnd
  StaticMethod      TimerLoad
  StaticMethod      TimerMore
  StaticMethod      TimerSave
  StaticMethod      TimerTick
  StaticMethod      WakeCancel
  StaticMethod      WakeRetry,      DWORD                       ;BASS error code
  StaticMethod      WakeStart
  StaticMethod      WakeTimer
  StaticMethod      AskAddress
  StaticMethod      AlignVolume
  StaticMethod      FocusView
  StaticMethod      PreMessage,     POINTER                     ;-> MSG
  StaticMethod      SetCompact,     DWORD                       ;TRUE = compact view
  StaticMethod      SetMaxBox
  StaticMethod      SetOnTop,       DWORD                       ;TRUE = in front of other windows
  StaticMethod      ShowNote,       PSTRING
  StaticMethod      StepFine,       SDWORD                      ;Percent
  StaticMethod      StepVolume,     SDWORD                      ;Steps
  StaticMethod      CanDo,          DWORD                       ;Command ID
  StaticMethod      WillStop
  StaticMethod      GetFilter,      PSTRING, PSTRING            ;-> Country, -> style
  StaticMethod      MoreAdd
  StaticMethod      MoreBack
  StaticMethod      MoreButton
  StaticMethod      MoreFocused
  StaticMethod      MoreInsert,     POINTER, PFOUND_STATION     ;-> SEARCH_JOB, -> station
  StaticMethod      MorePlay
  StaticMethod      MoreStart
  StaticMethod      MoreStatus
  StaticMethod      MoveToCountry
  StaticMethod      PlayAddress
  StaticMethod      PlayOther
  StaticMethod      PlaySelected
  StaticMethod      PlayStation,    DWORD                       ;Station index
  StaticMethod      PlayStart,      PSTRING, PSTRING            ;-> Name, -> URL
  StaticMethod      PlayStop,       PSTRING                     ;-> Status text
  StaticMethod      PlayToggle
  StaticMethod      ReadEntry,      PSTRING, DWORD, PSTRING     ;-> Section, item, -> buffer
  StaticMethod      RemoveStation
  StaticMethod      Renumber,       PSTRING, DWORD, DWORD       ;-> Section, item, TRUE = insert
  StaticMethod      RestoreAddress
  StaticMethod      SaveAddress
  StaticMethod      RestoreFilter
  StaticMethod      RestorePos
  StaticMethod      RestoreSize
  StaticMethod      SavePos
  StaticMethod      PosAway                                     ;Before and after a change of the mode
  StaticMethod      PosBack
  StaticMethod      FirstStart
  StaticMethod      FirstCopy
  StaticMethod      IniReady
  StaticMethod      SaveSettings
  StaticMethod      SaveValues
  StaticMethod      FoundDelete
  StaticMethod      FoundInList,    PFOUND_STATION, DWORD       ;-> Station, TRUE = was added
  StaticMethod      FoundLoad
  StaticMethod      FoundSave
  StaticMethod      ViewFind,       PSTRING                     ;-> Key
  StaticMethod      ViewFocus
  StaticMethod      ViewRestore
  StaticMethod      ViewSave
  StaticMethod      ViewStation,    PSTRING, DWORD, PSTRING, DWORD  ;-> Key, station index, -> key, row
  StaticMethod      ViewWrite,      PSTRING, PSTRING, PSTRING   ;-> Section, -> key, -> text
  StaticMethod      SetIcons
  StaticMethod      SetItemURL,     DWORD, PSTRING              ;Item, -> URL
  StaticMethod      MuteNews
  StaticMethod      SetMute,        DWORD                       ;TRUE = silent
  StaticMethod      SetVolume,      DWORD                       ;0..100
  StaticMethod      SetVolumeText
  StaticMethod      ShowError,      DWORD                       ;BASS error code
  StaticMethod      ShowAbout
  StaticMethod      SetSong,        PSTRING, PSTRING            ;-> Artist, -> song
  StaticMethod      ShowTitle
  StaticMethod      ShowVolume
  StaticMethod      WriteEntry,     PSTRING, DWORD, PSTRING     ;-> Section, item, -> text or NULL
  StaticMethod      WriteSetting,   PSTRING, DWORD              ;-> Key, value
  StaticMethod      FindRow,        POINTER                     ;-> NMLVFINDITEM
  StaticMethod      RowStation,     DWORD                       ;Row

  VirtualEvent      OnCaptureChanged, WM_CAPTURECHANGED
  VirtualEvent      OnCastChecked,  WM_CAST_CHECKED
  VirtualEvent      OnCastFound,    WM_CAST_FOUND
  VirtualEvent      OnCastNews,     WM_CAST_NEWS
  VirtualEvent      OnCastSelect,   WM_CAST_SELECT
  VirtualEvent      OnClose,        WM_CLOSE
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnContextMenu,  WM_CONTEXTMENU
  VirtualEvent      OnDestroy,      WM_DESTROY
  VirtualEvent      OnDisplayChange, WM_DISPLAYCHANGE
  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnDrawItem,     WM_DRAWITEM
  VirtualEvent      OnEndSession,   WM_ENDSESSION
  VirtualEvent      OnEnterSizeMove, WM_ENTERSIZEMOVE
  VirtualEvent      OnExitSizeMove, WM_EXITSIZEMOVE
  VirtualEvent      OnFinderDone,   WM_FINDER_DONE
  VirtualEvent      OnFinderTest,   WM_FINDER_TEST
  VirtualEvent      OnHScroll,      WM_HSCROLL
  VirtualEvent      OnInitMenuPopup, WM_INITMENUPOPUP
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnLButtonDblClk, WM_LBUTTONDBLCLK
  VirtualEvent      OnLButtonDown,  WM_LBUTTONDOWN
  VirtualEvent      OnListProblem,  WM_LIST_PROBLEM
  VirtualEvent      OnMenuChar,     WM_MENUCHAR
  VirtualEvent      OnMoreDone,     WM_MORE_DONE
  VirtualEvent      OnMoreFound,    WM_MORE_FOUND
  VirtualEvent      OnMoreTest,     WM_MORE_TEST
  VirtualEvent      OnMouseLeave,   WM_MOUSELEAVE
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnPowerBroadcast, WM_POWERBROADCAST
  VirtualEvent      OnRadioEnd,     WM_RADIO_END
  VirtualEvent      OnRadioFailed,  WM_RADIO_FAILED
  VirtualEvent      OnRadioMeta,    WM_RADIO_META
  VirtualEvent      OnRadioOpened,  WM_RADIO_OPENED
  VirtualEvent      OnRadioSlow,    WM_RADIO_SLOW
  VirtualEvent      OnRadioStall,   WM_RADIO_STALL
  VirtualEvent      OnOutChanged,   WM_OUT_CHANGED
  VirtualEvent      OnSongNews,     WM_SONG_NEWS
  VirtualEvent      OnTimer,        WM_TIMER

  Embed Player,     RadioPlayer
  Embed Finder,     RadioFinder
  Embed Search,     RadioSearch
  Embed Display,    RadioDisplay
  Embed Equalizer,  RadioEqualizer
  Embed Output,     RadioOutput
  Embed Cast,       RadioCast
  Embed             Logo,           RadioLogo
  Embed             Songs,          RadioSongs
  Embed OutputDlg,  RadioOutputDlg
  Embed History,    RadioHistory
  Embed Menus,      RadioXMenu

  DefineVariable    hList,          HWND,       0
  DefineVariable    pStations,      POINTER,    NULL            ;-> Array of STATION
  DefineVariable    pRows,          POINTER,    NULL            ;-> Array of DWORD: station index of each row
  DefineVariable    Lists,          LIST_VIEW,  LIST_COUNT dup({})
  DefineVariable    dStations,      DWORD,      0
  DefineVariable    dRows,          DWORD,      0               ;Rows of the list
  DefineVariable    sdSelected,     SDWORD,     -1              ;Station selected by the user
  DefineVariable    dFilling,       DWORD,      FALSE           ;TRUE = ignore notifications
  DefineVariable    sdLast,         SDWORD,     -1              ;Last played item, -1 = address
  DefineVariable    dUseList,       DWORD,      TRUE            ;Play: TRUE = selection, FALSE = address
  DefineVariable    pChoice,        POINTER,    NULL            ;-> FINDER_JOB while the user chooses
  DefineVariable    sdNewItem,      SDWORD,     -1              ;Item that plays a new address, or -1
  DefineVariable    dNewSaved,      DWORD,      0               ;1 = new address saved, 2 = not saved
  DefineVariable    hResults,       HWND,       0               ;List of new stations. lParam -> FOUND_STATION
  DefineVariable    dResults,       DWORD,      FALSE           ;TRUE = the new stations are shown
  DefineVariable    pSearch,        POINTER,    NULL            ;-> SEARCH_JOB while they are shown
  DefineVariable    dSearching,     DWORD,      FALSE           ;TRUE = the job belongs to the worker
  DefineVariable    dMoreTests,     DWORD,      0               ;Tests of this search
  DefineVariable    dPreview,       DWORD,      FALSE           ;The player has a station not in the list
  DefineVariable    pPreview,       POINTER,    NULL            ;-> FOUND_STATION of the player or NULL
  DefineVariable    dUseOther,      DWORD,      FALSE           ;Play without a list: TRUE = cOtherURL
  DefineVariable    cOtherName,     CHR,        MAX_NAME_CHARS dup(0) ;Last played station that is not
  DefineVariable    cOtherURL,      CHR,        MAX_URL_CHARS dup(0)  ;  in the list, see dPreview
  DefineVariable    pModal,         POINTER,    NULL            ;-> About or address dialog while it is open
  DefineVariable    dMute,          DWORD,      FALSE           ;Not saved: Radio starts with sound
  DefineVariable    dDownBtn,       DWORD,      0               ;RD_BTN_xxx of the last click on the display
  DefineVariable    dCompact,       DWORD,      FALSE           ;Only menu bar and display
  DefineVariable    dShowLogo,      DWORD,      TRUE            ;Logo, style and country on the TV, songs of its station
  DefineVariable    dSongWait,      DWORD,      FALSE           ;TRUE = TIMER_SONGS is running
  DefineVariable    dSongDelay,     DWORD,      FALSE           ;TRUE = TIMER_SONG is running
  DefineVariable    dSongFirst,     DWORD,      FALSE           ;TRUE = no title received yet
  DefineVariable    cSongNext,      CHR,        MAX_TITLE_CHARS dup(0) ;Title for TIMER_SONG
  DefineVariable    cSongStation,   CHR,        MAX_NAME_CHARS dup(0)  ;Name sent with the titles
  DefineVariable    dOnTop,         DWORD,      FALSE           ;In front of all windows
  DefineVariable    dVolEnds,       DWORD,      0               ;VE_xxx, see SetVolumeText
  DefineVariable    sdWheel,        SDWORD,     0               ;Rest of the mouse wheel
  DefineVariable    dAutoPlay,      DWORD,      FALSE           ;Play the last station at start
  DefineVariable    cAddress,       CHR,        MAX_URL_CHARS dup(0)  ;Address typed by the user
  DefineVariable    cReason,        CHR,        MAX_NAME_CHARS dup(0) ;Why the station failed, over the status
  DefineVariable    dPlayTick,      DWORD,      0               ;Tick of the last PlayStart
  DefineVariable    cPlayName,      CHR,        MAX_NAME_CHARS dup(0) ;Station of the last PlayStart
  DefineVariable    cPlayURL,       CHR,        MAX_URL_CHARS + 8 dup(0)
  DefineVariable    StopTimer,      STOP_TIMER, {}              ;See RadioSleep.inc
  DefineVariable    dWarnNote,      DWORD,      FALSE           ;TRUE = the note before the end is shown
  DefineVariable    dKeepAwake,     DWORD,      FALSE           ;TRUE = Windows does not sleep by itself
  DefineVariable    dCloseWait,     DWORD,      FALSE           ;TRUE = the timer closes Radio
  DefineVariable    dCloseTick,     DWORD,      0
  DefineVariable    dCloseTries,    DWORD,      0
  DefineVariable    dAsleep,        DWORD,      FALSE           ;TRUE = the PC goes to sleep
  DefineVariable    dResumed,       DWORD,      FALSE           ;TRUE = dResumeTick is valid
  DefineVariable    dResumeTick,    DWORD,      0
  DefineVariable    dWake,          DWORD,      0               ;WAKE_xxx
  DefineVariable    dWakeBusy,      DWORD,      FALSE           ;TRUE = PlayStart belongs to WakeTimer
  DefineVariable    dWakeTick,      DWORD,      0               ;Begin of the attempts
  DefineVariable    dWakeFrom,      DWORD,      0               ;Begin of the pause
  DefineVariable    dWakeWait,      DWORD,      0               ;Its length in ms, 0 = connecting
  DefineVariable    dWakeError,     DWORD,      0               ;Last error
  DefineVariable    dMissing,       DWORD,      0               ;Missing sound devices before the sleep
  DefineVariable    dAsking,        DWORD,      FALSE           ;TRUE = question about a TV in use
  DefineVariable    hIconBig,       HICON,      0
  DefineVariable    hIconSmall,     HICON,      0
  DefineVariable    dDpi,           DWORD,      0       ;DPI of the present layout
  DefineVariable    dMoving,        DWORD,      FALSE   ;TRUE = the user moves the window
  DefineVariable    dFitLater,      DWORD,      FALSE   ;TRUE = the height must be checked
  DefineVariable    dBaseDpi,       DWORD,      0       ;DPI at start, for all following values
  DefineVariable    dBaseCx,        DWORD,      0       ;Client area without cuts
  DefineVariable    dBaseCy,        DWORD,      0
  DefineVariable    dHeadCy,        DWORD,      0       ;Height of the display
  DefineVariable    dBelowList,     DWORD,      0       ;Top of the rows that move
  DefineVariable    dRowPlay,       DWORD,      0
  DefineVariable    dMaxList,       DWORD,      0       ;Limits of the cuts
  DefineVariable    dMaxGap,        DWORD,      0
  DefineVariable    dMaxHead,       DWORD,      0
  DefineVariable    dMaxList2,      DWORD,      0
  DefineVariable    dCutList,       DWORD,      0       ;Present cuts
  DefineVariable    dCutGap,        DWORD,      0
  DefineVariable    dCutHead,       DWORD,      0
  DefineVariable    dBases,         DWORD,      0       ;Used entries of Bases
  DefineVariable    Bases,          CTL_BASE,   MAX_CTLS dup({})
  DefineVariable    dVolMinus,      DWORD,      0       ;Basic position of the minus button
  DefineVariable    VolBase,        RECT,       {}      ;Basic widths and positions, see LayoutLabels
  DefineVariable    hVolLabel,      HWND,       0
  DefineVariable    dLangNew,       DWORD,      FALSE   ;TRUE = the language of Windows, first start
  DefineVariable    dTouch,         DWORD,      FALSE   ;TRUE = touch mode, see RadioTouch.inc
  DefineVariable    dLayDpi,        DWORD,      0       ;DPI for the controls, less than dDpi on a low monitor
  DefineVariable    MouseBases,     CTL_BASE,   MAX_CTLS dup({})  ;Values of the normal mode
  DefineVariable    dMouseCx,       DWORD,      0
  DefineVariable    dMouseCy,       DWORD,      0
  DefineVariable    dMouseHead,     DWORD,      0
  DefineVariable    dMouseBelow,    DWORD,      0
  DefineVariable    dMouseRow,      DWORD,      0
  DefineVariable    dMouseList,     DWORD,      0
  DefineVariable    dMouseGap,      DWORD,      0
  DefineVariable    dMouseCut,      DWORD,      0
  DefineVariable    dMouseList2,    DWORD,      0
  DefineVariable    pMark,          POINTER,    NULL    ;Station that the lists show as playing
  DefineVariable    sdMark,         SDWORD,     -4
  DefineVariable    Dynamic,        RADIO_LAYOUT, {}    ;See LayoutMeasure
  DefineVariable    SizeFull,       POINT,      {}      ;Normal size of the client area. Both views have
                                                        ;  this width, the height is for the full view
  DefineVariable    dSizeDpi,       DWORD,      0       ;DPI of SizeFull
  DefineVariable    dFrameCy,       DWORD,      0       ;Size of the window without the client area
  DefineVariable    dFrameCx,       DWORD,      0
  DefineVariable    dSwitch,        DWORD,      0       ;The view changes: 1 = keep the width in pixels,
                                                        ;  2 = calculate it for the DPI
  DefineVariable    dFold,          DWORD,      FALSE   ;TRUE = the next three are valid, see LayoutFold
  DefineVariable    sdFoldX,        SDWORD,     0       ;Left side of the window
  DefineVariable    sdFoldFull,     SDWORD,     0       ;Its top in the full view. PosAway uses dCompact as
  DefineVariable    sdFoldCompact,  SDWORD,     0       ;  index: its top in the compact view must follow
  DefineVariable    dFoldFit,       DWORD,      FALSE   ;TRUE = LayoutFold must check the top of the other view
  DefineVariable    hPosMon,        HANDLE,     0       ;Monitor before a change of the mode, see PosAway
  DefineVariable    sdWantX,        SDWORD,     0       ;Wanted place
  DefineVariable    sdWantFull,     SDWORD,     0       ;  and its tops in the full and the compact view, as
  DefineVariable    sdWantCompact,  SDWORD,     0       ;  above
  DefineVariable    sdNowX,         SDWORD,     80000000h  ;The same after PosBack, inside of the work area
  DefineVariable    sdNowFull,      SDWORD,     0
  DefineVariable    sdNowCompact,   SDWORD,     0
  DefineVariable    dMaxView,       DWORD,      FALSE   ;TRUE = the full view is maximized
  DefineVariable    dSizing,        DWORD,      0       ;> 0: Layout changes the size
  DefineVariable    dFocus,         DWORD,      0       ;ID of the control that had the focus last
  DefineVariable    dClosing,       DWORD,      FALSE   ;TRUE = the window is being destroyed
  DefineVariable    dLastCx,        DWORD,      0       ;Last width of the client area
  DefineVariable    WorkRct,        RECT,       {}      ;Last work area
  DefineVariable    cArtist,        CHR,        MAX_TITLE_CHARS dup(0)  ;Playing now, empty if unknown
  DefineVariable    cSong,          CHR,        MAX_TITLE_CHARS dup(0)
  DefineVariable    cNewURL,        CHR,        MAX_FOUND_URL dup(0)
  DefineVariable    cOrder,         CHR,        MAX_ORDER_CHARS dup(0)  ;First countries: name,name,...
  DefineVariable    cIniFile,       CHR,        MAX_PATH dup(0)
  DefineVariable    cListFile,      CHR,        MAX_PATH dup(0) ;Has the stations, normally Radio.ini
  DefineVariable    dListState,     DWORD,      0               ;LIST_xxx, see RadioFirst.inc
ObjectEnd


CStr szSettings,  "Settings"
CStr szStations,  "Stations"
;First countries of the list. "CountryOrder" in the section Settings of Radio.ini replaces them
CStr szOrder,     "Switzerland,Germany,Italy,Austria,Argentina"
CStr szOldAddr,   "OldAddress"                          ;number=Name|Address before the last change
CStr szNoSearch,  "NoAutoSearch"                        ;number=Name, after "Restore old address"
CStr szRunKey,    "Software\Microsoft\Windows\CurrentVersion\Run"
CStr szRunValue,  "ObjAsm Radio"

.const
szQuote           CHR   '"', 0

AutostartCommand  proto :PSTRING
EntryNumber       proto :PSTRING, :POINTER
EntryValue        proto :PSTRING, :DWORD
LoadSection       proto :PSTRING, :PSTRING
FillCombo         proto :HWND, :PSTRING
SelectItem        proto :HWND, :DWORD
ShowView          proto :HWND, :DWORD
FillCountries     proto :HWND
FilterAll         proto :HWND, :PSTRING
FilterSelect      proto :HWND, :PSTRING
FilterText        proto :HWND, :PSTRING, :DWORD
SetResultText     proto :HWND, :DWORD, :DWORD, :PSTRING
ResultItem        proto :HWND, :DWORD
SoundDraw         proto :HWND, :POINTER, :DWORD
VolumeInit        proto :HWND, :POINTER
DlgStep           proto :HWND
TouchKey          proto :PSTRING
PosClamp          proto :SDWORD, :DWORD, :SDWORD, :SDWORD
TouchWiden        proto :HWND
VolumeStep        proto :HWND, :POINTER, :UINT_PTR
TouchHold         proto :HWND, :UINT, :WPARAM, :LPARAM
TouchLast         proto :POINTER
TouchColumns      proto :POINTER, :DWORD, :POINTER
NameFrame         proto :HWND
ComboDraw         proto :POINTER
ListTitle         proto :DWORD, :DWORD
StationText       proto :POINTER, :DWORD
ColumnsLayout     proto :POINTER, :SDWORD
InternetGetConnectedState proto WIN_STD_CALL_CONV :POINTER, :DWORD
% includelib &LibPath&Windows\WinInet.lib

.const
;Views that replace each other. ViewCtls: control ID, views that show it
RV_LIST           equ   1
RV_CHOICE         equ   2
RV_RESULTS        equ   4
ViewCtls          dd    IDC_STATIONS, RV_LIST, IDC_TXT_COUNT, RV_LIST, \
                        IDC_TXT_FOUND, RV_CHOICE, IDC_FOUND, RV_CHOICE, IDC_BTN_USE, RV_CHOICE, \
                        IDC_BTN_NONE, RV_CHOICE, \
                        IDC_TXT_RESULTS, RV_RESULTS, IDC_RESULTS, RV_RESULTS, IDC_BTN_MORE, RV_RESULTS, \
                        IDC_BTN_ADD, RV_RESULTS, IDC_BTN_BACK, RV_RESULTS, 0
;Dialog units, see Radio.rc. Only top and bottom are used, except LayoutSize
LayoutSize        RECT  {0, 0, 300, 344}                ;Size of the dialog
LayoutRows        RECT  {0, 288, 0, 314}                ;Limits: row below the lists, Play
LayoutCuts        RECT  {0, 98, 0, 6}                   ;Lists: by the user. The gap over Play
LayoutCuts2       RECT  {0, 21, 0, 22}                  ;Display, then the lists again
;Who gets the additional space of a larger window. The other controls stay where they are
LayoutRules       LAYOUT_RULE {IDC_DISPLAY,     {  0,   0, 100,   0}}
                  LAYOUT_RULE {IDC_LBL_COUNTRY, {  0,   0,  35,   0}}
                  LAYOUT_RULE {IDC_COUNTRY,     {  0,   0,  35,   0}}
                  LAYOUT_RULE {IDC_LBL_STYLE,   { 35,   0,  25,   0}}
                  LAYOUT_RULE {IDC_STYLE,       { 35,   0,  25,   0}}
                  LAYOUT_RULE {IDC_LBL_NAME,    { 60,   0,  40,   0}}
                  LAYOUT_RULE {IDC_NAME,        { 60,   0,  40,   0}}
                  LAYOUT_RULE {IDC_STATIONS,    {  0,   0, 100, 100}}
                  LAYOUT_RULE {IDC_TXT_COUNT,   {  0, 100, 100,   0}}
                  LAYOUT_RULE {IDC_TXT_RESULTS, {  0,   0, 100,   0}}
                  LAYOUT_RULE {IDC_RESULTS,     {  0,   0, 100, 100}}
                  LAYOUT_RULE {IDC_BTN_ADD,     {  0, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_MORE,    { 50, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_BACK,    {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_TXT_FOUND,   {  0,   0, 100,   0}}
                  LAYOUT_RULE {IDC_FOUND,       {  0,   0, 100, 100}}
                  LAYOUT_RULE {IDC_BTN_USE,     {  0, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_NONE,    {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_PLAY,    {  0, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_MUTE,    {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_VOL_DOWN, {100, 100,  0,   0}}
                  LAYOUT_RULE {IDC_LBL_VOLUME,  {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_VOLUME,      {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_BTN_VOL_UP,  {100, 100,   0,   0}}
                  LAYOUT_RULE {IDC_TXT_VOLUME,  {100, 100,   0,   0}}
                  LAYOUT_RULE {0,               {  0,   0,   0,   0}}

.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.AutostartGet
; Purpose:    Check if Windows starts this EXE file at sign-in.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method Application.AutostartGet, uses xbx
  local hKey:HKEY, dType:DWORD, dSize:DWORD, cValue[MAX_PATH + 4]:CHR, cPath[MAX_PATH + 4]:CHR

  xor ebx, ebx
  invoke RegOpenKeyEx, HKEY_CURRENT_USER, offset szRunKey, 0, KEY_QUERY_VALUE, addr hKey
  .if eax == ERROR_SUCCESS
    mov dSize, sizeof(cValue) - sizeof(CHR)
    invoke RegQueryValueEx, hKey, offset szRunValue, NULL, addr dType, addr cValue, addr dSize
    .if eax == ERROR_SUCCESS && dType == REG_SZ
      mov ecx, dSize
      and ecx, not (sizeof(CHR) - 1)
      lea xdx, cValue
      m2z CHR ptr [xdx + xcx]                           ;The stored text may have no ZTC
      invoke AutostartCommand, addr cPath
      invoke StrIComp, addr cValue, addr cPath
      .if eax == 0
        inc ebx
      .endif
    .endif
    invoke RegCloseKey, hKey
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.AutostartSet
; Purpose:    Start this EXE file at sign-in of the current user, or not.
; Arguments:  Arg1: TRUE = on, FALSE = off.
; Return:     eax = ERROR_SUCCESS or the error code.

Method Application.AutostartSet, uses xbx, dOn:DWORD
  local hKey:HKEY, cPath[MAX_PATH + 4]:CHR

  invoke RegCreateKeyEx, HKEY_CURRENT_USER, offset szRunKey, 0, NULL, 0, KEY_SET_VALUE, NULL, \
                         addr hKey, NULL
  .if eax == ERROR_SUCCESS
    .if dOn != FALSE
      invoke AutostartCommand, addr cPath
      invoke StrLength, addr cPath
      lea ebx, [sizeof(CHR)*eax + sizeof(CHR)]          ;BYTEs with the ZTC
      invoke RegSetValueEx, hKey, offset szRunValue, 0, REG_SZ, addr cPath, ebx
    .else
      invoke RegDeleteValue, hKey, offset szRunValue
    .endif
    mov ebx, eax
    invoke RegCloseKey, hKey
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AutostartCommand
; Purpose:    Return the quoted path of this EXE file.
; Arguments:  Arg1: -> Buffer for MAX_PATH + 4 characters.
; Return:     Nothing.

AutostartCommand proc uses xbx pBuffer:PSTRING
  mov xbx, pBuffer
  mov CHR ptr [xbx], '"'
  invoke GetModuleFileName, NULL, addr [xbx + sizeof(CHR)], MAX_PATH
  invoke StrCat, xbx, offset szQuote
  ret
AutostartCommand endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.CtlsSet
; Purpose:    Prepare the controls. Called by OnInitDialog.
; Arguments:  None.
; Return:     eax = FALSE: the keyboard focus was set here.

Method Application.CtlsSet, uses xbx xdi xsi
  local dIndex:DWORD, cBuffer[MAX_URL_CHARS]:CHR

  SetObject xsi
  mov xdi, [xsi].hWnd
  mov [xsi].hList, $invoke(GetDlgItem, xdi, IDC_STATIONS)
  mov xbx, $invoke(GetDlgItem, xdi, IDC_DISPLAY)
  OCall [xsi].Display::RadioDisplay.Init, xsi, xbx

  ;Radio.ini is beside the EXE file, whatever the current directory is
  invoke GetModuleFileName, NULL, addr [xsi].cIniFile, MAX_PATH - 16
  invoke StrRScan, addr [xsi].cIniFile, "\"
  .if xax != NULL
    add xax, sizeof(CHR)
    mov xbx, xax
    invoke StrCopy, xbx, $OfsCStr("Radio.ini")
  .endif
  OCall xsi.LangInit
  OCall [xsi].Display::RadioDisplay.SetStation, $OfsCStr("Radio")
  OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Stopped")
  OCall xsi.FirstStart
  .if [xsi].dLangNew != FALSE                           ;From now on it does not follow Windows
    invoke GetFileAttributes, addr [xsi].cIniFile
    .if eax != INVALID_FILE_ATTRIBUTES
      OCall xsi.LangSave
    .endif
  .endif

  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("TouchMode"), 0, addr [xsi].cIniFile
  .if eax == 1
    mov [xsi].dTouch, TRUE
    mov [xsi].Menus.dTouch, TRUE
    mov dTouchDpi, 96                                   ;TouchApply and Layout set the right one
  .endif
  OCall xsi.TouchInit

  ;Station list
  invoke SetWindowTheme, [xsi].hList, $OfsCStr("Explorer"), NULL
  invoke SendMessage, [xsi].hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, \
                      LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER
  OCall xsi.ListsInit
  .if [xsi].dTouch != FALSE
    OCall xsi.ListsMode
  .endif
  invoke SendDlgItemMessage, xdi, IDC_NAME, EM_LIMITTEXT, MAX_NAME_CHARS - 1, 0
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("CountryOrder"), offset szOrder, \
                                  addr [xsi].cOrder, MAX_ORDER_CHARS, addr [xsi].cIniFile
  OCall xsi.LoadStations
  OCall xsi.ListUpdate

  ;Settings
  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("Station"), 1, addr [xsi].cIniFile
  dec eax                                               ;0 = the address was played
  mov ebx, eax
  .if SDWORD ptr ebx < 0
    mov [xsi].sdLast, -1
    xor ebx, ebx
  .else
    ;If the user has changed the order of the stations, the name is still right
    invoke GetPrivateProfileString, offset szSettings, $OfsCStr("StationName"), $OfsCStr(""), \
                                    addr cBuffer, MAX_NAME_CHARS, addr [xsi].cIniFile
    .if eax != 0
      OCall xsi.GetStation, ebx
      .if xax != NULL
        lea xcx, [xax].STATION.cName
        invoke StrComp, xcx, addr cBuffer
      .else
        inc eax
      .endif
      .if eax != 0
        m2z dIndex
        .while TRUE
          OCall xsi.GetStation, dIndex
          .break .if xax == NULL
          lea xcx, [xax].STATION.cName
          invoke StrComp, xcx, addr cBuffer
          .if eax == 0
            mov ebx, dIndex
            .break
          .endif
          inc dIndex
        .endw
      .endif
    .endif
    .if ebx >= [xsi].dStations
      xor ebx, ebx
    .endif
    mov [xsi].sdLast, ebx
  .endif
  mov [xsi].sdSelected, ebx
  OCall xsi.RestoreFilter
  OCall xsi.ApplyFilter
  xor eax, eax
  .if [xsi].sdLast != -1
    inc eax
  .endif
  mov [xsi].dUseList, eax                               ;After ApplyFilter

  ;The last played station was not in the list. It is, if the user has added it in the meantime
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("OtherName"), $OfsCStr(""), \
                                  addr [xsi].cOtherName, MAX_NAME_CHARS, addr [xsi].cIniFile
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("OtherAddress"), $OfsCStr(""), \
                                  addr [xsi].cOtherURL, MAX_URL_CHARS, addr [xsi].cIniFile
  .if eax != 0
    mov [xsi].dUseList, TRUE
    mov [xsi].dUseOther, TRUE
    mov [xsi].dPreview, TRUE
    m2z dIndex
    .while TRUE
      OCall xsi.GetStation, dIndex
      .break .if xax == NULL
      lea xcx, [xax].STATION.cURL
      invoke StrComp, xcx, addr [xsi].cOtherURL
      .if eax == 0
        mov [xsi].dUseOther, FALSE
        mov [xsi].dPreview, FALSE
        m2m [xsi].sdLast, dIndex, eax
        mov [xsi].sdSelected, eax
        OCall xsi.ApplyFilter
        .break
      .endif
      inc dIndex
    .endw
  .endif

  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("Address"), $OfsCStr(""), \
                                  addr [xsi].cAddress, MAX_URL_CHARS, addr [xsi].cIniFile

  mov ebx, $32($invoke(GetPrivateProfileInt, offset szSettings, $OfsCStr("Volume"), 50, addr [xsi].cIniFile))
  .if ebx > 100
    mov ebx, 100
  .endif
  invoke SendDlgItemMessage, xdi, IDC_VOLUME, TBM_SETRANGE, FALSE, 100 shl 16
  invoke SendDlgItemMessage, xdi, IDC_VOLUME, TBM_SETPAGESIZE, 0, 10
  invoke VolumeInit, xdi, xsi
  invoke SendDlgItemMessage, xdi, IDC_VOLUME, TBM_SETPOS, TRUE, xbx
  OCall [xsi].Player::RadioPlayer.SetVolume, ebx
  OCall xsi.SetVolumeText

  mov [xsi].dAutoPlay, $32($invoke(GetPrivateProfileInt, offset szSettings, $OfsCStr("AutoPlay"), 0, addr [xsi].cIniFile))

  ;List of new stations
  mov [xsi].hResults, $invoke(GetDlgItem, xdi, IDC_RESULTS)
  invoke SetWindowTheme, [xsi].hResults, $OfsCStr("Explorer"), NULL
  invoke SendMessage, [xsi].hResults, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, \
                      LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER

  ;List of found stations
  mov xbx, $invoke(GetDlgItem, xdi, IDC_FOUND)
  invoke SetWindowTheme, xbx, $OfsCStr("Explorer"), NULL
  invoke SendMessage, xbx, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER
  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("Compact"), 0, addr [xsi].cIniFile
  .if eax != 0
    mov [xsi].dCompact, TRUE
    mov [xsi].Display.dCompact, TRUE
  .endif
  OCall xsi.LayoutInit
  OCall xsi.RestorePos
  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("OnTop"), 0, addr [xsi].cIniFile
  .if eax != 0
    mov [xsi].dOnTop, TRUE                              ;See Run
  .endif
  OCall xsi.LayoutList, 0
  invoke GetPrivateProfileInt, offset szSettings, $OfsCStr("TvLogo"), 1, addr [xsi].cIniFile
  .if eax == 0
    mov [xsi].dShowLogo, FALSE
  .endif
  OCall [xsi].Logo::RadioLogo.Init, xsi, xdi
  OCall [xsi].Logo::RadioLogo.SetFile, addr [xsi].cIniFile
  OCall [xsi].Songs::RadioSongs.Init, xsi, xdi
  OCall xsi.TimerLoad
  OCall xsi.SleepInit
  mov ebx, [xsi].dAutoPlay

  ;Player
  OCall [xsi].Finder::RadioFinder.Init, xsi, xdi
  OCall [xsi].Search::RadioSearch.Init, xsi, xdi
  OCall [xsi].Equalizer::RadioEqualizer.Init, xsi, xdi, addr [xsi].Player, addr [xsi].hActiveMlsDlg
  OCall [xsi].Equalizer::RadioEqualizer.LoadConfig, addr [xsi].cIniFile, offset szSettings
  OCall [xsi].Output::RadioOutput.Init, xsi, xdi
  OCall [xsi].Output::RadioOutput.LoadConfig, addr [xsi].cIniFile
  OCall [xsi].Cast::RadioCast.Init, xsi, xdi
  OCall [xsi].Cast::RadioCast.LoadConfig, addr [xsi].cIniFile
  OCall [xsi].OutputDlg::RadioOutputDlg.Init, xsi, xdi, addr [xsi].Output, addr [xsi].hActiveMlsDlg
  lea xax, [xsi].Cast
  mov [xsi].OutputDlg.pCast, xax
  mov [xsi].Equalizer.pCast, xax
  OCall [xsi].History::RadioHistory.Init, xsi, xdi, addr [xsi].cIniFile, addr [xsi].hActiveMlsDlg
  OCall [xsi].History::RadioHistory.LoadFile
  OCall [xsi].Player::RadioPlayer.Init, xsi, xdi
  .if eax == BASS_OK
    lea xax, [xsi].Output
    mov [xsi].Player.pOutput, xax
    OCall [xsi].Output::RadioOutput.Refresh
    OCall [xsi].Player::RadioPlayer.SetVolume, [xsi].Player.dVolume
    invoke BASS_SetConfigPtr, BASS_CONFIG_DEV_NOTIFY, offset OutputNotify
    xor eax, eax
  .endif
  .if eax != BASS_OK
    OCall xsi.ShowError, eax
  .elseif [xsi].Cast.dSelected != FALSE                 ;The TV only starts when the user wants it
    OCall xsi.ShowVolume
    OCall xsi.CastReady
  .elseif ebx != 0
    .if [xsi].dUseOther != FALSE
      OCall xsi.PlayOther
    .elseif [xsi].sdLast == -1
      OCall xsi.PlayAddress
    .else
      OCall xsi.PlayStation, [xsi].sdLast               ;The filter may hide it
    .endif
  .endif

  OCall xsi.ViewRestore                                 ;Also sets the focus
  .if [xsi].dListState != LIST_OK
    invoke PostMessage, [xsi].hWnd, WM_LIST_PROBLEM, 0, 0     ;After the window is shown
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SelectItem
; Purpose:    Select a ListView item and make it visible.
; Arguments:  Arg1: ListView HANDLE.
;             Arg2: Item index.
; Return:     Nothing.

SelectItem proc uses xbx hListView:HWND, dItem:DWORD
  local Item:LVITEM

  mov ebx, dItem
  mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
  mov Item.state, LVIS_SELECTED or LVIS_FOCUSED
  invoke SendMessage, hListView, LVM_SETITEMSTATE, xbx, addr Item
  invoke SendMessage, hListView, LVM_ENSUREVISIBLE, xbx, FALSE
  ret
SelectItem endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  local dFree:DWORD

  SetObject xsi
  OCall [xsi].Songs::RadioSongs.Done
  OCall [xsi].Cast::RadioCast.Done                      ;The TV stops
  OCall [xsi].Finder::RadioFinder.Done
  mov dFree, eax
  OCall [xsi].Search::RadioSearch.Done
  .if eax == FALSE || dFree == FALSE
    mov [xsi].Player.dReady, FALSE                      ;A search is still inside BASS: do not free it
  .endif
  OCall [xsi].Player::RadioPlayer.Done
  OCall [xsi].Equalizer::RadioEqualizer.Done
  OCall [xsi].OutputDlg::RadioOutputDlg.Done
  OCall [xsi].History::RadioHistory.Done
  OCall [xsi].Menus::RadioXMenu.Done
  OCall [xsi].Output::RadioOutput.Done
  OCall [xsi].Display::RadioDisplay.Done
  .if [xsi].pStations != NULL
    MemFree [xsi].pStations
    mov [xsi].pStations, NULL
  .endif
  .if [xsi].hIconBig != 0
    invoke DestroyIcon, [xsi].hIconBig
    invoke DestroyIcon, [xsi].hIconSmall
    mov [xsi].hIconBig, 0
  .endif
  invoke AppTrDone
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindStart
; Purpose:    Look for the current address of a station. The search runs in the background.
; Arguments:  Arg1: Station index.
;             Arg2: TRUE = asked by the user, FALSE = the station has just failed.
; Return:     Nothing.
; Note:       Automatically only once per station and program run, and never after the user has
;             restored the old address.

Method Application.FindStart, uses xbx xsi, dItem:DWORD, dByUser:DWORD
  local dFlags:DWORD, dRejected:DWORD, dWaited:DWORD, cCode[4]:CHR

  SetObject xsi
  OCall xsi.GetStation, dItem
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  OCall xsi.ReadEntry, offset szNoSearch, dItem, NULL
  mov dRejected, eax
  .if dByUser == FALSE
    .if [xbx].STATION.dSearched != FALSE || dRejected != FALSE
      ExitMethod
    .endif
    invoke InternetGetConnectedState, addr dFlags, 0
    .if eax == FALSE                                    ;The PC is offline, the station may be fine
      ExitMethod
    .endif
  .endif
  mov [xbx].STATION.dSearched, TRUE

  m2z dWaited
  .if dByUser == FALSE
    invoke GetTickCount
    sub eax, [xsi].dPlayTick
    mov dWaited, eax
  .endif
  OCall xsi.FindCancel
  invoke CountryCode, addr [xbx].STATION.cCountry, addr cCode
  OCall [xsi].Finder::RadioFinder.Start, dItem, addr [xbx].STATION.cName, addr [xbx].STATION.cURL, \
                                         addr cCode, [xsi].Player.dHls, dRejected, dWaited
  .if eax != FALSE && [xsi].Player.dState == RPS_STOPPED
    OCall [xsi].Display::RadioDisplay.SetStation, addr [xbx].STATION.cName
    .if dByUser == FALSE                                ;The reason stays, the status shows the search
      OCall [xsi].Display::RadioDisplay.SetTitle, $OfsCStr(""), addr [xsi].cReason
    .elseif [xsi].cReason[0] != 0
      m2z [xsi].cReason[0]
      OCall [xsi].Display::RadioDisplay.SetTitle, $OfsCStr(""), $OfsCStr("")
    .endif
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Searching for a new address...")
    invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Stop"))
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindCancel
; Purpose:    Cancel the search and close the choice.
; Arguments:  None.
; Return:     Nothing.

Method Application.FindCancel, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].Finder.dActive
  .if [xsi].pChoice != NULL
    OCall xsi.ChoiceHide
    MemFree [xsi].pChoice
    mov [xsi].pChoice, NULL
    mov ebx, TRUE
  .endif
  OCall [xsi].Finder::RadioFinder.Cancel
  .if ebx != FALSE && [xsi].Player.dState == RPS_STOPPED
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Stopped")
    invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Play"))
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindUse
; Purpose:    Play a found station. The new address is saved when it plays, see OnRadioOpened.
; Arguments:  Arg1: -> FINDER_JOB. It is not released.
;             Arg2: Index of the found station.
; Return:     Nothing.

Method Application.FindUse, uses xbx xdi xsi, pJob:PFINDER_JOB, dIndex:DWORD
  local cName[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xbx, pJob
  mov eax, dIndex
  imul eax, eax, sizeof(FOUND_STATION)
  lea xdi, [xbx + xax].FINDER_JOB.Stations.cURL
  invoke StrCCopy, addr [xsi].cNewURL, xdi, MAX_FOUND_URL - 1
  mov edi, [xbx].FINDER_JOB.dItem
  OCall xsi.ItemText, edi, 0, addr cName, lengthof(cName)
  mov [xsi].dPreview, FALSE
  m2z [xsi].pPreview
  mov [xsi].dUseOther, FALSE
  mov [xsi].sdLast, edi
  mov [xsi].dUseList, TRUE
  OCall xsi.PlayStart, addr cName, addr [xsi].cNewURL
  .if [xsi].Player.dState == RPS_CONNECTING
    mov [xsi].sdNewItem, edi
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("New address found, connecting...")
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChoiceShow
; Purpose:    Show the found stations in place of the station list.
; Arguments:  Arg1: -> FINDER_JOB. It belongs to the application now.
; Return:     Nothing.

Method Application.ChoiceShow, uses xbx xdi xsi, pJob:PFINDER_JOB
  local Item:LVITEM, hFound:HWND, cText[2*MAX_NAME_CHARS + 128]:CHR

  SetObject xsi
  m2m [xsi].pChoice, pJob, xax
  mov hFound, $invoke(GetDlgItem, [xsi].hWnd, IDC_FOUND)
  invoke SendMessage, hFound, LVM_DELETEALLITEMS, 0, 0
  OCall xsi.SortSet, addr [xsi].Lists[LV_FOUND*sizeof(LIST_VIEW)], -1, FALSE
  mov xdi, pJob
  mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Which one is %s? These addresses work. Nothing is changed until you choose."))
  invoke wsprintf, addr cText, pTrFormat, addr [xdi].FINDER_JOB.cName
  invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_FOUND, addr cText

  m2z Item.iItem
  lea xdi, [xdi].FINDER_JOB.Stations
  xor ebx, ebx
  mov xcx, pJob
  .while ebx < [xcx].FINDER_JOB.dCount
    .ifBitSet [xdi].FOUND_STATION.dFlags, FSF_PASSED
      mov Item.mask_, LVIF_TEXT or LVIF_PARAM
      m2z Item.iSubItem
      mov eax, ebx
      mov Item.lParam, xax                              ;Index of the found station
      lea xax, [xdi].FOUND_STATION.cName
      mov Item.pszText, xax
      invoke SendMessage, hFound, LVM_INSERTITEM, 0, addr Item
      mov Item.mask_, LVIF_TEXT
      mov Item.iSubItem, 1
      invoke CountryName, addr [xdi].FOUND_STATION.cCountry, addr cText
      .if cText[0] != 0
        invoke AppTrStr, addr cText
        .if CHR ptr [xax] != 0
          lea xcx, cText
          .if xax != xcx
            invoke StrCopy, addr cText, xax
          .endif
        .endif
        invoke StrCat, addr cText, $OfsCStr(", ")
      .endif
      invoke StrCat, addr cText, addr [xdi].FOUND_STATION.cCodec
      lea xax, cText
      mov Item.pszText, xax
      invoke SendMessage, hFound, LVM_SETITEM, 0, addr Item
      mov Item.iSubItem, 2
      lea xax, [xdi].FOUND_STATION.cURL
      mov Item.pszText, xax
      invoke SendMessage, hFound, LVM_SETITEM, 0, addr Item
      inc Item.iItem
    .endif
    add xdi, sizeof(FOUND_STATION)
    inc ebx
    mov xcx, pJob
  .endw
  invoke SelectItem, hFound, 0
  invoke ColumnsLayout, addr [xsi].Lists[LV_FOUND*sizeof(LIST_VIEW)], 0  ;There may be a scroll bar now
  .if [xsi].dTouch != FALSE
    invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0  ;Or none any more
  .endif

  invoke ShowView, [xsi].hWnd, RV_CHOICE
  invoke GetFocus
  .if xax == [xsi].hList || xax == NULL                 ;Do not disturb somebody who is typing
    invoke IsWindowEnabled, [xsi].hWnd
    .if eax != FALSE                                    ;Otherwise the about dialog is open
      invoke SetFocus, hFound
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChoiceHide
; Purpose:    Show the station list again.
; Arguments:  None.
; Return:     Nothing.

Method Application.ChoiceHide, uses xbx xsi
  SetObject xsi
  invoke GetFocus
  mov xbx, xax
  invoke ShowView, [xsi].hWnd, RV_LIST
  invoke IsWindowVisible, xbx
  .if eax == FALSE                                      ;The focus was in the choice
    invoke SetFocus, [xsi].hList
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ShowView
; Purpose:    Show the station list, the choice or the new stations.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: RV_xxx.
; Return:     Nothing.

ShowView proc uses xbx xdi hDialog:HWND, dView:DWORD
  lea xbx, ViewCtls
  .while DWORD ptr [xbx] != 0
    mov edi, [xbx]
    mov xdi, $invoke(GetDlgItem, hDialog, edi)
    mov edx, SW_HIDE
    mov eax, dView
    .if [xbx + sizeof(DWORD)] & eax
      mov edx, SW_SHOWNA
    .endif
    invoke ShowWindow, xdi, edx
    add xbx, 2*sizeof(DWORD)
  .endw
  ret
ShowView endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChoiceUse
; Purpose:    Use the station chosen by the user.
; Arguments:  None.
; Return:     Nothing.

Method Application.ChoiceUse, uses xbx xsi
  local Item:LVITEM

  SetObject xsi
  .if [xsi].pChoice != NULL
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_FOUND, LVM_GETNEXTITEM, -1, LVNI_SELECTED
    .if eax != -1
      mov Item.iItem, eax
      mov Item.mask_, LVIF_PARAM
      m2z Item.iSubItem
      invoke SendDlgItemMessage, [xsi].hWnd, IDC_FOUND, LVM_GETITEM, 0, addr Item
      mov xbx, [xsi].pChoice
      OCall xsi.ChoiceHide
      mov [xsi].pChoice, NULL
      OCall xsi.FindUse, xbx, DWORD ptr Item.lParam
      MemFree xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnFinderDone, OnFinderTest
; Purpose:    Event procedures for the messages of the finder.
; Arguments:  Arg1: Request number.
;             Arg2: -> FINDER_JOB or test number.
; Return:     eax = FALSE.

Method Application.OnFinderDone, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local pText:PSTRING, cWhy[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xbx, lParam
  OCall [xsi].Finder::RadioFinder.Accept, DWORD ptr wParam
  .if eax != FALSE
    mov eax, [xbx].FINDER_JOB.dResult
    .if eax == FDR_CLEAR
      OCall xsi.FindUse, xbx, [xbx].FINDER_JOB.dChoice
    .elseif eax == FDR_ASK
      OCall xsi.ChoiceShow, xbx
      .if [xsi].Player.dState == RPS_STOPPED
        lea xax, $OfsCStr("Choose the right station below")
        .if [xsi].dCompact != FALSE                     ;Only F11 shows them, nothing gets lost
          lea xax, $OfsCStr("Addresses found. F11: choose one")
        .endif
        mov pText, xax
        OCall [xsi].Display::RadioDisplay.SetStatus, pText
        invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Play"))
      .endif
      xor ebx, ebx                                      ;Released later
    .else
      .if eax == FDR_NOSERVER                           ;Try again the next time
        OCall xsi.GetStation, [xbx].FINDER_JOB.dItem
        .if xax != NULL
          mov [xax].STATION.dSearched, FALSE
        .endif
        lea xax, $OfsCStr("No answer. The station directory is not reachable")
      .elseif eax == FDR_HLS
        lea xax, $OfsCStr("Found only as HLS, this needs basshls.dll")
      .elseif [xsi].cReason[0] != 0
        lea xax, $OfsCStr("This station cannot be reached now")
      .else
        lea xax, $OfsCStr("No working address found")
      .endif
      mov pText, xax
      .if [xsi].Player.dState == RPS_STOPPED
        invoke StrCopy, addr cWhy, addr [xsi].cReason
        OCall xsi.PlayStop, pText
        .if cWhy[0] != 0                                ;The reason stays above it
          invoke StrCopy, addr [xsi].cReason, addr cWhy
          OCall [xsi].Display::RadioDisplay.SetTitle, $OfsCStr(""), addr [xsi].cReason
        .endif
      .else                                             ;The status line belongs to the player
        invoke MessageBeep, MB_ICONINFORMATION
      .endif
    .endif
  .endif
  .if xbx != NULL
    MemFree xbx
  .endif
  xor eax, eax
MethodEnd

Method Application.OnFinderTest, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == [xsi].Finder.dRequest && [xsi].Finder.dActive != FALSE && [xsi].Player.dState == RPS_STOPPED
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Searching for a new address, test %u..."))
    invoke wsprintf, addr cText, pTrFormat, DWORD ptr lParam
    OCall [xsi].Display::RadioDisplay.SetStatus, addr cText
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadEntry
; Purpose:    Read an entry "number=Name|Text" of a station. The name must still be the same, because
;             the user can edit the list.
; Arguments:  Arg1: -> Section.
;             Arg2: Station index.
;             Arg3: -> Buffer for MAX_URL_CHARS characters or NULL.
; Return:     eax = TRUE if there is an entry.

Method Application.ReadEntry, uses xbx xsi, pSection:PSTRING, dItem:DWORD, pBuffer:PSTRING
  local cKey[16]:CHR, cName[MAX_NAME_CHARS]:CHR, cEntry[MAX_ENTRY_CHARS]:CHR

  SetObject xsi
  mov xax, pBuffer
  .if xax != NULL
    m2z CHR ptr [xax]
  .endif
  mov ebx, dItem
  inc ebx
  invoke wsprintf, addr cKey, $OfsCStr("%u"), ebx
  invoke GetPrivateProfileString, pSection, addr cKey, $OfsCStr(""), addr cEntry, lengthof(cEntry), \
                                  addr [xsi].cIniFile
  .if eax != 0
    xor ebx, ebx
    invoke StrLScan, addr cEntry, "|"
    .if xax != NULL
      m2z CHR ptr [xax]
      lea xbx, [xax + sizeof(CHR)]
    .endif
    OCall xsi.ItemText, dItem, 0, addr cName, lengthof(cName)
    invoke StrComp, addr cName, addr cEntry
    .if eax == 0
      .if xbx != NULL && pBuffer != NULL
        invoke StrCCopy, pBuffer, xbx, MAX_URL_CHARS - 1
      .endif
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WriteEntry
; Purpose:    Write or delete an entry "number=Name|Text" of a station. In [Stations], country and
;             style follow.
; Arguments:  Arg1: -> Section.
;             Arg2: Station index.
;             Arg3: -> Text, NULL = delete the entry.
; Return:     eax = FALSE if failed.

Method Application.WriteEntry, uses xbx xsi, pSection:PSTRING, dItem:DWORD, pText:PSTRING
  local cKey[16]:CHR, cEntry[MAX_ENTRY_CHARS]:CHR

  SetObject xsi
  mov ebx, dItem
  inc ebx
  invoke wsprintf, addr cKey, $OfsCStr("%u"), ebx
  xor ebx, ebx
  .if pText != NULL
    OCall xsi.ItemText, dItem, 0, addr cEntry, MAX_NAME_CHARS
    invoke StrCat, addr cEntry, $OfsCStr("|")
    invoke StrCCat, addr cEntry, pText, MAX_NAME_CHARS + MAX_URL_CHARS
    lea xax, szStations
    .if xax == pSection
      OCall xsi.GetStation, dItem
      mov xbx, xax
      .if xbx != NULL && ([xbx].STATION.cCountry != 0 || [xbx].STATION.cStyle != 0)
        invoke StrCat, addr cEntry, $OfsCStr("|")
        invoke StrCat, addr cEntry, addr [xbx].STATION.cCountry
        invoke StrCat, addr cEntry, $OfsCStr("|")
        invoke StrCat, addr cEntry, addr [xbx].STATION.cStyle
      .endif
    .endif
    lea xbx, cEntry
  .endif
  OCall xsi.IniReady
  .if eax != FALSE
    invoke WritePrivateProfileString, pSection, addr cKey, xbx, addr [xsi].cIniFile
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetItemURL
; Purpose:    Change the address shown in the list.
; Arguments:  Arg1: Station index.
;             Arg2: -> URL.
; Return:     Nothing.

Method Application.SetItemURL, uses xbx xsi, dItem:DWORD, pURL:PSTRING
  SetObject xsi
  OCall xsi.GetStation, dItem
  .if xax != NULL
    lea xbx, [xax].STATION.cURL
    invoke StrCCopy, xbx, pURL, MAX_URL_CHARS - 1
    .if [xsi].Lists.sdSort == 3
      OCall xsi.ApplyFilter                             ;Sorted by the address: another place
    .endif
    invoke InvalidateRect, [xsi].hList, NULL, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SaveAddress
; Purpose:    Replace the address of station sdNewItem by cNewURL, that is playing now, and keep the
;             previous one in [OldAddress].
; Arguments:  None.
; Return:     Nothing.

Method Application.SaveAddress, uses xbx xsi
  local cOld[MAX_URL_CHARS]:CHR

  SetObject xsi
  mov ebx, [xsi].sdNewItem
  mov [xsi].sdNewItem, -1
  mov [xsi].dNewSaved, 2
  OCall xsi.ItemText, ebx, 1, addr cOld, lengthof(cOld)
  OCall xsi.WriteEntry, offset szOldAddr, ebx, addr cOld  ;First the backup
  .if eax != FALSE
    OCall xsi.WriteEntry, offset szStations, ebx, addr [xsi].cNewURL
    .if eax != FALSE
      OCall xsi.WriteEntry, offset szNoSearch, ebx, NULL
      OCall xsi.SetItemURL, ebx, addr [xsi].cNewURL
      mov [xsi].dNewSaved, 1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RestoreAddress
; Purpose:    Undo the last change of the address of the selected station. After that, this station
;             is not searched automatically any more.
; Arguments:  None.
; Return:     Nothing.

Method Application.RestoreAddress, uses xbx xsi
  local cOld[MAX_URL_CHARS]:CHR

  SetObject xsi
  OCall xsi.GetSelected
  mov ebx, eax
  .if ebx != -1
    OCall xsi.ReadEntry, offset szOldAddr, ebx, addr cOld
    .if eax != FALSE && cOld[0] != 0
      OCall xsi.WriteEntry, offset szStations, ebx, addr cOld
      .if eax == FALSE
        invoke AppTrBox, [xsi].hWnd, $OfsCStr("Radio.ini could not be written."), $OfsCStr("Radio"), \
                           MB_OK or MB_ICONERROR
      .else
        OCall xsi.WriteEntry, offset szOldAddr, ebx, NULL
        OCall xsi.WriteEntry, offset szNoSearch, ebx, $OfsCStr("")
        OCall xsi.SetItemURL, ebx, addr cOld
        .if ([xsi].sdLast == ebx && [xsi].dPreview == FALSE) || [xsi].Player.dState == RPS_STOPPED
          OCall xsi.PlayStop, $OfsCStr("Old address restored")
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Create and show the dialog.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xsi
  local Info:STARTUPINFO

  SetObject xsi
  ACall xsi.Init
  invoke CreateDialogParam, hInstance, IDD_DLG_MAIN, 0, $MethodAddr(DlgApp.WndProc), xsi
  .if [xsi].hWnd != 0
    mov ebx, SW_SHOWDEFAULT
    .if [xsi].dMaxView != FALSE && [xsi].dCompact == FALSE
      invoke GetStartupInfo, addr Info
      movzx eax, Info.wShowWindow
      .if !(Info.dwFlags & STARTF_USESHOWWINDOW) || eax == SW_SHOWNORMAL || eax == SW_SHOWDEFAULT
        mov ebx, SW_SHOWMAXIMIZED                       ;As it was closed. A shortcut has priority
      .endif
    .endif
    invoke ShowWindow, [xsi].hWnd, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ItemText
; Purpose:    Read a text of a station.
; Arguments:  Arg1: Station index.
;             Arg2: Column: 0 = name, 1 = address.
;             Arg3: -> Buffer.
;             Arg4: Buffer size in characters.
; Return:     eax = Number of characters.

Method Application.ItemText, uses xbx xsi, dItem:DWORD, dColumn:DWORD, pBuffer:PSTRING, dChars:DWORD
  SetObject xsi
  mov xax, pBuffer
  m2z CHR ptr [xax]
  OCall xsi.GetStation, dItem
  .if xax != NULL
    lea xbx, [xax].STATION.cName
    .if dColumn != 0
      lea xbx, [xax].STATION.cURL
    .endif
    dec dChars
    invoke StrCCopy, pBuffer, xbx, dChars
    invoke StrLength, pBuffer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  EntryNumber
; Purpose:    Return the number of a line "number=text".
; Arguments:  Arg1: -> Line.
;             Arg2: -> Pointer that receives the address of the rest behind the number.
; Return:     eax = Number, 0 if there is none.

EntryNumber proc pLine:PSTRING, ppRest:POINTER
  mov xcx, pLine
  xor eax, eax
  .while CHR ptr [xcx] >= "0" && CHR ptr [xcx] <= "9" && eax < 100000
    imul eax, eax, 10
    movzx edx, CHR ptr [xcx]
    lea eax, [eax + edx - "0"]
    add xcx, sizeof(CHR)
  .endw
  .if CHR ptr [xcx] != "=" && CHR ptr [xcx] != " "
    xor eax, eax
  .endif
  mov xdx, ppRest
  mov [xdx], xcx
  ret
EntryNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadSection
; Purpose:    Read a section of an INI file.
; Arguments:  Arg1: -> File name.
;             Arg2: -> Section name.
; Return:     xax -> "text",0,"text",0,0 or NULL if there is no memory. Release it with MemFree.

LoadSection proc uses xbx xdi pFile:PSTRING, pSection:PSTRING
  mov edi, 32768                                        ;Characters
  .while TRUE
    shl edi, 1
    lea eax, [sizeof(CHR)*edi]
    MemAlloc xax
    mov xbx, xax
    .break .if xax == NULL
    m2z CHR ptr [xbx]
    m2z CHR ptr [xbx + sizeof(CHR)]
    invoke GetPrivateProfileSection, pSection, xbx, edi, pFile
    mov ecx, edi
    sub ecx, 2
    .break .if eax < ecx || ecx >= 4000000
    MemFree xbx                                         ;Too small
  .endw
  mov xax, xbx
  ret
LoadSection endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.LoadStations
; Purpose:    Read the entries "number=Name|Address|Country|Style" of Radio.ini. Country and style can
;             be missing, as in older files.
; Arguments:  None.
; Return:     Nothing.

Method Application.LoadStations, uses xbx xdi xsi
  local pNext:PSTRING, pSection:PSTRING, pLine:PSTRING, cEntry[MAX_ENTRY_CHARS]:CHR

  SetObject xsi
  MemAlloc MAX_STATIONS*(sizeof(STATION) + sizeof(DWORD)), MEM_INIT_ZERO
  mov [xsi].pStations, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  add xax, MAX_STATIONS*sizeof(STATION)
  mov [xsi].pRows, xax

  ;Read the whole section at once. A separate call for each entry is slow
  mov pSection, $invoke(LoadSection, addr [xsi].cListFile, offset szStations)
  .if xax == NULL
    ExitMethod
  .endif
  m2m pLine, pSection, xax
  assume xdi:PSTATION
  .while [xsi].dStations < MAX_STATIONS
    mov ebx, [xsi].dStations
    inc ebx
    invoke EntryValue, pLine, ebx                       ;Normally the next line
    .if xax == NULL
      m2m pLine, pSection, xax
      .while TRUE
        mov xcx, pLine
        xor eax, eax
        .break .if CHR ptr [xcx] == 0
        invoke EntryValue, xcx, ebx
        .break .if xax != NULL
        invoke StrLength, pLine
        lea xax, [sizeof(CHR)*xax + sizeof(CHR)]
        add pLine, xax
      .endw
    .endif
    .break .if xax == NULL
    mov xbx, xax
    invoke StrCCopy, addr cEntry, xbx, MAX_ENTRY_CHARS - 1
    invoke StrLength, pLine
    lea xax, [sizeof(CHR)*xax + sizeof(CHR)]
    add pLine, xax
    invoke StrLScan, addr cEntry, "|"
    .if xax == NULL
      lea xbx, cEntry                                   ;Only an address
    .else
      m2z CHR ptr [xax]
      lea xbx, [xax + sizeof(CHR)]
    .endif
    invoke StrCCopy, addr [xdi].cName, addr cEntry, MAX_NAME_CHARS - 1
    invoke StrLScan, xbx, "|"
    .if xax != NULL
      m2z CHR ptr [xax]
      add xax, sizeof(CHR)
    .endif
    mov pNext, xax
    invoke StrCCopy, addr [xdi].cURL, xbx, MAX_URL_CHARS - 1
    mov xbx, pNext
    .if xbx != NULL
      invoke StrLScan, xbx, "|"
      .if xax != NULL
        m2z CHR ptr [xax]
        add xax, sizeof(CHR)
        invoke StrCCopy, addr [xdi].cStyle, xax, MAX_STYLE_CHARS - 1
        invoke StrLRTrim, addr [xdi].cStyle, addr [xdi].cStyle
      .endif
      invoke StrCCopy, addr [xdi].cCountry, xbx, MAX_COUNTRY_CHARS - 1
      invoke StrLRTrim, addr [xdi].cCountry, addr [xdi].cCountry
    .endif
    invoke FdNormalize, addr [xdi].cName, addr [xdi].cKey
    add xdi, sizeof(STATION)
    inc [xsi].dStations
  .endw
  assume xdi:NOTHING
  MemFree pSection

  OCall xsi.FillFilter
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  EntryValue
; Purpose:    Check the number of a line "number=value".
; Arguments:  Arg1: -> Line.
;             Arg2: Wanted number.
; Return:     xax -> Value or NULL if it is another number or the value is empty.

EntryValue proc pLine:PSTRING, dNumber:DWORD
  mov xcx, pLine
  xor edx, edx
  .while CHR ptr [xcx] >= "0" && CHR ptr [xcx] <= "9"
    movzx eax, CHR ptr [xcx]
    imul edx, edx, 10
    lea edx, [edx + eax - "0"]
    add xcx, sizeof(CHR)
  .endw
  .while CHR ptr [xcx] == " " || CHR ptr [xcx] == 9
    add xcx, sizeof(CHR)
  .endw
  xor eax, eax
  .if CHR ptr [xcx] == "=" && edx == dNumber
    .repeat
      add xcx, sizeof(CHR)
    .until CHR ptr [xcx] != " " && CHR ptr [xcx] != 9
    .if CHR ptr [xcx] != 0
      mov xax, xcx
    .endif
  .endif
  ret
EntryValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FillCombo
; Purpose:    Add a text to a sorted combobox if it is new. The item data is the number of the text,
;             see FilterText.
; Arguments:  Arg1: Combobox HANDLE.
;             Arg2: -> English text. An empty one is ignored.
; Return:     Nothing.

FillCombo proc uses xbx xdi hCombo:HWND, pText:PSTRING
  mov xbx, pText
  .if CHR ptr [xbx] != 0
    xor edi, edi
    invoke AppTrFind, 0, xbx
    .if eax != -1
      mov edi, eax
      mov xbx, $invoke(AppTrGet, dTrLang, eax)
    .endif
    invoke SendMessage, hCombo, CB_FINDSTRINGEXACT, -1, xbx
    .if eax == CB_ERR
      invoke SendMessage, hCombo, CB_ADDSTRING, 0, xbx
      mov ebx, eax
      invoke SendMessage, hCombo, CB_SETITEMDATA, xbx, xdi
    .endif
  .endif
  ret
FillCombo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FillCountries
; Purpose:    Add all countries to a ComboBox.
; Arguments:  Arg1: ComboBox HANDLE.
; Return:     Nothing.

FillCountries proc uses xbx xdi hCombo:HWND
  local cCode[4]:CHR, cName[MAX_COUNTRY_CHARS]:CHR, cMain[MAX_COUNTRY_CHARS]:CHR

  lea xbx, CountryTable
  .while BYTE ptr [xbx] != 0
    movzx eax, BYTE ptr [xbx]
    mov cCode[0], ax
    movzx eax, BYTE ptr [xbx + 1]
    mov cCode[sizeof(CHR)], ax
    m2z cCode[2*sizeof(CHR)]
    add xbx, 2
    invoke MultiByteToWideChar, 1252, 0, xbx, -1, addr cName, lengthof(cName)
    invoke CountryName, addr cCode, addr cMain
    invoke StrComp, addr cName, addr cMain              ;Skip the other spellings
    .if eax == 0
      invoke FillCombo, hCombo, addr cName
    .endif
    invoke SrSkip, xbx
    mov xbx, xax
  .endw
  ret
FillCountries endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetStation
; Purpose:    Return a station.
; Arguments:  Arg1: Station index.
; Return:     xax -> STATION or NULL if the index is not valid.

Method Application.GetStation, uses xsi, dItem:DWORD
  SetObject xsi
  mov eax, dItem
  .if eax < [xsi].dStations
    imul eax, eax, sizeof(STATION)
    add xax, [xsi].pStations
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetSelected
; Purpose:    Return the station selected in the list.
; Arguments:  None.
; Return:     eax = Station index or -1.

Method Application.GetSelected, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED
  OCall xsi.RowStation, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RowStation
; Purpose:    Return the station of a row.
; Arguments:  Arg1: Row or -1.
; Return:     eax = Station index or -1.

Method Application.RowStation, uses xsi, dRow:DWORD
  SetObject xsi
  mov ecx, dRow
  .if ecx < [xsi].dRows
    mov xdx, [xsi].pRows
    mov eax, [xdx + sizeof(DWORD)*xcx]
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindRow
; Purpose:    Find the row whose name starts with the text typed in the list.
; Arguments:  Arg1: -> NMLVFINDITEM.
; Return:     eax = Row or -1.

Method Application.FindRow, uses xbx xdi xsi, pFind:POINTER
  local dCount:DWORD, dChars:DWORD

  SetObject xsi
  mov xdi, pFind
  .if !([xdi].NMLVFINDITEM.lvfi.flags & (LVFI_STRING or LVFI_PARTIAL))
    mov eax, -1
    ExitMethod
  .endif
  mov dChars, $32($invoke(StrLength, [xdi].NMLVFINDITEM.lvfi.psz))
  mov ebx, [xdi].NMLVFINDITEM.iStart
  m2z dCount
  .while TRUE
    mov eax, dCount
    .break .if eax >= [xsi].dRows
    .if ebx >= [xsi].dRows
      xor ebx, ebx
    .endif
    OCall xsi.RowStation, ebx
    OCall xsi.GetStation, eax
    lea xcx, [xax].STATION.cName
    invoke StrCIComp, xcx, [xdi].NMLVFINDITEM.lvfi.psz, dChars
    .if eax == 0
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
    inc dCount
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ApplyFilter
; Purpose:    Show the stations that match country, style and name. The player is not touched.
; Arguments:  None.
; Return:     Nothing.
; Note:       The station selected by the user stays selected. While it is hidden, the first one of
;             the list is selected, so that Enter plays it.

Method Application.ApplyFilter, uses xbx xdi xsi
  local Item:LVITEM, dIndex:DWORD, cText[MAX_NAME_CHARS]:CHR, cKey[MAX_NAME_CHARS]:CHR
  local cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR, dWild:DWORD

  SetObject xsi
  mov [xsi].dFilling, TRUE
  mov xdi, [xsi].hWnd
  OCall xsi.GetFilter, addr cCountry, addr cStyle
  invoke GetDlgItemText, xdi, IDC_NAME, addr cText, lengthof(cText)
  mov dWild, $32($invoke(FdPattern, addr cText, addr cKey))   ;Ignores case, accents and spaces

  mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
  m2z Item.state
  invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, -1, addr Item
  m2z dIndex
  xor ebx, ebx                                          ;ebx = number of rows
  mov xdi, [xsi].pStations
  assume xdi:PSTATION
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dStations
    .if cCountry[0] != 0
      invoke StrIComp, addr cCountry, addr [xdi].cCountry
      .if eax != 0
        jmp @@Next
      .endif
    .endif
    .if cStyle[0] != 0
      invoke StrIComp, addr cStyle, addr [xdi].cStyle
      .if eax != 0
        jmp @@Next
      .endif
    .endif
    .if cKey[0] != 0
      .if dWild != FALSE
        invoke FdMatch, addr [xdi].cKey, addr cKey      ;The whole name
      .else
        invoke StrPos, addr [xdi].cKey, addr cKey       ;Anywhere in the name
      .endif
      .if xax == NULL
        jmp @@Next
      .endif
    .endif
    mov eax, dIndex
    mov xcx, [xsi].pRows
    mov [xcx + sizeof(DWORD)*xbx], eax
    inc ebx
@@Next:
    add xdi, sizeof(STATION)
    inc dIndex
  .endw
  assume xdi:NOTHING
  mov [xsi].dRows, ebx
  .if [xsi].Lists.sdSort != -1
    OCall xsi.SortRows
  .endif
  invoke SendMessage, [xsi].hList, LVM_SETITEMCOUNT, xbx, 0
  OCall xsi.SelectStation, [xsi].sdSelected
  OCall xsi.LayoutList, 0                               ;The scroll bar may have changed
  invoke InvalidateRect, [xsi].hList, NULL, TRUE
  mov [xsi].dFilling, FALSE

  .if ebx == [xsi].dStations
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u stations"))
    invoke wsprintf, addr cText, pTrFormat, ebx
  .elseif ebx == 0
    invoke AppTrCopy, addr cText, $OfsCStr("No station matches")
  .else
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u of %u stations"))
    invoke wsprintf, addr cText, pTrFormat, ebx, [xsi].dStations
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_COUNT, addr cText
  OCall xsi.MoreButton
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetFilter
; Purpose:    Return the selected country and style.
; Arguments:  Arg1: -> Buffer for MAX_COUNTRY_CHARS characters.
;             Arg2: -> Buffer for MAX_STYLE_CHARS characters.
; Return:     Nothing. The texts are empty for "All".

Method Application.GetFilter, uses xbx xsi, pCountry:PSTRING, pStyle:PSTRING
  SetObject xsi
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_COUNTRY)
  invoke FilterText, xbx, pCountry, MAX_COUNTRY_CHARS
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_STYLE)
  invoke FilterText, xbx, pStyle, MAX_STYLE_CHARS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RestoreFilter
; Purpose:    Set the country, the style and the name of the last session. Call ApplyFilter afterwards.
; Arguments:  None.
; Return:     Nothing.
; Note:       Radio.ini has the names. An unknown or missing name means "All".

Method Application.RestoreFilter, uses xbx xsi
  local cName[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_COUNTRY)
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("FilterCountry"), $OfsCStr(""), \
                                  addr cName, lengthof(cName), addr [xsi].cIniFile
  .if eax != 0
    invoke FilterSelect, xbx, addr cName
  .endif
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_STYLE)
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("FilterStyle"), $OfsCStr(""), \
                                  addr cName, lengthof(cName), addr [xsi].cIniFile
  .if eax != 0
    invoke FilterSelect, xbx, addr cName
  .endif
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("FilterName"), $OfsCStr(""), \
                                  addr cName, lengthof(cName), addr [xsi].cIniFile
  .if eax != 0
    mov ebx, [xsi].dFilling
    mov [xsi].dFilling, TRUE                            ;ApplyFilter comes later
    invoke SetDlgItemText, [xsi].hWnd, IDC_NAME, addr cName
    mov [xsi].dFilling, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ClearFilter
; Purpose:    Show all stations again.
; Arguments:  None.
; Return:     eax = FALSE if there was no filter.

Method Application.ClearFilter, uses xbx xdi xsi
  SetObject xsi
  mov xdi, [xsi].hWnd
  xor ebx, ebx
  invoke SendDlgItemMessage, xdi, IDC_COUNTRY, CB_GETCURSEL, 0, 0
  .if SDWORD ptr eax > 0
    inc ebx
  .endif
  invoke SendDlgItemMessage, xdi, IDC_STYLE, CB_GETCURSEL, 0, 0
  .if SDWORD ptr eax > 0
    inc ebx
  .endif
  invoke SendDlgItemMessage, xdi, IDC_NAME, WM_GETTEXTLENGTH, 0, 0
  add ebx, eax
  .if ebx != 0
    mov [xsi].dFilling, TRUE                            ;Only one update
    invoke SendDlgItemMessage, xdi, IDC_COUNTRY, CB_SETCURSEL, 0, 0
    invoke SendDlgItemMessage, xdi, IDC_STYLE, CB_SETCURSEL, 0, 0
    invoke SetDlgItemText, xdi, IDC_NAME, $OfsCStr("")
    OCall xsi.ApplyFilter
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE. The dialog manager would send IDCANCEL, like Esc.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method Application.OnClose, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].pModal
  .if xbx != NULL                                       ;First end the modal dialog, then come back
    invoke EndDialog, [xbx].$Obj(DialogModal).hWnd, 0
    invoke PostMessage, [xsi].hWnd, WM_CLOSE, 0, 0
  .else
    invoke DestroyWindow, [xsi].hWnd
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled, otherwise FALSE.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov ecx, eax
  shr ecx, 16
  movzx edx, ax
  .if ecx == EN_CHANGE && edx == IDC_NAME && dTouchDpi != 0
    invoke NameFrame, lParam
    mov ecx, EN_CHANGE
    mov edx, IDC_NAME
  .endif
  .if (ecx == CBN_SELCHANGE && (edx == IDC_COUNTRY || edx == IDC_STYLE)) || \
      (ecx == EN_CHANGE && edx == IDC_NAME)
    .if [xsi].dFilling == FALSE
      .if [xsi].pChoice != NULL
        OCall xsi.FindCancel                            ;The user wants to see the list
      .endif
      .if [xsi].dResults != FALSE
        OCall xsi.MoreBack
      .endif
      OCall xsi.ApplyFilter
    .endif
    mov eax, TRUE
    ExitMethod
  .endif
  .if ecx != BN_CLICKED
    xor eax, eax
    ExitMethod
  .endif
  .if lParam == 0                                       ;From a menu or a shortcut
    movzx ebx, ax
    OCall xsi.CanDo, ebx
    .if eax == FALSE
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  .if [xsi].dCompact != FALSE                           ;Commands that need the lists
    mov xax, wParam
    movzx ebx, ax
    .if ebx == IDC_BTN_FIND || ebx == IDC_BTN_RESTORE || ebx == IDC_BTN_REMOVE || ebx == IDC_BTN_MORE || \
        ((ebx == IDC_BTN_PLAY || ebx == IDM_PLAY_THIS) && [xsi].pChoice != NULL)
      OCall xsi.SetCompact, FALSE
      .if ebx == IDC_BTN_PLAY || ebx == IDM_PLAY_THIS   ;First the user has to choose
        mov eax, TRUE
        ExitMethod
      .endif
      OCall xsi.CanDo, ebx
      .if eax == FALSE
        OCall xsi.ShowNote, $OfsCStr("First choose a country or a style")
        mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_COUNTRY)
        invoke SetFocus, xbx
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  mov xax, wParam
  movzx eax, ax
  .if eax == IDCANCEL                                   ;Esc
    .if [xsi].dResults != FALSE
      OCall xsi.MoreBack
    .elseif [xsi].pChoice != NULL
      OCall xsi.FindCancel
    .else
      OCall xsi.ClearFilter
      .if eax == FALSE
        invoke DestroyWindow, [xsi].hWnd
      .endif
    .endif
  .elseif eax == IDC_BTN_FIND
    OCall xsi.GetSelected
    .if eax != -1
      OCall xsi.FindStart, eax, TRUE
    .endif
  .elseif eax == IDC_BTN_RESTORE
    OCall xsi.RestoreAddress
  .elseif eax == IDC_BTN_USE
    OCall xsi.ChoiceUse
  .elseif eax == IDC_BTN_NONE
    OCall xsi.FindCancel
  .elseif eax == IDC_BTN_MORE
    OCall xsi.MoreStart
  .elseif eax == IDC_BTN_ADD
    OCall xsi.MoreAdd
  .elseif eax == IDC_BTN_BACK
    OCall xsi.MoreBack
  .elseif eax == IDC_BTN_REMOVE
    OCall xsi.RemoveStation
  .elseif eax == IDC_BTN_EQ
    OCall [xsi].Equalizer::RadioEqualizer.Open
  .elseif eax == IDC_BTN_OUT
    OCall [xsi].OutputDlg::RadioOutputDlg.Open
  .elseif eax == IDC_BTN_SONGS
    OCall [xsi].History::RadioHistory.Open
  .elseif eax == IDM_SONG_COPY
    invoke SongCopy, [xsi].hWnd, addr [xsi].cArtist, addr [xsi].cSong
  .elseif eax == IDM_SONG_SEARCH
    invoke SongSearch, [xsi].hWnd, addr [xsi].cArtist, addr [xsi].cSong, addr [xsi].cIniFile
  .elseif eax == IDC_BTN_ABOUT
    OCall xsi.ShowAbout
  .elseif eax == IDC_BTN_PLAY && lParam == 0 && [xsi].pChoice == NULL && \
          ([xsi].Player.dState != RPS_STOPPED || [xsi].Finder.dActive != FALSE)
    OCall xsi.PlayStop, $OfsCStr("Stopped")             ;Menu bar: whatever is selected
  .elseif eax == IDC_BTN_PLAY && lParam == 0 && [xsi].pChoice == NULL && [xsi].dResults == FALSE && \
          [xsi].dUseList == FALSE
    OCall xsi.PlayAddress                               ;Menu bar: the stopped address again
  .elseif eax == IDC_BTN_PLAY || eax == IDM_PLAY_THIS   ;Also Enter
    OCall xsi.PlayToggle
  .elseif eax == IDC_BTN_ADDRESS
    OCall xsi.AskAddress
  .elseif eax == IDM_LOGO
    xor [xsi].dShowLogo, TRUE
    .if [xsi].dShowLogo == FALSE
      OCall [xsi].Logo::RadioLogo.Cancel
    .endif
    OCall xsi.SongsUpdate
    .if [xsi].Cast.dSelected != FALSE && [xsi].Player.dState != RPS_STOPPED
      lea xax, $OfsCStr("The TV changes with the next station")
      .if [xsi].Cast.PlayData.dDetails != FALSE
        lea xax, $OfsCStr("The logo goes with the next station")
        .if [xsi].dShowLogo != FALSE
          lea xax, $OfsCStr("The TV shows the logo")
        .endif
      .endif
      OCall xsi.ShowNote, xax
    .endif
  .elseif eax == IDM_TIMER
    OCall xsi.AskTimer
  .elseif eax == IDM_TIMER_MORE
    OCall xsi.TimerMore
  .elseif eax == IDM_EXIT
    invoke PostMessage, [xsi].hWnd, WM_CLOSE, 0, 0
  .elseif eax == IDM_COMPACT
    mov eax, [xsi].dCompact
    xor eax, TRUE
    OCall xsi.SetCompact, eax
  .elseif eax == IDM_TOUCH
    mov eax, [xsi].dTouch
    xor eax, TRUE
    OCall xsi.SetTouch, eax
  .elseif eax == IDM_ONTOP
    mov eax, [xsi].dOnTop
    xor eax, TRUE
    OCall xsi.SetOnTop, eax
  .elseif eax == IDC_BTN_MUTE
    mov eax, [xsi].dMute
    xor eax, TRUE
    OCall xsi.SetMute, eax
  .elseif eax == IDM_VOL_UP
    OCall xsi.StepVolume, 1
  .elseif eax == IDM_VOL_DOWN
    OCall xsi.StepVolume, -1
  .elseif eax >= IDM_LANG_EN && eax <= IDM_LANG_ZH
    sub eax, IDM_LANG_EN
    OCall xsi.SetLanguage, eax
  .elseif eax >= IDM_SORT_OWN && eax <= IDM_SORT_DOWN
    OCall xsi.SortCommand, eax
  .elseif eax == IDC_CHK_AUTOPLAY
    xor [xsi].dAutoPlay, TRUE
  .elseif eax == IDC_CHK_AUTOSTART
    OCall xsi.AutostartGet                              ;The menu always shows the real state
    xor ebx, ebx
    .if eax == FALSE
      inc ebx
    .endif
    OCall xsi.AutostartSet, ebx
    .if eax != ERROR_SUCCESS
      invoke AppTrBox, [xsi].hWnd, $OfsCStr("The start with Windows could not be changed."), \
                         $OfsCStr("Radio"), MB_OK or MB_ICONERROR
    .endif
  .else
    xor eax, eax
    ExitMethod
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDestroy
; Purpose:    Event procedure for WM_DESTROY: save the settings and stop.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, TIMER_ID
  OCall xsi.SaveSettings
  mov [xsi].dClosing, TRUE
  OCall xsi.TimerEnd
  OCall xsi.WakeCancel
  OCall xsi.MoreBack
  OCall xsi.FindCancel
  OCall [xsi].Logo::RadioLogo.Cancel
  OCall xsi.SongsEnd, FALSE
  OCall [xsi].Player::RadioPlayer.Stop
  OCall [xsi].Cast::RadioCast.Release                   ;Done waits for the end
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED. The dialog manager scales the controls after this
;             message (per monitor v2), the layout follows later.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dDpi                                        ;Layout must set all positions
  .if [xsi].dMoving != FALSE
    mov [xsi].dFitLater, TRUE
  .endif
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDrawItem
; Purpose:    Event procedure for WM_DRAWITEM of the display.
; Arguments:  Arg1: Control ID.
;             Arg2: -> DRAWITEMSTRUCT.
; Return:     eax = TRUE if handled.

Method Application.OnDrawItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == IDC_DISPLAY
    mov xbx, lParam
    OCall [xsi].Display::RadioDisplay.Draw, [xbx].DRAWITEMSTRUCT.hDC, addr [xbx].DRAWITEMSTRUCT.rcItem
    mov eax, TRUE
  .elseif wParam == IDC_COUNTRY || wParam == IDC_STYLE  ;Only in the touch mode
    invoke ComboDraw, lParam
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEndSession
; Purpose:    Event procedure for WM_ENDSESSION: the process ends without WM_DESTROY.
; Arguments:  Arg1: TRUE if the session ends.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnEndSession, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam != FALSE
    OCall xsi.SaveSettings
    OCall [xsi].Cast::RadioCast.Finish, 4500          ;Windows allows 5 seconds
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL of the volume control.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnHScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr wParam
  .if eax != TB_ENDTRACK && eax != TB_THUMBPOSITION     ;Sent after the last change, not a new one
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_VOLUME, TBM_GETPOS, 0, 0
    OCall xsi.SetVolume, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLayout
; Purpose:    Event procedure for WM_APP_LAYOUT.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Layout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNotify
; Purpose:    Event procedure for WM_NOTIFY: click, double click, new selection or a column title.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NMHDR.
; Return:     eax = FALSE, TRUE if DWLP_MSGRESULT is set.

Method Application.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.OnHeader, xbx
  .if eax != FALSE
    ExitMethod
  .endif
  .if [xsi].dTouch != FALSE
    OCall xsi.TouchNotify, xbx
    .if eax != FALSE
      ExitMethod
    .endif
  .endif
  .if [xbx].NMHDR.idFrom == IDC_BTN_MUTE && [xbx].NMHDR.code == NM_CUSTOMDRAW
    invoke SoundDraw, [xsi].hWnd, xbx, [xsi].dMute        ;SD_SOUND or SD_MUTED
    ExitMethod
  .elseif [xbx].NMHDR.idFrom == IDC_BTN_VOL_DOWN && [xbx].NMHDR.code == NM_CUSTOMDRAW
    mov eax, SD_MINUS
    .if [xsi].dVolEnds & VE_LOW
      mov eax, SD_MINUS or SD_DIM
    .endif
    invoke SoundDraw, [xsi].hWnd, xbx, eax
    ExitMethod
  .elseif [xbx].NMHDR.idFrom == IDC_BTN_VOL_UP && [xbx].NMHDR.code == NM_CUSTOMDRAW
    mov eax, SD_PLUS
    .if [xsi].dVolEnds & VE_HIGH
      mov eax, SD_PLUS or SD_DIM
    .endif
    invoke SoundDraw, [xsi].hWnd, xbx, eax
    ExitMethod
  .endif
  .if [xbx].NMHDR.code == TTN_GETDISPINFO
    OCall [xsi].Display::RadioDisplay.GetTip, xbx
  .elseif [xbx].NMHDR.idFrom == IDC_STATIONS && [xbx].NMHDR.code == LVN_GETDISPINFO
    .ifBitSet [xbx].NMLVDISPINFO.item.mask_, LVIF_TEXT
      OCall xsi.RowStation, [xbx].NMLVDISPINFO.item.iItem
      OCall xsi.GetStation, eax
      .if xax != NULL
        mov xcx, xax
        invoke StationText, xcx, [xbx].NMLVDISPINFO.item.iSubItem
        mov [xbx].NMLVDISPINFO.item.pszText, xax
      .endif
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_STATIONS && [xbx].NMHDR.code == LVN_ODFINDITEM
    OCall xsi.FindRow, xbx
    if TARGET_BITNESS eq 64
      cdqe
    endif
    invoke SetWindowLongPtr, [xsi].hWnd, DWLP_MSGRESULT, xax
    mov eax, TRUE
    ExitMethod
  .elseif [xbx].NMHDR.idFrom == IDC_STATIONS && [xbx].NMHDR.code == NM_DBLCLK
    .if [xbx].NMITEMACTIVATE.iItem != -1
      OCall xsi.PlaySelected
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_STATIONS && [xbx].NMHDR.code == NM_CLICK
    .if [xbx].NMITEMACTIVATE.iItem != -1                ;Also if it was already selected
      mov [xsi].dUseList, TRUE
      mov [xsi].dUseOther, FALSE
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_STATIONS && [xbx].NMHDR.code == LVN_ITEMCHANGED
    .if [xsi].dFilling == FALSE && ([xbx].NMLISTVIEW.uNewState & LVIS_SELECTED)
      OCall xsi.RowStation, [xbx].NMLISTVIEW.iItem
      mov [xsi].sdSelected, eax
      mov [xsi].dUseList, TRUE                          ;Play means this station from now on
      mov [xsi].dUseOther, FALSE
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_FOUND && [xbx].NMHDR.code == NM_DBLCLK
    .if [xbx].NMITEMACTIVATE.iItem != -1
      OCall xsi.ChoiceUse
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_RESULTS && [xbx].NMHDR.code == NM_DBLCLK
    .if [xbx].NMITEMACTIVATE.iItem != -1
      OCall xsi.MorePlay
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnOutChanged
; Purpose:    Event procedure for WM_OUT_CHANGED: a device came or went, or the default changed.
; Arguments:  Not used.
; Return:     eax = Zero.

Method Application.OnOutChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].Player.pOutput != NULL
    OCall [xsi].Output::RadioOutput.Refresh
    OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnRadioXxx
; Purpose:    Event procedures for the messages of the player.
; Arguments:  Arg1: Request number or stream.
;             Arg2: Stream, error code or 0.
; Return:     eax = FALSE.

Method Application.OnRadioEnd, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if eax == [xsi].Player.hStream && eax != 0
    .if [xsi].dWake != WAKE_NONE
      OCall xsi.WakeRetry, BASS_ERROR_TIMEOUT
    .else
      OCall xsi.PlayStop, $OfsCStr("The connection was closed by the station")
    .endif
  .endif
  xor eax, eax
MethodEnd

Method Application.OnRadioFailed, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Player::RadioPlayer.OnFailed, DWORD ptr wParam
  .if eax != FALSE
    mov ebx, [xsi].sdLast
    .if [xsi].sdNewItem != -1 || [xsi].dPreview != FALSE || [xsi].dResults != FALSE
      ;The new address failed, or it is a new station: no search of an address
      mov ebx, -1
    .endif
    OCall xsi.ShowError, DWORD ptr lParam
    mov eax, DWORD ptr lParam
    .if ebx != -1 && (eax == BASS_ERROR_FILEOPEN || eax == BASS_ERROR_TIMEOUT || \
        eax == BASS_ERROR_DENIED || eax == BASS_ERROR_FILEFORM || eax == BASS_ERROR_NOTAUDIO || \
        eax == BASS_ERROR_UNSTREAMABLE || eax == BASS_ERROR_ILLPARAM || eax == BASS_ERROR_PROTOCOL)
      OCall xsi.CanFind
      .if eax != FALSE
        OCall xsi.FindStart, ebx, FALSE
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

Method Application.OnRadioMeta, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if eax == [xsi].Player.hStream && eax != 0
    OCall xsi.ShowTitle
  .endif
  xor eax, eax
MethodEnd

Method Application.OnRadioOpened, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cName[MAX_NAME_CHARS]:CHR

  SetObject xsi
  OCall [xsi].Player::RadioPlayer.OnOpened, DWORD ptr wParam, DWORD ptr lParam
  .if eax == 0
    .if [xsi].sdLast == -1 && [xsi].dPreview == FALSE   ;Own address: show the name of the station
      OCall [xsi].Player::RadioPlayer.GetStation, addr cName, lengthof(cName)
      .if cName[0] != 0
        OCall [xsi].Display::RadioDisplay.SetStation, addr cName
      .endif
    .endif
    OCall xsi.ShowTitle
    .if [xsi].sdNewItem != -1
      OCall xsi.SaveAddress                             ;It plays: keep it
    .endif
  .elseif eax != -1                                     ;-1: stale, the player released it
    OCall xsi.ShowError, eax
  .endif
  xor eax, eax
MethodEnd

Method Application.OnRadioSlow, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == [xsi].Player.dRequest && [xsi].Player.dState == RPS_CONNECTING && [xsi].dWake == WAKE_NONE
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("The station is sending slowly, please wait...")
  .endif
  xor eax, eax
MethodEnd

Method Application.OnRadioStall, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if eax == [xsi].Player.hStream && eax != 0
    OCall xsi.OnTimer, TIMER_ID, 0                      ;Show the new state now
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTimer
; Purpose:    Event procedure for WM_TIMER: update spectrum and status. The timer stops when the
;             radio is off and all bars are down.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

Method Application.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local rData[512]:REAL4, cText[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  .if wParam == TIMER_NOTE
    invoke KillTimer, [xsi].hWnd, TIMER_NOTE
    m2z [xsi].dWarnNote
    OCall [xsi].Display::RadioDisplay.SetNote, $OfsCStr("")
    OCall xsi.TimerTick                                 ;Its text again
    xor eax, eax
    ExitMethod
  .elseif wParam == TIMER_STOP
    OCall xsi.TimerTick
    xor eax, eax
    ExitMethod
  .elseif wParam == TIMER_SONG
    invoke KillTimer, [xsi].hWnd, TIMER_SONG
    .if [xsi].dSongDelay != FALSE
      m2z [xsi].dSongDelay
      OCall xsi.SongShow, addr [xsi].cSongNext
    .endif
    xor eax, eax
    ExitMethod
  .elseif wParam == TIMER_SONGS
    invoke KillTimer, [xsi].hWnd, TIMER_SONGS
    .if [xsi].dSongWait != FALSE
      m2z [xsi].dSongWait
      mov [xsi].dSongFirst, TRUE
      OCall [xsi].Songs::RadioSongs.Start, addr [xsi].Cast.PlayData.cURL
    .endif
    xor eax, eax
    ExitMethod
  .elseif wParam == TIMER_WAKE
    OCall xsi.WakeTimer
    xor eax, eax
    ExitMethod
  .endif
  xor eax, eax
  .if [xsi].Player.hStream != 0
    OCall [xsi].Player::RadioPlayer.GetSpectrum, addr rData
  .endif
  .if eax != FALSE
    lea xbx, rData
  .else
    xor ebx, ebx
  .endif
  OCall [xsi].Display::RadioDisplay.SetSpectrum, xbx
  mov ebx, eax

  .if [xsi].Player.dState == RPS_PLAYING && [xsi].Cast.dSelected == FALSE
    OCall [xsi].Player::RadioPlayer.GetBuffering
    .if eax != -1
      mov ebx, eax
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Buffering %u%%"))
      invoke wsprintf, addr cText, pTrFormat, ebx
      xor ebx, ebx
    .else
      OCall [xsi].Player::RadioPlayer.GetBitrate
      .if eax != 0
        mov ebx, eax
        mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Playing, %u kbit/s"))
        invoke wsprintf, addr cText, pTrFormat, ebx
      .else
        invoke AppTrCopy, addr cText, $OfsCStr("Playing")
      .endif
    .endif
    .if [xsi].Finder.dActive != FALSE
      invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   Searching for an address..."))
    .elseif [xsi].dCompact != FALSE && [xsi].pChoice != NULL
      invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   F11: choose an address"))
    .elseif [xsi].dNewSaved == 1
      invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   New address saved"))
    .elseif [xsi].dNewSaved == 2
      invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr("   New address NOT saved"))
    .endif
    OCall [xsi].Display::RadioDisplay.SetStatus, addr cText
  .elseif ([xsi].Player.dState == RPS_STOPPED || [xsi].Cast.dSelected != FALSE) && ebx == FALSE
    invoke KillTimer, [xsi].hWnd, TIMER_ID
  .endif
  OCall [xsi].Equalizer::RadioEqualizer.ShowStatus
  OCall [xsi].Output::RadioOutput.Sync
  OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayAddress
; Purpose:    Play the address typed by the user.
; Arguments:  None.
; Return:     Nothing.

Method Application.PlayAddress, uses xsi
  local cText[MAX_URL_CHARS]:CHR, cURL[MAX_URL_CHARS + 8]:CHR

  SetObject xsi
  invoke StrLRTrim, addr cText, addr [xsi].cAddress
  .if cText[0] == 0
    OCall xsi.PlayStop, $OfsCStr("No address: menu Station, Play address")
  .else
    m2z cURL[0]
    invoke StrPos, addr cText, $OfsCStr("://")
    .if xax == NULL
      invoke StrCopy, addr cURL, $OfsCStr("http://")
    .endif
    invoke StrCCat, addr cURL, addr cText, lengthof(cURL)
    mov [xsi].dPreview, FALSE
    m2z [xsi].pPreview
    mov [xsi].dUseOther, FALSE
    mov [xsi].sdLast, -1
    mov [xsi].dUseList, FALSE
    OCall xsi.PlayStart, addr cText, addr cURL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayOther
; Purpose:    Play the last station that is not in the list, see MorePlay.
; Arguments:  None.
; Return:     Nothing.

Method Application.PlayOther, uses xsi
  SetObject xsi
  mov [xsi].dPreview, TRUE
  m2z [xsi].pPreview
  mov [xsi].dUseList, TRUE
  mov [xsi].dUseOther, TRUE
  OCall xsi.PlayStart, addr [xsi].cOtherName, addr [xsi].cOtherURL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlaySelected
; Purpose:    Play the station selected in the list.
; Arguments:  None.
; Return:     Nothing.

Method Application.PlaySelected, uses xsi
  SetObject xsi
  OCall xsi.GetSelected
  OCall xsi.PlayStation, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayStation
; Purpose:    Play a station of the list. The filter may hide it.
; Arguments:  Arg1: Station index. If it is not valid, the user is asked to select one.
; Return:     Nothing.

Method Application.PlayStation, uses xbx xsi, dItem:DWORD
  local cName[MAX_NAME_CHARS]:CHR, cURL[MAX_URL_CHARS]:CHR

  SetObject xsi
  mov ebx, dItem
  .if ebx >= [xsi].dStations
    OCall xsi.PlayStop, $OfsCStr("Select a station first")
  .else
    OCall xsi.ItemText, ebx, 0, addr cName, lengthof(cName)
    OCall xsi.ItemText, ebx, 1, addr cURL, lengthof(cURL)
    mov [xsi].dPreview, FALSE
    m2z [xsi].pPreview
    mov [xsi].dUseOther, FALSE
    mov [xsi].sdLast, ebx
    mov [xsi].sdSelected, ebx
    mov [xsi].dUseList, TRUE
    OCall xsi.PlayStart, addr cName, addr cURL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayStart
; Purpose:    Connect to a station.
; Arguments:  Arg1: -> Name to show.
;             Arg2: -> URL.
; Return:     Nothing.

Method Application.PlayStart, uses xsi, pName:PSTRING, pURL:PSTRING
  local cCode[4]:CHR

  SetObject xsi
  OCall xsi.WakeCancel
  m2z [xsi].dCloseWait                                  ;The user is there again
  OCall xsi.FindCancel
  mov [xsi].sdNewItem, -1
  mov [xsi].dNewSaved, 0
  OCall [xsi].Display::RadioDisplay.SetStation, pName
  OCall xsi.SongsEnd, FALSE
  OCall xsi.SetSong, $OfsCStr(""), $OfsCStr("")
  m2z [xsi].cReason[0]
  mov [xsi].dPlayTick, $32($invoke(GetTickCount))
  invoke StrCCopy, addr [xsi].cPlayName, pName, MAX_NAME_CHARS - 1
  invoke StrCCopy, addr [xsi].cPlayURL, pURL, MAX_URL_CHARS + 7
  .if [xsi].Cast.dSelected != FALSE
    OCall [xsi].Player::RadioPlayer.Stop
    .if [xsi].dShowLogo != FALSE                        ;In time or for the next time
      OCall xsi.CastDetails, NULL, addr cCode
      OCall [xsi].Logo::RadioLogo.Find, addr [xsi].cPlayName, addr [xsi].cPlayURL, addr cCode
    .endif
    OCall [xsi].Cast::RadioCast.Play, addr [xsi].cPlayName, addr [xsi].cPlayURL
    .if eax == FALSE
      OCall xsi.ShowError, -1
    .else
      mov [xsi].Player.dState, RPS_CONNECTING           ;See RadioTV.inc
      OCall xsi.CastStatus
      invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Stop"))
    .endif
    ExitMethod
  .endif
  OCall [xsi].Player::RadioPlayer.Open, pURL
  .if eax == BASS_OK
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Connecting...")
    invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Stop"))
    invoke SetTimer, [xsi].hWnd, TIMER_ID, TIMER_PERIOD, NULL
  .else
    OCall xsi.ShowError, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayStop
; Purpose:    Stop and show the reason.
; Arguments:  Arg1: -> Status text.
; Return:     Nothing.
; Note:       The timer goes on until the bars are down.

Method Application.PlayStop, uses xsi, pStatus:PSTRING
  SetObject xsi
  OCall xsi.WakeCancel
  OCall xsi.FindCancel
  mov [xsi].sdNewItem, -1
  mov [xsi].dNewSaved, 0
  OCall [xsi].Player::RadioPlayer.Stop
  .if [xsi].Cast.dSelected != FALSE
    OCall [xsi].Cast::RadioCast.Stop
  .endif
  OCall xsi.SongsEnd, FALSE
  m2z [xsi].cReason[0]
  OCall xsi.SetSong, $OfsCStr(""), $OfsCStr("")
  OCall [xsi].Display::RadioDisplay.SetStatus, pStatus
  invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_PLAY, $invoke(AppTrStr, $OfsCStr("&Play"))
  OCall [xsi].Equalizer::RadioEqualizer.ShowStatus
  OCall [xsi].OutputDlg::RadioOutputDlg.ShowStatus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlayToggle
; Purpose:    Play button and Enter key. Enter in the
;             list plays the selected station, if it is not the current one. Enter in the filter
;             does the same, but never stops.
; Arguments:  None.
; Return:     Nothing.
; Note:       A live stream is stopped, not paused: a paused connection would be closed by the
;             station, and Play should continue with the live program.

Method Application.PlayToggle, uses xbx xdi xsi
  SetObject xsi
  mov xbx, $invoke(GetFocus)
  .if [xsi].pChoice != NULL
    OCall xsi.ChoiceUse                                 ;Play means the chosen one
    ExitMethod
  .endif
  xor edi, edi                                          ;edi = TRUE: the focus is in the filter
  .if xbx != NULL
    invoke GetDlgCtrlID, xbx
    .if eax == IDC_COUNTRY || eax == IDC_STYLE || eax == IDC_NAME
      inc edi
    .endif
  .endif
  .if [xsi].dResults != FALSE                           ;The new stations are shown
    .if [xsi].Player.dState == RPS_STOPPED
      OCall xsi.MorePlay
      ExitMethod
    .endif
    .if xbx == [xsi].hResults || edi != FALSE
      OCall xsi.MoreFocused
      .if xax != NULL && xax != [xsi].pPreview
        OCall xsi.MorePlay
        ExitMethod
      .endif
      .if edi != FALSE
        ExitMethod
      .endif
    .endif
    OCall xsi.PlayStop, $OfsCStr("Stopped")
    ExitMethod
  .endif
  .if [xsi].Player.dState == RPS_STOPPED && [xsi].Finder.dActive == FALSE
    .if [xsi].dUseList != FALSE && edi == FALSE && [xsi].sdSelected != -1 && \
        ([xsi].dCompact != FALSE || [xsi].dRows == 0)
      .if [xsi].dUseOther != FALSE                      ;The list is not visible or empty
        OCall xsi.PlayOther
      .else
        OCall xsi.PlayStation, [xsi].sdSelected
      .endif
    .elseif [xsi].dUseList != FALSE || xbx == [xsi].hList || edi != FALSE
      OCall xsi.PlaySelected
    .else
      OCall xsi.PlayAddress                             ;Play the stopped address again
    .endif
    ExitMethod
  .endif
  .if xbx == [xsi].hList || edi != FALSE
    OCall xsi.GetSelected
    .if eax != -1 && (eax != [xsi].sdLast || [xsi].dPreview != FALSE)
      OCall xsi.PlaySelected
      ExitMethod
    .endif
    .if edi != FALSE
      ExitMethod
    .endif
  .endif
  OCall xsi.PlayStop, $OfsCStr("Stopped")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SaveValues
; Purpose:    Write the settings to cIniFile. Called by SaveSettings.
; Arguments:  None.
; Return:     Nothing.

Method Application.SaveValues, uses xsi
  local cText[MAX_URL_CHARS]:CHR, cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR

  SetObject xsi
  mov eax, [xsi].sdLast
  inc eax                                               ;0 = address
  OCall xsi.WriteSetting, $OfsCStr("Station"), eax
  OCall xsi.ItemText, [xsi].sdLast, 0, addr cText, lengthof(cText)  ;Empty for an address
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("StationName"), addr cText, \
                                    addr [xsi].cIniFile
  .if [xsi].dPreview == FALSE                           ;Otherwise the last one was not in the list
    m2z [xsi].cOtherName[0]
    m2z [xsi].cOtherURL[0]
  .endif
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("OtherName"), addr [xsi].cOtherName, \
                                    addr [xsi].cIniFile
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("OtherAddress"), addr [xsi].cOtherURL, \
                                    addr [xsi].cIniFile
  OCall xsi.WriteSetting, $OfsCStr("Volume"), [xsi].Player.dVolume
  OCall xsi.WriteSetting, $OfsCStr("AutoPlay"), [xsi].dAutoPlay
  OCall xsi.WriteSetting, $OfsCStr("Compact"), [xsi].dCompact
  OCall xsi.WriteSetting, $OfsCStr("TouchMode"), [xsi].dTouch
  OCall xsi.WriteSetting, $OfsCStr("OnTop"), [xsi].dOnTop
  OCall xsi.LangSave
  OCall xsi.WriteSetting, $OfsCStr("TvLogo"), [xsi].dShowLogo
  OCall xsi.TimerSave
  OCall xsi.SavePos
  OCall xsi.ListsSave
  OCall xsi.ViewSave
  OCall xsi.GetFilter, addr cCountry, addr cStyle       ;Empty = All
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("FilterCountry"), addr cCountry, \
                                    addr [xsi].cIniFile
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("FilterStyle"), addr cStyle, \
                                    addr [xsi].cIniFile
  invoke WritePrivateProfileString, offset szSettings, $OfsCStr("Address"), addr [xsi].cAddress, \
                                    addr [xsi].cIniFile
  OCall [xsi].Equalizer::RadioEqualizer.SaveConfig, addr [xsi].cIniFile, offset szSettings
  OCall [xsi].Output::RadioOutput.SaveConfig, addr [xsi].cIniFile
  OCall [xsi].Cast::RadioCast.SaveConfig, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetVolumeText
; Purpose:    Show the volume with the text and with the buttons beside the slider.
; Arguments:  None.
; Return:     Nothing.

Method Application.SetVolumeText, uses xbx xsi
  local cText[16]:CHR

  SetObject xsi
  OCall xsi.GetVolume
  mov ebx, eax
  xor ecx, ecx
  .if SDWORD ptr eax <= 0                               ;-1 = not known: none can be used
    or ecx, VE_LOW
  .endif
  .if eax == 100 || eax == -1
    or ecx, VE_HIGH
  .endif
  .if ecx != [xsi].dVolEnds
    mov [xsi].dVolEnds, ecx
    invoke GetDlgItem, [xsi].hWnd, IDC_BTN_VOL_DOWN
    invoke InvalidateRect, xax, NULL, FALSE
    invoke GetDlgItem, [xsi].hWnd, IDC_BTN_VOL_UP
    invoke InvalidateRect, xax, NULL, FALSE
  .endif
  mov eax, ebx
  .if eax == -1
    invoke AppTrCopy, addr cText, $OfsCStr("TV")          ;Not known yet
  .else
    invoke wsprintf, addr cText, $OfsCStr("%u%%"), eax
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_VOLUME, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowError
; Purpose:    Stop and show why a station cannot be played.
; Arguments:  Arg1: BASS error code, -1 = other reason.
; Return:     Nothing.

Method Application.ShowError, uses xbx xsi, dError:DWORD
  local cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  .if [xsi].dWake == WAKE_TRYING                        ;The network or the sound device may come later
    OCall xsi.WakeRetry, dError
    ExitMethod
  .endif
  mov eax, dError
  .if eax == BASS_ERROR_FILEOPEN
    lea xbx, $OfsCStr("Station not found")
  .elseif eax == BASS_ERROR_NONET
    lea xbx, $OfsCStr("No connection to the server")
  .elseif eax == BASS_ERROR_TIMEOUT
    lea xbx, $OfsCStr("The server does not answer")
  .elseif eax == BASS_ERROR_SSL
    lea xbx, $OfsCStr("No secure connection (https)")
  .elseif eax == BASS_ERROR_DENIED
    lea xbx, $OfsCStr("Access denied by the server")
  .elseif eax == BASS_ERROR_ILLPARAM || eax == BASS_ERROR_PROTOCOL
    lea xbx, $OfsCStr("The address is not valid")
  .elseif eax == BASS_ERROR_FILEFORM || eax == BASS_ERROR_NOTAUDIO || \
          eax == BASS_ERROR_CODEC || eax == BASS_ERROR_UNSTREAMABLE
    lea xbx, $OfsCStr("Unknown audio format")
  .else
    lea xbx, $OfsCStr("Cannot play")
  .endif
  mov xbx, $invoke(AppTrStr, xbx)
  mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%s (error %i)"))
  invoke wsprintf, addr cText, pTrFormat, xbx, dError
  OCall xsi.PlayStop, addr cText
  invoke StrCopy, addr [xsi].cReason, addr cText        ;Shown if a search follows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowTitle
; Purpose:    Show the current title of the stream and add it to the played songs.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowTitle, uses xsi
  local cText[MAX_TITLE_CHARS]:CHR, cPerformer[MAX_TITLE_CHARS]:CHR, cName[MAX_TITLE_CHARS]:CHR

  SetObject xsi
  OCall [xsi].Player::RadioPlayer.GetTitle, addr cText, lengthof(cText)
  invoke TitleSplit, addr cText, addr cPerformer, addr cName
  OCall xsi.SetSong, addr cPerformer, addr cName
  .if cName[0] != 0
    OCall [xsi].Player::RadioPlayer.GetStation, addr cText, MAX_NAME_CHARS
    invoke TitleIsSong, addr cPerformer, addr cName, addr cText  ;Its own name may be different
    .if eax != FALSE
      OCall [xsi].History::RadioHistory.Append, addr cPerformer, addr cName, addr [xsi].Display.cStation
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetSong
; Purpose:    Set artist and song that are playing now.
; Arguments:  Arg1: -> Artist, may be empty.
;             Arg2: -> Song. Empty = no title.
; Return:     Nothing.

Method Application.SetSong, uses xsi, pPerformer:PSTRING, pTitle:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].cArtist, pPerformer, MAX_TITLE_CHARS - 1
  invoke StrCCopy, addr [xsi].cSong, pTitle, MAX_TITLE_CHARS - 1
  OCall [xsi].Display::RadioDisplay.SetTitle, addr [xsi].cArtist, addr [xsi].cSong
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WriteSetting
; Purpose:    Write a number to Radio.ini.
; Arguments:  Arg1: -> Key.
;             Arg2: Value.
; Return:     Nothing.

Method Application.WriteSetting, uses xsi, pKey:PSTRING, dValue:DWORD
  local cText[16]:CHR

  SetObject xsi
  invoke wsprintf, addr cText, $OfsCStr("%u"), dValue
  invoke WritePrivateProfileString, offset szSettings, pKey, addr cText, addr [xsi].cIniFile
MethodEnd
