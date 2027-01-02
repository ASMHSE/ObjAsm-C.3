;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:52:12
;(C) G. Friedrich April 2024
;Source file: z:\fx\gen2\header\10.0.22000.0\um\objidl.h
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
ifndef __objidl_h__
  __objidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IMarshal_FWD_DEFINED__
    ifndef __IMarshal_FWD_DEFINED__
    __IMarshal_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __INoMarshal_FWD_DEFINED__
    ifndef __INoMarshal_FWD_DEFINED__
    __INoMarshal_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAgileObject_FWD_DEFINED__
    ifndef __IAgileObject_FWD_DEFINED__
    __IAgileObject_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActivationFilter_FWD_DEFINED__
    ifndef __IActivationFilter_FWD_DEFINED__
    __IActivationFilter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMarshal2_FWD_DEFINED__
    ifndef __IMarshal2_FWD_DEFINED__
    __IMarshal2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMalloc_FWD_DEFINED__
    ifndef __IMalloc_FWD_DEFINED__
    __IMalloc_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IStdMarshalInfo_FWD_DEFINED__
    ifndef __IStdMarshalInfo_FWD_DEFINED__
    __IStdMarshalInfo_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IExternalConnection_FWD_DEFINED__
    ifndef __IExternalConnection_FWD_DEFINED__
    __IExternalConnection_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMultiQI_FWD_DEFINED__
    ifndef __IMultiQI_FWD_DEFINED__
    __IMultiQI_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __AsyncIMultiQI_FWD_DEFINED__
    ifndef __AsyncIMultiQI_FWD_DEFINED__
    __AsyncIMultiQI_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IInternalUnknown_FWD_DEFINED__
    ifndef __IInternalUnknown_FWD_DEFINED__
    __IInternalUnknown_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumUnknown_FWD_DEFINED__
    ifndef __IEnumUnknown_FWD_DEFINED__
    __IEnumUnknown_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumString_FWD_DEFINED__
    ifndef __IEnumString_FWD_DEFINED__
    __IEnumString_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISequentialStream_FWD_DEFINED__
    ifndef __ISequentialStream_FWD_DEFINED__
    __ISequentialStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IStream_FWD_DEFINED__
    ifndef __IStream_FWD_DEFINED__
    __IStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcChannelBuffer_FWD_DEFINED__
    ifndef __IRpcChannelBuffer_FWD_DEFINED__
    __IRpcChannelBuffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcChannelBuffer2_FWD_DEFINED__
    ifndef __IRpcChannelBuffer2_FWD_DEFINED__
    __IRpcChannelBuffer2_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAsyncRpcChannelBuffer_FWD_DEFINED__
    ifndef __IAsyncRpcChannelBuffer_FWD_DEFINED__
    __IAsyncRpcChannelBuffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcChannelBuffer3_FWD_DEFINED__
    ifndef __IRpcChannelBuffer3_FWD_DEFINED__
    __IRpcChannelBuffer3_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcSyntaxNegotiate_FWD_DEFINED__
    ifndef __IRpcSyntaxNegotiate_FWD_DEFINED__
    __IRpcSyntaxNegotiate_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcProxyBuffer_FWD_DEFINED__
    ifndef __IRpcProxyBuffer_FWD_DEFINED__
    __IRpcProxyBuffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcStubBuffer_FWD_DEFINED__
    ifndef __IRpcStubBuffer_FWD_DEFINED__
    __IRpcStubBuffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IPSFactoryBuffer_FWD_DEFINED__
    ifndef __IPSFactoryBuffer_FWD_DEFINED__
    __IPSFactoryBuffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IChannelHook_FWD_DEFINED__
    ifndef __IChannelHook_FWD_DEFINED__
    __IChannelHook_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IClientSecurity_FWD_DEFINED__
    ifndef __IClientSecurity_FWD_DEFINED__
    __IClientSecurity_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IServerSecurity_FWD_DEFINED__
    ifndef __IServerSecurity_FWD_DEFINED__
    __IServerSecurity_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcOptions_FWD_DEFINED__
    ifndef __IRpcOptions_FWD_DEFINED__
    __IRpcOptions_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IGlobalOptions_FWD_DEFINED__
    ifndef __IGlobalOptions_FWD_DEFINED__
    __IGlobalOptions_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISurrogate_FWD_DEFINED__
    ifndef __ISurrogate_FWD_DEFINED__
    __ISurrogate_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IGlobalInterfaceTable_FWD_DEFINED__
    ifndef __IGlobalInterfaceTable_FWD_DEFINED__
    __IGlobalInterfaceTable_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISynchronize_FWD_DEFINED__
    ifndef __ISynchronize_FWD_DEFINED__
    __ISynchronize_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISynchronizeHandle_FWD_DEFINED__
    ifndef __ISynchronizeHandle_FWD_DEFINED__
    __ISynchronizeHandle_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISynchronizeEvent_FWD_DEFINED__
    ifndef __ISynchronizeEvent_FWD_DEFINED__
    __ISynchronizeEvent_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISynchronizeContainer_FWD_DEFINED__
    ifndef __ISynchronizeContainer_FWD_DEFINED__
    __ISynchronizeContainer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISynchronizeMutex_FWD_DEFINED__
    ifndef __ISynchronizeMutex_FWD_DEFINED__
    __ISynchronizeMutex_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ICancelMethodCalls_FWD_DEFINED__
    ifndef __ICancelMethodCalls_FWD_DEFINED__
    __ICancelMethodCalls_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAsyncManager_FWD_DEFINED__
    ifndef __IAsyncManager_FWD_DEFINED__
    __IAsyncManager_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ICallFactory_FWD_DEFINED__
    ifndef __ICallFactory_FWD_DEFINED__
    __ICallFactory_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRpcHelper_FWD_DEFINED__
    ifndef __IRpcHelper_FWD_DEFINED__
    __IRpcHelper_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IReleaseMarshalBuffers_FWD_DEFINED__
    ifndef __IReleaseMarshalBuffers_FWD_DEFINED__
    __IReleaseMarshalBuffers_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IWaitMultiple_FWD_DEFINED__
    ifndef __IWaitMultiple_FWD_DEFINED__
    __IWaitMultiple_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAddrTrackingControl_FWD_DEFINED__
    ifndef __IAddrTrackingControl_FWD_DEFINED__
    __IAddrTrackingControl_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAddrExclusionControl_FWD_DEFINED__
    ifndef __IAddrExclusionControl_FWD_DEFINED__
    __IAddrExclusionControl_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IPipeByte_FWD_DEFINED__
    ifndef __IPipeByte_FWD_DEFINED__
    __IPipeByte_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __AsyncIPipeByte_FWD_DEFINED__
    ifndef __AsyncIPipeByte_FWD_DEFINED__
    __AsyncIPipeByte_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IPipeLong_FWD_DEFINED__
    ifndef __IPipeLong_FWD_DEFINED__
    __IPipeLong_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __AsyncIPipeLong_FWD_DEFINED__
    ifndef __AsyncIPipeLong_FWD_DEFINED__
    __AsyncIPipeLong_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IPipeDouble_FWD_DEFINED__
    ifndef __IPipeDouble_FWD_DEFINED__
    __IPipeDouble_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __AsyncIPipeDouble_FWD_DEFINED__
    ifndef __AsyncIPipeDouble_FWD_DEFINED__
    __AsyncIPipeDouble_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumContextProps_FWD_DEFINED__
    ifndef __IEnumContextProps_FWD_DEFINED__
    __IEnumContextProps_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IContext_FWD_DEFINED__
    ifndef __IContext_FWD_DEFINED__
    __IContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IObjContext_FWD_DEFINED__
    ifndef __IObjContext_FWD_DEFINED__
    __IObjContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IComThreadingInfo_FWD_DEFINED__
    ifndef __IComThreadingInfo_FWD_DEFINED__
    __IComThreadingInfo_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IProcessInitControl_FWD_DEFINED__
    ifndef __IProcessInitControl_FWD_DEFINED__
    __IProcessInitControl_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IFastRundown_FWD_DEFINED__
    ifndef __IFastRundown_FWD_DEFINED__
    __IFastRundown_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMarshalingStream_FWD_DEFINED__
    ifndef __IMarshalingStream_FWD_DEFINED__
    __IMarshalingStream_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IAgileReference_FWD_DEFINED__
    ifndef __IAgileReference_FWD_DEFINED__
    __IAgileReference_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMachineGlobalObjectTable_FWD_DEFINED__
    ifndef __IMachineGlobalObjectTable_FWD_DEFINED__
    __IMachineGlobalObjectTable_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMallocSpy_FWD_DEFINED__
    __IMallocSpy_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindCtx_FWD_DEFINED__
    __IBindCtx_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumMoniker_FWD_DEFINED__
    __IEnumMoniker_FWD_DEFINED__ equ <>
  endif
  ifndef __IRunnableObject_FWD_DEFINED__
    __IRunnableObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IRunningObjectTable_FWD_DEFINED__
    __IRunningObjectTable_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersist_FWD_DEFINED__
    __IPersist_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistStream_FWD_DEFINED__
    __IPersistStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IMoniker_FWD_DEFINED__
    __IMoniker_FWD_DEFINED__ equ <>
  endif
  ifndef __IROTData_FWD_DEFINED__
    __IROTData_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumSTATSTG_FWD_DEFINED__
    __IEnumSTATSTG_FWD_DEFINED__ equ <>
  endif
  ifndef __IStorage_FWD_DEFINED__
    __IStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistFile_FWD_DEFINED__
    __IPersistFile_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistStorage_FWD_DEFINED__
    __IPersistStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __ILockBytes_FWD_DEFINED__
    __ILockBytes_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumFORMATETC_FWD_DEFINED__
    __IEnumFORMATETC_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumSTATDATA_FWD_DEFINED__
    __IEnumSTATDATA_FWD_DEFINED__ equ <>
  endif
  ifndef __IRootStorage_FWD_DEFINED__
    __IRootStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __IAdviseSink_FWD_DEFINED__
    __IAdviseSink_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIAdviseSink_FWD_DEFINED__
    __AsyncIAdviseSink_FWD_DEFINED__ equ <>
  endif
  ifndef __IAdviseSink2_FWD_DEFINED__
    __IAdviseSink2_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIAdviseSink2_FWD_DEFINED__
    __AsyncIAdviseSink2_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataObject_FWD_DEFINED__
    __IDataObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataAdviseHolder_FWD_DEFINED__
    __IDataAdviseHolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IMessageFilter_FWD_DEFINED__
    __IMessageFilter_FWD_DEFINED__ equ <>
  endif
  ifndef __IClassActivator_FWD_DEFINED__
    __IClassActivator_FWD_DEFINED__ equ <>
  endif
  ifndef __IFillLockBytes_FWD_DEFINED__
    __IFillLockBytes_FWD_DEFINED__ equ <>
  endif
  ifndef __IProgressNotify_FWD_DEFINED__
    __IProgressNotify_FWD_DEFINED__ equ <>
  endif
  ifndef __ILayoutStorage_FWD_DEFINED__
    __ILayoutStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __IBlockingLock_FWD_DEFINED__
    __IBlockingLock_FWD_DEFINED__ equ <>
  endif
  ifndef __ITimeAndNoticeControl_FWD_DEFINED__
    __ITimeAndNoticeControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IOplockStorage_FWD_DEFINED__
    __IOplockStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __IDirectWriterLock_FWD_DEFINED__
    __IDirectWriterLock_FWD_DEFINED__ equ <>
  endif
  ifndef __IUrlMon_FWD_DEFINED__
    __IUrlMon_FWD_DEFINED__ equ <>
  endif
  ifndef __IForegroundTransfer_FWD_DEFINED__
    __IForegroundTransfer_FWD_DEFINED__ equ <>
  endif
  ifndef __IThumbnailExtractor_FWD_DEFINED__
    __IThumbnailExtractor_FWD_DEFINED__ equ <>
  endif
  ifndef __IDummyHICONIncluder_FWD_DEFINED__
    __IDummyHICONIncluder_FWD_DEFINED__ equ <>
  endif
  ifndef __IProcessLock_FWD_DEFINED__
    __IProcessLock_FWD_DEFINED__ equ <>
  endif
  ifndef __ISurrogateService_FWD_DEFINED__
    __ISurrogateService_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeSpy_FWD_DEFINED__
    __IInitializeSpy_FWD_DEFINED__ equ <>
  endif
  ifndef __IApartmentShutdown_FWD_DEFINED__
    __IApartmentShutdown_FWD_DEFINED__ equ <>
  endif
  include unknwn.inc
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
      externdef __MIDL_itf_objidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMarshal_INTERFACE_DEFINED__
        ifndef __IMarshal_INTERFACE_DEFINED__
        __IMarshal_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __INoMarshal_INTERFACE_DEFINED__
        __INoMarshal_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_INoMarshal:IID
        ;[...]
        COM_INTERFACE_BEG INoMarshal, IUnknown, <ecc8691b-c1db-4dc0-855e-65f6c551af49>
        COM_INTERFACE_END
      endif
      ifndef __IAgileObject_INTERFACE_DEFINED__
        ifndef __IAgileObject_INTERFACE_DEFINED__
        __IAgileObject_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IAgileObject:IID
        ;[...]
        COM_INTERFACE_BEG IAgileObject, IUnknown, <94ea2b94-e9cc-49e0-c0ff-ee64ca8f5b90>
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidl_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActivationFilter_INTERFACE_DEFINED__
        ifndef __IActivationFilter_INTERFACE_DEFINED__
        __IActivationFilter_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IMarshal2_INTERFACE_DEFINED__
        __IMarshal2_INTERFACE_DEFINED__ equ <>
        endif
        LPMARSHAL2 typedef ptr IMarshal2
        externdef IID_IMarshal2:IID
        ;[...]
        COM_INTERFACE_BEG IMarshal2, IMarshal, <000001cf-0000-0000-C000-000000000046>
        COM_INTERFACE_END
      endif
      ifndef __IMalloc_INTERFACE_DEFINED__
        ifndef __IMalloc_INTERFACE_DEFINED__
        __IMalloc_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IStdMarshalInfo_INTERFACE_DEFINED__
        __IStdMarshalInfo_INTERFACE_DEFINED__ equ <>
        endif
        LPSTDMARSHALINFO typedef ptr IStdMarshalInfo
        externdef IID_IStdMarshalInfo:IID
        ;[...]
        COM_INTERFACE_BEG IStdMarshalInfo, IUnknown, <00000018-0000-0000-C000-000000000046>
          COM_MTD_STD GetClassForHandler, DWORD, ptr, ptr CLSID
        COM_INTERFACE_END
      endif
      ifndef __IExternalConnection_INTERFACE_DEFINED__
        ifndef __IExternalConnection_INTERFACE_DEFINED__
        __IExternalConnection_INTERFACE_DEFINED__ equ <>
        endif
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
      externdef __MIDL_itf_objidl_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMultiQI_INTERFACE_DEFINED__
        ifndef __IMultiQI_INTERFACE_DEFINED__
        __IMultiQI_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IMultiQI:IID
        ;[...]
        COM_INTERFACE_BEG IMultiQI, IUnknown, <00000020-0000-0000-C000-000000000046>
          COM_MTD_STD QueryMultipleInterfaces, ULONG, ptr MULTI_QI
        COM_INTERFACE_END
      endif
      ifndef __AsyncIMultiQI_INTERFACE_DEFINED__
        ifndef __AsyncIMultiQI_INTERFACE_DEFINED__
        __AsyncIMultiQI_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_AsyncIMultiQI:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIMultiQI, IUnknown, <000e0020-0000-0000-C000-000000000046>
          COM_MTD_STD Begin_QueryMultipleInterfaces, ULONG, ptr MULTI_QI
          COM_MTD_STD Finish_QueryMultipleInterfaces, ptr MULTI_QI
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidl_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternalUnknown_INTERFACE_DEFINED__
        ifndef __IInternalUnknown_INTERFACE_DEFINED__
        __IInternalUnknown_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IInternalUnknown:IID
        ;[...]
        COM_INTERFACE_BEG IInternalUnknown, IUnknown, <00000021-0000-0000-C000-000000000046>
          COM_MTD_STD QueryInternalInterface, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidl_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumUnknown_INTERFACE_DEFINED__
        ifndef __IEnumUnknown_INTERFACE_DEFINED__
        __IEnumUnknown_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IEnumString_INTERFACE_DEFINED__
        __IEnumString_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __ISequentialStream_INTERFACE_DEFINED__
        __ISequentialStream_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IStream_INTERFACE_DEFINED__
        __IStream_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IRpcChannelBuffer_INTERFACE_DEFINED__
        __IRpcChannelBuffer_INTERFACE_DEFINED__ equ <>
        endif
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
      externdef __MIDL_itf_objidl_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IRpcChannelBuffer2_INTERFACE_DEFINED__
        ifndef __IRpcChannelBuffer2_INTERFACE_DEFINED__
        __IRpcChannelBuffer2_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IRpcChannelBuffer2:IID
        ;[...]
        COM_INTERFACE_BEG IRpcChannelBuffer2, IRpcChannelBuffer, <594f31d0-7f19-11d0-b194-00a0c90dc8bf>
          COM_MTD_STD GetProtocolVersion, ptr DWORD
        COM_INTERFACE_END
      endif
      ifndef __IAsyncRpcChannelBuffer_INTERFACE_DEFINED__
        ifndef __IAsyncRpcChannelBuffer_INTERFACE_DEFINED__
        __IAsyncRpcChannelBuffer_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IAsyncRpcChannelBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IAsyncRpcChannelBuffer, IRpcChannelBuffer2, <a5029fb6-3c34-11d1-9c99-00c04fb998aa>
          COM_MTD_STD Send, ptr RPCOLEMESSAGE, ptr ISynchronize, ptr ULONG
          COM_MTD_STD Receive, ptr RPCOLEMESSAGE, ptr ULONG
          COM_MTD_STD GetDestCtxEx, ptr RPCOLEMESSAGE, ptr DWORD, ptr ptr
        COM_INTERFACE_END
      endif
      ifndef __IRpcChannelBuffer3_INTERFACE_DEFINED__
        ifndef __IRpcChannelBuffer3_INTERFACE_DEFINED__
        __IRpcChannelBuffer3_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IRpcSyntaxNegotiate_INTERFACE_DEFINED__
        __IRpcSyntaxNegotiate_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IRpcSyntaxNegotiate:IID
        ;[...]
        COM_INTERFACE_BEG IRpcSyntaxNegotiate, IUnknown, <58a08519-24c8-4935-b482-3fd823333a4f>
          COM_MTD_STD NegotiateSyntax, ptr RPCOLEMESSAGE
        COM_INTERFACE_END
      endif
      ifndef __IRpcProxyBuffer_INTERFACE_DEFINED__
        ifndef __IRpcProxyBuffer_INTERFACE_DEFINED__
        __IRpcProxyBuffer_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IRpcProxyBuffer:IID
        ;[...]
        COM_INTERFACE_BEG IRpcProxyBuffer, IUnknown, <D5F56A34-593B-101A-B569-08002B2DBF7A>
          COM_MTD_STD Connect, ptr IRpcChannelBuffer
          COM_MTD_STD Disconnect
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidl_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IRpcStubBuffer_INTERFACE_DEFINED__
        ifndef __IRpcStubBuffer_INTERFACE_DEFINED__
        __IRpcStubBuffer_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IPSFactoryBuffer_INTERFACE_DEFINED__
        __IPSFactoryBuffer_INTERFACE_DEFINED__ equ <>
        endif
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
        externdef __MIDL_itf_objidl_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IChannelHook_INTERFACE_DEFINED__
          ifndef __IChannelHook_INTERFACE_DEFINED__
          __IChannelHook_INTERFACE_DEFINED__ equ <>
          endif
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
        externdef __MIDL_itf_objidl_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IClientSecurity_INTERFACE_DEFINED__
          ifndef __IClientSecurity_INTERFACE_DEFINED__
          __IClientSecurity_INTERFACE_DEFINED__ equ <>
          endif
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

          ifndef COLE_DEFAULT_PRINCIPAL
          COLE_DEFAULT_PRINCIPAL equ (- 1)
          endif
          ifndef COLE_DEFAULT_AUTHINFO
          COLE_DEFAULT_AUTHINFO equ (- 1)
          endif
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
        externdef __MIDL_itf_objidl_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IServerSecurity_INTERFACE_DEFINED__
          ifndef __IServerSecurity_INTERFACE_DEFINED__
          __IServerSecurity_INTERFACE_DEFINED__ equ <>
          endif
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

        externdef __MIDL_itf_objidl_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IRpcOptions_INTERFACE_DEFINED__
          ifndef __IRpcOptions_INTERFACE_DEFINED__
          __IRpcOptions_INTERFACE_DEFINED__ equ <>
          endif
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

        externdef __MIDL_itf_objidl_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IGlobalOptions_INTERFACE_DEFINED__
          ifndef __IGlobalOptions_INTERFACE_DEFINED__
          __IGlobalOptions_INTERFACE_DEFINED__ equ <>
          endif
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
      externdef __MIDL_itf_objidl_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISurrogate_INTERFACE_DEFINED__
        ifndef __ISurrogate_INTERFACE_DEFINED__
        __ISurrogate_INTERFACE_DEFINED__ equ <>
        endif
        LPSURROGATE typedef ptr ISurrogate
        externdef IID_ISurrogate:IID
        ;[...]
        COM_INTERFACE_BEG ISurrogate, IUnknown, <00000022-0000-0000-C000-000000000046>
          COM_MTD_STD LoadDllServer, REFCLSID
          COM_MTD_STD FreeSurrogate
        COM_INTERFACE_END
      endif
      ifndef __IGlobalInterfaceTable_INTERFACE_DEFINED__
        ifndef __IGlobalInterfaceTable_INTERFACE_DEFINED__
        __IGlobalInterfaceTable_INTERFACE_DEFINED__ equ <>
        endif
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
      externdef __MIDL_itf_objidl_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISynchronize_INTERFACE_DEFINED__
        ifndef __ISynchronize_INTERFACE_DEFINED__
        __ISynchronize_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISynchronize:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronize, IUnknown, <00000030-0000-0000-C000-000000000046>
          COM_MTD_STD Wait_, DWORD, DWORD
          COM_MTD_STD Signal
          COM_MTD_STD Reset
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeHandle_INTERFACE_DEFINED__
        ifndef __ISynchronizeHandle_INTERFACE_DEFINED__
        __ISynchronizeHandle_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISynchronizeHandle:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeHandle, IUnknown, <00000031-0000-0000-C000-000000000046>
          COM_MTD_STD GetHandle, ptr HANDLE
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeEvent_INTERFACE_DEFINED__
        ifndef __ISynchronizeEvent_INTERFACE_DEFINED__
        __ISynchronizeEvent_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISynchronizeEvent:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeEvent, ISynchronizeHandle, <00000032-0000-0000-C000-000000000046>
          COM_MTD_STD SetEventHandle, ptr HANDLE
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeContainer_INTERFACE_DEFINED__
        ifndef __ISynchronizeContainer_INTERFACE_DEFINED__
        __ISynchronizeContainer_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISynchronizeContainer:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeContainer, IUnknown, <00000033-0000-0000-C000-000000000046>
          COM_MTD_STD AddSynchronize, ptr ISynchronize
          COM_MTD_STD WaitMultiple, DWORD, DWORD, ptr ptr ISynchronize
        COM_INTERFACE_END
      endif
      ifndef __ISynchronizeMutex_INTERFACE_DEFINED__
        ifndef __ISynchronizeMutex_INTERFACE_DEFINED__
        __ISynchronizeMutex_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ISynchronizeMutex:IID
        ;[...]
        COM_INTERFACE_BEG ISynchronizeMutex, ISynchronize, <00000025-0000-0000-C000-000000000046>
          COM_MTD_STD ReleaseMutex
        COM_INTERFACE_END
      endif
      ifndef __ICancelMethodCalls_INTERFACE_DEFINED__
        ifndef __ICancelMethodCalls_INTERFACE_DEFINED__
        __ICancelMethodCalls_INTERFACE_DEFINED__ equ <>
        endif
        LPCANCELMETHODCALLS typedef ptr ICancelMethodCalls
        externdef IID_ICancelMethodCalls:IID
        ;[...]
        COM_INTERFACE_BEG ICancelMethodCalls, IUnknown, <00000029-0000-0000-C000-000000000046>
          COM_MTD_STD Cancel, ULONG
          COM_MTD_STD TestCancel
        COM_INTERFACE_END
      endif
      ifndef __IAsyncManager_INTERFACE_DEFINED__
        ifndef __IAsyncManager_INTERFACE_DEFINED__
        __IAsyncManager_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __ICallFactory_INTERFACE_DEFINED__
        __ICallFactory_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_ICallFactory:IID
        ;[...]
        COM_INTERFACE_BEG ICallFactory, IUnknown, <1c733a30-2a1c-11ce-ade5-00aa0044773d>
          COM_MTD_STD CreateCall, REFIID, ptr IUnknown, REFIID, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IRpcHelper_INTERFACE_DEFINED__
        ifndef __IRpcHelper_INTERFACE_DEFINED__
        __IRpcHelper_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IRpcHelper:IID
        ;[...]
        COM_INTERFACE_BEG IRpcHelper, IUnknown, <00000149-0000-0000-C000-000000000046>
          COM_MTD_STD GetDCOMProtocolVersion, ptr DWORD
          COM_MTD_STD GetIIDFromOBJREF, ptr, ptr ptr IID
        COM_INTERFACE_END
      endif
      ifndef __IReleaseMarshalBuffers_INTERFACE_DEFINED__
        ifndef __IReleaseMarshalBuffers_INTERFACE_DEFINED__
        __IReleaseMarshalBuffers_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IReleaseMarshalBuffers:IID
        ;[...]
        COM_INTERFACE_BEG IReleaseMarshalBuffers, IUnknown, <eb0cb9e8-7996-11d2-872e-0000f8080859>
          COM_MTD_STD ReleaseMarshalBuffer, ptr RPCOLEMESSAGE, DWORD, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IWaitMultiple_INTERFACE_DEFINED__
        ifndef __IWaitMultiple_INTERFACE_DEFINED__
        __IWaitMultiple_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IWaitMultiple:IID
        ;[...]
        COM_INTERFACE_BEG IWaitMultiple, IUnknown, <0000002B-0000-0000-C000-000000000046>
          COM_MTD_STD WaitMultiple, DWORD, ptr ptr ISynchronize
          COM_MTD_STD AddSynchronize, ptr ISynchronize
        COM_INTERFACE_END
      endif
      ifndef __IAddrTrackingControl_INTERFACE_DEFINED__
        ifndef __IAddrTrackingControl_INTERFACE_DEFINED__
        __IAddrTrackingControl_INTERFACE_DEFINED__ equ <>
        endif
        LPADDRTRACKINGCONTROL typedef ptr IAddrTrackingControl
        externdef IID_IAddrTrackingControl:IID
        ;[...]
        COM_INTERFACE_BEG IAddrTrackingControl, IUnknown, <00000147-0000-0000-C000-000000000046>
          COM_MTD_STD EnableCOMDynamicAddrTracking
          COM_MTD_STD DisableCOMDynamicAddrTracking
        COM_INTERFACE_END
      endif
      ifndef __IAddrExclusionControl_INTERFACE_DEFINED__
        ifndef __IAddrExclusionControl_INTERFACE_DEFINED__
        __IAddrExclusionControl_INTERFACE_DEFINED__ equ <>
        endif
        LPADDREXCLUSIONCONTROL typedef ptr IAddrExclusionControl
        externdef IID_IAddrExclusionControl:IID
        ;[...]
        COM_INTERFACE_BEG IAddrExclusionControl, IUnknown, <00000148-0000-0000-C000-000000000046>
          COM_MTD_STD GetCurrentAddrExclusionList, REFIID, ptr ptr
          COM_MTD_STD UpdateAddrExclusionList, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IPipeByte_INTERFACE_DEFINED__
        ifndef __IPipeByte_INTERFACE_DEFINED__
        __IPipeByte_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IPipeByte:IID
        ;[...]
        COM_INTERFACE_BEG IPipeByte, IUnknown, <DB2F3ACA-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr BYTE, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr BYTE, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeByte_INTERFACE_DEFINED__
        ifndef __AsyncIPipeByte_INTERFACE_DEFINED__
        __AsyncIPipeByte_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IPipeLong_INTERFACE_DEFINED__
        __IPipeLong_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IPipeLong:IID
        ;[...]
        COM_INTERFACE_BEG IPipeLong, IUnknown, <DB2F3ACC-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr LONG, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr LONG, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeLong_INTERFACE_DEFINED__
        ifndef __AsyncIPipeLong_INTERFACE_DEFINED__
        __AsyncIPipeLong_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IPipeDouble_INTERFACE_DEFINED__
        __IPipeDouble_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IPipeDouble:IID
        ;[...]
        COM_INTERFACE_BEG IPipeDouble, IUnknown, <DB2F3ACE-2F86-11d1-8E04-00C04FB9989A>
          COM_MTD_STD Pull, ptr DOUBLE, ULONG, ptr ULONG
          COM_MTD_STD Push_, ptr DOUBLE, ULONG
        COM_INTERFACE_END
      endif
      ifndef __AsyncIPipeDouble_INTERFACE_DEFINED__
        ifndef __AsyncIPipeDouble_INTERFACE_DEFINED__
        __AsyncIPipeDouble_INTERFACE_DEFINED__ equ <>
        endif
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
        externdef __MIDL_itf_objidl_0000_0045_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_objidl_0000_0045_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IEnumContextProps_INTERFACE_DEFINED__
          ifndef __IEnumContextProps_INTERFACE_DEFINED__
          __IEnumContextProps_INTERFACE_DEFINED__ equ <>
          endif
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
          ifndef __IContext_INTERFACE_DEFINED__
          __IContext_INTERFACE_DEFINED__ equ <>
          endif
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
          externdef __MIDL_itf_objidl_0000_0047_v0_0_c_ifspec:RPC_IF_HANDLE
          externdef __MIDL_itf_objidl_0000_0047_v0_0_s_ifspec:RPC_IF_HANDLE
          ifndef __IObjContext_INTERFACE_DEFINED__
            ifndef __IObjContext_INTERFACE_DEFINED__
            __IObjContext_INTERFACE_DEFINED__ equ <>
            endif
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
      externdef __MIDL_itf_objidl_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IComThreadingInfo_INTERFACE_DEFINED__
        ifndef __IComThreadingInfo_INTERFACE_DEFINED__
        __IComThreadingInfo_INTERFACE_DEFINED__ equ <>
        endif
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
        ifndef __IProcessInitControl_INTERFACE_DEFINED__
        __IProcessInitControl_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IProcessInitControl:IID
        ;[...]
        COM_INTERFACE_BEG IProcessInitControl, IUnknown, <72380d55-8d2b-43a3-8513-2b6ef31434e9>
          COM_MTD_STD ResetInitializerTimeout, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IFastRundown_INTERFACE_DEFINED__
        ifndef __IFastRundown_INTERFACE_DEFINED__
        __IFastRundown_INTERFACE_DEFINED__ equ <>
        endif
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

      externdef __MIDL_itf_objidl_0000_0051_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0051_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMarshalingStream_INTERFACE_DEFINED__
        ifndef __IMarshalingStream_INTERFACE_DEFINED__
        __IMarshalingStream_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IMarshalingStream:IID
        ;[...]
        COM_INTERFACE_BEG IMarshalingStream, IStream, <D8F2F5E6-6102-4863-9F26-389A4676EFDE>
          COM_MTD_STD GetMarshalingContextAttribute, CO_MARSHALING_CONTEXT_ATTRIBUTES, ptr ULONG_PTR
        COM_INTERFACE_END
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      externdef __MIDL_itf_objidl_0000_0052_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0052_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAgileReference_INTERFACE_DEFINED__
        ifndef __IAgileReference_INTERFACE_DEFINED__
        __IAgileReference_INTERFACE_DEFINED__ equ <>
        endif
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
      externdef __MIDL_itf_objidl_0000_0053_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0053_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMachineGlobalObjectTable_INTERFACE_DEFINED__
        ifndef __IMachineGlobalObjectTable_INTERFACE_DEFINED__
        __IMachineGlobalObjectTable_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IMachineGlobalObjectTable:IID
        ;[...]
        COM_INTERFACE_BEG IMachineGlobalObjectTable, IUnknown, <26d709ac-f70b-4421-a96f-d2878fafb00d>
          COM_MTD_STD RegisterObject, REFCLSID, LPCWSTR, ptr IUnknown, ptr MachineGlobalObjectTableRegistrationToken
          COM_MTD_STD GetObject, REFCLSID, LPCWSTR, REFIID, ptr ptr
          COM_MTD_STD RevokeObject, MachineGlobalObjectTableRegistrationToken
        COM_INTERFACE_END
      endif
    endif
    ifndef _OBJIDLBASE_
    _OBJIDLBASE_ equ <>
    endif
  endif
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0054_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0054_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IMallocSpy_INTERFACE_DEFINED__
      __IMallocSpy_INTERFACE_DEFINED__ equ <>
      LPMALLOCSPY typedef ptr IMallocSpy
      externdef IID_IMallocSpy:IID
      ;[...]
      COM_INTERFACE_BEG IMallocSpy, IUnknown, <0000001d-0000-0000-C000-000000000046>
        COM_MTD_STD PreAlloc, SIZE_T
        COM_MTD_STD PostAlloc, ptr
        COM_MTD_STD PreFree, ptr, BOOL
        COM_MTD_STD PostFree, BOOL
        COM_MTD_STD PreRealloc, ptr, SIZE_T, ptr ptr, BOOL
        COM_MTD_STD PostRealloc, ptr, BOOL
        COM_MTD_STD PreGetSize, ptr, BOOL
        COM_MTD_STD PostGetSize, SIZE_T, BOOL
        COM_MTD_STD PreDidAlloc, ptr, BOOL
        COM_MTD_STD PostDidAlloc, ptr, BOOL, SDWORD
        COM_MTD_STD PreHeapMinimize
        COM_MTD_STD PostHeapMinimize
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0055_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0055_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IBindCtx_INTERFACE_DEFINED__
      __IBindCtx_INTERFACE_DEFINED__ equ <>
      LPBC typedef ptr IBindCtx
      LPBINDCTX typedef ptr IBindCtx
      ;[...]
      BIND_OPTS struct @Align
        cbStruct DWORD ?
        grfFlags DWORD ?
        grfMode DWORD ?
        dwTickCountDeadline DWORD ?
      BIND_OPTS ends
      tagBIND_OPTS typedef BIND_OPTS
      LPBIND_OPTS typedef ptr BIND_OPTS
      BIND_OPTS2 struct @Align
        cbStruct DWORD ?
        grfFlags DWORD ?
        grfMode DWORD ?
        dwTickCountDeadline DWORD ?
        dwTrackFlags DWORD ?
        dwClassContext DWORD ?
        locale LCID ?
        pServerInfo POINTER ?
      BIND_OPTS2 ends
      tagBIND_OPTS2 typedef BIND_OPTS2
      LPBIND_OPTS2 typedef ptr BIND_OPTS2
      BIND_OPTS3 struct @Align
        cbStruct DWORD ?
        grfFlags DWORD ?
        grfMode DWORD ?
        dwTickCountDeadline DWORD ?
        dwTrackFlags DWORD ?
        dwClassContext DWORD ?
        locale LCID ?
        pServerInfo POINTER ?
        hwnd HWND ?
      BIND_OPTS3 ends
      tagBIND_OPTS3 typedef BIND_OPTS3
      LPBIND_OPTS3 typedef ptr BIND_OPTS3
      BIND_FLAGS typedef SDWORD
      BIND_MAYBOTHERUSER equ 1
      BIND_JUSTTESTEXISTENCE equ 2
      tagBIND_FLAGS typedef BIND_FLAGS

      externdef IID_IBindCtx:IID
      COM_INTERFACE_BEG IBindCtx, IUnknown, <0000000e-0000-0000-C000-000000000046>
        COM_MTD_STD RegisterObjectBound, ptr IUnknown
        COM_MTD_STD RevokeObjectBound, ptr IUnknown
        COM_MTD_STD ReleaseBoundObjects
        COM_MTD_STD SetBindOptions, ptr BIND_OPTS
        COM_MTD_STD GetBindOptions, ptr BIND_OPTS
        COM_MTD_STD GetRunningObjectTable, ptr ptr IRunningObjectTable
        COM_MTD_STD RegisterObjectParam, LPOLESTR, ptr IUnknown
        COM_MTD_STD GetObjectParam, LPOLESTR, ptr ptr IUnknown
        COM_MTD_STD EnumObjectParam, ptr ptr IEnumString
        COM_MTD_STD RevokeObjectParam, LPOLESTR
      COM_INTERFACE_END
      @ProtoOnce IBindCtx_RemoteSetBindOptions_Proxy, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS2>
      @ProtoOnce IBindCtx_RemoteSetBindOptions_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IBindCtx_RemoteGetBindOptions_Proxy, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS2>
      @ProtoOnce IBindCtx_RemoteGetBindOptions_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IEnumMoniker_INTERFACE_DEFINED__
      __IEnumMoniker_INTERFACE_DEFINED__ equ <>
      LPENUMMONIKER typedef ptr IEnumMoniker
      externdef IID_IEnumMoniker:IID
      ;[...]
      COM_INTERFACE_BEG IEnumMoniker, IUnknown, <00000102-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr ptr IMoniker, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumMoniker
      COM_INTERFACE_END
      @ProtoOnce IEnumMoniker_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumMoniker, :ULONG, :ptr ptr IMoniker, :ptr ULONG>
      @ProtoOnce IEnumMoniker_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0057_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0057_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IRunnableObject_INTERFACE_DEFINED__
      __IRunnableObject_INTERFACE_DEFINED__ equ <>
      LPRUNNABLEOBJECT typedef ptr IRunnableObject
      externdef IID_IRunnableObject:IID
      ;[...]
      COM_INTERFACE_BEG IRunnableObject, IUnknown, <00000126-0000-0000-C000-000000000046>
        COM_MTD_STD GetRunningClass, LPCLSID
        COM_MTD_STD Run, LPBINDCTX
        COM_MTD_STD IsRunning
        COM_MTD_STD LockRunning, BOOL, BOOL
        COM_MTD_STD SetContainedObject, BOOL
      COM_INTERFACE_END
      @ProtoOnce IRunnableObject_RemoteIsRunning_Proxy, <WIN_STD_CALL_CONV :ptr IRunnableObject>
      @ProtoOnce IRunnableObject_RemoteIsRunning_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IRunningObjectTable_INTERFACE_DEFINED__
      __IRunningObjectTable_INTERFACE_DEFINED__ equ <>
      LPRUNNINGOBJECTTABLE typedef ptr IRunningObjectTable
      externdef IID_IRunningObjectTable:IID
      ;[...]
      COM_INTERFACE_BEG IRunningObjectTable, IUnknown, <00000010-0000-0000-C000-000000000046>
        COM_MTD_STD Register, DWORD, ptr IUnknown, ptr IMoniker, ptr DWORD
        COM_MTD_STD Revoke, DWORD
        COM_MTD_STD IsRunning, ptr IMoniker
        COM_MTD_STD GetObject, ptr IMoniker, ptr ptr IUnknown
        COM_MTD_STD NoteChangeTime, DWORD, ptr FILETIME
        COM_MTD_STD GetTimeOfLastChange, ptr IMoniker, ptr FILETIME
        COM_MTD_STD EnumRunning, ptr ptr IEnumMoniker
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0059_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0059_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersist_INTERFACE_DEFINED__
      __IPersist_INTERFACE_DEFINED__ equ <>
      LPPERSIST typedef ptr IPersist
      externdef IID_IPersist:IID
      ;[...]
      COM_INTERFACE_BEG IPersist, IUnknown, <0000010c-0000-0000-C000-000000000046>
        COM_MTD_STD GetClassID, ptr CLSID
      COM_INTERFACE_END
    endif
    ifndef __IPersistStream_INTERFACE_DEFINED__
      __IPersistStream_INTERFACE_DEFINED__ equ <>
      LPPERSISTSTREAM typedef ptr IPersistStream
      externdef IID_IPersistStream:IID
      ;[...]
      COM_INTERFACE_BEG IPersistStream, IPersist, <00000109-0000-0000-C000-000000000046>
        COM_MTD_STD IsDirty
        COM_MTD_STD Load, ptr IStream
        COM_MTD_STD Save, ptr IStream, BOOL
        COM_MTD_STD GetSizeMax, ptr ULARGE_INTEGER
      COM_INTERFACE_END
    endif
    ifndef __IMoniker_INTERFACE_DEFINED__
      __IMoniker_INTERFACE_DEFINED__ equ <>
      LPMONIKER typedef ptr IMoniker
      MKSYS typedef SDWORD
      MKSYS_NONE equ 0
      MKSYS_GENERICCOMPOSITE equ 1
      MKSYS_FILEMONIKER equ 2
      MKSYS_ANTIMONIKER equ 3
      MKSYS_ITEMMONIKER equ 4
      MKSYS_POINTERMONIKER equ 5
      MKSYS_CLASSMONIKER equ 7
      MKSYS_OBJREFMONIKER equ 8
      MKSYS_SESSIONMONIKER equ 9
      MKSYS_LUAMONIKER equ 10
      tagMKSYS typedef MKSYS

      MKRREDUCE typedef SDWORD
      MKRREDUCE_ONE equ (3 shl 16)
      MKRREDUCE_TOUSER equ (2 shl 16)
      MKRREDUCE_THROUGHUSER equ (1 shl 16)
      MKRREDUCE_ALL equ 0
      tagMKREDUCE typedef MKRREDUCE

      externdef IID_IMoniker:IID
      ;[...]
      COM_INTERFACE_BEG IMoniker, IPersistStream, <0000000f-0000-0000-C000-000000000046>
        COM_MTD_STD BindToObject, ptr IBindCtx, ptr IMoniker, REFIID, ptr ptr
        COM_MTD_STD BindToStorage, ptr IBindCtx, ptr IMoniker, REFIID, ptr ptr
        COM_MTD_STD Reduce, ptr IBindCtx, DWORD, ptr ptr IMoniker, ptr ptr IMoniker
        COM_MTD_STD ComposeWith, ptr IMoniker, BOOL, ptr ptr IMoniker
        COM_MTD_STD Enum, BOOL, ptr ptr IEnumMoniker
        COM_MTD_STD IsEqual, ptr IMoniker
        COM_MTD_STD Hash, ptr DWORD
        COM_MTD_STD IsRunning, ptr IBindCtx, ptr IMoniker, ptr IMoniker
        COM_MTD_STD GetTimeOfLastChange, ptr IBindCtx, ptr IMoniker, ptr FILETIME
        COM_MTD_STD Inverse, ptr ptr IMoniker
        COM_MTD_STD CommonPrefixWith, ptr IMoniker, ptr ptr IMoniker
        COM_MTD_STD RelativePathTo, ptr IMoniker, ptr ptr IMoniker
        COM_MTD_STD GetDisplayName, ptr IBindCtx, ptr IMoniker, ptr LPOLESTR
        COM_MTD_STD ParseDisplayName, ptr IBindCtx, ptr IMoniker, LPOLESTR, ptr ULONG, ptr ptr IMoniker
        COM_MTD_STD IsSystemMoniker, ptr DWORD
      COM_INTERFACE_END
      @ProtoOnce IMoniker_RemoteBindToObject_Proxy, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr IUnknown>
      @ProtoOnce IMoniker_RemoteBindToObject_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IMoniker_RemoteBindToStorage_Proxy, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr IUnknown>
      @ProtoOnce IMoniker_RemoteBindToStorage_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0062_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0062_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IROTData_INTERFACE_DEFINED__
      __IROTData_INTERFACE_DEFINED__ equ <>
      externdef IID_IROTData:IID
      ;[...]
      COM_INTERFACE_BEG IROTData, IUnknown, <f29f6bc0-5021-11ce-aa15-00006901293f>
        COM_MTD_STD GetComparisonData, ptr byte, ULONG, ptr ULONG
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0063_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0063_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumSTATSTG_INTERFACE_DEFINED__
      __IEnumSTATSTG_INTERFACE_DEFINED__ equ <>
      LPENUMSTATSTG typedef ptr IEnumSTATSTG
      externdef IID_IEnumSTATSTG:IID
      ;[...]
      COM_INTERFACE_BEG IEnumSTATSTG, IUnknown, <0000000d-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr STATSTG, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumSTATSTG
      COM_INTERFACE_END
      @ProtoOnce IEnumSTATSTG_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATSTG, :ULONG, :ptr STATSTG, :ptr ULONG>
      @ProtoOnce IEnumSTATSTG_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IStorage_INTERFACE_DEFINED__
      __IStorage_INTERFACE_DEFINED__ equ <>
      LPSTORAGE typedef ptr IStorage
      RemSNB struct @Align
        ulCntStr ULONG ?
        ulCntChar ULONG ?
        rgString OLECHAR 1 dup (?)
      RemSNB ends
      tagRemSNB typedef RemSNB
      wireSNB typedef ptr RemSNB
      SNB typedef ptr LPOLESTR
      externdef IID_IStorage:IID
      ;[...]
      COM_INTERFACE_BEG IStorage, IUnknown, <0000000b-0000-0000-C000-000000000046>
        COM_MTD_STD CreateStream, ptr OLECHAR, DWORD, DWORD, DWORD, ptr ptr IStream
        COM_MTD_STD OpenStream, ptr OLECHAR, ptr, DWORD, DWORD, ptr ptr IStream
        COM_MTD_STD CreateStorage, ptr OLECHAR, DWORD, DWORD, DWORD, ptr ptr IStorage
        COM_MTD_STD OpenStorage, ptr OLECHAR, ptr IStorage, DWORD, SNB, DWORD, ptr ptr IStorage
        COM_MTD_STD CopyTo, DWORD, ptr IID, SNB, ptr IStorage
        COM_MTD_STD MoveElementTo, ptr OLECHAR, ptr IStorage, ptr OLECHAR, DWORD
        COM_MTD_STD Commit, DWORD
        COM_MTD_STD Revert
        COM_MTD_STD EnumElements, DWORD, ptr, DWORD, ptr ptr IEnumSTATSTG
        COM_MTD_STD DestroyElement, ptr OLECHAR
        COM_MTD_STD RenameElement, ptr OLECHAR, ptr OLECHAR
        COM_MTD_STD SetElementTimes, ptr OLECHAR, ptr FILETIME, ptr FILETIME, ptr FILETIME
        COM_MTD_STD SetClass, REFCLSID
        COM_MTD_STD SetStateBits, DWORD, DWORD
        COM_MTD_STD Stat, ptr STATSTG, DWORD
      COM_INTERFACE_END
      @ProtoOnce IStorage_RemoteOpenStream_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :ptr OLECHAR, :ULONG, :ptr byte, :DWORD, :DWORD, :ptr ptr IStream>
      @ProtoOnce IStorage_RemoteOpenStream_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IStorage_RemoteCopyTo_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ptr IID, :SNB, :ptr IStorage>
      @ProtoOnce IStorage_RemoteCopyTo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IStorage_RemoteEnumElements_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ULONG, :ptr byte, :DWORD, :ptr ptr IEnumSTATSTG>
      @ProtoOnce IStorage_RemoteEnumElements_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0065_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0065_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersistFile_INTERFACE_DEFINED__
      __IPersistFile_INTERFACE_DEFINED__ equ <>
      LPPERSISTFILE typedef ptr IPersistFile
      externdef IID_IPersistFile:IID
      ;[...]
      COM_INTERFACE_BEG IPersistFile, IPersist, <0000010b-0000-0000-C000-000000000046>
        COM_MTD_STD IsDirty
        COM_MTD_STD Load, LPCOLESTR, DWORD
        COM_MTD_STD Save, LPCOLESTR, BOOL
        COM_MTD_STD SaveCompleted, LPCOLESTR
        COM_MTD_STD GetCurFile, ptr LPOLESTR
      COM_INTERFACE_END
    endif
    ifndef __IPersistStorage_INTERFACE_DEFINED__
      __IPersistStorage_INTERFACE_DEFINED__ equ <>
      LPPERSISTSTORAGE typedef ptr IPersistStorage
      externdef IID_IPersistStorage:IID
      ;[...]
      COM_INTERFACE_BEG IPersistStorage, IPersist, <0000010a-0000-0000-C000-000000000046>
        COM_MTD_STD IsDirty
        COM_MTD_STD InitNew, ptr IStorage
        COM_MTD_STD Load, ptr IStorage
        COM_MTD_STD Save, ptr IStorage, BOOL
        COM_MTD_STD SaveCompleted, ptr IStorage
        COM_MTD_STD HandsOffStorage
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0067_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0067_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ILockBytes_INTERFACE_DEFINED__
      __ILockBytes_INTERFACE_DEFINED__ equ <>
      LPLOCKBYTES typedef ptr ILockBytes
      externdef IID_ILockBytes:IID
      ;[...]
      COM_INTERFACE_BEG ILockBytes, IUnknown, <0000000a-0000-0000-C000-000000000046>
        COM_MTD_STD ReadAt, ULARGE_INTEGER, ptr, ULONG, ptr ULONG
        COM_MTD_STD WriteAt, ULARGE_INTEGER, ptr, ULONG, ptr ULONG
        COM_MTD_STD Flush
        COM_MTD_STD SetSize, ULARGE_INTEGER
        COM_MTD_STD LockRegion, ULARGE_INTEGER, ULARGE_INTEGER, DWORD
        COM_MTD_STD UnlockRegion, ULARGE_INTEGER, ULARGE_INTEGER, DWORD
        COM_MTD_STD Stat, ptr STATSTG, DWORD
      COM_INTERFACE_END
      @ProtoOnce ILockBytes_RemoteReadAt_Proxy, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
      @ProtoOnce ILockBytes_RemoteReadAt_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ILockBytes_RemoteWriteAt_Proxy, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
      @ProtoOnce ILockBytes_RemoteWriteAt_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IEnumFORMATETC_INTERFACE_DEFINED__
      __IEnumFORMATETC_INTERFACE_DEFINED__ equ <>
      LPENUMFORMATETC typedef ptr IEnumFORMATETC
      DVTARGETDEVICE struct @Align
        tdSize DWORD ?
        tdDriverNameOffset WORD ?
        tdDeviceNameOffset WORD ?
        tdPortNameOffset WORD ?
        tdExtDevmodeOffset WORD ?
        tdData BYTE 1 dup (?)
      DVTARGETDEVICE ends
      tagDVTARGETDEVICE typedef DVTARGETDEVICE
      LPCLIPFORMAT typedef ptr CLIPFORMAT
      FORMATETC struct @Align
        cfFormat CLIPFORMAT ?
        ptd POINTER ?
        dwAspect DWORD ?
        lindex LONG ?
        tymed DWORD ?
      FORMATETC ends
      tagFORMATETC typedef FORMATETC
      LPFORMATETC typedef ptr FORMATETC
      externdef IID_IEnumFORMATETC:IID
      ;[...]
      COM_INTERFACE_BEG IEnumFORMATETC, IUnknown, <00000103-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr FORMATETC, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumFORMATETC
      COM_INTERFACE_END
      @ProtoOnce IEnumFORMATETC_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumFORMATETC, :ULONG, :ptr FORMATETC, :ptr ULONG>
      @ProtoOnce IEnumFORMATETC_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IEnumSTATDATA_INTERFACE_DEFINED__
      __IEnumSTATDATA_INTERFACE_DEFINED__ equ <>
      LPENUMSTATDATA typedef ptr IEnumSTATDATA
      ADVF typedef SDWORD
      ADVF_NODATA equ 1
      ADVF_PRIMEFIRST equ 2
      ADVF_ONLYONCE equ 4
      ADVF_DATAONSTOP equ 64
      ADVFCACHE_NOHANDLER equ 8
      ADVFCACHE_FORCEBUILTIN equ 16
      ADVFCACHE_ONSAVE equ 32
      tagADVF typedef ADVF

      STATDATA struct @Align
        formatetc FORMATETC <>
        advf DWORD ?
        pAdvSink POINTER ?
        dwConnection DWORD ?
      STATDATA ends
      tagSTATDATA typedef STATDATA
      LPSTATDATA typedef ptr STATDATA
      externdef IID_IEnumSTATDATA:IID
      ;[...]
      COM_INTERFACE_BEG IEnumSTATDATA, IUnknown, <00000105-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr STATDATA, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumSTATDATA
      COM_INTERFACE_END
      @ProtoOnce IEnumSTATDATA_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATDATA, :ULONG, :ptr STATDATA, :ptr ULONG>
      @ProtoOnce IEnumSTATDATA_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IRootStorage_INTERFACE_DEFINED__
      __IRootStorage_INTERFACE_DEFINED__ equ <>
      LPROOTSTORAGE typedef ptr IRootStorage
      externdef IID_IRootStorage:IID
      ;[...]
      COM_INTERFACE_BEG IRootStorage, IUnknown, <00000012-0000-0000-C000-000000000046>
        COM_MTD_STD SwitchToFile, LPOLESTR
      COM_INTERFACE_END
    endif
    ifndef __IAdviseSink_INTERFACE_DEFINED__
      __IAdviseSink_INTERFACE_DEFINED__ equ <>
      LPADVISESINK typedef ptr IAdviseSink
      TYMED typedef SDWORD
      TYMED_HGLOBAL equ 1
      TYMED_FILE equ 2
      TYMED_ISTREAM equ 4
      TYMED_ISTORAGE equ 8
      TYMED_GDI equ 16
      TYMED_MFPICT equ 32
      TYMED_ENHMF equ 64
      TYMED_NULL equ 0
      tagTYMED typedef TYMED

      RemSTGMEDIUM struct @Align
        tymed DWORD ?
        dwHandleType DWORD ?
        pData ULONG ?
        pUnkForRelease ULONG ?
        cbData ULONG ?
        data byte 1 dup (?)
      RemSTGMEDIUM ends
      tagRemSTGMEDIUM typedef RemSTGMEDIUM
      ;[...]
      ifdef NONAMELESSUNION
        uSTGMEDIUM struct @Align
          tymed DWORD ?
          align TARGET_BITNESS/8
          union u
            hBitmap HBITMAP ?
            hMetaFilePict HMETAFILEPICT ?
            hEnhMetaFile HENHMETAFILE ?
            hGlobal HGLOBAL ?
            lpszFileName LPOLESTR ?
            pstm POINTER ?
            pstg POINTER ?
          ends
          pUnkForRelease POINTER ?
        uSTGMEDIUM ends
        tagSTGMEDIUM typedef uSTGMEDIUM
      else
        uSTGMEDIUM struct @Align
          tymed DWORD ?
          align TARGET_BITNESS/8
          union
            hBitmap HBITMAP ?
            hMetaFilePict HMETAFILEPICT ?
            hEnhMetaFile HENHMETAFILE ?
            hGlobal HGLOBAL ?
            lpszFileName LPOLESTR ?
            pstm POINTER ?
            pstg POINTER ?
          ends
          pUnkForRelease POINTER ?
        uSTGMEDIUM ends
        tagSTGMEDIUM typedef uSTGMEDIUM
      endif
      GDI_OBJECT struct @Align
        ObjectType DWORD ?
        union u
          hBitmap wireHBITMAP ?
          hPalette wireHPALETTE ?
          hGeneric wireHGLOBAL ?
        ends
      GDI_OBJECT ends
      _GDI_OBJECT typedef GDI_OBJECT
      userSTGMEDIUM struct @Align
        struct
          tymed DWORD ?
          union u
            hMetaFilePict wireHMETAFILEPICT ?
            hHEnhMetaFile wireHENHMETAFILE ?
            hGdiHandle POINTER ?
            hGlobal wireHGLOBAL ?
            lpszFileName LPOLESTR ?
            pstm POINTER ?
            pstg POINTER ?
          ends
        ends
        pUnkForRelease POINTER ?
      userSTGMEDIUM ends
      _userSTGMEDIUM typedef userSTGMEDIUM
      wireSTGMEDIUM typedef ptr userSTGMEDIUM
      STGMEDIUM typedef uSTGMEDIUM
      wireASYNC_STGMEDIUM typedef ptr userSTGMEDIUM
      ASYNC_STGMEDIUM typedef STGMEDIUM
      LPSTGMEDIUM typedef ptr STGMEDIUM
      userFLAG_STGMEDIUM struct @Align
        ContextFlags LONG ?
        fPassOwnership LONG ?
        Stgmed userSTGMEDIUM <>
      userFLAG_STGMEDIUM ends
      _userFLAG_STGMEDIUM typedef userFLAG_STGMEDIUM
      wireFLAG_STGMEDIUM typedef ptr userFLAG_STGMEDIUM
      FLAG_STGMEDIUM struct @Align
        ContextFlags LONG ?
        fPassOwnership LONG ?
        Stgmed STGMEDIUM <>
      FLAG_STGMEDIUM ends
      _FLAG_STGMEDIUM typedef FLAG_STGMEDIUM
      externdef IID_IAdviseSink:IID
      ;[...]
      COM_INTERFACE_BEG IAdviseSink, IUnknown, <0000010f-0000-0000-C000-000000000046>
        COM_MTD_STD OnDataChange, ptr FORMATETC, ptr STGMEDIUM
        COM_MTD_STD OnViewChange, DWORD, LONG
        COM_MTD_STD OnRename, ptr IMoniker
        COM_MTD_STD OnSave
        COM_MTD_STD OnClose
      COM_INTERFACE_END
      @ProtoOnce IAdviseSink_RemoteOnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr FORMATETC, :ptr ASYNC_STGMEDIUM>
      @ProtoOnce IAdviseSink_RemoteOnDataChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IAdviseSink_RemoteOnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :DWORD, :LONG>
      @ProtoOnce IAdviseSink_RemoteOnViewChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IAdviseSink_RemoteOnRename_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr IMoniker>
      @ProtoOnce IAdviseSink_RemoteOnRename_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IAdviseSink_RemoteOnSave_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink>
      @ProtoOnce IAdviseSink_RemoteOnSave_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IAdviseSink_RemoteOnClose_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink>
      @ProtoOnce IAdviseSink_RemoteOnClose_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __AsyncIAdviseSink_INTERFACE_DEFINED__
      __AsyncIAdviseSink_INTERFACE_DEFINED__ equ <>
      externdef IID_AsyncIAdviseSink:IID
      ;[...]
      COM_INTERFACE_BEG AsyncIAdviseSink, IUnknown, <00000150-0000-0000-C000-000000000046>
        COM_MTD_STD Begin_OnDataChange, ptr FORMATETC, ptr STGMEDIUM
        COM_MTD_STD Finish_OnDataChange
        COM_MTD_STD Begin_OnViewChange, DWORD, LONG
        COM_MTD_STD Finish_OnViewChange
        COM_MTD_STD Begin_OnRename, ptr IMoniker
        COM_MTD_STD Finish_OnRename
        COM_MTD_STD Begin_OnSave
        COM_MTD_STD Finish_OnSave
        COM_MTD_STD Begin_OnClose
        COM_MTD_STD Finish_OnClose
      COM_INTERFACE_END
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr FORMATETC, :ptr ASYNC_STGMEDIUM>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnDataChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnDataChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :DWORD, :LONG>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnViewChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnViewChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnRename_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr IMoniker>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnRename_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnRename_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnRename_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnSave_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnSave_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnSave_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnSave_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnClose_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Begin_RemoteOnClose_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnClose_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
      @ProtoOnce AsyncIAdviseSink_Finish_RemoteOnClose_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0072_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0072_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IAdviseSink2_INTERFACE_DEFINED__
      __IAdviseSink2_INTERFACE_DEFINED__ equ <>
      LPADVISESINK2 typedef ptr IAdviseSink2
      externdef IID_IAdviseSink2:IID
      ;[...]
      COM_INTERFACE_BEG IAdviseSink2, IAdviseSink, <00000125-0000-0000-C000-000000000046>
        COM_MTD_STD OnLinkSrcChange, ptr IMoniker
      COM_INTERFACE_END
      @ProtoOnce IAdviseSink2_RemoteOnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink2, :ptr IMoniker>
      @ProtoOnce IAdviseSink2_RemoteOnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __AsyncIAdviseSink2_INTERFACE_DEFINED__
      __AsyncIAdviseSink2_INTERFACE_DEFINED__ equ <>
      externdef IID_AsyncIAdviseSink2:IID
      ;[...]
      COM_INTERFACE_BEG AsyncIAdviseSink2, AsyncIAdviseSink, <00000151-0000-0000-C000-000000000046>
        COM_MTD_STD Begin_OnLinkSrcChange, ptr IMoniker
        COM_MTD_STD Finish_OnLinkSrcChange
      COM_INTERFACE_END
      @ProtoOnce AsyncIAdviseSink2_Begin_RemoteOnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2, :ptr IMoniker>
      @ProtoOnce AsyncIAdviseSink2_Begin_RemoteOnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce AsyncIAdviseSink2_Finish_RemoteOnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2>
      @ProtoOnce AsyncIAdviseSink2_Finish_RemoteOnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0073_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0073_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDataObject_INTERFACE_DEFINED__
      __IDataObject_INTERFACE_DEFINED__ equ <>
      LPDATAOBJECT typedef ptr IDataObject
      DATADIR typedef SDWORD
      DATADIR_GET equ 1
      DATADIR_SET equ 2
      tagDATADIR typedef DATADIR

      externdef IID_IDataObject:IID
      ;[...]
      COM_INTERFACE_BEG IDataObject, IUnknown, <0000010e-0000-0000-C000-000000000046>
        COM_MTD_STD GetData, ptr FORMATETC, ptr STGMEDIUM
        COM_MTD_STD GetDataHere, ptr FORMATETC, ptr STGMEDIUM
        COM_MTD_STD QueryGetData, ptr FORMATETC
        COM_MTD_STD GetCanonicalFormatEtc, ptr FORMATETC, ptr FORMATETC
        COM_MTD_STD SetData, ptr FORMATETC, ptr STGMEDIUM, BOOL
        COM_MTD_STD EnumFormatEtc, DWORD, ptr ptr IEnumFORMATETC
        COM_MTD_STD DAdvise, ptr FORMATETC, DWORD, ptr IAdviseSink, ptr DWORD
        COM_MTD_STD DUnadvise, DWORD
        COM_MTD_STD EnumDAdvise, ptr ptr IEnumSTATDATA
      COM_INTERFACE_END
      @ProtoOnce IDataObject_RemoteGetData_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
      @ProtoOnce IDataObject_RemoteGetData_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IDataObject_RemoteGetDataHere_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
      @ProtoOnce IDataObject_RemoteGetDataHere_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IDataObject_RemoteSetData_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr FLAG_STGMEDIUM, :BOOL>
      @ProtoOnce IDataObject_RemoteSetData_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_objidl_0000_0074_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0074_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDataAdviseHolder_INTERFACE_DEFINED__
      __IDataAdviseHolder_INTERFACE_DEFINED__ equ <>
      LPDATAADVISEHOLDER typedef ptr IDataAdviseHolder
      externdef IID_IDataAdviseHolder:IID
      ;[...]
      COM_INTERFACE_BEG IDataAdviseHolder, IUnknown, <00000110-0000-0000-C000-000000000046>
        COM_MTD_STD Advise, ptr IDataObject, ptr FORMATETC, DWORD, ptr IAdviseSink, ptr DWORD
        COM_MTD_STD Unadvise, DWORD
        COM_MTD_STD EnumAdvise, ptr ptr IEnumSTATDATA
        COM_MTD_STD SendOnDataChange, ptr IDataObject, DWORD, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IMessageFilter_INTERFACE_DEFINED__
      __IMessageFilter_INTERFACE_DEFINED__ equ <>
      LPMESSAGEFILTER typedef ptr IMessageFilter
      CALLTYPE typedef SDWORD
      CALLTYPE_TOPLEVEL equ 1
      CALLTYPE_NESTED equ 2
      CALLTYPE_ASYNC equ 3
      CALLTYPE_TOPLEVEL_CALLPENDING equ 4
      CALLTYPE_ASYNC_CALLPENDING equ 5
      tagCALLTYPE typedef CALLTYPE

      SERVERCALL typedef SDWORD
      SERVERCALL_ISHANDLED equ 0
      SERVERCALL_REJECTED equ 1
      SERVERCALL_RETRYLATER equ 2
      tagSERVERCALL typedef SERVERCALL

      PENDINGTYPE typedef SDWORD
      PENDINGTYPE_TOPLEVEL equ 1
      PENDINGTYPE_NESTED equ 2
      tagPENDINGTYPE typedef PENDINGTYPE

      PENDINGMSG typedef SDWORD
      PENDINGMSG_CANCELCALL equ 0
      PENDINGMSG_WAITNOPROCESS equ 1
      PENDINGMSG_WAITDEFPROCESS equ 2
      tagPENDINGMSG typedef PENDINGMSG

      INTERFACEINFO struct @Align
        pUnk POINTER ?
        iid IID <>
        wMethod WORD ?
      INTERFACEINFO ends
      tagINTERFACEINFO typedef INTERFACEINFO
      LPINTERFACEINFO typedef ptr INTERFACEINFO
      externdef IID_IMessageFilter:IID
      ;[...]
      COM_INTERFACE_BEG IMessageFilter, IUnknown, <00000016-0000-0000-C000-000000000046>
        COM_MTD_STD HandleInComingCall, DWORD, HTASK, DWORD, LPINTERFACEINFO
        COM_MTD_STD RetryRejectedCall, HTASK, DWORD, DWORD
        COM_MTD_STD MessagePending, HTASK, DWORD, DWORD
      COM_INTERFACE_END
    endif
    externdef FMTID_SummaryInformation:FMTID
    externdef FMTID_DocSummaryInformation:FMTID
    externdef FMTID_UserDefinedProperties:FMTID
    externdef FMTID_DiscardableInformation:FMTID
    externdef FMTID_ImageSummaryInformation:FMTID
    externdef FMTID_AudioSummaryInformation:FMTID
    externdef FMTID_VideoSummaryInformation:FMTID
    externdef FMTID_MediaFileSummaryInformation:FMTID
    externdef __MIDL_itf_objidl_0000_0076_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0076_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IClassActivator_INTERFACE_DEFINED__
      __IClassActivator_INTERFACE_DEFINED__ equ <>
      externdef IID_IClassActivator:IID
      ;[...]
      COM_INTERFACE_BEG IClassActivator, IUnknown, <00000140-0000-0000-C000-000000000046>
        COM_MTD_STD GetClassObject, REFCLSID, DWORD, LCID, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0077_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0077_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFillLockBytes_INTERFACE_DEFINED__
      __IFillLockBytes_INTERFACE_DEFINED__ equ <>
      externdef IID_IFillLockBytes:IID
      ;[...]
      COM_INTERFACE_BEG IFillLockBytes, IUnknown, <99caf010-415e-11cf-8814-00aa00b569f5>
        COM_MTD_STD FillAppend, ptr, ULONG, ptr ULONG
        COM_MTD_STD FillAt, ULARGE_INTEGER, ptr, ULONG, ptr ULONG
        COM_MTD_STD SetFillSize, ULARGE_INTEGER
        COM_MTD_STD Terminate, BOOL
      COM_INTERFACE_END
      @ProtoOnce IFillLockBytes_RemoteFillAppend_Proxy, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ptr byte, :ULONG, :ptr ULONG>
      @ProtoOnce IFillLockBytes_RemoteFillAppend_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IFillLockBytes_RemoteFillAt_Proxy, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
      @ProtoOnce IFillLockBytes_RemoteFillAt_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0078_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0078_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IProgressNotify_INTERFACE_DEFINED__
      __IProgressNotify_INTERFACE_DEFINED__ equ <>
      externdef IID_IProgressNotify:IID
      ;[...]
      COM_INTERFACE_BEG IProgressNotify, IUnknown, <a9d758a0-4617-11cf-95fc-00aa00680db4>
        COM_MTD_STD OnProgress, DWORD, DWORD, BOOL, BOOL
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0079_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0079_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ILayoutStorage_INTERFACE_DEFINED__
      __ILayoutStorage_INTERFACE_DEFINED__ equ <>
      StorageLayout struct @Align
        LayoutType DWORD ?
        pwcsElementName POINTER ?
        cOffset LARGE_INTEGER <>
        cBytes LARGE_INTEGER <>
      StorageLayout ends
      tagStorageLayout typedef StorageLayout
      externdef IID_ILayoutStorage:IID
      ;[...]
      COM_INTERFACE_BEG ILayoutStorage, IUnknown, <0e6d4d90-6738-11cf-9608-00aa00680db4>
        COM_MTD_STD LayoutScript, ptr StorageLayout, DWORD, DWORD
        COM_MTD_STD BeginMonitor
        COM_MTD_STD EndMonitor
        COM_MTD_STD ReLayoutDocfile, ptr OLECHAR
        COM_MTD_STD ReLayoutDocfileOnILockBytes, ptr ILockBytes
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0080_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0080_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IBlockingLock_INTERFACE_DEFINED__
      __IBlockingLock_INTERFACE_DEFINED__ equ <>
      externdef IID_IBlockingLock:IID
      ;[...]
      COM_INTERFACE_BEG IBlockingLock, IUnknown, <30f3d47a-6447-11d1-8e3c-00c04fb9386d>
        COM_MTD_STD Lock_, DWORD
        COM_MTD_STD Unlock
      COM_INTERFACE_END
    endif
    ifndef __ITimeAndNoticeControl_INTERFACE_DEFINED__
      __ITimeAndNoticeControl_INTERFACE_DEFINED__ equ <>
      externdef IID_ITimeAndNoticeControl:IID
      ;[...]
      COM_INTERFACE_BEG ITimeAndNoticeControl, IUnknown, <bc0bf6ae-8878-11d1-83e9-00c04fc2c6d4>
        COM_MTD_STD SuppressChanges, DWORD, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IOplockStorage_INTERFACE_DEFINED__
      __IOplockStorage_INTERFACE_DEFINED__ equ <>
      externdef IID_IOplockStorage:IID
      ;[...]
      COM_INTERFACE_BEG IOplockStorage, IUnknown, <8d19c834-8879-11d1-83e9-00c04fc2c6d4>
        COM_MTD_STD CreateStorageEx, LPCWSTR, DWORD, DWORD, DWORD, REFIID, ptr ptr
        COM_MTD_STD OpenStorageEx, LPCWSTR, DWORD, DWORD, DWORD, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0083_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0083_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDirectWriterLock_INTERFACE_DEFINED__
      __IDirectWriterLock_INTERFACE_DEFINED__ equ <>
      externdef IID_IDirectWriterLock:IID
      ;[...]
      COM_INTERFACE_BEG IDirectWriterLock, IUnknown, <0e6d4d92-6738-11cf-9608-00aa00680db4>
        COM_MTD_STD WaitForWriteAccess, DWORD
        COM_MTD_STD ReleaseWriteAccess
        COM_MTD_STD HaveWriteAccess
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0084_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0084_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IUrlMon_INTERFACE_DEFINED__
      __IUrlMon_INTERFACE_DEFINED__ equ <>
      externdef IID_IUrlMon:IID
      ;[...]
      COM_INTERFACE_BEG IUrlMon, IUnknown, <00000026-0000-0000-C000-000000000046>
        COM_MTD_STD AsyncGetClassBits, REFCLSID, LPCWSTR, LPCWSTR, DWORD, DWORD, LPCWSTR, ptr IBindCtx, DWORD, REFIID, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IForegroundTransfer_INTERFACE_DEFINED__
      __IForegroundTransfer_INTERFACE_DEFINED__ equ <>
      externdef IID_IForegroundTransfer:IID
      ;[...]
      COM_INTERFACE_BEG IForegroundTransfer, IUnknown, <00000145-0000-0000-C000-000000000046>
        COM_MTD_STD AllowForegroundTransfer, ptr
      COM_INTERFACE_END
    endif
    ifndef __IThumbnailExtractor_INTERFACE_DEFINED__
      __IThumbnailExtractor_INTERFACE_DEFINED__ equ <>
      externdef IID_IThumbnailExtractor:IID
      ;[...]
      COM_INTERFACE_BEG IThumbnailExtractor, IUnknown, <969dc708-5c76-11d1-8d86-0000f804b057>
        COM_MTD_STD ExtractThumbnail, ptr IStorage, ULONG, ULONG, ptr ULONG, ptr ULONG, ptr HBITMAP
        COM_MTD_STD OnFileUpdated, ptr IStorage
      COM_INTERFACE_END
    endif
    ifndef __IDummyHICONIncluder_INTERFACE_DEFINED__
      __IDummyHICONIncluder_INTERFACE_DEFINED__ equ <>
      externdef IID_IDummyHICONIncluder:IID
      ;[...]
      COM_INTERFACE_BEG IDummyHICONIncluder, IUnknown, <947990de-cc28-11d2-a0f7-00805f858fb1>
        COM_MTD_STD Dummy, HICON, HDC
      COM_INTERFACE_END
    endif
    ApplicationType typedef SDWORD
    ServerApplication equ 0
    LibraryApplication equ (ServerApplication + 1)
    tagApplicationType typedef ApplicationType

    ShutdownType typedef SDWORD
    IdleShutdown equ 0
    ForcedShutdown equ (IdleShutdown + 1)
    tagShutdownType typedef ShutdownType

    externdef __MIDL_itf_objidl_0000_0088_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0088_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IProcessLock_INTERFACE_DEFINED__
      __IProcessLock_INTERFACE_DEFINED__ equ <>
      externdef IID_IProcessLock:IID
      ;[...]
      COM_INTERFACE_BEG IProcessLock, IUnknown, <000001d5-0000-0000-C000-000000000046>
        COM_MTD_STD AddRefOnProcess
        COM_MTD_STD ReleaseRefOnProcess
      COM_INTERFACE_END
    endif
    ifndef __ISurrogateService_INTERFACE_DEFINED__
      __ISurrogateService_INTERFACE_DEFINED__ equ <>
      externdef IID_ISurrogateService:IID
      ;[...]
      COM_INTERFACE_BEG ISurrogateService, IUnknown, <000001d4-0000-0000-C000-000000000046>
        COM_MTD_STD Init, REFGUID, ptr IProcessLock, ptr BOOL
        COM_MTD_STD ApplicationLaunch, REFGUID, ApplicationType
        COM_MTD_STD ApplicationFree, REFGUID
        COM_MTD_STD CatalogRefresh, ULONG
        COM_MTD_STD ProcessShutdown, ShutdownType
      COM_INTERFACE_END
    endif
    if (_WIN32_WINNT ge 0501h)
      externdef __MIDL_itf_objidl_0000_0090_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_objidl_0000_0090_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInitializeSpy_INTERFACE_DEFINED__
        __IInitializeSpy_INTERFACE_DEFINED__ equ <>
        LPINITIALIZESPY typedef ptr IInitializeSpy
        externdef IID_IInitializeSpy:IID
        ;[...]
        COM_INTERFACE_BEG IInitializeSpy, IUnknown, <00000034-0000-0000-C000-000000000046>
          COM_MTD_STD PreInitialize, DWORD, DWORD
          COM_MTD_STD PostInitialize, HRESULT, DWORD, DWORD
          COM_MTD_STD PreUninitialize, DWORD
          COM_MTD_STD PostUninitialize, DWORD
        COM_INTERFACE_END
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_objidl_0000_0091_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objidl_0000_0091_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IApartmentShutdown_INTERFACE_DEFINED__
      __IApartmentShutdown_INTERFACE_DEFINED__ equ <>
      externdef IID_IApartmentShutdown:IID
      ;[...]
      COM_INTERFACE_BEG IApartmentShutdown, IUnknown, <A2F05A09-27A2-42B5-BC0E-AC163EF49D9B>
        COM_MTD_STD OnUninitialize, UINT64
      COM_INTERFACE_END
    endif
  endif
  ;[...]
  externdef __MIDL_itf_objidl_0000_0092_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_objidl_0000_0092_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce ASYNC_STGMEDIUM_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce CLIPFORMAT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLIPFORMAT>
  @ProtoOnce FLAG_STGMEDIUM_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr FLAG_STGMEDIUM>
  @ProtoOnce HBITMAP_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HDC_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HDC>
  @ProtoOnce HDC_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HDC>
  @ProtoOnce HICON_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce SNB_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr SNB>
  @ProtoOnce SNB_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr SNB>
  @ProtoOnce SNB_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr SNB>
  @ProtoOnce SNB_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr SNB>
  @ProtoOnce STGMEDIUM_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce ASYNC_STGMEDIUM_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce CLIPFORMAT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLIPFORMAT>
  @ProtoOnce FLAG_STGMEDIUM_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr FLAG_STGMEDIUM>
  @ProtoOnce FLAG_STGMEDIUM_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr FLAG_STGMEDIUM>
  @ProtoOnce HBITMAP_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HDC_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HDC>
  @ProtoOnce HDC_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HDC>
  @ProtoOnce HICON_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce SNB_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr SNB>
  @ProtoOnce SNB_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr SNB>
  @ProtoOnce SNB_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr SNB>
  @ProtoOnce SNB_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr SNB>
  @ProtoOnce STGMEDIUM_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr STGMEDIUM>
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
  @ProtoOnce IBindCtx_SetBindOptions_Proxy, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS>
  @ProtoOnce IBindCtx_SetBindOptions_Stub, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS2>
  @ProtoOnce IBindCtx_GetBindOptions_Proxy, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS>
  @ProtoOnce IBindCtx_GetBindOptions_Stub, <WIN_STD_CALL_CONV :ptr IBindCtx, :ptr BIND_OPTS2>
  @ProtoOnce IEnumMoniker_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumMoniker, :ULONG, :ptr ptr IMoniker, :ptr ULONG>
  @ProtoOnce IEnumMoniker_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumMoniker, :ULONG, :ptr ptr IMoniker, :ptr ULONG>
  @ProtoOnce IRunnableObject_IsRunning_Proxy, <WIN_STD_CALL_CONV :ptr IRunnableObject>
  @ProtoOnce IRunnableObject_IsRunning_Stub, <WIN_STD_CALL_CONV :ptr IRunnableObject>
  @ProtoOnce IMoniker_BindToObject_Proxy, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr>
  @ProtoOnce IMoniker_BindToObject_Stub, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr IUnknown>
  @ProtoOnce IMoniker_BindToStorage_Proxy, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr>
  @ProtoOnce IMoniker_BindToStorage_Stub, <WIN_STD_CALL_CONV :ptr IMoniker, :ptr IBindCtx, :ptr IMoniker, :REFIID, :ptr ptr IUnknown>
  @ProtoOnce IEnumSTATSTG_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATSTG, :ULONG, :ptr STATSTG, :ptr ULONG>
  @ProtoOnce IEnumSTATSTG_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumSTATSTG, :ULONG, :ptr STATSTG, :ptr ULONG>
  @ProtoOnce IStorage_OpenStream_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :ptr OLECHAR, :ptr, :DWORD, :DWORD, :ptr ptr IStream>
  @ProtoOnce IStorage_OpenStream_Stub, <WIN_STD_CALL_CONV :ptr IStorage, :ptr OLECHAR, :ULONG, :ptr byte, :DWORD, :DWORD, :ptr ptr IStream>
  @ProtoOnce IStorage_CopyTo_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ptr IID, :SNB, :ptr IStorage>
  @ProtoOnce IStorage_CopyTo_Stub, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ptr IID, :SNB, :ptr IStorage>
  @ProtoOnce IStorage_EnumElements_Proxy, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ptr, :DWORD, :ptr ptr IEnumSTATSTG>
  @ProtoOnce IStorage_EnumElements_Stub, <WIN_STD_CALL_CONV :ptr IStorage, :DWORD, :ULONG, :ptr byte, :DWORD, :ptr ptr IEnumSTATSTG>
  @ProtoOnce ILockBytes_ReadAt_Proxy, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce ILockBytes_ReadAt_Stub, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
  @ProtoOnce ILockBytes_WriteAt_Proxy, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce ILockBytes_WriteAt_Stub, <WIN_STD_CALL_CONV :ptr ILockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
  @ProtoOnce IEnumFORMATETC_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumFORMATETC, :ULONG, :ptr FORMATETC, :ptr ULONG>
  @ProtoOnce IEnumFORMATETC_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumFORMATETC, :ULONG, :ptr FORMATETC, :ptr ULONG>
  @ProtoOnce IEnumSTATDATA_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATDATA, :ULONG, :ptr STATDATA, :ptr ULONG>
  @ProtoOnce IEnumSTATDATA_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumSTATDATA, :ULONG, :ptr STATDATA, :ptr ULONG>
  @ProtoOnce IAdviseSink_OnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IAdviseSink_OnDataChange_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr FORMATETC, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce IAdviseSink_OnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :DWORD, :LONG>
  @ProtoOnce IAdviseSink_OnViewChange_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink, :DWORD, :LONG>
  @ProtoOnce IAdviseSink_OnRename_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr IMoniker>
  @ProtoOnce IAdviseSink_OnRename_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink, :ptr IMoniker>
  @ProtoOnce IAdviseSink_OnSave_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink>
  @ProtoOnce IAdviseSink_OnSave_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink>
  @ProtoOnce IAdviseSink_OnClose_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink>
  @ProtoOnce IAdviseSink_OnClose_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce AsyncIAdviseSink_Begin_OnDataChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr FORMATETC, :ptr ASYNC_STGMEDIUM>
  @ProtoOnce AsyncIAdviseSink_Finish_OnDataChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnDataChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :DWORD, :LONG>
  @ProtoOnce AsyncIAdviseSink_Begin_OnViewChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :DWORD, :LONG>
  @ProtoOnce AsyncIAdviseSink_Finish_OnViewChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnViewChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnRename_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr IMoniker>
  @ProtoOnce AsyncIAdviseSink_Begin_OnRename_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink, :ptr IMoniker>
  @ProtoOnce AsyncIAdviseSink_Finish_OnRename_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnRename_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnSave_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnSave_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnSave_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnSave_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnClose_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Begin_OnClose_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnClose_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce AsyncIAdviseSink_Finish_OnClose_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink>
  @ProtoOnce IAdviseSink2_OnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSink2, :ptr IMoniker>
  @ProtoOnce IAdviseSink2_OnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSink2, :ptr IMoniker>
  @ProtoOnce AsyncIAdviseSink2_Begin_OnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2, :ptr IMoniker>
  @ProtoOnce AsyncIAdviseSink2_Begin_OnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2, :ptr IMoniker>
  @ProtoOnce AsyncIAdviseSink2_Finish_OnLinkSrcChange_Proxy, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2>
  @ProtoOnce AsyncIAdviseSink2_Finish_OnLinkSrcChange_Stub, <WIN_STD_CALL_CONV :ptr AsyncIAdviseSink2>
  @ProtoOnce IDataObject_GetData_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IDataObject_GetData_Stub, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IDataObject_GetDataHere_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IDataObject_GetDataHere_Stub, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IDataObject_SetData_Proxy, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr STGMEDIUM, :BOOL>
  @ProtoOnce IDataObject_SetData_Stub, <WIN_STD_CALL_CONV :ptr IDataObject, :ptr FORMATETC, :ptr FLAG_STGMEDIUM, :BOOL>
  @ProtoOnce IFillLockBytes_FillAppend_Proxy, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce IFillLockBytes_FillAppend_Stub, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ptr byte, :ULONG, :ptr ULONG>
  @ProtoOnce IFillLockBytes_FillAt_Proxy, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ULARGE_INTEGER, :ptr, :ULONG, :ptr ULONG>
  @ProtoOnce IFillLockBytes_FillAt_Stub, <WIN_STD_CALL_CONV :ptr IFillLockBytes, :ULARGE_INTEGER, :ptr byte, :ULONG, :ptr ULONG>
endif
