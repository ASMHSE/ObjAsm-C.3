; ==================================================================================================
; Title:      TextViewControls.asm
; Author:     G. Friedrich
; Version:    1.2.0
; Purpose:    ObjAsm TextView Controls demo application.
; Notes:      Version 1.0.0, April 2020
;               - Initial release.
;             Version 1.1.0, November 2026
;               - Progress bar prototypes added: block characters (TXT callback) and a drawn
;                 bar (DRAW callback), animated with a timer.
;               - More simulated controls: toggle switch, rating, slider, tabs, status LED, box and
;                 breadcrumb. State dependent styles use one entry per look, the hidden looks get
;                 an empty text.
;               - Renamed to "TextView Controls". Two column layout: control name and control.
;               - ALT + mouse wheel zooms (TextView.dZoomKeys = TVZK_ALT), the menu is not
;                 activated afterwards.
;               - Help text in the caption.
;             Version 1.2.0, November 2026
;               - Controls made of glyphs of an embedded font: "OA Controls" (Res\OAControls.ttf), a
;                 subset of Bootstrap Icons (MIT License) with 36 control glyphs, stored as RCDATA
;                 resource and loaded with AddFontMemResourceEx. No font installation needed.
;                 Switches, check box, radio buttons, rating, tree expander, spin box, pager,
;                 drop-down list, status, password and search field, sort, pin, info. Their looks and
;                 click actions are table driven (GlyphLooks, GlyphActions).
;               - All fonts are embedded or part of Windows: "OA Mono" (subset of Cascadia Mono,
;                 OFL) and "OA Blocks" (subset of DejaVu Sans Mono) replace the installed fonts,
;                 Wingdings 2 (Microsoft Office) is replaced by "OA Controls".
;               - CTRL + mouse wheel zooms (TextView.dZoomKeys = TVZK_CONTROL), was ALT + mouse
;                 wheel. CONTROL + 0 resets the zoom (was ALT + BACKSPACE).
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc
SysSetup OOP, WIN64, ANSI_STRING, CPU(SSE2, FPU);, DEBUG(WND)

% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\Comctl32.lib

% include &COMPath&COM.inc                              ;COM basic support
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\IImgCtx.inc
% include &IncPath&Windows\richedit.inc

;Load or build the following objects
MakeObjects Primer, Stream, WinPrimer
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection, XWCollection
MakeObjects Window, Button, Hyperlink, Dialog, DialogModal, DialogAbout, Image
MakeObjects WinApp, SdiApp
MakeObjects TextView

include TextViewControls_Globals.inc
include TextViewControls_Main.inc

.code
start proc
  SysInit
  DbgClearAll
  DbgText "Hello"
  OCall $ObjTmpl(Application)::Application.Init
  OCall $ObjTmpl(Application)::Application.Run
  OCall $ObjTmpl(Application)::Application.Done
  SysDone
  invoke ExitProcess, 0
start endp

end
