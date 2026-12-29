; ==================================================================================================
; Title:      NewObjInst_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;               - Bitness and Platform independent code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  NewObjInst / NewObjInst_UEFI
; Purpose:    Create an object instance from an object ID.
; Arguments:  Arg1: Object ID.
; Return:     xax -> New object instance or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi dObjectID:DWORD
  invoke GetObjectTemplate, dObjectID                   ;xax -> Template, ecx = Template size
  .if xax != NULL
    mov xsi, xax
    mov ebx, ecx
    MemAlloc ebx
    .if xax != NULL
      mov xdi, xax
      invoke $MemClone, xax, xsi, ebx
      mov xax, xdi                                      ;xax -> new instance
    .endif
  .endif
  ret
ProcName endp
