;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:52:12
;(C) G. Friedrich April 2024
;Source file: z:\fx\gen2\header\10.0.22000.0\um\activdbg.h
;             Created on (UTC) 01/01/2027 20:33:06
;             Last modified on (UTC) 01/01/2027 20:33:06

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
ifndef __activdbg_h__
  __activdbg_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IActiveScriptDebug32_FWD_DEFINED__
    __IActiveScriptDebug32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptDebug64_FWD_DEFINED__
    __IActiveScriptDebug64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteDebug32_FWD_DEFINED__
    __IActiveScriptSiteDebug32_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteDebug64_FWD_DEFINED__
    __IActiveScriptSiteDebug64_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptSiteDebugEx_FWD_DEFINED__
    __IActiveScriptSiteDebugEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptErrorDebug_FWD_DEFINED__
    __IActiveScriptErrorDebug_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugCodeContext_FWD_DEFINED__
    __IDebugCodeContext_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugExpression_FWD_DEFINED__
    __IDebugExpression_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugExpressionContext_FWD_DEFINED__
    __IDebugExpressionContext_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugExpressionCallBack_FWD_DEFINED__
    __IDebugExpressionCallBack_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugStackFrame_FWD_DEFINED__
    __IDebugStackFrame_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugStackFrameSniffer_FWD_DEFINED__
    __IDebugStackFrameSniffer_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugStackFrameSnifferEx32_FWD_DEFINED__
    __IDebugStackFrameSnifferEx32_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugStackFrameSnifferEx64_FWD_DEFINED__
    __IDebugStackFrameSnifferEx64_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugSyncOperation_FWD_DEFINED__
    __IDebugSyncOperation_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugAsyncOperation_FWD_DEFINED__
    __IDebugAsyncOperation_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugAsyncOperationCallBack_FWD_DEFINED__
    __IDebugAsyncOperationCallBack_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugCodeContexts_FWD_DEFINED__
    __IEnumDebugCodeContexts_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugStackFrames_FWD_DEFINED__
    __IEnumDebugStackFrames_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugStackFrames64_FWD_DEFINED__
    __IEnumDebugStackFrames64_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentInfo_FWD_DEFINED__
    __IDebugDocumentInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentProvider_FWD_DEFINED__
    __IDebugDocumentProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocument_FWD_DEFINED__
    __IDebugDocument_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentText_FWD_DEFINED__
    __IDebugDocumentText_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentTextEvents_FWD_DEFINED__
    __IDebugDocumentTextEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentTextAuthor_FWD_DEFINED__
    __IDebugDocumentTextAuthor_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentTextExternalAuthor_FWD_DEFINED__
    __IDebugDocumentTextExternalAuthor_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentHelper32_FWD_DEFINED__
    __IDebugDocumentHelper32_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentHelper64_FWD_DEFINED__
    __IDebugDocumentHelper64_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentHost_FWD_DEFINED__
    __IDebugDocumentHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugDocumentContext_FWD_DEFINED__
    __IDebugDocumentContext_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugSessionProvider_FWD_DEFINED__
    __IDebugSessionProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDebugger_FWD_DEFINED__
    __IApplicationDebugger_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDebuggerUI_FWD_DEFINED__
    __IApplicationDebuggerUI_FWD_DEFINED__ equ <>
  endif
  ifndef __IMachineDebugManager_FWD_DEFINED__
    __IMachineDebugManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IMachineDebugManagerCookie_FWD_DEFINED__
    __IMachineDebugManagerCookie_FWD_DEFINED__ equ <>
  endif
  ifndef __IMachineDebugManagerEvents_FWD_DEFINED__
    __IMachineDebugManagerEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IProcessDebugManager32_FWD_DEFINED__
    __IProcessDebugManager32_FWD_DEFINED__ equ <>
  endif
  ifndef __IProcessDebugManager64_FWD_DEFINED__
    __IProcessDebugManager64_FWD_DEFINED__ equ <>
  endif
  ifndef __IRemoteDebugApplication_FWD_DEFINED__
    __IRemoteDebugApplication_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplication32_FWD_DEFINED__
    __IDebugApplication32_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplication64_FWD_DEFINED__
    __IDebugApplication64_FWD_DEFINED__ equ <>
  endif
  ifndef __IRemoteDebugApplicationEvents_FWD_DEFINED__
    __IRemoteDebugApplicationEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplicationNode_FWD_DEFINED__
    __IDebugApplicationNode_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplicationNodeEvents_FWD_DEFINED__
    __IDebugApplicationNodeEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __AsyncIDebugApplicationNodeEvents_FWD_DEFINED__
    __AsyncIDebugApplicationNodeEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugThreadCall32_FWD_DEFINED__
    __IDebugThreadCall32_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugThreadCall64_FWD_DEFINED__
    __IDebugThreadCall64_FWD_DEFINED__ equ <>
  endif
  ifndef __IRemoteDebugApplicationThread_FWD_DEFINED__
    __IRemoteDebugApplicationThread_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplicationThread_FWD_DEFINED__
    __IDebugApplicationThread_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugApplicationThread64_FWD_DEFINED__
    __IDebugApplicationThread64_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugCookie_FWD_DEFINED__
    __IDebugCookie_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugApplicationNodes_FWD_DEFINED__
    __IEnumDebugApplicationNodes_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumRemoteDebugApplications_FWD_DEFINED__
    __IEnumRemoteDebugApplications_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumRemoteDebugApplicationThreads_FWD_DEFINED__
    __IEnumRemoteDebugApplicationThreads_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugFormatter_FWD_DEFINED__
    __IDebugFormatter_FWD_DEFINED__ equ <>
  endif
  ifndef __ISimpleConnectionPoint_FWD_DEFINED__
    __ISimpleConnectionPoint_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugHelper_FWD_DEFINED__
    __IDebugHelper_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugExpressionContexts_FWD_DEFINED__
    __IEnumDebugExpressionContexts_FWD_DEFINED__ equ <>
  endif
  ifndef __IProvideExpressionContexts_FWD_DEFINED__
    __IProvideExpressionContexts_FWD_DEFINED__ equ <>
  endif
  ifndef __IActiveScriptDebug32_FWD_DEFINED__
    ifndef __IActiveScriptDebug32_FWD_DEFINED__
    __IActiveScriptDebug32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActiveScriptDebug64_FWD_DEFINED__
    ifndef __IActiveScriptDebug64_FWD_DEFINED__
    __IActiveScriptDebug64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActiveScriptErrorDebug_FWD_DEFINED__
    ifndef __IActiveScriptErrorDebug_FWD_DEFINED__
    __IActiveScriptErrorDebug_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActiveScriptSiteDebug32_FWD_DEFINED__
    ifndef __IActiveScriptSiteDebug32_FWD_DEFINED__
    __IActiveScriptSiteDebug32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActiveScriptSiteDebug64_FWD_DEFINED__
    ifndef __IActiveScriptSiteDebug64_FWD_DEFINED__
    __IActiveScriptSiteDebug64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IActiveScriptSiteDebugEx_FWD_DEFINED__
    ifndef __IActiveScriptSiteDebugEx_FWD_DEFINED__
    __IActiveScriptSiteDebugEx_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IApplicationDebugger_FWD_DEFINED__
    ifndef __IApplicationDebugger_FWD_DEFINED__
    __IApplicationDebugger_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IApplicationDebuggerUI_FWD_DEFINED__
    ifndef __IApplicationDebuggerUI_FWD_DEFINED__
    __IApplicationDebuggerUI_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRemoteDebugApplication_FWD_DEFINED__
    ifndef __IRemoteDebugApplication_FWD_DEFINED__
    __IRemoteDebugApplication_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugApplication32_FWD_DEFINED__
    ifndef __IDebugApplication32_FWD_DEFINED__
    __IDebugApplication32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugApplication64_FWD_DEFINED__
    ifndef __IDebugApplication64_FWD_DEFINED__
    __IDebugApplication64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentInfo_FWD_DEFINED__
    ifndef __IDebugDocumentInfo_FWD_DEFINED__
    __IDebugDocumentInfo_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentProvider_FWD_DEFINED__
    ifndef __IDebugDocumentProvider_FWD_DEFINED__
    __IDebugDocumentProvider_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugApplicationNode_FWD_DEFINED__
    ifndef __IDebugApplicationNode_FWD_DEFINED__
    __IDebugApplicationNode_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugApplicationNodeEvents_FWD_DEFINED__
    ifndef __IDebugApplicationNodeEvents_FWD_DEFINED__
    __IDebugApplicationNodeEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRemoteDebugApplicationThread_FWD_DEFINED__
    ifndef __IRemoteDebugApplicationThread_FWD_DEFINED__
    __IRemoteDebugApplicationThread_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugApplicationThread_FWD_DEFINED__
    ifndef __IDebugApplicationThread_FWD_DEFINED__
    __IDebugApplicationThread_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugAsyncOperation_FWD_DEFINED__
    ifndef __IDebugAsyncOperation_FWD_DEFINED__
    __IDebugAsyncOperation_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugAsyncOperationCallBack_FWD_DEFINED__
    ifndef __IDebugAsyncOperationCallBack_FWD_DEFINED__
    __IDebugAsyncOperationCallBack_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugCodeContext_FWD_DEFINED__
    ifndef __IDebugCodeContext_FWD_DEFINED__
    __IDebugCodeContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugCookie_FWD_DEFINED__
    ifndef __IDebugCookie_FWD_DEFINED__
    __IDebugCookie_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocument_FWD_DEFINED__
    ifndef __IDebugDocument_FWD_DEFINED__
    __IDebugDocument_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentContext_FWD_DEFINED__
    ifndef __IDebugDocumentContext_FWD_DEFINED__
    __IDebugDocumentContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentHelper32_FWD_DEFINED__
    ifndef __IDebugDocumentHelper32_FWD_DEFINED__
    __IDebugDocumentHelper32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentHelper64_FWD_DEFINED__
    ifndef __IDebugDocumentHelper64_FWD_DEFINED__
    __IDebugDocumentHelper64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentHost_FWD_DEFINED__
    ifndef __IDebugDocumentHost_FWD_DEFINED__
    __IDebugDocumentHost_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentText_FWD_DEFINED__
    ifndef __IDebugDocumentText_FWD_DEFINED__
    __IDebugDocumentText_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentTextAuthor_FWD_DEFINED__
    ifndef __IDebugDocumentTextAuthor_FWD_DEFINED__
    __IDebugDocumentTextAuthor_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentTextEvents_FWD_DEFINED__
    ifndef __IDebugDocumentTextEvents_FWD_DEFINED__
    __IDebugDocumentTextEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugDocumentTextExternalAuthor_FWD_DEFINED__
    ifndef __IDebugDocumentTextExternalAuthor_FWD_DEFINED__
    __IDebugDocumentTextExternalAuthor_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugExpression_FWD_DEFINED__
    ifndef __IDebugExpression_FWD_DEFINED__
    __IDebugExpression_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugExpressionCallBack_FWD_DEFINED__
    ifndef __IDebugExpressionCallBack_FWD_DEFINED__
    __IDebugExpressionCallBack_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugExpressionContext_FWD_DEFINED__
    ifndef __IDebugExpressionContext_FWD_DEFINED__
    __IDebugExpressionContext_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugFormatter_FWD_DEFINED__
    ifndef __IDebugFormatter_FWD_DEFINED__
    __IDebugFormatter_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugHelper_FWD_DEFINED__
    ifndef __IDebugHelper_FWD_DEFINED__
    __IDebugHelper_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugSessionProvider_FWD_DEFINED__
    ifndef __IDebugSessionProvider_FWD_DEFINED__
    __IDebugSessionProvider_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugStackFrame_FWD_DEFINED__
    ifndef __IDebugStackFrame_FWD_DEFINED__
    __IDebugStackFrame_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugStackFrameSniffer_FWD_DEFINED__
    ifndef __IDebugStackFrameSniffer_FWD_DEFINED__
    __IDebugStackFrameSniffer_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugStackFrameSnifferEx32_FWD_DEFINED__
    ifndef __IDebugStackFrameSnifferEx32_FWD_DEFINED__
    __IDebugStackFrameSnifferEx32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugStackFrameSnifferEx64_FWD_DEFINED__
    ifndef __IDebugStackFrameSnifferEx64_FWD_DEFINED__
    __IDebugStackFrameSnifferEx64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugSyncOperation_FWD_DEFINED__
    ifndef __IDebugSyncOperation_FWD_DEFINED__
    __IDebugSyncOperation_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugThreadCall32_FWD_DEFINED__
    ifndef __IDebugThreadCall32_FWD_DEFINED__
    __IDebugThreadCall32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IDebugThreadCall64_FWD_DEFINED__
    ifndef __IDebugThreadCall64_FWD_DEFINED__
    __IDebugThreadCall64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumDebugApplicationNodes_FWD_DEFINED__
    ifndef __IEnumDebugApplicationNodes_FWD_DEFINED__
    __IEnumDebugApplicationNodes_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumDebugCodeContexts_FWD_DEFINED__
    ifndef __IEnumDebugCodeContexts_FWD_DEFINED__
    __IEnumDebugCodeContexts_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumDebugExpressionContexts_FWD_DEFINED__
    ifndef __IEnumDebugExpressionContexts_FWD_DEFINED__
    __IEnumDebugExpressionContexts_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumDebugStackFrames_FWD_DEFINED__
    ifndef __IEnumDebugStackFrames_FWD_DEFINED__
    __IEnumDebugStackFrames_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumDebugStackFrames64_FWD_DEFINED__
    ifndef __IEnumDebugStackFrames64_FWD_DEFINED__
    __IEnumDebugStackFrames64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumRemoteDebugApplications_FWD_DEFINED__
    ifndef __IEnumRemoteDebugApplications_FWD_DEFINED__
    __IEnumRemoteDebugApplications_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumRemoteDebugApplicationThreads_FWD_DEFINED__
    ifndef __IEnumRemoteDebugApplicationThreads_FWD_DEFINED__
    __IEnumRemoteDebugApplicationThreads_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IProcessDebugManager32_FWD_DEFINED__
    ifndef __IProcessDebugManager32_FWD_DEFINED__
    __IProcessDebugManager32_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IProcessDebugManager64_FWD_DEFINED__
    ifndef __IProcessDebugManager64_FWD_DEFINED__
    __IProcessDebugManager64_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IProvideExpressionContexts_FWD_DEFINED__
    ifndef __IProvideExpressionContexts_FWD_DEFINED__
    __IProvideExpressionContexts_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMachineDebugManager_FWD_DEFINED__
    ifndef __IMachineDebugManager_FWD_DEFINED__
    __IMachineDebugManager_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMachineDebugManagerCookie_FWD_DEFINED__
    ifndef __IMachineDebugManagerCookie_FWD_DEFINED__
    __IMachineDebugManagerCookie_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IMachineDebugManagerEvents_FWD_DEFINED__
    ifndef __IMachineDebugManagerEvents_FWD_DEFINED__
    __IMachineDebugManagerEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IRemoteDebugApplicationEvents_FWD_DEFINED__
    ifndef __IRemoteDebugApplicationEvents_FWD_DEFINED__
    __IRemoteDebugApplicationEvents_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ISimpleConnectionPoint_FWD_DEFINED__
    ifndef __ISimpleConnectionPoint_FWD_DEFINED__
    __ISimpleConnectionPoint_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __ProcessDebugManager_FWD_DEFINED__
    __ProcessDebugManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DebugHelper_FWD_DEFINED__
    __DebugHelper_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __CDebugDocumentHelper_FWD_DEFINED__
    __CDebugDocumentHelper_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __MachineDebugManager_RETAIL_FWD_DEFINED__
    __MachineDebugManager_RETAIL_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __MachineDebugManager_DEBUG_FWD_DEFINED__
    __MachineDebugManager_DEBUG_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DefaultDebugSessionProvider_FWD_DEFINED__
    __DefaultDebugSessionProvider_FWD_DEFINED__ equ <>
    ;[...]
  endif
  include ocidl.inc
  include activscp.inc
  include dbgprop.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef __ActivDbg_h
      __ActivDbg_h equ <>
      BREAKPOINT_STATE typedef SDWORD
      BREAKPOINT_DELETED equ 0
      BREAKPOINT_DISABLED equ 1
      BREAKPOINT_ENABLED equ 2
      tagBREAKPOINT_STATE typedef BREAKPOINT_STATE

      APPBREAKFLAGS typedef DWORD
      APPBREAKFLAG_DEBUGGER_BLOCK equ (1h)
      APPBREAKFLAG_DEBUGGER_HALT equ (2h)
      APPBREAKFLAG_STEP equ (10000h)
      APPBREAKFLAG_NESTED equ (20000h)
      APPBREAKFLAG_STEPTYPE_SOURCE equ (0)
      APPBREAKFLAG_STEPTYPE_BYTECODE equ (100000h)
      APPBREAKFLAG_STEPTYPE_MACHINE equ (200000h)
      APPBREAKFLAG_STEPTYPE_MASK equ (0f00000h)
      APPBREAKFLAG_IN_BREAKPOINT equ (80000000h)
      BREAKREASON typedef SDWORD
      BREAKREASON_STEP equ 0
      BREAKREASON_BREAKPOINT equ (BREAKREASON_STEP + 1)
      BREAKREASON_DEBUGGER_BLOCK equ (BREAKREASON_BREAKPOINT + 1)
      BREAKREASON_HOST_INITIATED equ (BREAKREASON_DEBUGGER_BLOCK + 1)
      BREAKREASON_LANGUAGE_INITIATED equ (BREAKREASON_HOST_INITIATED + 1)
      BREAKREASON_DEBUGGER_HALT equ (BREAKREASON_LANGUAGE_INITIATED + 1)
      BREAKREASON_ERROR equ (BREAKREASON_DEBUGGER_HALT + 1)
      BREAKREASON_JIT equ (BREAKREASON_ERROR + 1)
      BREAKREASON_MUTATION_BREAKPOINT equ (BREAKREASON_JIT + 1)
      tagBREAKREASON typedef BREAKREASON

      BREAKRESUMEACTION typedef SDWORD
      BREAKRESUMEACTION_ABORT equ 0
      BREAKRESUMEACTION_CONTINUE equ (BREAKRESUMEACTION_ABORT + 1)
      BREAKRESUMEACTION_STEP_INTO equ (BREAKRESUMEACTION_CONTINUE + 1)
      BREAKRESUMEACTION_STEP_OVER equ (BREAKRESUMEACTION_STEP_INTO + 1)
      BREAKRESUMEACTION_STEP_OUT equ (BREAKRESUMEACTION_STEP_OVER + 1)
      BREAKRESUMEACTION_IGNORE equ (BREAKRESUMEACTION_STEP_OUT + 1)
      BREAKRESUMEACTION_STEP_DOCUMENT equ (BREAKRESUMEACTION_IGNORE + 1)
      tagBREAKRESUME_ACTION typedef BREAKRESUMEACTION

      ERRORRESUMEACTION typedef SDWORD
      ERRORRESUMEACTION_ReexecuteErrorStatement equ 0
      ERRORRESUMEACTION_AbortCallAndReturnErrorToCaller equ (ERRORRESUMEACTION_ReexecuteErrorStatement + 1)
      ERRORRESUMEACTION_SkipErrorStatement equ (ERRORRESUMEACTION_AbortCallAndReturnErrorToCaller + 1)
      tagERRORRESUMEACTION typedef ERRORRESUMEACTION

      DOCUMENTNAMETYPE typedef SDWORD
      DOCUMENTNAMETYPE_APPNODE equ 0
      DOCUMENTNAMETYPE_TITLE equ (DOCUMENTNAMETYPE_APPNODE + 1)
      DOCUMENTNAMETYPE_FILE_TAIL equ (DOCUMENTNAMETYPE_TITLE + 1)
      DOCUMENTNAMETYPE_URL equ (DOCUMENTNAMETYPE_FILE_TAIL + 1)
      DOCUMENTNAMETYPE_UNIQUE_TITLE equ (DOCUMENTNAMETYPE_URL + 1)
      DOCUMENTNAMETYPE_SOURCE_MAP_URL equ (DOCUMENTNAMETYPE_UNIQUE_TITLE + 1)
      tagDOCUMENTNAMETYPE typedef DOCUMENTNAMETYPE

      SOURCE_TEXT_ATTR typedef WORD
      SOURCETEXT_ATTR_KEYWORD equ (1h)
      SOURCETEXT_ATTR_COMMENT equ (2h)
      SOURCETEXT_ATTR_NONSOURCE equ (4h)
      SOURCETEXT_ATTR_OPERATOR equ (8h)
      SOURCETEXT_ATTR_NUMBER equ (10h)
      SOURCETEXT_ATTR_STRING equ (20h)
      SOURCETEXT_ATTR_FUNCTION_START equ (40h)
      TEXT_DOC_ATTR typedef DWORD
      TEXT_DOC_ATTR_READONLY equ (1h)
      TEXT_DOC_ATTR_TYPE_PRIMARY equ (2h)
      TEXT_DOC_ATTR_TYPE_WORKER equ (4h)
      TEXT_DOC_ATTR_TYPE_SCRIPT equ (8h)
      DEBUG_TEXT_ISEXPRESSION equ (1h)
      DEBUG_TEXT_RETURNVALUE equ (2h)
      DEBUG_TEXT_NOSIDEEFFECTS equ (4h)
      DEBUG_TEXT_ALLOWBREAKPOINTS equ (8h)
      DEBUG_TEXT_ALLOWERRORREPORT equ (10h)
      DEBUG_TEXT_EVALUATETOCODECONTEXT equ (20h)
      DEBUG_TEXT_ISNONUSERCODE equ (40h)
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IActiveScriptDebug equ <IActiveScriptDebug64>
          IID_IActiveScriptDebug equ <IID_IActiveScriptDebug64>
        else
          ifndef IActiveScriptDebug
          IActiveScriptDebug equ <IActiveScriptDebug32>
          endif
          ifndef IID_IActiveScriptDebug
          IID_IActiveScriptDebug equ <IID_IActiveScriptDebug32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptDebug32_INTERFACE_DEFINED__
        __IActiveScriptDebug32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptDebug32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptDebug32, IUnknown, <51973C10-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetScriptTextAttributes, LPCOLESTR, ULONG, LPCOLESTR, DWORD, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD GetScriptletTextAttributes, LPCOLESTR, ULONG, LPCOLESTR, DWORD, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD EnumCodeContextsOfPosition, DWORD, ULONG, ULONG, ptr ptr IEnumDebugCodeContexts
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptDebug64_INTERFACE_DEFINED__
        __IActiveScriptDebug64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptDebug64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptDebug64, IUnknown, <bc437e23-f5b8-47f4-bb79-7d1ce5483b86>
          COM_MTD_STD GetScriptTextAttributes, LPCOLESTR, ULONG, LPCOLESTR, DWORD, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD GetScriptletTextAttributes, LPCOLESTR, ULONG, LPCOLESTR, DWORD, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD EnumCodeContextsOfPosition, DWORDLONG, ULONG, ULONG, ptr ptr IEnumDebugCodeContexts
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IActiveScriptSiteDebug equ <IActiveScriptSiteDebug64>
          IID_IActiveScriptSiteDebug equ <IID_IActiveScriptSiteDebug64>
        else
          ifndef IActiveScriptSiteDebug
          IActiveScriptSiteDebug equ <IActiveScriptSiteDebug32>
          endif
          ifndef IID_IActiveScriptSiteDebug
          IID_IActiveScriptSiteDebug equ <IID_IActiveScriptSiteDebug32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IActiveScriptSiteDebug32_INTERFACE_DEFINED__
        __IActiveScriptSiteDebug32_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteDebug32:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteDebug32, IUnknown, <51973C11-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocumentContextFromPosition, DWORD, ULONG, ULONG, ptr ptr IDebugDocumentContext
          COM_MTD_STD GetApplication, ptr ptr IDebugApplication32
          COM_MTD_STD GetRootApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD OnScriptErrorDebug, ptr IActiveScriptErrorDebug, ptr BOOL, ptr BOOL
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteDebug64_INTERFACE_DEFINED__
        __IActiveScriptSiteDebug64_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteDebug64:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteDebug64, IUnknown, <d6b96b0a-7463-402c-92ac-89984226942f>
          COM_MTD_STD GetDocumentContextFromPosition, DWORDLONG, ULONG, ULONG, ptr ptr IDebugDocumentContext
          COM_MTD_STD GetApplication, ptr ptr IDebugApplication64
          COM_MTD_STD GetRootApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD OnScriptErrorDebug, ptr IActiveScriptErrorDebug, ptr BOOL, ptr BOOL
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptSiteDebugEx_INTERFACE_DEFINED__
        __IActiveScriptSiteDebugEx_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptSiteDebugEx:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptSiteDebugEx, IUnknown, <BB722CCB-6AD2-41c6-B780-AF9C03EE69F5>
          COM_MTD_STD OnCanNotJITScriptErrorDebug, ptr IActiveScriptErrorDebug, ptr BOOL
        COM_INTERFACE_END
      endif
      ifndef __IActiveScriptErrorDebug_INTERFACE_DEFINED__
        __IActiveScriptErrorDebug_INTERFACE_DEFINED__ equ <>
        externdef IID_IActiveScriptErrorDebug:IID
        ;[...]
        COM_INTERFACE_BEG IActiveScriptErrorDebug, IActiveScriptError, <51973C12-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocumentContext, ptr ptr IDebugDocumentContext
          COM_MTD_STD GetStackFrame, ptr ptr IDebugStackFrame
        COM_INTERFACE_END
      endif
      ifndef __IDebugCodeContext_INTERFACE_DEFINED__
        __IDebugCodeContext_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugCodeContext:IID
        ;[...]
        COM_INTERFACE_BEG IDebugCodeContext, IUnknown, <51973C13-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocumentContext, ptr ptr IDebugDocumentContext
          COM_MTD_STD SetBreakPoint, BREAKPOINT_STATE
        COM_INTERFACE_END
      endif
      ifndef __IDebugExpression_INTERFACE_DEFINED__
        __IDebugExpression_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugExpression:IID
        ;[...]
        COM_INTERFACE_BEG IDebugExpression, IUnknown, <51973C14-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Start, ptr IDebugExpressionCallBack
          COM_MTD_STD Abort
          COM_MTD_STD QueryIsComplete
          COM_MTD_STD GetResultAsString, ptr HRESULT, ptr BSTR
          COM_MTD_STD GetResultAsDebugProperty, ptr HRESULT, ptr ptr IDebugProperty
        COM_INTERFACE_END
      endif
      ifndef __IDebugExpressionContext_INTERFACE_DEFINED__
        __IDebugExpressionContext_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugExpressionContext:IID
        ;[...]
        COM_INTERFACE_BEG IDebugExpressionContext, IUnknown, <51973C15-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD ParseLanguageText, LPCOLESTR, UINT, LPCOLESTR, DWORD, ptr ptr IDebugExpression
          COM_MTD_STD GetLanguageInfo, ptr BSTR, ptr GUID
        COM_INTERFACE_END
      endif
      ifndef __IDebugExpressionCallBack_INTERFACE_DEFINED__
        __IDebugExpressionCallBack_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugExpressionCallBack:IID
        ;[...]
        COM_INTERFACE_BEG IDebugExpressionCallBack, IUnknown, <51973C16-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD onComplete
        COM_INTERFACE_END
      endif
      ifndef __IDebugStackFrame_INTERFACE_DEFINED__
        __IDebugStackFrame_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugStackFrame:IID
        ;[...]
        COM_INTERFACE_BEG IDebugStackFrame, IUnknown, <51973C17-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetCodeContext, ptr ptr IDebugCodeContext
          COM_MTD_STD GetDescriptionString, BOOL, ptr BSTR
          COM_MTD_STD GetLanguageString, BOOL, ptr BSTR
          COM_MTD_STD GetThread, ptr ptr IDebugApplicationThread
          COM_MTD_STD GetDebugProperty, ptr ptr IDebugProperty
        COM_INTERFACE_END
      endif
      ifndef __IDebugStackFrameSniffer_INTERFACE_DEFINED__
        __IDebugStackFrameSniffer_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugStackFrameSniffer:IID
        ;[...]
        COM_INTERFACE_BEG IDebugStackFrameSniffer, IUnknown, <51973C18-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD EnumStackFrames, ptr ptr IEnumDebugStackFrames
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IDebugStackFrameSnifferEx equ <IDebugStackFrameSnifferEx64>
          IID_IDebugStackFrameSnifferEx equ <IID_IDebugStackFrameSnifferEx64>
          EnumStackFramesEx equ <EnumStackFramesEx64>
        else
          ifndef IDebugStackFrameSnifferEx
          IDebugStackFrameSnifferEx equ <IDebugStackFrameSnifferEx32>
          endif
          ifndef IID_IDebugStackFrameSnifferEx
          IID_IDebugStackFrameSnifferEx equ <IID_IDebugStackFrameSnifferEx32>
          endif
          ifndef EnumStackFramesEx
          EnumStackFramesEx equ <EnumStackFramesEx32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0012_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0012_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugStackFrameSnifferEx32_INTERFACE_DEFINED__
        __IDebugStackFrameSnifferEx32_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugStackFrameSnifferEx32:IID
        ;[...]
        COM_INTERFACE_BEG IDebugStackFrameSnifferEx32, IDebugStackFrameSniffer, <51973C19-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD EnumStackFramesEx32, DWORD, ptr ptr IEnumDebugStackFrames
        COM_INTERFACE_END
      endif
      ifndef __IDebugStackFrameSnifferEx64_INTERFACE_DEFINED__
        __IDebugStackFrameSnifferEx64_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugStackFrameSnifferEx64:IID
        ;[...]
        COM_INTERFACE_BEG IDebugStackFrameSnifferEx64, IDebugStackFrameSniffer, <8cd12af4-49c1-4d52-8d8a-c146f47581aa>
          COM_MTD_STD EnumStackFramesEx64, DWORDLONG, ptr ptr IEnumDebugStackFrames64
        COM_INTERFACE_END
      endif
      ifndef __IDebugSyncOperation_INTERFACE_DEFINED__
        __IDebugSyncOperation_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugSyncOperation:IID
        ;[...]
        COM_INTERFACE_BEG IDebugSyncOperation, IUnknown, <51973C1a-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetTargetThread, ptr ptr IDebugApplicationThread
          COM_MTD_STD Execute, ptr ptr IUnknown
          COM_MTD_STD InProgressAbort
        COM_INTERFACE_END
      endif
      ifndef __IDebugAsyncOperation_INTERFACE_DEFINED__
        __IDebugAsyncOperation_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugAsyncOperation:IID
        ;[...]
        COM_INTERFACE_BEG IDebugAsyncOperation, IUnknown, <51973C1b-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetSyncDebugOperation, ptr ptr IDebugSyncOperation
          COM_MTD_STD Start, ptr IDebugAsyncOperationCallBack
          COM_MTD_STD Abort
          COM_MTD_STD QueryIsComplete
          COM_MTD_STD GetResult, ptr HRESULT, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IDebugAsyncOperationCallBack_INTERFACE_DEFINED__
        __IDebugAsyncOperationCallBack_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugAsyncOperationCallBack:IID
        ;[...]
        COM_INTERFACE_BEG IDebugAsyncOperationCallBack, IUnknown, <51973C1c-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD onComplete
        COM_INTERFACE_END
      endif
      ifndef __IEnumDebugCodeContexts_INTERFACE_DEFINED__
        __IEnumDebugCodeContexts_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumDebugCodeContexts:IID
        ;[...]
        COM_INTERFACE_BEG IEnumDebugCodeContexts, IUnknown, <51973C1d-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr ptr IDebugCodeContext, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumDebugCodeContexts
        COM_INTERFACE_END
        @ProtoOnce IEnumDebugCodeContexts_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugCodeContexts, :ULONG, :ptr ptr IDebugCodeContext, :ptr ULONG>
        @ProtoOnce IEnumDebugCodeContexts_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      DebugStackFrameDescriptor struct
        pdsf POINTER ?
        dwMin DWORD ?
        dwLim DWORD ?
        fFinal BOOL ?
        punkFinal POINTER ?
      DebugStackFrameDescriptor ends
      tagDebugStackFrameDescriptor typedef DebugStackFrameDescriptor
      DebugStackFrameDescriptor64 struct
        pdsf POINTER ?
        dwMin DWORDLONG ?
        dwLim DWORDLONG ?
        fFinal BOOL ?
        punkFinal POINTER ?
      DebugStackFrameDescriptor64 ends
      tagDebugStackFrameDescriptor64 typedef DebugStackFrameDescriptor64
      externdef __MIDL_itf_activdbg_0000_0018_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0018_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumDebugStackFrames_INTERFACE_DEFINED__
        __IEnumDebugStackFrames_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumDebugStackFrames:IID
        ;[...]
        COM_INTERFACE_BEG IEnumDebugStackFrames, IUnknown, <51973C1e-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr DebugStackFrameDescriptor, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumDebugStackFrames
        COM_INTERFACE_END
        @ProtoOnce IEnumDebugStackFrames_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames, :ULONG, :ptr DebugStackFrameDescriptor, :ptr ULONG>
        @ProtoOnce IEnumDebugStackFrames_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IEnumDebugStackFrames64_INTERFACE_DEFINED__
        __IEnumDebugStackFrames64_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumDebugStackFrames64:IID
        ;[...]
        COM_INTERFACE_BEG IEnumDebugStackFrames64, IEnumDebugStackFrames, <0dc38853-c1b0-4176-a984-b298361027af>
          COM_MTD_STD Next64, ULONG, ptr DebugStackFrameDescriptor64, ptr ULONG
        COM_INTERFACE_END
        @ProtoOnce IEnumDebugStackFrames64_RemoteNext64_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames64, :ULONG, :ptr DebugStackFrameDescriptor64, :ptr ULONG>
        @ProtoOnce IEnumDebugStackFrames64_RemoteNext64_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IDebugDocumentInfo_INTERFACE_DEFINED__
        __IDebugDocumentInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentInfo:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentInfo, IUnknown, <51973C1f-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetName, DOCUMENTNAMETYPE, ptr BSTR
          COM_MTD_STD GetDocumentClassId, ptr CLSID
        COM_INTERFACE_END
      endif
      ifndef __IDebugDocumentProvider_INTERFACE_DEFINED__
        __IDebugDocumentProvider_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentProvider:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentProvider, IDebugDocumentInfo, <51973C20-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocument, ptr ptr IDebugDocument
        COM_INTERFACE_END
      endif
      ifndef __IDebugDocument_INTERFACE_DEFINED__
        __IDebugDocument_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocument:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocument, IDebugDocumentInfo, <51973C21-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentText_INTERFACE_DEFINED__
        __IDebugDocumentText_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentText:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentText, IDebugDocumentInfo, <51973C22-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocumentAttributes, ptr TEXT_DOC_ATTR
          COM_MTD_STD GetSize, ptr ULONG, ptr ULONG
          COM_MTD_STD GetPositionOfLine, ULONG, ptr ULONG
          COM_MTD_STD GetLineOfPosition, ULONG, ptr ULONG, ptr ULONG
          COM_MTD_STD GetText, ULONG, ptr WCHAR, ptr SOURCE_TEXT_ATTR, ptr ULONG, ULONG
          COM_MTD_STD GetPositionOfContext, ptr IDebugDocumentContext, ptr ULONG, ptr ULONG
          COM_MTD_STD GetContextOfPosition, ULONG, ULONG, ptr ptr IDebugDocumentContext
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentTextEvents_INTERFACE_DEFINED__
        __IDebugDocumentTextEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentTextEvents:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentTextEvents, IUnknown, <51973C23-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD onDestroy
          COM_MTD_STD onInsertText, ULONG, ULONG
          COM_MTD_STD onRemoveText, ULONG, ULONG
          COM_MTD_STD onReplaceText, ULONG, ULONG
          COM_MTD_STD onUpdateTextAttributes, ULONG, ULONG
          COM_MTD_STD onUpdateDocumentAttributes, TEXT_DOC_ATTR
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentTextAuthor_INTERFACE_DEFINED__
        __IDebugDocumentTextAuthor_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentTextAuthor:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentTextAuthor, IDebugDocumentText, <51973C24-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD InsertText, ULONG, ULONG, ptr OLECHAR
          COM_MTD_STD RemoveText, ULONG, ULONG
          COM_MTD_STD ReplaceText, ULONG, ULONG, ptr OLECHAR
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentTextExternalAuthor_INTERFACE_DEFINED__
        __IDebugDocumentTextExternalAuthor_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentTextExternalAuthor:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentTextExternalAuthor, IUnknown, <51973C25-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetPathName, ptr BSTR, ptr BOOL
          COM_MTD_STD GetFileName, ptr BSTR
          COM_MTD_STD NotifyChanged
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IDebugDocumentHelper equ <IDebugDocumentHelper64>
          IID_IDebugDocumentHelper equ <IID_IDebugDocumentHelper64>
        else
          ifndef IDebugDocumentHelper
          IDebugDocumentHelper equ <IDebugDocumentHelper32>
          endif
          ifndef IID_IDebugDocumentHelper
          IID_IDebugDocumentHelper equ <IID_IDebugDocumentHelper32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentHelper32_INTERFACE_DEFINED__
        __IDebugDocumentHelper32_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentHelper32:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentHelper32, IUnknown, <51973C26-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Init, ptr IDebugApplication32, LPCOLESTR, LPCOLESTR, TEXT_DOC_ATTR
          COM_MTD_STD Attach, ptr IDebugDocumentHelper32
          COM_MTD_STD Detach
          COM_MTD_STD AddUnicodeText, LPCOLESTR
          COM_MTD_STD AddDBCSText, LPCSTR
          COM_MTD_STD SetDebugDocumentHost, ptr IDebugDocumentHost
          COM_MTD_STD AddDeferredText, ULONG, DWORD
          COM_MTD_STD DefineScriptBlock, ULONG, ULONG, ptr IActiveScript, BOOL, ptr DWORD
          COM_MTD_STD SetDefaultTextAttr, SOURCE_TEXT_ATTR
          COM_MTD_STD SetTextAttributes, ULONG, ULONG, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD SetLongName, LPCOLESTR
          COM_MTD_STD SetShortName, LPCOLESTR
          COM_MTD_STD SetDocumentAttr, TEXT_DOC_ATTR
          COM_MTD_STD GetDebugApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD GetScriptBlockInfo, DWORD, ptr ptr IActiveScript, ptr ULONG, ptr ULONG
          COM_MTD_STD CreateDebugDocumentContext, ULONG, ULONG, ptr ptr IDebugDocumentContext
          COM_MTD_STD BringDocumentToTop
          COM_MTD_STD BringDocumentContextToTop, ptr IDebugDocumentContext
        COM_INTERFACE_END
      endif
      ifndef __IDebugDocumentHelper64_INTERFACE_DEFINED__
        __IDebugDocumentHelper64_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentHelper64:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentHelper64, IUnknown, <c4c7363c-20fd-47f9-bd82-4855e0150871>
          COM_MTD_STD Init, ptr IDebugApplication64, LPCOLESTR, LPCOLESTR, TEXT_DOC_ATTR
          COM_MTD_STD Attach, ptr IDebugDocumentHelper64
          COM_MTD_STD Detach
          COM_MTD_STD AddUnicodeText, LPCOLESTR
          COM_MTD_STD AddDBCSText, LPCSTR
          COM_MTD_STD SetDebugDocumentHost, ptr IDebugDocumentHost
          COM_MTD_STD AddDeferredText, ULONG, DWORD
          COM_MTD_STD DefineScriptBlock, ULONG, ULONG, ptr IActiveScript, BOOL, ptr DWORDLONG
          COM_MTD_STD SetDefaultTextAttr, SOURCE_TEXT_ATTR
          COM_MTD_STD SetTextAttributes, ULONG, ULONG, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD SetLongName, LPCOLESTR
          COM_MTD_STD SetShortName, LPCOLESTR
          COM_MTD_STD SetDocumentAttr, TEXT_DOC_ATTR
          COM_MTD_STD GetDebugApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD GetScriptBlockInfo, DWORDLONG, ptr ptr IActiveScript, ptr ULONG, ptr ULONG
          COM_MTD_STD CreateDebugDocumentContext, ULONG, ULONG, ptr ptr IDebugDocumentContext
          COM_MTD_STD BringDocumentToTop
          COM_MTD_STD BringDocumentContextToTop, ptr IDebugDocumentContext
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentHost_INTERFACE_DEFINED__
        __IDebugDocumentHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentHost:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentHost, IUnknown, <51973C27-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDeferredText, DWORD, ptr WCHAR, ptr SOURCE_TEXT_ATTR, ptr ULONG, ULONG
          COM_MTD_STD GetScriptTextAttributes, LPCOLESTR, ULONG, LPCOLESTR, DWORD, ptr SOURCE_TEXT_ATTR
          COM_MTD_STD OnCreateDocumentContext, ptr ptr IUnknown
          COM_MTD_STD GetPathName, ptr BSTR, ptr BOOL
          COM_MTD_STD GetFileName, ptr BSTR
          COM_MTD_STD NotifyChanged
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_activdbg_0000_0030_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0030_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugDocumentContext_INTERFACE_DEFINED__
        __IDebugDocumentContext_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugDocumentContext:IID
        ;[...]
        COM_INTERFACE_BEG IDebugDocumentContext, IUnknown, <51973C28-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetDocument, ptr ptr IDebugDocument
          COM_MTD_STD EnumCodeContexts, ptr ptr IEnumDebugCodeContexts
        COM_INTERFACE_END
      endif
      ifndef __IDebugSessionProvider_INTERFACE_DEFINED__
        __IDebugSessionProvider_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugSessionProvider:IID
        ;[...]
        COM_INTERFACE_BEG IDebugSessionProvider, IUnknown, <51973C29-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD StartDebugSession, ptr IRemoteDebugApplication
        COM_INTERFACE_END
      endif
      ifndef __IApplicationDebugger_INTERFACE_DEFINED__
        __IApplicationDebugger_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationDebugger:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationDebugger, IUnknown, <51973C2a-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD QueryAlive
          COM_MTD_STD CreateInstanceAtDebugger, REFCLSID, ptr IUnknown, DWORD, REFIID, ptr ptr IUnknown
          COM_MTD_STD onDebugOutput, LPCOLESTR
          COM_MTD_STD onHandleBreakPoint, ptr IRemoteDebugApplicationThread, BREAKREASON, ptr IActiveScriptErrorDebug
          COM_MTD_STD onClose
          COM_MTD_STD onDebuggerEvent, REFIID, ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __IApplicationDebuggerUI_INTERFACE_DEFINED__
        __IApplicationDebuggerUI_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationDebuggerUI:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationDebuggerUI, IUnknown, <51973C2b-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD BringDocumentToTop, ptr IDebugDocumentText
          COM_MTD_STD BringDocumentContextToTop, ptr IDebugDocumentContext
        COM_INTERFACE_END
      endif
      externdef CLSID_MachineDebugManager:CLSID
      externdef __MIDL_itf_activdbg_0000_0034_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0034_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMachineDebugManager_INTERFACE_DEFINED__
        __IMachineDebugManager_INTERFACE_DEFINED__ equ <>
        externdef IID_IMachineDebugManager:IID
        ;[...]
        COM_INTERFACE_BEG IMachineDebugManager, IUnknown, <51973C2c-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD AddApplication, ptr IRemoteDebugApplication, ptr DWORD
          COM_MTD_STD RemoveApplication, DWORD
          COM_MTD_STD EnumApplications, ptr ptr IEnumRemoteDebugApplications
        COM_INTERFACE_END
      endif
      ifndef __IMachineDebugManagerCookie_INTERFACE_DEFINED__
        __IMachineDebugManagerCookie_INTERFACE_DEFINED__ equ <>
        externdef IID_IMachineDebugManagerCookie:IID
        ;[...]
        COM_INTERFACE_BEG IMachineDebugManagerCookie, IUnknown, <51973C2d-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD AddApplication, ptr IRemoteDebugApplication, DWORD, ptr DWORD
          COM_MTD_STD RemoveApplication, DWORD, DWORD
          COM_MTD_STD EnumApplications, ptr ptr IEnumRemoteDebugApplications
        COM_INTERFACE_END
      endif
      ifndef __IMachineDebugManagerEvents_INTERFACE_DEFINED__
        __IMachineDebugManagerEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IMachineDebugManagerEvents:IID
        ;[...]
        COM_INTERFACE_BEG IMachineDebugManagerEvents, IUnknown, <51973C2e-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD onAddApplication, ptr IRemoteDebugApplication, DWORD
          COM_MTD_STD onRemoveApplication, ptr IRemoteDebugApplication, DWORD
        COM_INTERFACE_END
      endif
      externdef CLSID_ProcessDebugManager:CLSID
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IProcessDebugManager equ <IProcessDebugManager64>
          IID_IProcessDebugManager equ <IID_IProcessDebugManager64>
        else
          ifndef IProcessDebugManager
          IProcessDebugManager equ <IProcessDebugManager32>
          endif
          ifndef IID_IProcessDebugManager
          IID_IProcessDebugManager equ <IID_IProcessDebugManager32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0037_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0037_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IProcessDebugManager32_INTERFACE_DEFINED__
        __IProcessDebugManager32_INTERFACE_DEFINED__ equ <>
        externdef IID_IProcessDebugManager32:IID
        ;[...]
        COM_INTERFACE_BEG IProcessDebugManager32, IUnknown, <51973C2f-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD CreateApplication, ptr ptr IDebugApplication32
          COM_MTD_STD GetDefaultApplication, ptr ptr IDebugApplication32
          COM_MTD_STD AddApplication, ptr IDebugApplication32, ptr DWORD
          COM_MTD_STD RemoveApplication, DWORD
          COM_MTD_STD CreateDebugDocumentHelper, ptr IUnknown, ptr ptr IDebugDocumentHelper32
        COM_INTERFACE_END
      endif
      ifndef __IProcessDebugManager64_INTERFACE_DEFINED__
        __IProcessDebugManager64_INTERFACE_DEFINED__ equ <>
        externdef IID_IProcessDebugManager64:IID
        ;[...]
        COM_INTERFACE_BEG IProcessDebugManager64, IUnknown, <56b9fc1c-63a9-4cc1-ac21-087d69a17fab>
          COM_MTD_STD CreateApplication, ptr ptr IDebugApplication64
          COM_MTD_STD GetDefaultApplication, ptr ptr IDebugApplication64
          COM_MTD_STD AddApplication, ptr IDebugApplication64, ptr DWORD
          COM_MTD_STD RemoveApplication, DWORD
          COM_MTD_STD CreateDebugDocumentHelper, ptr IUnknown, ptr ptr IDebugDocumentHelper64
        COM_INTERFACE_END
      endif
      ifndef __IRemoteDebugApplication_INTERFACE_DEFINED__
        __IRemoteDebugApplication_INTERFACE_DEFINED__ equ <>
        externdef IID_IRemoteDebugApplication:IID
        ;[...]
        COM_INTERFACE_BEG IRemoteDebugApplication, IUnknown, <51973C30-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD ResumeFromBreakPoint, ptr IRemoteDebugApplicationThread, BREAKRESUMEACTION, ERRORRESUMEACTION
          COM_MTD_STD CauseBreak
          COM_MTD_STD ConnectDebugger, ptr IApplicationDebugger
          COM_MTD_STD DisconnectDebugger
          COM_MTD_STD GetDebugger, ptr ptr IApplicationDebugger
          COM_MTD_STD CreateInstanceAtApplication, REFCLSID, ptr IUnknown, DWORD, REFIID, ptr ptr IUnknown
          COM_MTD_STD QueryAlive
          COM_MTD_STD EnumThreads, ptr ptr IEnumRemoteDebugApplicationThreads
          COM_MTD_STD GetName, ptr BSTR
          COM_MTD_STD GetRootNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD EnumGlobalExpressionContexts, ptr ptr IEnumDebugExpressionContexts
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IDebugApplication equ <IDebugApplication64>
          IID_IDebugApplication equ <IID_IDebugApplication64>
        else
          ifndef IDebugApplication
          IDebugApplication equ <IDebugApplication32>
          endif
          ifndef IID_IDebugApplication
          IID_IDebugApplication equ <IID_IDebugApplication32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0040_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0040_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugApplication32_INTERFACE_DEFINED__
        __IDebugApplication32_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplication32:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplication32, IRemoteDebugApplication, <51973C32-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD SetName, LPCOLESTR
          COM_MTD_STD StepOutComplete
          COM_MTD_STD DebugOutput, LPCOLESTR
          COM_MTD_STD StartDebugSession
          COM_MTD_STD HandleBreakPoint, BREAKREASON, ptr BREAKRESUMEACTION
          COM_MTD_STD Close
          COM_MTD_STD GetBreakFlags, ptr APPBREAKFLAGS, ptr ptr IRemoteDebugApplicationThread
          COM_MTD_STD GetCurrentThread, ptr ptr IDebugApplicationThread
          COM_MTD_STD CreateAsyncDebugOperation, ptr IDebugSyncOperation, ptr ptr IDebugAsyncOperation
          COM_MTD_STD AddStackFrameSniffer, ptr IDebugStackFrameSniffer, ptr DWORD
          COM_MTD_STD RemoveStackFrameSniffer, DWORD
          COM_MTD_STD QueryCurrentThreadIsDebuggerThread
          COM_MTD_STD SynchronousCallInDebuggerThread, ptr IDebugThreadCall32, DWORD, DWORD, DWORD
          COM_MTD_STD CreateApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD FireDebuggerEvent, REFGUID, ptr IUnknown
          COM_MTD_STD HandleRuntimeError, ptr IActiveScriptErrorDebug, ptr IActiveScriptSite, ptr BREAKRESUMEACTION, ptr ERRORRESUMEACTION, ptr BOOL
          COM_MTD_STD FCanJitDebug
          COM_MTD_STD FIsAutoJitDebugEnabled
          COM_MTD_STD AddGlobalExpressionContextProvider, ptr IProvideExpressionContexts, ptr DWORD
          COM_MTD_STD RemoveGlobalExpressionContextProvider, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IDebugApplication64_INTERFACE_DEFINED__
        __IDebugApplication64_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplication64:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplication64, IRemoteDebugApplication, <4dedc754-04c7-4f10-9e60-16a390fe6e62>
          COM_MTD_STD SetName, LPCOLESTR
          COM_MTD_STD StepOutComplete
          COM_MTD_STD DebugOutput, LPCOLESTR
          COM_MTD_STD StartDebugSession
          COM_MTD_STD HandleBreakPoint, BREAKREASON, ptr BREAKRESUMEACTION
          COM_MTD_STD Close
          COM_MTD_STD GetBreakFlags, ptr APPBREAKFLAGS, ptr ptr IRemoteDebugApplicationThread
          COM_MTD_STD GetCurrentThread, ptr ptr IDebugApplicationThread
          COM_MTD_STD CreateAsyncDebugOperation, ptr IDebugSyncOperation, ptr ptr IDebugAsyncOperation
          COM_MTD_STD AddStackFrameSniffer, ptr IDebugStackFrameSniffer, ptr DWORD
          COM_MTD_STD RemoveStackFrameSniffer, DWORD
          COM_MTD_STD QueryCurrentThreadIsDebuggerThread
          COM_MTD_STD SynchronousCallInDebuggerThread, ptr IDebugThreadCall64, DWORDLONG, DWORDLONG, DWORDLONG
          COM_MTD_STD CreateApplicationNode, ptr ptr IDebugApplicationNode
          COM_MTD_STD FireDebuggerEvent, REFGUID, ptr IUnknown
          COM_MTD_STD HandleRuntimeError, ptr IActiveScriptErrorDebug, ptr IActiveScriptSite, ptr BREAKRESUMEACTION, ptr ERRORRESUMEACTION, ptr BOOL
          COM_MTD_STD FCanJitDebug
          COM_MTD_STD FIsAutoJitDebugEnabled
          COM_MTD_STD AddGlobalExpressionContextProvider, ptr IProvideExpressionContexts, ptr DWORDLONG
          COM_MTD_STD RemoveGlobalExpressionContextProvider, DWORDLONG
        COM_INTERFACE_END
      endif
      ifndef __IRemoteDebugApplicationEvents_INTERFACE_DEFINED__
        __IRemoteDebugApplicationEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IRemoteDebugApplicationEvents:IID
        ;[...]
        COM_INTERFACE_BEG IRemoteDebugApplicationEvents, IUnknown, <51973C33-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD OnConnectDebugger, ptr IApplicationDebugger
          COM_MTD_STD OnDisconnectDebugger
          COM_MTD_STD OnSetName, LPCOLESTR
          COM_MTD_STD OnDebugOutput, LPCOLESTR
          COM_MTD_STD OnClose
          COM_MTD_STD OnEnterBreakPoint, ptr IRemoteDebugApplicationThread
          COM_MTD_STD OnLeaveBreakPoint, ptr IRemoteDebugApplicationThread
          COM_MTD_STD OnCreateThread, ptr IRemoteDebugApplicationThread
          COM_MTD_STD OnDestroyThread, ptr IRemoteDebugApplicationThread
          COM_MTD_STD OnBreakFlagChange, APPBREAKFLAGS, ptr IRemoteDebugApplicationThread
        COM_INTERFACE_END
      endif
      ifndef __IDebugApplicationNode_INTERFACE_DEFINED__
        __IDebugApplicationNode_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplicationNode:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplicationNode, IDebugDocumentProvider, <51973C34-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD EnumChildren, ptr ptr IEnumDebugApplicationNodes
          COM_MTD_STD GetParent, ptr ptr IDebugApplicationNode
          COM_MTD_STD SetDocumentProvider, ptr IDebugDocumentProvider
          COM_MTD_STD Close
          COM_MTD_STD Attach, ptr IDebugApplicationNode
          COM_MTD_STD Detach
        COM_INTERFACE_END
      endif
      ifndef __IDebugApplicationNodeEvents_INTERFACE_DEFINED__
        __IDebugApplicationNodeEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplicationNodeEvents:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplicationNodeEvents, IUnknown, <51973C35-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD onAddChild, ptr IDebugApplicationNode
          COM_MTD_STD onRemoveChild, ptr IDebugApplicationNode
          COM_MTD_STD onDetach
          COM_MTD_STD onAttach, ptr IDebugApplicationNode
        COM_INTERFACE_END
      endif
      ifndef __AsyncIDebugApplicationNodeEvents_INTERFACE_DEFINED__
        __AsyncIDebugApplicationNodeEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_AsyncIDebugApplicationNodeEvents:IID
        ;[...]
        COM_INTERFACE_BEG AsyncIDebugApplicationNodeEvents, IUnknown, <a2e3aa3b-aa8d-4ebf-84cd-648b737b8c13>
          COM_MTD_STD Begin_onAddChild, ptr IDebugApplicationNode
          COM_MTD_STD Finish_onAddChild
          COM_MTD_STD Begin_onRemoveChild, ptr IDebugApplicationNode
          COM_MTD_STD Finish_onRemoveChild
          COM_MTD_STD Begin_onDetach
          COM_MTD_STD Finish_onDetach
          COM_MTD_STD Begin_onAttach, ptr IDebugApplicationNode
          COM_MTD_STD Finish_onAttach
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          IDebugThreadCall equ <IDebugThreadCall64>
          IID_IDebugThreadCall equ <IID_IDebugThreadCall64>
        else
          ifndef IDebugThreadCall
          IDebugThreadCall equ <IDebugThreadCall32>
          endif
          ifndef IID_IDebugThreadCall
          IID_IDebugThreadCall equ <IID_IDebugThreadCall32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0045_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0045_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugThreadCall32_INTERFACE_DEFINED__
        __IDebugThreadCall32_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugThreadCall32:IID
        ;[...]
        COM_INTERFACE_BEG IDebugThreadCall32, IUnknown, <51973C36-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD ThreadCallHandler, DWORD, DWORD, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IDebugThreadCall64_INTERFACE_DEFINED__
        __IDebugThreadCall64_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugThreadCall64:IID
        ;[...]
        COM_INTERFACE_BEG IDebugThreadCall64, IUnknown, <cb3fa335-e979-42fd-9fcf-a7546a0f3905>
          COM_MTD_STD ThreadCallHandler, DWORDLONG, DWORDLONG, DWORDLONG
        COM_INTERFACE_END
      endif
      ifndef __IRemoteDebugApplicationThread_INTERFACE_DEFINED__
        __IRemoteDebugApplicationThread_INTERFACE_DEFINED__ equ <>
        THREAD_STATE typedef DWORD
        THREAD_STATE_RUNNING equ (1h)
        THREAD_STATE_SUSPENDED equ (2h)
        THREAD_BLOCKED equ (4h)
        THREAD_OUT_OF_CONTEXT equ (8h)
        externdef IID_IRemoteDebugApplicationThread:IID
        ;[...]
        COM_INTERFACE_BEG IRemoteDebugApplicationThread, IUnknown, <51973C37-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetSystemThreadId, ptr DWORD
          COM_MTD_STD GetApplication, ptr ptr IRemoteDebugApplication
          COM_MTD_STD EnumStackFrames, ptr ptr IEnumDebugStackFrames
          COM_MTD_STD GetDescription, ptr BSTR, ptr BSTR
          COM_MTD_STD SetNextStatement, ptr IDebugStackFrame, ptr IDebugCodeContext
          COM_MTD_STD GetState, ptr DWORD
          COM_MTD_STD Suspend, ptr DWORD
          COM_MTD_STD Resume, ptr DWORD
          COM_MTD_STD GetSuspendCount, ptr DWORD
        COM_INTERFACE_END
      endif
      ifndef DISABLE_ACTIVDBG_INTERFACE_WRAPPERS
        ifdef _WIN64
          SynchronousCallIntoThread equ <SynchronousCallIntoThread64>
        else
          ifndef SynchronousCallIntoThread
          SynchronousCallIntoThread equ <SynchronousCallIntoThread32>
          endif
        endif
      endif
      externdef __MIDL_itf_activdbg_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugApplicationThread_INTERFACE_DEFINED__
        __IDebugApplicationThread_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplicationThread:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplicationThread, IRemoteDebugApplicationThread, <51973C38-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD SynchronousCallIntoThread32, ptr IDebugThreadCall32, DWORD, DWORD, DWORD
          COM_MTD_STD QueryIsCurrentThread
          COM_MTD_STD QueryIsDebuggerThread
          COM_MTD_STD SetDescription, LPCOLESTR
          COM_MTD_STD SetStateString, LPCOLESTR
        COM_INTERFACE_END
      endif
      ifndef __IDebugApplicationThread64_INTERFACE_DEFINED__
        __IDebugApplicationThread64_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugApplicationThread64:IID
        ;[...]
        COM_INTERFACE_BEG IDebugApplicationThread64, IDebugApplicationThread, <9dac5886-dbad-456d-9dee-5dec39ab3dda>
          COM_MTD_STD SynchronousCallIntoThread64, ptr IDebugThreadCall64, DWORDLONG, DWORDLONG, DWORDLONG
        COM_INTERFACE_END
      endif
      ifndef __IDebugCookie_INTERFACE_DEFINED__
        __IDebugCookie_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugCookie:IID
        ;[...]
        COM_INTERFACE_BEG IDebugCookie, IUnknown, <51973C39-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD SetDebugCookie, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IEnumDebugApplicationNodes_INTERFACE_DEFINED__
        __IEnumDebugApplicationNodes_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumDebugApplicationNodes:IID
        ;[...]
        COM_INTERFACE_BEG IEnumDebugApplicationNodes, IUnknown, <51973C3a-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr ptr IDebugApplicationNode, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumDebugApplicationNodes
        COM_INTERFACE_END
        @ProtoOnce IEnumDebugApplicationNodes_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugApplicationNodes, :ULONG, :ptr ptr IDebugApplicationNode, :ptr ULONG>
        @ProtoOnce IEnumDebugApplicationNodes_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IEnumRemoteDebugApplications_INTERFACE_DEFINED__
        __IEnumRemoteDebugApplications_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumRemoteDebugApplications:IID
        ;[...]
        COM_INTERFACE_BEG IEnumRemoteDebugApplications, IUnknown, <51973C3b-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr ptr IRemoteDebugApplication, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumRemoteDebugApplications
        COM_INTERFACE_END
        @ProtoOnce IEnumRemoteDebugApplications_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplications, :ULONG, :ptr ptr IRemoteDebugApplication, :ptr ULONG>
        @ProtoOnce IEnumRemoteDebugApplications_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IEnumRemoteDebugApplicationThreads_INTERFACE_DEFINED__
        __IEnumRemoteDebugApplicationThreads_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumRemoteDebugApplicationThreads:IID
        ;[...]
        COM_INTERFACE_BEG IEnumRemoteDebugApplicationThreads, IUnknown, <51973C3c-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr ptr IRemoteDebugApplicationThread, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumRemoteDebugApplicationThreads
        COM_INTERFACE_END
        @ProtoOnce IEnumRemoteDebugApplicationThreads_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplicationThreads, :ULONG, :ptr ptr IRemoteDebugApplicationThread, :ptr ULONG>
        @ProtoOnce IEnumRemoteDebugApplicationThreads_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IDebugFormatter_INTERFACE_DEFINED__
        __IDebugFormatter_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugFormatter:IID
        ;[...]
        COM_INTERFACE_BEG IDebugFormatter, IUnknown, <51973C05-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetStringForVariant, ptr VARIANT, ULONG, ptr BSTR
          COM_MTD_STD GetVariantForString, LPCOLESTR, ptr VARIANT
          COM_MTD_STD GetStringForVarType, VARTYPE, ptr TYPEDESC, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __ISimpleConnectionPoint_INTERFACE_DEFINED__
        __ISimpleConnectionPoint_INTERFACE_DEFINED__ equ <>
        externdef IID_ISimpleConnectionPoint:IID
        ;[...]
        COM_INTERFACE_BEG ISimpleConnectionPoint, IUnknown, <51973C3e-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD GetEventCount, ptr ULONG
          COM_MTD_STD DescribeEvents, ULONG, ULONG, ptr DISPID, ptr BSTR, ptr ULONG
          COM_MTD_STD Advise, ptr IDispatch, ptr DWORD
          COM_MTD_STD Unadvise, DWORD
        COM_INTERFACE_END
      endif
      externdef CLSID_DebugHelper:CLSID
      externdef __MIDL_itf_activdbg_0000_0056_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_activdbg_0000_0056_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDebugHelper_INTERFACE_DEFINED__
        __IDebugHelper_INTERFACE_DEFINED__ equ <>
        externdef IID_IDebugHelper:IID
        ;[...]
        COM_INTERFACE_BEG IDebugHelper, IUnknown, <51973C3f-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD CreatePropertyBrowser, ptr VARIANT, LPCOLESTR, ptr IDebugApplicationThread, ptr ptr IDebugProperty
          COM_MTD_STD CreatePropertyBrowserEx, ptr VARIANT, LPCOLESTR, ptr IDebugApplicationThread, ptr IDebugFormatter, ptr ptr IDebugProperty
          COM_MTD_STD CreateSimpleConnectionPoint, ptr IDispatch, ptr ptr ISimpleConnectionPoint
        COM_INTERFACE_END
      endif
      ifndef __IEnumDebugExpressionContexts_INTERFACE_DEFINED__
        __IEnumDebugExpressionContexts_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumDebugExpressionContexts:IID
        ;[...]
        COM_INTERFACE_BEG IEnumDebugExpressionContexts, IUnknown, <51973C40-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD Next, ULONG, ptr ptr IDebugExpressionContext, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumDebugExpressionContexts
        COM_INTERFACE_END
        @ProtoOnce IEnumDebugExpressionContexts_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugExpressionContexts, :ULONG, :ptr ptr IDebugExpressionContext, :ptr ULONG>
        @ProtoOnce IEnumDebugExpressionContexts_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IProvideExpressionContexts_INTERFACE_DEFINED__
        __IProvideExpressionContexts_INTERFACE_DEFINED__ equ <>
        externdef IID_IProvideExpressionContexts:IID
        ;[...]
        COM_INTERFACE_BEG IProvideExpressionContexts, IUnknown, <51973C41-CB0C-11d0-B5C9-00A0244A0E7A>
          COM_MTD_STD EnumExpressionContexts, ptr ptr IEnumDebugExpressionContexts
        COM_INTERFACE_END
      endif
      ifndef __ProcessDebugManagerLib_LIBRARY_DEFINED__
        __ProcessDebugManagerLib_LIBRARY_DEFINED__ equ <>
        externdef CLSID_CDebugDocumentHelper:CLSID
        ifdef DEBUG
          MachineDebugManger equ <MachineDebugManager_DEBUG>
          ;CLSID_MachineDebugManager: Overrides\CLSID_MachineDebugManager.inc
          ;The symbol is declared above with externdef
        else
          ifndef MachineDebugManger
          MachineDebugManger equ <MachineDebugManager_RETAIL>
          endif
          ;CLSID_MachineDebugManager: Overrides\CLSID_MachineDebugManager.inc
          ;The symbol is declared above with externdef
        endif
        externdef LIBID_ProcessDebugManagerLib:IID
        externdef CLSID_ProcessDebugManager:CLSID
        ;[...]
        externdef CLSID_DebugHelper:CLSID
        externdef CLSID_CDebugDocumentHelper:CLSID
        externdef CLSID_MachineDebugManager_RETAIL:CLSID
        externdef CLSID_MachineDebugManager_DEBUG:CLSID
        externdef CLSID_DefaultDebugSessionProvider:CLSID
      endif
    endif
  endif
  externdef __MIDL_itf_activdbg_0000_0060_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_activdbg_0000_0060_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce IEnumDebugCodeContexts_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugCodeContexts, :ULONG, :ptr ptr IDebugCodeContext, :ptr ULONG>
  @ProtoOnce IEnumDebugCodeContexts_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugCodeContexts, :ULONG, :ptr ptr IDebugCodeContext, :ptr ULONG>
  @ProtoOnce IEnumDebugStackFrames_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames, :ULONG, :ptr DebugStackFrameDescriptor, :ptr ULONG>
  @ProtoOnce IEnumDebugStackFrames_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames, :ULONG, :ptr DebugStackFrameDescriptor, :ptr ULONG>
  @ProtoOnce IEnumDebugStackFrames64_Next64_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames64, :ULONG, :ptr DebugStackFrameDescriptor64, :ptr ULONG>
  @ProtoOnce IEnumDebugStackFrames64_Next64_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugStackFrames64, :ULONG, :ptr DebugStackFrameDescriptor64, :ptr ULONG>
  @ProtoOnce IEnumDebugApplicationNodes_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugApplicationNodes, :ULONG, :ptr ptr IDebugApplicationNode, :ptr ULONG>
  @ProtoOnce IEnumDebugApplicationNodes_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugApplicationNodes, :ULONG, :ptr ptr IDebugApplicationNode, :ptr ULONG>
  @ProtoOnce IEnumRemoteDebugApplications_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplications, :ULONG, :ptr ptr IRemoteDebugApplication, :ptr ULONG>
  @ProtoOnce IEnumRemoteDebugApplications_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplications, :ULONG, :ptr ptr IRemoteDebugApplication, :ptr ULONG>
  @ProtoOnce IEnumRemoteDebugApplicationThreads_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplicationThreads, :ULONG, :ptr ptr IRemoteDebugApplicationThread, :ptr ULONG>
  @ProtoOnce IEnumRemoteDebugApplicationThreads_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumRemoteDebugApplicationThreads, :ULONG, :ptr ptr IRemoteDebugApplicationThread, :ptr ULONG>
  @ProtoOnce IEnumDebugExpressionContexts_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugExpressionContexts, :ULONG, :ptr ptr IDebugExpressionContext, :ptr ULONG>
  @ProtoOnce IEnumDebugExpressionContexts_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugExpressionContexts, :ULONG, :ptr ptr IDebugExpressionContext, :ptr ULONG>
  ;[...]
endif
