; ==================================================================================================
; Title:      NeoMenu.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for NeoMenu object.
; Notes:      Version C.1.0, December 2026
;             - Initial release.
; ==================================================================================================


% include Objects.cop

% include &MacPath&DlgTmpl.inc
% include &IncPath&Windows\CommCtrl.inc

;Required by Pixelmap
% include &COMPath&COM.inc
% include &COMPath&COM_Dispatch.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\olectl.inc

;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects Collection
LoadObjects DataCollection
LoadObjects WinPrimer
LoadObjects Pixelmap
LoadObjects PixelCanvas
LoadObjects NeoTheme
LoadObjects NeoPopupMenu
LoadObjects NeoWindow
LoadObjects Window
LoadObjects MsgInterceptor
LoadObjects Dialog
LoadObjects DialogModal
LoadObjects DialogModalIndirect
LoadObjects SimpleImageList
LoadObjects MaskedImageList

;Add here the file that defines the object(s) to be included in the library
MakeObjects NeoMenu

end
