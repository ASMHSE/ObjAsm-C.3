; ==================================================================================================
; Title:      NeoSheet.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for NeoSheet object.
; Notes:      Version C.1.0, January 2027
;             - Initial release.
; ==================================================================================================


% include Objects.cop

;Required by Pixelmap
% include &COMPath&COM.inc
% include &COMPath&COM_Dispatch.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\olectl.inc
% include &IncPath&Windows\CommCtrl.inc

;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects MemoryStream
LoadObjects HashMap
LoadObjects CalcSheet
LoadObjects Collection
LoadObjects DataCollection
LoadObjects WinPrimer
LoadObjects Pixelmap
LoadObjects PixelCanvas
LoadObjects NeoTheme
LoadObjects NeoPopupMenu
LoadObjects NeoWindow
LoadObjects COM_Primers
LoadObjects NeoAccess
LoadObjects NeoControl
LoadObjects NeoScrollBar
LoadObjects NeoScrollView
LoadObjects NeoHeader
LoadObjects NeoListView
LoadObjects NeoGrid

;Add here the file that defines the object(s) to be included in the library
MakeObjects NeoSheet

end
