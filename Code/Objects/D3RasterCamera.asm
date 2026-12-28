; ==================================================================================================
; Title:      D3RasterCamera.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm compilation file for D3RasterCamera object.
; Notes:      Version C.1.0, December 2026
;             - Initial release.
; ==================================================================================================


% include Objects.cop

% include &MacPath&fMath.inc

;Add here all files that build the inheritance path and referenced objects
LoadObjects Primer
LoadObjects Stream
LoadObjects DiskStream
LoadObjects Collection, SortedCollection, SortedDataCollection, DataCollection
LoadObjects Vector, DWordVector, SortedDwordVector
LoadObjects D3Engine

;Add here the file that defines the object(s) to be included in the library
MakeObjects D3RasterCamera

end
