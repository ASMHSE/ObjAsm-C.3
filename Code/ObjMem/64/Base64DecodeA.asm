; ==================================================================================================
; Title:      Base64DecodeA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by Base64DecodeA_SCL, Base64DecodeA_SSE2 and Base64DecodeA_AVX2.
;                 ObjMem.inc selects one of them for the base name Base64DecodeA.
;               - Only the symbol Base64DecodeA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

Base64DecodeA_SCL proto :PTR, :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64DecodeA
; Purpose:    Decode a CHRA stream using the BASE64 algoritm.
; Arguments:  Arg1: -> Encoded CHRA data buffer.
;             Arg2: Encoded data size in BYTEs (padding may be missing).
;             Arg3: Decode table. If NULL, BASE64_DEFAULT_DECODE_TABLE is used.
;                   BASE64_URL_DECODE_TABLE can be used to decode URL content.
; Return:     rax -> Decoded data. When no longer needed, it should be freed using MemFree.
;             ecx = Decoded data size in BYTEs.
;             On error, rax and ecx are zero.
; Links:      https://en.wikipedia.org/wiki/Base64
;             https://datatracker.ietf.org/doc/html/rfc4648

OPTION PROC:NONE

.code
align 16
Base64DecodeA proc p1:PTR, p2:DWORD, p3:PTR
  jmp Base64DecodeA_SCL
Base64DecodeA endp

OPTION PROC:DEFAULT

end
