;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:52:12
;(C) G. Friedrich April 2024
;Source file: z:\fx\gen2\header\10.0.22000.0\um\objidlbase.h
;             Created on (UTC) 01/01/2027 20:33:07
;             Last modified on (UTC) 01/01/2027 20:33:07

ifndef __REQUIRED_RPCNDR_H_VERSION__
  ifndef __REQUIRED_RPCNDR_H_VERSION__
  __REQUIRED_RPCNDR_H_VERSION__ equ 500
  endif
endif
ifndef __REQUIRED_RPCSAL_H_VERSION__
  ifndef __REQUIRED_RPCSAL_H_VERSION__
  __REQUIRED_RPCSAL_H_VERSION__ equ 100
  endif
endif
include rpc.inc
include rpcndr.inc
ifndef __RPCNDR_H_VERSION__
  .err <this stub requires an updated version of < rpcndr.h >>
endif
ifndef COM_NO_WINDOWS_H
  include windows.inc
  include ole2.inc
endif
ifndef __objidlbase_h__
  __objidlbase_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IMarshal_FWD_DEFINED__
    __IMarshal_FWD_DEFINED__ equ <>
  endif
  ifndef __INoMarshal_FWD_DEFINED__
    __INoMarshal_FWD_DEFINED__ equ <>
  endif
  ifndef __IAgileObject_FWD_DEFINED__
    __IAgileObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IActivationFilter_FWD_DEFINED__
    __IActivationFilter_FWD_DEFINED__ equ <>
  endif
  ifndef __IMarshal2_FWD_DEFINED__
    __IMarshal2_FWD_DEFINED__ equ <>
  endif
  ifndef __IMalloc_FWD_DEFINED__
    __IMalloc_FWD_DEFINED__ equ <>
  endif
  ifndef __IStdMarshalInfo_FWD_DEFINED__
    __IStdMarshalInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IExternalConnection_FWD_DEFINED__
    __IExternalConnection_FWD_DEFINED__ equ <>
  endif
  ifndef __IMultiQI_FWD_DEFINED__
    __IMultiQI_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIMultiQI_FWD_DEFINED__
    __AsyncIMultiQI_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternalUnknown_FWD_DEFINED__
    __IInternalUnknown_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumUnknown_FWD_DEFINED__
    __IEnumUnknown_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumString_FWD_DEFINED__
    __IEnumString_FWD_DEFINED__ equ <>
  endif
  ifndef __ISequentialStream_FWD_DEFINED__
    __ISequentialStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IStream_FWD_DEFINED__
    __IStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcChannelBuffer_FWD_DEFINED__
    __IRpcChannelBuffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcChannelBuffer2_FWD_DEFINED__
    __IRpcChannelBuffer2_FWD_DEFINED__ equ <>
  endif
  ifndef __IAsyncRpcChannelBuffer_FWD_DEFINED__
    __IAsyncRpcChannelBuffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcChannelBuffer3_FWD_DEFINED__
    __IRpcChannelBuffer3_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcSyntaxNegotiate_FWD_DEFINED__
    __IRpcSyntaxNegotiate_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcProxyBuffer_FWD_DEFINED__
    __IRpcProxyBuffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcStubBuffer_FWD_DEFINED__
    __IRpcStubBuffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IPSFactoryBuffer_FWD_DEFINED__
    __IPSFactoryBuffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IChannelHook_FWD_DEFINED__
    __IChannelHook_FWD_DEFINED__ equ <>
  endif
  ifndef __IClientSecurity_FWD_DEFINED__
    __IClientSecurity_FWD_DEFINED__ equ <>
  endif
  ifndef __IServerSecurity_FWD_DEFINED__
    __IServerSecurity_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcOptions_FWD_DEFINED__
    __IRpcOptions_FWD_DEFINED__ equ <>
  endif
  ifndef __IGlobalOptions_FWD_DEFINED__
    __IGlobalOptions_FWD_DEFINED__ equ <>
  endif
  ifndef __ISurrogate_FWD_DEFINED__
    __ISurrogate_FWD_DEFINED__ equ <>
  endif
  ifndef __IGlobalInterfaceTable_FWD_DEFINED__
    __IGlobalInterfaceTable_FWD_DEFINED__ equ <>
  endif
  ifndef __ISynchronize_FWD_DEFINED__
    __ISynchronize_FWD_DEFINED__ equ <>
  endif
  ifndef __ISynchronizeHandle_FWD_DEFINED__
    __ISynchronizeHandle_FWD_DEFINED__ equ <>
  endif
  ifndef __ISynchronizeEvent_FWD_DEFINED__
    __ISynchronizeEvent_FWD_DEFINED__ equ <>
  endif
  ifndef __ISynchronizeContainer_FWD_DEFINED__
    __ISynchronizeContainer_FWD_DEFINED__ equ <>
  endif
  ifndef __ISynchronizeMutex_FWD_DEFINED__
    __ISynchronizeMutex_FWD_DEFINED__ equ <>
  endif
  ifndef __ICancelMethodCalls_FWD_DEFINED__
    __ICancelMethodCalls_FWD_DEFINED__ equ <>
  endif
  ifndef __IAsyncManager_FWD_DEFINED__
    __IAsyncManager_FWD_DEFINED__ equ <>
  endif
  ifndef __ICallFactory_FWD_DEFINED__
    __ICallFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IRpcHelper_FWD_DEFINED__
    __IRpcHelper_FWD_DEFINED__ equ <>
  endif
  ifndef __IReleaseMarshalBuffers_FWD_DEFINED__
    __IReleaseMarshalBuffers_FWD_DEFINED__ equ <>
  endif
  ifndef __IWaitMultiple_FWD_DEFINED__
    __IWaitMultiple_FWD_DEFINED__ equ <>
  endif
  ifndef __IAddrTrackingControl_FWD_DEFINED__
    __IAddrTrackingControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IAddrExclusionControl_FWD_DEFINED__
    __IAddrExclusionControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IPipeByte_FWD_DEFINED__
    __IPipeByte_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIPipeByte_FWD_DEFINED__
    __AsyncIPipeByte_FWD_DEFINED__ equ <>
  endif
  ifndef __IPipeLong_FWD_DEFINED__
    __IPipeLong_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIPipeLong_FWD_DEFINED__
    __AsyncIPipeLong_FWD_DEFINED__ equ <>
  endif
  ifndef __IPipeDouble_FWD_DEFINED__
    __IPipeDouble_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIPipeDouble_FWD_DEFINED__
    __AsyncIPipeDouble_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumContextProps_FWD_DEFINED__
    __IEnumContextProps_FWD_DEFINED__ equ <>
  endif
  ifndef __IContext_FWD_DEFINED__
    __IContext_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjContext_FWD_DEFINED__
    __IObjContext_FWD_DEFINED__ equ <>
  endif
  ifndef __IComThreadingInfo_FWD_DEFINED__
    __IComThreadingInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IProcessInitControl_FWD_DEFINED__
    __IProcessInitControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IFastRundown_FWD_DEFINED__
    __IFastRundown_FWD_DEFINED__ equ <>
  endif
  ifndef __IMarshalingStream_FWD_DEFINED__
    __IMarshalingStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IAgileReference_FWD_DEFINED__
    __IAgileReference_FWD_DEFINED__ equ <>
  endif
  ifndef __IMachineGlobalObjectTable_FWD_DEFINED__
    __IMachineGlobalObjectTable_FWD_DEFINED__ equ <>
  endif
  include unknwnbase.inc
  ;[...]
  include winapifamily.inc
  if (NTDDI_VERSION ge NTDDI_VISTA and  not Defined(_WIN32_WINNT))
    ifndef _WIN32_WINNT
    _WIN32_WINNT equ 0600h
    endif
  endif
  if (NTDDI_VERSION ge NTDDI_WS03 and  not Defined(_WIN32_WINNT))
    ifndef _WIN32_WINNT
    _WIN32_WINNT equ 0502h
    endif
  endif
  if (NTDDI_VERSION ge NTDDI_WINXP and  not Defined(_WIN32_WINNT))
    ifndef _WIN32_WINNT
    _WIN32_WINNT equ 0501h
    endif
  endif
  if (NTDDI_VERSION ge NTDDI_WIN2K and  not Defined(_WIN32_WINNT))
    ifndef _WIN32_WINNT
    _WIN32_WINNT equ 0500h
    endif
  endif
  ifndef _MSC_EXTENSIONS
  endif
  include limits.inc ;limits.h (Header Mapping)
  ifndef _OBJIDLBASE_
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      COSERVERINFO struct @Align
        dwReserved1 DWORD ?
        pwszName LPWSTR ?
        pAuthInfo POINTER ?
        dwReserved2 DWORD ?
      COSERVERINFO ends
      _COSERVERINFO typedef COSERVERINFO
      externdef __MIDL_itf_objidlbase_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMarshal_INTERFACE_DEFINED__
        __IMarshal_INTERFACE_DEFINED__ equ <>
        LPMARSHAL typedef ptr IMarshal
        externdef IID_IMarshal:IID
        ;[...]
        COM_INTERFACE_BEG IMarshal, IUnknown, <00000003-0000-0000-C000-000000000046>
          COM_MTD_STD GetUnmarshalClass, REFIID, ptr, DWORD, ptr, DWORD, ptr CLSID
          COM_MTD_STD GetMarshalSizeMax, REFIID, ptr, DWORD, ptr, DWORD, ptr DWORD
          COM_MTD_STD MarshalInterface, ptr IStream, REFIID, ptr, DWORD, ptr, DWORD
          COM_MTD_STD UnmarshalInterface, ptr IStream, REFIID, ptr ptr
          COM_MTD_STD ReleaseMarshalData, ptr IStream
          COM_MTD_STD DisconnectObject, DWORD
        COM_INTERFACE_END
      endif
      ifndef __INoMarshal_INTERFACE_DEFINED__
        __INoMarshal_INTERFACE_DEFINED__ equ <>
        externdef IID_INoMarshal:IID
        ;[...]
        COM_INTERFACE_BEG INoMarshal, IUnknown, <ecc8691b-c1db-4dc0-855e-65f6c551af49>
        COM_INTERFACE_END
      endif
      ifndef __IAgileObject_INTERFACE_DEFINED__
        __IAgileObject_INTERFACE_DEFINED__ equ <>
        externdef IID_IAgileObject:IID
        ;[...]
        COM_INTERFACE_BEG IAgileObject, IUnknown, <94ea2b94-e9cc-49e0-c0ff-ee64ca8f5b90>
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActivationFilter_INTERFACE_DEFINED__
        __IActivationFilter_INTERFACE_DEFINED__ equ <>
        ACTIVATIONTYPE typedef SDWORD
        ACTIVATIONTYPE_UNCATEGORIZED equ 0
        ACTIVATIONTYPE_FROM_MONIKER equ 1h
        ACTIVATIONTYPE_FROM_DATA equ 2h
        ACTIVATIONTYPE_FROM_STORAGE equ 4h
        ACTIVATIONTYPE_FROM_STREAM equ 8h
        ACTIVATIONTYPE_FROM_FILE equ 10h
        tagACTIVATIONTYPE typedef ACTIVATIONTYPE

        externdef IID_IActivationFilter:IID
        ;[...]
        COM_INTERFACE_BEG IActivationFilter, IUnknown, <00000017-0000-0000-C000-000000000046>
          COM_MTD_STD HandleActivation, DWORD, REFCLSID, ptr CLSID
        COM_INTERFACE_END
      endif
      ifndef __IMarshal2_INTERFACE_DEFINED__
        __IMarshal2_INTERFACE_DEFINED__ equ <>
        LPMARSHAL2 typedef ptr IMarshal2
        externdef IID_IMarshal2:IID
        ;[...]
        COM_INTERFACE_BEG IMarshal2, IMarshal, <000001cf-0000-0000-C000-000000000046>
        COM_INTERFACE_END
      endif
      ifndef __IMalloc_INTERFACE_DEFINED__
        __IMalloc_INTERFACE_DEFINED__ equ <>
        LPMALLOC typedef ptr IMalloc
        externdef IID_IMalloc:IID
        ;[...]
        COM_INTERFACE_BEG IMalloc, IUnknown, <00000002-0000-0000-C000-000000000046>
          COM_MTD_STD Alloc, SIZE_T
          COM_MTD_STD Realloc, ptr, SIZE_T
          COM_MTD_STD Free, ptr
          COM_MTD_STD GetSize, ptr
          COM_MTD_STD DidAlloc, ptr
          COM_MTD_STD HeapMinimize
        COM_INTERFACE_END
      endif
      ifndef __IStdMarshalInfo_INTERFACE_DEFINED__
        __IStdMarshalInfo_INTERFACE_DEFINED__ equ <>
        LPSTDMARSHALINFO typedef ptr IStdMarshalInfo
        externdef IID_IStdMarshalInfo:IID
        ;[...]
        COM_INTERFACE_BEG IStdMarshalInfo, IUnknown, <00000018-0000-0000-C000-000000000046>
          COM_MTD_STD GetClassForHandler, DWORD, ptr, ptr CLSID
        COM_INTERFACE_END
      endif
      ifndef __IExternalConnection_INTERFACE_DEFINED__
        __IExternalConnection_INTERFACE_DEFINED__ equ <>
        LPEXTERNALCONNECTION typedef ptr IExternalConnection
        EXTCONN typedef SDWORD
        EXTCONN_STRONG equ 1h
        EXTCONN_WEAK equ 2h
        EXTCONN_CALLABLE equ 4h
        tagEXTCONN typedef EXTCONN

        externdef IID_IExternalConnection:IID
        ;[...]
        COM_INTERFACE_BEG IExternalConnection, IUnknown, <00000019-0000-0000-C000-000000000046>
          COM_MTD_STD AddConnection, DWORD, DWORD
          COM_MTD_STD ReleaseConnection, DWORD, DWORD, BOOL
        COM_INTERFACE_END
      endif
      LPMULTIQI typedef ptr IMultiQI
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      MULTI_QI struct @Align
        pIID POINTER ?
        pItf POINTER ?
        hr HRESULT ?
      MULTI_QI ends
      tagMULTI_QI typedef MULTI_QI
      externdef __MIDL_itf_objidlbase_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMultiQI_INTERFACE_DEFINED__
        __IMultiQI_INTERFACE_DEFINED__ equ <>
        externdef IID_IMultiQI:IID
        ;[...]
        COM_INTERFACE_BEG IMultiQI, IUnknown, <00000020-0000-0000-C000-000000000046>
          COM_MTD_STD QueryMultipleInterfaces, ULONG, ptr MULTI_QI
        COM_INTERFACE_END
      endif
      ifndef __AsyncIMultiQI_INTERFACE_DEFINED__
        __AsyncIMultiQI_INTERFACE_DEFINED__ equ <>
        externdef IID_AsyncIMultiQI:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIMultiQI, IUnknown, <000e0020-0000-0000-C000-000000000046>
          COM_MTD_STD Begin_QueryMultipleInterfaces, ULONG, ptr MULTI_QI
          COM_MTD_STD Finish_QueryMultipleInterfaces, ptr MULTI_QI
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternalUnknown_INTERFACE_DEFINED__
        __IInternalUnknown_INTERFACE_DEFINED__ equ <>
        externdef IID_IInternalUnknown:IID
        ;[...]
        COM_INTERFACE_BEG IInternalUnknown, IUnknown, <00000021-0000-0000-C000-000000000046>
          COM_MTD_STD QueryInternalInterface, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumUnknown_INTERFACE_DEFINED__
        __IEnumUnknown_INTERFACE_DEFINED__ equ <>
        LPENUMUNKNOWN typedef ptr IEnumUnknown
        externdef IID_IEnumUnknown:IID
        ;[...]
        COM_INTERFACE_BEG IEnumUnknown, IUnknown, <00000100-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr ptr IUnknown, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumUnknown
        COM_INTERFACE_END
        @ProtoOnce IEnumUnknown_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumUnknown, :ULONG, :ptr ptr IUnknown, :ptr ULONG>
        @ProtoOnce IEnumUnknown_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IEnumString_INTERFACE_DEFINED__
        __IEnumString_INTERFACE_DEFINED__ equ <>
        LPENUMSTRING typedef ptr IEnumString
        externdef IID_IEnumString:IID
        ;[...]
        COM_INTERFACE_BEG IEnumString, IUnknown, <00000101-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr LPOLESTR, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumString
        COM_INTERFACE_END
        @ProtoOnce IEnumString_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumString, :ULONG, :ptr LPOLESTR, :ptr ULONG>
        @ProtoOnce IEnumString_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __ISequentialStream_INTERFACE_DEFINED__
        __ISequentialStream_INTERFACE_DEFINED__ equ <>
        externdef IID_ISequentialStream:IID
        ;[...]
        COM_INTERFACE_BEG ISequentialStream, IUnknown, <0c733a30-2a1c-11ce-ade5-00aa0044773d>
          COM_MTD_STD Read, ptr, ULONG, ptr ULONG
          COM_MTD_STD Write, ptr, ULONG, ptr ULONG
        COM_INTERFACE_END
        @ProtoOnce ISequentialStream_RemoteRead_Proxy, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr byte, :ULONG, :ptr ULONG>
        @ProtoOnce ISequentialStream_RemoteRead_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        @ProtoOnce ISequentialStream_RemoteWrite_Proxy, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr byte, :ULONG, :ptr ULONG>
        @ProtoOnce ISequentialStream_RemoteWrite_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IStream_INTERFACE_DEFINED__
        __IStream_INTERFACE_DEFINED__ equ <>
        LPSTREAM typedef ptr IStream
        STATSTG struct @Align
          pwcsName LPOLESTR ?
          type_ DWORD ?
          cbSize ULARGE_INTEGER <>
          mtime FILETIME <>
          ctime FILETIME <>
          atime FILETIME <>
          grfMode DWORD ?
          grfLocksSupported DWORD ?
          clsid CLSID <>
          grfStateBits DWORD ?
          reserved DWORD ?
        STATSTG ends
        tagSTATSTG typedef STATSTG
        STGTY typedef SDWORD
        STGTY_STORAGE equ 1
        STGTY_STREAM equ 2
        STGTY_LOCKBYTES equ 3
        STGTY_PROPERTY equ 4
        tagSTGTY typedef STGTY

        STREAM_SEEK typedef SDWORD
        STREAM_SEEK_SET equ 0
        STREAM_SEEK_CUR equ 1
        STREAM_SEEK_END equ 2
        tagSTREAM_SEEK typedef STREAM_SEEK

        LOCKTYPE typedef SDWORD
        LOCK_WRITE equ 1
        LOCK_EXCLUSIVE equ 2
        LOCK_ONLYONCE equ 4
        tagLOCKTYPE typedef LOCKTYPE

        externdef IID_IStream:IID
        ;[...]
        COM_INTERFACE_BEG IStream, ISequentialStream, <0000000c-0000-0000-C000-000000000046>
          COM_MTD_STD Seek, LARGE_INTEGER, DWORD, ptr ULARGE_INTEGER
          COM_MTD_STD SetSize, ULARGE_INTEGER
          COM_MTD_STD CopyTo, ptr IStream, ULARGE_INTEGER, ptr ULARGE_INTEGER, ptr ULARGE_INTEGER
          COM_MTD_STD Commit, DWORD
          COM_MTD_STD Revert
          COM_MTD_STD LockRegion, ULARGE_INTEGER, ULARGE_INTEGER, DWORD
          COM_MTD_STD UnlockRegion, ULARGE_INTEGER, ULARGE_INTEGER, DWORD
          COM_MTD_STD Stat, ptr STATSTG, DWORD
          COM_MTD_STD Clone, ptr ptr IStream
        COM_INTERFACE_END
        @ProtoOnce IStream_RemoteSeek_Proxy, <WIN_STD_CALL_CONV :ptr IStream, :LARGE_INTEGER, :DWORD, :ptr ULARGE_INTEGER>
        @ProtoOnce IStream_RemoteSeek_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        @ProtoOnce IStream_RemoteCopyTo_Proxy, <WIN_STD_CALL_CONV :ptr IStream, :ptr IStream, :ULARGE_INTEGER, :ptr ULARGE_INTEGER, :ptr ULARGE_INTEGER>
        @ProtoOnce IStream_RemoteCopyTo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IRpcChannelBuffer_INTERFACE_DEFINED__
        __IRpcChannelBuffer_INTERFACE_DEFINED__ equ <>
        RPCOLEDATAREP typedef ULONG
        RPCOLEMESSAGE struct @Align
          reserved1 POINTER ?
          dataRepresentation RPCOLEDATAREP ?
          Buffer POINTER ?
          cbBuffer ULONG ?
          iMethod ULONG ?
          reserved2 POINTER 5 dup (?)
          rpcFlags ULONG ?
        RPCOLEMESSAGE ends
        tagRPCOLEMESSAGE typedef RPCOLEMESSAGE
        PRPCOLEMESSAGE typedef ptr RPCOLEMESSAGE
        externdef IID_IRpcChannelBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IRpcChannelBuffer, IUnknown, <D5F56B60-593B-101A-B569-08002B2DBF7A>
          COM_MTD_STD GetBuffer, ptr RPCOLEMESSAGE, REFIID
          COM_MTD_STD SendReceive, ptr RPCOLEMESSAGE, ptr ULONG
          COM_MTD_STD FreeBuffer, ptr RPCOLEMESSAGE
          COM_MTD_STD GetDestCtx, ptr DWORD, ptr ptr
          COM_MTD_STD IsConnected
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IRpcChannelBuffer2_INTERFACE_DEFINED__
        __IRpcChannelBuffer2_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcChannelBuffer2:IID
        ;[...]
        COM_INTERFACE_BEG IRpcChannelBuffer2, IRpcChannelBuffer, <594f31d0-7f19-11d0-b194-00a0c90dc8bf>
          COM_MTD_STD GetProtocolVersion, ptr DWORD
        COM_INTERFACE_END
      endif
      ifndef __IAsyncRpcChannelBuffer_INTERFACE_DEFINED__
        __IAsyncRpcChannelBuffer_INTERFACE_DEFINED__ equ <>
        externdef IID_IAsyncRpcChannelBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IAsyncRpcChannelBuffer, IRpcChannelBuffer2, <a5029fb6-3c34-11d1-9c99-00c04fb998aa>
          COM_MTD_STD Send, ptr RPCOLEMESSAGE, ptr ISynchronize, ptr ULONG
          COM_MTD_STD Receive, ptr RPCOLEMESSAGE, ptr ULONG
          COM_MTD_STD GetDestCtxEx, ptr RPCOLEMESSAGE, ptr DWORD, ptr ptr
        COM_INTERFACE_END
      endif
      ifndef __IRpcChannelBuffer3_INTERFACE_DEFINED__
        __IRpcChannelBuffer3_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcChannelBuffer3:IID
        ;[...]
        COM_INTERFACE_BEG IRpcChannelBuffer3, IRpcChannelBuffer2, <25B15600-0115-11d0-BF0D-00AA00B8DFD2>
          COM_MTD_STD Send, ptr RPCOLEMESSAGE, ptr ULONG
          COM_MTD_STD Receive, ptr RPCOLEMESSAGE, ULONG, ptr ULONG
          COM_MTD_STD Cancel, ptr RPCOLEMESSAGE
          COM_MTD_STD GetCallContext, ptr RPCOLEMESSAGE, REFIID, ptr ptr
          COM_MTD_STD GetDestCtxEx, ptr RPCOLEMESSAGE, ptr DWORD, ptr ptr
          COM_MTD_STD GetState, ptr RPCOLEMESSAGE, ptr DWORD
          COM_MTD_STD RegisterAsync, ptr RPCOLEMESSAGE, ptr IAsyncManager
        COM_INTERFACE_END
      endif
      ifndef __IRpcSyntaxNegotiate_INTERFACE_DEFINED__
        __IRpcSyntaxNegotiate_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcSyntaxNegotiate:IID
        ;[...]
        COM_INTERFACE_BEG IRpcSyntaxNegotiate, IUnknown, <58a08519-24c8-4935-b482-3fd823333a4f>
          COM_MTD_STD NegotiateSyntax, ptr RPCOLEMESSAGE
        COM_INTERFACE_END
      endif
      ifndef __IRpcProxyBuffer_INTERFACE_DEFINED__
        __IRpcProxyBuffer_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcProxyBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IRpcProxyBuffer, IUnknown, <D5F56A34-593B-101A-B569-08002B2DBF7A>
          COM_MTD_STD Connect, ptr IRpcChannelBuffer
          COM_MTD_STD Disconnect
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IRpcStubBuffer_INTERFACE_DEFINED__
        __IRpcStubBuffer_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcStubBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IRpcStubBuffer, IUnknown, <D5F56AFC-593B-101A-B569-08002B2DBF7A>
          COM_MTD_STD Connect, ptr IUnknown
          COM_MTD_STD Disconnect
          COM_MTD_STD Invoke, ptr RPCOLEMESSAGE, ptr IRpcChannelBuffer
          COM_MTD_STD IsIIDSupported, REFIID
          COM_MTD_STD CountRefs
          COM_MTD_STD DebugServerQueryInterface, ptr ptr
          COM_MTD_STD DebugServerRelease, ptr
        COM_INTERFACE_END
      endif
      ifndef __IPSFactoryBuffer_INTERFACE_DEFINED__
        __IPSFactoryBuffer_INTERFACE_DEFINED__ equ <>
        externdef IID_IPSFactoryBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IPSFactoryBuffer, IUnknown, <D5F569D0-593B-101A-B569-08002B2DBF7A>
          COM_MTD_STD CreateProxy, ptr IUnknown, REFIID, ptr ptr IRpcProxyBuffer, ptr ptr
          COM_MTD_STD CreateStub, REFIID, ptr IUnknown, ptr ptr IRpcStubBuffer
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      if (_WIN32_WINNT ge 0400h) or Defined(_WIN32_DCOM)
        SChannelHookCallInfo struct @Align
          iid IID <>
          cbSize DWORD ?
          uCausality GUID <>
          dwServerPid DWORD ?
          iMethod DWORD ?
          pObject POINTER ?
        SChannelHookCallInfo ends
        externdef __MIDL_itf_objidlbase_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IChannelHook_INTERFACE_DEFINED__
          __IChannelHook_INTERFACE_DEFINED__ equ <>
          externdef IID_IChannelHook:IID
          ;[...]
          COM_INTERFACE_BEG IChannelHook, IUnknown, <1008c4a0-7613-11cf-9af1-0020af6e72f4>
            COM_MTD_STD ClientGetSize, REFGUID, REFIID, ptr ULONG
            COM_MTD_STD ClientFillBuffer, REFGUID, REFIID, ptr ULONG, ptr
            COM_MTD_STD ClientNotify, REFGUID, REFIID, ULONG, ptr, DWORD, HRESULT
            COM_MTD_STD ServerNotify, REFGUID, REFIID, ULONG, ptr, DWORD
            COM_MTD_STD ServerGetSize, REFGUID, REFIID, HRESULT, ptr ULONG
            COM_MTD_STD ServerFillBuffer, REFGUID, REFIID, ptr ULONG, ptr, HRESULT
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_WINNT ge 0400h) or Defined(_WIN32_DCOM)
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
        externdef __MIDL_itf_objidlbase_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IClientSecurity_INTERFACE_DEFINED__
          __IClientSecurity_INTERFACE_DEFINED__ equ <>
          SOLE_AUTHENTICATION_SERVICE struct @Align
            dwAuthnSvc DWORD ?
            dwAuthzSvc DWORD ?
            pPrincipalName POINTER ?
            hr HRESULT ?
          SOLE_AUTHENTICATION_SERVICE ends
          tagSOLE_AUTHENTICATION_SERVICE typedef SOLE_AUTHENTICATION_SERVICE
          PSOLE_AUTHENTICATION_SERVICE typedef ptr SOLE_AUTHENTICATION_SERVICE
          EOLE_AUTHENTICATION_CAPABILITIES typedef SDWORD
          EOAC_NONE equ 0
          EOAC_MUTUAL_AUTH equ 1h
          EOAC_STATIC_CLOAKING equ 20h
          EOAC_DYNAMIC_CLOAKING equ 40h
          EOAC_ANY_AUTHORITY equ 80h
          EOAC_MAKE_FULLSIC equ 100h
          EOAC_DEFAULT equ 800h
          EOAC_SECURE_REFS equ 2h
          EOAC_ACCESS_CONTROL equ 4h
          EOAC_APPID equ 8h
          EOAC_DYNAMIC equ 10h
          EOAC_REQUIRE_FULLSIC equ 200h
          EOAC_AUTO_IMPERSONATE equ 400h
          EOAC_DISABLE_AAA equ 1000h
          EOAC_NO_CUSTOM_MARSHAL equ 2000h
          EOAC_RESERVED1 equ 4000h
          tagEOLE_AUTHENTICATION_CAPABILITIES typedef EOLE_AUTHENTICATION_CAPABILITIES

          COLE_DEFAULT_PRINCIPAL equ (- 1)
          COLE_DEFAULT_AUTHINFO equ (- 1)
          SOLE_AUTHENTICATION_INFO struct @Align
            dwAuthnSvc DWORD ?
            dwAuthzSvc DWORD ?
            pAuthInfo POINTER ?
          SOLE_AUTHENTICATION_INFO ends
          tagSOLE_AUTHENTICATION_INFO typedef SOLE_AUTHENTICATION_INFO
          PSOLE_AUTHENTICATION_INFO typedef ptr SOLE_AUTHENTICATION_INFO
          SOLE_AUTHENTICATION_LIST struct @Align
            cAuthInfo DWORD ?
            aAuthInfo POINTER ?
          SOLE_AUTHENTICATION_LIST ends
          tagSOLE_AUTHENTICATION_LIST typedef SOLE_AUTHENTICATION_LIST
          PSOLE_AUTHENTICATION_LIST typedef ptr SOLE_AUTHENTICATION_LIST
          externdef IID_IClientSecurity:IID
          ;[...]
          COM_INTERFACE_BEG IClientSecurity, IUnknown, <0000013D-0000-0000-C000-000000000046>
            COM_MTD_STD QueryBlanket, ptr IUnknown, ptr DWORD, ptr DWORD, ptr ptr OLECHAR, ptr DWORD, ptr DWORD, ptr ptr, ptr DWORD
            COM_MTD_STD SetBlanket, ptr IUnknown, DWORD, DWORD, ptr OLECHAR, DWORD, DWORD, ptr, DWORD
            COM_MTD_STD CopyProxy, ptr IUnknown, ptr ptr IUnknown
          COM_INTERFACE_END
        endif
      endif
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
        externdef __MIDL_itf_objidlbase_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IServerSecurity_INTERFACE_DEFINED__
          __IServerSecurity_INTERFACE_DEFINED__ equ <>
          externdef IID_IServerSecurity:IID
          ;[...]
          COM_INTERFACE_BEG IServerSecurity, IUnknown, <0000013E-0000-0000-C000-000000000046>
            COM_MTD_STD QueryBlanket, ptr DWORD, ptr DWORD, ptr ptr OLECHAR, ptr DWORD, ptr DWORD, ptr ptr, ptr DWORD
            COM_MTD_STD ImpersonateClient
            COM_MTD_STD RevertToSelf
            COM_MTD_STD IsImpersonating
          COM_INTERFACE_END
        endif
        RPCOPT_PROPERTIES typedef SDWORD
        COMBND_RPCTIMEOUT equ 1h
        COMBND_SERVER_LOCALITY equ 2h
        COMBND_RESERVED1 equ 4h
        COMBND_RESERVED2 equ 5h
        COMBND_RESERVED3 equ 8h
        COMBND_RESERVED4 equ 10h
        tagRPCOPT_PROPERTIES typedef RPCOPT_PROPERTIES

        RPCOPT_SERVER_LOCALITY_VALUES typedef SDWORD
        SERVER_LOCALITY_PROCESS_LOCAL equ 0
        SERVER_LOCALITY_MACHINE_LOCAL equ 1
        SERVER_LOCALITY_REMOTE equ 2
        tagRPCOPT_SERVER_LOCALITY_VALUES typedef RPCOPT_SERVER_LOCALITY_VALUES

        externdef __MIDL_itf_objidlbase_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IRpcOptions_INTERFACE_DEFINED__
          __IRpcOptions_INTERFACE_DEFINED__ equ <>
          externdef IID_IRpcOptions:IID
          ;[...]
          COM_INTERFACE_BEG IRpcOptions, IUnknown, <00000144-0000-0000-C000-000000000046>
            COM_MTD_STD Set, ptr IUnknown, RPCOPT_PROPERTIES, ULONG_PTR
            COM_MTD_STD Query, ptr IUnknown, RPCOPT_PROPERTIES, ptr ULONG_PTR
          COM_INTERFACE_END
        endif
      endif
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
        GLOBALOPT_PROPERTIES typedef SDWORD
        COMGLB_EXCEPTION_HANDLING equ 1
        COMGLB_APPID equ 2
        COMGLB_RPC_THREADPOOL_SETTING equ 3
        COMGLB_RO_SETTINGS equ 4
        COMGLB_UNMARSHALING_POLICY equ 5
        COMGLB_PROPERTIES_RESERVED1 equ 6
        COMGLB_PROPERTIES_RESERVED2 equ 7
        COMGLB_PROPERTIES_RESERVED3 equ 8
        tagGLOBALOPT_PROPERTIES typedef GLOBALOPT_PROPERTIES

        GLOBALOPT_EH_VALUES typedef SDWORD
        COMGLB_EXCEPTION_HANDLE equ 0
        COMGLB_EXCEPTION_DONOT_HANDLE_FATAL equ 1
        COMGLB_EXCEPTION_DONOT_HANDLE equ COMGLB_EXCEPTION_DONOT_HANDLE_FATAL
        COMGLB_EXCEPTION_DONOT_HANDLE_ANY equ 2
        tagGLOBALOPT_EH_VALUES typedef GLOBALOPT_EH_VALUES

        GLOBALOPT_RPCTP_VALUES typedef SDWORD
        COMGLB_RPC_THREADPOOL_SETTING_DEFAULT_POOL equ 0
        COMGLB_RPC_THREADPOOL_SETTING_PRIVATE_POOL equ 1
        tagGLOBALOPT_RPCTP_VALUES typedef GLOBALOPT_RPCTP_VALUES

        GLOBALOPT_RO_FLAGS typedef SDWORD
        COMGLB_STA_MODALLOOP_REMOVE_TOUCH_MESSAGES equ 1h
        COMGLB_STA_MODALLOOP_SHARED_QUEUE_REMOVE_INPUT_MESSAGES equ 2h
        COMGLB_STA_MODALLOOP_SHARED_QUEUE_DONOT_REMOVE_INPUT_MESSAGES equ 4h
        COMGLB_FAST_RUNDOWN equ 8h
        COMGLB_RESERVED1 equ 10h
        COMGLB_RESERVED2 equ 20h
        COMGLB_RESERVED3 equ 40h
        COMGLB_STA_MODALLOOP_SHARED_QUEUE_REORDER_POINTER_MESSAGES equ 80h
        COMGLB_RESERVED4 equ 100h
        COMGLB_RESERVED5 equ 200h
        COMGLB_RESERVED6 equ 400h
        tagGLOBALOPT_RO_FLAGS typedef GLOBALOPT_RO_FLAGS

        GLOBALOPT_UNMARSHALING_POLICY_VALUES typedef SDWORD
        COMGLB_UNMARSHALING_POLICY_NORMAL equ 0
        COMGLB_UNMARSHALING_POLICY_STRONG equ 1
        COMGLB_UNMARSHALING_POLICY_HYBRID equ 2
        tagGLOBALOPT_UNMARSHALING_POLICY_VALUES typedef GLOBALOPT_UNMARSHALING_POLICY_VALUES

        externdef __MIDL_itf_objidlbase_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IGlobalOptions_INTERFACE_DEFINED__
          __IGlobalOptions_INTERFACE_DEFINED__ equ <>
          externdef IID_IGlobalOptions:IID
          ;[...]
          COM_INTERFACE_BEG IGlobalOptions, IUnknown, <0000015B-0000-0000-C000-000000000046>
            COM_MTD_STD Set, GLOBALOPT_PROPERTIES, ULONG_PTR
            COM_MTD_STD Query, GLOBALOPT_PROPERTIES, ptr ULONG_PTR
          COM_INTERFACE_END
        endif
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISurrogate_INTERFACE_DEFINED__
        __ISurrogate_INTERFACE_DEFINED__ equ <>
        LPSURROGATE typedef ptr ISurrogate
        externdef IID_ISurrogate:IID
        ;[...]
        COM_INTERFACE_BEG ISurrogate, IUnknown, <00000022-0000-0000-C000-000000000046>
          COM_MTD_STD LoadDllServer, REFCLSID
          COM_MTD_STD FreeSurrogate
        COM_INTERFACE_END
      endif
      ifndef __IGlobalInterfaceTable_INTERFACE_DEFINED__
        __IGlobalInterfaceTable_INTERFACE_DEFINED__ equ <>
        LPGLOBALINTERFACETABLE typedef ptr IGlobalInterfaceTable
        externdef IID_IGlobalInterfaceTable:IID
        ;[...]
        COM_INTERFACE_BEG IGlobalInterfaceTable, IUnknown, <00000146-0000-0000-C000-000000000046>
          COM_MTD_STD RegisterInterfaceInGlobal, ptr IUnknown, REFIID, ptr DWORD
          COM_MTD_STD RevokeInterfaceFromGlobal, DWORD
          COM_MTD_STD GetInterfaceFromGlobal, DWORD, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISynchronize_INTERFACE_DEFINED__
        __ISynchronize_INTERFACE_DEFINED__ equ <>
        externdef IID_ISynchronize:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronize, IUnknown, <00000030-0000-0000-C000-000000000046>
          COM_MTD_STD Wait_, DWORD, DWORD
          COM_MTD_STD Signal
          COM_MTD_STD Reset
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeHandle_INTERFACE_DEFINED__
        __ISynchronizeHandle_INTERFACE_DEFINED__ equ <>
        externdef IID_ISynchronizeHandle:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeHandle, IUnknown, <00000031-0000-0000-C000-000000000046>
          COM_MTD_STD GetHandle, ptr HANDLE
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeEvent_INTERFACE_DEFINED__
        __ISynchronizeEvent_INTERFACE_DEFINED__ equ <>
        externdef IID_ISynchronizeEvent:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeEvent, ISynchronizeHandle, <00000032-0000-0000-C000-000000000046>
          COM_MTD_STD SetEventHandle, ptr HANDLE
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeContainer_INTERFACE_DEFINED__
        __ISynchronizeContainer_INTERFACE_DEFINED__ equ <>
        externdef IID_ISynchronizeContainer:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeContainer, IUnknown, <00000033-0000-0000-C000-000000000046>
          COM_MTD_STD AddSynchronize, ptr ISynchronize
          COM_MTD_STD WaitMultiple, DWORD, DWORD, ptr ptr ISynchronize
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeMutex_INTERFACE_DEFINED__
        __ISynchronizeMutex_INTERFACE_DEFINED__ equ <>
        externdef IID_ISynchronizeMutex:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeMutex, ISynchronize, <00000025-0000-0000-C000-000000000046>
          COM_MTD_STD ReleaseMutex
        COM_INTERFACE_END
      endif
      ifndef __ICancelMethodCalls_INTERFACE_DEFINED__
        __ICancelMethodCalls_INTERFACE_DEFINED__ equ <>
        LPCANCELMETHODCALLS typedef ptr ICancelMethodCalls
        externdef IID_ICancelMethodCalls:IID
        ;[...]
        COM_INTERFACE_BEG ICancelMethodCalls, IUnknown, <00000029-0000-0000-C000-000000000046>
          COM_MTD_STD Cancel, ULONG
          COM_MTD_STD TestCancel
        COM_INTERFACE_END
      endif
      ifndef __IAsyncManager_INTERFACE_DEFINED__
        __IAsyncManager_INTERFACE_DEFINED__ equ <>
        DCOM_CALL_STATE typedef SDWORD
        DCOM_NONE equ 0
        DCOM_CALL_COMPLETE equ 1h
        DCOM_CALL_CANCELED equ 2h
        tagDCOM_CALL_STATE typedef DCOM_CALL_STATE

        externdef IID_IAsyncManager:IID
        ;[...]
        COM_INTERFACE_BEG IAsyncManager, IUnknown, <0000002A-0000-0000-C000-000000000046>
          COM_MTD_STD CompleteCall, HRESULT
          COM_MTD_STD GetCallContext, REFIID, ptr ptr
          COM_MTD_STD GetState, ptr ULONG
        COM_INTERFACE_END
      endif
      ifndef __ICallFactory_INTERFACE_DEFINED__
        __ICallFactory_INTERFACE_DEFINED__ equ <>
        externdef IID_ICallFactory:IID
        ;[...]
        COM_INTERFACE_BEG ICallFactory, IUnknown, <1c733a30-2a1c-11ce-ade5-00aa0044773d>
          COM_MTD_STD CreateCall, REFIID, ptr IUnknown, REFIID, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IRpcHelper_INTERFACE_DEFINED__
        __IRpcHelper_INTERFACE_DEFINED__ equ <>
        externdef IID_IRpcHelper:IID
        ;[...]
        COM_INTERFACE_BEG IRpcHelper, IUnknown, <00000149-0000-0000-C000-000000000046>
          COM_MTD_STD GetDCOMProtocolVersion, ptr DWORD
          COM_MTD_STD GetIIDFromOBJREF, ptr, ptr ptr IID
        COM_INTERFACE_END
      endif
      ifndef __IReleaseMarshalBuffers_INTERFACE_DEFINED__
        __IReleaseMarshalBuffers_INTERFACE_DEFINED__ equ <>
        externdef IID_IReleaseMarshalBuffers:IID
        ;[...]
        COM_INTERFACE_BEG IReleaseMarshalBuffers, IUnknown, <eb0cb9e8-7996-11d2-872e-0000f8080859>
          COM_MTD_STD ReleaseMarshalBuffer, ptr RPCOLEMESSAGE, DWORD, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IWaitMultiple_INTERFACE_DEFINED__
        __IWaitMultiple_INTERFACE_DEFINED__ equ <>
        externdef IID_IWaitMultiple:IID
        ;[...]
        COM_INTERFACE_BEG IWaitMultiple, IUnknown, <0000002B-0000-0000-C000-000000000046>
          COM_MTD_STD WaitMultiple, DWORD, ptr ptr ISynchronize
          COM_MTD_STD AddSynchronize, ptr ISynchronize
        COM_INTERFACE_END
      endif
      ifndef __IAddrTrackingControl_INTERFACE_DEFINED__
        __IAddrTrackingControl_INTERFACE_DEFINED__ equ <>
        LPADDRTRACKINGCONTROL typedef ptr IAddrTrackingControl
        externdef IID_IAddrTrackingControl:IID
        ;[...]
        COM_INTERFACE_BEG IAddrTrackingControl, IUnknown, <00000147-0000-0000-C000-000000000046>
          COM_MTD_STD EnableCOMDynamicAddrTracking
          COM_MTD_STD DisableCOMDynamicAddrTracking
        COM_INTERFACE_END
      endif
      ifndef __IAddrExclusionControl_INTERFACE_DEFINED__
        __IAddrExclusionControl_INTERFACE_DEFINED__ equ <>
        LPADDREXCLUSIONCONTROL typedef ptr IAddrExclusionControl
        externdef IID_IAddrExclusionControl:IID
        ;[...]
        COM_INTERFACE_BEG IAddrExclusionControl, IUnknown, <00000148-0000-0000-C000-000000000046>
          COM_MTD_STD GetCurrentAddrExclusionList, REFIID, ptr ptr
          COM_MTD_STD UpdateAddrExclusionList, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IPipeByte_INTERFACE_DEFINED__
        __IPipeByte_INTERFACE_DEFINED__ equ <>
        externdef IID_IPipeByte:IID
        ;[...]
        COM_INTERFACE_BEG IPipeByte, IUnknown, <DB2F3ACA-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr BYTE, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr BYTE, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeByte_INTERFACE_DEFINED__
        __AsyncIPipeByte_INTERFACE_DEFINED__ equ <>
        externdef IID_AsyncIPipeByte:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIPipeByte, IUnknown, <DB2F3ACB-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Begin_Pull, ULONG
          COM_MTD_STD Finish_Pull, ptr BYTE, ptr ULONG
          COM_MTD_STD Begin_Push, ptr BYTE, ULONG
          COM_MTD_STD Finish_Push
        COM_INTERFACE_END
      endif
      ifndef __IPipeLong_INTERFACE_DEFINED__
        __IPipeLong_INTERFACE_DEFINED__ equ <>
        externdef IID_IPipeLong:IID
        ;[...]
        COM_INTERFACE_BEG IPipeLong, IUnknown, <DB2F3ACC-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr LONG, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr LONG, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeLong_INTERFACE_DEFINED__
        __AsyncIPipeLong_INTERFACE_DEFINED__ equ <>
        externdef IID_AsyncIPipeLong:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIPipeLong, IUnknown, <DB2F3ACD-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Begin_Pull, ULONG
          COM_MTD_STD Finish_Pull, ptr LONG, ptr ULONG
          COM_MTD_STD Begin_Push, ptr LONG, ULONG
          COM_MTD_STD Finish_Push
        COM_INTERFACE_END
      endif
      ifndef __IPipeDouble_INTERFACE_DEFINED__
        __IPipeDouble_INTERFACE_DEFINED__ equ <>
        externdef IID_IPipeDouble:IID
        ;[...]
        COM_INTERFACE_BEG IPipeDouble, IUnknown, <DB2F3ACE-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr DOUBLE, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr DOUBLE, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeDouble_INTERFACE_DEFINED__
        __AsyncIPipeDouble_INTERFACE_DEFINED__ equ <>
        externdef IID_AsyncIPipeDouble:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIPipeDouble, IUnknown, <DB2F3ACF-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Begin_Pull, ULONG
          COM_MTD_STD Finish_Pull, ptr DOUBLE, ptr ULONG
          COM_MTD_STD Begin_Push, ptr DOUBLE, ULONG
          COM_MTD_STD Finish_Push
        COM_INTERFACE_END
      endif
      if Defined(USE_COM_CONTEXT_DEF) or Defined(BUILDTYPE_COMSVCS) or Defined(_COMBASEAPI_) or Defined(_OLE32_)
        CPFLAGS typedef DWORD
        ContextProperty struct @Align
          policyId GUID <>
          flags CPFLAGS ?
          pUnk POINTER ?
        ContextProperty ends
        tagContextProperty typedef ContextProperty
        externdef __MIDL_itf_objidlbase_0000_0045_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidlbase_0000_0045_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IEnumContextProps_INTERFACE_DEFINED__
          __IEnumContextProps_INTERFACE_DEFINED__ equ <>
          LPENUMCONTEXTPROPS typedef ptr IEnumContextProps
          externdef IID_IEnumContextProps:IID
          ;[...]
          COM_INTERFACE_BEG IEnumContextProps, IUnknown, <000001c1-0000-0000-C000-000000000046>
            COM_MTD_STD Next, ULONG, ptr ContextProperty, ptr ULONG
            COM_MTD_STD Skip, ULONG
            COM_MTD_STD Reset
            COM_MTD_STD Clone, ptr ptr IEnumContextProps
            COM_MTD_STD Count, ptr ULONG
          COM_INTERFACE_END
        endif
        ifndef __IContext_INTERFACE_DEFINED__
          __IContext_INTERFACE_DEFINED__ equ <>
          externdef IID_IContext:IID
          ;[...]
          COM_INTERFACE_BEG IContext, IUnknown, <000001c0-0000-0000-C000-000000000046>
            COM_MTD_STD SetProperty, REFGUID, CPFLAGS, ptr IUnknown
            COM_MTD_STD RemoveProperty, REFGUID
            COM_MTD_STD GetProperty, REFGUID, ptr CPFLAGS, ptr ptr IUnknown
            COM_MTD_STD EnumContextProps, ptr ptr IEnumContextProps
          COM_INTERFACE_END
        endif
        if  not Defined(BUILDTYPE_COMSVCS) and  0 eq (Defined(_COMBASEAPI_) or Defined(_OLE32_))
          externdef __MIDL_itf_objidlbase_0000_0047_v0_0_c_ifspec:RPC_IF_HANDLE
          externdef __MIDL_itf_objidlbase_0000_0047_v0_0_s_ifspec:RPC_IF_HANDLE
          ifndef __IObjContext_INTERFACE_DEFINED__
            __IObjContext_INTERFACE_DEFINED__ equ <>
            externdef IID_IObjContext:IID
            ;[...]
            COM_INTERFACE_BEG IObjContext, IContext, <000001c6-0000-0000-C000-000000000046>
              COM_MTD_STD Reserved1
              COM_MTD_STD Reserved2
              COM_MTD_STD Reserved3
              COM_MTD_STD Reserved4
              COM_MTD_STD Reserved5
              COM_MTD_STD Reserved6
              COM_MTD_STD Reserved7
            COM_INTERFACE_END
          endif
        endif
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      APTTYPEQUALIFIER typedef SDWORD
      APTTYPEQUALIFIER_NONE equ 0
      APTTYPEQUALIFIER_IMPLICIT_MTA equ 1
      APTTYPEQUALIFIER_NA_ON_MTA equ 2
      APTTYPEQUALIFIER_NA_ON_STA equ 3
      APTTYPEQUALIFIER_NA_ON_IMPLICIT_MTA equ 4
      APTTYPEQUALIFIER_NA_ON_MAINSTA equ 5
      APTTYPEQUALIFIER_APPLICATION_STA equ 6
      APTTYPEQUALIFIER_RESERVED_1 equ 7
      _APTTYPEQUALIFIER typedef APTTYPEQUALIFIER

      APTTYPE typedef SDWORD
      APTTYPE_CURRENT equ -1
      APTTYPE_STA equ 0
      APTTYPE_MTA equ 1
      APTTYPE_NA equ 2
      APTTYPE_MAINSTA equ 3
      _APTTYPE typedef APTTYPE

    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      THDTYPE typedef SDWORD
      THDTYPE_BLOCKMESSAGES equ 0
      THDTYPE_PROCESSMESSAGES equ 1
      _THDTYPE typedef THDTYPE

      APARTMENTID typedef DWORD
      externdef __MIDL_itf_objidlbase_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IComThreadingInfo_INTERFACE_DEFINED__
        __IComThreadingInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IComThreadingInfo:IID
        ;[...]
        COM_INTERFACE_BEG IComThreadingInfo, IUnknown, <000001ce-0000-0000-C000-000000000046>
          COM_MTD_STD GetCurrentApartmentType, ptr APTTYPE
          COM_MTD_STD GetCurrentThreadType, ptr THDTYPE
          COM_MTD_STD GetCurrentLogicalThreadId, ptr GUID
          COM_MTD_STD SetCurrentLogicalThreadId, REFGUID
        COM_INTERFACE_END
      endif
      ifndef __IProcessInitControl_INTERFACE_DEFINED__
        __IProcessInitControl_INTERFACE_DEFINED__ equ <>
        externdef IID_IProcessInitControl:IID
        ;[...]
        COM_INTERFACE_BEG IProcessInitControl, IUnknown, <72380d55-8d2b-43a3-8513-2b6ef31434e9>
          COM_MTD_STD ResetInitializerTimeout, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IFastRundown_INTERFACE_DEFINED__
        __IFastRundown_INTERFACE_DEFINED__ equ <>
        externdef IID_IFastRundown:IID
        ;[...]
        COM_INTERFACE_BEG IFastRundown, IUnknown, <00000040-0000-0000-C000-000000000046>
        COM_INTERFACE_END
      endif
      CO_MARSHALING_CONTEXT_ATTRIBUTES typedef SDWORD
      CO_MARSHALING_SOURCE_IS_APP_CONTAINER equ 0
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_1 equ 80000000h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_2 equ 80000001h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_3 equ 80000002h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_4 equ 80000003h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_5 equ 80000004h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_6 equ 80000005h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_7 equ 80000006h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_8 equ 80000007h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_9 equ 80000008h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_10 equ 80000009h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_11 equ 8000000ah
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_12 equ 8000000bh
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_13 equ 8000000ch
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_14 equ 8000000dh
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_15 equ 8000000eh
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_16 equ 8000000fh
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_17 equ 80000010h
      CO_MARSHALING_CONTEXT_ATTRIBUTE_RESERVED_18 equ 80000011h

      externdef __MIDL_itf_objidlbase_0000_0051_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0051_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMarshalingStream_INTERFACE_DEFINED__
        __IMarshalingStream_INTERFACE_DEFINED__ equ <>
        externdef IID_IMarshalingStream:IID
        ;[...]
        COM_INTERFACE_BEG IMarshalingStream, IStream, <D8F2F5E6-6102-4863-9F26-389A4676EFDE>
          COM_MTD_STD GetMarshalingContextAttribute, CO_MARSHALING_CONTEXT_ATTRIBUTES, ptr ULONG_PTR
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidlbase_0000_0052_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0052_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAgileReference_INTERFACE_DEFINED__
        __IAgileReference_INTERFACE_DEFINED__ equ <>
        ;[...]
        externdef IID_IAgileReference:IID
        COM_INTERFACE_BEG IAgileReference, IUnknown, <C03F6A43-65A4-9818-987E-E0B810D2A6F2>
          COM_MTD_STD Resolve, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef IID_ICallbackWithNoReentrancyToApplicationSTA:GUID
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      MachineGlobalObjectTableRegistrationToken__ struct @Align
        unused SDWORD ?
      MachineGlobalObjectTableRegistrationToken__ ends
      MachineGlobalObjectTableRegistrationToken typedef ptr MachineGlobalObjectTableRegistrationToken__
      externdef __MIDL_itf_objidlbase_0000_0053_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidlbase_0000_0053_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMachineGlobalObjectTable_INTERFACE_DEFINED__
        __IMachineGlobalObjectTable_INTERFACE_DEFINED__ equ <>
        externdef IID_IMachineGlobalObjectTable:IID
        ;[...]
        COM_INTERFACE_BEG IMachineGlobalObjectTable, IUnknown, <26d709ac-f70b-4421-a96f-d2878fafb00d>
          COM_MTD_STD RegisterObject, REFCLSID, LPCWSTR, ptr IUnknown, ptr MachineGlobalObjectTableRegistrationToken
          COM_MTD_STD GetObject, REFCLSID, LPCWSTR, REFIID, ptr ptr
          COM_MTD_STD RevokeObject, MachineGlobalObjectTableRegistrationToken
        COM_INTERFACE_END
      endif
    endif
    _OBJIDLBASE_ equ <>
  endif
  ;[...]
  externdef __MIDL_itf_objidlbase_0000_0054_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_objidlbase_0000_0054_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce IEnumUnknown_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumUnknown, :ULONG, :ptr ptr IUnknown, :ptr ULONG>
  @ProtoOnce IEnumUnknown_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumUnknown, :ULONG, :ptr ptr IUnknown, :ptr ULONG>
  @ProtoOnce IEnumString_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumString, :ULONG, :ptr LPOLESTR, :ptr ULONG>
  @ProtoOnce IEnumString_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumString, :ULONG, :ptr LPOLESTR, :ptr ULONG>
  @ProtoOnce ISequentialStream_Read_Proxy, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce ISequentialStream_Read_Stub, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr byte, :ULONG, :ptr ULONG>
  @ProtoOnce ISequentialStream_Write_Proxy, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce ISequentialStream_Write_Stub, <WIN_STD_CALL_CONV :ptr ISequentialStream, :ptr byte, :ULONG, :ptr ULONG>
  @ProtoOnce IStream_Seek_Proxy, <WIN_STD_CALL_CONV :ptr IStream, :LARGE_INTEGER, :DWORD, :ptr ULARGE_INTEGER>
  @ProtoOnce IStream_Seek_Stub, <WIN_STD_CALL_CONV :ptr IStream, :LARGE_INTEGER, :DWORD, :ptr ULARGE_INTEGER>
  @ProtoOnce IStream_CopyTo_Proxy, <WIN_STD_CALL_CONV :ptr IStream, :ptr IStream, :ULARGE_INTEGER, :ptr ULARGE_INTEGER, :ptr ULARGE_INTEGER>
  @ProtoOnce IStream_CopyTo_Stub, <WIN_STD_CALL_CONV :ptr IStream, :ptr IStream, :ULARGE_INTEGER, :ptr ULARGE_INTEGER, :ptr ULARGE_INTEGER>
endif
