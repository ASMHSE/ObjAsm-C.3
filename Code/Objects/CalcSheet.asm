; ==================================================================================================
; Title:      CalcSheet.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for CalcSheet object.
; Notes:      Version C.1.0, January 2027
;             - Initial release.
; ==================================================================================================


% include Objects.cop
% include &MacPath&fMath.inc


;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects HashMap

;Add here the file that defines the object(s) to be included in the library
MakeObjects CalcSheet

end
