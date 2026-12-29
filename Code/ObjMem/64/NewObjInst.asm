; ==================================================================================================
; Title:      NewObjInst.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by NewObjInst_SCL, NewObjInst_SSE2 and NewObjInst_AVX.
;                 ObjMem.inc selects one of them for NewObjInst.
;               - Only the symbol NewObjInst is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

NewObjInst_SCL proto :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  NewObjInst
; Purpose:    Create an object instance from an object ID.
; Arguments:  Arg1: Object ID.
; Return:     rax -> New object instance or NULL if failed.

OPTION PROC:NONE

.code
align 16
NewObjInst proc p1:DWORD
  jmp NewObjInst_SCL
NewObjInst endp

OPTION PROC:DEFAULT

end
