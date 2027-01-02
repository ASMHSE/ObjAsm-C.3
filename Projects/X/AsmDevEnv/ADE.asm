; ==================================================================================================
; Title:      ADE.asm
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment.
; Notes:      Version 1.0.0, November 2024
;               - Initial release.
; Features:
;   - Syntax highlighting
;   - Text highlighting of selected word
;   - Clipboard functions (Cut, Copy, Paste, Delete)
;   - Zoom in/out
;   - Block, Insert and Overwrite modes
;   - Touch gestures (Pan & Zoom)
;   - Horizontal mouse wheel support
;   - File formats (ANSI, WIDE, UFT-8, UTF-16-BOM)
;   - Line termination (CR, LF, CRLF, NULL)
;   - Save/SaveAs new style dialog
;   - Load new style dialog
;   - Drag & Drop, It automatically detects the file content and selects the best template.
;   - Control Keys
;   - Search modeless dialog (Dynamic Layout)
;   - General menu languages (English, German, Italian, Russian, Spanish)
;   - Toolbars (File, Edit, Window)
;   - Statusbar Information
;   - Ini-file configuration
;   - SEH protection
;   - Find and Replace functionality
;   - ChildWnd magnetic snapping
;   - 32 and 64-bit release versions
;   - Fast loading (~100MB/s) and rendering
;   - WM_QUERYENDSESSION logic
;   - File.New now has the option to select the editor template
;   - Same functionality for the "New" toolbar button using a drop down button.
;   - Editor templates: MASM, Resource & Plain Text. Each template has its own settings in the ini file
;   - Information in the status bar what the application thinks it is editing
;   - Tooltips for the toolbars
;   - GetThemeBitmap, BeginBufferedAnimation
;   - Per monitor DPI aware (PerMonitorV2 manifest, ADE_Dpi.inc): fonts, icons, toolbars,
;     statusbar, Solution Manager, editors and frames follow the DPI of the monitor
;
; ==================================================================================================

;Command line option:
;  ADE.exe MySolution.adesln MySolution.inc:123
;  ADE.exe MyProject.adeprj Source\Main.asm:45:10
;  ADE.exe MyWork.adewsp
;
;  How each argument is handled (in the order given):
;
;  Workspace: a .adewsp closes the current workspace (a changed named one is saved) and loads it,
;    with its solution, editors and window layout. Put it first: it replaces what earlier
;    arguments opened. Files after it are opened in addition.
;  Solution or project: a .adesln opens the solution, and a .adeprj adds the project to it.
;  File: any other argument opens in an editor. It may end with :line or :line:column, both counting from 1.
;  The column counts characters and is limited to the line length.
;  Drive letters such as C:\... are not mistaken for a line number.
;  File not found: if a file isn't found and was given without a path, ADE searches the open solution's
;    projects for a file with that name, ignoring case. So MySolution.inc:123 works even when the current
;    directory is somewhere else. That's why the solution should come before the file on the command line.
;  Jumping: the editor unfolds the line if it's inside a fold, scrolls it into view, places the cursor
;    there and takes the focus.
;  Visual Resource Editor --> ResEd

; Issues
; MDI Child has a rounded corner on the top, but only in this project.

; New Features:
; Capture output window
; API argument suggestion
; AI integration using an Antrophic API using the existin lua interface
;  https://platform.claude.com/docs/de/api/overview


;Note: comment $$RegCntMM = 0 in system.inc

%include @Environ(OBJASM_PATH)\\Code\\Macros\\Model.inc ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU), DEBUG(WND, INFO);, ResGuard)  ;Load OOP files and OS related objects
;Note: don't use ANSI_STRING for this project

% include &MacPath&StringF.inc
% include &MacPath&DlgTmpl.inc                          ;Dialog Template macros for XMenu
% include &MacPath&ConstDiv.inc
% include &MacPath&fMath.inc
% include &MacPath&LDLL.inc
% include &MacPath&MemBlock.inc
% include &MacPath&MStr.inc
% include &COMPath&COM.inc

;Lua is linked statically (no Lua DLL). LUA_DLL_IMPORT must not be defined, otherwise the
;  Lua API is called through __imp_ pointers that only an import library provides.

% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\UxTheme.lib
% includelib &LibPath&Windows\Comdlg32.lib
% includelib &LibPath&Windows\Shell32.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\GdiPlus.lib                ;NeoSpinner (pictures)
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Lua\release\Lua551s.lib            ;Static Lua 5.5.1, built without default libs
% includelib &LibPath&PCRE2\PCRE2_1049S&TARGET_STR_AFFIX&.lib  ;Static PCRE2 (Find dialog). Must precede ucrt.lib
% includelib &LibPath&Windows\ucrt.lib                   ;CRT of Lua and PCRE2 (malloc, free). Must precede MSVCRT.lib
% includelib &LibPath&Windows\winhttp.lib
% includelib &LibPath&Windows\Crypt32.Lib

% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\UxTheme.inc
% include &IncPath&Windows\vsstyle.inc
% include &IncPath&Windows\WinUser.inc
% include &IncPath&Windows\commdlg.inc
% include &IncPath&Windows\Richedit.inc
% include &IncPath&Windows\IImgCtx.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\OleCtl.inc                  ;Pixelmap
% include &IncPath&Windows\ShellApi.inc
% include &IncPath&Windows\ShObjIDL.inc
% include &IncPath&Windows\winhttp.inc
% include &IncPath&Windows\dpapi.inc
% include &IncPath&Windows\ShTypes.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\Shlobj.inc

;LUA support
% include &IncPath&Lua\luaconf551.inc
% include &IncPath&Lua\lua551.inc
% include &IncPath&Lua\lualib551.inc
% include &IncPath&Lua\lauxlib551.inc
% include &IncPath&PCRE2\PCRE2_1049.inc                 ;Regular expressions (Find dialog)
% includelib &LibPath&Windows\MSVCRT.lib                ;Only what ucrt.lib lacks (memcpy, memmove). Never malloc/free:
                                                        ;  mixing the msvcrt.dll and ucrt heaps crashes
% includelib &LibPath&Windows\UUID.lib                  ;Requested by PCRE2 (default library)

if TARGET_BITNESS eq 32
% include &MacPath&Exception32.inc
  SEH_FRAME textequ <>
else
% include &MacPath&Exception64.inc
  SEH_FRAME textequ <FRAME:EHandler>
endif

sCLSID_FileOpenDialog   textequ   <DC1C5A9C-E88A-4DDE-A5A1-60F82A20AEF7>
sCLSID_FileSaveDialog   textequ   <C0B4E2F3-BA21-4773-8DBA-335EC946EB8B>
sIID_IFileDialog2       textequ   <61744FC7-85B5-4791-A9B0-272276309B13>
sIID_IShellItem         textequ   <43826d1e-e718-42ee-bc55-a1e261c37bfe>

.const
DefGUID IID_NULL, %sGUID_NULL
DefGUID IID_IUnknown, %sIID_IUnknown
DefGUID CLSID_FileOpenDialog, %sCLSID_FileOpenDialog
DefGUID CLSID_FileSaveDialog, %sCLSID_FileSaveDialog
DefGUID IID_IFileOpenDialog, %sIID_IFileOpenDialog
DefGUID IID_IFileSaveDialog, %sIID_IFileSaveDialog
DefGUID IID_IFileDialog2, %sIID_IFileDialog2
DefGUID IID_IDropTarget, %sIID_IDropTarget
DefGUID IID_IShellItem, %sIID_IShellItem
DefGUID IID_ADE_IImageList, <46EB5926-582E-4017-9FDF-E8998DAA0950>   ;SHGetImageList

.code
;Item characters of XMenu.inc. The menus use NeoMenu, which has the same format
MENU_CHAR_SIDEBAR       equ   "*"
MENU_CHAR_LITERAL       equ   "|"
MENU_CHAR_RESOURCE      equ   "$"
MENU_CHAR_RADIO         equ   "o"
MENU_CHAR_CHECK         equ   "#"
MENU_CHAR_SHORTCUT      equ   "~"
MENU_CHAR_SEPARATOR     equ   "-"

;Load or build the following objects
LoadObjects Primer, Stream, DiskStream, Json
LoadObjects Collection, SortedCollection, DataCollection, SortedDataCollection
MakeObjects StrCollection                               ;Alias of StrCollectionA/W, has no library of its own
LoadObjects WinPrimer, Window, Dialog, DialogModal, DialogModeless
LoadObjects SimpleImageList, MaskedImageList
LoadObjects MsgInterceptor, DialogModalIndirect, Magnetism, Image
LoadObjects XWCollection, TextView
LoadObjects WinApp, MdiApp
LoadObjects COM_Primers, StopWatch
MakeObjects Pixelmap, PixelCanvas                       ;NeoUX, used by the debugger window
MakeObjects NeoAccess, NeoTheme, NeoPopupMenu, NeoWindow, NeoApp, NeoMenu, NeoControl, NeoButton, NeoTooltip, NeoEdit
MakeObjects NeoLabel, NeoCheckBox, NeoRadioButton, NeoDialog, NeoMessageBox
;Controls of the dialogs, see ADE_NeoDialog.inc
MakeObjects NeoGroupBox, NeoScrollBar, NeoMemo, NeoItems, NeoList, NeoPopup, NeoComboBox, NeoHotKey
MakeObjects NeoScrollView, NeoHeader, NeoListView, NeoTab, NeoTreeView, NeoBar, NeoStatusBar
MakeObjects NeoToolbar, NeoToolDialog, NeoRebar, NeoGripper, NeoSplitter
MakeObjects NeoAnimation, NeoSpinner                    ;ADE_GitHub.inc
MakeObjects NeoDocTab, NeoDockMark, NeoDockFrame, NeoDockBar, NeoDockSplit, NeoDock

include ADE_NCStaticThemes.inc
include ADE_DbgEng.inc                                  ;Debugger engine interfaces
include ADE_Globals.inc                                 ;Application globals
include ADE_Frame.inc                                   ;Main window: NeoWindow as MDI frame
include ADE_NeoDialog.inc                               ;Dialogs with Neo controls
include ADE_NeoControls.inc                             ;Statusbar, toolbars and rebar
include ADE_Main.inc                                    ;Application objects

start proc SEH_FRAME                                    ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  ;Elevated helper of the File associations dialog ("/ADEASSOC ..."): no window, just the work
  invoke AssocHelperRun                                 ;ADE_FileAssoc.inc
  .if eax != -1
    SysDone
    invoke ExitProcess, eax
  .endif
;  DbgClearAll

;  ResGuard_Start
  invoke InitCommonControls
  invoke OleInitialize, NULL                            ;Calls CoInitializeEx(COINIT_APARTMENTTHREADED)
  invoke AddVectoredExceptionHandler, TRUE, offset AdeCrashVectored   ;Crash in a callback of Windows
  if DEBUGGING eq FALSE
    invoke SetExceptionMessage, NULL, NULL, offset AdeCrashBackup   ;Saves the changed files first
  else
    invoke SetUnhandledExceptionFilter, offset AdeCrashBackup   ;Returns 0 = EXCEPTION_CONTINUE_SEARCH
  endif

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize application
  OCall $ObjTmpl(Application)::Application.Run          ;Execute application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize application

  invoke FoldArrowsDone                                 ;ADE_EditorView_1.inc
  invoke OleUninitialize
;  ResGuard_Show
;  ResGuard_Stop

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, EXIT_SUCCESS                      ;Exit program returning EXIT_SUCCESS to the OS
start endp

end
