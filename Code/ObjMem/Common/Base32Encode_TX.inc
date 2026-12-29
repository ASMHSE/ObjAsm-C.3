; ==================================================================================================
; Title:      Base32Encode_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2024.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - 5 BYTEs are converted in one step.
; ==================================================================================================


externdef BASE32_DEFAULT_ALPHABET:CHRA

; --------------------------------------------------------------------------------------------------
; Procedure:  Base32Encode
; Purpose:    Encode a data stream using the BASE32 algorithm. The output stream contains only
;             characters from the specified alphabet (BASE32_DEFAULT_ALPHABET, BASE32_URL_ALPHABET)
; Arguments:  Arg1: -> Input data buffer.
;             Arg2: Input data size in BYTEs.
;             Arg3: Character alphabet used to encode the data. If NULL, BASE32_DEFAULT_ALPHABET
;                   is used. BASE32_HEX_ALPHABET can be used to encode special content.
; Return:     xax -> Buffer containing the encoded data. When no longer needed, it should be
;                    released using MemFree.
;             ecx = Encoded data size in BYTEs, always a multiple of 8*sizeof(CHR)
; Links:      https://en.wikipedia.org/wiki/Base32
;             https://datatracker.ietf.org/doc/html/rfc4648
; Note:       No ZTC is added to the encoded buffer.
;
; Layout:
;                    ---------------------------------------
; Remaninder = 0    |   A   |   B   |   C   |   D   |   E   |
;                   |---------------------------------------
; 8R0               | a  | b  | c  | d  | e  | f  | g  | h  |
;                    ---------------------------------------
;                    ---------------------------------------
; Remaninder = 2    |   A   |   B   |   C   |   D   |XXXXXXX|   Data (X: don't touched BYTE)
;                   |---------------------------------------|
; 6R2               | a  | b  | c  | d  | e  | f  | g  | =  |   Output chars ('=' padding)
;                    ---------------------------------------
;                    ---------------------------------------
; Remaninder = 4    |   A   |   B   |   C   |XXXXXXX|XXXXXXX|
;                   |---------------------------------------|
; 4R4               | a  | b  | c  | d  | e  | =  | =  | =  |
;                    ---------------------------------------
;                    ---------------------------------------
; Remaninder = 1    |   A   |   B   |XXXXXXX|XXXXXXX|XXXXXXX|
;                   |---------------------------------------
; 3R1               | a  | b  | c  | d  | =  | =  | =  | =  |
;                    ---------------------------------------
;                    ---------------------------------------
; Remaninder = 3    |   A   |XXXXXXX|XXXXXXX|XXXXXXX|XXXXXXX|
;                   |---------------------------------------
; 1R3               | a  | b  | =  | =  | =  | =  | =  | =  |
;                    ---------------------------------------

BASE32_PADDING equ '='

;Write a character. The value are the 5 bits of eax that begin at bit Shift. xbx -> alphabet
B32Char macro Index:req, Shift:req
  mov ecx, eax
  if Shift ne 0
    shr ecx, Shift
  endif
  if Shift ne 27
    and ecx, 31
  endif
  movzx ecx, BYTE ptr [xbx + xcx]
  mov [xdi + Index*sizeof(CHR)], $SubReg(ecx, sizeof(CHR))
endm

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pDataBuffer:POINTER, dDataSize:DWORD, pAlphabet:POINTER
  local pEncodedDataBuffer:POINTER, dEncodedDataSize:DWORD, dCount:DWORD, bLast[8]:BYTE

if TARGET_BITNESS eq 32
  mov esi, pDataBuffer
  mov eax, dDataSize
  mov ebx, pAlphabet
else
  mov rsi, rcx
  mov eax, edx
  mov rbx, r8
endif
  test xsi, xsi
  jz @@Fail
  test eax, eax
  jz @@Fail
  mov dCount, eax
  add eax, 4
  mov edx, 0CCCCCCCDh
  mul edx
  shr edx, 2                                            ;edx = number of groups of 5 BYTEs
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shl edx, 4
else
  shl edx, 3
endif
  mov dEncodedDataSize, edx
  MemAlloc dEncodedDataSize
  test xax, xax
  jz @@Fail
  mov pEncodedDataBuffer, xax
  mov xdi, xax
  test xbx, xbx
  jnz @F
  lea xbx, BASE32_DEFAULT_ALPHABET
@@:
  sub dCount, 5
  jb @@Last
align ALIGN_CODE
@@Next:
  mov eax, [xsi]                                        ;BYTEs 0 to 3
  mov edx, [xsi + 1]                                    ;BYTEs 1 to 4
  bswap eax
  bswap edx
  B32Char 0, 27
  B32Char 1, 22
  B32Char 2, 17
  B32Char 3, 12
  mov eax, edx
  B32Char 4, 15
  B32Char 5, 10
  B32Char 6, 5
  B32Char 7, 0
  add xsi, 5
  add xdi, 8*sizeof(CHR)
  sub dCount, 5
  jae @@Next
@@Last:
  add dCount, 5
  jz @@Done

; ----- Last 1 to 4 BYTEs -----
  xor eax, eax
  mov DWORD ptr bLast[0], eax
  mov DWORD ptr bLast[4], eax
  mov ecx, dCount
@@:
  mov al, [xsi + xcx - 1]
  mov bLast[xcx - 1], al
  sub ecx, 1
  jnz @B
  mov eax, DWORD ptr bLast[0]
  mov edx, DWORD ptr bLast[1]
  bswap eax
  bswap edx
  B32Char 0, 27
  B32Char 1, 22
  B32Char 2, 17
  B32Char 3, 12
  mov eax, edx
  B32Char 4, 15
  B32Char 5, 10
  B32Char 6, 5
  mov eax, BASE32_PADDING
  mov ecx, dCount
  mov [xdi + 7*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  cmp ecx, 4
  jae @@Done
  mov [xdi + 6*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  mov [xdi + 5*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  cmp ecx, 3
  jae @@Done
  mov [xdi + 4*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  cmp ecx, 2
  jae @@Done
  mov [xdi + 3*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
  mov [xdi + 2*sizeof(CHR)], $SubReg(eax, sizeof(CHR))
@@Done:
  mov xax, pEncodedDataBuffer
  mov ecx, dEncodedDataSize
  ret

@@Fail:
  xor eax, eax
  xor ecx, ecx
  ret
ProcName endp
