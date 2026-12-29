; ==================================================================================================
; Title:      RadixSortUI32.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - New code in RadixSort_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <RadixSortUI32>
KEY_TYPE equ 1                                          ;KEY_UNSIGNED
KEY_SIZE equ 4
SORT_POINTERS equ FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  RadixSortUI32
; Purpose:    Ascending sort of an array of DWORDs using the "4 passes radix sort" algorithm.
; Arguments:  Arg1: -> Array of DWORDs.
;             Arg2: Number of DWORDs contained in the array.
;             Arg3: -> Memory used for the sorting process or NULL. The buffer size must be at least
;                   the size of the input array. If NULL, a memory chunk is allocated automatically.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Notes:      - Original code from r22.
;               http://www.asmcommunity.net/board/index.php?topic=24563.0
;             - Up to 40 members are sorted without additional memory.
; Links:      - http://www.codercorner.com/RadixSortRevisited.htm
;             - http://en.wikipedia.org/wiki/Radix_sort

% include &ObjMemPath&Common\RadixSort_X.inc

end
