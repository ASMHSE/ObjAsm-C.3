; ==================================================================================================
; Title:      BinCharTableA_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - 4 characters for each value of 4 bits.
; ==================================================================================================


externdef BinCharTableA:CHRA

.const
align ALIGN_DATA
BinCharTableA \
  db "0000", "0001", "0010", "0011"
  db "0100", "0101", "0110", "0111"
  db "1000", "1001", "1010", "1011"
  db "1100", "1101", "1110", "1111"
