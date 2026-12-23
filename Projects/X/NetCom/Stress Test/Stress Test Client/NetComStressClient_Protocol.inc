; ==================================================================================================
; Title:      NetComStressClient_Protocol.inc
; Author:     G. Friedrich
; Version:    See NetComStressClient.asm
; Purpose:    NetCom Client Application.
; ==================================================================================================


DEFAULT_SERVER_LISTENING_PORT equ $htons(25773)

Object NetComStressClientProtocol,, NetComProtocol
  RedefineMethod  Init,               POINTER                       ;-> Owner
  RedefineMethod  OnClosed,           $ObjPtr(NetComConnection)     ;-> NetComConnection
  RedefineMethod  OnError,            $ObjPtr(NetComConnection), PIOJOB, DWORD

  DefineVariable  ClientLocalAddr,    NETCOMADDR, {AF_INETX, 0} ;Setup Server IP + Port
  DefineVariable  ServerRemoteAddr,   NETCOMADDR, {AF_INETX, DEFAULT_SERVER_LISTENING_PORT}
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; ==================================================================================================
;    NetComStressClientProtocol implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     NetComStressClientProtocol.Init
; Purpose:    Initializes this object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method NetComStressClientProtocol.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner                                ;Initializes the BlackList too
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NetComStressClientProtocol.OnClosed
; Purpose:    A client session has, for whatever reason, been terminated.
;             You can override this, perhaps to release extra per client/task resources.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method NetComStressClientProtocol.OnClosed, uses xbx xsi, pConnection:$ObjPtr(NetComConnection)
;  DbgHex pConnection, "NetComStressClientProtocol.OnClose", "&PROTOCOL_WND_NAME"
  SetObject xsi
  mov xbx, [xsi].pOwner
  ;If the dialog still owns this connection, it was closed by the library (e.g. inactivity
  ;timeout). Claim it and tell the sender to stop. Do not wait for it here: it may wait for the
  ;CritSect of this connection, which this worker holds. It uses the connection only while it is
  ;acquired (NetComEngine.AcquireConnection), so the supervisor can free it at any time.
  mov xax, pConnection
  xor ecx, ecx
  lock cmpxchg [xbx].$Obj(NetComStressClient).SndDlg.pConnection, xcx
  .if ZERO?
    BitSet [xbx].$Obj(NetComStressClient).SndDlg.dFlags, SDF_STOP
  .endif
  mov xax, [xbx].$Obj(NetComStressClient).SndDlg.hWnd
  .if xax != 0
    invoke PostMessage, xax, WM_COMMAND, IDC_CTLS_ENABLE, TRUE
  .endif
  ACall xsi.OnClosed, pConnection
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NetComStressClientProtocol.OnError
; Purpose:    Error notification handler.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: -> IOSockJob.
;             Arg3: Error code.
; Return:     eax = Command (PROT_CMD_XXXX).

Method NetComStressClientProtocol.OnError, uses xbx xsi, pConnection:$ObjPtr(NetComConnection), \
                                                         pIOSockJob:PIOJOB, dError:DWORD
;  DbgHex pConnection, "NetComStressClientProtocol.OnError", "&PROTOCOL_WND_NAME"
  SetObject xsi
  mov xbx, [xsi].pOwner
  ;After a user Disconnect, pConnection is NULL, but the cancelled IOJobs still report errors
  .if [xbx].$Obj(NetComStressClient).SndDlg.pConnection != NULL
    .ifBitClr [xbx].$Obj(NetComStressClient).SndDlg.dFlags, SDF_ERROR
      BitSet [xbx].$Obj(NetComStressClient).SndDlg.dFlags, SDF_STOP or SDF_ERROR
      ;The dialog thread stops the sender and closes the connection. Waiting for the sender
      ;here would block this worker thread while it holds the connection lock.
      mov xax, [xbx].$Obj(NetComStressClient).SndDlg.hWnd
      .if xax != 0
        invoke PostMessage, xax, WM_COMMAND, IDC_BTN_DISCONNECT, 0
      .endif
    .endif
  .endif
  ;ACall xsi.OnError, pConnection, pIOSockJob, dError
  mov eax, PROT_CMD_DESTROY                             ;Abort the failed connection
MethodEnd

endif