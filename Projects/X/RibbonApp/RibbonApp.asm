; ==================================================================================================
; Title:      RibbonApp.asm
; Author:     G. Friedrich
; Version:    1.3.0
; Purpose:    ObjAsm Ribbon Application.
; Link:       https://msdn.microsoft.com/en-us/library/windows/desktop/dd316924(v=vs.85).aspx
; Notes:      Version 1.0.0, October 2017
;               - Initial release.
;             Version 1.1.0, December 2026
;               - Ribbon framework released in WM_DESTROY, ribbon load failure reported.
;               - Commands are posted and only executed for UI_EXECUTIONVERB_EXECUTE.
;               - WM_QUERYENDSESSION handled separately, Home command, resource leak fixes.
;             Version 1.2.0, December 2026
;               - Extended with the features of the Windows ribbon samples: text view with font
;                 control, mini toolbar and documents, drawing view with galleries, combo boxes and
;                 color pickers, application modes, recent documents, split and help buttons.
;             Version 1.3.0, December 2026
;               - Ribbon settings (quick access toolbar, minimized state) saved, keyboard shortcuts
;                 shown in the tooltips, pinned recent documents, dark mode, printing and page setup,
;                 spinner, editable zoom value and own group layouts.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU);, DEBUG(WND, ResGuard)

% include &MacPath&fMath.inc
% include &MacPath&BStrings.inc                         ;BSTR support
% include &COMPath&COM.inc
% include &IncPath&Windows\sGUID.inc

% include &IncPath&Windows\shellapi.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\propkeydef.inc
% include &IncPath&Windows\propsys.inc
% include &IncPath&Windows\commdlg.inc
% include &IncPath&Windows\richedit.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\oleauto.inc
% include &IncPath&Windows\Uxtheme.inc
% include &IncPath&Windows\dwmapi.inc

% includelib &LibPath&Windows\Shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\Comdlg32.lib
% includelib &LibPath&Windows\Advapi32.lib
% includelib &LibPath&Windows\Uxtheme.lib
% includelib &LibPath&Windows\dwmapi.lib

% include &COMPath&UIRibbon.inc

.const
DefGUID IID_NULL, %sGUID_NULL
DefGUID IID_IUnknown, %sIID_IUnknown
DefGUID IID_IDispatch, %sIID_IDispatch

DefGUID CLSID_UIRibbonFramework, %sCLSID_UIRibbonFramework
DefGUID IID_IUIApplication, %sIID_IUIApplication
DefGUID IID_IUICommandHandler, %sIID_IUICommandHandler
DefGUID IID_IUIFramework, %sIID_IUIFramework
DefGUID IID_IUIRibbon, %sIID_IUIRibbon
DefGUID IID_IUICollection, %sIID_IUICollection
DefGUID IID_IUIContextualUI, %sIID_IUIContextualUI
DefGUID IID_IUISimplePropertySet, %sIID_IUISimplePropertySet
DefGUID CLSID_UIRibbonImageFromBitmapFactory, %sCLSID_UIRibbonImageFromBitmapFactory
DefGUID IID_IUIImageFromBitmap, %sIID_IUIImageFromBitmap
DefGUID IID_IPropertyStore, %sIID_IPropertyStore

.code
;Load or build the following objects
MakeObjects Primer, Stream, Collection, DataCollection
MakeObjects WinPrimer, Window, Button, Hyperlink
MakeObjects Dialog, DialogModal, DialogAbout
MakeObjects WinApp, SdiApp
MakeObjects COM_Primers, Ribbon

include RibbonApp_Globals.inc
include RibbonApp_Main.inc

start proc
  SysInit

  ResGuard_Start
  invoke CoInitialize, 0                                ;The ribbon framework requires an STA
  .if SUCCEEDED(eax)                                    ;S_OK or S_FALSE
    invoke InitCommonControls

    DbgClearAll
    OCall $ObjTmpl(Application)::Application.Init
    OCall $ObjTmpl(Application)::Application.Run
    OCall $ObjTmpl(Application)::Application.Done

    invoke CoUninitialize
  .else
    invoke MessageBox, 0, $OfsCStr("COM could not be initialized."), offset szAppTitle, \
                       MB_OK or MB_ICONERROR
  .endif

  ResGuard_Show
  ResGuard_Stop

  SysDone

  invoke ExitProcess, 0
start endp

end
