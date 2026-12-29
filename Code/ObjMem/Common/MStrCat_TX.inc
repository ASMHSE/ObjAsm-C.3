; ==================================================================================================
; Title:      MStrCat_TX.inc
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
; ==================================================================================================


$MStrNew textequ @CatStr(<MStrNew>, %SIMD_SUFFIX)
$MStrNewFromMem textequ @CatStr(<MStrNewFromMem>, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCat
; Purpose:    Concatenate 2 MStr's.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source MStr. It can be the same as the destination MStr.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       If the destination MStr is writable and has enough capacity, the operation is done
;             in place.
;             If the destination MStr is dynamic and writable but has not the capacity to hold
;             the concatenated string, it is replaced by a new MemBlock (all flags are kept) and
;             the old one is freed. The old pointer becomes invalid.
;             Otherwise (not writable, or writable but not dynamic and too short), a new dynamic
;             MStr with the necessary capacity is allocated. The destination is left unchanged.
;             Always continue with the returned pointer: p = MStrCat(p, x).

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDstMStrPayload:PSTRING, pSrcMStrPayload:PSTRING
  local dDstBytes:DWORD, pTmpPayload:POINTER

  ?mov ecx, pDstMStrPayload
  ?mov edx, pSrcMStrPayload
  mov xdi, xcx                                          ;xdi -> destination payload
  mov xsi, xdx                                          ;xsi -> source payload
  m2z pTmpPayload
  .if xsi == xdi
    ;Self-concatenation: append a temporary copy, since the destination may be modified or freed
    invoke $MStrNew, 0, xsi
    test xax, xax
    jz @@Exit
    mov xsi, xax
    mov pTmpPayload, xax
  .endif

  mov eax, [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed
  sub eax, sizeof(CHR)                                  ;Exclude the ZTC
  .if CARRY?
    xor eax, eax                                        ;Uninitialized payload => empty string
  .endif
  mov dDstBytes, eax                                    ;Destination content size without ZTC
  mov ebx, [xsi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed  ;ebx = source size incl. ZTC
  add eax, ebx                                          ;eax = required payload size

  .ifBitSet [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags, MBF_WRITABLE
    cmp eax, [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dSize
    jbe @@Append                                        ;Enough capacity => append in place
  .endif

  ;New MemBlock with the necessary capacity, holding the destination content without ZTC
  invoke $MStrNewFromMem, eax, xdi, dDstBytes
  test xax, xax
  jz @@Exit
  movzx ecx, [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags
  and ecx, MBF_WRITABLE or MBF_DYNAMIC
  .if ecx == MBF_WRITABLE or MBF_DYNAMIC
    ;Dynamic & writable destination => the new MemBlock replaces it
    mov cx, [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags
    mov [xax - MEMBLOCK_HEADER_SIZE].MemBlockHeader.wFlags, cx  ;Keep application-specific flags
    xchg xax, xdi                                       ;xdi -> new payload, xax -> old payload
    invoke MemBlockFree, xax
  .else
    mov xdi, xax
  .endif

@@Append:
  mov ecx, dDstBytes
  lea eax, [ecx + ebx]
  mov [xdi - MEMBLOCK_HEADER_SIZE].MemBlockHeader.dUsed, eax
  invoke $MemClone, addr [xdi + xcx], xsi, ebx          ;Copy source incl. ZTC
  mov xax, xdi

@@Exit:
  .if pTmpPayload != NULL
    mov xdi, xax
    invoke MemBlockFree, pTmpPayload
    mov xax, xdi
  .endif
  ret
ProcName endp
