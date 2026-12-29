; ==================================================================================================
; Title:      MStrNewFromStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;               - Bitness neutral code.
;               - String type neutral code (ProcName is set by the including module).
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrLength textequ @CatStr(<StrLength>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$MStrNewFromMem textequ @CatStr(<MStrNewFromMem>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromStr
; Purpose:    Create a new dynamic MStr and copy a regular zero terminated string to the payload.
; Arguments:  Arg1: Minimal payload size in bytes.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (empty MStr).
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       dUsed includes the ZTC. The free payload space is at least
;             MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond the requested size.

.code
align ALIGN_CODE
ProcName proc uses xbx xsi dMinSize:DWORD, pSrcStr:PSTRING
if TARGET_BITNESS eq 32
  mov ebx, dMinSize
  mov esi, pSrcStr
else
  mov ebx, ecx
  mov rsi, rdx
endif
  .if xsi == NULL
    invoke $MStrNewFromMem, ebx, NULL, 0
    MStrAddZTC                                          ;Empty string
    ret
  .endif
  invoke $StrLength, xsi                                ;eax = chars without the ZTC
  lea eax, [sizeof(CHR)*eax + sizeof(CHR)]              ;Bytes including the ZTC
  invoke $MStrNewFromMem, ebx, xsi, eax
  ret
ProcName endp
