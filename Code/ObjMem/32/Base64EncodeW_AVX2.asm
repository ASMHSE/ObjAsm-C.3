; ==================================================================================================
; Title:      Base64EncodeW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <Base64EncodeW_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  Base64EncodeW_AVX2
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

% include &ObjMemPath&Common\Base64Encode_TX.inc

end
