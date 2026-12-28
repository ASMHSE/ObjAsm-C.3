; ==================================================================================================
; Title:      MemView3D_Scan.inc
; Author:     G. Friedrich
; Version:    See MemView3D.asm
; Purpose:    Reads the memory map of another program and keeps its history.
; Notes:      - The other program is opened with the rights to query and to read only. MemView3D can not
;               change it: Windows would refuse to write.
;             - A block is what the program got from one call of VirtualAlloc, MapViewOfFile etc.: all
;               regions with the same AllocationBase. Its size is the committed part, only this counts
;               as used memory.
;             - The blocks are put together in lanes, one ridge of the landscape each: every heap, private
;               blocks of a similar size, stacks, shared memory, mapped files and programs with DLLs.
;             - A heap is recognized by the signature at the beginning of its blocks (NT heap and segment
;               heap, 64 and 32 bit). Two kinds of memory of a heap do not have it and appear as private
;               blocks: very large allocations, and further segments of a segment heap.
;             - A stack is recognized by its guard page.
;             - The history always reaches back to the beginning: when all rows are used, every second one
;               is removed and the time between two rows is doubled.
; ==================================================================================================


MemScanID           equ   900041                        ;Used only in this application

MEM_ROWS            equ   96                            ;Rows of the history, even number
MEM_HEAPS           equ   16                            ;Heaps with an own lane
MEM_SIZES           equ   14                            ;Lanes for private blocks
MEM_TOP_COUNT       equ   64                            ;Lines of the list of blocks
if TARGET_BITNESS eq 64
  MEM_BLOCKS        equ   500000                        ;Blocks in the lists, memory is used when needed
else
  MEM_BLOCKS        equ   100000
endif
MEM_WAIT            equ   1000                          ;Time between two samples [ms]

;Lanes, from left to right
LANE_MAIN_HEAP      equ   0
LANE_OTHER_HEAPS    equ   MEM_HEAPS
LANE_PRIVATE        equ   LANE_OTHER_HEAPS + 1          ;Blocks up to 64 KB, 128 KB, 256 KB ...
LANE_STACKS         equ   LANE_PRIVATE + MEM_SIZES
LANE_SHARED         equ   LANE_STACKS + 1
LANE_FILES          equ   LANE_SHARED + 1
LANE_IMAGES         equ   LANE_FILES + 1
LANE_COUNT          equ   LANE_IMAGES + 1

KIND_HEAP           equ   0
KIND_PRIVATE        equ   1
KIND_STACK          equ   2
KIND_SHARED         equ   3
KIND_FILE           equ   4
KIND_IMAGE          equ   5
KIND_COUNT          equ   6

HEAP_SIGN_NT        equ   0FFEEFFEEh                    ;_HEAP_SEGMENT.SegmentSignature
HEAP_SIGN_SEGMENT   equ   0DDEEDDEEh                    ;_SEGMENT_HEAP.Signature
MEM_STILL_ACTIVE    equ   259                           ;Exit code of a program that is running

MEMBLOCK struc
  qBase         QWORD     ?
  qSize         QWORD     ?                             ;Reserved and committed
  qCommit       QWORD     ?                             ;Committed
  dLane         DWORD     ?
  dUnused       DWORD     ?
MEMBLOCK ends

MEMLANE struc
  qHeap         QWORD     ?                             ;Address of the heap
  qBytes        QWORD     ?                             ;Committed
  dKind         DWORD     ?                             ;KIND_xxx
  dBlocks       DWORD     ?
  dMarkBlocks   DWORD     ?                             ;Number at the mark
  r4Mark        REAL4     ?                             ;Size at the mark
  bUsed         DWORD     ?                             ;There is something to show
  bSteady       DWORD     ?                             ;Grows all the time
  r4Rate        REAL4     ?                             ;Growth per minute
  r4X           REAL4     ?                             ;Middle and width of the ridge, set by the landscape
  r4Wide        REAL4     ?
  r4GoalX       REAL4     ?
  r4GoalWide    REAL4     ?
  dUnused       DWORD     ?
  r4Bytes       REAL4     MEM_ROWS dup(?)               ;History, the newest first
MEMLANE ends

MEMTOP struc                                            ;Line of the list of blocks
  qBase         QWORD     ?
  r4Commit      REAL4     ?
  r4Change      REAL4     ?                             ;Since the mark
  bNew          DWORD     ?                             ;Did not exist at the mark
  dUnused       DWORD     ?
MEMTOP ends

MEMCOUNTERS struc                                       ;PROCESS_MEMORY_COUNTERS_EX
  dSize         DWORD     ?
  dPageFaults   DWORD     ?
  xOther        XWORD     8 dup(?)
  xPrivate      XWORD     ?
MEMCOUNTERS ends

GetProcessMemoryInfo proto WIN_STD_CALL_CONV :HANDLE, :POINTER, :DWORD
NtQueryInformationProcess proto WIN_STD_CALL_CONV :HANDLE, :DWORD, :POINTER, :DWORD, :POINTER
GetMappedFileNameW proto WIN_STD_CALL_CONV :HANDLE, :POINTER, :POINTER, :DWORD

Object MemScan, MemScanID, Primer
  StaticMethod    AddBlock,         POINTER, DWORD, DWORD
  StaticMethod    BlockName,        DWORD, POINTER, POINTER
  StaticMethod    Close
  RedefineMethod  Done
  StaticMethod    FindHeap,         POINTER
  StaticMethod    FindMainHeap
  RedefineMethod  Init,             POINTER
  StaticMethod    Judge
  StaticMethod    JudgeRows,        POINTER, DWORD
  StaticMethod    LaneName,         DWORD, POINTER
  StaticMethod    MakeList,         DWORD
  StaticMethod    NewRow
  StaticMethod    Open,             DWORD
  StaticMethod    Sample
  StaticMethod    Scan
  StaticMethod    SetMark

  DefineVariable  hProcess,         HANDLE,       0
  DefineVariable  dPid,             DWORD,        0
  DefineVariable  bWow64,           DWORD,        FALSE   ;32 bit program on a 64 bit Windows
  DefineVariable  bEnded,           DWORD,        FALSE
  DefineVariable  bFull,            DWORD,        FALSE   ;Too many blocks for the lists
  DefineVariable  pBlocks,          POINTER,      NULL    ;MEM_BLOCKS + 1 MEMBLOCKs, sorted by the address
  DefineVariable  pOldBlocks,       POINTER,      NULL    ;Previous sample
  DefineVariable  pMarkBlocks,      POINTER,      NULL    ;Blocks at the mark
  DefineVariable  dBlocks,          DWORD,        0
  DefineVariable  dOldBlocks,       DWORD,        0
  DefineVariable  dMarkBlocks,      DWORD,        0
  DefineVariable  dOldAt,           DWORD,        0       ;Next one of pOldBlocks
  DefineVariable  dRows,            DWORD,        0       ;Used rows of the history
  DefineVariable  dStride,          DWORD,        1       ;Samples per row
  DefineVariable  dPhase,           DWORD,        0
  DefineVariable  dMarkRow,         DWORD,        0
  DefineVariable  dMarkTick,        DWORD,        0
  DefineVariable  bNewRow,          DWORD,        FALSE   ;The last sample has added a row
  DefineVariable  r4Private,        REAL4,        0.0     ;Private memory as Windows counts it
  DefineVariable  r4PrivateMark,    REAL4,        0.0     ;  and at the mark
  DefineVariable  dScanUs,          DWORD,        0       ;Duration of the last scan [microseconds]
  DefineVariable  dTop,             DWORD,        0       ;Result of MakeList
  DefineVariable  dNew,             DWORD,        0       ;Blocks that are new since the mark
  DefineVariable  dGone,            DWORD,        0       ;Blocks that have gone since the mark
  DefineVariable  Top_,             MEMTOP,       MEM_TOP_COUNT dup({})
  DefineVariable  dTicks,           DWORD,        MEM_ROWS dup(0)   ;Time of the rows
  DefineVariable  Lanes,            MEMLANE,      LANE_COUNT dup({})
ObjectEnd

.const
r4MsKB64          REAL4     65536.0
r4MsLeast         REAL4     262144.0                    ;Growth below 256 KB is not reported

.code
; --------------------------------------------------------------------------------------------------
; Macros:     QAdd, QCopy, QFromX, QCompare
; Purpose:    Add, copy and compare QWORDs in memory. They change eax, ecx and edx.

QAdd macro Dst:req, Src:req
  if TARGET_BITNESS eq 64
    mov rax, QWORD ptr Src
    add QWORD ptr Dst, rax
  else
    mov eax, DWORD ptr Src[0]
    mov edx, DWORD ptr Src[4]
    add DWORD ptr Dst[0], eax
    adc DWORD ptr Dst[4], edx
  endif
endm

QCopy macro Dst:req, Src:req
  if TARGET_BITNESS eq 64
    mov rax, QWORD ptr Src
    mov QWORD ptr Dst, rax
  else
    mov eax, DWORD ptr Src[0]
    mov edx, DWORD ptr Src[4]
    mov DWORD ptr Dst[0], eax
    mov DWORD ptr Dst[4], edx
  endif
endm

QFromX macro Dst:req, Src:req                           ;;Src: XWORD in memory
  mov xax, Src
  mov XWORD ptr Dst, xax
  if TARGET_BITNESS eq 32
    mov DWORD ptr Dst[4], 0
  endif
endm

QCompare macro ValA:req, ValB:req                       ;;Flags like cmp: use ja, jb and je
  local @@Ready
  mov eax, DWORD ptr ValA[4]
  cmp eax, DWORD ptr ValB[4]
  jne @@Ready
  mov eax, DWORD ptr ValA[0]
  cmp eax, DWORD ptr ValB[0]
@@Ready:
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MemReal
; Purpose:    Convert a size to REAL4.
; Arguments:  Arg1: -> QWORD.
; Return:     xmm0 = size.

MemReal proc pSize:POINTER
  local r4Value:REAL4

  ?mov ecx, pSize
  fild QWORD ptr [xcx]
  fstp r4Value
  movss xmm0, r4Value
  ret
MemReal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ReadPrivate
; Purpose:    Get the private memory of a program, the same value as in the Task Manager.
; Arguments:  Arg1: Process HANDLE.
; Return:     xmm0 = size, -1 = not known.

ReadPrivate proc hProcess:HANDLE
  local Counters:MEMCOUNTERS, qValue:QWORD

  mov Counters.dSize, sizeof Counters
  invoke GetProcessMemoryInfo, hProcess, addr Counters, sizeof Counters
  .if eax != 0
    QFromX qValue, Counters.xPrivate
    invoke MemReal, addr qValue
  .else
    movss xmm0, $CReal4(-1.0)
  .endif
  ret
ReadPrivate endp

; ==================================================================================================
;    MemScan implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.AddBlock
; Purpose:    Find the lane of a block and add it there. The block is behind the last one of the list.
; Arguments:  Arg1: -> MEMBLOCK.
;             Arg2: MEM_PRIVATE, MEM_MAPPED or MEM_IMAGE.
;             Arg3: BIT00 = it has a guard page, BIT01 = the first page can be read.
; Return:     Nothing.

Method MemScan.AddBlock, uses xbx xdi xsi, pBlock:POINTER, dType:DWORD, dHints:DWORD
  local cName[MAX_PATH]:WCHAR

  SetObject xsi
  mov xbx, pBlock
  mov edi, LANE_IMAGES
  .if dType == MEM_MAPPED
    ;The name costs time: ask only for new blocks
    mov edi, -1
    mov ecx, [xsi].dOldAt
    imul eax, ecx, sizeof MEMBLOCK
    mov xdx, [xsi].pOldBlocks
    add xdx, xax
    .while ecx < [xsi].dOldBlocks
      QCompare [xdx].MEMBLOCK.qBase, [xbx].MEMBLOCK.qBase
      jae @F
      add xdx, sizeof MEMBLOCK
      inc ecx
    .endw
  @@:
    mov [xsi].dOldAt, ecx
    .if ecx < [xsi].dOldBlocks
      QCompare [xdx].MEMBLOCK.qBase, [xbx].MEMBLOCK.qBase
      .if ZERO?
        QCompare [xdx].MEMBLOCK.qSize, [xbx].MEMBLOCK.qSize
        .if ZERO?
          mov edi, [xdx].MEMBLOCK.dLane
          .if edi != LANE_FILES
            .if edi != LANE_SHARED
              mov edi, -1
            .endif
          .endif
        .endif
      .endif
    .endif
    .if edi == -1
      mov edi, LANE_FILES
      invoke GetMappedFileNameW, [xsi].hProcess, POINTER ptr [xbx].MEMBLOCK.qBase, addr cName, MAX_PATH
      .if eax == 0                                      ;Not a file: memory shared with other programs
        mov edi, LANE_SHARED
      .endif
    .endif
  .elseif dType == MEM_PRIVATE
    mov edi, -1
    .if dHints & BIT01
      OCall xsi.FindHeap, xbx
      mov edi, eax
    .endif
    .if edi == -1
      .if dHints & BIT00
        mov edi, LANE_STACKS
      .else
        ;64 KB, 128 KB ... The last lane is for everything that is larger than 256 MB
        mov edi, LANE_PRIVATE + MEM_SIZES - 1
        .if DWORD ptr [xbx].MEMBLOCK.qSize[4] == 0
          mov eax, DWORD ptr [xbx].MEMBLOCK.qSize[0]
          mov ecx, 65536
          mov edx, LANE_PRIVATE
          .while edx < edi
            .break .if eax <= ecx
            add ecx, ecx
            inc edx
          .endw
          mov edi, edx
        .endif
      .endif
    .endif
  .endif
  mov [xbx].MEMBLOCK.dLane, edi
  imul eax, edi, sizeof MEMLANE
  lea xcx, [xsi].Lanes
  add xcx, xax
  inc [xcx].MEMLANE.dBlocks
  QAdd [xcx].MEMLANE.qBytes, [xbx].MEMBLOCK.qCommit
  .if [xsi].dBlocks < MEM_BLOCKS
    inc [xsi].dBlocks
  .else
    mov [xsi].bFull, TRUE                               ;The lanes are still correct
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.BlockName
; Purpose:    Name of a block: the file or the address.
; Arguments:  Arg1: Lane.
;             Arg2: -> QWORD with the address.
;             Arg3: -> Buffer, MAX_PATH characters.
; Return:     Nothing.

Method MemScan.BlockName, uses xbx xdi xsi, dLane:DWORD, pBase:POINTER, pBuffer:POINTER
  SetObject xsi
  mov xbx, pBase
  mov xdi, pBuffer
  .if dLane == LANE_IMAGES || dLane == LANE_FILES
    invoke GetMappedFileNameW, [xsi].hProcess, POINTER ptr [xbx], xdi, MAX_PATH
    .if eax != 0
      invoke PathStripPathW, xdi
      ExitMethod
    .endif
  .endif
  mov eax, DWORD ptr [xbx + 4]
  mov ecx, DWORD ptr [xbx]
  .if eax != 0
    mov ebx, ecx
    invoke wsprintf, xdi, $OfsCStr("%X'%08X"), eax, ebx
  .else
    mov ebx, ecx
    invoke wsprintf, xdi, $OfsCStr("%08X"), ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Close
; Purpose:    Close the other program and forget everything about it.
; Arguments:  None.
; Return:     Nothing.

Method MemScan.Close, uses xsi
  SetObject xsi
  .if [xsi].hProcess != 0
    invoke CloseHandle, [xsi].hProcess
    m2z [xsi].hProcess
  .endif
  invoke MemZero, addr [xsi].Lanes, LANE_COUNT*sizeof(MEMLANE)
  xor eax, eax
  for Item, <dPid, bWow64, bEnded, bFull, dBlocks, dOldBlocks, dMarkBlocks, dRows, dPhase, dMarkRow, bNewRow, dTop, dNew, dGone>
    mov [xsi].Item, eax
  endm
  mov [xsi].dStride, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method MemScan.Done, uses xsi
  SetObject xsi
  OCall xsi.Close
  for Item, <pBlocks, pOldBlocks, pMarkBlocks>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.FindHeap
; Purpose:    Check if a block belongs to a heap.
; Arguments:  Arg1: -> MEMBLOCK.
; Return:     eax = lane, -1 = not a heap.

Method MemScan.FindHeap, uses xbx xdi xsi, pBlock:POINTER
  local bHead[48]:BYTE, xRead:XWORD, qHeap:QWORD, dFree:DWORD

  SetObject xsi
  mov xbx, pBlock
  m2z xRead
  invoke ReadProcessMemory, [xsi].hProcess, POINTER ptr [xbx].MEMBLOCK.qBase, addr bHead, sizeof bHead, addr xRead
  .if eax == 0 || xRead != sizeof bHead
    mov eax, -1
    ExitMethod
  .endif
  QCopy qHeap, [xbx].MEMBLOCK.qBase                     ;The first block of a segment heap is the heap
  .if DWORD ptr bHead[10h] == HEAP_SIGN_NT              ;Places in the structures of a 64 bit program
    QCopy qHeap, bHead[28h]
  .elseif DWORD ptr bHead[08h] == HEAP_SIGN_NT          ;32 bit program
    m2m DWORD ptr qHeap[0], DWORD ptr bHead[18h], eax
    m2z DWORD ptr qHeap[4]
  .elseif DWORD ptr bHead[10h] != HEAP_SIGN_SEGMENT && DWORD ptr bHead[08h] != HEAP_SIGN_SEGMENT
    mov eax, -1
    ExitMethod
  .endif

  ;Known heap, or the first free lane. The lane of a heap that has gone is used again, so programs that
  ;  often make and destroy a heap do not need more and more lanes
  mov dFree, LANE_OTHER_HEAPS
  mov edi, 0
  lea xbx, [xsi].Lanes
  .while edi < MEM_HEAPS
    QCompare [xbx].MEMLANE.qHeap, qHeap
    .if ZERO?
      mov eax, edi
      ExitMethod
    .endif
    .if edi != LANE_MAIN_HEAP && dFree == LANE_OTHER_HEAPS && [xbx].MEMLANE.r4Bytes == 0 && [xbx].MEMLANE.dBlocks == 0
      mov dFree, edi
    .endif
    add xbx, sizeof MEMLANE
    inc edi
  .endw
  .if dFree != LANE_OTHER_HEAPS
    imul eax, dFree, sizeof MEMLANE
    lea xbx, [xsi].Lanes
    add xbx, xax
    QCopy [xbx].MEMLANE.qHeap, qHeap
  .endif
  mov eax, dFree
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.FindMainHeap
; Purpose:    Read the address of the heap that Windows has created for the program (GetProcessHeap).
; Arguments:  None.
; Return:     Nothing.
; Note:       It is in the process environment block (PEB).

Method MemScan.FindMainHeap, uses xsi
  local xInfo[6]:XWORD, xPeb:XWORD, xRead:XWORD, qHeap:QWORD

  SetObject xsi
  m2z DWORD ptr qHeap[0]
  m2z DWORD ptr qHeap[4]
  m2z xPeb
if TARGET_BITNESS eq 64
  .if [xsi].bWow64 != FALSE
    invoke NtQueryInformationProcess, [xsi].hProcess, 26, addr xPeb, sizeof XWORD, NULL ;ProcessWow64Information
    .if xPeb != 0
      add xPeb, 18h                                     ;PEB32.ProcessHeap
      invoke ReadProcessMemory, [xsi].hProcess, xPeb, addr qHeap, 4, addr xRead
    .endif
  .else
    m2z xInfo[8]
    invoke NtQueryInformationProcess, [xsi].hProcess, 0, addr xInfo, sizeof xInfo, NULL ;ProcessBasicInformation
    .if xInfo[8] != 0                                   ;PebBaseAddress
      m2m xPeb, xInfo[8], xax
      add xPeb, 30h                                     ;PEB64.ProcessHeap
      invoke ReadProcessMemory, [xsi].hProcess, xPeb, addr qHeap, 8, addr xRead
    .endif
  .endif
else
  m2z xInfo[4]
  invoke NtQueryInformationProcess, [xsi].hProcess, 0, addr xInfo, sizeof xInfo, NULL ;ProcessBasicInformation
  .if xInfo[4] != 0
    m2m xPeb, xInfo[4], xax
    add xPeb, 18h
    invoke ReadProcessMemory, [xsi].hProcess, xPeb, addr qHeap, 4, addr xRead
  .endif
endif
  QCopy [xsi].Lanes.qHeap, qHeap                        ;The first lane
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pMarkBlocks = NULL if it failed.

Method MemScan.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  for Item, <pBlocks, pOldBlocks, pMarkBlocks>
    mov [xsi].Item, $invoke(VirtualAlloc, NULL, (MEM_BLOCKS + 1)*sizeof(MEMBLOCK), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
    .if xax == NULL
      ExitMethod
    .endif
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Judge
; Purpose:    Find the lanes that grow all the time.
; Arguments:  None.
; Return:     Nothing.
; Note:       First everything since the mark, then only the last 32 rows: something may have begun later.

Method MemScan.Judge, uses xbx xdi xsi
  local dCount:DWORD

  SetObject xsi
  mov eax, [xsi].dMarkRow
  inc eax
  .if eax > [xsi].dRows
    mov eax, [xsi].dRows
  .endif
  mov dCount, eax
  lea xbx, [xsi].Lanes
  xor edi, edi
  .while edi < LANE_COUNT
    mov [xbx].MEMLANE.bSteady, FALSE
    m2z [xbx].MEMLANE.r4Rate
    .if [xbx].MEMLANE.bUsed != FALSE
      OCall xsi.JudgeRows, xbx, dCount
      .if [xbx].MEMLANE.bSteady == FALSE && dCount > 32
        OCall xsi.JudgeRows, xbx, 32
      .endif
    .endif
    add xbx, sizeof MEMLANE
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.JudgeRows
; Purpose:    Check if a lane grows all the time.
; Arguments:  Arg1: -> MEMLANE.
;             Arg2: Number of rows, beginning with the newest.
; Return:     Nothing. Sets bSteady and r4Rate.
; Note:       The time is divided into 4 parts. The average of each part has to be higher than the one
;             before it, by at least 10 % of the whole growth. A program that has only filled its memory
;             at the start does not grow in the last part, and one that frees memory falls in between.

Method MemScan.JudgeRows, uses xbx xdi xsi, pLane:POINTER, dCount:DWORD
  local r4Average_[4]:REAL4, dPart:DWORD, r4Total:REAL4, r4Need:REAL4, dTime:DWORD

  SetObject xsi
  mov xbx, pLane
  .if dCount < 16                                       ;Too early
    ExitMethod
  .endif
  mov edi, dCount
  shr edi, 2                                            ;Rows of a part
  xor edx, edx                                          ;Row
  mov dPart, 0
  .while dPart < 4
    xorps xmm0, xmm0
    mov ecx, edi
    .while ecx != 0
      addss xmm0, [xbx + 4*xdx].MEMLANE.r4Bytes
      inc edx
      dec ecx
    .endw
    cvtsi2ss xmm1, edi
    divss xmm0, xmm1
    mov eax, dPart
    movss r4Average_[4*xax], xmm0
    inc dPart
  .endw
  movss xmm0, r4Average_[0]
  subss xmm0, r4Average_[12]
  comiss xmm0, r4MsLeast
  jb @@Exit
  movss r4Total, xmm0
  mulss xmm0, $CReal4(0.1)
  movss r4Need, xmm0
  for Part, <0, 4, 8>
    movss xmm0, r4Average_[Part]
    subss xmm0, r4Average_[Part + 4]
    comiss xmm0, r4Need
    jb @@Exit
  endm
  lea ecx, [4*edi - 1]
  mov eax, [xsi].dTicks[0]
  sub eax, [xsi + 4*xcx].$Obj(MemScan).dTicks
  .if eax == 0
    inc eax
  .endif
  mov dTime, eax
  mov [xbx].MEMLANE.bSteady, TRUE
  movss xmm0, r4Total
  mulss xmm0, $CReal4(80000.0)                          ;60000 ms per minute, 3/4 of the time between the averages
  cvtsi2ss xmm1, dTime
  divss xmm0, xmm1
  movss [xbx].MEMLANE.r4Rate, xmm0
@@Exit:
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.LaneName
; Purpose:    Name of a lane.
; Arguments:  Arg1: Lane.
;             Arg2: -> Buffer, 40 characters.
; Return:     Nothing.

Method MemScan.LaneName, uses xbx xdi, dLane:DWORD, pBuffer:POINTER
  mov ebx, dLane
  mov xdi, pBuffer
  .if ebx == LANE_MAIN_HEAP
    invoke StrCopy, xdi, $OfsCStr("Main heap")
  .elseif ebx < LANE_OTHER_HEAPS
    inc ebx
    invoke wsprintf, xdi, $OfsCStr("Heap %u"), ebx
  .elseif ebx == LANE_OTHER_HEAPS
    invoke StrCopy, xdi, $OfsCStr("Other heaps")
  .elseif ebx == LANE_STACKS
    invoke StrCopy, xdi, $OfsCStr("Stacks")
  .elseif ebx == LANE_SHARED
    invoke StrCopy, xdi, $OfsCStr("Shared memory")
  .elseif ebx == LANE_FILES
    invoke StrCopy, xdi, $OfsCStr("Mapped files")
  .elseif ebx == LANE_IMAGES
    invoke StrCopy, xdi, $OfsCStr("Programs and DLLs")
  .elseif ebx == LANE_PRIVATE + MEM_SIZES - 1
    invoke StrCopy, xdi, $OfsCStr("Blocks over 256 MB")
  .else
    mov ecx, ebx
    sub ecx, LANE_PRIVATE
    mov ebx, 64                                         ;[KB]
    shl ebx, cl
    .if ebx < 1024
      invoke wsprintf, xdi, $OfsCStr("Blocks to %u KB"), ebx
    .else
      shr ebx, 10
      invoke wsprintf, xdi, $OfsCStr("Blocks to %u MB"), ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.MakeList
; Purpose:    List the blocks of a lane: those that have grown most since the mark first, then the largest.
; Arguments:  Arg1: Lane.
; Return:     Nothing. Sets dTop, Top_, dNew and dGone.
; Note:       Both lists of blocks are sorted by the address, so they are compared in one pass.

Method MemScan.MakeList, uses xbx xdi xsi, dLane:DWORD
  local dLeft:DWORD, dMarkLeft:DWORD, r4Commit:REAL4, r4Change:REAL4, bNew:DWORD, dEqual:DWORD

  SetObject xsi
  mov [xsi].dTop, 0
  mov [xsi].dNew, 0
  mov [xsi].dGone, 0
  mov xbx, [xsi].pBlocks
  mov xdi, [xsi].pMarkBlocks
  m2m dLeft, [xsi].dBlocks, eax
  m2m dMarkLeft, [xsi].dMarkBlocks, eax
  .while dLeft != 0
    ;Blocks of the mark before this one
    mov dEqual, FALSE
    .while dMarkLeft != 0
      QCompare [xdi].MEMBLOCK.qBase, [xbx].MEMBLOCK.qBase
      ja @F
      .if ZERO?
        mov dEqual, TRUE
      .endif
      jz @F
      mov eax, [xdi].MEMBLOCK.dLane
      .if eax == dLane
        inc [xsi].dGone
      .endif
      add xdi, sizeof MEMBLOCK
      dec dMarkLeft
    .endw
  @@:
    mov eax, [xbx].MEMBLOCK.dLane
    .if eax == dLane
      invoke MemReal, addr [xbx].MEMBLOCK.qCommit
      movss r4Commit, xmm0
      movss r4Change, xmm0
      mov bNew, TRUE
      .if dEqual != FALSE
        mov eax, [xdi].MEMBLOCK.dLane
        .if eax == dLane
          mov bNew, FALSE
          invoke MemReal, addr [xdi].MEMBLOCK.qCommit
          movss xmm1, r4Commit
          subss xmm1, xmm0
          movss r4Change, xmm1
        .endif
      .endif
      .if bNew != FALSE
        inc [xsi].dNew
      .endif

      ;Insert it
      mov ecx, [xsi].dTop
      .if ecx < MEM_TOP_COUNT
        inc [xsi].dTop
      .else
        dec ecx                                         ;Replaces the last one, if it is better
        imul eax, ecx, sizeof MEMTOP
        lea xdx, [xsi].Top_
        add xdx, xax
        movss xmm0, r4Change
        comiss xmm0, [xdx].MEMTOP.r4Change
        jb @@Next
        .if ZERO?
          movss xmm0, r4Commit
          comiss xmm0, [xdx].MEMTOP.r4Commit
          jbe @@Next
        .endif
      .endif
      imul eax, ecx, sizeof MEMTOP
      lea xdx, [xsi].Top_
      add xdx, xax
      .while ecx != 0
        movss xmm0, r4Change
        comiss xmm0, [xdx - sizeof MEMTOP].MEMTOP.r4Change
        jb @F
        .if ZERO?
          movss xmm0, r4Commit
          comiss xmm0, [xdx - sizeof MEMTOP].MEMTOP.r4Commit
          jbe @F
        .endif
        s2s MEMTOP ptr [xdx], MEMTOP ptr [xdx - sizeof MEMTOP], xmm1, xmm2, xax, xax
        sub xdx, sizeof MEMTOP
        dec ecx
      .endw
    @@:
      mov xcx, xdx
      QCopy [xcx].MEMTOP.qBase, [xbx].MEMBLOCK.qBase
      m2m [xcx].MEMTOP.r4Commit, r4Commit, eax
      m2m [xcx].MEMTOP.r4Change, r4Change, eax
      m2m [xcx].MEMTOP.bNew, bNew, eax
    .endif
  @@Next:
    .if dEqual != FALSE                                 ;This one is done too
      mov eax, [xdi].MEMBLOCK.dLane
      mov ecx, [xbx].MEMBLOCK.dLane
      .if eax == dLane && ecx != dLane
        inc [xsi].dGone
      .endif
      add xdi, sizeof MEMBLOCK
      dec dMarkLeft
    .endif
    add xbx, sizeof MEMBLOCK
    dec dLeft
  .endw
  .while dMarkLeft != 0
    mov eax, [xdi].MEMBLOCK.dLane
    .if eax == dLane
      inc [xsi].dGone
    .endif
    add xdi, sizeof MEMBLOCK
    dec dMarkLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.NewRow
; Purpose:    Make a place for a new sample at the beginning of the history.
; Arguments:  None.
; Return:     Nothing.

Method MemScan.NewRow, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].dRows == MEM_ROWS
    ;Full: keep every second row
    xor ecx, ecx
    .while ecx < MEM_ROWS/2
      m2m [xsi + 4*xcx].$Obj(MemScan).dTicks, [xsi + 8*xcx].$Obj(MemScan).dTicks, eax
      inc ecx
    .endw
    lea xbx, [xsi].Lanes
    mov edi, LANE_COUNT
    .while edi != 0
      xor ecx, ecx
      .while ecx < MEM_ROWS/2
        m2m [xbx + 4*xcx].MEMLANE.r4Bytes, [xbx + 8*xcx].MEMLANE.r4Bytes, eax
        inc ecx
      .endw
      add xbx, sizeof MEMLANE
      dec edi
    .endw
    mov [xsi].dRows, MEM_ROWS/2
    shr [xsi].dMarkRow, 1
    shl [xsi].dStride, 1
  .endif
  mov ecx, [xsi].dRows
  .while ecx != 0
    m2m [xsi + 4*xcx].$Obj(MemScan).dTicks, [xsi + 4*xcx - 4].$Obj(MemScan).dTicks, eax
    dec ecx
  .endw
  lea xbx, [xsi].Lanes
  mov edi, LANE_COUNT
  .while edi != 0
    mov ecx, [xsi].dRows
    .while ecx != 0
      m2m [xbx + 4*xcx].MEMLANE.r4Bytes, [xbx + 4*xcx - 4].MEMLANE.r4Bytes, eax
      dec ecx
    .endw
    add xbx, sizeof MEMLANE
    dec edi
  .endw
  .if [xsi].dRows != 0
    inc [xsi].dMarkRow
    mov [xsi].bNewRow, TRUE
  .endif
  inc [xsi].dRows
  mov [xsi].dPhase, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Open
; Purpose:    Open another program for reading and take the first sample.
; Arguments:  Arg1: Process ID.
; Return:     eax = TRUE if succeeded.

Method MemScan.Open, uses xsi, dProcessId:DWORD
  SetObject xsi
  OCall xsi.Close
  invoke OpenProcess, PROCESS_QUERY_INFORMATION or PROCESS_VM_READ, FALSE, dProcessId
  .if xax == 0
    ExitMethod
  .endif
  mov [xsi].hProcess, xax
  m2m [xsi].dPid, dProcessId, eax
  invoke IsWow64Process, [xsi].hProcess, addr [xsi].bWow64
  OCall xsi.FindMainHeap
  OCall xsi.Sample
  .if [xsi].dRows == 0                                  ;Nothing could be read
    OCall xsi.Close
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.SetMark
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Sample
; Purpose:    Read the memory map and add it to the history.
; Arguments:  None.
; Return:     Nothing.
; Note:       The first row always shows the last sample, also if a row stands for several ones.

Method MemScan.Sample, uses xbx xdi xsi
  local dExit:DWORD

  SetObject xsi
  mov [xsi].bNewRow, FALSE
  .if [xsi].hProcess == 0 || [xsi].bEnded != FALSE
    ExitMethod
  .endif
  invoke GetExitCodeProcess, [xsi].hProcess, addr dExit
  .if eax != 0 && dExit != MEM_STILL_ACTIVE
    mov [xsi].bEnded, TRUE
    ExitMethod
  .endif
  OCall xsi.Scan
  .if [xsi].dBlocks == 0                                ;Has ended during the scan
    .if [xsi].dRows != 0
      mov [xsi].bEnded, TRUE
    .endif
    ExitMethod
  .endif
  invoke ReadPrivate, [xsi].hProcess
  movss [xsi].r4Private, xmm0
  inc [xsi].dPhase
  mov eax, [xsi].dPhase
  .if [xsi].dRows == 0 || eax >= [xsi].dStride
    OCall xsi.NewRow
  .endif
  mov [xsi].dTicks[0], $32($invoke(GetTickCount))

  lea xbx, [xsi].Lanes
  xor edi, edi
  .while edi < LANE_COUNT
    mov eax, KIND_IMAGE
    .if edi <= LANE_OTHER_HEAPS
      mov eax, KIND_HEAP
    .elseif edi < LANE_STACKS
      mov eax, KIND_PRIVATE
    .elseif edi == LANE_STACKS
      mov eax, KIND_STACK
    .elseif edi == LANE_SHARED
      mov eax, KIND_SHARED
    .elseif edi == LANE_FILES
      mov eax, KIND_FILE
    .endif
    mov [xbx].MEMLANE.dKind, eax
    invoke MemReal, addr [xbx].MEMLANE.qBytes
    movss [xbx].MEMLANE.r4Bytes, xmm0
    ;Empty lanes are not shown
    xor eax, eax
    xor ecx, ecx
    .while ecx < [xsi].dRows
      or eax, [xbx + 4*xcx].MEMLANE.r4Bytes
      inc ecx
    .endw
    .if eax != 0
      mov eax, TRUE
    .endif
    mov [xbx].MEMLANE.bUsed, eax
    add xbx, sizeof MEMLANE
    inc edi
  .endw
  OCall xsi.Judge
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.Scan
; Purpose:    Go through the address space of the other program.
; Arguments:  None.
; Return:     Nothing.

Method MemScan.Scan, uses xbx xdi xsi
  local Mbi:MEMORY_BASIC_INFORMATION, xAddress:XWORD, xOpen:XWORD, dType:DWORD, dHints:DWORD, qBegin:QWORD, qEnd:QWORD, qFreq:QWORD

  SetObject xsi
  invoke QueryPerformanceCounter, addr qBegin
  mov xax, [xsi].pBlocks
  mov xcx, [xsi].pOldBlocks
  mov [xsi].pBlocks, xcx
  mov [xsi].pOldBlocks, xax
  m2m [xsi].dOldBlocks, [xsi].dBlocks, eax
  mov [xsi].dBlocks, 0
  mov [xsi].dOldAt, 0
  mov [xsi].bFull, FALSE
  lea xcx, [xsi].Lanes
  mov edx, LANE_COUNT
  .while edx != 0
    m2z DWORD ptr [xcx].MEMLANE.qBytes[0]
    m2z DWORD ptr [xcx].MEMLANE.qBytes[4]
    m2z [xcx].MEMLANE.dBlocks
    add xcx, sizeof MEMLANE
    dec edx
  .endw

  m2z xAddress
  m2z xOpen                                             ;Address of the block that is not complete yet
  .while TRUE
    invoke VirtualQueryEx, [xsi].hProcess, xAddress, addr Mbi, sizeof Mbi
    mov edi, eax                                        ;0 = end of the address space
    .if edi != 0 && Mbi.State != MEM_FREE
      m2m xAddress, Mbi.AllocationBase, xax             ;Used as auxiliary variable
    .else
      m2z xAddress
    .endif
    mov xax, xAddress
    .if xOpen != 0 && xax != xOpen
      OCall xsi.AddBlock, xbx, dType, dHints
      m2z xOpen
    .endif
    .break .if edi == 0
    .if xAddress != 0
      .if xOpen == 0
        m2m xOpen, xAddress, xax
        imul eax, [xsi].dBlocks, sizeof MEMBLOCK        ;There is always a free one at the end
        mov xbx, [xsi].pBlocks
        add xbx, xax
        QFromX [xbx].MEMBLOCK.qBase, xOpen
        for Item, <qSize, qCommit>
          m2z DWORD ptr [xbx].MEMBLOCK.Item[0]
          m2z DWORD ptr [xbx].MEMBLOCK.Item[4]
        endm
        m2m dType, Mbi.Type_, eax
        mov dHints, 0
        .if Mbi.State == MEM_COMMIT && !(Mbi.Protect & (PAGE_GUARD or PAGE_NOACCESS))
          mov dHints, BIT01                             ;The first page can be read
        .endif
      .endif
      mov xax, Mbi.RegionSize
      add XWORD ptr [xbx].MEMBLOCK.qSize, xax           ;32 bit: a block is always smaller than 4 GB
      .if Mbi.State == MEM_COMMIT
        add XWORD ptr [xbx].MEMBLOCK.qCommit, xax
        .if Mbi.Protect & PAGE_GUARD
          or dHints, BIT00
        .endif
      .endif
    .endif
    mov xax, Mbi.BaseAddress
    add xax, Mbi.RegionSize
    .if CARRY? || ZERO?                                 ;End of the 32 bit address space
      .if xOpen != 0
        OCall xsi.AddBlock, xbx, dType, dHints
      .endif
      .break
    .endif
    mov xAddress, xax
  .endw

  invoke QueryPerformanceCounter, addr qEnd
  invoke QueryPerformanceFrequency, addr qFreq
  fild qEnd
  fild qBegin
  fsubp st(1), st(0)
  fmul $CReal4(1000000.0)                               ;[microseconds]
  fild qFreq
  fdivp st(1), st(0)
  fistp [xsi].dScanUs
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MemScan.SetMark
; Purpose:    Remember the present state. All changes are shown compared with it.
; Arguments:  None.
; Return:     Nothing.

Method MemScan.SetMark, uses xbx xdi xsi
  SetObject xsi
  imul eax, [xsi].dBlocks, sizeof MEMBLOCK
  invoke MemClone, [xsi].pMarkBlocks, [xsi].pBlocks, eax
  m2m [xsi].dMarkBlocks, [xsi].dBlocks, eax
  mov [xsi].dMarkRow, 0
  m2m [xsi].dMarkTick, [xsi].dTicks[0], eax
  m2m [xsi].r4PrivateMark, [xsi].r4Private, eax
  lea xbx, [xsi].Lanes
  mov edi, LANE_COUNT
  .while edi != 0
    m2m [xbx].MEMLANE.r4Mark, [xbx].MEMLANE.r4Bytes[0], eax
    m2m [xbx].MEMLANE.dMarkBlocks, [xbx].MEMLANE.dBlocks, eax
    mov [xbx].MEMLANE.bSteady, FALSE
    add xbx, sizeof MEMLANE
    dec edi
  .endw
MethodEnd
