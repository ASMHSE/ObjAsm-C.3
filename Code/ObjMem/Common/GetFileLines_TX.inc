; ==================================================================================================
; Title:      GetFileLines_TX.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2026
;               - Bug corrected: the list was reallocated for each further line if MemReAlloc
;                 had enlarged it in place.
;             Version C.1.1, December 2020
;               - Completely reworked and 64-bit version added.
;             Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.3, December 2026
;               - ANSI and WIDE, SCL, SSE2 and AVX2 code. It replaces GetFileLines_AX.inc.
;               - Larger file buffer, the list grows by its own size and is cut to the used size
;                 at the end.
; ==================================================================================================



SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif

GFL_BUFFER_SIZE equ 10000h                              ;BYTEs read in one step
GFL_LIST_SIZE   equ PAGESIZE                            ;Initial size, doubled if needed

if SIMD_BYTES eq 0
  GFL_STEP equ @WordSize                                ;Data BYTEs checked at the same time
elseif SIMD_BYTES eq 16
  GFL_STEP equ 32                                       ;2 x 16
else
  GFL_STEP equ 32
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  GFL_BITS equ 0Dh*(1 + 10000h)                         ;CR
  GFL_LOW  equ 7FFF7FFFh
else
  GFL_BITS equ 0D0D0D0Dh
  GFL_LOW  equ 7F7F7F7Fh
endif

if SIMD_BYTES ne 0
.const
align 16
GFL_CR       dd 8 dup(GFL_BITS)
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileLinesA / GetFileLinesW (_SCL, _SSE2, _AVX2)
; Purpose:    Return an array of line ending offsets of a text file.
; Arguments:  Arg1: File HANDLE.
; Return:     eax = Number of lines.
;             xcx -> Mem block containing an array of DWORD offsets in BYTEs.
;                    The user must dispose it using MemFree.
; Notes:      - Lines must be terminated with the character sequence 13, 10 (CRLF).
;             - The last line may not terminate with a CRLF.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi hFile:HANDLE
  local pList:POINTER, pListLimit:POINTER, dListSize:DWORD
  local pBuffer:POINTER, dFileOffset:DWORD, dBytesRead:DWORD, dDelta:DWORD
  local xLast:XWORD, xMask:XWORD, xLimit:POINTER

if TARGET_BITNESS eq 64
  mov hFile, rcx
endif
  xor eax, eax
  .if hFile == INVALID_HANDLE_VALUE
    xor ecx, ecx
    ret
  .endif
  mov pList, xax
  mov pBuffer, xax
  mov dFileOffset, eax
  mov dListSize, GFL_LIST_SIZE
  MemAlloc dListSize                                    ;Create the destination list
  test xax, xax
  jz @@Failed
  mov pList, xax
  mov xdi, xax                                          ;xdi -> next list entry
  add xax, GFL_LIST_SIZE - sizeof(DWORD)*(GFL_STEP + 1)
  mov pListLimit, xax                                   ;Behind it, there is no room for one step
  MemAlloc GFL_BUFFER_SIZE + GFL_STEP
  test xax, xax
  jz @@Failed
  mov pBuffer, xax

; ----- Read and check a data block -----
@@Read:
  invoke ReadFile, hFile, pBuffer, GFL_BUFFER_SIZE, addr dBytesRead, NULL
  mov ecx, dBytesRead
  test ecx, ecx
  jz @@EndOfFile
  mov xsi, pBuffer
  mov eax, dFileOffset
  sub eax, esi
  add eax, 2*sizeof(CHR)
  mov dDelta, eax                                       ;Address of a CR + dDelta = list entry
  add dFileOffset, ecx
  add xcx, xsi                                          ;xcx -> behind the last BYTE
  movzx eax, CHR ptr [xcx - sizeof(CHR)]                ;Remember the last character
  mov xLast, xax
  xor eax, eax
  ??Offset = 0
  repeat GFL_STEP/sizeof(DWORD)
    mov [xcx + ??Offset], eax                           ;Clear the rest of the last step
    ??Offset = ??Offset + sizeof(DWORD)
  endm
if SIMD_BYTES eq 0
  mov xLimit, xcx
  if TARGET_BITNESS eq 64
    mov r8, GFL_BITS*100000001h
    mov r9, GFL_LOW*100000001h
  endif
elseif SIMD_BYTES eq 16
  mov xLimit, xcx
  movdqu xmm2, XMMWORD ptr GFL_CR
else
  mov xLimit, xcx
  vmovdqu ymm2, YMMWORD ptr GFL_CR
endif
  mov edx, dDelta
align ALIGN_CODE
@@Next:
if SIMD_BYTES eq 0
  ;The highest bit of each character that is a CR is set in xbx
  if TARGET_BITNESS eq 32
    mov eax, [esi]
    xor eax, GFL_BITS
    mov ebx, eax
    and eax, GFL_LOW
    add eax, GFL_LOW
    or eax, ebx
    or eax, GFL_LOW
    cmp eax, -1
    jne @@Found
  else
    mov rax, [rsi]
    xor rax, r8
    mov rbx, rax
    and rax, r9
    add rax, r9
    or rax, rbx
    or rax, r9
    cmp rax, -1
    jne @@Found
  endif
elseif SIMD_BYTES eq 16
  movdqu xmm0, XMMWORD ptr [xsi]
  movdqu xmm1, XMMWORD ptr [xsi + 16]
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    pcmpeqw xmm0, xmm2
    pcmpeqw xmm1, xmm2
  else
    pcmpeqb xmm0, xmm2
    pcmpeqb xmm1, xmm2
  endif
  pmovmskb eax, xmm0
  pmovmskb ebx, xmm1
  shl ebx, 16
  or ebx, eax
  jnz @@Found
else
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    vpcmpeqw ymm0, ymm2, YMMWORD ptr [xsi]
  else
    vpcmpeqb ymm0, ymm2, YMMWORD ptr [xsi]
  endif
  vpmovmskb ebx, ymm0
  test ebx, ebx
  jnz @@Found
endif
@@Continue:
  add xsi, GFL_STEP
  cmp xsi, xLimit
  jb @@Next
if SIMD_BYTES eq 32
  vzeroupper
endif
  jmp @@Read

; ----- Store the line ends found in this step -----
align ALIGN_CODE
@@Found:
  cmp xdi, pListLimit
  ja @@Grow
@@Store:
if SIMD_BYTES eq 0
  not xax
  mov xbx, xax
endif
@@:
  bsf xax, xbx
if SIMD_BYTES eq 0
  shr eax, 3                                            ;BYTE index, W: upper BYTE of the character
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    and eax, -2
  endif
endif
  add eax, esi
  add eax, edx
  mov [xdi], eax
  add xdi, sizeof(DWORD)
  lea xax, [xbx - 1]
  and xbx, xax                                          ;Clear the lowest bit
if (SIMD_BYTES ne 0) and (TARGET_STR_TYPE eq STR_TYPE_WIDE)
  lea xax, [xbx - 1]                                    ;2 bits per character
  and xbx, xax
endif
  jnz @B
  jmp @@Continue

; ----- Double the list size -----
@@Grow:
if SIMD_BYTES eq 32
  vzeroupper
endif
  mov xMask, xax
  mov eax, dListSize
  add eax, eax
  mov dListSize, eax
  MemReAlloc pList, dListSize
  test xax, xax
  jz @@Failed
  sub xdi, pList
  mov pList, xax
  add xdi, xax
  mov ecx, dListSize
  lea xax, [xax + xcx - sizeof(DWORD)*(GFL_STEP + 1)]
  mov pListLimit, xax
if SIMD_BYTES eq 16
  movdqu xmm2, XMMWORD ptr GFL_CR
elseif SIMD_BYTES eq 32
  vmovdqu ymm2, YMMWORD ptr GFL_CR
elseif TARGET_BITNESS eq 64
  mov r8, GFL_BITS*100000001h
  mov r9, GFL_LOW*100000001h
endif
  mov edx, dDelta
  mov xax, xMask
  jmp @@Store

; ----- Add the last line if it doesn't end with a LF -----
@@EndOfFile:
  .if dFileOffset != 0
    mov xax, xLast
    .if eax != 10
      mov eax, dFileOffset
      mov [xdi], eax
      add xdi, sizeof(DWORD)
    .endif
  .endif
  MemFree pBuffer
  sub xdi, pList                                        ;edi = used BYTEs
  .if dListSize != GFL_LIST_SIZE
    MemReAlloc pList, edi                               ;Release the unused part of an enlarged list
    .if xax != NULL
      mov pList, xax
    .endif
  .endif
  mov eax, edi
  mov xcx, pList                                        ;xcx -> List
  shr eax, $Log2(sizeof(DWORD))                         ;eax = number of entries
  ret

@@Failed:
  .if pBuffer != NULL
    MemFree pBuffer
  .endif
  .if pList != NULL
    MemFree pList
  .endif
  xor eax, eax
  xor ecx, ecx
  ret
ProcName endp
