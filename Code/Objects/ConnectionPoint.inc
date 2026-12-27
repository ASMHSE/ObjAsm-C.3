; ==================================================================================================
; Title:      IConnectionPoint.inc
; Author:     G. Friedrich
; Version:    C.1.4
; Purpose:    ObjAsm support of COM Interface IConnectionPoint and related code.
;             Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - IEnumConnections.Next: always returned 0 connections (wrong register compared).
;               - IEnumConnections.Next: AddRef is called for each returned sink interface.
;               - IEnumConnections.Next: a missing pFetched is detected before anything is changed.
;             Version C.1.2, December 2026
;               - Advise/Unadvise: the cookie is a DWORD number and no longer a memory address. In 64
;                 bit, Advise wrote 8 bytes into the DWORD of the caller and Unadvise crashed.
;               - Unadvise: an unknown cookie returns CONNECT_E_NOCONNECTION.
;               - Advise: the sink is released if the connection can't be stored. dMaxCapacity
;                 connections are possible (was dMaxCapacity - 1).
;               - GetConnectionPointContainer: AddRef is called for the returned interface.
;               - ConnectionPoint.Done: sinks that are still connected are released.
;               - EnumConnections: keeps the ConnectionPoint and its container alive.
;               - IEnumConnections.Skip: returns S_FALSE if there are not enough connections left.
;               - IEnumConnections.Clone: the new object got the wrong owner.
;             Version C.1.3, December 2026
;               - FireEvent: sinks can call Advise and Unadvise or release the source during an event.
;               - FireEvent: stack pointer corrected after FireNow in 32 bit.
;               - A client that holds an interface of the ConnectionPoint keeps the source component
;                 alive (new object IConnectionPointUnknown).
;               - The container is only known after IConnectionPointContainer.Insert. The owner given to
;                 Init can be any object, it isn't used to find the container.
;             Version C.1.4, December 2026
;               - Adapted to IUnknownNoDelegate.Release of COM_Primers C.1.2, that destroys the source.
; ==================================================================================================


externdef IID_IConnectionPoint:GUID
externdef IID_IEnumConnections:GUID

ifndef IConnectionPointUnknownID
  IConnectionPointUnknownID       equ     0000010027
endif

; --------------------------------------------------------------------------------------------------
; Object:  IConnectionPoint
; Purpose: Implementation of the IConnectionPoint COM interface used by the ConnectionPoint object.  

Object IConnectionPoint, IConnectionPointID, IUnknown
  ;Don't change the order of the interface methods!
  InterfaceMethod   GetConnectionInterface,       REFIID
  InterfaceMethod   GetConnectionPointContainer,  POINTER
  InterfaceMethod   Advise,                       POINTER, POINTER
  InterfaceMethod   Unadvise,                     DWORD
  InterfaceMethod   EnumConnections,              POINTER

  RedefineVariable  pIID,                         offset IID_IConnectionPoint
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  IConnectionPointUnknown
; Purpose: IUnknown that controls the life time of a ConnectionPoint. All interfaces of the
;          ConnectionPoint delegate to it. Each reference counts for the ConnectionPoint and for the
;          source component, that is the owner of the IConnectionPointContainer.

Object IConnectionPointUnknown, IConnectionPointUnknownID, IUnknownNoDelegate
  RedefineMethod    AddRef
  RedefineMethod    Release
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  ConnectionPoint
; Purpose: Implementation of the ConnectionPoint COM object.
;          This object is used to connect COM objects.

Object ConnectionPoint, ConnectionPointID, Component
  RedefineMethod    Done
  RedefineMethod    Init,                     POINTER, REFIID
  VirtualMethod     FireEvent,                DWORD
  DynamicAbstract   FireNow,                  DWORD

  DefineVariable    pSinkIID,                 REFIID,    NULL         ;-> Sink IID
  DefineVariable    pIContainer,              POINTER,   NULL         ;-> IConnectionPointContainer
  DefineVariable    dLastCookie,              DWORD,     0            ;Last cookie used by Advise

  Embed             ConnectedInterfaces,      DataCollection
  Embed             IUnkSource,               IConnectionPointUnknown
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  IEnumConnections
; Purpose: Implementation of the IEnumConnections COM interface used by the EnumConnections object.  

Object IEnumConnections, IEnumConnectionsID, IUnknown
  InterfaceMethod   Next,                     DWORD, POINTER, POINTER
  InterfaceMethod   Skip,                     DWORD
  InterfaceMethod   Reset
  InterfaceMethod   Clone,                    POINTER

  RedefineVariable  pIID,                     offset IID_IEnumConnections
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:  EnumConnections
; Purpose: Implementation of the EnumConnections COM object.
;          This object is used to enumerate connections between COM objects.

Object EnumConnections, EnumConnectionsID, Component
  RedefineMethod    Done
  RedefineMethod    Init,                     POINTER

  DefineVariable    pConnections,             $ObjPtr(DataCollection),   NULL
  DefineVariable    dCurrentIndex,            DWORD,      0
ObjectEnd



; ==================================================================================================

if IMPLEMENT

; ==================================================================================================
;    IConnectionPoint implementation
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPoint.GetConnectionInterface
; Purpose:    Return the IID of the outgoing interface managed by this connection point.
; Arguments:  Arg1: -> Variable that will hold the pIID.
; Return:     eax = HRESULT.

Method IConnectionPoint.GetConnectionInterface,, pIID:REFIID
  DbgText "IConnectionPoint.GetConnectionInterface", "IConnectionPoint"
  mov xdx, pIID
  .if xdx == NULL
    mov eax, E_POINTER                                  ;Error!
  .else
    mov xax, pSelf
    mov xdx, [xax].$Obj(IConnectionPoint).pOwner        ;xcx -> ConnectionPoint
    invoke MemClone, pIID, [xdx].$Obj(ConnectionPoint).pSinkIID, sizeof GUID
    xor eax, eax                                        ;Return S_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPoint.GetConnectionPointContainer
; Purpose:    Return the ConnectionPointContainer that owns this ConnectionPoint.
; Arguments:  Arg1: -> Return value.
; Return:     eax = HRESULT.

Method IConnectionPoint.GetConnectionPointContainer,, ppCPContainer:POINTER
  DbgText "IConnectionPoint.GetConnectionPointContainer", "IConnectionPoint"
  mov xdx, ppCPContainer
  .if xdx == NULL
    mov eax, E_POINTER                                ;Error!
  .else
    m2z POINTER ptr [xdx]
    mov xax, pSelf
    mov xcx, [xax].$Obj(IConnectionPoint).pOwner      ;xcx -> ConnectionPoint
    mov xax, [xcx].$Obj(ConnectionPoint).pIContainer  ;xax -> IConnectionPointContainer
    .if xax == NULL
      mov eax, E_UNEXPECTED                           ;Not inserted in a container
    .else
      mov POINTER ptr [xdx], xax
      ICall xax::IUnknown.AddRef                      ;The caller has to release it
      xor eax, eax                                    ;Return S_OK
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  (Iterator) ConnectionPoint_CheckCookie
; Purpose:    Compare the cookie of a connection with a given cookie.
; Arguments:  Arg1: -> CONNECTDATA.
;             Arg2: Cookie.
;             Arg3: Unused.
; Return:     eax = Zero if equal, otherwise non zero.

ConnectionPoint_CheckCookie proc pConnectData:POINTER, xCookie:XWORD, xUnused:XWORD
  ?mov xcx, pConnectData
  ?mov xdx, xCookie
  mov eax, [xcx].CONNECTDATA.dwCookie
  sub eax, edx
  ret
ConnectionPoint_CheckCookie endp

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPoint.Advise
; Purpose:    Establish a connection between the connection point object and the client's sink.
; Arguments:  Arg1: -> Unknown Interface.
;             Arg2: -> Token (DWORD) that uniquely identifies this connection. It is never 0 for a
;                   valid connection and is set to 0 on failure.
; Return:     eax = HRESULT.

Method IConnectionPoint.Advise, uses xbx xdi xsi, pIUnknown:POINTER, pCookie:POINTER
  local pSinkInterface:POINTER

  DbgText "IConnectionPoint.Advise", "IConnectionPoint"
  .if (pIUnknown == NULL) || (pCookie == NULL)
    mov eax, E_POINTER                                  ;Error!
  .else
    mov xdx, pCookie
    m2z DWORD ptr [xdx]                                 ;Cookie value in case of failure
    mov xax, pSelf
    SetObject xsi, ConnectionPoint, [xax].$Obj(IConnectionPoint).pOwner
    ICall pIUnknown::IUnknown.QueryInterface, [xsi].pSinkIID, addr pSinkInterface
    .if SUCCEEDED(eax)
      mov eax, [xsi].ConnectedInterfaces.dCount
      .if eax < [xsi].ConnectedInterfaces.dMaxCapacity
        ;Find the next free cookie. A repetition is only possible after 2^32 connections.
        mov ebx, [xsi].dLastCookie
        .repeat
          inc ebx
          .if ZERO?
            inc ebx                                     ;0 is never used
          .endif
          OCall [xsi].ConnectedInterfaces::DataCollection.FirstThatNot, \
                                           offset ConnectionPoint_CheckCookie, xbx, NULL
        .until xax == NULL

        mov xdi, $MemAlloc(sizeof(CONNECTDATA))         ;Get memory for Info-Structure
        .if xdi != NULL
          mov [xdi].CONNECTDATA.dwCookie, ebx
          m2m [xdi].CONNECTDATA.pUnk, pSinkInterface, xdx
          OCall [xsi].ConnectedInterfaces::DataCollection.Insert, xdi  ;Add this connection
          .if xax == NULL
            MemFree xdi
            xor edi, edi
          .endif
        .endif
        .if xdi != NULL
          mov [xsi].dLastCookie, ebx
          mov xdx, pCookie
          mov DWORD ptr [xdx], ebx                      ;Return Cookie value
          xor eax, eax                                  ;Return S_OK
        .else
          ICall pSinkInterface::IUnknown.Release
          mov eax, E_OUTOFMEMORY
        .endif
      .else
        ICall pSinkInterface::IUnknown.Release
        mov eax, CONNECT_E_ADVISELIMIT                  ;No more connections are possible!
      .endif
    .else
      mov eax, CONNECT_E_CANNOTCONNECT                  ;Sink GUID not supported!
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPoint.Unadvise
; Purpose:    Disconnect the previous connection established by IConnectionPoint.Advise.
; Arguments:  Arg1: Connection token (DWORD) previously returned from IConnectionPoint.Advise.
; Return:     eax = HRESULT. CONNECT_E_NOCONNECTION if the token is unknown.

Method IConnectionPoint.Unadvise, uses xbx xsi, dPrvCookie:DWORD
  DbgText "IConnectionPoint.Unadvise", "IConnectionPoint"
  mov xax, pSelf
  SetObject xsi, ConnectionPoint, [xax].$Obj(IConnectionPoint).pOwner
  mov ebx, dPrvCookie
  OCall [xsi].ConnectedInterfaces::DataCollection.FirstThatNot, \
                                   offset ConnectionPoint_CheckCookie, xbx, NULL
  .if xax == NULL
    mov eax, CONNECT_E_NOCONNECTION                     ;Unknown cookie!
  .else
    mov xbx, xax                                        ;xbx -> CONNECTDATA
    OCall [xsi].ConnectedInterfaces::DataCollection.Delete, xbx
    mov xsi, [xbx].CONNECTDATA.pUnk
    MemFree xbx
    ICall xsi::IUnknown.Release                         ;Last step, it may destroy other objects
    xor eax, eax                                        ;Return S_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPoint.EnumConnections
; Purpose:    Create an enumerator object to iterate through the current connections for this
;             connection point.
; Arguments:  Arg1: -> Variable that will hold the Interface pointer of the enumeration object.
; Return:     eax = HRESULT.

Method IConnectionPoint.EnumConnections,, ppIEnum:POINTER
  local pEnuCon:POINTER

  DbgText "IConnectionPoint.EnumConnections", "IConnectionPoint"
  .if ppIEnum == NULL
    mov eax, E_POINTER
  .else
    New EnumConnections
    mov pEnuCon, xax
    mov xdx, pSelf
    OCall pEnuCon::EnumConnections.Init, [xdx].$Obj(IConnectionPoint).pOwner
    OCall pEnuCon::EnumConnections.GetInterface, offset IID_IEnumConnections, ppIEnum
    xor eax, eax                                        ;Return S_OK
  .endif
MethodEnd



; ==================================================================================================
;    IConnectionPointUnknown implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  ConnectionPoint_GetSource
; Purpose:    Find the source component of a ConnectionPoint.
; Arguments:  Arg1: -> ConnectionPoint.
; Return:     xax -> Component or NULL if the ConnectionPoint is not inserted in a container.

ConnectionPoint_GetSource proc pConnectionPoint:POINTER
  ?mov xcx, pConnectionPoint
  mov xax, [xcx].$Obj(ConnectionPoint).pIContainer      ;xax -> IConnectionPointContainer
  .if xax != NULL
    mov xax, [xax].$Obj(IUnknown).pOwner                ;xax -> Component
  .endif
  ret
ConnectionPoint_GetSource endp

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPointUnknown.AddRef
; Purpose:    Add a reference to the ConnectionPoint and to the source component.
; Arguments:  None.
; Return:     eax = Current reference count of the ConnectionPoint.

Method IConnectionPointUnknown.AddRef, uses xsi
  SetOwner xsi, ConnectionPoint
  OCall [xsi].IUnkNoDelegate::IUnknownNoDelegate.AddRef
  invoke ConnectionPoint_GetSource, xsi
  .if xax != NULL
    .if [xax].$Obj(Component).pIUnkOuter == NULL
      OCall [xax].$Obj(Component).IUnkNoDelegate::IUnknownNoDelegate.AddRef
    .else
      ICall [xax].$Obj(Component).pIUnkOuter::IUnknown.AddRef
    .endif
  .endif
  mov eax, [xsi].IUnkNoDelegate.dRefCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IConnectionPointUnknown.Release
; Purpose:    Release a reference to the ConnectionPoint and to the source component. The source is
;             destroyed with its last reference. It destroys the ConnectionPoint too.
; Arguments:  None.
; Return:     eax = Current reference count of the ConnectionPoint, 0 if the source is destroyed.

Method IConnectionPointUnknown.Release, uses xbx xsi
  SetOwner xsi, ConnectionPoint
  invoke ConnectionPoint_GetSource, xsi
  mov xbx, xax                                          ;xbx -> Source component
  .if [xsi].IUnkNoDelegate.dRefCount == 0
    OCall [xsi].IUnkNoDelegate::IUnknownNoDelegate.Release  ;Reports the error
  .else
    lock dec [xsi].IUnkNoDelegate.dRefCount             ;Only counted, the container destroys it
  .endif
  .if xbx == NULL
    mov eax, [xsi].IUnkNoDelegate.dRefCount
  .else
    .if [xbx].$Obj(Component).pIUnkOuter == NULL
      OCall [xbx].$Obj(Component).IUnkNoDelegate::IUnknownNoDelegate.Release
      .if eax != 0                                      ;Zero => the source and this object are
        mov eax, [xsi].IUnkNoDelegate.dRefCount         ;  already destroyed
      .endif
    .else
      ICall [xbx].$Obj(Component).pIUnkOuter::IUnknown.Release
      .if eax != 0
        mov eax, [xsi].IUnkNoDelegate.dRefCount
      .endif
    .endif
  .endif
MethodEnd



; ==================================================================================================
;    ConnectionPoint implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ConnectionPoint.Done
; Purpose:    Finalize the ConnectionPoint object. Sinks that are still connected are released.
; Arguments:  None.
; Return:     Nothing.

Method ConnectionPoint.Done, uses xbx xdi xsi
  DbgText "ConnectionPoint.Done", "ConnectionPoint"
  SetObject xsi
  if DEBUGGING
    .if [xsi].ConnectedInterfaces.dCount != 0
      DbgWarning "There exist unreleased connections associated with this ConnectionPoint"
      DbgWarning "They are released now."
    .endif
  endif
  .while [xsi].ConnectedInterfaces.dCount != 0
    mov edx, [xsi].ConnectedInterfaces.dCount
    dec edx
    OCall [xsi].ConnectedInterfaces::DataCollection.DeleteAt, edx
    mov xbx, xax                                        ;xbx -> CONNECTDATA
    mov xdi, [xbx].CONNECTDATA.pUnk
    MemFree xbx
    ICall xdi::IUnknown.Release
  .endw
  OCall [xsi].ConnectedInterfaces::DataCollection.Done
  OCall [xsi].IUnkSource::IConnectionPointUnknown.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConnectionPoint.Init
; Purpose:    Initialize the ConnectionPoint object.
; Arguments:  Arg1: -> Owner object. It is replaced by IConnectionPointContainer.Insert, that has
;                   to be called to add this object to its container.
;             Arg2: -> Sink IID.
; Return:     Nothing.

Method ConnectionPoint.Init, uses xsi, pOwner:POINTER, pSinkIID:REFIID
  DbgText "ConnectionPoint.Init", "ConnectionPoint"
  SetObject xsi
  ACall xsi.Init, pOwner, NULL                          ;No aggregation

  inc [xsi].IUnkNoDelegate.dRefCount                    ;Increment RefCount to prevent premature
                                                        ;  destruction of this component!
  OCall [xsi].IUnkSource::IConnectionPointUnknown.Init, xsi
  lea xax, [xsi].IUnkSource
  mov [xsi].pIUnkOuter, xax                             ;All interfaces delegate to IUnkSource
  OCall [xsi].ConnectedInterfaces::DataCollection.Init, xsi, 1, 1, COL_MAX_CAPACITY
  m2m [xsi].pSinkIID, pSinkIID, xdx

  New IConnectionPoint                                  ;Create IConnectionPoint interface
  OCall [xsi].Interfaces::Collection.Insert, xax        ;Add it to the supported interfaces
  OCall xax::IConnectionPoint.Init, xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConnectionPoint.FireEvent
; Purpose:    Fire an Event for each active connection in this ConnectionPoint. It calls FireNow,
;             which has to be redefined to allow proper behaviour for each Sink Interface.
; Arguments:  Arg1: Parameter.
; Return:     Nothing.
; Notes:      - FireNow is called like an iterator: pSelf is a pointer to a CONNECTDATA structure and
;               NOT to the ConnectionPoint object. It is a copy that is valid until FireNow returns.
;             - Sinks can call Advise, Unadvise and FireEvent or release the source during the event.
;               A sink that was disconnected before its turn isn't called. A sink that is connected
;               during the event gets the next event.

Method ConnectionPoint.FireEvent, uses xbx xdi xsi, dParameter:DWORD
  local pCopy:POINTER, pFireNow:POINTER, xParameter:XWORD, dCount:DWORD, dKeepAlive:DWORD
  if TARGET_BITNESS eq 32
    local dStackPtr:DWORD
  endif

  DbgText "ConnectionPoint.FireEvent", "ConnectionPoint"
  SetObject xsi
  mov dKeepAlive, FALSE
  mov eax, [xsi].ConnectedInterfaces.dCount
  mov dCount, eax
  .if eax != 0
    imul eax, eax, sizeof(CONNECTDATA)
    mov pCopy, $MemAlloc(eax)
    .if xax != NULL
      ;Copy all connections
      mov xdi, pCopy
      mov xcx, [xsi].ConnectedInterfaces.pItems
      xor ebx, ebx
      .while ebx < dCount
        mov xax, [xcx + sizeof(POINTER)*xbx]            ;xax -> CONNECTDATA
        mrm [xdi].CONNECTDATA.dwCookie, [xax].CONNECTDATA.dwCookie, edx
        mrm [xdi].CONNECTDATA.pUnk, [xax].CONNECTDATA.pUnk, xdx
        add xdi, sizeof(CONNECTDATA)
        inc ebx
      .endw

      ;Keep the source and this object alive. A source that isn't used over COM has no references. It
      ;would be destroyed by the Release at the end.
      invoke ConnectionPoint_GetSource, xsi
      .if xax != NULL
        .if ([xax].$Obj(Component).IUnkNoDelegate.dRefCount != 0) || \
            ([xax].$Obj(Component).pIUnkOuter != NULL)
          ICall [xsi].pIUnkOuter::IUnknown.AddRef
          mov dKeepAlive, TRUE
        .endif
      .endif

      ;Keep all sinks alive
      mov xdi, pCopy
      xor ebx, ebx
      .while ebx < dCount
        ICall [xdi].CONNECTDATA.pUnk::IUnknown.AddRef
        add xdi, sizeof(CONNECTDATA)
        inc ebx
      .endw

      mov xax, $MethodAddr(xsi::ConnectionPoint.FireNow)
      mov pFireNow, xax
      mov eax, dParameter                               ;Zero extended in 64 bit
      mov xParameter, xax
      mov xdi, pCopy
      .while dCount != 0
        mov ebx, [xdi].CONNECTDATA.dwCookie
        OCall [xsi].ConnectedInterfaces::DataCollection.FirstThatNot, \
                                         offset ConnectionPoint_CheckCookie, xbx, NULL
        .if xax != NULL                                 ;Still connected
          mov xbx, pFireNow
          if TARGET_BITNESS eq 32
            mov dStackPtr, esp                          ;The redefined method may have fewer arguments
          endif
          invoke PColProc ptr xbx, xdi, xParameter, NULL
          if TARGET_BITNESS eq 32
            mov esp, dStackPtr
          endif
        .endif
        ICall [xdi].CONNECTDATA.pUnk::IUnknown.Release
        add xdi, sizeof(CONNECTDATA)
        dec dCount
      .endw
      MemFree pCopy

      .if dKeepAlive != FALSE
        ICall [xsi].pIUnkOuter::IUnknown.Release        ;Last step, it may destroy this object
      .endif
    .endif
  .endif
MethodEnd


; ==================================================================================================
;    IEnumConnections implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     IEnumConnections.Next
; Purpose:    Enumerate the next requested IConnectionPoint pointers, returning them along with the
;             actual number of enumerated elements in pFetched. The enumerator calls
;             IConnectionPoint.AddRef for each returned pointer, and the caller is responsible for
;             calling IConnectionPoint.Release through each pointer when they are no longer needed.
; Arguments:  Arg1: Number of IConnectionPoint values being requested.
;             Arg2: -> Buffer to hold the IConnectionPoint values.
;             Arg3: -> Number of elements actually supplied. Caller can pass in NULL if Arg1 is one.
; Return:     eax = HRESULT.

Method IEnumConnections.Next, uses xbx xdi xsi, dReqCount:DWORD, pBuffer:POINTER, pFetched:POINTER
  local dIndex:DWORD

  DbgText "IEnumConnections.Next", "IEnumConnections"
  SetObject xsi
  mov xdi, pBuffer
  .if pBuffer == NULL
    mov eax, E_POINTER                                  ;Error!
  .elseif (pFetched == NULL) && (dReqCount > 1)
    mov eax, E_POINTER                                  ;Error!
  .else
    mov xdi, pBuffer
    mov xcx, [xsi].pOwner                               ;xcx -> EnumConnections
    m2m dIndex, [xcx].$Obj(EnumConnections).dCurrentIndex, edx
    xor ebx, ebx                                        ;Reset counter
    .while ebx < dReqCount
      mov xdx, [xsi].pOwner                             ;xcx -> EnumConnections
      mov xax, [xdx].$Obj(EnumConnections).pConnections
      mov edx, dIndex
      .break .if edx >= [xax].$Obj(Collection).dCount   ;break if no more Connections
      OCall xax::Collection.ItemAt, edx
      inc dIndex
      inc ebx
      lea xcx, [xdi]
      invoke MemClone, xdi, xax, sizeof CONNECTDATA
      ICall [xdi].CONNECTDATA.pUnk::IUnknown.AddRef     ;The caller has to release it
      add xdi, sizeof CONNECTDATA
    .endw
    mov xcx, [xsi].pOwner                               ;xcx -> EnumConnections
    add [xcx].$Obj(EnumConnections).dCurrentIndex, ebx

    .if pFetched != NULL
      mov xdx, pFetched
      mov DWORD ptr [xdx], ebx
    .endif
    xor eax, eax                                        ;Return S_OK (0)
    cmp ebx, dReqCount
    setne al                                            ;Return S_FALSE (1) if different
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IEnumConnections.Skip
; Purpose:    Increment the internal counter.
; Arguments:  Arg1: Increment value.
; Return:     eax = HRESULT. S_FALSE if there were fewer elements left than requested.

Method IEnumConnections.Skip,, dIncrement:DWORD
  DbgText "IEnumConnections.Skip", "IEnumConnections"
  mov xax, pSelf
  mov xcx, [xax].$Obj(IEnumConnections).pOwner          ;xcx -> EnumConnections
  mov xax, [xcx].$Obj(EnumConnections).pConnections
  mov edx, [xax].$Obj(Collection).dCount
  sub edx, [xcx].$Obj(EnumConnections).dCurrentIndex    ;edx = remaining elements
  .if CARRY?
    xor edx, edx                                        ;Some of them were removed
  .endif
  xor eax, eax                                          ;Return S_OK (0)
  .if edx < dIncrement
    inc eax                                             ;Return S_FALSE (1), go to the end
  .else
    mov edx, dIncrement
  .endif
  add [xcx].$Obj(EnumConnections).dCurrentIndex, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IEnumConnections.Reset
; Purpose:    Reset the internal counter.
; Arguments:  None.
; Return:     eax = HRESULT.

Method IEnumConnections.Reset
  DbgText "IEnumConnections.Reset", "IEnumConnections"
  mov xax, pSelf
  mov xcx, [xax].$Obj(IEnumConnections).pOwner          ;xcx -> EnumConnections
  xor edx, edx
  mov [xcx].$Obj(EnumConnections).dCurrentIndex, edx    ;Reset
  xor eax, eax                                          ;Return S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IEnumConnections.Clone
; Purpose:    Make an exact duplicate of EnumConnections with all it's internal values.
; Arguments:  Arg1: -> IEnumConnections interface of the new object.
; Return:     eax = HRESULT.

Method IEnumConnections.Clone, uses xsi, pEnumInt:POINTER
  local pEnuCon:$ObjPtr(EnumConnections)

  DbgText "IEnumConnections.Clone", "IEnumConnections"
  .if pEnumInt == NULL
    mov eax, E_POINTER                                  ;Error!
  .else
    SetObject xsi
    mov pEnuCon, $New(EnumConnections)
    mov xdx, [xsi].pOwner                               ;xdx -> original EnumConnections
    OCall xax::EnumConnections.Init, [xdx].$Obj(EnumConnections).pOwner  ;-> ConnectionPoint
    mov xcx, [xsi].pOwner                               ;xcx -> original EnumConnections
    mov xax, pEnuCon
    m2m [xax].$Obj(EnumConnections).dCurrentIndex, \
        [xcx].$Obj(EnumConnections).dCurrentIndex, edx
    OCall xax::EnumConnections.GetInterface, offset IID_IEnumConnections, pEnumInt
  .endif
MethodEnd



; ==================================================================================================
;    EnumConnections implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     EnumConnections.Done
; Purpose:    Finalize the EnumConnections object.
; Arguments:  None.
; Return:     Nothing.

Method EnumConnections.Done, uses xbx xsi
  DbgText "EnumConnections.Done", "EnumConnections"
  SetObject xsi
  mov xbx, [xsi].pOwner                                 ;xbx -> ConnectionPoint
  ACall xsi.Done
  mov xax, [xbx].$Obj(ConnectionPoint).pIUnkOuter
  ICall xax::IUnknown.Release                           ;Last step, it may destroy the source
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EnumConnections.Init
; Purpose:    Initialize the EnumConnections object. It holds a reference to the ConnectionPoint and
;             to its source component, see IConnectionPointUnknown.
; Arguments:  Arg1: -> Owner ConnectionPoint object.
; Return:     Nothing.

Method EnumConnections.Init, uses xsi, pOwner:POINTER
  DbgText "EnumConnections.Init", "EnumConnections"
  SetObject xsi
  ACall xsi.Init, pOwner, NULL                          ;No aggregation
  mov xcx, pOwner                                       ;xcx -> ConnectionPoint
  lea xdx, [xcx].$Obj(ConnectionPoint).ConnectedInterfaces
  mov [xsi].pConnections, xdx
  ICall [xcx].$Obj(ConnectionPoint).pIUnkOuter::IUnknown.AddRef  ;Released in Done

  New IEnumConnections                                  ;Create IEnumConnections interface
  OCall [xsi].Interfaces::Collection.Insert, xax        ;Add it to the supported interfaces
  OCall xax::IEnumConnections.Init, xsi
MethodEnd

endif
