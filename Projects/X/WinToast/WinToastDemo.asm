; ==================================================================================================
; Title:      WinToastDemo.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Demo of the WinToast object: Windows toast notifications through WinRT.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The button "Hide and show toast" hides the window first, so that the program has no
;               taskbar button and no icon in the notification area when the toast appears.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU);, DEBUG(WND) ;Load OOP files and OS related objects

% include &COMPath&COM.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\shlwapi.inc

% includelib &LibPath&Windows\Shell32.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\runtimeobject.lib

.const
align ALIGN_DATA
DefGUID IID_NULL, %sGUID_NULL
DefGUID IID_IUnknown, %sIID_IUnknown

;Load or build the following objects
MakeObjects Primer, Stream, Collection, DataCollection, COM_Primers
MakeObjects WinPrimer, Window, Dialog
MakeObjects WinApp, DlgApp
MakeObjects WinToast

include WinToastDemo_Globals.inc                        ;Application globals
include WinToastDemo_Main.inc                           ;Application object

.code
start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  invoke CoInitializeEx, 0, COINIT_APARTMENTTHREADED or COINIT_DISABLE_OLE1DDE
  .if SUCCEEDED(eax)
    OCall $ObjTmpl(Application)::Application.Init       ;Initialize application
    OCall $ObjTmpl(Application)::Application.Run        ;Execute application
    OCall $ObjTmpl(Application)::Application.Done       ;Finalize application
    invoke CoUninitialize
  .else
    invoke MessageBox, 0, $OfsCStr("COM initialization failed."), offset szAppTitle, \
                       MB_OK or MB_ICONERROR
  .endif

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
