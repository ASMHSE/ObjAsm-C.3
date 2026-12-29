; ==================================================================================================
; Title:      NewObjInst_UEFI.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - Uses NewObjInst_X.inc with the scalar MemClone.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemUefi.cop

ProcName textequ <NewObjInst_UEFI>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  NewObjInst_UEFI
; Purpose:    Create an object instance from an object ID.
; Arguments:  Arg1: Object ID.
; Return:     eax -> New object instance or NULL if failed.

% include &ObjMemPath&Common\NewObjInst_X.inc

end
