;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\sapiddk51.h
;             Created on (UTC) 11/09/2021 17:32:06
;             Last modified on (UTC) 11/09/2021 17:32:06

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
ifndef __sapiddk51_h__
  __sapiddk51_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __ISpTokenUI_FWD_DEFINED__
    ifndef __ISpTokenUI_FWD_DEFINED__
    __ISpTokenUI_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpObjectTokenEnumBuilder_FWD_DEFINED__
    ifndef __ISpObjectTokenEnumBuilder_FWD_DEFINED__
    __ISpObjectTokenEnumBuilder_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpErrorLog_FWD_DEFINED__
    ifndef __ISpErrorLog_FWD_DEFINED__
    __ISpErrorLog_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpGrammarCompiler_FWD_DEFINED__
    ifndef __ISpGrammarCompiler_FWD_DEFINED__
    __ISpGrammarCompiler_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpGramCompBackend_FWD_DEFINED__
    ifndef __ISpGramCompBackend_FWD_DEFINED__
    __ISpGramCompBackend_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpITNProcessor_FWD_DEFINED__
    ifndef __ISpITNProcessor_FWD_DEFINED__
    __ISpITNProcessor_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpPhraseBuilder_FWD_DEFINED__
    ifndef __ISpPhraseBuilder_FWD_DEFINED__
    __ISpPhraseBuilder_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpThreadControl_FWD_DEFINED__
    ifndef __ISpThreadControl_FWD_DEFINED__
    __ISpThreadControl_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpTaskManager_FWD_DEFINED__
    ifndef __ISpTaskManager_FWD_DEFINED__
    __ISpTaskManager_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpTTSEngineSite_FWD_DEFINED__
    ifndef __ISpTTSEngineSite_FWD_DEFINED__
    __ISpTTSEngineSite_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpTTSEngine_FWD_DEFINED__
    ifndef __ISpTTSEngine_FWD_DEFINED__
    __ISpTTSEngine_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpCFGInterpreterSite_FWD_DEFINED__
    ifndef __ISpCFGInterpreterSite_FWD_DEFINED__
    __ISpCFGInterpreterSite_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpCFGInterpreter_FWD_DEFINED__
    ifndef __ISpCFGInterpreter_FWD_DEFINED__
    __ISpCFGInterpreter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpSREngineSite_FWD_DEFINED__
    ifndef __ISpSREngineSite_FWD_DEFINED__
    __ISpSREngineSite_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISpSREngine_FWD_DEFINED__
    ifndef __ISpSREngine_FWD_DEFINED__
    __ISpSREngine_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef ___ISpPrivateEngineCall_FWD_DEFINED__
    ifndef ___ISpPrivateEngineCall_FWD_DEFINED__
    ___ISpPrivateEngineCall_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __SpDataKey_FWD_DEFINED__
    ifndef __SpDataKey_FWD_DEFINED__
    __SpDataKey_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpObjectTokenEnum_FWD_DEFINED__
    ifndef __SpObjectTokenEnum_FWD_DEFINED__
    __SpObjectTokenEnum_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpPhraseBuilder_FWD_DEFINED__
    ifndef __SpPhraseBuilder_FWD_DEFINED__
    __SpPhraseBuilder_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpITNProcessor_FWD_DEFINED__
    ifndef __SpITNProcessor_FWD_DEFINED__
    __SpITNProcessor_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpGrammarCompiler_FWD_DEFINED__
    ifndef __SpGrammarCompiler_FWD_DEFINED__
    __SpGrammarCompiler_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  ifndef __SpGramCompBackend_FWD_DEFINED__
    ifndef __SpGramCompBackend_FWD_DEFINED__
    __SpGramCompBackend_FWD_DEFINED__ equ <>
    endif
    ;[...]
  endif
  include oaidl.inc
  include ocidl.inc
  include sapi.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef SPRECOEXTENSION
    SPRECOEXTENSION equ <L("RecoExtension")>
    endif
    ifndef SPALTERNATESCLSID
    SPALTERNATESCLSID equ <L("AlternatesCLSID")>
    endif
    externdef __MIDL_itf_sapiddk51_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpTokenUI_INTERFACE_DEFINED__
      ifndef __ISpTokenUI_INTERFACE_DEFINED__
      __ISpTokenUI_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpTokenUI:IID
      ;[...]
      COM_INTERFACE_BEG ISpTokenUI, IUnknown, <F8E690F0-39CB-4843-B8D7-C84696E1119D>
        COM_MTD_STD IsUISupported, LPCWSTR, ptr, ULONG, ptr IUnknown, ptr BOOL
        COM_MTD_STD DisplayUI, HWND, LPCWSTR, LPCWSTR, ptr, ULONG, ptr ISpObjectToken, ptr IUnknown
      COM_INTERFACE_END
    endif
    ifndef __ISpObjectTokenEnumBuilder_INTERFACE_DEFINED__
      ifndef __ISpObjectTokenEnumBuilder_INTERFACE_DEFINED__
      __ISpObjectTokenEnumBuilder_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpObjectTokenEnumBuilder:IID
      ;[...]
      COM_INTERFACE_BEG ISpObjectTokenEnumBuilder, IEnumSpObjectTokens, <06B64F9F-7FDA-11D2-B4F2-00C04F797396>
        COM_MTD_STD SetAttribs, LPCWSTR, LPCWSTR
        COM_MTD_STD AddTokens, ULONG, ptr ptr ISpObjectToken
        COM_MTD_STD AddTokensFromDataKey, ptr ISpDataKey, LPCWSTR, LPCWSTR
        COM_MTD_STD AddTokensFromTokenEnum, ptr IEnumSpObjectTokens
        COM_MTD_STD Sort, LPCWSTR
      COM_INTERFACE_END
    endif
    ;[...]
    DECLARE_HANDLE SPWORDHANDLE
    DECLARE_HANDLE SPRULEHANDLE
    DECLARE_HANDLE SPGRAMMARHANDLE
    DECLARE_HANDLE SPRECOCONTEXTHANDLE
    DECLARE_HANDLE SPPHRASERULEHANDLE
    DECLARE_HANDLE SPPHRASEPROPERTYHANDLE
    DECLARE_HANDLE SPTRANSITIONID
    externdef __MIDL_itf_sapiddk51_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpErrorLog_INTERFACE_DEFINED__
      ifndef __ISpErrorLog_INTERFACE_DEFINED__
      __ISpErrorLog_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpErrorLog:IID
      ;[...]
      COM_INTERFACE_BEG ISpErrorLog, IUnknown, <F4711347-E608-11D2-A086-00C04F8EF9B5>
        COM_MTD_STD AddError, SDWORD, HRESULT, LPCWSTR, LPCWSTR, DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISpGrammarCompiler_INTERFACE_DEFINED__
      ifndef __ISpGrammarCompiler_INTERFACE_DEFINED__
      __ISpGrammarCompiler_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpGrammarCompiler:IID
      ;[...]
      COM_INTERFACE_BEG ISpGrammarCompiler, IUnknown, <B1E29D58-A675-11D2-8302-00C04F8EE6C0>
        COM_MTD_STD CompileStream, ptr IStream, ptr IStream, ptr IStream, ptr IUnknown, ptr ISpErrorLog, DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISpGramCompBackend_INTERFACE_DEFINED__
      ifndef __ISpGramCompBackend_INTERFACE_DEFINED__
      __ISpGramCompBackend_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpGramCompBackend:IID
      ;[...]
      COM_INTERFACE_BEG ISpGramCompBackend, ISpGrammarBuilder, <3DDCA27C-665C-4786-9F97-8C90C3488B61>
        COM_MTD_STD SetSaveObjects, ptr IStream, ptr ISpErrorLog
        COM_MTD_STD InitFromBinaryGrammar, ptr SPBINARYGRAMMAR
      COM_INTERFACE_END
    endif
    ifndef __ISpITNProcessor_INTERFACE_DEFINED__
      ifndef __ISpITNProcessor_INTERFACE_DEFINED__
      __ISpITNProcessor_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpITNProcessor:IID
      ;[...]
      COM_INTERFACE_BEG ISpITNProcessor, IUnknown, <12D7360F-A1C9-11D3-BC90-00C04F72DF9F>
        COM_MTD_STD LoadITNGrammar, LPWSTR
        COM_MTD_STD ITNPhrase, ptr ISpPhraseBuilder
      COM_INTERFACE_END
    endif
    ifndef __ISpPhraseBuilder_INTERFACE_DEFINED__
      ifndef __ISpPhraseBuilder_INTERFACE_DEFINED__
      __ISpPhraseBuilder_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpPhraseBuilder:IID
      ;[...]
      COM_INTERFACE_BEG ISpPhraseBuilder, ISpPhrase, <88A3342A-0BED-4834-922B-88D43173162F>
        COM_MTD_STD InitFromPhrase, ptr SPPHRASE
        COM_MTD_STD InitFromSerializedPhrase, ptr SPSERIALIZEDPHRASE
        COM_MTD_STD AddElements, ULONG, ptr SPPHRASEELEMENT
        COM_MTD_STD AddRules, SPPHRASERULEHANDLE, ptr SPPHRASERULE, ptr SPPHRASERULEHANDLE
        COM_MTD_STD AddProperties, SPPHRASEPROPERTYHANDLE, ptr SPPHRASEPROPERTY, ptr SPPHRASEPROPERTYHANDLE
        COM_MTD_STD AddReplacements, ULONG, ptr SPPHRASEREPLACEMENT
      COM_INTERFACE_END
    endif
    ;[...]
    ISpTask typedef ptr
    ISpThreadTask typedef ptr
    externdef __MIDL_itf_sapiddk51_0000_0007_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0007_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpThreadControl_INTERFACE_DEFINED__
      ifndef __ISpThreadControl_INTERFACE_DEFINED__
      __ISpThreadControl_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpThreadControl:IID
      ;[...]
      COM_INTERFACE_BEG ISpThreadControl, ISpNotifySink, <A6BE4D73-4403-4358-B22D-0346E23B1764>
        COM_MTD_STD StartThread, DWORD, ptr HWND
        COM_MTD_STD WaitForThreadDone, BOOL, ptr HRESULT, ULONG
        COM_MTD_STD TerminateThread
        COM_MTD_STD ThreadHandle
        COM_MTD_STD ThreadId
        COM_MTD_STD NotifyEvent
        COM_MTD_STD WindowHandle
        COM_MTD_STD ThreadCompleteEvent
        COM_MTD_STD ExitThreadEvent
      COM_INTERFACE_END
    endif
    SPTMTHREADINFO struct
      lPoolSize SDWORD ?
      lPriority SDWORD ?
      ulConcurrencyLimit ULONG ?
      ulMaxQuickAllocThreads ULONG ?
    SPTMTHREADINFO ends
    externdef __MIDL_itf_sapiddk51_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpTaskManager_INTERFACE_DEFINED__
      ifndef __ISpTaskManager_INTERFACE_DEFINED__
      __ISpTaskManager_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpTaskManager:IID
      ;[...]
      COM_INTERFACE_BEG ISpTaskManager, IUnknown, <2BAEEF81-2CA3-4331-98F3-26EC5ABEFB03>
        COM_MTD_STD SetThreadPoolInfo, ptr SPTMTHREADINFO
        COM_MTD_STD GetThreadPoolInfo, ptr SPTMTHREADINFO
        COM_MTD_STD QueueTask, ptr ISpTask, ptr, HANDLE, ptr DWORD, ptr DWORD
        COM_MTD_STD CreateReoccurringTask, ptr ISpTask, ptr, HANDLE, ptr ptr ISpNotifySink
        COM_MTD_STD CreateThreadControl, ptr ISpThreadTask, ptr, SDWORD, ptr ptr ISpThreadControl
        COM_MTD_STD TerminateTask, DWORD, ULONG
        COM_MTD_STD TerminateTaskGroup, DWORD, ULONG
      COM_INTERFACE_END
    endif
    SPVSKIPTYPE typedef SDWORD
    SPVST_SENTENCE equ (1 shl 0)

    SPVESACTIONS typedef SDWORD
    SPVES_CONTINUE equ 0
    SPVES_ABORT equ (1 shl 0)
    SPVES_SKIP equ (1 shl 1)
    SPVES_RATE equ (1 shl 2)
    SPVES_VOLUME equ (1 shl 3)

    externdef __MIDL_itf_sapiddk51_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpTTSEngineSite_INTERFACE_DEFINED__
      ifndef __ISpTTSEngineSite_INTERFACE_DEFINED__
      __ISpTTSEngineSite_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpTTSEngineSite:IID
      ;[...]
      COM_INTERFACE_BEG ISpTTSEngineSite, ISpEventSink, <9880499B-CCE9-11D2-B503-00C04F797396>
        COM_MTD_STD GetActions
        COM_MTD_STD Write, ptr, ULONG, ptr ULONG
        COM_MTD_STD GetRate, ptr SDWORD
        COM_MTD_STD GetVolume, ptr USHORT
        COM_MTD_STD GetSkipInfo, ptr SPVSKIPTYPE, ptr SDWORD
        COM_MTD_STD CompleteSkip, SDWORD
      COM_INTERFACE_END
    endif
    SPVTEXTFRAG struct
      pNext POINTER ?
      State SPVSTATE <>
      pTextStart LPCWSTR ?
      ulTextLen ULONG ?
      ulTextSrcOffset ULONG ?
    SPVTEXTFRAG ends
    externdef __MIDL_itf_sapiddk51_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpTTSEngine_INTERFACE_DEFINED__
      ifndef __ISpTTSEngine_INTERFACE_DEFINED__
      __ISpTTSEngine_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpTTSEngine:IID
      ;[...]
      COM_INTERFACE_BEG ISpTTSEngine, IUnknown, <A74D7C8E-4CC5-4F2F-A6EB-804DEE18500E>
        COM_MTD_STD Speak, DWORD, REFGUID, ptr WAVEFORMATEX, ptr SPVTEXTFRAG, ptr ISpTTSEngineSite
        COM_MTD_STD GetOutputFormat, ptr GUID, ptr WAVEFORMATEX, ptr GUID, ptr ptr WAVEFORMATEX
      COM_INTERFACE_END
    endif
    SPWORDENTRY struct
      hWord SPWORDHANDLE ?
      LangID WORD ?
      pszDisplayText POINTER ?
      pszLexicalForm POINTER ?
      aPhoneId POINTER ?
      pvClientContext POINTER ?
    SPWORDENTRY ends
    SPRULEENTRY struct
      hRule SPRULEHANDLE ?
      hInitialState SPSTATEHANDLE ?
      Attributes DWORD ?
      pvClientRuleContext POINTER ?
      pvClientGrammarContext POINTER ?
    SPRULEENTRY ends
    SPTRANSITIONTYPE typedef SDWORD
    SPTRANSEPSILON equ 0
    SPTRANSWORD equ (SPTRANSEPSILON + 1)
    SPTRANSRULE equ (SPTRANSWORD + 1)
    SPTRANSTEXTBUF equ (SPTRANSRULE + 1)
    SPTRANSWILDCARD equ (SPTRANSTEXTBUF + 1)
    SPTRANSDICTATION equ (SPTRANSWILDCARD + 1)

    SPTRANSITIONENTRY struct
      ID SPTRANSITIONID ?
      hNextState SPSTATEHANDLE ?
      Type_ BYTE ?
      RequiredConfidence SBYTE ?
      struct
        fHasProperty DWORD ?
      ends
      Weight REAL4 ?
      union
        struct
          hRuleInitialState SPSTATEHANDLE ?
          hRule SPRULEHANDLE ?
          pvClientRuleContext POINTER ?
        ends
        struct
          hWord SPWORDHANDLE ?
          pvClientWordContext POINTER ?
        ends
        struct
          pvGrammarCookie POINTER ?
        ends
      ends
    SPTRANSITIONENTRY ends
    SPTRANSITIONPROPERTY struct
      pszName LPCWSTR ?
      ulId ULONG ?
      pszValue LPCWSTR ?
      vValue VARIANT <>
    SPTRANSITIONPROPERTY ends
    SPSTATEINFO struct
      cAllocatedEntries ULONG ?
      pTransitions POINTER ?
      cEpsilons ULONG ?
      cRules ULONG ?
      cWords ULONG ?
      cSpecialTransitions ULONG ?
    SPSTATEINFO ends
    SPPATHENTRY struct
      hTransition SPTRANSITIONID ?
      elem SPPHRASEELEMENT <>
    SPPATHENTRY ends
    externdef __MIDL_itf_sapiddk51_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpCFGInterpreterSite_INTERFACE_DEFINED__
      ifndef __ISpCFGInterpreterSite_INTERFACE_DEFINED__
      __ISpCFGInterpreterSite_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpCFGInterpreterSite:IID
      ;[...]
      COM_INTERFACE_BEG ISpCFGInterpreterSite, IUnknown, <6A6FFAD8-78B6-473D-B844-98152E4FB16B>
        COM_MTD_STD AddTextReplacement, ptr SPPHRASEREPLACEMENT
        COM_MTD_STD AddProperty, ptr SPPHRASEPROPERTY
        COM_MTD_STD GetResourceValue, LPCWSTR, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __ISpCFGInterpreter_INTERFACE_DEFINED__
      ifndef __ISpCFGInterpreter_INTERFACE_DEFINED__
      __ISpCFGInterpreter_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpCFGInterpreter:IID
      ;[...]
      COM_INTERFACE_BEG ISpCFGInterpreter, IUnknown, <F3D3F926-11FC-11D3-BB97-00C04F8EE6C0>
        COM_MTD_STD InitGrammar, LPCWSTR, ptr ptr
        COM_MTD_STD Interpret, ptr ISpPhraseBuilder, ULONG, ULONG, ptr ISpCFGInterpreterSite
      COM_INTERFACE_END
    endif
    SPCFGNOTIFY typedef SDWORD
    SPCFGN_ADD equ 0
    SPCFGN_REMOVE equ (SPCFGN_ADD + 1)
    SPCFGN_INVALIDATE equ (SPCFGN_REMOVE + 1)
    SPCFGN_ACTIVATE equ (SPCFGN_INVALIDATE + 1)
    SPCFGN_DEACTIVATE equ (SPCFGN_ACTIVATE + 1)

    SPRESULTTYPE typedef SDWORD
    SPRT_CFG equ 0
    SPRT_SLM equ 1
    SPRT_PROPRIETARY equ 2
    SPRT_FALSE_RECOGNITION equ (1 shl 2)

    SPPHRASEALT struct
      pPhrase POINTER ?
      ulStartElementInParent ULONG ?
      cElementsInParent ULONG ?
      cElementsInAlternate ULONG ?
      pvAltExtra POINTER ?
      cbAltExtra ULONG ?
    SPPHRASEALT ends
    tagSPPHRASEALT typedef SPPHRASEALT
    SPRECORESULTINFO struct
      cbSize ULONG ?
      eResultType SPRESULTTYPE ?
      fHypothesis BOOL ?
      fProprietaryAutoPause BOOL ?
      ullStreamPosStart ULONGLONG ?
      ullStreamPosEnd ULONGLONG ?
      hGrammar SPGRAMMARHANDLE ?
      ulSizeEngineData ULONG ?
      pvEngineData POINTER ?
      pPhrase POINTER ?
      aPhraseAlts POINTER ?
      ulNumAlts ULONG ?
    SPRECORESULTINFO ends
    SPWORDINFOOPT typedef SDWORD
    SPWIO_NONE equ 0
    SPWIO_WANT_TEXT equ 1

    SPRULEINFOOPT typedef SDWORD
    SPRIO_NONE equ 0

    SPPARSEINFO struct
      cbSize ULONG ?
      hRule SPRULEHANDLE ?
      ullAudioStreamPosition ULONGLONG ?
      ulAudioSize ULONG ?
      cTransitions ULONG ?
      pPath POINTER ?
      SREngineID GUID <>
      ulSREnginePrivateDataSize ULONG ?
      pSREnginePrivateData POINTER ?
      fHypothesis BOOL ?
    SPPARSEINFO ends
    externdef __MIDL_itf_sapiddk51_0000_0013_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0013_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpSREngineSite_INTERFACE_DEFINED__
      ifndef __ISpSREngineSite_INTERFACE_DEFINED__
      __ISpSREngineSite_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpSREngineSite:IID
      ;[...]
      COM_INTERFACE_BEG ISpSREngineSite, IUnknown, <3B414AEC-720C-4883-B9EF-178CD394FB3A>
        COM_MTD_STD Read, ptr, ULONG, ptr ULONG
        COM_MTD_STD DataAvailable, ptr ULONG
        COM_MTD_STD SetBufferNotifySize, ULONG
        COM_MTD_STD ParseFromTransitions, ptr SPPARSEINFO, ptr ptr ISpPhraseBuilder
        COM_MTD_STD Recognition, ptr SPRECORESULTINFO
        COM_MTD_STD AddEvent, ptr SPEVENT, SPRECOCONTEXTHANDLE
        COM_MTD_STD Synchronize, ULONGLONG
        COM_MTD_STD GetWordInfo, ptr SPWORDENTRY, SPWORDINFOOPT
        COM_MTD_STD SetWordClientContext, SPWORDHANDLE, ptr
        COM_MTD_STD GetRuleInfo, ptr SPRULEENTRY, SPRULEINFOOPT
        COM_MTD_STD SetRuleClientContext, SPRULEHANDLE, ptr
        COM_MTD_STD GetStateInfo, SPSTATEHANDLE, ptr SPSTATEINFO
        COM_MTD_STD GetResource, SPRULEHANDLE, LPCWSTR, ptr LPWSTR
        COM_MTD_STD GetTransitionProperty, SPTRANSITIONID, ptr ptr SPTRANSITIONPROPERTY
        COM_MTD_STD IsAlternate, SPRULEHANDLE, SPRULEHANDLE
        COM_MTD_STD GetMaxAlternates, SPRULEHANDLE, ptr ULONG
        COM_MTD_STD GetContextMaxAlternates, SPRECOCONTEXTHANDLE, ptr ULONG
        COM_MTD_STD UpdateRecoPos, ULONGLONG
      COM_INTERFACE_END
    endif
    SPPROPSRC typedef SDWORD
    SPPROPSRC_RECO_INST equ 0
    SPPROPSRC_RECO_CTX equ (SPPROPSRC_RECO_INST + 1)
    SPPROPSRC_RECO_GRAMMAR equ (SPPROPSRC_RECO_CTX + 1)

    externdef __MIDL_itf_sapiddk51_0000_0014_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0014_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ISpSREngine_INTERFACE_DEFINED__
      ifndef __ISpSREngine_INTERFACE_DEFINED__
      __ISpSREngine_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_ISpSREngine:IID
      ;[...]
      COM_INTERFACE_BEG ISpSREngine, IUnknown, <2F472991-854B-4465-B613-FBAFB3AD8ED8>
        COM_MTD_STD SetSite, ptr ISpSREngineSite
        COM_MTD_STD GetInputAudioFormat, ptr GUID, ptr WAVEFORMATEX, ptr GUID, ptr ptr WAVEFORMATEX
        COM_MTD_STD RecognizeStream, REFGUID, ptr WAVEFORMATEX, HANDLE, HANDLE, HANDLE, BOOL, BOOL, ptr ISpObjectToken
        COM_MTD_STD SetRecoProfile, ptr ISpObjectToken
        COM_MTD_STD OnCreateGrammar, ptr, SPGRAMMARHANDLE, ptr ptr
        COM_MTD_STD OnDeleteGrammar, ptr
        COM_MTD_STD LoadProprietaryGrammar, ptr, REFGUID, LPCWSTR, ptr, ULONG, SPLOADOPTIONS
        COM_MTD_STD UnloadProprietaryGrammar, ptr
        COM_MTD_STD SetProprietaryRuleState, ptr, LPCWSTR, ptr, SPRULESTATE, ptr ULONG
        COM_MTD_STD SetProprietaryRuleIdState, ptr, DWORD, SPRULESTATE
        COM_MTD_STD LoadSLM, ptr, LPCWSTR
        COM_MTD_STD UnloadSLM, ptr
        COM_MTD_STD SetSLMState, ptr, SPRULESTATE
        COM_MTD_STD SetWordSequenceData, ptr, ptr WCHAR, ULONG, ptr SPTEXTSELECTIONINFO
        COM_MTD_STD SetTextSelection, ptr, ptr SPTEXTSELECTIONINFO
        COM_MTD_STD IsPronounceable, ptr, LPCWSTR, ptr SPWORDPRONOUNCEABLE
        COM_MTD_STD OnCreateRecoContext, SPRECOCONTEXTHANDLE, ptr ptr
        COM_MTD_STD OnDeleteRecoContext, ptr
        COM_MTD_STD PrivateCall, ptr, PVOID, ULONG
        COM_MTD_STD SetAdaptationData, ptr, ptr WCHAR, ULONG
        COM_MTD_STD SetPropertyNum, SPPROPSRC, ptr, ptr WCHAR, LONG
        COM_MTD_STD GetPropertyNum, SPPROPSRC, ptr, ptr WCHAR, ptr LONG
        COM_MTD_STD SetPropertyString, SPPROPSRC, ptr, LPCWSTR, LPCWSTR
        COM_MTD_STD GetPropertyString, SPPROPSRC, ptr, LPCWSTR, ptr LPWSTR
        COM_MTD_STD SetGrammarState, ptr, SPGRAMMARSTATE
        COM_MTD_STD WordNotify, SPCFGNOTIFY, ULONG, ptr SPWORDENTRY
        COM_MTD_STD RuleNotify, SPCFGNOTIFY, ULONG, ptr SPRULEENTRY
        COM_MTD_STD PrivateCallEx, ptr, ptr, ULONG, ptr ptr, ptr ULONG
        COM_MTD_STD SetContextState, ptr, SPCONTEXTSTATE
      COM_INTERFACE_END
    endif
    SPPHRASEALTREQUEST struct
      ulStartElement ULONG ?
      cElements ULONG ?
      ulRequestAltCount ULONG ?
      pvResultExtra POINTER ?
      cbResultExtra ULONG ?
      pPhrase POINTER ?
      pRecoContext POINTER ?
    SPPHRASEALTREQUEST ends
    tagSPPHRASEALTREQUEST typedef SPPHRASEALTREQUEST
    externdef __MIDL_itf_sapiddk51_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_sapiddk51_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef ___ISpPrivateEngineCall_INTERFACE_DEFINED__
      ifndef ___ISpPrivateEngineCall_INTERFACE_DEFINED__
      ___ISpPrivateEngineCall_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID__ISpPrivateEngineCall:IID
      ;[...]
      COM_INTERFACE_BEG _ISpPrivateEngineCall, IUnknown, <8E7C791E-4467-11D3-9723-00C04F72DB08>
        COM_MTD_STD CallEngine, ptr, ULONG
        COM_MTD_STD CallEngineEx, ptr, ULONG, ptr ptr, ptr ULONG
      COM_INTERFACE_END
    endif
    ifndef __SpeechDDKLib_LIBRARY_DEFINED__
      ifndef __SpeechDDKLib_LIBRARY_DEFINED__
      __SpeechDDKLib_LIBRARY_DEFINED__ equ <>
      endif
      externdef LIBID_SpeechDDKLib:IID
      externdef CLSID_SpDataKey:CLSID
      ;[...]
      externdef CLSID_SpObjectTokenEnum:CLSID
      externdef CLSID_SpPhraseBuilder:CLSID
      externdef CLSID_SpITNProcessor:CLSID
      externdef CLSID_SpGrammarCompiler:CLSID
      externdef CLSID_SpGramCompBackend:CLSID
    endif
  endif
  externdef __MIDL_itf_sapiddk51_0000_0017_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_sapiddk51_0000_0017_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
