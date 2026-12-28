; ==================================================================================================
; Title:      LeakTest.asm
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm LeakTest: loses memory on purpose, to try MemView3D.
; Notes:      Version 1.0.0, December 2026
;               - First release.
;             - Three things happen at the same time:
;                 - Heap A: 100 KB are lost every 200 ms. MemView3D has to show it as a leak.
;                 - VirtualAlloc: a block of 256 KB is lost every 2 seconds. The same.
;                 - Heap B: 400 KB are used every 200 ms, but every 5 seconds all is given back. This is
;                   no leak.
;             - It stops to lose memory at 500 MB. The memory is free again when the program ends:
;               close the window or press Ctrl+C.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, CON64, WIDE_STRING

LEAK_LIMIT          equ   500*1024                      ;[KB]
SAW_STEPS           equ   25                            ;Steps until heap B gives everything back
SAW_BLOCKS          equ   40                            ;Blocks per step

include LeakTest_Shared.inc

.data?
SawList             POINTER   SAW_STEPS*SAW_BLOCKS dup(?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  WriteText
; Purpose:    Write a text to the console.
; Arguments:  Arg1: Console HANDLE.
;             Arg2: -> Text.
; Return:     Nothing.

WriteText proc hOut:HANDLE, pText:POINTER
  local dChars:DWORD, dDone:DWORD

  mov dChars, $32($invoke(lstrlen, pText))
  invoke WriteConsole, hOut, pText, dChars, addr dDone, NULL
  ret
WriteText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UseBlocks
; Purpose:    Allocate blocks of 10 KB and write into them.
; Arguments:  Arg1: Heap.
;             Arg2: Number of blocks.
;             Arg3: -> Places for the addresses, or NULL.
; Return:     Nothing.

UseBlocks proc uses xbx xdi, hHeap:HANDLE, dCount:DWORD, pList:POINTER
  mov ebx, dCount
  mov xdi, pList
  .while ebx != 0
    invoke HeapAlloc, hHeap, HEAP_ZERO_MEMORY, 10*1024
    .if xdi != NULL
      mov POINTER ptr [xdi], xax
      add xdi, sizeof POINTER
    .endif
    dec ebx
  .endw
  ret
UseBlocks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoseMemory
; Purpose:    Endless loop.
; Arguments:  None.
; Return:     Never.

LoseMemory proc uses xbx xdi
  local hOut:HANDLE, hLeak:HANDLE, hSaw:HANDLE, dLost:DWORD, cText[200]:CHR, dMega:DWORD

  mov hOut, $invoke(GetStdHandle, STD_OUTPUT_HANDLE)
  invoke WriteText, hOut, $OfsCStr("LeakTest loses memory on purpose. Ctrl+C ends it.", 13, 10)
  mov hLeak, $invoke(HeapCreate, 0, 0, 0)
  mov hSaw, $invoke(HeapCreate, 0, 0, 0)
  mov dLost, 0                                          ;[KB]
  xor ebx, ebx                                          ;Steps
  xor edi, edi                                          ;Steps of heap B
  .while TRUE
    .if dLost < LEAK_LIMIT
      invoke UseBlocks, hLeak, 10, NULL
      add dLost, 100
      mov eax, ebx
      xor edx, edx
      mov ecx, 10                                       ;10 steps = 2 seconds
      div ecx
      .if edx == 0
        invoke VirtualAlloc, NULL, 256*1024, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
        add dLost, 256
      .endif
    .endif
    imul eax, edi, SAW_BLOCKS*sizeof(POINTER)
    lea xcx, SawList
    add xax, xcx
    invoke UseBlocks, hSaw, SAW_BLOCKS, xax
    inc edi
    .if edi == SAW_STEPS
      mov edi, SAW_STEPS*SAW_BLOCKS
      .while edi != 0
        dec edi
        lea xax, SawList
        invoke HeapFree, hSaw, 0, POINTER ptr [xax + sizeof(POINTER)*xdi]
      .endw
    .endif
    mov eax, ebx
    xor edx, edx
    mov ecx, 5
    div ecx
    .if edx == 0
      mov eax, dLost
      shr eax, 10
      mov dMega, eax
      invoke wsprintf, addr cText, $OfsCStr(13, "Lost: %u MB "), dMega
      invoke WriteText, hOut, addr cText
    .endif
    invoke Sleep, 200
    inc ebx
  .endw
  ret
LoseMemory endp

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model
  invoke LoseMemory
  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0
start endp

end
