; ==================================================================================================
; Title:      RadixSort_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. It replaces RadixSort32.inc and RadixSort64.inc.
;               - Bitness neutral code.
;               - All digits are counted in one pass.
;               - A pass is skipped if all keys have the same digit.
;               - Short arrays are sorted with an insertion sort.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  RadixSort<Type>, RadixSortPtr<Type>, Type = I32, UI32, F32, F64
; Purpose:    Ascending sort of an array of values or of POINTERs to structures containing a key.
; Arguments:  Arg1: -> Array.
;             Arg2: Number of array members.
;             Arg3: (Ptr only) offset of the key within the hosting structure.
;             Arg4: -> Memory used for the sorting process or NULL.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Notes:      The following symbols must be defined:
;             - ProcName
;             - KEY_TYPE = KEY_SIGNED, KEY_UNSIGNED or KEY_FLOAT.
;             - KEY_SIZE = 4 or 8.
;             - SORT_POINTERS = TRUE or FALSE.
;             Members with the same key keep their order. Only POINTERs to negative floats with the
;             same key are returned in reverse order, like in the former versions.

KEY_SIGNED   equ 0
KEY_UNSIGNED equ 1
KEY_FLOAT    equ 2

if SORT_POINTERS
  ITEM_SIZE equ @WordSize
else
  ITEM_SIZE equ KEY_SIZE
endif

;Up to this number of members, an insertion sort is faster. It needs no additional memory.
;REAL8 keys don't fit in a 32-bit register => always radix sort.
if (KEY_SIZE eq 8) and (TARGET_BITNESS eq 32)
  INSERTION_MAX equ 1
else
  INSERTION_MAX equ 40
endif

if KEY_SIZE eq 8
  kax textequ <rax>
  kdx textequ <rdx>
  KEYPTR textequ <QWORD>
else
  kax textequ <eax>
  kdx textequ <edx>
  KEYPTR textequ <DWORD>
endif

if ITEM_SIZE eq 8 and TARGET_BITNESS eq 64
  iax textequ <rax>
else
  iax textequ <eax>
endif

;Load the item and the BYTE KeyByte of the key in ecx
LoadKeyByte macro KeyByte:req
  if SORT_POINTERS
    mov xax, [xsi]
    if TARGET_BITNESS eq 32
      add eax, dOffset
      movzx ecx, BYTE ptr [eax + KeyByte]
    else
      movzx ecx, BYTE ptr [rax + r8 + KeyByte]
    endif
  else
    movzx ecx, BYTE ptr [xsi + KeyByte]
  endif
endm

;Change the counters of the digits First to First + Count - 1 to the position of the 1st item.
;In/Out: edx = position
CountersToPositions macro KeyByte:req, First:req, Count:req
  local Loop1
  ??Ofs = 1024*KeyByte + 4*(First + Count)
  mov xcx, -Count
align ALIGN_CODE
Loop1:
  mov eax, dCounters[??Ofs + 4*xcx]
  mov dCounters[??Ofs + 4*xcx], edx
  add edx, eax
  add xcx, 1
  jnz Loop1
endm

;Sort all items by one BYTE of the key
RadixPass macro KeyByte:req
  local Loop1, Loop2, Exit1, Sort1
  ??Last = (KeyByte eq (KEY_SIZE - 1))
  LoadKeyByte KeyByte
  mov eax, dCount
  if ??Last and (KEY_TYPE eq KEY_FLOAT)
    cmp ecx, 127
    ja Sort1                                            ;The order of negative floats must be reversed
  endif
  cmp dCounters[1024*KeyByte + 4*xcx], eax
  je Exit1                                              ;All items have the same BYTE => nothing to do
Sort1:
  xor edx, edx
  if ??Last and (KEY_TYPE ne KEY_UNSIGNED)
    CountersToPositions KeyByte, 128, 128
    if KEY_TYPE eq KEY_FLOAT
      mov dNegCount, edx
      mov xcx, -128
align ALIGN_CODE
Loop2:                                                  ;Negative floats are filled downwards
      mov eax, dNegCount
      sub eax, 1
      sub eax, dCounters[1024*KeyByte + 4*256 + 4*xcx]
      mov dCounters[1024*KeyByte + 4*256 + 4*xcx], eax
      add xcx, 1
      jnz Loop2
      mov edx, dNegCount
    endif
    CountersToPositions KeyByte, 0, 128
  else
    CountersToPositions KeyByte, 0, 256
  endif

align ALIGN_CODE
Loop1:
  LoadKeyByte KeyByte
  mov edx, dCounters[1024*KeyByte + 4*xcx]              ;edx = position
  if ITEM_SIZE gt @WordSize
    mov eax, [esi]
    mov [edi + 8*edx], eax
    mov eax, [esi + 4]
    mov [edi + 8*edx + 4], eax
  else
    mov iax, [xsi]
    mov [xdi + ITEM_SIZE*xdx], iax
  endif
  if ??Last and (KEY_TYPE eq KEY_FLOAT)
    mov eax, ecx
    shr eax, 7                                          ;1 = negative
    neg eax
    lea edx, [xdx + 2*xax + 1]                          ;+1 or -1
    mov dCounters[1024*KeyByte + 4*xcx], edx
  else
    add edx, 1
    mov dCounters[1024*KeyByte + 4*xcx], edx
  endif
  add xsi, ITEM_SIZE
  cmp xsi, xbx
  jne Loop1

  ;The destination is the source of the next pass
  mov eax, dCount
  if ITEM_SIZE eq 4
    shl xax, 2
  else
    shl xax, 3
  endif
  sub xsi, xax                                          ;xsi -> 1st item of the source
  lea xbx, [xdi + xax]
  xchg xsi, xdi
Exit1:
endm

;Count the 4 digits of the DWORD in eax
CountDigits macro FirstDigit:req
  movzx ecx, al
  add dCounters[1024*(FirstDigit + 0) + 4*xcx], 1
  movzx ecx, ah
  add dCounters[1024*(FirstDigit + 1) + 4*xcx], 1
  shr eax, 16
  movzx ecx, al
  add dCounters[1024*(FirstDigit + 2) + 4*xcx], 1
  movzx ecx, ah
  add dCounters[1024*(FirstDigit + 3) + 4*xcx], 1
endm

;Change the key in Reg in such a way that a signed comparison returns the right order.
;A 2nd execution restores floats and unsigned numbers. Tmp is destroyed.
KeyToSigned macro Reg:req, Tmp:req
  if KEY_TYPE eq KEY_FLOAT
    mov Tmp, Reg
    sar Tmp, KEY_SIZE*8 - 1
    shr Tmp, 1
    xor Reg, Tmp
  elseif KEY_TYPE eq KEY_UNSIGNED
    xor Reg, 80000000h
  endif
endm

if INSERTION_MAX gt 1
;Move all members behind the member to insert up by one. In: kax = key, xcx = its index
ShiftMembers macro JumpIfDone:req
  local Loop1, Exit1
align ALIGN_CODE
Loop1:
  mov kdx, KEYPTR ptr dCounters[KEY_SIZE*xcx - KEY_SIZE]
  cmp kdx, kax
  JumpIfDone Exit1
  mov KEYPTR ptr dCounters[KEY_SIZE*xcx], kdx
  mov xdx, [xsi + @WordSize*xcx - @WordSize]
  mov [xsi + @WordSize*xcx], xdx
  sub xcx, 1
  jnz Loop1
Exit1:
endm

;Convert all ebx floats for signed comparisons or back
ConvertKeys macro
  local Loop1
  mov ecx, ebx
Loop1:
  mov kax, [xsi + KEY_SIZE*xcx - KEY_SIZE]
  KeyToSigned kax, kdx
  mov [xsi + KEY_SIZE*xcx - KEY_SIZE], kax
  sub xcx, 1
  jnz Loop1
endm
endif

.code
align ALIGN_CODE
if SORT_POINTERS
ProcName proc uses xbx xdi xsi pArray:POINTER, dCount:DWORD, dOffset:DWORD, pWorkArea:POINTER
else
ProcName proc uses xbx xdi xsi pArray:POINTER, dCount:DWORD, pWorkArea:POINTER
endif
  local pShadow:POINTER
if KEY_TYPE eq KEY_FLOAT
  local dNegCount:DWORD
endif
if SORT_POINTERS and (INSERTION_MAX gt 1)
  local xKey:XWORD
endif
  local dCounters[256*KEY_SIZE]:DWORD                   ;One counter array for each BYTE of the key

if TARGET_BITNESS eq 64
  mov pArray, rcx
  mov dCount, edx
  mov rsi, rcx                                          ;rsi -> Array
  if SORT_POINTERS
    mov dOffset, r8d
    mov pWorkArea, r9
  else
    mov pWorkArea, r8
  endif
  mov ebx, edx
else
  mov esi, pArray                                       ;esi -> Array
  mov ebx, dCount
endif
  cmp ebx, INSERTION_MAX
  jbe @@Insertion

; ----- Get the shadow array -----
  mov xdi, pWorkArea
  mov pShadow, xdi
  .if xdi == NULL
if ITEM_SIZE eq 4
    shl xbx, 2
else
    shl xbx, 3
endif
    invoke VirtualAlloc, NULL, xbx, MEM_RESERVE or MEM_COMMIT, PAGE_READWRITE
    test xax, xax
    jz @@Exit
    mov pShadow, xax
    mov ebx, dCount
  .endif

; ----- Count all digits in one pass -----
if KEY_SIZE eq 8
  mov dCounters[1024*4], 0                              ;Touch the stack pages from top to bottom
endif
  lea xdi, dCounters
  mov ecx, 256*KEY_SIZE
  xor eax, eax
  rep stosd
if SORT_POINTERS and (TARGET_BITNESS eq 64)
  mov r8d, dOffset                                      ;r8 = offset during the whole sort
endif
if ITEM_SIZE eq 4
  shl xbx, 2
else
  shl xbx, 3
endif
  add xbx, xsi                                          ;xbx -> behind the last item
align ALIGN_CODE
@@Count:
if SORT_POINTERS
  mov xdx, [xsi]
  if TARGET_BITNESS eq 32
    add edx, dOffset
  else
    add rdx, r8
  endif
  mov eax, [xdx]
  CountDigits 0
  if KEY_SIZE eq 8
    mov eax, [xdx + 4]
    CountDigits 4
  endif
else
  mov eax, [xsi]
  CountDigits 0
  if KEY_SIZE eq 8
    mov eax, [xsi + 4]
    CountDigits 4
  endif
endif
  add xsi, ITEM_SIZE
  cmp xsi, xbx
  jne @@Count

; ----- Sort, beginning with the lowest BYTE -----
  mov xsi, pArray
  mov xdi, pShadow
  RadixPass 0
  RadixPass 1
  RadixPass 2
  RadixPass 3
if KEY_SIZE eq 8
  RadixPass 4
  RadixPass 5
  RadixPass 6
  RadixPass 7
endif

; ----- Copy the result if it is in the shadow array -----
  .if xsi != pArray
    mov ecx, dCount                                     ;xdi -> Array
if (ITEM_SIZE eq 8) and (TARGET_BITNESS eq 32)
    add ecx, ecx
endif
if (ITEM_SIZE eq 8) and (TARGET_BITNESS eq 64)
    rep movsq
else
    rep movsd
endif
  .endif

  .if pWorkArea == NULL
    invoke VirtualFree, pShadow, 0, MEM_RELEASE         ;Release shadow array
  .endif
@@True:
  mov eax, TRUE
@@Exit:
  ret

; ----- Insertion sort -----
align ALIGN_CODE
@@Insertion:
if INSERTION_MAX gt 1
  if SORT_POINTERS
  xor ecx, ecx                                          ;The keys are copied to the stack
    if TARGET_BITNESS eq 64
  mov r8d, dOffset
    endif
  cmp ebx, 2
  jb @@True
@@Keys:
  mov xdx, [xsi + @WordSize*xcx]
    if TARGET_BITNESS eq 32
  add edx, dOffset
  mov eax, [edx]
    else
  mov kax, [rdx + r8]
    endif
  KeyToSigned kax, kdx
  mov KEYPTR ptr dCounters[KEY_SIZE*xcx], kax
  add ecx, 1
  cmp ecx, ebx
  jb @@Keys

  mov ebx, 1                                            ;xbx = index of the member to insert
@@Next:
  mov kax, KEYPTR ptr dCounters[KEY_SIZE*xbx]
  mov xdi, [xsi + @WordSize*xbx]                        ;xdi = POINTER to insert
  mov xcx, xbx
  mov KEYPTR ptr xKey, kax
    if KEY_TYPE eq KEY_FLOAT
  test kax, kax
  js @@ShiftNeg
    endif
  ShiftMembers jle
@@Store:
  mov kax, KEYPTR ptr xKey
  mov [xsi + @WordSize*xcx], xdi
  mov KEYPTR ptr dCounters[KEY_SIZE*xcx], kax
  add ebx, 1
  cmp ebx, dCount
  jb @@Next
  jmp @@True
    if KEY_TYPE eq KEY_FLOAT
align ALIGN_CODE
@@ShiftNeg:                                             ;Same keys are inserted in reverse order
  ShiftMembers jl
  jmp @@Store
    endif
  else
  cmp ebx, 2
  jb @@True
    if KEY_TYPE eq KEY_FLOAT
  ConvertKeys
    endif
  lea xbx, [xsi + KEY_SIZE*xbx]                         ;xbx -> behind the last member
  lea xdi, [xsi + KEY_SIZE]                             ;xdi -> member to insert
@@Next:
  mov kax, [xdi]
  mov xcx, xdi
@@Shift:
  mov kdx, [xcx - KEY_SIZE]
  cmp kdx, kax
    if KEY_TYPE eq KEY_UNSIGNED
  jbe @F
    else
  jle @F
    endif
  mov [xcx], kdx
  sub xcx, KEY_SIZE
  cmp xcx, xsi
  jne @@Shift
@@:
  mov [xcx], kax
  add xdi, KEY_SIZE
  cmp xdi, xbx
  jne @@Next
    if KEY_TYPE eq KEY_FLOAT
  mov ebx, dCount
  ConvertKeys
    endif
  endif
  jmp @@True

else
  jmp @@True                                            ;0 or 1 member
endif
ProcName endp
