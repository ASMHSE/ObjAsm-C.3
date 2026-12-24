; ==================================================================================================
; Title:      SplineDemo.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Demo of the Spline2D and Spline3D objects: B-spline and Catmull-Rom curves.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Build:  Make.cmd [32|64]. Result: SplineDemo32.exe or SplineDemo64.exe.
;             The spline objects are in Code\Objects: Spline.inc, Spline2D.inc and Spline3D.inc.
;             CPU(...) selects the SCL or SSE2 code of the splines, see Spline.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
DEMO_SYSTEM textequ <WIN64>                             ;See BUILD_PRE.cmd
ifidn @Environ(SPL_DEMO_CFG), <32>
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
MakeObjects Vector, Real4Vector
MakeObjects Spline, Spline2D, Spline3D

include SplineDemo_Globals.inc                          ;Include application globals
include SplineDemo_Main.inc                             ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
