; ==================================================================================================
; Title:      xLSLL.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of exclusive "Linear Simply Linked List" macros.
; Notes:      No sanity checks are performed by this set of macros!
;             Version C.1.0, October 2017
;               - Initial release.
; ==================================================================================================


;This structure describes the members stored in the "Linear Simply Linked List".
;Each member contains a pointer to the next member.
;
;
;
;   FirstMember -> xLSLL_ITEM_0
;                        |
;                        V
;                  xLSLL_ITEM_1
;                        |
;                        V
;                        .
;                        .
;                        .
;
;                        |
;                        V
;                  xLSLL_ITEM_N
;                        |
;                        V
;                      (NULL)
;


; ==================================================================================================

PxLSLL_ITEM typedef ptr xLSLL_ITEM
xLSLL_ITEM struc
  pLinkFwrd     PxLSLL_ITEM   ?                         ;-> Next member
xLSLL_ITEM ends

PxLSLL_CONTROL typedef ptr xLSLL_CONTROL
xLSLL_CONTROL struc
  pFirstMember  PxLSLL_ITEM   ?                         ;-> First member
  dLock         DWORD         ?                         ;List lock
xLSLL_CONTROL ends

; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Macro:      $$xLSLL_Lock / $$xLSLL_Unlock
; Purpose:    Acquire / release the list lock stored in the control structure.
; Arguments:  Arg1: Register -> xLSLL_CONTROL.
;             Arg2: Auxiliary register (any size, its 32-bit part is used).
; Note:       eax is trashed. While spinning, Sleep is called, which trashes the volatile registers.

$$xLSLL_Lock macro CtlReg:req, AuxReg:req
  local Spin, Locked
Spin:
  mov $SubReg(AuxReg, 4), 1
  xor eax, eax
  lock cmpxchg [CtlReg].xLSLL_CONTROL.dLock, $SubReg(AuxReg, 4)
  ht                                                    ;;Hint taken
  je Locked
  invoke Sleep, 0
  jmp Spin                                              ;;Keep spinning until the lock is released
Locked:
endm

$$xLSLL_Unlock macro CtlReg:req
  lock dec [CtlReg].xLSLL_CONTROL.dLock
endm

; --------------------------------------------------------------------------------------------------
; Macro:      xLSLL_InsertAfter
; Purpose:    Insert an object after another in the linked list.
; Arguments:  Arg1: Register -> xLSLL_CONTROL (holds the list lock).
;             Arg2: Register -> Member to insert after (can be the control structure to insert
;                   at the beginning of the list).
;             Arg3: Register -> Member to insert.
;             Arg4: Auxiliary register, default is xcx.
; Note:       - eax and AuxReg are trashed.
;             - CtlReg, RefReg and NewReg must be non volatile registers, since Sleep is called
;               while waiting for the lock.

xLSLL_InsertAfter macro CtlReg:req, RefReg:req, NewReg:req, AuxReg:=<xcx>
  $$xLSLL_Lock CtlReg, AuxReg
  m2m [NewReg].xLSLL_ITEM.pLinkFwrd, [RefReg].xLSLL_ITEM.pLinkFwrd, AuxReg
  mov [RefReg].xLSLL_ITEM.pLinkFwrd, NewReg
  $$xLSLL_Unlock CtlReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      xLSLL_RemoveAfter
; Purpose:    Remove a member from the linked list.
; Arguments:  Arg1: Register -> xLSLL_CONTROL (holds the list lock).
;             Arg2: Register -> Member to remove after (can be the control structure to remove
;                   the first member).
;             Arg3: Auxiliary register, default is xcx.
;             Arg4: Optional register that receives the removed member.
; Note:       - eax and AuxReg are trashed.
;             - CtlReg and RefReg must be non volatile registers, since Sleep is called while
;               waiting for the lock.
;             - A member must follow RefReg (no NULL check).

xLSLL_RemoveAfter macro CtlReg:req, RefReg:req, AuxReg:=<xcx>, RetReg:=<>
  $$xLSLL_Lock CtlReg, AuxReg
  ifb <RetReg>
    mov AuxReg, [RefReg].xLSLL_ITEM.pLinkFwrd
    m2m [RefReg].xLSLL_ITEM.pLinkFwrd, [AuxReg].xLSLL_ITEM.pLinkFwrd, AuxReg
  else
    mov RetReg, [RefReg].xLSLL_ITEM.pLinkFwrd           ;;Removed member
    m2m [RefReg].xLSLL_ITEM.pLinkFwrd, [RetReg].xLSLL_ITEM.pLinkFwrd, AuxReg
  endif
  $$xLSLL_Unlock CtlReg
endm
