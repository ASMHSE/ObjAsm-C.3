; ==================================================================================================
; Title:      RadixSortPtrI32.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - New code in RadixSort_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <RadixSortPtrI32>
KEY_TYPE equ 0                                          ;KEY_SIGNED
KEY_SIZE equ 4
SORT_POINTERS equ TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  RadixSortPtrI32
; Purpose:    Ascending sort of an array of POINTERs to structures containing a SDWORD key using a
;             modified "4 passes radix sort" algorithm.
; Arguments:  Arg1: -> Array of POINTERs.
;             Arg2: Number of POINTERs contained in the array.
;             Arg3: offset of the SDWORD key within the hosting structure.
;             Arg4: -> Memory used for the sorting process or NULL. The buffer size must be at least
;                   the size of the input array. If NULL, a memory chunk is allocated automatically.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Notes:      - Original code from r22.
;               http://www.asmcommunity.net/board/index.php?topic=24563.0
;             - Up to 40 members are sorted without additional memory.
; Links:      - http://www.codercorner.com/RadixSortRevisited.htm
;             - http://en.wikipedia.org/wiki/Radix_sort
;.
;.
;.               array                          structures
;.
;.          ---------------
;.         | addr Struc 1  | -------------------------------------> --------------  --
;.         |---------------|                                       |      ...     |   | Offset
;.         | addr Struc 2  | ---------------------> -------------- |--------------| <-
;.         |---------------|                       |      ...     || SDWORD Key 1 |
;.         |    ...        |                       |--------------||--------------|
;.         |---------------|          ..           | SDWORD Key 2 ||      ...     |
;.         |               |                       |--------------| --------------
;.         |---------------|                       |      ...     |
;.         | addr Struc N  | -----> --------------  --------------
;.          ---------------        |      ...     |
;.                                 |--------------|
;.                                 | SDWORD Key N |
;.                                 |--------------|
;.                                 |      ...     |
;.                                  --------------
;.

% include &ObjMemPath&Common\RadixSort_X.inc

end
