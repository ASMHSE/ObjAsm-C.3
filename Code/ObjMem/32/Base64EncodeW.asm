; ==================================================================================================
; Title:      Base64EncodeW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by Base64EncodeW_SCL, Base64EncodeW_SSE2 and Base64EncodeW_AVX2.
;                 ObjMem.inc selects one of them for the base name Base64EncodeW.
;               - Only the symbol Base64EncodeW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

Base64EncodeW_SCL proto :PTR, :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64EncodeW
; Purpose:    Encode a data stream using the BASE64 algorithm. The output stream contains only
;             characters from the specified alphabet (BASE64_DEFAULT_ALPHABET, BASE64_URL_ALPHABET)
; Arguments:  Arg1: -> Input data buffer.
;             Arg2: Input data size in BYTEs.
;             Arg3: Character alphabet used to encode the data. If NULL, BASE64_DEFAULT_ALPHABET
;                   is used. BASE64_URL_ALPHABET can be used to encode URL content.
; Return:     eax -> Buffer containing the encoded data. When no longer needed, it should be
;                    released using MemFree.
;             ecx = Encoded data size in BYTEs, always a multiple of 4*sizeof(CHRW)
; Links:      https://en.wikipedia.org/wiki/Base64
;             https://datatracker.ietf.org/doc/html/rfc4648
; Note:       No ZTC is added to the encoded buffer.

OPTION PROC:NONE

.code
align 16
Base64EncodeW proc p1:PTR, p2:DWORD, p3:PTR
  jmp Base64EncodeW_SCL
Base64EncodeW endp

OPTION PROC:DEFAULT

end
