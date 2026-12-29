; ==================================================================================================
; Title:      DirectoryWatcher.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm support of Windows directory watching objects.
; Notes:      Version C.1.2, December 2026
;               - DWF_WATCH_SUBDIRECTORIES works (it was inverted), DWF_WATCH_CHANGE_SECURITY works.
;               - Both threads start when all HANDLEs are stored.
;               - Done closes the directory and closes no HANDLE twice. It can be called after a
;                 failed Init. A pending read operation is canceled before its buffer is released.
;               - The buffer of ReadDirectoryChangesW has the correct size. Notifications without
;                 data are ignored. File names can have any length.
;             Version C.1.0, February 2025
;               - Initial release.
;             Version C.1.1, February 2025
;               - Shutdown sequence corrected.
;               - ProcessChanges loop offset calculation corrected.
; ==================================================================================================


;DirectoryWatcher flags
;Bits 0..8 are reserved for FILE_NOTIFY_CHANGE_XXX flags
DWF_WATCH_CHANGE_FILE_NAME    equ   FILE_NOTIFY_CHANGE_FILE_NAME
DWF_WATCH_CHANGE_DIR_NAME     equ   FILE_NOTIFY_CHANGE_DIR_NAME
DWF_WATCH_CHANGE_FILE_ATTR    equ   FILE_NOTIFY_CHANGE_ATTRIBUTES
DWF_WATCH_CHANGE_FILE_SIZE    equ   FILE_NOTIFY_CHANGE_SIZE
DWF_WATCH_CHANGE_LAST_WRITE   equ   FILE_NOTIFY_CHANGE_LAST_WRITE
DWF_WATCH_CHANGE_LAST_ACCESS  equ   FILE_NOTIFY_CHANGE_LAST_ACCESS
DWF_WATCH_CHANGE_CREATION     equ   FILE_NOTIFY_CHANGE_CREATION
DWF_WATCH_CHANGE_SECURITY     equ   FILE_NOTIFY_CHANGE_SECURITY       ;00000100h
DWF_WATCH_SUBDIRECTORIES      equ   BIT09

;DirectoryWatcher errors
DWE_OUT_OF_MEMORY             equ   1
DWE_UNHANDLED_WAIT            equ   2
DWE_READDIRECTORYCHANGESW     equ   3

MIN_ACTION_CODE               equ   1
MAX_ACTION_CODE               equ   5

DIR_WATCHER_BUFFER_SIZE       equ   16384

DWCALLBACK typedef proto :LPARAM, :DWORD, :PSTRINGW

; --------------------------------------------------------------------------------------------------
; Object:     DirectoryWatcher
; Purpose:    This object monitors the subscribed changes in a directory and optionally its
;             subdirectories. It uses the ReadDirectoryChangesW API to cache all changes for later
;             processing.
;             ReadDirectoryChangesW is prone to dropping changes if the information is not fetched
;             fast enough. This returned information is stored in a linked list by one thread
;             (hWatcherThread) and a second thread (hProcessThread) processes it by calling a
;             callback procedure defined at initialisation.
;             Synchronisation is implemented using events and SRWLock.

Object DirectoryWatcher, DirectoryWatcherID, Primer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, PSTRINGW, DWORD, ptr DWCALLBACK, LPARAM
  VirtualMethod     Run
  VirtualMethod     ProcessChanges

  DefineVariable    hDirectory,     HANDLE,       INVALID_HANDLE_VALUE
  DefineVariable    dWatchSubTree,  DWORD,        FALSE
  DefineVariable    dSubscription,  DWORD,        0
  DefineVariable    Overlapped,     OVERLAPPED,   {}
  DefineVariable    hWatcherThread, HANDLE,       0
  DefineVariable    WatchEvents,    HANDLE,       2 DUP(0)
  DefineVariable    hProcessThread, HANDLE,       0
  DefineVariable    ProcessEvents,  HANDLE,       2 DUP(0)
  DefineVariable    Linkage,        LDLL_CONTROL, {NULL, NULL}
  DefineVariable    SRWLock,        SRWLOCK,      {}
  DefineVariable    pCallBack,      POINTER,      NULL
  DefineVariable    lParam,         LPARAM,       0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; ==================================================================================================
;    DirectoryWatcher implementation
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Macro:      CloseHandleAndClear
; Purpose:    Close a HANDLE if it is not zero and set its variable to zero.
; Arguments:  Arg1: HANDLE variable.

CloseHandleAndClear macro HandleVar:req
  .if HandleVar != 0
    invoke CloseHandle, HandleVar
    m2z HandleVar
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     DirectoryWatcher.Done
; Purpose:    Finalize the DirectoryWatcher object.
; Arguments:  None.
; Return:     Nothing.

Method DirectoryWatcher.Done, uses xbx xdi xsi
  SetObject xsi
  .if [xsi + sizeof HANDLE].WatchEvents != 0
    invoke SetEvent, [xsi + sizeof HANDLE].WatchEvents  ;Trigger stop event
  .endif
  mov ebx, WAIT_OBJECT_0
  .if [xsi].hWatcherThread != 0
    invoke WaitForSingleObject, [xsi].hWatcherThread, 3000  ;Wait until all has stopped
    or ebx, eax
  .endif
  .if [xsi].hProcessThread != 0
    invoke WaitForSingleObject, [xsi].hProcessThread, 3000
    .if eax == WAIT_TIMEOUT                             ;Slow callback, many changes left
      m2z [xsi].pCallBack                               ;Skip them
      invoke WaitForSingleObject, [xsi].hProcessThread, 3000
    .endif
    or ebx, eax
  .endif

  ;Release the changes that were not processed
  .if ebx == WAIT_OBJECT_0
    lea xdi, [xsi].Linkage
    .while [xdi].LDLL_CONTROL.pFirstMember != NULL
      mov xbx, [xdi].LDLL_CONTROL.pFirstMember
      LDLL_RemoveFirst xdi, xax
      MemFree xbx
    .endw
  .endif

  CloseHandleAndClear [xsi].hWatcherThread
  CloseHandleAndClear [xsi].hProcessThread
  CloseHandleAndClear [xsi].WatchEvents
  CloseHandleAndClear [xsi + sizeof HANDLE].WatchEvents
  CloseHandleAndClear [xsi].ProcessEvents
  m2z [xsi + sizeof HANDLE].ProcessEvents               ;Copy of hWatcherThread, already closed
  .if [xsi].hDirectory != INVALID_HANDLE_VALUE
    invoke CloseHandle, [xsi].hDirectory
    mov [xsi].hDirectory, INVALID_HANDLE_VALUE
  .endif

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DirectoryWatcher.Init
; Purpose:    Initialize the DirectoryWatcher object.
; Arguments:  Arg1: -> Owner.
;             Arg2; -> WIDE directory name to watch.
;             Arg3: Subscription flags.
;             Arg4: Callback Procedure called on each change.
;             Arg5: Context parameter for the callback procedure.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method DirectoryWatcher.Init, uses xsi, pOwner:POINTER, pDirectoryNameW:PSTRINGW, dFlags:DWORD, \
                                        pCallBack:ptr DWCALLBACK, lParam:LPARAM
  local dRetValue:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pCallBack, pCallBack, xax
  m2m [xsi].lParam, lParam, xax
  mov dRetValue, FALSE

  ;Create a handle for a directory to look for
  invoke CreateFileW, pDirectoryNameW, \
                      GENERIC_READ, FILE_SHARE_DELETE or FILE_SHARE_READ or FILE_SHARE_WRITE, \
                      NULL, OPEN_EXISTING, \
                      FILE_FLAG_BACKUP_SEMANTICS or FILE_FLAG_OVERLAPPED, NULL
  .if xax != INVALID_HANDLE_VALUE
    mov [xsi].hDirectory, xax
    ;Create a stop event: manual reset, not signaled
    mov [xsi + sizeof(HANDLE)].WatchEvents, $invoke(CreateEvent, NULL, TRUE, FALSE, NULL)
    ;Create an event for the Overlapped structure
    mov [xsi].WatchEvents, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
    mov [xsi].Overlapped.hEvent, xax
    ;Create an event for ProcessThread
    mov [xsi].ProcessEvents, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)

    .if xax != 0 && [xsi].WatchEvents != 0 && [xsi + sizeof(HANDLE)].WatchEvents != 0
      xor eax, eax
      test dFlags, DWF_WATCH_SUBDIRECTORIES
      setnz al
      mov [xsi].dWatchSubTree, eax

      mov eax, dFlags
      and eax, (FILE_NOTIFY_CHANGE_SECURITY shl 1) - 1
      mov [xsi].dSubscription, eax

      invoke InitializeSRWLock, addr [xsi].SRWLock

      ;Both threads use the HANDLE of hWatcherThread, so they are started at the end
      mov xax, $MethodAddr(DirectoryWatcher.Run)
      mov [xsi].hWatcherThread, $invoke(CreateThread, NULL, 0, xax, xsi, CREATE_SUSPENDED, NULL)
      .if xax != 0
        mov [xsi + sizeof(HANDLE)].ProcessEvents, xax   ;Signals the exit of hWatcherThread
        mov xax, $MethodAddr(DirectoryWatcher.ProcessChanges)
        mov [xsi].hProcessThread, $invoke(CreateThread, NULL, 0, xax, xsi, CREATE_SUSPENDED, NULL)
        .if xax != 0
          invoke ResumeThread, [xsi].hProcessThread
          mov dRetValue, TRUE
        .else
          invoke SetEvent, [xsi + sizeof(HANDLE)].WatchEvents   ;Run returns at once
        .endif
        invoke ResumeThread, [xsi].hWatcherThread
      .endif
    .endif
  .endif
  mov eax, dRetValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DirectoryWatcher.ProcessChanges
; Purpose:    Process the detected directory changes.
; Arguments:  None.
; Return:     Nothing.

Method DirectoryWatcher.ProcessChanges, uses xbx xdi xsi
  local pMemBlock:POINTER, pFileNameW:PSTRINGW

  SetObject xsi
  ;The longest file name fills the whole buffer of ReadDirectoryChangesW
  MemAlloc DIR_WATCHER_BUFFER_SIZE + sizeof(CHRW)
  mov pFileNameW, xax
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, DWE_OUT_OF_MEMORY
    ExitMethod
  .endif
  lea xdi, [xsi].Linkage                                ;xdi -> LDLL_CONTROL structure
  .while TRUE
    invoke WaitForMultipleObjects, 2, addr [xsi].ProcessEvents, FALSE, INFINITE
    .if eax == WAIT_OBJECT_0
      .while TRUE
        invoke AcquireSRWLockShared, addr [xsi].SRWLock
        mov xbx, [xdi].LDLL_CONTROL.pFirstMember
        invoke ReleaseSRWLockShared, addr [xsi].SRWLock
        mov pMemBlock, xbx
        .break .if xbx == NULL
        add xbx, sizeof LDLL_MEMBER                     ;xbx -> FILE_NOTIFY_INFORMATION
        .while TRUE
          invoke MemClone, pFileNameW, addr [xbx].FILE_NOTIFY_INFORMATION.FileName, \
                           [xbx].FILE_NOTIFY_INFORMATION.FileNameLength  ;eax = # bytes copied
          mov xcx, pFileNameW
          m2z CHRW ptr [xcx + xax]                      ;ZTC

         ;Perform the callback passing the LPARAM as the first parameter (pSelf)
          .if xax != NULL
            mov xax, [xsi].pCallBack
            .if xax != NULL                             ;Done does not wait for the rest
              invoke DWCALLBACK ptr xax, [xsi].lParam, [xbx].FILE_NOTIFY_INFORMATION.Action, \
                                         pFileNameW
            .endif
          .endif

          ;Move to next FILE_NOTIFY_INFORMATION
          mov ecx, [xbx].FILE_NOTIFY_INFORMATION.NextEntryOffset
          .break .if ecx == 0
          add xbx, xcx
        .endw

        invoke AcquireSRWLockExclusive, addr [xsi].SRWLock
        LDLL_RemoveFirst xdi, xax
        invoke ReleaseSRWLockExclusive, addr [xsi].SRWLock
        MemFree pMemBlock
      .endw

    .elseif eax == WAIT_OBJECT_0 + 1                    ;This is the hWatcherThread exit signal
      ;DbgText "Exit from DirectoryWatcher.ProcessChanges"
      .break

    .else
      ;DbgWarning "ERROR: unhandled Wait"
      OCall xsi.ErrorReport, NULL, DWE_UNHANDLED_WAIT
      .break

    .endif
  .endw
  MemFree pFileNameW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DirectoryWatcher.Run
; Purpose:    Start monitoring the directory for changes.
; Arguments:  None.
; Return:     Nothing.

CancelPendingRead macro                                 ;Windows must not write in a released buffer
  invoke CancelIo, [xsi].hDirectory
  invoke GetOverlappedResult, [xsi].hDirectory, addr [xsi].Overlapped, addr dBytesReturned, TRUE
endm

Method DirectoryWatcher.Run, uses xsi
  local dBytesReturned:DWORD, pBuffer:POINTER, pStorage:POINTER

  SetObject xsi
  .while TRUE
    MemAlloc sizeof(LDLL_MEMBER) + DIR_WATCHER_BUFFER_SIZE
    .if xax != NULL
      mov pBuffer, xax
      add xax, sizeof LDLL_MEMBER
      mov pStorage, xax
      invoke ReadDirectoryChangesW, [xsi].hDirectory, pStorage, DIR_WATCHER_BUFFER_SIZE, \
                                    [xsi].dWatchSubTree, [xsi].dSubscription, \
                                    addr dBytesReturned, addr [xsi].Overlapped, NULL
      .if eax != 0
        .while TRUE
          ;Wait for overlapped-function or the exit event
          invoke WaitForMultipleObjects, 2, addr [xsi].WatchEvents, FALSE, 3000
          .if eax == WAIT_OBJECT_0
            m2z dBytesReturned
            invoke GetOverlappedResult, [xsi].hDirectory, addr [xsi].Overlapped, \
                                        addr dBytesReturned, FALSE
            .if eax == FALSE || dBytesReturned == 0     ;Too many changes: there is no data
              MemFree pBuffer
              .break                                    ;Restart again
            .endif

            ;Add the new buffer to the linked list and resume the Process Thread
            invoke AcquireSRWLockExclusive, addr [xsi].SRWLock
            lea xcx, [xsi].Linkage
            mov xax, pBuffer
            LDLL_Append xcx, xax, xdx
            invoke ReleaseSRWLockExclusive, addr [xsi].SRWLock
            invoke SetEvent, [xsi].ProcessEvents          ;Start processing the changes
            .break                                        ;Restart again

          .elseif eax == WAIT_OBJECT_0 + 1                ;This is the stop event signal
            ;DbgText "Exit from DirectoryWatcher.Run"
            CancelPendingRead
            MemFree pBuffer
            ret

          .elseif eax == WAIT_TIMEOUT
            ;DbgText "No changes in the timeout period"

          .else
            ;DbgWarning "ERROR: unhandled Wait"
            OCall xsi.ErrorReport, NULL, DWE_UNHANDLED_WAIT
            CancelPendingRead
            MemFree pBuffer
            ret

          .endif
        .endw
      .else
        ;DbgApiError "ReadDirectoryChangesW FAILED"
        OCall xsi.ErrorReport, NULL, DWE_READDIRECTORYCHANGESW
        MemFree pBuffer
        ret

      .endif
    .else
      ;DbgWarning "ERROR: out of memory"
      OCall xsi.ErrorReport, NULL, DWE_OUT_OF_MEMORY
      ret

    .endif
  .endw
MethodEnd

endif
