; ==================================================================================================
; Title:      MStrMid_TX.inc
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


$MStrNewFromMem textequ @CatStr(<MStrNewFromMem>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrMid
; Purpose:    Extract a subMStr from an MStr.
; Arguments:  Arg1: -> Source MStr.
;             Arg2: From position (0 = first char). If negative, the counting starts from the end
;                   (-1 = last char).
;             Arg3: Character count. Use MSTR_ALL to get the rest of the MStr.
; Return:     xax -> New dynamic MemBlock.bPayload or NULL if failed.
;             If the range is outside the source, an empty MStr is returned.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pSrcMStrPayload:PSTRING, sdFromChar:SDWORD, dCharCount:DWORD
if TARGET_BITNESS eq 32
  mov esi, pSrcMStrPayload
  mov eax, sdFromChar
  mov ebx, dCharCount
else
  mov rsi, rcx
  mov eax, edx
  mov ebx, r8d
endif
  mov ecx, [xsi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
  sub ecx, sizeof(CHR)                                  ;Exclude the ZTC
  .if CARRY?
    xor ecx, ecx
  .endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1
endif
  ;ecx = source length in chars
  .if SDWORD ptr eax < 0
    add eax, ecx                                        ;Start index counted from the end
    .if SDWORD ptr eax < 0
      neg eax                                           ;eax = chars before the first char
      cmp ebx, eax
      jbe @@Empty                                       ;Range ends before the first char
      sub ebx, eax                                      ;Drop the chars before the first char
      xor eax, eax
    .endif
  .endif
  ;eax = start index >= 0, ebx = count >= 0
  cmp eax, ecx
  jae @@Empty
  mov edx, ecx
  sub edx, eax                                          ;edx = chars available from start
  .if ebx > edx
    mov ebx, edx
  .endif
  test ebx, ebx
  jz @@Empty

  lea xsi, [xsi + sizeof(CHR)*xax]                      ;xsi -> first char to copy
  lea edi, [sizeof(CHR)*ebx]                            ;edi = byte count without ZTC
  lea ecx, [edi + sizeof(CHR)]                          ;Minimal size with room for the ZTC
  invoke $MStrNewFromMem, ecx, xsi, edi
  MStrAddZTC
  ret

@@Empty:
  invoke $MStrNewFromMem, sizeof(CHR), NULL, 0
  MStrAddZTC
  ret
ProcName endp
