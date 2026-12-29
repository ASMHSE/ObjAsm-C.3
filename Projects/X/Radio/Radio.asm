; ==================================================================================================
; Title:      Radio.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm internet radio player based on the BASS audio library.
; Notes:      Version C.1.0, December 2026
;             - Initial release. ObjAsm rewrite of the MASM32 program "Radio".
;             - Stations and settings are stored in Radio.ini, beside the EXE file. If it does not exist,
;               Radio makes it from Radio_Stations.ini, see RadioFirst.inc.
;             - Each station has a country and a style. The list can be filtered by country, style and
;               name. A click on a column title sorts it.
;             - The window opens as it was closed, also with the new stations, see RadioView.inc.
;             - bass.dll must be beside the EXE file and must have the same bitness. BUILD_POS.cmd
;               copies the right one from Bass\x86 or Bass\x64 after each build.
;             - If a station of the list does not answer, its current address is looked up in the free
;               directory Radio Browser, see RadioFinder.inc. The old address is kept in Radio.ini,
;               section [OldAddress].
;             - HLS stations (.m3u8) need the BASSHLS add-on, basshls.dll. BUILD_POS.cmd copies it too.
;             - "Find more stations" looks in Radio Browser for stations of the selected country and / or
;               style, see RadioSearch.inc. The user can listen to them and add them to Radio.ini.
;             - An added station goes to the others of its country. "CountryOrder" in the section
;               Settings of Radio.ini has the countries that come first, then follow the others by name.
;             - The equalizer uses the parametric equalizer of BASS, see RadioPlayer.inc for the sound and
;               RadioEqualizer.inc for the dialog.
;             - The Output window also lists TVs and speakers with Google Cast. They fetch the station by
;               themselves, see RadioCast.inc (devices), RadioCastNet.inc (network) and RadioTV.inc.
;             - The TV can show the logo of the station, see RadioLogo.inc. Radio shows artist and song
;               meanwhile, see RadioSongs.inc.
;             - The program speaks seven languages, see RadioLanguage.inc. The texts are in Radio_Lang.rc.
;             - The stop timer is in RadioTimer.inc (dialog) and RadioSleep.inc. There is also what happens
;               when the PC goes to sleep and wakes up.
;             - Options > Touch mode (F9) shows larger controls for fingers, see RadioTouch.inc for the main
;               window and RadioTouchDlg.inc for the dialogs.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)        ;Load OOP files and OS related objects

% include &MacPath&DlgTmpl.inc                          ;XMenu needs it
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\Richedit.inc
% include &IncPath&Windows\Uxtheme.inc
% include &IncPath&Windows\winhttp.inc
% include &IncPath&Windows\sspi.inc
% include &IncPath&Windows\schannel.inc
% include &IncPath&Windows\shlwapi.inc
include Bass\Bass.inc

% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Uxtheme.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\winhttp.lib
% includelib &LibPath&Windows\DnsAPI.lib
% includelib &LibPath&Windows\gdiplus.lib
if TARGET_BITNESS eq 64
  includelib Bass\x64\bass.lib
else
  includelib Bass\x86\bass.lib
endif

;Load or build the following objects
MakeObjects Primer, Stream, WinPrimer, Window
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection, XWCollection
MakeObjects Dialog, DialogModal, DialogModalIndirect, DialogModeless, TextView
MakeObjects SimpleImageList, MaskedImageList, MsgInterceptor, XMenu
MakeObjects WinApp, DlgApp

include Radio_Globals.inc                               ;Application globals
include RadioTranslate.inc                              ;Texts in several languages
include RadioCountries.inc                              ;Country names and codes
include RadioMarks.inc                                  ;Check boxes for the DPI
include RadioOutput.inc                                 ;Sound devices
include RadioPlayer.inc                                 ;BASS player object
include RadioFinder.inc                                 ;Search of new addresses
include RadioCastNet.inc                                ;Google Cast: network
include RadioRelay.inc                                  ;AAC stations that start slowly
include RadioLogo.inc                                   ;Logos of the stations for the TV
include RadioSongs.inc                                  ;Titles of the station while the TV plays
include RadioCast.inc                                   ;Google Cast: TV or speaker
include RadioTitle.inc                                  ;Artist and song
include RadioSearch.inc                                 ;Search of new stations
include RadioAbout.inc                                  ;About dialog
include RadioAddress.inc                                ;Dialog for an own address
include RadioTimer.inc                                  ;Stop timer dialog
include RadioXMenu.inc                                  ;Menus with icons
include RadioDisplay.inc                                ;Display object
include RadioEqualizer.inc                              ;Equalizer dialog
include RadioOutputDlg.inc                              ;Output dialog
include RadioHistory.inc                                ;Recently played songs
include Radio_Main.inc                                  ;Application object
include Radio_More.inc                                  ;Application: new stations, add and remove
include RadioLayout.inc                                 ;Application: DPI and size of the monitor
include RadioMenu.inc                                   ;Application: menus and shortcuts
include RadioTV.inc                                     ;Application: playback on the TV
include RadioSleep.inc                                  ;Application: stop timer, sleep of the PC
include RadioCompact.inc                                ;Application: compact view, volume, on top
include RadioHeader.inc                                 ;Colors of the column titles
include RadioMute.inc                                   ;Application: mute
include RadioVolume.inc                                 ;Application: buttons beside the volume slider
include RadioSort.inc                                   ;Application: columns and sorting of the lists
include RadioView.inc                                   ;Application: the window opens as it was closed
include RadioFirst.inc                                  ;Application: first start without Radio.ini
include RadioList.inc                                   ;Application: new addresses for an older Radio.ini
include RadioLanguage.inc                               ;Application: selection of the language
include RadioTouch.inc                                  ;Application: touch mode
include RadioScroll.inc                                 ;Wide scroll bars for the touch mode
include RadioTouchDlg.inc                               ;Dialogs in the touch mode

.code
start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model
  invoke InitCommonControls

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize application
  OCall $ObjTmpl(Application)::Application.Run          ;Execute application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize application

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
