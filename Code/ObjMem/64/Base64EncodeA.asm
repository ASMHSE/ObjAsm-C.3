; ==================================================================================================
; Title:      Base64EncodeA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by Base64EncodeA_SCL, Base64EncodeA_SSE2 and Base64EncodeA_AVX2.
;                 ObjMem.inc selects one of them for the base name Base64EncodeA.
;               - Only the symbol Base64EncodeA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

Base64EncodeA_SCL proto :PTR, :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64EncodeA
; Purpose:    Encode a data stream using the BASE64 algorithm. The output stream contains only
;             characters from the specified alphabet (BASE64_DEFAULT_ALPHABET, BASE64_URL_ALPHABET)
; Arguments:  Arg1: -> Input data buffer.
;             Arg2: Input data size in BYTEs.
;             Arg3: Character alphabet used to encode the data. If NULL, BASE64_DEFAULT_ALPHABET
;                   is used. BASE64_URL_ALPHABET can be used to encode URL content.
; Return:     rax -> Buffer containing the encoded data. When no longer needed, it should be
;                    released using MemFree.
;             ecx = Encoded data size in BYTEs, always a multiple of 4*sizeof(CHRA)
; Links:      https://en.wikipedia.org/wiki/Base64
;             https://datatracker.ietf.org/doc/html/rfc4648
; Note:       No ZTC is added to the encoded buffer.

OPTION PROC:NONE

.code
align 16
Base64EncodeA proc p1:PTR, p2:DWORD, p3:PTR
  jmp Base64EncodeA_SCL
Base64EncodeA endp

OPTION PROC:DEFAULT

end
