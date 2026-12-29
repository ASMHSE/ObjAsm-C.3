; ==================================================================================================
; Title:      ObjectCache_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Macro of GetObjectTemplate and GetAncestorID.
;               - Bitness and platform independent code.
; ==================================================================================================


externdef p1stOMD:POINTER

ObjectCacheSize equ 64                                  ;2^6, see the shr instruction

.data?
align ALIGN_DATA
ObjectCache POINTER ObjectCacheSize dup(?)              ;Last found objects

; --------------------------------------------------------------------------------------------------
; Macro:      FindObject
; Purpose:    Search the metadata of an object. A found address is saved in a small cache. It can be
;             used by several threads, because the ID of a saved address is always checked.
; Arguments:  eax = Object type ID, not zero.
;             Arg1: Label to jump to if the object was not found.
; Return:     xdx -> Object metadata.
;             xcx -> ETT count of the object. The IDs are stored in front of it.

FindObject macro NotFound:req
  local First, Next, Missing, Save, Found
if TARGET_BITNESS eq 32
  push ebx
  imul ebx, eax, 9E3779B1h                              ;;Distribute the IDs
  shr ebx, 26
  mov edx, ObjectCache[sizeof(POINTER)*ebx]
else
  imul r8d, eax, 9E3779B1h                              ;;Distribute the IDs
  shr r8d, 26
  lea r9, ObjectCache
  mov rdx, [r9 + sizeof(POINTER)*r8]
endif
  test xdx, xdx
  jz First
  mov xcx, [xdx + sizeof(POINTER) + sizeof(XWORD)]      ;;xcx -> DMT entry
  mov xcx, [xcx - sizeof(POINTER)]                      ;;xcx -> ETT count
  cmp eax, [xcx - 2*sizeof(DWORD)]
  je Found
First:
  mov xdx, p1stOMD                                      ;;Load first -> Object Metadata
  test xdx, xdx
  jz Missing
Next:
  mov xcx, [xdx + sizeof(POINTER) + sizeof(XWORD)]      ;;xcx -> DMT entry
  mov xcx, [xcx - sizeof(POINTER)]                      ;;xcx -> ETT count
  cmp eax, [xcx - 2*sizeof(DWORD)]                      ;;Check for matching object ID
  je Save
  mov xdx, [xdx]                                        ;;Move to next object metadata block
  test xdx, xdx
  jnz Next
Missing:
if TARGET_BITNESS eq 32
  pop ebx
endif
  jmp NotFound
Save:
if TARGET_BITNESS eq 32
  mov ObjectCache[sizeof(POINTER)*ebx], edx
else
  mov [r9 + sizeof(POINTER)*r8], rdx
endif
Found:
if TARGET_BITNESS eq 32
  pop ebx
endif
endm
