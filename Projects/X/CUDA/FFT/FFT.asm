; ==================================================================================================
; Title:      FFT.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm CUDA demo: spectrum of a test signal with an FFT computed on the GPU.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Signal and spectrum are shown with the ObjAsm charts (ChartWnd, ChartXYSeries).
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU);, DEBUG(WND)            ;Load OOP files and OS related objects

% include &MacPath&fMath.inc
% include &MacPath&ConstDiv.inc
% include &MacPath&StringF.inc
% include &IncPath&Windows\CommCtrl.inc

% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\OleAut32.lib

include ..\Common\CudaDriver.inc
include ..\Common\CudaText.inc
include ..\Common\CudaDib.inc

;Load or build the following objects
MakeObjects Primer, Stream, Collection, DataCollection
MakeObjects WinPrimer, Window
MakeObjects WinApp, SdiApp
MakeObjects Array, Chart, ChartXY                       ;Charts
MakeObjects ..\Common\CudaContext

include FFT_Globals.inc                          ;Application globals
include FFT_Main.inc                             ;Application object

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
