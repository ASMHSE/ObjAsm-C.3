; ==================================================================================================
; Title:      DiskView3D_Disk.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    Read the names, sizes and dates of all files of a folder in the background.
; Notes:      - The files are only listed, never opened or changed.
;             - The nodes are stored in the order they are found: the children of a folder follow each
;               other and every folder comes before its children. So the list of the nodes is also the
;               list of the folders that have to be read.
;             - Later changes (see DiskView3D_Update.inc) keep only the first rule: the children of a
;               folder follow each other. They get other numbers if there is no place behind them, and
;               the application is told, see DiskNodeMoved. Unused nodes have the flag NODE_FREE.
;             - Several threads read, one folder each. A folder is collected in the memory of the
;               thread and is added to the tree when it is complete, protected by the critical section.
;               Everybody who reads the tree has to use Enter and Leave.
;             - Junctions and symbolic links are not followed, nothing is counted twice because of them.
; ==================================================================================================


DiskTreeID          equ   900031                        ;Used only in this application

if TARGET_BITNESS eq 64
  DISK_NODES        equ   40000000                      ;Address space, memory is used when needed
  DISK_CHARS        equ   1200000000                    ;Characters of all names
  READER_COUNT      equ   8                             ;Most threads that read
  READER_NODES      equ   16000000                      ;Largest folder, address space for each thread
  READER_CHARS      equ   500000000
else
  DISK_NODES        equ   4500000                       ;The 32 bit version has only 2 GB for everything
  DISK_CHARS        equ   110000000
  READER_COUNT      equ   4
  READER_NODES      equ   500000
  READER_CHARS      equ   12000000
endif
DISK_HASH           equ   16*1024*1024                  ;Largest hash table for the names of a folder
DISK_COMMIT         equ   1024*1024                     ;[BYTE]
DISK_PATH_CHARS     equ   33000                         ;Longest path of Windows is 32767
DISK_TOP_COUNT      equ   100                           ;Lines of the list
DISK_FIND_CHARS     equ   40                            ;Longest text for the search
DISK_TYPES          equ   512                           ;Hash table of the extensions, power of 2

NODE_FOLDER         equ   0001h
NODE_LOCKED         equ   0002h                         ;Windows does not let us read it
NODE_LINK           equ   0004h                         ;Junction or symbolic link
NODE_MATCH          equ   0008h                         ;Found by the search
NODE_HAS_MATCH      equ   0010h                         ;Contains something that was found
NODE_INSIDE         equ   0020h                         ;Belongs to the folder that is shown
NODE_READ           equ   0040h                         ;Folder is complete
NODE_FREE           equ   0080h                         ;Not used
NODE_DIRTY          equ   00010000h                     ;Has to be read again (bits 8 to 15: TYPE_xxx)
NODE_DEEP           equ   00020000h                     ;  with all folders inside
NODE_SEEN           equ   00040000h                     ;Used by Apply
NODE_FOUND_BITS     equ   NODE_MATCH or NODE_HAS_MATCH or NODE_INSIDE

TYPE_OTHER          equ   0                             ;Bits 8 to 15 of dFlags
TYPE_PICTURE        equ   1
TYPE_VIDEO          equ   2
TYPE_MUSIC          equ   3
TYPE_DOCUMENT       equ   4
TYPE_PROGRAM        equ   5
TYPE_SOURCE         equ   6
TYPE_ARCHIVE        equ   7
TYPE_COUNT          equ   8

DISKNODE struc
  dParent       DWORD     ?
  dChild        DWORD     ?                             ;First child
  dChildren     DWORD     ?                             ;Number of children, they follow each other
  dNameAt       DWORD     ?                             ;First character in the list of the names
  qSize         QWORD     ?                             ;Folder: everything inside
  qTime         QWORD     ?                             ;Last change, folder: newest file inside
  dFiles        DWORD     ?                             ;Folder: number of files inside
  dFlags        DWORD     ?                             ;NODE_xxx and TYPE_xxx
  dNameLen      DWORD     ?
  dBlock        DWORD     ?                             ;Number of its building, set by the city
DISKNODE ends

DISKTYPE struc
  dHash         DWORD     ?
  dKind         DWORD     ?
DISKTYPE ends

DISKTOP struc
  dNode         DWORD     ?
  dUnused       DWORD     ?
  qSize         QWORD     ?
DISKTOP ends

FOUNDITEM struc                                         ;File or folder that was found, the name follows
  dBytes        DWORD     ?                             ;With the name, multiple of 8
  dNameLen      DWORD     ?
  dFlags        DWORD     ?                             ;NODE_xxx and TYPE_xxx
  bKnown        DWORD     ?                             ;Used by Apply
  qSize         QWORD     ?
  qTime         QWORD     ?
FOUNDITEM ends

DISKREADER struc                                        ;Memory of a thread that reads
  pNodes        POINTER   ?                             ;Content of the folder, not in the tree yet
  xNodeBytes    XWORD     ?                             ;Committed
  pNames        POINTER   ?
  xNameBytes    XWORD     ?
  cPath         WCHAR     DISK_PATH_CHARS + 16 dup(?)
DISKREADER ends

APPLY_NEW           equ   1                             ;Something is new or has gone
APPLY_SIZE          equ   2                             ;A size or date has changed

DiskNodeMoved proto :POINTER, :DWORD, :DWORD, :DWORD    ;-> Tree, old number, new number, TRUE = deleted

Object DiskTree, DiskTreeID, Primer
  StaticMethod    Apply,            DWORD, POINTER, DWORD
  RedefineMethod  Done
  RedefineMethod  Init,             POINTER
  StaticMethod    Enter
  StaticMethod    FileKind,         POINTER, DWORD
  StaticMethod    Find,             DWORD, POINTER
  StaticMethod    Like,             POINTER, DWORD, POINTER
  StaticMethod    FreeTree,         DWORD, DWORD
  StaticMethod    GetNode,          DWORD
  StaticMethod    GetNodeName,      DWORD
  StaticMethod    GetPath,          DWORD, POINTER, DWORD
  StaticMethod    Leave_
  StaticMethod    LongPath,         DWORD, POINTER
  StaticMethod    MoreMemory,       POINTER, POINTER, XWORD
  StaticMethod    MoveNode,         DWORD, DWORD
  StaticMethod    ReadFolder,       DWORD, POINTER
  StaticMethod    ReadTree
  StaticMethod    Start,            POINTER
  StaticMethod    Stop

  DefineVariable  pNodes,           POINTER,      NULL
  DefineVariable  pNames,           POINTER,      NULL
  DefineVariable  xNodeBytes,       XWORD,        0       ;Committed
  DefineVariable  xNameBytes,       XWORD,        0
  DefineVariable  dNodes,           DWORD,        0       ;Linked nodes
  DefineVariable  dMaxNodes,        DWORD,        0
  DefineVariable  dMaxChars,        DWORD,        0
  DefineVariable  dNames,           DWORD,        0       ;Used characters
  DefineVariable  dNow,             DWORD,        0       ;Next node, all folders before it are read
  DefineVariable  dBusy,            DWORD,        0       ;Threads that read a folder at the moment
  DefineVariable  dRunning,         DWORD,        0       ;Threads that have not ended
  DefineVariable  dLocked,          DWORD,        0       ;Folders without permission
  DefineVariable  bReading,         DWORD,        FALSE
  DefineVariable  bFull,            DWORD,        FALSE   ;Too many files
  DefineVariable  dStop,            DWORD,        FALSE
  DefineVariable  dThreads,         DWORD,        0
  DefineVariable  hThreads,         HANDLE,       READER_COUNT dup(0)
  DefineVariable  hNews,            HANDLE,       0       ;Semaphore: more folders, or the end
  DefineVariable  dWaiting,         DWORD,        0       ;Threads that wait for it
  DefineVariable  pFold,            POINTER,      NULL    ;Lower case of all characters
  DefineVariable  pHash,            POINTER,      NULL    ;Names of a folder, used by Apply
  DefineVariable  xHashBytes,       XWORD,        0
  DefineVariable  dFound,           DWORD,        0       ;Result of Find
  DefineVariable  qFoundSize,       QWORD,        0
  DefineVariable  qLargest,         QWORD,        0       ;Size of the largest file, set by Find
  DefineVariable  dTop,             DWORD,        0       ;Used lines of Top
  DefineVariable  Top_,             DISKTOP,      DISK_TOP_COUNT dup({})
  DefineVariable  Types,            DISKTYPE,     DISK_TYPES dup({})
  DefineVariable  Lock_,            CRITICAL_SECTION, {}
ObjectEnd

.const
CStr szTypes1, "jpg jpeg png gif bmp tif tiff webp ico cur svg raw cr2 cr3 nef arw dng heic psd xcf tga dds jfif avif"
CStr szTypes2, "mp4 mkv avi mov wmv flv webm m4v mpg mpeg ts m2ts vob 3gp ogv mts"
CStr szTypes3, "mp3 flac wav ogg wma aac m4a opus mid midi aif aiff ape"
CStr szTypes4, "pdf doc docx xls xlsx ppt pptx txt rtf odt ods odp epub md csv chm hlp html htm eml pst msg xps one"
CStr szTypes5, "exe dll sys msi ocx drv scr com cpl mui efi msix appx jar apk pyd node so cab"
CStr szTypes6, "asm inc c h cpp hpp cc cs py js jsx tsx java rc bat cmd ps1 sh lua go rs php rb css json xml yml yaml vb pas sql cu cl hlsl glsl sln vcxproj"
CStr szTypes7, "zip 7z rar gz tar bz2 xz iso img vhd vhdx vmdk vdi wim esd bak"
align @WordSize
TypeLists         POINTER   offset szTypes1, offset szTypes2, offset szTypes3, offset szTypes4
                  POINTER   offset szTypes5, offset szTypes6, offset szTypes7

.code
; --------------------------------------------------------------------------------------------------
; Macros:     QAdd, QSub, QCopy, QCompare
; Purpose:    Add, subtract, copy and compare QWORDs in memory. They change eax, ecx and edx.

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

QSub macro Dst:req, Src:req
  if TARGET_BITNESS eq 64
    mov rax, QWORD ptr Src
    sub QWORD ptr Dst, rax
  else
    mov eax, DWORD ptr Src[0]
    mov edx, DWORD ptr Src[4]
    sub DWORD ptr Dst[0], eax
    sbb DWORD ptr Dst[4], edx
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

QCompare macro ValA:req, ValB:req                       ;;Flags like cmp: use ja or jbe
  local @@Ready
  mov eax, DWORD ptr ValA[4]
  cmp eax, DWORD ptr ValB[4]
  jne @@Ready
  mov eax, DWORD ptr ValA[0]
  cmp eax, DWORD ptr ValB[0]
@@Ready:
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  DiskTypeHash
; Purpose:    Hash of an extension.
; Arguments:  Arg1: -> Characters.
;             Arg2: Number of characters.
; Return:     eax = hash, not 0. xcx -> behind the characters.

DiskTypeHash proc uses xbx, pText:POINTER, dCount:DWORD
  mov ebx, dCount
  ?mov ecx, pText
  mov eax, 811C9DC5h                                    ;FNV-1a hash: start value and prime number
  .while ebx != 0
    movzx edx, WORD ptr [xcx]
    .if edx >= "A" && edx <= "Z"
      add edx, 32                                       ;Capital letters like small ones
    .endif
    xor eax, edx
    imul eax, eax, 16777619
    add xcx, 2
    dec ebx
  .endw
  or eax, 1                                             ;0 means: free place in the table
  ret
DiskTypeHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DiskThread
; Purpose:    Thread that reads the tree.
; Arguments:  Arg1: -> DiskTree.
; Return:     eax = 0.

DiskThread proc uses xsi, pTree:POINTER
  mov xsi, pTree
  OCall xsi::DiskTree.ReadTree
  xor eax, eax
  ret
DiskThread endp

; ==================================================================================================
;    DiskTree implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Apply
; Purpose:    Compare a folder with its new list and change the tree. Not while the tree is read.
; Arguments:  Arg1: Folder.
;             Arg2: -> FOUNDITEMs.
;             Arg3: Number of them.
; Return:     eax = APPLY_xxx.
; Note:       New folders do not have the flag NODE_READ, their content has to be read.

Method DiskTree.Apply, uses xbx xdi xsi, dFolder:DWORD, pItems:POINTER, dItems:DWORD
  local dMask:DWORD, xBytes:XWORD, dResult:DWORD, dFiles:DWORD, qDelta:QWORD, dMissing:DWORD, pFolder:POINTER
  local dCount:DWORD, dNode:DWORD, dSpace:DWORD, dFirst:DWORD, qNewest:QWORD, dLen:DWORD

  SetObject xsi
  mov dResult, 0
  mov dFiles, 0
  m2z DWORD ptr qDelta[0]
  m2z DWORD ptr qDelta[4]
  m2m dMissing, dItems, eax
  OCall xsi.GetNode, dFolder
  mov pFolder, xax
  mov ecx, [xax].DISKNODE.dFlags
  .if ecx & NODE_LOCKED                                 ;It can be read now
    and [xax].DISKNODE.dFlags, not NODE_LOCKED
    dec [xsi].dLocked
    or dResult, APPLY_SIZE
  .endif
  .if !(ecx & NODE_READ)
    or [xax].DISKNODE.dFlags, NODE_READ
    or dResult, APPLY_SIZE
  .endif

  ;Hash table with the names of the known children
  mov ecx, [xax].DISKNODE.dChildren
  add ecx, ecx
  mov eax, 16
  .while eax < ecx
    add eax, eax
  .endw
  .if eax > DISK_HASH                                   ;Millions of files in one folder: no update
    mov eax, dResult
    ExitMethod
  .endif
  lea ecx, [eax - 1]
  mov dMask, ecx
  shl eax, 2                                            ;4 = size of a DWORD
  mov xBytes, xax
  OCall xsi.MoreMemory, [xsi].pHash, addr [xsi].xHashBytes, xBytes
  .if eax == FALSE
    mov eax, dResult
    ExitMethod
  .endif
  mov xdi, [xsi].pHash
  mov ecx, dMask
  inc ecx
  xor eax, eax
  rep stosd
  mov xcx, pFolder
  m2m dCount, [xcx].DISKNODE.dChildren, eax
  m2m dNode, [xcx].DISKNODE.dChild, eax
  .while dCount != 0
    OCall xsi.GetNode, dNode
    mov xbx, xax
    mov xdi, $OCall(xsi.GetNodeName, dNode)
    invoke DiskTypeHash, xdi, [xbx].DISKNODE.dNameLen
    and eax, dMask
    mov xdi, [xsi].pHash
    .while DWORD ptr [xdi + 4*xax] != 0
      inc eax
      and eax, dMask
    .endw
    mov ecx, dNode                                      ;Never 0, because the first node is no child
    mov DWORD ptr [xdi + 4*xax], ecx
    inc dNode
    dec dCount
  .endw

  ;What is already known?
  mov xdi, pItems
  m2m dCount, dItems, eax
  .while dCount != 0
    mov [xdi].FOUNDITEM.bKnown, FALSE
    m2m dLen, [xdi].FOUNDITEM.dNameLen, eax
    invoke DiskTypeHash, addr [xdi + sizeof FOUNDITEM], dLen
    and eax, dMask
    mov dSpace, eax                                     ;Place in the hash table
    .while TRUE
      mov eax, dSpace
      mov xcx, [xsi].pHash
      mov eax, DWORD ptr [xcx + 4*xax]
      .break .if eax == 0
      mov dNode, eax
      OCall xsi.GetNode, dNode
      mov xbx, xax
      mov eax, [xbx].DISKNODE.dNameLen
      .if eax == dLen
        OCall xsi.GetNodeName, dNode
        mov xdx, xax
        xor ecx, ecx
        .while ecx < dLen
          mov ax, WORD ptr [xdx + 2*xcx]
          .break .if ax != WORD ptr [xdi + 2*xcx + sizeof FOUNDITEM]
          inc ecx
        .endw
        .if ecx == dLen
          mov eax, [xbx].DISKNODE.dFlags
          xor eax, [xdi].FOUNDITEM.dFlags
          and eax, NODE_FOLDER or NODE_LINK
          .if eax == 0                                  ;Not if a file has replaced a folder
            or [xbx].DISKNODE.dFlags, NODE_SEEN
            mov [xdi].FOUNDITEM.bKnown, TRUE
            dec dMissing
            .if !([xbx].DISKNODE.dFlags & NODE_FOLDER)
              QCompare [xbx].DISKNODE.qSize, [xdi].FOUNDITEM.qSize
              .if !ZERO?
                QSub qDelta, [xbx].DISKNODE.qSize
                QAdd qDelta, [xdi].FOUNDITEM.qSize
                QCopy [xbx].DISKNODE.qSize, [xdi].FOUNDITEM.qSize
                or dResult, APPLY_SIZE
              .endif
              QCompare [xbx].DISKNODE.qTime, [xdi].FOUNDITEM.qTime
              .if !ZERO?
                QCopy [xbx].DISKNODE.qTime, [xdi].FOUNDITEM.qTime
                or dResult, APPLY_SIZE
              .endif
            .endif
          .endif
          .break
        .endif
      .endif
      inc dSpace
      mov eax, dMask
      and dSpace, eax
    .endw
    mov eax, [xdi].FOUNDITEM.dBytes
    add xdi, xax
    dec dCount
  .endw

  ;Remove what has gone: the last child takes its place
  mov xdi, pFolder
  m2m dCount, [xdi].DISKNODE.dChildren, eax
  .while dCount != 0
    dec dCount
    mov eax, [xdi].DISKNODE.dChild
    add eax, dCount
    mov dNode, eax
    OCall xsi.GetNode, dNode
    mov xbx, xax
    .if [xbx].DISKNODE.dFlags & NODE_SEEN
      and [xbx].DISKNODE.dFlags, not NODE_SEEN
    .else
      or dResult, APPLY_NEW
      QSub qDelta, [xbx].DISKNODE.qSize
      mov eax, [xbx].DISKNODE.dFiles
      sub dFiles, eax
      OCall xsi.FreeTree, dNode, dFolder
      dec [xdi].DISKNODE.dChildren
      mov eax, [xdi].DISKNODE.dChild
      add eax, [xdi].DISKNODE.dChildren
      .if eax != dNode
        mov dFirst, eax
        OCall xsi.MoveNode, dFirst, dNode
      .endif
    .endif
  .endw

  .if dMissing != 0
    or dResult, APPLY_NEW
    ;Unused nodes behind the children
    mov eax, [xdi].DISKNODE.dChildren
    mov dSpace, eax
    add eax, dMissing
    mov dCount, eax                                     ;Needed
    mov eax, dSpace
    .if eax != 0
      add eax, [xdi].DISKNODE.dChild
      mov dNode, eax
      .while TRUE
        mov eax, dSpace
        .break .if eax >= dCount
        mov eax, dNode
        .break .if eax >= [xsi].dNodes
        OCall xsi.GetNode, dNode
        .break .if !([xax].DISKNODE.dFlags & NODE_FREE)
        inc dNode
        inc dSpace
      .endw
    .endif
    mov eax, dCount
    .if eax > dSpace
      ;Move them all to the end of the list, with some more space for the next time
      .if [xdi].DISKNODE.dChildren != 0
        mov ecx, eax
        shr ecx, 2                                      ;25 % more
        lea eax, [eax + ecx + 2]
      .endif
      mov dSpace, eax
      add eax, [xsi].dNodes
      jc @@Full
      cmp eax, [xsi].dMaxNodes
      jae @@Full
      mov ecx, sizeof DISKNODE
      imul xax, xcx
      mov xBytes, xax
      OCall xsi.MoreMemory, [xsi].pNodes, addr [xsi].xNodeBytes, xBytes
      test eax, eax
      jz @@Full
      m2m dFirst, [xsi].dNodes, eax
      mov eax, dSpace
      add [xsi].dNodes, eax
      m2m dNode, dFirst, eax
      .while dSpace != 0
        OCall xsi.GetNode, dNode
        mov [xax].DISKNODE.dFlags, NODE_FREE
        m2z [xax].DISKNODE.dChildren
        inc dNode
        dec dSpace
      .endw
      xor ebx, ebx
      .while ebx < [xdi].DISKNODE.dChildren
        mov eax, [xdi].DISKNODE.dChild
        add eax, ebx
        mov dNode, eax
        mov eax, dFirst
        add eax, ebx
        mov dSpace, eax
        OCall xsi.MoveNode, dNode, dSpace
        inc ebx
      .endw
      m2m [xdi].DISKNODE.dChild, dFirst, eax
    .endif

    ;Add the new ones
    mov xdi, pItems
    .while dMissing != 0
      .if [xdi].FOUNDITEM.bKnown == FALSE
        mov eax, [xdi].FOUNDITEM.dNameLen
        inc eax
        mov dLen, eax
        add eax, [xsi].dNames
        jc @@Full
        cmp eax, [xsi].dMaxChars
        jae @@Full
        add xax, xax
        mov xBytes, xax
        OCall xsi.MoreMemory, [xsi].pNames, addr [xsi].xNameBytes, xBytes
        test eax, eax
        jz @@Full
        mov xcx, pFolder
        mov eax, [xcx].DISKNODE.dChild
        add eax, [xcx].DISKNODE.dChildren
        inc [xcx].DISKNODE.dChildren
        mov dNode, eax
        OCall xsi.GetNode, dNode
        mov xbx, xax
        m2m [xbx].DISKNODE.dParent, dFolder, eax
        m2z [xbx].DISKNODE.dChild
        m2z [xbx].DISKNODE.dChildren
        m2z [xbx].DISKNODE.dBlock
        m2m [xbx].DISKNODE.dNameAt, [xsi].dNames, eax
        m2m [xbx].DISKNODE.dNameLen, [xdi].FOUNDITEM.dNameLen, eax
        m2m [xbx].DISKNODE.dFlags, [xdi].FOUNDITEM.dFlags, eax
        QCopy [xbx].DISKNODE.qTime, [xdi].FOUNDITEM.qTime
        .if [xbx].DISKNODE.dFlags & NODE_FOLDER
          m2z [xbx].DISKNODE.dFiles
          m2z DWORD ptr [xbx].DISKNODE.qSize[0]
          m2z DWORD ptr [xbx].DISKNODE.qSize[4]
        .else
          mov [xbx].DISKNODE.dFiles, 1
          QCopy [xbx].DISKNODE.qSize, [xdi].FOUNDITEM.qSize
          QAdd qDelta, [xbx].DISKNODE.qSize
          inc dFiles
        .endif
        OCall xsi.GetNodeName, dNode
        xor ecx, ecx
        mov xdx, xax
        .while ecx < dLen                               ;With the final 0
          mov ax, WORD ptr [xdi + 2*xcx + sizeof FOUNDITEM]
          mov WORD ptr [xdx + 2*xcx], ax
          inc ecx
        .endw
        add [xsi].dNames, ecx
        dec dMissing
      .endif
      mov eax, [xdi].FOUNDITEM.dBytes
      add xdi, xax
    .endw
  .endif
  jmp @@Sums
@@Full:
  mov [xsi].bFull, TRUE

@@Sums:
  ;Sums and dates of this folder and all folders above
  .if dResult != 0
    m2m dNode, dFolder, eax
    .while TRUE
      OCall xsi.GetNode, dNode
      mov xbx, xax
      mov eax, dFiles
      add [xbx].DISKNODE.dFiles, eax
      QAdd [xbx].DISKNODE.qSize, qDelta
      m2z DWORD ptr qNewest[0]
      m2z DWORD ptr qNewest[4]
      m2m dCount, [xbx].DISKNODE.dChildren, eax
      .if eax != 0
        OCall xsi.GetNode, [xbx].DISKNODE.dChild
        mov xdi, xax
        .while dCount != 0
          QCompare [xdi].DISKNODE.qTime, qNewest
          .if !CARRY? && !ZERO?
            QCopy qNewest, [xdi].DISKNODE.qTime
          .endif
          add xdi, sizeof DISKNODE
          dec dCount
        .endw
        QCopy [xbx].DISKNODE.qTime, qNewest
      .endif
      .break .if dNode == 0
      m2m dNode, [xbx].DISKNODE.dParent, eax
    .endw
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method DiskTree.Done, uses xsi
  SetObject xsi
  OCall xsi.Stop
  for Item, <pNodes, pNames, pFold, pHash>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  .if [xsi].hNews != 0
    invoke CloseHandle, [xsi].hNews
    m2z [xsi].hNews
  .endif
  invoke DeleteCriticalSection, addr [xsi].Lock_
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    DiskTree.Enter, DiskTree.Leave_
; Purpose:    Protect the tree while it is used.
; Arguments:  None.
; Return:     Nothing.

Method DiskTree.Enter, uses xsi
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock_
MethodEnd

Method DiskTree.Leave_, uses xsi
  SetObject xsi
  invoke LeaveCriticalSection, addr [xsi].Lock_
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.FileKind
; Purpose:    Get the kind of a file from the characters behind the last dot.
; Arguments:  Arg1: -> Name.
;             Arg2: Number of characters.
; Return:     eax = TYPE_xxx in the bits 8 to 15.

Method DiskTree.FileKind, uses xdi xsi, pName:POINTER, dChars:DWORD
  SetObject xsi
  mov xdi, pName
  mov ecx, dChars
  .while ecx != 0
    dec ecx
    .break .if WORD ptr [xdi + 2*xcx] == "."
  .endw
  .if WORD ptr [xdi + 2*xcx] == "."
    lea xdi, [xdi + 2*xcx + 2]
    mov eax, dChars
    sub eax, ecx
    dec eax
    mov dChars, eax
    .if eax != 0 && eax <= 8                            ;Longest extension in the lists
      invoke DiskTypeHash, xdi, dChars
      mov ecx, eax
      and ecx, DISK_TYPES - 1
      .while [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dHash != 0
        .if eax == [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dHash
          mov eax, [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dKind
          shl eax, 8
          ExitMethod
        .endif
        inc ecx
        and ecx, DISK_TYPES - 1
      .endw
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Like
; Purpose:    Compare a whole name with a pattern: * = any characters or none, ? = one character.
; Arguments:  Arg1: -> Name, not zero terminated.
;             Arg2: Length of the name in characters.
;             Arg3: -> Pattern in lower case, zero terminated.
; Return:     eax = TRUE if the name fits.

Method DiskTree.Like, uses xbx xdi xsi, pName:POINTER, dChars:DWORD, pPattern:POINTER
  local pEnd:POINTER, pStar:POINTER, pRetry:POINTER

  SetObject xsi
  mov xbx, [xsi].pFold
  mov xdi, pName
  mov eax, dChars
  lea xax, [xdi + 2*xax]
  mov pEnd, xax
  mov pStar, NULL
  mov xsi, pPattern                                     ;xsi -> pattern from here on
  .while xdi < pEnd
    movzx ecx, WORD ptr [xsi]
    .if ecx == "*"
      add xsi, 2
      mov pStar, xsi                                    ;-> Behind the last *
      mov pRetry, xdi                                   ;It stands for no character at first
    .else
      movzx eax, WORD ptr [xdi]
      movzx eax, WORD ptr [xbx + 2*xax]
      .if eax == ecx || ecx == "?"
        add xsi, 2
        add xdi, 2
      .else
        mov xsi, pStar
        .if xsi == NULL
          xor eax, eax
          ExitMethod
        .endif
        mov xdi, pRetry                                 ;The last * takes one more character
        add xdi, 2
        mov pRetry, xdi
      .endif
    .endif
  .endw
  .while WORD ptr [xsi] == "*"
    add xsi, 2
  .endw
  xor eax, eax
  .if WORD ptr [xsi] == 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Find
; Purpose:    Collect the largest files or the largest things with a certain name.
; Arguments:  Arg1: Folder.
;             Arg2: -> Part of the name. With * or ? it is a pattern for the whole name. Empty: all files.
; Return:     Nothing. dFound, qFoundSize, qLargest, dTop, Top_ and the flags of the nodes are set.

Method DiskTree.Find, uses xbx xdi xsi, dFolder:DWORD, pText:POINTER
  local dIndex:DWORD, dChars:DWORD, cPart[DISK_FIND_CHARS + 2]:WCHAR, pName:POINTER, dStarts:DWORD, dLine:DWORD
  local dEnd:DWORD, dAbove:DWORD, bPattern:DWORD

  SetObject xsi
  mov bPattern, FALSE
  ;Lower case of the text
  mov xdi, pText
  xor ecx, ecx
  .while ecx < DISK_FIND_CHARS
    movzx eax, WORD ptr [xdi + 2*xcx]
    .break .if eax == 0
    .if eax == "*" || eax == "?"
      mov bPattern, TRUE
    .endif
    mov xdx, [xsi].pFold
    movzx eax, WORD ptr [xdx + 2*xax]
    mov cPart[2*xcx], ax
    inc ecx
  .endw
  mov cPart[2*xcx], 0
  mov dChars, ecx
  mov [xsi].dFound, 0
  mov [xsi].dTop, 0
  m2z DWORD ptr [xsi].qFoundSize[0]
  m2z DWORD ptr [xsi].qFoundSize[4]
  m2z DWORD ptr [xsi].qLargest[0]
  m2z DWORD ptr [xsi].qLargest[4]

  OCall xsi.Enter
  m2m dIndex, dFolder, eax
  mov dEnd, 0
  OCall xsi.GetNode, dIndex
  mov xbx, xax
  .while TRUE
    and [xbx].DISKNODE.dFlags, not NODE_FOUND_BITS
    or [xbx].DISKNODE.dFlags, NODE_INSIDE
    mov eax, dIndex
    .if eax != dFolder
      .if !([xbx].DISKNODE.dFlags & NODE_FOLDER)
        QCompare [xbx].DISKNODE.qSize, [xsi].qLargest
        .if !CARRY? && !ZERO?
          QCopy [xsi].qLargest, [xbx].DISKNODE.qSize
        .endif
      .endif
      .if dChars == 0
        test [xbx].DISKNODE.dFlags, NODE_FOLDER
        jnz @@Next
      .else
        .if bPattern != FALSE
          mov eax, [xbx].DISKNODE.dNameAt
          mov xdi, [xsi].pNames
          lea xdi, [xdi + 2*xax]
          OCall xsi.Like, xdi, [xbx].DISKNODE.dNameLen, addr cPart
          test eax, eax
          jz @@Next
          jmp @@Match
        .endif
        ;Compare
        mov eax, [xbx].DISKNODE.dNameLen
        sub eax, dChars
        js @@Next
        inc eax
        mov dStarts, eax
        mov eax, [xbx].DISKNODE.dNameAt
        mov xdi, [xsi].pNames
        lea xdi, [xdi + 2*xax]
        mov xdx, [xsi].pFold
        .while dStarts != 0
          xor ecx, ecx
          .while ecx < dChars
            movzx eax, WORD ptr [xdi + 2*xcx]
            movzx eax, WORD ptr [xdx + 2*xax]
            cmp ax, cPart[2*xcx]
            jne @F
            inc ecx
          .endw
          jmp @@Match
        @@:
          add xdi, 2
          dec dStarts
        .endw
        jmp @@Next
      @@Match:
        or [xbx].DISKNODE.dFlags, NODE_MATCH
        m2m dAbove, dIndex, eax                          ;Mark the folders above
        .while TRUE
          OCall xsi.GetNode, dAbove
          m2m dAbove, [xax].DISKNODE.dParent, ecx
          OCall xsi.GetNode, dAbove
          .break .if [xax].DISKNODE.dFlags & NODE_HAS_MATCH
          or [xax].DISKNODE.dFlags, NODE_HAS_MATCH
          mov eax, dAbove
          .break .if eax == dFolder
        .endw
      .endif

      inc [xsi].dFound
      .if !([xbx].DISKNODE.dFlags & NODE_FOLDER)
        QAdd [xsi].qFoundSize, [xbx].DISKNODE.qSize
      .endif
      ;Insert into the list, largest first
      mov ecx, [xsi].dTop
      lea xdi, [xsi].Top_
      imul eax, ecx, sizeof DISKTOP
      add xdi, xax                                    ;xdi -> first free line
      .if ecx == DISK_TOP_COUNT
        QCompare [xbx].DISKNODE.qSize, [xdi - sizeof DISKTOP].DISKTOP.qSize
        jbe @@Next
        sub xdi, sizeof DISKTOP                       ;Replaces the smallest one
        dec ecx
      .else
        inc [xsi].dTop
      .endif
      mov dLine, ecx
      .while dLine != 0
        QCompare [xbx].DISKNODE.qSize, [xdi - sizeof DISKTOP].DISKTOP.qSize
        .break .if !ZERO? && CARRY?
        .break .if ZERO?
        m2m [xdi].DISKTOP.dNode, [xdi - sizeof DISKTOP].DISKTOP.dNode, eax
        QCopy [xdi].DISKTOP.qSize, [xdi - sizeof DISKTOP].DISKTOP.qSize
        sub xdi, sizeof DISKTOP
        dec dLine
      .endw
      m2m [xdi].DISKTOP.dNode, dIndex, eax
      QCopy [xdi].DISKTOP.qSize, [xbx].DISKNODE.qSize
    .endif
  @@Next:
    ;First child, next one in the same folder or in a folder above
    mov eax, [xbx].DISKNODE.dChildren
    .if eax != 0
      mov ecx, [xbx].DISKNODE.dChild
      mov dIndex, ecx
      add eax, ecx
      mov dEnd, eax
      OCall xsi.GetNode, dIndex
      mov xbx, xax
    .else
      .while TRUE
        mov eax, dIndex
        .break .if eax == dFolder
        inc eax
        .if eax < dEnd
          mov dIndex, eax
          add xbx, sizeof DISKNODE
          .break
        .endif
        m2m dIndex, [xbx].DISKNODE.dParent, eax
        OCall xsi.GetNode, dIndex
        mov xbx, xax
        OCall xsi.GetNode, [xbx].DISKNODE.dParent
        mov ecx, [xax].DISKNODE.dChild
        add ecx, [xax].DISKNODE.dChildren
        mov dEnd, ecx
      .endw
      mov eax, dIndex
      .break .if eax == dFolder
    .endif
  .endw
  OCall xsi.Leave_
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.FreeTree
; Purpose:    Forget a node and everything inside.
; Arguments:  Arg1: Number of the node.
;             Arg2: Folder that contained it.
; Return:     Nothing. The list of the children and the sums are changed by the caller.

Method DiskTree.FreeTree, uses xbx xsi, dTopNode:DWORD, dFolder:DWORD
  local dIndex:DWORD, dEnd:DWORD

  SetObject xsi
  m2m dIndex, dTopNode, eax
  mov dEnd, 0
  OCall xsi.GetNode, dIndex
  mov xbx, xax
  .while TRUE
    .if [xbx].DISKNODE.dFlags & NODE_LOCKED
      dec [xsi].dLocked
    .endif
    invoke DiskNodeMoved, xsi, dIndex, dFolder, TRUE
    mov [xbx].DISKNODE.dFlags, NODE_FREE
    ;First child, next one in the same folder or in a folder above
    mov eax, [xbx].DISKNODE.dChildren
    .if eax != 0
      mov ecx, [xbx].DISKNODE.dChild
      mov dIndex, ecx
      add eax, ecx
      mov dEnd, eax
      OCall xsi.GetNode, dIndex
      mov xbx, xax
    .else
      .while TRUE
        mov eax, dIndex
        .break .if eax == dTopNode
        inc eax
        .if eax < dEnd
          mov dIndex, eax
          add xbx, sizeof DISKNODE
          .break
        .endif
        m2m dIndex, [xbx].DISKNODE.dParent, eax
        OCall xsi.GetNode, dIndex
        mov xbx, xax
        OCall xsi.GetNode, [xbx].DISKNODE.dParent
        mov ecx, [xax].DISKNODE.dChild
        add ecx, [xax].DISKNODE.dChildren
        mov dEnd, ecx
      .endw
      mov eax, dIndex
      .break .if eax == dTopNode
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.GetNode
; Purpose:    Get the address of a node.
; Arguments:  Arg1: Number of the node.
; Return:     xax -> DISKNODE.

Method DiskTree.GetNode, uses xsi, dIndex:DWORD
  SetObject xsi
  mov ecx, dIndex
if TARGET_BITNESS eq 64
  imul rax, rcx, sizeof DISKNODE
else
  imul eax, ecx, sizeof DISKNODE
endif
  add xax, [xsi].pNodes
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.GetNodeName
; Purpose:    Get the name of a node. The first node has its whole path.
; Arguments:  Arg1: Number of the node.
; Return:     xax -> zero terminated name.

Method DiskTree.GetNodeName, uses xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.GetNode, dIndex
  mov ecx, [xax].DISKNODE.dNameAt
  mov xax, [xsi].pNames
  lea xax, [xax + 2*xcx]
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.GetPath
; Purpose:    Get the path of a node.
; Arguments:  Arg1: Number of the node.
;             Arg2: -> Buffer.
;             Arg3: Size of the buffer in characters.
; Return:     eax = Number of characters without the final 0. 0 = the buffer is too small.

Method DiskTree.GetPath, uses xbx xdi xsi, dIndex:DWORD, pBuffer:POINTER, dSize:DWORD
  local dCount:DWORD, dNode:DWORD

  SetObject xsi
  ;Length
  mov dCount, 0
  m2m dNode, dIndex, eax
  .while TRUE
    OCall xsi.GetNode, dNode
    mov ecx, [xax].DISKNODE.dNameLen
    add dCount, ecx
    .break .if dNode == 0
    m2m dNode, [xax].DISKNODE.dParent, ecx
    .if dNode != 0
      inc dCount                                        ;Backslash
    .else
      mov xcx, [xsi].pNodes
      mov edx, [xcx].DISKNODE.dNameLen
      mov xcx, [xsi].pNames
      .if WORD ptr [xcx + 2*xdx - 2] != "\"
        inc dCount
      .endif
    .endif
  .endw
  mov eax, dCount
  .if eax >= dSize
    mov xcx, pBuffer
    mov WORD ptr [xcx], 0
    xor eax, eax
    ExitMethod
  .endif

  ;Write it from the end to the beginning
  mov xdi, pBuffer
  lea xdi, [xdi + 2*xax]
  mov WORD ptr [xdi], 0
  m2m dNode, dIndex, eax
  .while TRUE
    OCall xsi.GetNode, dNode
    mov ecx, [xax].DISKNODE.dNameLen
    mov edx, [xax].DISKNODE.dNameAt
    m2m dNode, [xax].DISKNODE.dParent, ebx
    mov xbx, xax
    mov xax, [xsi].pNames
    lea xdx, [xax + 2*xdx]
    .while ecx != 0
      dec ecx
      sub xdi, 2
      mov ax, WORD ptr [xdx + 2*xcx]
      mov WORD ptr [xdi], ax
    .endw
    .break .if xbx == [xsi].pNodes
    mov eax, "\"
    .if dNode == 0
      mov xcx, [xsi].pNodes
      mov edx, [xcx].DISKNODE.dNameLen
      mov xcx, [xsi].pNames
      .continue .if WORD ptr [xcx + 2*xdx - 2] == "\"
    .endif
    sub xdi, 2
    mov WORD ptr [xdi], ax
  .endw
  mov eax, dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. pNodes = NULL if it failed.

Method DiskTree.Init, uses xbx xdi xsi, pOwner:POINTER
  local dList:DWORD, dCount:DWORD, xBytes:XWORD, dMaxN:DWORD, dMaxC:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner
  invoke InitializeCriticalSection, addr [xsi].Lock_

  ;Address space, less if there is not enough of it
  mov dMaxN, DISK_NODES
  mov dMaxC, DISK_CHARS
  .while dMaxN > 100000                                 ;Give up below this number
    mov eax, dMaxN
    mov ecx, sizeof DISKNODE
if TARGET_BITNESS eq 64
    imul rax, rcx
else
    imul eax, ecx
endif
    mov xBytes, xax
    mov [xsi].pNodes, $invoke(VirtualAlloc, NULL, xBytes, MEM_RESERVE, PAGE_READWRITE)
    mov eax, dMaxC
    add xax, xax
    mov xBytes, xax
    mov [xsi].pNames, $invoke(VirtualAlloc, NULL, xBytes, MEM_RESERVE, PAGE_READWRITE)
    .break .if [xsi].pNodes != NULL && [xsi].pNames != NULL
    for Item, <pNodes, pNames>
      .if [xsi].Item != NULL
        invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
        m2z [xsi].Item
      .endif
    endm
    shr dMaxN, 1
    shr dMaxC, 1
  .endw
  m2m [xsi].dMaxNodes, dMaxN, eax
  m2m [xsi].dMaxChars, dMaxC, eax

  ;Small letter of each of the 65536 characters. 2 = size of a character
  mov [xsi].hNews, $invoke(CreateSemaphore, NULL, 0, READER_COUNT, NULL)
  mov [xsi].pFold, $invoke(VirtualAlloc, NULL, 2*65536, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  mov [xsi].pHash, $invoke(VirtualAlloc, NULL, sizeof(DWORD)*DISK_HASH, MEM_RESERVE, PAGE_READWRITE)
  .if [xsi].hNews == 0 || [xsi].pFold == NULL || [xsi].pHash == NULL
    .if [xsi].pNodes != NULL
      invoke VirtualFree, [xsi].pNodes, 0, MEM_RELEASE
      m2z [xsi].pNodes
    .endif
    ExitMethod
  .endif
  mov xdi, [xsi].pFold
  xor ecx, ecx
  .while ecx < 65536
    mov WORD ptr [xdi + 2*xcx], cx
    inc ecx
  .endw
  invoke CharLowerBuffW, xdi, 65536

  ;Extensions
  mov dList, 0
  .while dList < TYPE_COUNT - 1
    mov eax, dList
    lea xcx, TypeLists
    mov xdi, [xcx + sizeof(POINTER)*xax]
    .while TRUE
      xor ecx, ecx
      .while WORD ptr [xdi + 2*xcx] > 32
        inc ecx
      .endw
      mov dCount, ecx
      invoke DiskTypeHash, xdi, dCount
      mov ecx, eax
      and ecx, DISK_TYPES - 1
      .while [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dHash != 0
        inc ecx
        and ecx, DISK_TYPES - 1
      .endw
      mov [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dHash, eax
      mov eax, dList
      inc eax
      mov [xsi + sizeof(DISKTYPE)*xcx].$Obj(DiskTree).Types.dKind, eax
      mov eax, dCount
      lea xdi, [xdi + 2*xax]
      .break .if WORD ptr [xdi] == 0
      add xdi, 2
    .endw
    inc dList
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.LongPath
; Purpose:    Get a path that Windows accepts without a limit: \\?\D:\... or \\?\UNC\Server\...
; Arguments:  Arg1: Number of the node.
;             Arg2: -> Buffer for DISK_PATH_CHARS + 16 characters.
; Return:     xax -> Path in the buffer, NULL if it is too long.

Method DiskTree.LongPath, uses xbx xdi xsi, dIndex:DWORD, pBuffer:POINTER
  SetObject xsi
  mov xbx, pBuffer
  lea xdi, [xbx + 2*8]                                  ;Space for \\?\UNC\
  OCall xsi.GetPath, dIndex, xdi, DISK_PATH_CHARS
  .if eax == 0
    xor eax, eax
    ExitMethod
  .endif
  .if WORD ptr [xdi] == "\" && WORD ptr [xdi + 2] == "\"
    .if WORD ptr [xdi + 4] != "?"
      sub xdi, 2*6                                      ;\\?\UNC\Server
      lea xdx, $OfsCStrW("\\?\UNC\")
      xor ecx, ecx
      .while ecx < 8
        mov ax, WORD ptr [xdx + 2*xcx]
        mov WORD ptr [xdi + 2*xcx], ax
        inc ecx
      .endw
    .endif
  .elseif WORD ptr [xdi + 2] == ":"
    sub xdi, 2*4
    lea xdx, $OfsCStrW("\\?\")
    xor ecx, ecx
    .while ecx < 4
      mov ax, WORD ptr [xdx + 2*xcx]
      mov WORD ptr [xdi + 2*xcx], ax
      inc ecx
    .endw
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.MoreMemory
; Purpose:    Commit memory behind the used part.
; Arguments:  Arg1: Memory block.
;             Arg2: -> XWORD, committed size.
;             Arg3: Needed size.
; Return:     eax = TRUE if succeeded.

Method DiskTree.MoreMemory, uses xbx xsi, pMem:POINTER, pBytes:POINTER, xNeeded:XWORD
  mov xbx, pBytes
  .while TRUE
    mov xax, XWORD ptr [xbx]
    .break .if xax >= xNeeded
    add xax, pMem
    invoke VirtualAlloc, xax, DISK_COMMIT, MEM_COMMIT, PAGE_READWRITE
    .if xax == NULL
      ExitMethod
    .endif
    add XWORD ptr [xbx], DISK_COMMIT
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.MoveNode
; Purpose:    Give a node another number.
; Arguments:  Arg1: Old number.
;             Arg2: New number, an unused node.
; Return:     Nothing.

Method DiskTree.MoveNode, uses xbx xdi xsi, dFrom:DWORD, dTo:DWORD
  local dCount:DWORD

  SetObject xsi
  OCall xsi.GetNode, dFrom
  mov xbx, xax
  OCall xsi.GetNode, dTo
  mov xdi, xax
  xor ecx, ecx
  .while ecx < sizeof DISKNODE
    mov eax, DWORD ptr [xbx + xcx]
    mov DWORD ptr [xdi + xcx], eax
    add ecx, 4
  .endw
  m2m dCount, [xdi].DISKNODE.dChildren, eax
  .if eax != 0
    OCall xsi.GetNode, [xdi].DISKNODE.dChild
    mov ecx, dTo
    .while dCount != 0
      mov [xax].DISKNODE.dParent, ecx
      add xax, sizeof DISKNODE
      dec dCount
    .endw
  .endif
  mov [xbx].DISKNODE.dFlags, NODE_FREE
  m2z [xbx].DISKNODE.dChildren
  invoke DiskNodeMoved, xsi, dFrom, dTo, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.ReadFolder
; Purpose:    Read the entries of a folder and add them to the tree. Called by the threads.
; Arguments:  Arg1: Number of the node.
;             Arg2: -> DISKREADER of the thread.
; Return:     Nothing.

Method DiskTree.ReadFolder, uses xbx xdi xsi, dFolder:DWORD, pReader:POINTER
  local FD:WIN32_FIND_DATAW, hFind:HANDLE, dFirst:DWORD, dCount:DWORD, dFiles:DWORD, qSum:QWORD, qNewest:QWORD, dChars:DWORD
  local dFlags:DWORD, xNeeded:XWORD, dNamesUsed:DWORD, dNode:DWORD
  local pNode:POINTER, bTooMany:DWORD

  SetObject xsi
  mov xbx, pReader
  OCall xsi.LongPath, dFolder, addr [xbx].DISKREADER.cPath
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  xor ecx, ecx
  .while WORD ptr [xdi + 2*xcx] != 0
    inc ecx
  .endw
  lea xax, [xdi + 2*xcx]
  .if WORD ptr [xax - 2] != "\"
    mov WORD ptr [xax], "\"
    add xax, 2
  .endif
  mov WORD ptr [xax], "*"
  mov WORD ptr [xax + 2], 0

  m2m pNode, [xbx].DISKREADER.pNodes, xax
  mov dNamesUsed, 0
  mov bTooMany, FALSE
  mov dCount, 0
  mov dFiles, 0
  mov dFlags, NODE_READ
  for Item, <qSum, qNewest>
    m2z DWORD ptr Item[0]
    m2z DWORD ptr Item[4]
  endm

  invoke FindFirstFileExW, xdi, 1, addr FD, 0, NULL, 2  ;FindExInfoBasic, FIND_FIRST_EX_LARGE_FETCH
  .if xax == INVALID_HANDLE_VALUE
    invoke GetLastError
    .if eax != ERROR_FILE_NOT_FOUND
      or dFlags, NODE_LOCKED
    .endif
  .else
    mov hFind, xax
    .while [xsi].dStop == FALSE
      ;Not . and ..
      .if WORD ptr FD.cFileName[0] == "."
        .if WORD ptr FD.cFileName[2] == 0 || (WORD ptr FD.cFileName[2] == "." && WORD ptr FD.cFileName[4] == 0)
          jmp @@Next
        .endif
      .endif
      lea xcx, FD.cFileName
      xor eax, eax
      .while WORD ptr [xcx + 2*xax] != 0
        inc eax
      .endw
      mov dChars, eax

      ;Memory
      mov xbx, pReader
      mov eax, dCount
      inc eax
      mov ecx, dNamesUsed
      add ecx, dChars
      inc ecx
      .if eax >= READER_NODES || ecx >= READER_CHARS
        mov bTooMany, TRUE
        .break
      .endif
      lea xcx, [2*xcx]
      mov xNeeded, xcx
      .if xcx > [xbx].DISKREADER.xNameBytes
        OCall xsi.MoreMemory, [xbx].DISKREADER.pNames, addr [xbx].DISKREADER.xNameBytes, xNeeded
        .if eax == FALSE
          mov bTooMany, TRUE
          .break
        .endif
      .endif
      mov eax, dCount
      inc eax
      mov ecx, sizeof DISKNODE
      imul xax, xcx
      mov xNeeded, xax
      .if xax > [xbx].DISKREADER.xNodeBytes
        OCall xsi.MoreMemory, [xbx].DISKREADER.pNodes, addr [xbx].DISKREADER.xNodeBytes, xNeeded
        .if eax == FALSE
          mov bTooMany, TRUE
          .break
        .endif
      .endif

      ;Node, dNameAt is changed later
      mov eax, dNamesUsed
      mov xdi, [xbx].DISKREADER.pNames
      lea xdi, [xdi + 2*xax]
      mov xbx, pNode
      m2m [xbx].DISKNODE.dParent, dFolder, eax
      m2z [xbx].DISKNODE.dChild
      m2z [xbx].DISKNODE.dChildren
      m2m [xbx].DISKNODE.dNameAt, dNamesUsed, eax
      m2m [xbx].DISKNODE.dNameLen, dChars, eax
      m2z [xbx].DISKNODE.dBlock
      m2m DWORD ptr [xbx].DISKNODE.qTime[0], FD.ftLastWriteTime.dwLowDateTime, eax
      m2m DWORD ptr [xbx].DISKNODE.qTime[4], FD.ftLastWriteTime.dwHighDateTime, eax
      lea xdx, FD.cFileName
      xor ecx, ecx
      .while ecx <= dChars
        mov ax, WORD ptr [xdx + 2*xcx]
        mov WORD ptr [xdi + 2*xcx], ax
        inc ecx
      .endw
      add dNamesUsed, ecx

      .if FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY
        mov [xbx].DISKNODE.dFlags, NODE_FOLDER
        .if FD.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT
          mov eax, FD.dwReserved0
          .if eax == 0A0000003h || eax == 0A000000Ch    ;Junction, symbolic link
            or [xbx].DISKNODE.dFlags, NODE_LINK or NODE_READ
          .endif
        .endif
        m2z [xbx].DISKNODE.dFiles
        m2z DWORD ptr [xbx].DISKNODE.qSize[0]
        m2z DWORD ptr [xbx].DISKNODE.qSize[4]
      .else
        mov [xbx].DISKNODE.dFiles, 1
        m2m DWORD ptr [xbx].DISKNODE.qSize[0], FD.nFileSizeLow, eax
        m2m DWORD ptr [xbx].DISKNODE.qSize[4], FD.nFileSizeHigh, eax
        QAdd qSum, [xbx].DISKNODE.qSize
        inc dFiles
        QCompare [xbx].DISKNODE.qTime, qNewest
        .if !CARRY? && !ZERO?
          QCopy qNewest, [xbx].DISKNODE.qTime
        .endif
        OCall xsi.FileKind, xdi, dChars
        mov [xbx].DISKNODE.dFlags, eax
      .endif
      add pNode, sizeof DISKNODE
      inc dCount
    @@Next:
      invoke FindNextFileW, hFind, addr FD
      .break .if eax == 0
    .endw
    invoke FindClose, hFind
  .endif

  .if [xsi].dStop != FALSE
    ExitMethod
  .endif

  ;Copy them to the end of the tree
  OCall xsi.Enter
  .if bTooMany == FALSE
    mov bTooMany, TRUE
    mov eax, [xsi].dNodes
    mov ecx, [xsi].dNames
    mov dFirst, eax
    add eax, dCount
    add ecx, dNamesUsed
    .if eax < [xsi].dMaxNodes && ecx < [xsi].dMaxChars
      lea xcx, [2*xcx]
      mov xNeeded, xcx
      mov ecx, sizeof DISKNODE
      imul xax, xcx
      mov xbx, xax
      OCall xsi.MoreMemory, [xsi].pNames, addr [xsi].xNameBytes, xNeeded
      .if eax != FALSE
        OCall xsi.MoreMemory, [xsi].pNodes, addr [xsi].xNodeBytes, xbx
        .if eax != FALSE
          mov bTooMany, FALSE
        .endif
      .endif
    .endif
  .endif
  .if bTooMany != FALSE
    mov [xsi].bFull, TRUE
    OCall xsi.Leave_
    ExitMethod
  .endif
  .if dCount != 0
    mov xbx, pReader
    mov eax, [xsi].dNames
    mov xcx, [xsi].pNames
    lea xdi, [xcx + 2*xax]
    mov eax, dNamesUsed
    add eax, eax
    invoke MemClone, xdi, [xbx].DISKREADER.pNames, eax
    OCall xsi.GetNode, dFirst
    mov xdi, xax
    imul eax, dCount, sizeof DISKNODE
    invoke MemClone, xdi, [xbx].DISKREADER.pNodes, eax
    mov eax, [xsi].dNames
    mov ecx, dCount
    .while ecx != 0
      add [xdi].DISKNODE.dNameAt, eax
      add xdi, sizeof DISKNODE
      dec ecx
    .endw
  .endif
  .if dFlags & NODE_LOCKED
    inc [xsi].dLocked
  .endif

  ;Link them and add the sums to all folders above
  OCall xsi.GetNode, dFolder
  mov xbx, xax
  mov eax, dFlags
  or [xbx].DISKNODE.dFlags, eax
  m2m [xbx].DISKNODE.dChild, dFirst, eax
  m2m [xbx].DISKNODE.dChildren, dCount, eax
  mov eax, dNamesUsed
  add [xsi].dNames, eax
  mov eax, dCount
  add [xsi].dNodes, eax
  m2m dNode, dFolder, eax
  .if dFiles != 0
    .while TRUE
      OCall xsi.GetNode, dNode
      mov xbx, xax
      mov eax, dFiles
      add [xbx].DISKNODE.dFiles, eax
      QAdd [xbx].DISKNODE.qSize, qSum
      QCompare qNewest, [xbx].DISKNODE.qTime
      .if !CARRY? && !ZERO?
        QCopy [xbx].DISKNODE.qTime, qNewest
      .endif
      .break .if dNode == 0
      m2m dNode, [xbx].DISKNODE.dParent, eax
    .endw
  .endif
  OCall xsi.Leave_
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.ReadTree
; Purpose:    Read folders until there are no more. Called by the threads.
; Arguments:  None.
; Return:     Nothing.

Method DiskTree.ReadTree, uses xbx xdi xsi
  local dFolder:DWORD, dWake:DWORD

  SetObject xsi
  ;If a thread does not get its memory then the others do the work
  mov xdi, $invoke(VirtualAlloc, NULL, sizeof DISKREADER, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  .if xdi != NULL
    mov [xdi].DISKREADER.pNodes, $invoke(VirtualAlloc, NULL, sizeof(DISKNODE)*READER_NODES, MEM_RESERVE, PAGE_READWRITE)
    mov [xdi].DISKREADER.pNames, $invoke(VirtualAlloc, NULL, 2*READER_CHARS, MEM_RESERVE, PAGE_READWRITE)
    .if [xdi].DISKREADER.pNodes != NULL && [xdi].DISKREADER.pNames != NULL
      OCall xsi.Enter
      .while [xsi].dStop == FALSE && [xsi].bFull == FALSE
        ;Next folder
        mov dFolder, -1
        .while TRUE
          mov ebx, [xsi].dNow
          .break .if ebx >= [xsi].dNodes
          inc [xsi].dNow
          OCall xsi.GetNode, ebx
          mov ecx, [xax].DISKNODE.dFlags
          and ecx, NODE_FOLDER or NODE_LINK
          .if ecx == NODE_FOLDER
            mov dFolder, ebx
            .break
          .endif
        .endw
        .if dFolder != -1
          inc [xsi].dBusy
          OCall xsi.Leave_
          OCall xsi.ReadFolder, dFolder, xdi
          OCall xsi.Enter
          dec [xsi].dBusy
          m2m dWake, [xsi].dWaiting, eax
          .if eax != 0
            mov [xsi].dWaiting, 0
            invoke ReleaseSemaphore, [xsi].hNews, dWake, NULL
          .endif
        .else
          .break .if [xsi].dBusy == 0                   ;Ready
          inc [xsi].dWaiting                            ;Another thread may find more folders
          OCall xsi.Leave_
          invoke WaitForSingleObject, [xsi].hNews, INFINITE
          OCall xsi.Enter
        .endif
      .endw
      OCall xsi.Leave_
    .endif
    .if [xdi].DISKREADER.pNodes != NULL
      invoke VirtualFree, [xdi].DISKREADER.pNodes, 0, MEM_RELEASE
    .endif
    .if [xdi].DISKREADER.pNames != NULL
      invoke VirtualFree, [xdi].DISKREADER.pNames, 0, MEM_RELEASE
    .endif
    invoke VirtualFree, xdi, 0, MEM_RELEASE
  .endif

  ;The last one
  OCall xsi.Enter
  dec [xsi].dRunning
  .if ZERO?
    mov eax, [xsi].dNow
    .if eax < [xsi].dNodes && [xsi].dStop == FALSE      ;No thread had enough memory
      mov [xsi].bFull, TRUE
    .endif
    mov [xsi].bReading, FALSE
  .endif
  OCall xsi.Leave_
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Start
; Purpose:    Forget the old tree and read a new one in the background.
; Arguments:  Arg1: -> Path of a folder.
; Return:     eax = TRUE if succeeded.

Method DiskTree.Start, uses xbx xdi xsi, pFolder:POINTER
  local dThreadID:DWORD, dResult:DWORD, SysInfo:SYSTEM_INFO

  SetObject xsi
  mov dResult, FALSE
  OCall xsi.Stop
  mov [xsi].dNodes, 0
  mov [xsi].dNames, 0
  mov [xsi].dNow, 0
  mov [xsi].dTop, 0
  mov [xsi].dFound, 0
  mov [xsi].dLocked, 0
  mov [xsi].bFull, FALSE
  mov [xsi].dStop, FALSE
  OCall xsi.MoreMemory, [xsi].pNodes, addr [xsi].xNodeBytes, sizeof DISKNODE
  mov ebx, eax
  OCall xsi.MoreMemory, [xsi].pNames, addr [xsi].xNameBytes, 2*DISK_PATH_CHARS
  .if ebx != FALSE && eax != FALSE
    mov xbx, pFolder
    mov xdi, [xsi].pNames
    xor ecx, ecx
    .while ecx < DISK_PATH_CHARS - 1
      mov ax, WORD ptr [xbx + 2*xcx]
      .break .if ax == 0
      mov WORD ptr [xdi + 2*xcx], ax
      inc ecx
    .endw
    mov WORD ptr [xdi + 2*xcx], 0
    .if ecx != 0
      mov xbx, [xsi].pNodes
      mov [xbx].DISKNODE.dNameLen, ecx
      inc ecx
      mov [xsi].dNames, ecx
      m2z [xbx].DISKNODE.dParent
      m2z [xbx].DISKNODE.dChild
      m2z [xbx].DISKNODE.dChildren
      m2z [xbx].DISKNODE.dNameAt
      m2z [xbx].DISKNODE.dFiles
      m2z [xbx].DISKNODE.dBlock
      mov [xbx].DISKNODE.dFlags, NODE_FOLDER
      m2z DWORD ptr [xbx].DISKNODE.qSize[0]
      m2z DWORD ptr [xbx].DISKNODE.qSize[4]
      m2z DWORD ptr [xbx].DISKNODE.qTime[0]
      m2z DWORD ptr [xbx].DISKNODE.qTime[4]
      mov [xsi].dNodes, 1
      mov [xsi].bReading, TRUE
      ;One thread for each processor. The picture is more important
      mov [xsi].dBusy, 0
      mov [xsi].dWaiting, 0
      invoke GetSystemInfo, addr SysInfo
      mov ebx, SysInfo.dwNumberOfProcessors
      .if ebx > READER_COUNT
        mov ebx, READER_COUNT
      .endif
      mov [xsi].dRunning, ebx
      OCall xsi.Enter                                   ;They wait until all are started
      .while ebx != 0
        mov xdi, $invoke(CreateThread, NULL, 0, offset DiskThread, xsi, 0, addr dThreadID)
        .if xdi != 0
          invoke SetThreadPriority, xdi, THREAD_PRIORITY_BELOW_NORMAL
          mov eax, [xsi].dThreads
          mov [xsi + sizeof(HANDLE)*xax].$Obj(DiskTree).hThreads, xdi
          inc [xsi].dThreads
          mov dResult, TRUE
        .else
          dec [xsi].dRunning
        .endif
        dec ebx
      .endw
      OCall xsi.Leave_
      .if dResult == FALSE
        mov [xsi].bReading, FALSE
      .endif
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskTree.Stop
; Purpose:    Stop reading and wait for the end of the threads.
; Arguments:  None.
; Return:     Nothing.

Method DiskTree.Stop, uses xbx xsi
  SetObject xsi
  .if [xsi].dThreads != 0
    OCall xsi.Enter
    mov [xsi].dStop, TRUE
    mov ebx, [xsi].dWaiting
    .if ebx != 0
      mov [xsi].dWaiting, 0
      invoke ReleaseSemaphore, [xsi].hNews, ebx, NULL
    .endif
    OCall xsi.Leave_
    .while [xsi].dThreads != 0
      dec [xsi].dThreads
      mov eax, [xsi].dThreads
      mov xbx, [xsi + sizeof(HANDLE)*xax].$Obj(DiskTree).hThreads
      invoke WaitForSingleObject, xbx, INFINITE
      invoke CloseHandle, xbx
    .endw
  .endif
  mov [xsi].bReading, FALSE
MethodEnd
