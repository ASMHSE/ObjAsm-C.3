; ==================================================================================================
; Title:      ColorComboBox.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for ColorComboBox object.
; Notes:      Version C.1.0, December 2026
;             - Initial release.
; ==================================================================================================


% include Objects.cop

;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects WinPrimer
LoadObjects Button

;Add here the file that defines the object(s) to be included in the library
MakeObjects ColorComboBox

end
