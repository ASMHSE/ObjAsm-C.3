; ==================================================================================================
; Title:      Dictionary.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm Dictionary demonstration application.
; Notes:      Version C.1.0, January 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - Every search result is checked, also for keys that are not in the Dictionary.
;               - Delete, tombstone reuse and automatic growth are demonstrated.
;               - Search times are averaged over several rounds and shown per operation.
;               - Performance comparison against SortedStrCollectionW enabled.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc
SysSetup OOP, NUI64, WIDE_STRING, CPU(SSE2, FPU), DEBUG(WND)

% include &MacPath&fMath.inc

MakeObjects Primer, Stream, HashMap, Dictionary
MakeObjects Collection, SortedCollection, SortedStrCollectionW
MakeObjects StopWatch

DIC_SIZE = 1024                                         ;Initial bucket count
SEARCH_ROUNDS = 100                                     ;Search all words this many times

MY_DIC_ITEM struc                                       ;Same layout as DIC_ITEM
  pKey      PSTRING ?
  dValue    DWORD   ?
MY_DIC_ITEM ends
PMY_DIC_ITEM typedef ptr MY_DIC_ITEM

include WordList.inc

.const
;Keys that are not in the word list
MISSING_KEYS label PSTRING
  PSTRING $OfsTStr("zebra", 0)
  PSTRING $OfsTStr("xylophone", 0)
  PSTRING $OfsTStr("The", 0)                            ;Keys are case sensitive
  PSTRING $OfsTStr("the ", 0)
  PSTRING $OfsTStr("an apple", 0)
  PSTRING $OfsTStr("dictionary", 0)
MISSING_KEY_COUNT = ($ - offset MISSING_KEYS)/sizeof(PSTRING)

; --------------------------------------------------------------------------------------------------
; Macro:      ShowTime
; Purpose:    Show the time measured by the SW StopWatch, in total and per operation.
; Arguments:  Arg1: Number of operations.
;             Arg2: Information text.

ShowTime macro OpCount:req, InfoText:req
  fild SW.qAccCount
  fmul SW.r8Period                                      ;st(0) = seconds
  fmul REAL8 ptr $CReal8(1000000.0)
  fst r8TotalMicroSec
  fmul REAL8 ptr $CReal8(1000.0)                        ;st(0) = nanoseconds
  mov dOpCount, OpCount
  fidiv dOpCount
  fstp r8NanoSecPerOp                                   ;FPU stack is empty again
  DbgFloat r8TotalMicroSec, InfoText
  DbgFloat r8NanoSecPerOp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SearchAllTimed
; Purpose:    Search all words SEARCH_ROUNDS times and show the time.
; Arguments:  Arg1: Search instruction, e.g. <OCall Dict::Dictionary.Search>.
;             Arg2: Information text.

SearchAllTimed macro SearchCall:req, InfoText:req
  OCall SW::StopWatch.Reset
  OCall SW::StopWatch.Start
  mov esi, SEARCH_ROUNDS
  .repeat
    mov xdi, offset MY_DIC_ITEMS
    xor ebx, ebx
    .while ebx < MY_DIC_ITEM_COUNT
      SearchCall, [xdi].MY_DIC_ITEM.pKey
      add xdi, sizeof(MY_DIC_ITEM)
      inc ebx
    .endw
    dec esi
  .until ZERO?
  OCall SW::StopWatch.Stop
  ShowTime MY_DIC_ITEM_COUNT*SEARCH_ROUNDS, InfoText
endm

; --------------------------------------------------------------------------------------------------
; Macro:      CheckAll
; Purpose:    Check that every word is found and that the right item is returned.
; Arguments:  Arg1: Dictionary instance.

CheckAll macro DictInst:req
  xor esi, esi                                          ;esi = correct results
  mov xdi, offset MY_DIC_ITEMS
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    OCall DictInst::Dictionary.Search, [xdi].MY_DIC_ITEM.pKey
    .if xax == xdi && [xdi].MY_DIC_ITEM.dValue == ebx
      inc esi
    .endif
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  DbgDec esi, "Items found (expected: all)"
endm

.code
start proc uses xbx xdi xsi
  local Dict:$Obj(Dictionary), Small:$Obj(Dictionary), Coll:$Obj(SortedStrCollectionW)
  local SW:$Obj(StopWatch)
  local r8TotalMicroSec:REAL8, r8NanoSecPerOp:REAL8, dOpCount:DWORD

  SysInit
  DbgClearAll

  New SW::StopWatch
  OCall SW::StopWatch.Init, NULL

  New Dict::Dictionary
  OCall Dict::Dictionary.Init, NULL, DIC_SIZE

  mov eax, MY_DIC_ITEM_COUNT
  DbgDec eax, "Words"
  DbgDec Dict.dBucketCount
  DbgLine

  ;Insert items
  mov xdi, offset MY_DIC_ITEMS
  OCall SW::StopWatch.Start
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    mov [xdi].MY_DIC_ITEM.dValue, ebx                   ;The value is the word index
    OCall Dict::Dictionary.Insert, xdi
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  OCall SW::StopWatch.Stop
  ShowTime MY_DIC_ITEM_COUNT, "Insertion"
  DbgDec Dict.dBucketsUsed
  DbgDec Dict.dCollisionCount
  DbgText "Dictionary item insertion ready"
  DbgLine

  ;Check number of used buckets
  mov xdi, Dict.pBuckets
  xor ebx, ebx
  xor esi, esi
  .while ebx < Dict.dBucketCount
    .if POINTER ptr [xdi] != HMP_BUCKET_EMPTY && POINTER ptr [xdi] != HMP_BUCKET_TOMBSTONE
      inc esi
    .endif
    add xdi, sizeof(POINTER)
    inc ebx
  .endw
  DbgDec Dict.dBucketsUsed
  DbgDec esi, "Used buckets"
  DbgText "Dictionary bucket check ready"
  DbgLine

  ;Search all items
  SearchAllTimed <OCall Dict::Dictionary.Search>, "Search"
  CheckAll Dict

  ;Search keys that are not in the Dictionary
  xor esi, esi
  xor ebx, ebx
  .while ebx < MISSING_KEY_COUNT
    mov xax, offset MISSING_KEYS
    OCall Dict::Dictionary.Search, POINTER ptr [xax + sizeof(POINTER)*xbx]
    .if xax == NULL
      inc esi
    .endif
    inc ebx
  .endw
  DbgDec esi, "Missing keys not found (expected: 6)"
  DbgText "Dictionary item search ready"
  DbgLine2

  ;Resize
  OCall SW::StopWatch.Reset
  OCall SW::StopWatch.Start
  OCall Dict::Dictionary.Resize, 4096
  OCall SW::StopWatch.Stop
  ShowTime MY_DIC_ITEM_COUNT, "Resize"
  DbgDec Dict.dBucketCount
  DbgDec Dict.dBucketsUsed
  DbgDec Dict.dCollisionCount
  DbgLine

  SearchAllTimed <OCall Dict::Dictionary.Search>, "Search after resize"
  CheckAll Dict
  DbgText "Dictionary item search ready after resize"
  DbgLine2

  ;Delete every second item
  xor esi, esi
  mov xdi, offset MY_DIC_ITEMS
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    test ebx, 1
    .if ZERO?
      OCall Dict::Dictionary.Delete, [xdi].MY_DIC_ITEM.pKey
      .if xax == xdi                                    ;Delete returns the item
        inc esi
      .endif
    .endif
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  DbgDec esi, "Deleted items (expected: half)"
  OCall Dict::Dictionary.Delete, $OfsTStr("zebra", 0)
  DbgHex xax, "Delete of a missing key (expected: 0)"
  DbgDec Dict.dBucketsUsed
  DbgDec Dict.dTombstones

  ;Deleted items must not be found, the others must
  xor esi, esi
  mov xdi, offset MY_DIC_ITEMS
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    OCall Dict::Dictionary.Search, [xdi].MY_DIC_ITEM.pKey
    test ebx, 1
    .if ZERO?
      .if xax == NULL
        inc esi
      .endif
    .else
      .if xax == xdi
        inc esi
      .endif
    .endif
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  DbgDec esi, "Correct results after deletion (expected: all)"
  DbgText "Dictionary item deletion ready"
  DbgLine

  ;Insert the deleted items again. Tombstones on the probe path are reused.
  mov xdi, offset MY_DIC_ITEMS
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    test ebx, 1
    .if ZERO?
      OCall Dict::Dictionary.Insert, xdi
    .endif
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  DbgDec Dict.dBucketsUsed
  DbgDec Dict.dTombstones
  CheckAll Dict
  DbgText "Dictionary item reinsertion ready"
  DbgLine2

  OCall Dict::Dictionary.DeleteAll                      ;Constant items, not to be released
  OCall Dict::Dictionary.Done

  ;Automatic growth: start with 16 buckets
  New Small::Dictionary
  OCall Small::Dictionary.Init, NULL, 16
  mov xdi, offset MY_DIC_ITEMS
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    OCall Small::Dictionary.Insert, xdi
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  DbgDec Small.dBucketCount, "Buckets after inserting all words in a 16 bucket Dictionary"
  DbgDec Small.dBucketsUsed
  CheckAll Small
  OCall Small::Dictionary.DeleteAll                     ;Constant items, not to be released
  OCall Small::Dictionary.Done
  DbgText "Dictionary growth ready"
  DbgLine2

  ;Performance comparison against SortedStrCollectionW
  New Coll::SortedStrCollectionW
  OCall Coll::SortedStrCollectionW.Init, NULL, 1024, 1024, -1

  mov xdi, offset MY_DIC_ITEMS
  OCall SW::StopWatch.Reset
  OCall SW::StopWatch.Start
  xor ebx, ebx
  .while ebx < MY_DIC_ITEM_COUNT
    OCall Coll::SortedStrCollectionW.Insert, [xdi].MY_DIC_ITEM.pKey
    add xdi, sizeof(MY_DIC_ITEM)
    inc ebx
  .endw
  OCall SW::StopWatch.Stop
  ShowTime MY_DIC_ITEM_COUNT, "Collection insertion"
  DbgDec Coll.dCount

  SearchAllTimed <OCall Coll::SortedStrCollectionW.Search>, "Collection search"
  DbgText "Collection comparison ready"

  OCall Coll::SortedStrCollectionW.DeleteAll            ;The strings are static, don't free them
  OCall Coll::SortedStrCollectionW.Done
  DbgLine2

  OCall SW::StopWatch.Done

  DbgText "Ready"
  SysDone

  invoke ExitProcess, 0
start endp

end
