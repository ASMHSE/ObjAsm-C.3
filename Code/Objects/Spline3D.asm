; ==================================================================================================
; Title:      Spline3D.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for Spline3D object.
; Notes:      Version C.1.0, December 2026
;             - Initial release.
; ==================================================================================================


% include Objects.cop

;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects Vector
LoadObjects Real4Vector
LoadObjects Spline

;Add here the file that defines the object(s) to be included in the library
MakeObjects Spline3D

end
