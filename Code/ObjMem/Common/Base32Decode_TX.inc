; ==================================================================================================
; Title:      Base32Encode_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2023.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, October 2024
;               - Decode table added.
;               - Bug corrections.
;             Version C.1.2, December 2026
;               - 8 characters are converted in one step.
;               - Data without padding is accepted. Before, more characters than available were
;                 read if their number was not a multiple of 8.
; ==================================================================================================


externdef BASE32_DEFAULT_DECODE_TABLE:BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  Base32Decode
; Purpose:    Decode a CHR stream using the BASE32 algoritm.
; Arguments:  Arg1: -> Encoded CHR data buffer.
;             Arg2: Encoded data size in BYTEs. The padding characters may be missing.
;             Arg3: Decode table. If NULL, BASE32_DEFAULT_DECODE_TABLE is used.
;                   BASE32_HEX_DECODE_TABLE can be used to decode special content.
; Return:     xax -> Decoded data. When no longer needed, it should be freed using MemFree.
;             ecx = Decoded data size in BYTEs.
;             On error, xax and ecx are zero.
; Links:      https://en.wikipedia.org/wiki/Base32
;             https://datatracker.ietf.org/doc/html/rfc4648
;
; Layout:
;                    ---------------------------------------
;                   | a  | b  | c  | d  | e  | f  | g  | h  |
;                   |---------------------------------------
;                   |   A   |   B   |   C   |   D   |   E   |
;                    ---------------------------------------
;                    ---------------------------------------
;                   | a  | b  | c  | d  | e  | f  | g  | =  |   Input chars (= means 3Dh)
;                   |---------------------------------------
;                   |   A   |   B   |   C   |   D   |           Output data
;                    -------------------------------
;                    ---------------------------------------
;                   | a  | b  | c  | d  | e  | =  | =  | =  |
;                   |---------------------------------------
;                   |   A   |   B   |   C   |
;                    -----------------------
;                    ---------------------------------------
;                   | a  | b  | c  | d  | =  | =  | =  | =  |
;                   |---------------------------------------
;                   |   A   |   B   |
;                    ---------------
;                    ---------------------------------------
;                   | a  | b  | =  | =  | =  | =  | =  | =  |
;                   |---------------------------------------
;                   |   A   |
;                    -------

BASE32_PADDING equ '='
B32_END_MASK   equ 10110100b                            ;Allowed character counts: 2, 4, 5, 7
B32_STORE_MASK equ 110110100b                           ;A BYTE is complete after 2, 4, 5, 7, 8

;Load character Index and convert it to its value. In: xbx -> table. Reg32 < 0 if it is invalid.
B32Value macro Reg32:req, Index:req
  movzx Reg32, CHR ptr [xsi + (Index)*sizeof(CHR)]
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    cmp Reg32, 255
    ja @@Group
  endif
  movsx Reg32, BYTE ptr [xbx + $SubReg(Reg32, @WordSize)]
endm

;Convert 4 characters to 20 bits
B32Get4 macro Reg32:req, Index:req
  B32Value Reg32, Index
  B32Value ecx, Index + 1
  shl Reg32, 5
  or Reg32, ecx
  B32Value ecx, Index + 2
  shl Reg32, 5
  or Reg32, ecx
  B32Value ecx, Index + 3
  shl Reg32, 5
  or Reg32, ecx
endm

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pEncDataBuffer:POINTER, dEncDataSize:DWORD, pDecodeTable:POINTER
  local pDecodedDataBuffer:POINTER, dCount:DWORD, dBytes:DWORD, dBits:DWORD

if TARGET_BITNESS eq 32
  mov esi, pEncDataBuffer
  mov eax, dEncDataSize
  mov ebx, pDecodeTable
else
  mov rsi, rcx
  mov eax, edx
  mov rbx, r8
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr eax, 1                                            ;Size in BYTEs -> character count
endif
  test xsi, xsi
  jz @@Fail
  test eax, eax
  jz @@Fail
  mov dCount, eax
  shr eax, 3
  lea eax, [xax + 4*xax + 5]
  mov dBytes, eax
  MemAlloc dBytes
  test xax, xax
  jz @@Fail
  mov pDecodedDataBuffer, xax
  mov xdi, xax
  test xbx, xbx
  jnz @F
  lea xbx, BASE32_DEFAULT_DECODE_TABLE
@@:
  sub dCount, 8
  jb @@Last
align ALIGN_CODE
@@Next:
  B32Get4 eax, 0
  B32Get4 edx, 4
  mov ecx, eax
  or ecx, edx
  js @@Group                                            ;Padding or invalid character
  shl eax, 12
  mov ecx, edx
  shr edx, 8
  or eax, edx
  bswap eax
  mov [xdi], eax
  mov [xdi + 4], cl
  add xsi, 8*sizeof(CHR)
  add xdi, 5
  sub dCount, 8
  jae @@Next
@@Last:
  add dCount, 8
  jnz @@Tail                                            ;Characters without padding
@@Done:
  mov xax, pDecodedDataBuffer
  mov xcx, xdi
  sub xcx, xax                                          ;ecx = decoded data size
  ret

; ----- Group with padding or an invalid character, or the last 1 to 7 characters -----
@@Group:
  mov dCount, 8
@@Tail:
  xor eax, eax                                          ;Collected bits
  xor edx, edx                                          ;Character index
@@NextChar:
  cmp edx, dCount
  je @@CheckEnd
  movzx ecx, CHR ptr [xsi]
  add xsi, sizeof(CHR)
  cmp ecx, BASE32_PADDING
  je @@CheckEnd
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  cmp ecx, 255
  ja @@Error
endif
  movsx ecx, BYTE ptr [xbx + xcx]
  test ecx, ecx
  js @@Error
  shl eax, 5
  or eax, ecx
  lea ecx, [xdx + 4*xdx + 5]                            ;Number of bits of all characters
  and ecx, 7                                            ;ecx = bits behind the last full BYTE
  add edx, 1
  mov dBits, B32_STORE_MASK
  bt dBits, edx
  jnc @@NextChar
  mov dBytes, eax
  shr eax, cl
  mov [xdi], al
  mov eax, dBytes
  add xdi, 1
  jmp @@NextChar
@@CheckEnd:
  mov eax, B32_END_MASK
  bt eax, edx                                           ;The end is allowed after 2, 4, 5 and 7
  jc @@Done
@@Error:
  MemFree pDecodedDataBuffer
@@Fail:
  xor eax, eax
  xor ecx, ecx
  ret
ProcName endp
