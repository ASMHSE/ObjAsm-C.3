; ==================================================================================================
; Title:      MStrCatStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;               - Bitness neutral code.
;               - String type neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
;               - Writable destination with enough capacity: the string is appended directly,
;                 without a temporary MStr.
; ==================================================================================================


$MStrNewFromStr textequ @CatStr(<MStrNewFromStr>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$MStrCat textequ @CatStr(<MStrCat>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$StrLength textequ @CatStr(<StrLength>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatStr
; Purpose:    Concatenate a regular zero terminated string to an MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (nothing is appended). It may point
;                   into the destination payload.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat. On failure the destination MStr is unchanged and remains valid.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDstMStrPayload:PSTRING, pSrcStr:PSTRING
if TARGET_BITNESS eq 32
  mov edi, pDstMStrPayload
  mov esi, pSrcStr
else
  mov rdi, rcx
  mov rsi, rdx
endif
  mov xax, xdi
  test xsi, xsi
  jz @@Exit                                             ;Nothing to append
  .ifBitSet [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags, MBF_WRITABLE
    invoke $StrLength, xsi
    mov ebx, eax                                        ;ebx = source size without ZTC
if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add ebx, ebx
endif
    mov ecx, [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
    sub ecx, sizeof(CHR)                                ;Exclude the ZTC
    .if CARRY?
      xor ecx, ecx                                      ;Uninitialized payload => empty string
    .endif
    lea eax, [ecx + ebx + sizeof(CHR)]                  ;eax = required payload size
    .if eax <= [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dSize
      ;The source can be a part of the destination. It ends at the ZTC, where the new text begins.
      ;So the ranges don't overlap, but the ZTC must be written at the end.
      mov [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, eax
      add xcx, xdi
      mov xdx, xsi
      lea xsi, [xcx + xbx]                              ;xsi -> new ZTC
      invoke $MemClone, xcx, xdx, ebx
      m2z CHR ptr [xsi]
      mov xax, xdi
      ret
    .endif
  .endif
  invoke $MStrNewFromStr, 0, xsi                        ;Temporary MStr (also covers overlapping)
  test xax, xax
  jz @@Exit
  mov xsi, xax
  invoke $MStrCat, xdi, xsi
  mov xbx, xax
  invoke MemBlockFree, xsi
  mov xax, xbx
@@Exit:
  ret
ProcName endp
