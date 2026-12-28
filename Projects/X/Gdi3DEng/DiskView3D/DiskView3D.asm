; ==================================================================================================
; Title:      DiskView3D.asm
; Author:     G. Friedrich
; Version:    0.5.0
; Purpose:    ObjAsm DiskView3D: shows a drive or a folder as a city.
; Notes:      Version 0.5.0, December 2026
;               - The window, the texts and the distances follow the scaling of the monitor, see
;                 Common\DpiWindow.inc.
;               - High contrast (H), switched on automatically by a high contrast theme of Windows.
;             Version 0.4.2, December 2026
;               - The whole picture is shown after F11 and other changes of the size.
;             Version 0.4.1, December 2026
;               - Several threads read the disk.
;             Version 0.4.0, December 2026
;               - The city follows changes on local drives, see DiskView3D_Update.inc.
;               - F5 reads only the folder that is shown.
;             Version 0.3.0, December 2026
;               - Menus with icons, see DiskView3D_Menu.inc.
;             Version 0.2.0, December 2026
;               - Path and buttons in the upper bar can be clicked, Ctrl+Home goes to the first level.
;             - Districts are folders, buildings are files. A larger file has a higher building and
;               more ground, the color shows the type or the age.
;             - The program only lists the files. It never deletes, moves or changes one.
;             - Built on the D3RasterCamera object of the Gdi3DEng project: no DirectX or OpenGL, all
;               pixels are calculated with SSE2 on all processor cores.
;             - The folder to show can be given in the command line or dropped on the window.
;             - Keys and mouse: F1 in the program, see also HelpLines in DiskView3D_Main.inc.
;             - DiskView3D_Textures.py in the folder Res made the texture.
;             - To build the 32 bit version change WIN64 to WIN32 in the SysSetup line.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)

% include &COMPath&COM.inc
% include &MacPath&fMath.inc
% include &MacPath&DlgTmpl.inc                          ;XMenu needs it
% include &IncPath&Windows\dwmapi.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\shellapi.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\shlobj_core.inc

% includelib &LibPath&Windows\dwmapi.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\GdiPlus.lib
% includelib &LibPath&Windows\Msimg32.lib

;Build the following objects
MakeObjects Primer, Stream, DiskStream
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection
MakeObjects WinPrimer, Window, Button, Hyperlink, Dialog, DialogModal, DialogModalIndirect, DialogAbout
MakeObjects SimpleImageList, MaskedImageList, MsgInterceptor, XMenu
MakeObjects WinApp, SdiApp
MakeObjects Vector, DWordVector, SortedDwordVector
MakeObjects D3Engine, D3RasterCamera

include DiskView3D_Globals.inc                          ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
include DiskView3D_Math.inc                             ;Vectors
include DiskView3D_Disk.inc                             ;Reads the folders
include DiskView3D_Update.inc                           ;Follows changes on the disk
include DiskView3D_City.inc                             ;Layout and drawing
include DiskView3D_Menu.inc                             ;Menus with icons
include DiskView3D_Main.inc                             ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
