; ==================================================================================================
; Title:      DiskAtlas.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm DiskAtlas: shows where the space of a drive or folder goes.
; Notes:      Version C.1.0, December 2026
;               - First release.
;             - Based on DiskView3D: districts are folders, buildings are files. A larger file has a
;               higher building and more ground. The 3D view, the tree of the disk and the thread that
;               follows changes come from there: the files DiskView3D_xxx.inc are copies.
;             - The window is made with the NeoUX objects: light and dark mode, high contrast, touch
;               size, scaling for each monitor, panes that can be moved.
;             - The program only lists the files. It never deletes, moves or changes one.
;             - The folder to show can be given in the command line or dropped on the window.
;             - Settings: %APPDATA%\DiskAtlas.ini
;             - To build the 32 bit version change WIN64 to WIN32 in the SysSetup line.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)

;Required by Pixelmap
% include &COMPath&COM.inc
% include &COMPath&COM_Dispatch.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\olectl.inc

;Required by NeoMenu
% include &MacPath&DlgTmpl.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\dwmapi.inc
% include &IncPath&Windows\shellapi.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\shlobj_core.inc
% include &IncPath&Windows\ShObjIDL.inc

% includelib &LibPath&Windows\dwmapi.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\UUID.lib
% includelib &LibPath&Windows\GdiPlus.lib

;Load or build the following objects
MakeObjects Primer, Stream, DiskStream, Collection, DataCollection, StrCollectionW
MakeObjects SortedCollection, SortedDataCollection, Vector, DWordVector, SortedDWordVector
MakeObjects WinPrimer, Window, Dialog, DialogModal
PIXELMAP_AVX2 equ FALSE                                 ;Not used, see Pixelmap.inc
MakeObjects Pixelmap, PixelCanvas
MakeObjects SimpleImageList, MaskedImageList, MsgInterceptor, DialogModalIndirect
MakeObjects COM_Primers, NeoAccess
MakeObjects NeoTheme, NeoPopupMenu, NeoWindow, NeoApp, NeoControl, NeoButton, NeoScrollBar
MakeObjects NeoMenu
MakeObjects NeoCheckBox, NeoItems, NeoTab, NeoDialog, NeoAbout
MakeObjects NeoLabel, NeoEdit, NeoMessageBox, NeoTooltip
MakeObjects NeoScrollView, NeoHeader, NeoListView
MakeObjects NeoBar, NeoStatusBar, NeoToolbar, NeoProgress
MakeObjects NeoDocTab, NeoSegments, NeoPathBar
MakeObjects NeoDockMark, NeoDockFrame, NeoDockBar, NeoSplitter, NeoDockSplit, NeoDock
MakeObjects D3Engine, D3RasterCamera

include DiskAtlas_Globals.inc                           ;Application globals
include DiskView3D_Math.inc                             ;Vectors
include DiskView3D_Disk.inc                             ;Reads the folders
include DiskView3D_Update.inc                           ;Follows changes on the disk
include DiskView3D_City.inc                             ;Layout and drawing of the blocks
include DiskAtlas_Text.inc                              ;Texts and colors
include DiskAtlas_View.inc                              ;3D view
include DiskAtlas_Start.inc                             ;Start page
include DiskAtlas_Panes.inc                             ;Details and file types
include DiskAtlas_Main.inc                              ;Application object

.code
start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize application
  OCall $ObjTmpl(Application)::Application.Run          ;Execute application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize application

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
