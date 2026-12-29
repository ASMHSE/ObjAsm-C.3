; ==================================================================================================
; Title:      RadixSortPtrF64.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - New code in RadixSort_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <RadixSortPtrF64>
KEY_TYPE equ 2                                          ;KEY_FLOAT
KEY_SIZE equ 8
SORT_POINTERS equ TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  RadixSortPtrF64
; Purpose:    Ascending sort of an array of POINTERs to structures containing a
;             double precision float (REAL8) key using a modified "8 passes radix sort" algorithm.
; Arguments:  Arg1: -> Array of POINTERs.
;             Arg2: Number of POINTERs contained in the array.
;             Arg3: offset of the REAL8 key within the hosting structure.
;             Arg4: -> Memory used for the sorting process or NULL. The buffer size must be at least
;                   the size of the input array. If NULL, a memory chunk is allocated automatically.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Notes:      - Up to 40 members are sorted without additional memory.
; Links:      - http://www.codercorner.com/RadixSortRevisited.htm
;             - http://en.wikipedia.org/wiki/Radix_sort
;.
;.
;.               array                          structures
;.
;.          ---------------
;.         | addr Struc 1  | -----------------------------------> -------------  --
;.         |---------------|                                     |      ...    |   | Offset
;.         | addr Struc 2  | --------------------> ------------- |-------------| <-
;.         |---------------|                      |      ...    || REAL8 Key 1 |
;.         |    ...        |                      |-------------||-------------|
;.         |---------------|         ...          | REAL8 Key 2 ||      ...    |
;.         |               |                      |-------------| -------------
;.         |---------------|                      |      ...    |
;.         | addr Struc N  | -----> -------------  -------------
;.          ---------------        |      ...    |
;.                                 |-------------|
;.                                 | REAL8 Key N |
;.                                 |-------------|
;.                                 |      ...    |
;.                                  -------------
;.

% include &ObjMemPath&Common\RadixSort_X.inc

end
