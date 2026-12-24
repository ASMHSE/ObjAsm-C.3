; ==================================================================================================
; Title:      PixelCanvasApp.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    Demo of the PixelCanvas object: clip stack, blits, raster operations, smooth lines.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Smooth animation: one frame per screen refresh, positions depend on the elapsed
;                 time, slow pictures move in fractions of a pixel.
;             Build:  Make.cmd [32|64]. Result: PixelCanvasApp32.exe or PixelCanvasApp64.exe.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
DEMO_SYSTEM textequ <WIN64>                             ;See BUILD_PRE.cmd
ifidn @Environ(PXC_DEMO_CFG), <32>
  DEMO_SYSTEM textequ <WIN32>
endif

if 0                                                    ;Not assembled: default targets for OA_TARGET.cmd
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)
endif
% SysSetup OOP, DEMO_SYSTEM, WIDE_STRING, CPU(SSE2, FPU)

% include &COMPath&COM.inc
% include &COMPath&COM_Dispatch.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\olectl.inc
% include &IncPath&Windows\dwmapi.inc

% includelib &LibPath&Windows\dwmapi.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\OleAut32.lib

;Build the following objects
MakeObjects Primer, Stream, DiskStream
MakeObjects WinPrimer, Window, Button, Hyperlink, Dialog, DialogModal, DialogAbout
MakeObjects WinApp, SdiApp
MakeObjects Pixelmap
MakeObjects PixelCanvas

include PixelCanvasApp_Globals.inc                      ;Include application globals
include PixelCanvasApp_Main.inc                         ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
