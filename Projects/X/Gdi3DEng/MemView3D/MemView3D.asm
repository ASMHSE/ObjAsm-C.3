; ==================================================================================================
; Title:      MemView3D.asm
; Author:     G. Friedrich
; Version:    0.1.0
; Purpose:    ObjAsm MemView3D: shows the memory of a running program as a landscape.
; Notes:      Version 0.1.0, December 2026
;               - First prototype.
;             - Every ridge is a kind of memory: a heap, private blocks of a similar size, stacks, shared
;               memory, mapped files, programs and DLLs. The front edge is the present, the past is
;               behind it. A leak is a ridge that climbs toward the viewer.
;             - The other program is only read. It is opened without the right to write.
;             - Built on the D3RasterCamera object of the Gdi3DEng project: no DirectX or OpenGL, all
;               pixels are calculated with SSE2 on all processor cores.
;             - The process ID or the name of a program can be given in the command line.
;             - Keys and mouse: F1 in the program, see also HelpLines in MemView3D_Main.inc.
;             - LeakTest in the folder of the same name loses memory on purpose, to try MemView3D.
;             - To build the 32 bit version change WIN64 to WIN32 in the SysSetup line. It can only read
;               32 bit programs, the 64 bit version reads both.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)

% include &COMPath&COM.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\dwmapi.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\shellapi.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\Tlhelp32.inc

% includelib &LibPath&Windows\dwmapi.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\GdiPlus.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\Psapi.lib
% includelib &LibPath&Windows\ntdll.lib

;Build the following objects
MakeObjects Primer, Stream, DiskStream
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection
MakeObjects WinPrimer, Window, Button, Hyperlink, Dialog, DialogModal, DialogAbout
MakeObjects WinApp, SdiApp
MakeObjects Vector, DWordVector, SortedDwordVector
MakeObjects D3Engine, D3RasterCamera

include MemView3D_Globals.inc                           ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc ;Scaling of the monitor
include MemView3D_Math.inc                              ;Vectors and other small macros
include MemView3D_Scan.inc                              ;Reads the memory map, history
include MemView3D_List.inc                              ;Running programs
include MemView3D_Land.inc                              ;Drawing
include MemView3D_Main.inc                              ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
