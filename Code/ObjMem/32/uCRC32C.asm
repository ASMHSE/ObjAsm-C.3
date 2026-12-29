; ==================================================================================================
; Title:      uCRC32C.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, March 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - New code in CRC32C_XP.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <uCRC32C>

; --------------------------------------------------------------------------------------------------
; Procedure:  uCRC32C
; Purpose:    Compute the CRC-32C (Castagnoli), using the polynomial 11EDC6F41h from an unaligned
;             memory block.
; Arguments:  Arg1: -> Unaligned memory block.
;             Arg2: Memory block size in BYTEs.
; Return:     eax = CRC32C.

% include &ObjMemPath&Common\CRC32C_XP.inc

end
