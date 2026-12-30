; ==================================================================================================
; Title:      MultiProcUEFI.inc
; Author:     ObjAsm Team
; Version:    C.1.0
; Purpose:    ObjAsm support for running code on all processors in UEFI applications.
; Notes:      Version C.1.0, December 2026
;               - Initial release, based on DarylUEFI by Héctor S. Enrique.
;             - The boot processor (BSP) executes the application, the other ones are called
;               application processors (AP).
;             - A procedure running on an AP must not call any firmware service, this includes Print,
;               memory allocation and files. It gets one argument, e.g.
;                 Task proc uses xbx pArgument:POINTER
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Macros:     SpinLock / SpinUnlock
; Purpose:    Protect data that is changed by several processors. Only one processor can own the
;             lock, the other ones wait in SpinLock.
; Arguments:  Arg1: DWORD variable, initialized with 0.
; Note:       eax is modified by SpinLock.

SpinLock macro dLock:req
  local Try, Wait4Free, Locked

Try:
  mov eax, 1
  xchg eax, dLock                                       ;;Always atomic
  test eax, eax
  jz Locked
Wait4Free:
  pause
  cmp dLock, 0                                          ;;Read only => no bus traffic
  jne Wait4Free
  jmp Try
Locked:
endm

SpinUnlock macro dLock:req
  mov dLock, 0                                          ;;Stores are not reordered on x86/x64
endm

; --------------------------------------------------------------------------------------------------
; Object:     MultiProcUEFI
; Purpose:    List the processors and start procedures on them.

Object MultiProcUEFI, , Primer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER             ;-> Owner object
  VirtualMethod     GetInfo,        XWORD, POINTER      ;Index, -> EFI_PROCESSOR_INFORMATION
  VirtualMethod     PrintList
  VirtualMethod     RunAll,         POINTER, POINTER, DWORD
  VirtualMethod     StartAll,       POINTER, POINTER
  VirtualMethod     StartOne,       XWORD, POINTER, POINTER
  VirtualMethod     Wait4End,       DWORD               ;Timeout in ms

  Private
  VirtualMethod     PrepareStart

  DefineVariable    pService,       POINTER,    NULL    ;-> EFI_MP_SERVICES or NULL
  DefineVariable    hEvent,         EFI_EVENT,  0       ;Signaled when all started APs are ready
  DefineVariable    xCount,         XWORD,      1       ;Number of processors
  DefineVariable    xEnabled,       XWORD,      1       ;Number of enabled processors, incl. BSP
  DefineVariable    xBoot,          XWORD,      0       ;Index of the BSP
  DefineVariable    dRunning,       DWORD,      FALSE   ;TRUE = started and not yet finished
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.Done
; Purpose:    Release the event. The started procedures must have finished.
; Arguments:  None.
; Return:     Nothing.

Method MultiProcUEFI.Done, uses xbx xsi
  SetObject xsi
  .if [xsi].hEvent != 0 && [xsi].dRunning == FALSE      ;The firmware still uses the event otherwise
    mov xbx, pBootServices
    invoke [xbx].EFI_BOOT_SERVICES.CloseEvent, [xsi].hEvent
    mov [xsi].hEvent, 0
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.GetInfo
; Purpose:    Return status and location of a processor.
; Arguments:  Arg1: Processor index (0 .. xCount - 1).
;             Arg2: -> EFI_PROCESSOR_INFORMATION.
; Return:     xax = EFI status.

Method MultiProcUEFI.GetInfo, , xIndex:XWORD, pInfo:POINTER
  SetObject xdx
  mov xax, EFI_UNSUPPORTED
  mov xcx, [xdx].pService
  .if xcx != NULL
    invoke [xcx].EFI_MP_SERVICES.GetProcessorInfo, xcx, xIndex, pInfo
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.Init
; Purpose:    Locate the multiprocessor service and count the processors.
; Arguments:  Arg1: -> Owner object.
; Return:     xax = EFI status. If the service is missing, only the BSP can be used.

Method MultiProcUEFI.Init, uses xbx xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pService, NULL
  mov [xsi].hEvent, 0
  mov [xsi].xCount, 1
  mov [xsi].xEnabled, 1
  mov [xsi].xBoot, 0
  mov [xsi].dRunning, FALSE
  mov xbx, pBootServices
  invoke [xbx].EFI_BOOT_SERVICES.LocateProtocol, addr EFI_MP_SERVICES_PROTOCOL_GUID, NULL, addr [xsi].pService
  .if xax == EFI_SUCCESS
    mov xcx, [xsi].pService
    invoke [xcx].EFI_MP_SERVICES.GetNumberOfProcessors, xcx, addr [xsi].xCount, addr [xsi].xEnabled
    .if xax == EFI_SUCCESS
      mov xcx, [xsi].pService
      invoke [xcx].EFI_MP_SERVICES.WhoAmI, xcx, addr [xsi].xBoot
    .endif
    .if xax == EFI_SUCCESS
      invoke [xbx].EFI_BOOT_SERVICES.CreateEvent, 0, TPL_NOTIFY, NULL, NULL, addr [xsi].hEvent
    .endif
    .if xax != EFI_SUCCESS
      mov [xsi].pService, NULL
      mov [xsi].hEvent, 0
      mov [xsi].xCount, 1
      mov [xsi].xEnabled, 1
      mov [xsi].xBoot, 0
    .endif
  .else
    mov [xsi].pService, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.PrepareStart
; Purpose:    Check if processors can be started.
; Arguments:  None.
; Return:     xax = EFI status.

Method MultiProcUEFI.PrepareStart
  SetObject xcx
  .if [xcx].pService == NULL
    mov xax, EFI_UNSUPPORTED
  .elseif [xcx].dRunning != FALSE
    mov xax, EFI_NOT_READY                              ;Wait4End first
  .else
    xor eax, eax                                        ;EFI_SUCCESS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.PrintList
; Purpose:    Print a list of all processors on the firmware console.
; Arguments:  None.
; Return:     Nothing.

Method MultiProcUEFI.PrintList, uses xbx xsi
  local Info:EFI_PROCESSOR_INFORMATION, xPackage:XWORD, xCore:XWORD, xThread:XWORD

  SetObject xsi
  PrintLn "%d processors, %d enabled", [xsi].xCount, [xsi].xEnabled
  xor ebx, ebx
  .while xbx < [xsi].xCount
    OCall xsi.GetInfo, xbx, addr Info
    .if xax == EFI_SUCCESS
      mov eax, Info.Location.Package
      mov xPackage, xax
      mov eax, Info.Location.Core
      mov xCore, xax
      mov eax, Info.Location.Thread
      mov xThread, xax
      Print "  Processor %d: package %d, core %d, thread %d", xbx, xPackage, xCore, xThread
      .ifBitSet Info.StatusFlag, PROCESSOR_AS_BSP_BIT
        Print ", boot processor"
      .endif
      .ifBitClr Info.StatusFlag, PROCESSOR_ENABLED_BIT
        Print ", disabled"
      .endif
      PrintLn " "
    .endif
    inc xbx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.RunAll
; Purpose:    Run a procedure on all enabled processors at the same time, including the BSP, and
;             wait until all of them have finished.
; Arguments:  Arg1: -> Procedure.
;             Arg2: Argument passed to the procedure.
;             Arg3: Timeout in ms, -1 = no timeout. It starts when the BSP has finished.
; Return:     xax = EFI status. With a single processor the procedure runs only on the BSP.

Method MultiProcUEFI.RunAll, uses xbx xsi, pProcedure:POINTER, pArgument:POINTER, dTimeout:DWORD
  SetObject xsi
  OCall xsi.StartAll, pProcedure, pArgument
  mov xbx, xax
  mov xax, EFI_NOT_READY
  .if xbx != xax                                        ;Otherwise the last start isn't finished
    mov xcx, pArgument
    call pProcedure
    mov xax, EFI_NOT_STARTED                            ;No other processors is not an error
    mov xcx, EFI_UNSUPPORTED
    .if xbx == EFI_SUCCESS
      OCall xsi.Wait4End, dTimeout
    .elseif xbx == xax || xbx == xcx
      xor eax, eax                                      ;EFI_SUCCESS
    .else
      mov xax, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.StartAll
; Purpose:    Start a procedure on all enabled APs and return immediately.
; Arguments:  Arg1: -> Procedure.
;             Arg2: Argument passed to the procedure.
; Return:     xax = EFI status, EFI_NOT_STARTED if there are no enabled APs.

Method MultiProcUEFI.StartAll, uses xsi, pProcedure:POINTER, pArgument:POINTER
  SetObject xsi
  OCall xsi.PrepareStart
  .if xax == EFI_SUCCESS
    mov xcx, [xsi].pService
    invoke [xcx].EFI_MP_SERVICES.StartupAllAPs, xcx, pProcedure, FALSE, [xsi].hEvent, 0, pArgument, NULL
    .if xax == EFI_SUCCESS
      mov [xsi].dRunning, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.StartOne
; Purpose:    Start a procedure on one AP and return immediately.
; Arguments:  Arg1: Processor index. It can't be the BSP.
;             Arg2: -> Procedure.
;             Arg3: Argument passed to the procedure.
; Return:     xax = EFI status.

Method MultiProcUEFI.StartOne, uses xsi, xIndex:XWORD, pProcedure:POINTER, pArgument:POINTER
  SetObject xsi
  OCall xsi.PrepareStart
  .if xax == EFI_SUCCESS
    mov xcx, [xsi].pService
    invoke [xcx].EFI_MP_SERVICES.StartupThisAP, xcx, pProcedure, xIndex, [xsi].hEvent, 0, pArgument, NULL
    .if xax == EFI_SUCCESS
      mov [xsi].dRunning, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MultiProcUEFI.Wait4End
; Purpose:    Wait until the procedures started with StartAll or StartOne have finished.
; Arguments:  Arg1: Timeout in ms, -1 = no timeout.
; Return:     xax = EFI status, EFI_TIMEOUT if they are still running.

Method MultiProcUEFI.Wait4End, uses xbx xdi xsi, dTimeout:DWORD
  SetObject xsi
  xor eax, eax
  .if [xsi].dRunning != FALSE
    mov xdi, pBootServices
    mov ebx, dTimeout
    .while TRUE
      invoke [xdi].EFI_BOOT_SERVICES.CheckEvent, [xsi].hEvent
      .if xax == EFI_SUCCESS
        mov [xsi].dRunning, FALSE
        .break
      .endif
      .if ebx != -1
        mov xax, EFI_TIMEOUT
        .break .if ebx == 0
        dec ebx
      .endif
      invoke [xdi].EFI_BOOT_SERVICES.Stall, 1000        ;1 ms
    .endw
  .endif
MethodEnd

endif
