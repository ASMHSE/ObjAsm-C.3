; ==================================================================================================
; Title:      Dictionary.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of Dictionary objects.
; Notes:      Version C.1.0, January 2022
;             - Initial release.
;             Version C.1.1, December 2026
;             - Hash covers the whole key also for WIDE strings. CRC-32C only on SSE4.2
;               targets, FNV-1a otherwise.
;             - Delete returns the deleted item.
;             - Search and Delete return NULL if there is no bucket table.
; Links:      - https://hg.python.org/cpython/file/52f68c95e025/Objects/dictobject.c#l296
; ==================================================================================================


DIC_PERTURB_SHIFT     equ 5

DIC_ITEM struc
  pKey      PSTRING   ?             ;Key, usually a POINTER to data/String
  dValue    DWORD     ?             ;Payload
DIC_ITEM ends
PDIC_ITEM typedef ptr DIC_ITEM


; --------------------------------------------------------------------------------------------------
; Object:     Dictionary
; Purpose:    HashMap derived object. To resolve collisions, we use open addressing.
;             dBucketCount must always be a power of 2.
; Links:      https://www.data-structures-in-practice.com/hash-tables/

Object Dictionary, DictionaryID, HashMap
  RedefineMethod    Delete,           PSTRING
  RedefineMethod    GetItemKey,       PDIC_ITEM
  RedefineMethod    Hash,             PSTRING
  RedefineMethod    OnCollision,      XWORD
  RedefineMethod    Search,           PSTRING
  RedefineMethod    GetItem,          $ObjPtr(Stream), PDESER_INFO
  RedefineMethod    PutItem,          $ObjPtr(Stream), PDIC_ITEM
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.Delete
; Purpose:    Delete an item from the Dictionary using a Key.
; Arguments:  Arg1: -> Key. This argument should never be NULL.
; Return:     xax -> Item or NULL if the item is not in the Dictionary.

Method Dictionary.Delete, uses xbx xdi xsi, pKey:PSTRING
  ;DbgText "Dictionary.Delete"
  SetObject xsi
  mov xax, [xsi].pBuckets
  test xax, xax                                           ;No bucket table (size 0)?
  .if ZERO?
    ExitMethod                                            ;xax = NULL
  .endif
  OCall xsi.Hash, pKey
  mov xdi, xax                                            ;Remember the hash
  mov ebx, [xsi].dMask
  and xbx, xax                                            ;ebx is used as index into a pointer array

  ;Search for the correct item where the hash and the key match
  .while TRUE
    mov xdx, [xsi].pBuckets
    mov xax, POINTER ptr [xdx + sizeof(POINTER)*xbx]
    .if xax == HMP_BUCKET_EMPTY
;      DbgText "Not found"
      ExitMethod
    .endif
    .if xax != HMP_BUCKET_TOMBSTONE
      invoke StrComp, pKey, [xax].DIC_ITEM.pKey
      .break .if eax == 0                                 ;Found => exit loop
    .endif
    shr xdi, DIC_PERTURB_SHIFT                            ;edi = Perturbation
    lea ebx, [4*ebx + ebx + 1]
    add ebx, edi
    and ebx, [xsi].dMask
  .endw

  mov xdx, [xsi].pBuckets
  lea xdx, [xdx + sizeof(POINTER)*xbx]
  mov xax, POINTER ptr [xdx]                              ;xax -> Item (StrComp has overwritten it)
  mov POINTER ptr [xdx], HMP_BUCKET_TOMBSTONE
  dec [xsi].dBucketsUsed
  inc [xsi].dTombstones
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.GetItem
; Purpose:    Read a DIC_ITEM from a stream. The item and its key are allocated in one memory block
;             (key behind the DIC_ITEM), so that the inherited DestroyItem frees both.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     xax -> New DIC_ITEM or NULL if failed.

Method Dictionary.GetItem, uses xbx xdi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  OCall pStream::Stream.BinRead32                       ;Key size in BYTEs incl. ZTC
  mov ebx, eax
  .if ebx < sizeof(CHR)
    xor eax, eax                                        ;Invalid stream data
    ExitMethod
  .endif
  lea eax, [ebx + sizeof(DIC_ITEM)]
  MemAlloc eax
  .if xax != NULL
    mov xdi, xax
    lea xcx, [xdi + sizeof(DIC_ITEM)]
    mov [xdi].DIC_ITEM.pKey, xcx
    OCall pStream::Stream.BinRead, [xdi].DIC_ITEM.pKey, ebx
    mov xcx, [xdi].DIC_ITEM.pKey
    mov CHR ptr [xcx + xbx - sizeof(CHR)], 0            ;Always terminate the key
    mov [xdi].DIC_ITEM.dValue, $32($OCall(pStream::Stream.BinRead32))
    mov xax, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.GetItemKey
; Purpose:    Return the pointer to the item key.
; Arguments:  Arg1: -> Item. This argument should never be NULL.
; Return:     xax -> Key.

Method Dictionary.GetItemKey,, pItem:PDIC_ITEM
;  DbgText "Dictionary.GetItemKey"
  ?mov edx, pItem
  mov xax, [xdx].DIC_ITEM.pKey
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.Hash
; Purpose:    Compute the hash value of a Key (all its BYTEs, without the ZTC).
;             - SSE4.2 targets: CRC-32C using the CRC32 instruction.
;             - Other targets: "Fowler/Noll/Vo" FNV-1a hash (32 or 64 bit).
; Arguments:  Arg1: -> Key.
; Return:     xax = Hash.

Method Dictionary.Hash, uses xbx, pKey:PSTRING
  invoke StrSize, pKey                                    ;eax = Key size in BYTEs incl. ZTC
  sub eax, sizeof(CHR)                                    ;Without ZTC
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE4_2
    invoke uCRC32C, pKey, eax
  else
    mov xcx, pKey                                         ;xcx -> current BYTE
    lea xbx, [xcx + xax]                                  ;xbx -> ZTC
    if TARGET_BITNESS eq 32
      mov eax, 0811C9DC5h                                 ;FNV offset basis 32
      .while ecx < ebx
        movzx edx, BYTE ptr [ecx]
        xor eax, edx
        imul eax, eax, 001000193h                         ;FNV prime 32
        inc ecx
      .endw
    else
      mov rax, 0CBF29CE484222325h                         ;FNV offset basis 64
      mov r8, 00000100000001B3h                           ;FNV prime 64
      .while rcx < rbx
        movzx edx, BYTE ptr [rcx]
        xor rax, rdx
        imul rax, r8
        inc rcx
      .endw
    endif
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.OnCollision
; Purpose:    Internal collision handler. Since we are using open addressing, we will start probing
;             with a perturbation we get from the upper bits of the hash.
;             HashMap.Insert always leaves at least one empty bucket, so the probing ends.
; Arguments:  Arg1: Hash value.
; Return:     eax = new alternate insertion index.

Method Dictionary.OnCollision, uses xsi, xHash:XWORD
;  DbgText "Dictionary.OnCollision"
  SetObject xsi
  mov xcx, xHash
  mov eax, ecx
  and eax, [xsi].dMask                                    ;eax = index

  ;Search an empty bucket
  mov xdx, [xsi].pBuckets
  .repeat
    shr xcx, DIC_PERTURB_SHIFT                            ;ecx = Perturbation
    lea eax, [4*eax + eax + 1]
    add eax, ecx
    and eax, [xsi].dMask
  .until POINTER ptr [xdx + sizeof(POINTER)*xax] == HMP_BUCKET_EMPTY || \
         POINTER ptr [xdx + sizeof(POINTER)*xax] == HMP_BUCKET_TOMBSTONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.PutItem
; Purpose:    Write a DIC_ITEM (key string and value) to a stream.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DIC_ITEM.
; Return:     Nothing.

Method Dictionary.PutItem, uses xbx xdi, pStream:$ObjPtr(Stream), pItem:PDIC_ITEM
  mov xdi, pItem
  invoke StrSize, [xdi].DIC_ITEM.pKey                   ;Key size in BYTEs incl. ZTC
  mov ebx, eax
  OCall pStream::Stream.BinWrite32, ebx
  OCall pStream::Stream.BinWrite, [xdi].DIC_ITEM.pKey, ebx
  OCall pStream::Stream.BinWrite32, [xdi].DIC_ITEM.dValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Dictionary.Search
; Purpose:    Search in the Dictionary for a given Key.
; Arguments:  Arg1: -> Key
; Return:     xax -> Item or NULL (HMP_BUCKET_EMPTY) if not found.

Method Dictionary.Search, uses xbx xdi xsi, pKey:PSTRING
;  DbgText "Dictionary.Search"
  SetObject xsi
  mov xax, [xsi].pBuckets
  test xax, xax                                           ;No bucket table (size 0)?
  .if ZERO?
    ExitMethod                                            ;xax = NULL
  .endif
  OCall xsi.Hash, pKey
  mov xdi, xax                                            ;Remember the hash
  mov ebx, [xsi].dMask
  and xbx, xax                                            ;ebx is used as index into a pointer array

  ;Search for the correct item where the hash and the Key match
  .while TRUE
    mov xdx, [xsi].pBuckets
    mov xax, POINTER ptr [xdx + sizeof(POINTER)*xbx]
    .if xax == HMP_BUCKET_EMPTY
;      DbgText "Not found"
      ExitMethod
    .endif
    .if xax != HMP_BUCKET_TOMBSTONE
      invoke StrComp, pKey, [xax].DIC_ITEM.pKey
      .break .if eax == 0                                 ;Found => exit loop
    .endif
    shr xdi, DIC_PERTURB_SHIFT                            ;edi = Perturbation
    lea ebx, [4*ebx + ebx + 1]
    add ebx, edi
    and ebx, [xsi].dMask
  .endw
  mov xdx, [xsi].pBuckets
  mov xax, POINTER ptr [xdx + sizeof(POINTER)*xbx]
MethodEnd

endif
