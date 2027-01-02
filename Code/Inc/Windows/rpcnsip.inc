;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\rpcnsip.h
;             Created on (UTC) 21/06/2021 18:00:30
;             Last modified on (UTC) 21/06/2021 18:00:30

include winapifamily.inc
ifndef __RPCNSIP_H__
  __RPCNSIP_H__ equ <>
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    RPC_IMPORT_CONTEXT_P struct @Align
      LookupContext RPC_NS_HANDLE ?
      ProposedHandle RPC_BINDING_HANDLE ?
      Bindings POINTER ?
    RPC_IMPORT_CONTEXT_P ends
    PRPC_IMPORT_CONTEXT_P typedef ptr RPC_IMPORT_CONTEXT_P
    @DefProto DllImport, I_RpcNsGetBuffer, WIN_STD_CALL_CONV,, <:PRPC_MESSAGE>, 4
    @DefProto DllImport, I_RpcNsSendReceive, WIN_STD_CALL_CONV,, <:PRPC_MESSAGE, :ptr RPC_BINDING_HANDLE>, 8
    @DefProto DllImport, I_RpcNsRaiseException, WIN_STD_CALL_CONV,, <:PRPC_MESSAGE, :RPC_STATUS>, 8
    @DefProto DllImport, I_RpcReBindBuffer, WIN_STD_CALL_CONV,, <:PRPC_MESSAGE>, 4
    @DefProto DllImport, I_NsServerBindSearch, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, I_NsClientBindSearch, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, I_NsClientBindDone, WIN_STD_CALL_CONV,, <>, 0
  endif
  ;[...]
endif
