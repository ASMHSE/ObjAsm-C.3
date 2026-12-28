; ==================================================================================================
; Title:      DiskView3D_Update.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    ObjAsm DiskUpdate object: notice changes on the disk and read the changed folders again.
; Notes:      - Windows reports the changes of local drives (ReadDirectoryChangesW). Only the names of
;               the changed folders are used, each of them is marked as dirty and listed again.
;             - A thread lists the dirty folders, up to UPDATE_BATCH at once. The main thread compares the
;               lists with the tree (DiskTree.Apply), so nobody else has to wait for the tree.
;             - Mark can also be called for a folder that the user wants to read again.
;             - Nothing happens while the tree is read the first time. The marks are used afterwards.
; ==================================================================================================


DiskUpdateID        equ   900033                        ;Used only in this application

UPDATE_BATCH        equ   64                            ;Folders for each start of the thread
UPDATE_QUEUE        equ   4000000                       ;Address space, memory is used when needed
UPDATE_NOTES        equ   256*1024                      ;Changes that Windows collects [BYTE]
UPDATE_ENOUGH       equ   4*1024*1024                   ;The thread ends when it has found so much [BYTE]
UPDATE_DELAY        equ   700                           ;Windows often reports several changes together [ms]
UPDATE_PAUSE        equ   2000                          ;Some drives change all the time [ms]
UPDATE_PATH         equ   2*(DISK_PATH_CHARS + 16)      ;[BYTE]
if TARGET_BITNESS eq 64
  UPDATE_LIST       equ   1024*1024*1024                ;Address space for the lists [BYTE]
else
  UPDATE_LIST       equ   48*1024*1024
endif

;Results of Step, together with APPLY_xxx
UPDATE_READY        equ   4                             ;A folder that the user wanted is complete
UPDATE_GONE         equ   8                             ;The folder of the city does not exist any more

;State of a list
LIST_OK             equ   0
LIST_MISSING        equ   1                             ;The folder does not exist
LIST_LOCKED         equ   2                             ;Windows does not let us read it
LIST_LATER          equ   3                             ;Not read yet

FOUNDLIST struc                                         ;Beginning of a list, FOUNDITEMs follow
  dState        DWORD     ?                             ;LIST_xxx
  dItems        DWORD     ?
  dBytes        DWORD     ?                             ;Everything together
  dUnused       DWORD     ?
FOUNDLIST ends

Object DiskUpdate, DiskUpdateID, Primer
  StaticMethod    Cancel
  StaticMethod    CloseWatch
  RedefineMethod  Done
  RedefineMethod  Init,             POINTER, $ObjPtr(DiskTree)
  StaticMethod    ListAll
  StaticMethod    ListFolder,       POINTER, POINTER
  StaticMethod    Mark,             DWORD, DWORD
  StaticMethod    MarkPath,         POINTER, DWORD, DWORD
  StaticMethod    Poll,             DWORD
  StaticMethod    Push,             DWORD
  StaticMethod    ReadNotes
  StaticMethod    StartBatch
  StaticMethod    Step
  StaticMethod    UseLists
  StaticMethod    Watch,            POINTER

  DefineVariable  pTree,            $ObjPtr(DiskTree),  NULL
  DefineVariable  pQueue,           POINTER,      NULL    ;Numbers of dirty nodes, old ones are ignored
  DefineVariable  xQueueBytes,      XWORD,        0
  DefineVariable  dQueue,           DWORD,        0
  DefineVariable  Batch,            DWORD,        UPDATE_BATCH dup(0)   ;-1 = deleted in the meantime
  DefineVariable  dDeep,            DWORD,        UPDATE_BATCH dup(0)   ;NODE_DEEP or 0
  DefineVariable  dBatch,           DWORD,        0
  DefineVariable  pPaths,           POINTER,      NULL    ;UPDATE_BATCH paths
  DefineVariable  pStarts,          POINTER,      UPDATE_BATCH dup(NULL)
  DefineVariable  pLists,           POINTER,      NULL    ;Result of the thread
  DefineVariable  xListBytes,       XWORD,        0
  DefineVariable  hThread,          HANDLE,       0
  DefineVariable  dStop,            DWORD,        FALSE
  DefineVariable  bRound,           DWORD,        FALSE   ;The queue is worked off
  DefineVariable  bManual,          DWORD,        FALSE   ;The user waits for it
  DefineVariable  dFirstTick,       DWORD,        0       ;Time of the first mark
  DefineVariable  dLastTick,        DWORD,        0       ;End of the last round

  DefineVariable  hFolder,          HANDLE,       0       ;Folder that is watched
  DefineVariable  hEvent,           HANDLE,       0       ;There are changes
  DefineVariable  pNotes,           POINTER,      NULL
  DefineVariable  Overlap,          OVERLAPPED,   {}
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateThread
; Purpose:    Thread that lists the folders.
; Arguments:  Arg1: -> DiskUpdate.
; Return:     eax = 0.

UpdateThread proc uses xsi, pUpdate:POINTER
  mov xsi, pUpdate
  OCall xsi::DiskUpdate.ListAll
  xor eax, eax
  ret
UpdateThread endp

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Cancel
; Purpose:    Forget everything, because another tree is shown.
; Arguments:  None.
; Return:     Nothing.

Method DiskUpdate.Cancel, uses xsi
  SetObject xsi
  OCall xsi.CloseWatch
  .if [xsi].hThread != 0
    mov [xsi].dStop, TRUE
    invoke WaitForSingleObject, [xsi].hThread, INFINITE
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
  .endif
  mov [xsi].dBatch, 0
  mov [xsi].dQueue, 0
  mov [xsi].bRound, FALSE
  mov [xsi].bManual, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.CloseWatch
; Purpose:    Do not watch the folder any more.
; Arguments:  None.
; Return:     Nothing.

Method DiskUpdate.CloseWatch, uses xsi
  local dBytes:DWORD

  SetObject xsi
  .if [xsi].hFolder != 0
    invoke CancelIo, [xsi].hFolder
    invoke GetOverlappedResult, [xsi].hFolder, addr [xsi].Overlap, addr dBytes, TRUE
    invoke CloseHandle, [xsi].hFolder
    m2z [xsi].hFolder
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Done
; Purpose:    Finalize the object. The tree must still exist.
; Arguments:  None.
; Return:     Nothing.

Method DiskUpdate.Done, uses xsi
  SetObject xsi
  OCall xsi.Cancel
  for Item, <pQueue, pPaths, pLists, pNotes>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  .if [xsi].hEvent != 0
    invoke CloseHandle, [xsi].hEvent
    m2z [xsi].hEvent
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> DiskTree.
; Return:     Nothing. pLists = NULL if there is not enough memory: nothing is updated.

Method DiskUpdate.Init, uses xsi, pOwner:POINTER, pDiskTree:$ObjPtr(DiskTree)
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pTree, pDiskTree, xax
  mov [xsi].pQueue, $invoke(VirtualAlloc, NULL, sizeof(DWORD)*UPDATE_QUEUE, MEM_RESERVE, PAGE_READWRITE)
  mov [xsi].pPaths, $invoke(VirtualAlloc, NULL, UPDATE_BATCH*UPDATE_PATH, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  mov [xsi].pNotes, $invoke(VirtualAlloc, NULL, UPDATE_NOTES, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  mov [xsi].hEvent, $invoke(CreateEvent, NULL, TRUE, FALSE, NULL)
  .if [xsi].pQueue != NULL && [xsi].pPaths != NULL && [xsi].pNotes != NULL && [xsi].hEvent != 0
    mov [xsi].pLists, $invoke(VirtualAlloc, NULL, UPDATE_LIST, MEM_RESERVE, PAGE_READWRITE)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.ListAll
; Purpose:    List all folders of the batch. Called by the thread.
; Arguments:  None.
; Return:     Nothing.

Method DiskUpdate.ListAll, uses xbx xdi xsi
  local xUsed:XWORD, xNeeded:XWORD

  SetObject xsi
  m2z xUsed
  xor ebx, ebx
  .while ebx < [xsi].dBatch
    mov xdi, [xsi].pLists
    add xdi, xUsed
    mov xax, xUsed
    add xax, sizeof FOUNDLIST
    mov xNeeded, xax
    mov xcx, [xsi].pTree
    OCall xcx::DiskTree.MoreMemory, [xsi].pLists, addr [xsi].xListBytes, xNeeded
    .break .if eax == FALSE                             ;UseLists sees that this list is behind the end
    mov [xdi].FOUNDLIST.dState, LIST_LATER
    mov [xdi].FOUNDLIST.dItems, 0
    mov [xdi].FOUNDLIST.dBytes, sizeof FOUNDLIST
    .if [xsi].dStop == FALSE && xUsed < UPDATE_ENOUGH
      OCall xsi.ListFolder, [xsi + sizeof(POINTER)*xbx].$Obj(DiskUpdate).pStarts, xdi
    .endif
    mov eax, [xdi].FOUNDLIST.dBytes
    add xUsed, xax
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.ListFolder
; Purpose:    List a folder. Called by the thread.
; Arguments:  Arg1: -> Path with \\?\, there is space for 2 more characters.
;             Arg2: -> FOUNDLIST.
; Return:     Nothing.

Method DiskUpdate.ListFolder, uses xbx xdi xsi, pPath:POINTER, pList:POINTER
  local FD:WIN32_FIND_DATAW, hFind:HANDLE, dChars:DWORD, xNeeded:XWORD, dBytes:DWORD

  SetObject xsi
  mov xdi, pPath
  xor ecx, ecx
  .while WORD ptr [xdi + 2*xcx] != 0
    inc ecx
  .endw
  lea xdx, [xdi + 2*xcx]
  .if WORD ptr [xdx - 2] != "\"
    mov WORD ptr [xdx], "\"
    add xdx, 2
  .endif
  mov WORD ptr [xdx], "*"
  mov WORD ptr [xdx + 2], 0

  mov xbx, pList
  mov [xbx].FOUNDLIST.dState, LIST_OK
  invoke FindFirstFileExW, xdi, 1, addr FD, 0, NULL, 2  ;FindExInfoBasic, FIND_FIRST_EX_LARGE_FETCH
  .if xax == INVALID_HANDLE_VALUE
    invoke GetLastError
    .if eax == ERROR_PATH_NOT_FOUND || eax == ERROR_DIRECTORY || eax == ERROR_INVALID_NAME
      mov [xbx].FOUNDLIST.dState, LIST_MISSING
    .elseif eax != ERROR_FILE_NOT_FOUND                 ;An empty drive
      mov [xbx].FOUNDLIST.dState, LIST_LOCKED
    .endif
    ExitMethod
  .endif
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
    lea eax, [2*eax + sizeof(FOUNDITEM) + 2 + 7]        ;With the final 0, multiple of 8
    and eax, not 7
    mov dBytes, eax

    ;Memory
    mov xcx, xbx
    sub xcx, [xsi].pLists
    mov edx, [xbx].FOUNDLIST.dBytes
    add xcx, xdx
    add xcx, xax
    mov xNeeded, xcx
    .if xcx > [xsi].xListBytes
      mov eax, FALSE
      .if xcx < UPDATE_LIST - DISK_COMMIT
        mov xdx, [xsi].pTree
        OCall xdx::DiskTree.MoreMemory, [xsi].pLists, addr [xsi].xListBytes, xNeeded
      .endif
      .if eax == FALSE
        mov [xbx].FOUNDLIST.dState, LIST_LOCKED         ;Too large: this folder keeps its old content
        mov [xbx].FOUNDLIST.dItems, 0
        mov [xbx].FOUNDLIST.dBytes, sizeof FOUNDLIST
        .break
      .endif
    .endif

    mov eax, [xbx].FOUNDLIST.dBytes
    lea xdi, [xbx + xax]
    m2m [xdi].FOUNDITEM.dBytes, dBytes, eax
    add [xbx].FOUNDLIST.dBytes, eax
    inc [xbx].FOUNDLIST.dItems
    m2m [xdi].FOUNDITEM.dNameLen, dChars, eax
    m2m DWORD ptr [xdi].FOUNDITEM.qTime[0], FD.ftLastWriteTime.dwLowDateTime, eax
    m2m DWORD ptr [xdi].FOUNDITEM.qTime[4], FD.ftLastWriteTime.dwHighDateTime, eax
    m2m DWORD ptr [xdi].FOUNDITEM.qSize[0], FD.nFileSizeLow, eax
    m2m DWORD ptr [xdi].FOUNDITEM.qSize[4], FD.nFileSizeHigh, eax
    lea xdx, FD.cFileName
    xor ecx, ecx
    .while ecx <= dChars
      mov ax, WORD ptr [xdx + 2*xcx]
      mov WORD ptr [xdi + 2*xcx + sizeof FOUNDITEM], ax
      inc ecx
    .endw
    .if FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY
      mov [xdi].FOUNDITEM.dFlags, NODE_FOLDER
      .if FD.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT
        mov eax, FD.dwReserved0
        .if eax == 0A0000003h || eax == 0A000000Ch      ;Junction, symbolic link
          or [xdi].FOUNDITEM.dFlags, NODE_LINK or NODE_READ
        .endif
      .endif
    .else
      mov xcx, [xsi].pTree
      OCall xcx::DiskTree.FileKind, addr [xdi + sizeof FOUNDITEM], dChars
      mov [xdi].FOUNDITEM.dFlags, eax
    .endif
  @@Next:
    invoke FindNextFileW, hFind, addr FD
    .break .if eax == 0
  .endw
  invoke FindClose, hFind
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Mark
; Purpose:    A folder has to be read again.
; Arguments:  Arg1: Number of the node.
;             Arg2: NODE_DEEP: with all folders inside, or 0.
; Return:     Nothing.

Method DiskUpdate.Mark, uses xbx xdi xsi, dNode:DWORD, dBits:DWORD
  SetObject xsi
  .if [xsi].pLists == NULL
    ExitMethod
  .endif
  mov xdi, [xsi].pTree
  OCall xdi::DiskTree.Enter                             ;The first reading may still go on
  OCall xdi::DiskTree.GetNode, dNode
  mov ebx, [xax].DISKNODE.dFlags
  mov ecx, ebx
  and ecx, NODE_FOLDER or NODE_LINK or NODE_FREE
  .if ecx == NODE_FOLDER
    mov ecx, dBits
    or ecx, NODE_DIRTY
    or [xax].DISKNODE.dFlags, ecx
  .else
    mov ebx, NODE_DIRTY                                 ;Nothing to do
  .endif
  OCall xdi::DiskTree.Leave_
  .if !(ebx & NODE_DIRTY)
    .if [xsi].dQueue == 0
      mov [xsi].dFirstTick, $32($invoke(GetTickCount))
    .endif
    OCall xsi.Push, dNode
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.MarkPath
; Purpose:    Mark the deepest known folder of a path.
; Arguments:  Arg1: -> Path below the folder that is watched, without the final 0.
;             Arg2: Number of characters.
;             Arg3: TRUE: it is a change of the last part of the path itself. If that is a folder, then
;                   its content has changed and this is reported separately.
; Return:     eax = number of the folder that contains the last part, -1 if it is not known.

Method DiskUpdate.MarkPath, uses xbx xdi xsi, pPath:POINTER, dChars:DWORD, bModified:DWORD
  local dFolder:DWORD, dPart:DWORD, dNode:DWORD, dLeft:DWORD, dFound:DWORD, dResult:DWORD, pFold:POINTER, dChar:DWORD

  SetObject xsi
  mov xdi, [xsi].pTree
  m2m pFold, [xdi].$Obj(DiskTree).pFold, xax
  OCall xdi::DiskTree.Enter
  mov dFolder, 0
  .while TRUE
    ;Next part of the path
    mov xdx, pPath
    xor ecx, ecx
    .while ecx < dChars
      .break .if WORD ptr [xdx + 2*xcx] == "\"
      inc ecx
    .endw
    mov dPart, ecx
    m2m dResult, dFolder, eax
    .if ecx == dChars && bModified == FALSE             ;Last part: the folder has changed
      OCall xdi::DiskTree.Leave_
      OCall xsi.Mark, dFolder, 0
      mov eax, dResult
      ExitMethod
    .endif

    OCall xdi::DiskTree.GetNode, dFolder
    m2m dLeft, [xax].DISKNODE.dChildren, ecx
    m2m dNode, [xax].DISKNODE.dChild, ecx
    mov dFound, -1
    .while dLeft != 0
      OCall xdi::DiskTree.GetNode, dNode
      mov ecx, [xax].DISKNODE.dNameLen
      .if ecx == dPart
        OCall xdi::DiskTree.GetNodeName, dNode
        mov xbx, xax
        xor ecx, ecx
        .while ecx < dPart
          mov xdx, pPath
          movzx eax, WORD ptr [xdx + 2*xcx]
          mov xdx, pFold                                ;Capital letters like small ones
          movzx eax, WORD ptr [xdx + 2*xax]
          mov dChar, eax
          movzx eax, WORD ptr [xbx + 2*xcx]
          movzx eax, WORD ptr [xdx + 2*xax]
          .break .if eax != dChar
          inc ecx
        .endw
        .if ecx == dPart
          m2m dFound, dNode, eax
          .break
        .endif
      .endif
      inc dNode
      dec dLeft
    .endw

    .if dFound == -1                                    ;New, or a short name like PROGRA~1
      mov dResult, -1
      .break
    .endif
    OCall xdi::DiskTree.GetNode, dFound
    mov ebx, [xax].DISKNODE.dFlags
    mov eax, dPart
    .if eax == dChars                                   ;Last part, bModified = TRUE
      .if ebx & NODE_FOLDER
        mov dFolder, -1
      .endif
      .break
    .endif
    .if !(ebx & NODE_FOLDER)
      mov dResult, -1
      .break
    .endif
    m2m dFolder, dFound, ecx
    inc eax                                             ;Behind the backslash
    sub dChars, eax
    add eax, eax
    add pPath, xax
  .endw
  OCall xdi::DiskTree.Leave_
  .if dFolder != -1
    OCall xsi.Mark, dFolder, 0
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Poll
; Purpose:    Look for new messages about changes.
; Arguments:  Arg1: Folder that is shown. It is read again if there were too many changes.
; Return:     Nothing.

Method DiskUpdate.Poll, uses xbx xdi xsi, dShown:DWORD
  local dBytes:DWORD, dChars:DWORD, dFolder:DWORD, dLast:DWORD, pLast:POINTER, dParent:DWORD, bModified:DWORD

  SetObject xsi
  .if [xsi].hFolder == 0
    ExitMethod
  .endif
  invoke WaitForSingleObject, [xsi].hEvent, 0
  .if eax != WAIT_OBJECT_0
    ExitMethod
  .endif
  mov dBytes, 0
  invoke GetOverlappedResult, [xsi].hFolder, addr [xsi].Overlap, addr dBytes, FALSE
  .if eax == FALSE
    invoke GetLastError
    .if eax != ERROR_NOTIFY_ENUM_DIR                    ;The folder does not exist any more
      invoke CloseHandle, [xsi].hFolder
      m2z [xsi].hFolder
      OCall xsi.Mark, 0, 0
      ExitMethod
    .endif
    mov dBytes, 0
  .endif

  .if dBytes == 0                                       ;Too many changes for the buffer
    OCall xsi.Mark, dShown, NODE_DEEP
  .else
    ;Changes in the same folder come together: the folder is searched only once
    mov dFolder, -1
    mov dLast, 0
    mov pLast, NULL
    mov xbx, [xsi].pNotes
    .while TRUE
      mov eax, [xbx].FILE_NOTIFY_INFORMATION.FileNameLength
      shr eax, 1                                        ;Bytes to characters
      mov dChars, eax
      lea xdi, [xbx].FILE_NOTIFY_INFORMATION.FileName
      .while eax != 0
        .break .if WORD ptr [xdi + 2*xax - 2] == "\"
        dec eax
      .endw
      mov dParent, eax                                  ;Characters of the folder, with the backslash
      mov bModified, FALSE
      .if [xbx].FILE_NOTIFY_INFORMATION.Action == FILE_ACTION_MODIFIED
        mov bModified, TRUE
      .endif
      .if dFolder != -1 && eax == dLast
        mov xdx, pLast
        xor ecx, ecx
        .while ecx < dParent
          mov ax, WORD ptr [xdx + 2*xcx]
          .break .if ax != WORD ptr [xdi + 2*xcx]
          inc ecx
        .endw
        .if ecx == dParent
          mov xcx, [xsi].pTree
          OCall xcx::DiskTree.GetNode, dFolder
          .if [xax].DISKNODE.dFlags & NODE_DIRTY
            jmp @@Next
          .elseif bModified == FALSE
            OCall xsi.Mark, dFolder, 0
            jmp @@Next
          .endif
        .endif
      .endif
      OCall xsi.MarkPath, xdi, dChars, bModified
      mov dFolder, eax
      m2m dLast, dParent, eax
      mov pLast, xdi
    @@Next:
      mov eax, [xbx].FILE_NOTIFY_INFORMATION.NextEntryOffset
      .break .if eax == 0
      add xbx, xax
    .endw
  .endif
  OCall xsi.ReadNotes
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Push
; Purpose:    Put a node into the queue.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method DiskUpdate.Push, uses xsi, dNode:DWORD
  local xBytes:XWORD

  SetObject xsi
  mov eax, [xsi].dQueue
  .if eax < UPDATE_QUEUE - DISK_COMMIT/sizeof(DWORD)
    inc eax
    shl eax, 2                                          ;4 = size of a DWORD
    mov xBytes, xax
    mov xcx, [xsi].pTree
    OCall xcx::DiskTree.MoreMemory, [xsi].pQueue, addr [xsi].xQueueBytes, xBytes
    .if eax != FALSE
      mov ecx, [xsi].dQueue
      mov xdx, [xsi].pQueue
      mov eax, dNode
      mov DWORD ptr [xdx + 4*xcx], eax
      inc [xsi].dQueue
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.ReadNotes
; Purpose:    Wait for the next changes in the background.
; Arguments:  None.
; Return:     Nothing. hFolder = 0 if it is not possible.

Method DiskUpdate.ReadNotes, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].Overlap, sizeof OVERLAPPED
  m2m [xsi].Overlap.hEvent, [xsi].hEvent, xax
  invoke ResetEvent, [xsi].hEvent
  invoke ReadDirectoryChangesW, [xsi].hFolder, [xsi].pNotes, UPDATE_NOTES, TRUE, \
                                FILE_NOTIFY_CHANGE_FILE_NAME or FILE_NOTIFY_CHANGE_DIR_NAME or \
                                FILE_NOTIFY_CHANGE_SIZE or FILE_NOTIFY_CHANGE_LAST_WRITE, \
                                NULL, addr [xsi].Overlap, NULL
  .if eax == FALSE
    invoke CloseHandle, [xsi].hFolder
    m2z [xsi].hFolder
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.StartBatch
; Purpose:    Take the next folders from the queue and start the thread.
; Arguments:  None.
; Return:     Nothing. dBatch = 0 if the queue is empty.

Method DiskUpdate.StartBatch, uses xbx xdi xsi
  local dNode:DWORD, dThreadID:DWORD, pBuffer:POINTER

  SetObject xsi
  mov xdi, [xsi].pTree
  xor ebx, ebx
  .while ebx < UPDATE_BATCH && [xsi].dQueue != 0
    dec [xsi].dQueue
    mov eax, [xsi].dQueue
    mov xcx, [xsi].pQueue
    m2m dNode, DWORD ptr [xcx + 4*xax], edx
    OCall xdi::DiskTree.GetNode, dNode
    mov ecx, [xax].DISKNODE.dFlags
    .if ecx & NODE_DIRTY                                ;Otherwise it was moved or deleted
      and [xax].DISKNODE.dFlags, not (NODE_DIRTY or NODE_DEEP)
      and ecx, NODE_DEEP
      mov [xsi + sizeof(DWORD)*xbx].$Obj(DiskUpdate).dDeep, ecx
      mov ecx, dNode
      mov [xsi + sizeof(DWORD)*xbx].$Obj(DiskUpdate).Batch, ecx
      imul eax, ebx, UPDATE_PATH
      add xax, [xsi].pPaths
      mov pBuffer, xax
      OCall xdi::DiskTree.LongPath, dNode, pBuffer
      .if xax != NULL
        mov [xsi + sizeof(POINTER)*xbx].$Obj(DiskUpdate).pStarts, xax
        inc ebx
      .endif
    .endif
  .endw
  mov [xsi].dBatch, ebx
  .if ebx != 0
    mov [xsi].dStop, FALSE
    mov [xsi].hThread, $invoke(CreateThread, NULL, 0, offset UpdateThread, xsi, 0, addr dThreadID)
    .if xax == 0
      mov [xsi].dBatch, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Step
; Purpose:    Do the next step, never wait.
; Arguments:  None.
; Return:     eax = APPLY_xxx and UPDATE_xxx.

Method DiskUpdate.Step, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  mov xdi, [xsi].pTree
  .if [xdi].$Obj(DiskTree).bReading == FALSE
    .if [xsi].hThread != 0
      invoke WaitForSingleObject, [xsi].hThread, 0
      .if eax != WAIT_OBJECT_0
        xor eax, eax
        ExitMethod
      .endif
      invoke CloseHandle, [xsi].hThread
      m2z [xsi].hThread
      OCall xsi.UseLists
      mov ebx, eax
    .endif
    .if [xsi].dQueue != 0 && [xsi].bRound == FALSE
      .if [xsi].bManual != FALSE
        mov [xsi].bRound, TRUE
      .else
        invoke GetTickCount
        mov ecx, eax
        sub eax, [xsi].dFirstTick
        sub ecx, [xsi].dLastTick
        .if eax >= UPDATE_DELAY && ecx >= UPDATE_PAUSE
          mov [xsi].bRound, TRUE
        .endif
      .endif
    .endif
    .if [xsi].bRound != FALSE
      OCall xsi.StartBatch
      .if [xsi].dBatch == 0                             ;Ready
        mov [xsi].bRound, FALSE
        mov [xsi].dLastTick, $32($invoke(GetTickCount))
        .if [xsi].bManual != FALSE
          mov [xsi].bManual, FALSE
          or ebx, UPDATE_READY
        .endif
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.UseLists
; Purpose:    Compare the lists of the thread with the tree.
; Arguments:  None.
; Return:     eax = APPLY_xxx and UPDATE_GONE.

Method DiskUpdate.UseLists, uses xbx xdi xsi
  local dIndex:DWORD, dResult:DWORD, dNode:DWORD, dCount:DWORD, dBits:DWORD, xEnd:XWORD

  SetObject xsi
  mov dResult, 0
  mov dIndex, 0
  mov xdi, [xsi].pLists
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBatch
    mov ecx, [xsi + sizeof(DWORD)*xax].$Obj(DiskUpdate).dDeep
    mov dBits, ecx
    mov ecx, [xsi + sizeof(DWORD)*xax].$Obj(DiskUpdate).Batch
    mov dNode, ecx
    mov xax, xdi
    sub xax, [xsi].pLists
    add xax, sizeof FOUNDLIST
    .break .if xax > [xsi].xListBytes                   ;No memory for the rest
    .if dNode != -1
      mov eax, [xdi].FOUNDLIST.dState
      .if eax == LIST_OK
        mov xcx, [xsi].pTree
        OCall xcx::DiskTree.Apply, dNode, addr [xdi + sizeof FOUNDLIST], [xdi].FOUNDLIST.dItems
        or dResult, eax
        ;New folders, or all of them
        .if (eax & APPLY_NEW) || dBits != 0
          mov xcx, [xsi].pTree
          OCall xcx::DiskTree.GetNode, dNode
          m2m dCount, [xax].DISKNODE.dChildren, ecx
          m2m dNode, [xax].DISKNODE.dChild, ecx
          .while dCount != 0
            mov xcx, [xsi].pTree
            OCall xcx::DiskTree.GetNode, dNode
            mov ecx, [xax].DISKNODE.dFlags
            .if ecx & NODE_FOLDER
              .if dBits != 0 || !(ecx & NODE_READ)
                OCall xsi.Mark, dNode, NODE_DEEP
              .endif
            .endif
            inc dNode
            dec dCount
          .endw
        .endif
      .elseif eax == LIST_LATER
        OCall xsi.Mark, dNode, dBits
      .else
        mov xcx, [xsi].pTree
        OCall xcx::DiskTree.GetNode, dNode
        .if [xdi].FOUNDLIST.dState == LIST_LOCKED
          .if !([xax].DISKNODE.dFlags & NODE_READ)      ;A known content stays as it is
            or [xax].DISKNODE.dFlags, NODE_READ or NODE_LOCKED
            mov xcx, [xsi].pTree
            inc [xcx].$Obj(DiskTree).dLocked
            or dResult, APPLY_SIZE
          .endif
        .elseif dNode == 0
          or dResult, UPDATE_GONE
          mov [xsi].dQueue, 0
        .else                                           ;Its folder knows more
          or [xax].DISKNODE.dFlags, NODE_READ           ;Not again and again if this is not true
          m2m dNode, [xax].DISKNODE.dParent, ecx
          OCall xsi.Mark, dNode, 0
        .endif
      .endif
    .endif
    mov eax, [xdi].FOUNDLIST.dBytes
    add xdi, xax
    inc dIndex
  .endw
  mov [xsi].dBatch, 0
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskUpdate.Watch
; Purpose:    Watch a folder with everything inside, if it is on a local drive.
; Arguments:  Arg1: -> Path.
; Return:     eax = TRUE if succeeded.

Method DiskUpdate.Watch, uses xsi, pPath:POINTER
  local cVolume[MAX_PATH + 1]:WCHAR

  SetObject xsi
  OCall xsi.CloseWatch
  .if [xsi].pLists != NULL
    invoke GetVolumePathNameW, pPath, addr cVolume, MAX_PATH
    .if eax != FALSE
      invoke GetDriveTypeW, addr cVolume
      .if eax == DRIVE_FIXED                            ;An open USB stick could not be removed
        invoke CreateFileW, pPath, FILE_LIST_DIRECTORY, \
                            FILE_SHARE_READ or FILE_SHARE_WRITE or FILE_SHARE_DELETE, NULL, OPEN_EXISTING, \
                            FILE_FLAG_BACKUP_SEMANTICS or FILE_FLAG_OVERLAPPED, 0
        .if xax != INVALID_HANDLE_VALUE
          mov [xsi].hFolder, xax
          OCall xsi.ReadNotes
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  .if [xsi].hFolder != 0
    inc eax
  .endif
MethodEnd
