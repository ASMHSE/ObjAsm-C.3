;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\activscp.h
;             Created on (UTC) 11/09/2021 17:30:40
;             Last modified on (UTC) 11/09/2021 17:30:40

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
ifndef __activscp_h__
  __activscp_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IActiveScriptSite_FWD_DEFINED__
    __IActiveScriptSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptError_FWD_DEFINED__
    __IActiveScriptError_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptError64_FWD_DEFINED__
    __IActiveScriptError64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteWindow_FWD_DEFINED__
    __IActiveScriptSiteWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteUIControl_FWD_DEFINED__
    __IActiveScriptSiteUIControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteInterruptPoll_FWD_DEFINED__
    __IActiveScriptSiteInterruptPoll_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScript_FWD_DEFINED__
    __IActiveScript_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParse32_FWD_DEFINED__
    __IActiveScriptParse32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParse64_FWD_DEFINED__
    __IActiveScriptParse64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedureOld32_FWD_DEFINED__
    __IActiveScriptParseProcedureOld32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedureOld64_FWD_DEFINED__
    __IActiveScriptParseProcedureOld64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedure32_FWD_DEFINED__
    __IActiveScriptParseProcedure32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedure64_FWD_DEFINED__
    __IActiveScriptParseProcedure64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedure2_32_FWD_DEFINED__
    __IActiveScriptParseProcedure2_32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptParseProcedure2_64_FWD_DEFINED__
    __IActiveScriptParseProcedure2_64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptEncode_FWD_DEFINED__
    __IActiveScriptEncode_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptHostEncode_FWD_DEFINED__
    __IActiveScriptHostEncode_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindEventHandler_FWD_DEFINED__
    __IBindEventHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptStats_FWD_DEFINED__
    __IActiveScriptStats_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptProperty_FWD_DEFINED__
    __IActiveScriptProperty_FWD_DEFINED__ equ <>
  endif
  ifndef __ITridentEventSink_FWD_DEFINED__
    __ITridentEventSink_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptGarbageCollector_FWD_DEFINED__
    __IActiveScriptGarbageCollector_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSIPInfo_FWD_DEFINED__
    __IActiveScriptSIPInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteTraceInfo_FWD_DEFINED__
    __IActiveScriptSiteTraceInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptTraceInfo_FWD_DEFINED__
    __IActiveScriptTraceInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptStringCompare_FWD_DEFINED__
    __IActiveScriptStringCompare_FWD_DEFINED__ equ <>
  endif
  include ocidl.inc
  ;[...]
  ifndef __ActivScp_h
    __ActivScp_h equ <>
    include winapifamily.inc
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
      ifndef _NO_SCRIPT_GUIDS
        DEFINE_GUID CATID_ActiveScript, 0f0b7a1a1h, 9847h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID CATID_ActiveScriptParse, 0f0b7a1a2h, 9847h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID CATID_ActiveScriptEncode, 0f0b7a1a3h, 9847h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScript, 0bb1a2ae1h, 0a4f9h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptParse32, 0bb1a2ae2h, 0a4f9h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptParse64, 0c7ef7658h, 0e1eeh, 480eh, 97h, 0eah, 0d5h, 2ch, 0b4h, 0d7h, 6dh, 17h
        DEFINE_GUID IID_IActiveScriptEncode, 0bb1a2ae3h, 0a4f9h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptHostEncode, 0bee9b76eh, 0cfe3h, 11d1h, 0b7h, 47h, 00h, 0c0h, 4fh, 0c2h, 0b0h, 85h
        DEFINE_GUID IID_IActiveScriptParseProcedureOld32, 1cff0050h, 6fddh, 11d0h, 93h, 28h, 00h, 0a0h, 0c9h, 0dh, 0cah, 0a9h
        DEFINE_GUID IID_IActiveScriptParseProcedureOld64, 21f57128h, 08c9h, 4638h, 0bah, 12h, 22h, 0d1h, 5dh, 88h, 0dch, 5ch
        DEFINE_GUID IID_IActiveScriptParseProcedure32, 0aa5b6a80h, 0b834h, 11d0h, 93h, 2fh, 00h, 0a0h, 0c9h, 0dh, 0cah, 0a9h
        DEFINE_GUID IID_IActiveScriptParseProcedure64, 0c64713b6h, 0e029h, 4cc5h, 92h, 00h, 43h, 8bh, 72h, 89h, 0bh, 6ah
        DEFINE_GUID IID_IActiveScriptParseProcedure2_32, 71ee5b20h, 0fb04h, 11d1h, 0b3h, 0a8h, 00h, 0a0h, 0c9h, 11h, 0e8h, 0b2h
        DEFINE_GUID IID_IActiveScriptParseProcedure2_64, 0fe7c4271h, 210ch, 448dh, 9fh, 54h, 76h, 0dah, 0b7h, 04h, 7bh, 28h
        DEFINE_GUID IID_IActiveScriptSite, 0db01a1e3h, 0a42bh, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptSiteTraceInfo, 4b7272aeh, 1955h, 4bfeh, 98h, 0b0h, 78h, 6h, 21h, 88h, 85h, 69h
        DEFINE_GUID IID_IActiveScriptSiteWindow, 0d10f6761h, 83e9h, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptSiteInterruptPoll, 539698a0h, 0cdcah, 11cfh, 0a5h, 0ebh, 00h, 0aah, 00h, 47h, 0a0h, 63h
        DEFINE_GUID IID_IActiveScriptSiteUIControl, 0aedae97eh, 0d7eeh, 4796h, 0b9h, 60h, 7fh, 9h, 2ah, 0e8h, 44h, 0abh
        DEFINE_GUID IID_IActiveScriptError, 0eae1ba61h, 0a4edh, 11cfh, 8fh, 20h, 00h, 80h, 5fh, 2ch, 0d0h, 64h
        DEFINE_GUID IID_IActiveScriptError64, 0b21fb2a1h, 5b8fh, 4963h, 8ch, 21h, 21h, 45h, 0fh, 84h, 0edh, 7fh
        DEFINE_GUID IID_IBindEventHandler, 63cdbcb0h, 0c1b1h, 11d0h, 93h, 36h, 00h, 0a0h, 0c9h, 0dh, 0cah, 0a9h
        DEFINE_GUID IID_IActiveScriptStats, 0b8da6310h, 0e19bh, 11d0h, 93h, 3ch, 00h, 0a0h, 0c9h, 0dh, 0cah, 0a9h
        DEFINE_GUID IID_IActiveScriptProperty, 4954E0D0h, 0FBC7h, 11D1h, 84h, 10h, 00h, 60h, 08h, 0C3h, 0FBh, 0FCh
        DEFINE_GUID IID_ITridentEventSink, 1dc9ca50h, 6efh, 11d2h, 84h, 15h, 00h, 60h, 08h, 0c3h, 0fbh, 0fch
        DEFINE_GUID IID_IActiveScriptGarbageCollector, 6aa2c4a0h, 2b53h, 11d4h, 0a2h, 0a0h, 00h, 10h, 4bh, 0d3h, 50h, 90h
        DEFINE_GUID IID_IActiveScriptSIPInfo, 764651d0h, 38deh, 11d4h, 0a2h, 0a3h, 00h, 10h, 4bh, 0d3h, 50h, 90h
        DEFINE_GUID IID_IActiveScriptTraceInfo, 0C35456E7h, 0BEBFh, 4a1bh, 86h, 0A9h, 24h, 0D5h, 6Bh, 0E8h, 0B3h, 69h
        DEFINE_GUID OID_VBSSIP, 1629f04eh, 2799h, 4db5h, 8fh, 0e5h, 0ach, 0e1h, 0fh, 17h, 0ebh, 0abh
        DEFINE_GUID OID_JSSIP, 6c9e010h, 38ceh, 11d4h, 0a2h, 0a3h, 00h, 10h, 4bh, 0d3h, 50h, 90h
        DEFINE_GUID OID_WSFSIP, 1a610570h, 38ceh, 11d4h, 0a2h, 0a3h, 00h, 10h, 4bh, 0d3h, 50h, 90h
        DEFINE_GUID IID_IActiveScriptStringCompare, 58562769h, 0ED52h, 42f7h, 84h, 03h, 49h, 63h, 51h, 4Eh, 1Fh, 11h
      endif
      SCRIPTITEM_ISVISIBLE equ 00000002h
      SCRIPTITEM_ISSOURCE equ 00000004h
      SCRIPTITEM_GLOBALMEMBERS equ 00000008h
      SCRIPTITEM_ISPERSISTENT equ 00000040h
      SCRIPTITEM_CODEONLY equ 00000200h
      SCRIPTITEM_NOCODE equ 00000400h
      SCRIPTITEM_ALL_FLAGS equ (SCRIPTITEM_ISSOURCE or SCRIPTITEM_ISVISIBLE or SCRIPTITEM_ISPERSISTENT or SCRIPTITEM_GLOBALMEMBERS or SCRIPTITEM_NOCODE or SCRIPTITEM_CODEONLY)
      SCRIPTTYPELIB_ISCONTROL equ 00000010h
      SCRIPTTYPELIB_ISPERSISTENT equ 00000040h
      SCRIPTTYPELIB_ALL_FLAGS equ (SCRIPTTYPELIB_ISCONTROL or SCRIPTTYPELIB_ISPERSISTENT)
      SCRIPTTEXT_DELAYEXECUTION equ 00000001h
      SCRIPTTEXT_ISVISIBLE equ 00000002h
      SCRIPTTEXT_ISEXPRESSION equ 00000020h
      SCRIPTTEXT_ISPERSISTENT equ 00000040h
      SCRIPTTEXT_HOSTMANAGESSOURCE equ 00000080h
      SCRIPTTEXT_ISXDOMAIN equ 00000100h
      SCRIPTTEXT_ISNONUSERCODE equ 00000200h
      SCRIPTTEXT_ALL_FLAGS equ (SCRIPTTEXT_DELAYEXECUTION or SCRIPTTEXT_ISVISIBLE or SCRIPTTEXT_ISEXPRESSION or SCRIPTTEXT_ISPERSISTENT or SCRIPTTEXT_HOSTMANAGESSOURCE or SCRIPTTEXT_ISXDOMAIN or SCRIPTTEXT_ISNONUSERCODE)
      SCRIPTPROC_ISEXPRESSION equ 00000020h
      SCRIPTPROC_HOSTMANAGESSOURCE equ 00000080h
      SCRIPTPROC_IMPLICIT_THIS equ 00000100h
      SCRIPTPROC_IMPLICIT_PARENTS equ 00000200h
      SCRIPTPROC_ISXDOMAIN equ 00000400h
      SCRIPTPROC_ALL_FLAGS equ (SCRIPTPROC_HOSTMANAGESSOURCE or SCRIPTPROC_ISEXPRESSION or SCRIPTPROC_IMPLICIT_THIS or SCRIPTPROC_IMPLICIT_PARENTS or SCRIPTPROC_ISXDOMAIN)
      SCRIPTINFO_IUNKNOWN equ 00000001h
      SCRIPTINFO_ITYPEINFO equ 00000002h
      SCRIPTINFO_ALL_FLAGS equ (SCRIPTINFO_IUNKNOWN or SCRIPTINFO_ITYPEINFO)
      SCRIPTINTERRUPT_DEBUG equ 00000001h
      SCRIPTINTERRUPT_RAISEEXCEPTION equ 00000002h
      SCRIPTINTERRUPT_ALL_FLAGS equ (SCRIPTINTERRUPT_DEBUG or SCRIPTINTERRUPT_RAISEEXCEPTION)
      SCRIPTSTAT_STATEMENT_COUNT equ 1
      SCRIPTSTAT_INSTRUCTION_COUNT equ 2
      SCRIPTSTAT_INTSTRUCTION_TIME equ 3
      SCRIPTSTAT_TOTAL_TIME equ 4
      SCRIPT_ENCODE_SECTION equ 00000001h
      SCRIPT_ENCODE_DEFAULT_LANGUAGE equ 00000001h
      SCRIPT_ENCODE_NO_ASP_LANGUAGE equ 00000002h
      SCRIPTPROP_NAME equ 00000000h
      SCRIPTPROP_MAJORVERSION equ 00000001h
      SCRIPTPROP_MINORVERSION equ 00000002h
      SCRIPTPROP_BUILDNUMBER equ 00000003h
      SCRIPTPROP_DELAYEDEVENTSINKING equ 00001000h
      SCRIPTPROP_CATCHEXCEPTION equ 00001001h
      SCRIPTPROP_CONVERSIONLCID equ 00001002h
      SCRIPTPROP_HOSTSTACKREQUIRED equ 00001003h
      SCRIPTPROP_SCRIPTSAREFULLYTRUSTED equ 00001004h
      SCRIPTPROP_DEBUGGER equ 00001100h
      SCRIPTPROP_JITDEBUG equ 00001101h
      SCRIPTPROP_GCCONTROLSOFTCLOSE equ 00002000h
      SCRIPTPROP_INTEGERMODE equ 00003000h
      SCRIPTPROP_STRINGCOMPAREINSTANCE equ 00003001h
      SCRIPTPROP_INVOKEVERSIONING equ 00004000h
      SCRIPTPROP_HACK_FIBERSUPPORT equ 70000000h
      SCRIPTPROP_HACK_TRIDENTEVENTSINK equ 70000001h
      SCRIPTPROP_ABBREVIATE_GLOBALNAME_RESOLUTION equ 70000002h
      SCRIPTPROP_HOSTKEEPALIVE equ 70000004h
      SCRIPT_E_RECORDED equ 86664004h
      SCRIPT_E_REPORTED equ 80020101h
      SCRIPT_E_PROPAGATE equ 80020102h
      SCRIPTLANGUAGEVERSION typedef SDWORD
      SCRIPTLANGUAGEVERSION_DEFAULT equ 0
      SCRIPTLANGUAGEVERSION_5_7 equ 1
      SCRIPTLANGUAGEVERSION_5_8 equ 2
      SCRIPTLANGUAGEVERSION_MAX equ 255
      tagSCRIPTLANGUAGEVERSION typedef SCRIPTLANGUAGEVERSION

      SCRIPTSTATE typedef SDWORD
      SCRIPTSTATE_UNINITIALIZED equ 0
      SCRIPTSTATE_INITIALIZED equ 5
      SCRIPTSTATE_STARTED equ 1
      SCRIPTSTATE_CONNECTED equ 2
      SCRIPTSTATE_DISCONNECTED equ 3
      SCRIPTSTATE_CLOSED equ 4
      tagSCRIPTSTATE typedef SCRIPTSTATE

      SCRIPTTRACEINFO typedef SDWORD
      SCRIPTTRACEINFO_SCRIPTSTART equ 0
      SCRIPTTRACEINFO_SCRIPTEND equ 1
      SCRIPTTRACEINFO_COMCALLSTART equ 2
      SCRIPTTRACEINFO_COMCALLEND equ 3
      SCRIPTTRACEINFO_CREATEOBJSTART equ 4
      SCRIPTTRACEINFO_CREATEOBJEND equ 5
      SCRIPTTRACEINFO_GETOBJSTART equ 6
      SCRIPTTRACEINFO_GETOBJEND equ 7
      tagSCRIPTTRACEINFO typedef SCRIPTTRACEINFO

      SCRIPTTHREADSTATE typedef SDWORD
      SCRIPTTHREADSTATE_NOTINSCRIPT equ 0
      SCRIPTTHREADSTATE_RUNNING equ 1
      tagSCRIPTTHREADSTATE typedef SCRIPTTHREADSTATE

      SCRIPTGCTYPE typedef SDWORD
      SCRIPTGCTYPE_NORMAL equ 0
      SCRIPTGCTYPE_EXHAUSTIVE equ 1
      tagSCRIPTGCTYPE typedef SCRIPTGCTYPE

      SCRIPTUICITEM typedef SDWORD
      SCRIPTUICITEM_INPUTBOX equ 1
      SCRIPTUICITEM_MSGBOX equ 2
      tagSCRIPTUICITEM typedef SCRIPTUICITEM

      SCRIPTUICHANDLING typedef SDWORD
      SCRIPTUICHANDLING_ALLOW equ 0
      SCRIPTUICHANDLING_NOUIERROR equ 1
      SCRIPTUICHANDLING_NOUIDEFAULT equ 2
      tagSCRIPTUICHANDLING typedef SCRIPTUICHANDLING

      SCRIPTTHREADID typedef DWORD
      SCRIPTTHREADID_CURRENT equ (- 1)
      SCRIPTTHREADID_BASE equ (- 2)
      SCRIPTTHREADID_ALL equ (- 3)
      externdef __MIDL_itf_activscp_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activscp_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptSite_INTERFACE_DEFINED__
        __IActiveScriptSite_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSite:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSite, IUnknown, <DB01A1E3-A42B-11cf-8F20-00805F2CD064>
          COM_MTD_STD GetLCID, ptr LCID
          COM_MTD_STD GetItemInfo, LPCOLESTR, DWORD, ptr ptr IUnknown, ptr ptr ITypeInfo
          COM_MTD_STD GetDocVersionString, ptr BSTR
          COM_MTD_STD OnScriptTerminate, ptr VARIANT, ptr EXCEPINFO
          COM_MTD_STD OnStateChange, SCRIPTSTATE
          COM_MTD_STD OnScriptError, ptr IActiveScriptError
          COM_MTD_STD OnEnterScript
          COM_MTD_STD OnLeaveScript
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptError_INTERFACE_DEFINED__
        __IActiveScriptError_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptError:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptError, IUnknown, <EAE1BA61-A4ED-11cf-8F20-00805F2CD064>
          COM_MTD_STD GetExceptionInfo, ptr EXCEPINFO
          COM_MTD_STD GetSourcePosition, ptr DWORD, ptr ULONG, ptr LONG
          COM_MTD_STD GetSourceLineText, ptr BSTR
        COM_INTERFACE_END
        @ProtoOnce IActiveScriptError_RemoteGetExceptionInfo_Proxy, <WIN_STD_CALL_CONV :ptr IActiveScriptError, :ptr EXCEPINFO>
        @ProtoOnce IActiveScriptError_RemoteGetExceptionInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IActiveScriptError64_INTERFACE_DEFINED__
        __IActiveScriptError64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptError64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptError64, IActiveScriptError, <B21FB2A1-5B8F-4963-8C21-21450F84ED7F>
          COM_MTD_STD GetSourcePosition64, ptr DWORDLONG, ptr ULONG, ptr LONG
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteWindow_INTERFACE_DEFINED__
        __IActiveScriptSiteWindow_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteWindow:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteWindow, IUnknown, <D10F6761-83E9-11cf-8F20-00805F2CD064>
          COM_MTD_STD GetWindow, ptr HWND
          COM_MTD_STD EnableModeless, BOOL
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteUIControl_INTERFACE_DEFINED__
        __IActiveScriptSiteUIControl_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteUIControl:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteUIControl, IUnknown, <AEDAE97E-D7EE-4796-B960-7F092AE844AB>
          COM_MTD_STD GetUIBehavior, SCRIPTUICITEM, ptr SCRIPTUICHANDLING
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteInterruptPoll_INTERFACE_DEFINED__
        __IActiveScriptSiteInterruptPoll_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteInterruptPoll:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteInterruptPoll, IUnknown, <539698A0-CDCA-11CF-A5EB-00AA0047A063>
          COM_MTD_STD QueryContinue
        COM_INTERFACE_END
      endif
      ifndef __IActiveScript_INTERFACE_DEFINED__
        __IActiveScript_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScript:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScript, IUnknown, <BB1A2AE1-A4F9-11cf-8F20-00805F2CD064>
          COM_MTD_STD SetScriptSite, ptr IActiveScriptSite
          COM_MTD_STD GetScriptSite, REFIID, ptr ptr
          COM_MTD_STD SetScriptState, SCRIPTSTATE
          COM_MTD_STD GetScriptState, ptr SCRIPTSTATE
          COM_MTD_STD Close
          COM_MTD_STD AddNamedItem, LPCOLESTR, DWORD
          COM_MTD_STD AddTypeLib, REFGUID, DWORD, DWORD, DWORD
          COM_MTD_STD GetScriptDispatch, LPCOLESTR, ptr ptr IDispatch
          COM_MTD_STD GetCurrentScriptThreadID, ptr SCRIPTTHREADID
          COM_MTD_STD GetScriptThreadID, DWORD, ptr SCRIPTTHREADID
          COM_MTD_STD GetScriptThreadState, SCRIPTTHREADID, ptr SCRIPTTHREADSTATE
          COM_MTD_STD InterruptScriptThread, SCRIPTTHREADID, ptr EXCEPINFO, DWORD
          COM_MTD_STD Clone, ptr ptr IActiveScript
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptParse32_INTERFACE_DEFINED__
        __IActiveScriptParse32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParse32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParse32, IUnknown, <BB1A2AE2-A4F9-11cf-8F20-00805F2CD064>
          COM_MTD_STD InitNew
          COM_MTD_STD AddScriptlet, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, DWORD, ULONG, DWORD, ptr BSTR, ptr EXCEPINFO
          COM_MTD_STD ParseScriptText, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORD, ULONG, DWORD, ptr VARIANT, ptr EXCEPINFO
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptParse64_INTERFACE_DEFINED__
        __IActiveScriptParse64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParse64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParse64, IUnknown, <C7EF7658-E1EE-480E-97EA-D52CB4D76D17>
          COM_MTD_STD InitNew
          COM_MTD_STD AddScriptlet, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, DWORDLONG, ULONG, DWORD, ptr BSTR, ptr EXCEPINFO
          COM_MTD_STD ParseScriptText, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORDLONG, ULONG, DWORD, ptr VARIANT, ptr EXCEPINFO
        COM_INTERFACE_END
      endif
      ifdef _WIN64
        IActiveScriptParse equ <IActiveScriptParse64>
        IID_IActiveScriptParse equ <IID_IActiveScriptParse64>
      else
        ifndef IActiveScriptParse
        IActiveScriptParse equ <IActiveScriptParse32>
        endif
        ifndef IID_IActiveScriptParse
        IID_IActiveScriptParse equ <IID_IActiveScriptParse32>
        endif
      endif
      PIActiveScriptParse typedef ptr IActiveScriptParse
      externdef __MIDL_itf_activscp_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activscp_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptParseProcedureOld32_INTERFACE_DEFINED__
        __IActiveScriptParseProcedureOld32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedureOld32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedureOld32, IUnknown, <1CFF0050-6FDD-11d0-9328-00A0C90DCAA9>
          COM_MTD_STD ParseProcedureText, LPCOLESTR, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORD, ULONG, DWORD, ptr ptr IDispatch
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptParseProcedureOld64_INTERFACE_DEFINED__
        __IActiveScriptParseProcedureOld64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedureOld64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedureOld64, IUnknown, <21F57128-08C9-4638-BA12-22D15D88DC5C>
          COM_MTD_STD ParseProcedureText, LPCOLESTR, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORDLONG, ULONG, DWORD, ptr ptr IDispatch
        COM_INTERFACE_END
      endif
      ifdef _WIN64
        IActiveScriptParseProcedureOld equ <IActiveScriptParseProcedureOld64>
        IID_IActiveScriptParseProcedureOld equ <IID_IActiveScriptParseProcedureOld64>
      else
        ifndef IActiveScriptParseProcedureOld
        IActiveScriptParseProcedureOld equ <IActiveScriptParseProcedureOld32>
        endif
        ifndef IID_IActiveScriptParseProcedureOld
        IID_IActiveScriptParseProcedureOld equ <IID_IActiveScriptParseProcedureOld32>
        endif
      endif
      PIActiveScriptParseProcedureOld typedef ptr IActiveScriptParseProcedureOld
      externdef __MIDL_itf_activscp_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activscp_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptParseProcedure32_INTERFACE_DEFINED__
        __IActiveScriptParseProcedure32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedure32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedure32, IUnknown, <AA5B6A80-B834-11d0-932F-00A0C90DCAA9>
          COM_MTD_STD ParseProcedureText, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORD, ULONG, DWORD, ptr ptr IDispatch
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptParseProcedure64_INTERFACE_DEFINED__
        __IActiveScriptParseProcedure64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedure64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedure64, IUnknown, <C64713B6-E029-4CC5-9200-438B72890B6A>
          COM_MTD_STD ParseProcedureText, LPCOLESTR, LPCOLESTR, LPCOLESTR, LPCOLESTR, ptr IUnknown, LPCOLESTR, DWORDLONG, ULONG, DWORD, ptr ptr IDispatch
        COM_INTERFACE_END
      endif
      ifdef _WIN64
        IActiveScriptParseProcedure equ <IActiveScriptParseProcedure64>
        IID_IActiveScriptParseProcedure equ <IID_IActiveScriptParseProcedure64>
      else
        ifndef IActiveScriptParseProcedure
        IActiveScriptParseProcedure equ <IActiveScriptParseProcedure32>
        endif
        ifndef IID_IActiveScriptParseProcedure
        IID_IActiveScriptParseProcedure equ <IID_IActiveScriptParseProcedure32>
        endif
      endif
      PIActiveScriptParseProcedure typedef ptr IActiveScriptParseProcedure
      externdef __MIDL_itf_activscp_0000_0013_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activscp_0000_0013_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptParseProcedure2_32_INTERFACE_DEFINED__
        __IActiveScriptParseProcedure2_32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedure2_32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedure2_32, IActiveScriptParseProcedure32, <71EE5B20-FB04-11d1-B3A8-00A0C911E8B2>
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptParseProcedure2_64_INTERFACE_DEFINED__
        __IActiveScriptParseProcedure2_64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptParseProcedure2_64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptParseProcedure2_64, IActiveScriptParseProcedure64, <FE7C4271-210C-448D-9F54-76DAB7047B28>
        COM_INTERFACE_END
      endif
      ifdef _WIN64
        IActiveScriptParseProcedure2 equ <IActiveScriptParseProcedure2_64>
        IID_IActiveScriptParseProcedure2 equ <IID_IActiveScriptParseProcedure2_64>
      else
        ifndef IActiveScriptParseProcedure2
        IActiveScriptParseProcedure2 equ <IActiveScriptParseProcedure2_32>
        endif
        ifndef IID_IActiveScriptParseProcedure2
        IID_IActiveScriptParseProcedure2 equ <IID_IActiveScriptParseProcedure2_32>
        endif
      endif
      PIActiveScriptParseProcedure2 typedef ptr IActiveScriptParseProcedure2
      externdef __MIDL_itf_activscp_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activscp_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptEncode_INTERFACE_DEFINED__
        __IActiveScriptEncode_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptEncode:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptEncode, IUnknown, <BB1A2AE3-A4F9-11cf-8F20-00805F2CD064>
          COM_MTD_STD EncodeSection, LPCOLESTR, DWORD, LPOLESTR, DWORD, ptr DWORD
          COM_MTD_STD DecodeScript, LPCOLESTR, DWORD, LPOLESTR, DWORD, ptr DWORD
          COM_MTD_STD GetEncodeProgId, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptHostEncode_INTERFACE_DEFINED__
        __IActiveScriptHostEncode_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptHostEncode:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptHostEncode, IUnknown, <BEE9B76E-CFE3-11d1-B747-00C04FC2B085>
          COM_MTD_STD EncodeScriptHostFile, BSTR, ptr BSTR, DWORD, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IBindEventHandler_INTERFACE_DEFINED__
        __IBindEventHandler_INTERFACE_DEFINED__ equ <>
        externdef IID_IBindEventHandler:IID
        ;[...]
        COM_INTERFACE_BEG IBindEventHandler, IUnknown, <63CDBCB0-C1B1-11d0-9336-00A0C90DCAA9>
          COM_MTD_STD BindHandler, LPCOLESTR, ptr IDispatch
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptStats_INTERFACE_DEFINED__
        __IActiveScriptStats_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptStats:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptStats, IUnknown, <B8DA6310-E19B-11d0-933C-00A0C90DCAA9>
          COM_MTD_STD GetStat, DWORD, ptr ULONG, ptr ULONG
          COM_MTD_STD GetStatEx, REFGUID, ptr ULONG, ptr ULONG
          COM_MTD_STD ResetStats
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptProperty_INTERFACE_DEFINED__
        __IActiveScriptProperty_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptProperty:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptProperty, IUnknown, <4954E0D0-FBC7-11D1-8410-006008C3FBFC>
          COM_MTD_STD GetProperty, DWORD, ptr VARIANT, ptr VARIANT
          COM_MTD_STD SetProperty, DWORD, ptr VARIANT, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __ITridentEventSink_INTERFACE_DEFINED__
        __ITridentEventSink_INTERFACE_DEFINED__ equ <>
        externdef IID_ITridentEventSink:IID
        ;[...]
        COM_INTERFACE_BEG ITridentEventSink, IUnknown, <1DC9CA50-06EF-11d2-8415-006008C3FBFC>
          COM_MTD_STD FireEvent, LPCOLESTR, ptr DISPPARAMS, ptr VARIANT, ptr EXCEPINFO
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptGarbageCollector_INTERFACE_DEFINED__
        __IActiveScriptGarbageCollector_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptGarbageCollector:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptGarbageCollector, IUnknown, <6AA2C4A0-2B53-11d4-A2A0-00104BD35090>
          COM_MTD_STD CollectGarbage, SCRIPTGCTYPE
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSIPInfo_INTERFACE_DEFINED__
        __IActiveScriptSIPInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSIPInfo:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSIPInfo, IUnknown, <764651D0-38DE-11d4-A2A3-00104BD35090>
          COM_MTD_STD GetSIPOID, ptr GUID
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteTraceInfo_INTERFACE_DEFINED__
        __IActiveScriptSiteTraceInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteTraceInfo:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteTraceInfo, IUnknown, <4B7272AE-1955-4bfe-98B0-780621888569>
          COM_MTD_STD SendScriptTraceInfo, SCRIPTTRACEINFO, GUID, DWORD, LONG, LONG, DWORD64
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptTraceInfo_INTERFACE_DEFINED__
        __IActiveScriptTraceInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptTraceInfo:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptTraceInfo, IUnknown, <C35456E7-BEBF-4a1b-86A9-24D56BE8B369>
          COM_MTD_STD StartScriptTracing, ptr IActiveScriptSiteTraceInfo, GUID
          COM_MTD_STD StopScriptTracing
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptStringCompare_INTERFACE_DEFINED__
        __IActiveScriptStringCompare_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptStringCompare:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptStringCompare, IUnknown, <58562769-ED52-42f7-8403-4963514E1F11>
          COM_MTD_STD StrComp, BSTR, BSTR, ptr LONG
        COM_INTERFACE_END
      endif
    endif
  endif
  externdef __MIDL_itf_activscp_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_activscp_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce VARIANT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce VARIANT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce IActiveScriptError_GetExceptionInfo_Proxy, <WIN_STD_CALL_CONV :ptr IActiveScriptError, :ptr EXCEPINFO>
  @ProtoOnce IActiveScriptError_GetExceptionInfo_Stub, <WIN_STD_CALL_CONV :ptr IActiveScriptError, :ptr EXCEPINFO>
  ;[...]
endif
