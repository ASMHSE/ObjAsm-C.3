;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\shared\rpcnterr.h
;             Created on (UTC) 21/06/2021 17:58:16
;             Last modified on (UTC) 21/06/2021 17:58:16

include winapifamily.inc
ifndef __RPCNTERR_H__
  __RPCNTERR_H__ equ <>
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    if  not Defined(_KRPCENV_)
      RPC_S_OK equ <ERROR_SUCCESS>
      RPC_S_INVALID_ARG equ <ERROR_INVALID_PARAMETER>
      RPC_S_OUT_OF_MEMORY equ <ERROR_OUTOFMEMORY>
      RPC_S_OUT_OF_THREADS equ <ERROR_MAX_THRDS_REACHED>
      RPC_S_INVALID_LEVEL equ <ERROR_INVALID_PARAMETER>
      RPC_S_BUFFER_TOO_SMALL equ <ERROR_INSUFFICIENT_BUFFER>
      RPC_S_INVALID_SECURITY_DESC equ <ERROR_INVALID_SECURITY_DESCR>
      RPC_S_ACCESS_DENIED equ <ERROR_ACCESS_DENIED>
      RPC_S_SERVER_OUT_OF_MEMORY equ <ERROR_NOT_ENOUGH_SERVER_MEMORY>
      RPC_S_ASYNC_CALL_PENDING equ <ERROR_IO_PENDING>
      RPC_S_UNKNOWN_PRINCIPAL equ <ERROR_NONE_MAPPED>
      RPC_S_TIMEOUT equ <ERROR_TIMEOUT>
      if (NTDDI_VERSION ge NTDDI_VISTA)
        RPC_S_NOT_ENOUGH_QUOTA equ <ERROR_NOT_ENOUGH_QUOTA>
      endif
      RPC_X_NO_MEMORY equ <RPC_S_OUT_OF_MEMORY>
      RPC_X_INVALID_BOUND equ <RPC_S_INVALID_BOUND>
      RPC_X_INVALID_TAG equ <RPC_S_INVALID_TAG>
      RPC_X_ENUM_VALUE_TOO_LARGE equ <RPC_X_ENUM_VALUE_OUT_OF_RANGE>
      RPC_X_SS_CONTEXT_MISMATCH equ <ERROR_INVALID_HANDLE>
      RPC_X_INVALID_BUFFER equ <ERROR_INVALID_USER_BUFFER>
      RPC_X_PIPE_APP_MEMORY equ <ERROR_OUTOFMEMORY>
      RPC_X_INVALID_PIPE_OPERATION equ <RPC_X_WRONG_PIPE_ORDER>
    else
      ifndef RPC_S_OK
      RPC_S_OK equ <STATUS_SUCCESS>
      endif
      if Defined(RPC_S_INVALID_STRING_BINDING)
      endif
      ifndef RPC_S_INVALID_STRING_BINDING
      RPC_S_INVALID_STRING_BINDING equ <RPC_NT_INVALID_STRING_BINDING>
      endif
      if Defined(RPC_S_WRONG_KIND_OF_BINDING)
      endif
      ifndef RPC_S_WRONG_KIND_OF_BINDING
      RPC_S_WRONG_KIND_OF_BINDING equ <RPC_NT_WRONG_KIND_OF_BINDING>
      endif
      if Defined(RPC_S_INVALID_BINDING)
      endif
      ifndef RPC_S_INVALID_BINDING
      RPC_S_INVALID_BINDING equ <RPC_NT_INVALID_BINDING>
      endif
      if Defined(RPC_S_PROTSEQ_NOT_SUPPORTED)
      endif
      ifndef RPC_S_PROTSEQ_NOT_SUPPORTED
      RPC_S_PROTSEQ_NOT_SUPPORTED equ <RPC_NT_PROTSEQ_NOT_SUPPORTED>
      endif
      if Defined(RPC_S_INVALID_RPC_PROTSEQ)
      endif
      ifndef RPC_S_INVALID_RPC_PROTSEQ
      RPC_S_INVALID_RPC_PROTSEQ equ <RPC_NT_INVALID_RPC_PROTSEQ>
      endif
      if Defined(RPC_S_INVALID_STRING_UUID)
      endif
      ifndef RPC_S_INVALID_STRING_UUID
      RPC_S_INVALID_STRING_UUID equ <RPC_NT_INVALID_STRING_UUID>
      endif
      if Defined(RPC_S_INVALID_ENDPOINT_FORMAT)
      endif
      ifndef RPC_S_INVALID_ENDPOINT_FORMAT
      RPC_S_INVALID_ENDPOINT_FORMAT equ <RPC_NT_INVALID_ENDPOINT_FORMAT>
      endif
      if Defined(RPC_S_INVALID_NET_ADDR)
      endif
      ifndef RPC_S_INVALID_NET_ADDR
      RPC_S_INVALID_NET_ADDR equ <RPC_NT_INVALID_NET_ADDR>
      endif
      if Defined(RPC_S_NO_ENDPOINT_FOUND)
      endif
      ifndef RPC_S_NO_ENDPOINT_FOUND
      RPC_S_NO_ENDPOINT_FOUND equ <RPC_NT_NO_ENDPOINT_FOUND>
      endif
      if Defined(RPC_S_INVALID_TIMEOUT)
      endif
      ifndef RPC_S_INVALID_TIMEOUT
      RPC_S_INVALID_TIMEOUT equ <RPC_NT_INVALID_TIMEOUT>
      endif
      if Defined(RPC_S_OBJECT_NOT_FOUND)
      endif
      ifndef RPC_S_OBJECT_NOT_FOUND
      RPC_S_OBJECT_NOT_FOUND equ <RPC_NT_OBJECT_NOT_FOUND>
      endif
      if Defined(RPC_S_ALREADY_REGISTERED)
      endif
      ifndef RPC_S_ALREADY_REGISTERED
      RPC_S_ALREADY_REGISTERED equ <RPC_NT_ALREADY_REGISTERED>
      endif
      if Defined(RPC_S_TYPE_ALREADY_REGISTERED)
      endif
      ifndef RPC_S_TYPE_ALREADY_REGISTERED
      RPC_S_TYPE_ALREADY_REGISTERED equ <RPC_NT_TYPE_ALREADY_REGISTERED>
      endif
      if Defined(RPC_S_ALREADY_LISTENING)
      endif
      ifndef RPC_S_ALREADY_LISTENING
      RPC_S_ALREADY_LISTENING equ <RPC_NT_ALREADY_LISTENING>
      endif
      if Defined(RPC_S_NO_PROTSEQS_REGISTERED)
      endif
      ifndef RPC_S_NO_PROTSEQS_REGISTERED
      RPC_S_NO_PROTSEQS_REGISTERED equ <RPC_NT_NO_PROTSEQS_REGISTERED>
      endif
      if Defined(RPC_S_NOT_LISTENING)
      endif
      ifndef RPC_S_NOT_LISTENING
      RPC_S_NOT_LISTENING equ <RPC_NT_NOT_LISTENING>
      endif
      if Defined(RPC_S_UNKNOWN_MGR_TYPE)
      endif
      ifndef RPC_S_UNKNOWN_MGR_TYPE
      RPC_S_UNKNOWN_MGR_TYPE equ <RPC_NT_UNKNOWN_MGR_TYPE>
      endif
      if Defined(RPC_S_UNKNOWN_IF)
      endif
      ifndef RPC_S_UNKNOWN_IF
      RPC_S_UNKNOWN_IF equ <RPC_NT_UNKNOWN_IF>
      endif
      if Defined(RPC_S_NO_BINDINGS)
      endif
      ifndef RPC_S_NO_BINDINGS
      RPC_S_NO_BINDINGS equ <RPC_NT_NO_BINDINGS>
      endif
      if Defined(RPC_S_NO_MORE_BINDINGS)
      endif
      ifndef RPC_S_NO_MORE_BINDINGS
      RPC_S_NO_MORE_BINDINGS equ <RPC_NT_NO_MORE_BINDINGS>
      endif
      if Defined(RPC_S_NO_PROTSEQS)
      endif
      ifndef RPC_S_NO_PROTSEQS
      RPC_S_NO_PROTSEQS equ <RPC_NT_NO_PROTSEQS>
      endif
      if Defined(RPC_S_CANT_CREATE_ENDPOINT)
      endif
      ifndef RPC_S_CANT_CREATE_ENDPOINT
      RPC_S_CANT_CREATE_ENDPOINT equ <RPC_NT_CANT_CREATE_ENDPOINT>
      endif
      if Defined(RPC_S_OUT_OF_RESOURCES)
      endif
      ifndef RPC_S_OUT_OF_RESOURCES
      RPC_S_OUT_OF_RESOURCES equ <RPC_NT_OUT_OF_RESOURCES>
      endif
      if Defined(RPC_S_SERVER_UNAVAILABLE)
      endif
      ifndef RPC_S_SERVER_UNAVAILABLE
      RPC_S_SERVER_UNAVAILABLE equ <RPC_NT_SERVER_UNAVAILABLE>
      endif
      if Defined(RPC_S_SERVER_TOO_BUSY)
      endif
      ifndef RPC_S_SERVER_TOO_BUSY
      RPC_S_SERVER_TOO_BUSY equ <RPC_NT_SERVER_TOO_BUSY>
      endif
      if Defined(RPC_S_INVALID_NETWORK_OPTIONS)
      endif
      ifndef RPC_S_INVALID_NETWORK_OPTIONS
      RPC_S_INVALID_NETWORK_OPTIONS equ <RPC_NT_INVALID_NETWORK_OPTIONS>
      endif
      if Defined(RPC_S_NO_CALL_ACTIVE)
      endif
      ifndef RPC_S_NO_CALL_ACTIVE
      RPC_S_NO_CALL_ACTIVE equ <RPC_NT_NO_CALL_ACTIVE>
      endif
      if Defined(RPC_S_CALL_FAILED)
      endif
      ifndef RPC_S_CALL_FAILED
      RPC_S_CALL_FAILED equ <RPC_NT_CALL_FAILED>
      endif
      if Defined(RPC_S_CALL_CANCELLED)
      endif
      ifndef RPC_S_CALL_CANCELLED
      RPC_S_CALL_CANCELLED equ <RPC_NT_CALL_CANCELLED>
      endif
      if Defined(RPC_S_CALL_FAILED_DNE)
      endif
      ifndef RPC_S_CALL_FAILED_DNE
      RPC_S_CALL_FAILED_DNE equ <RPC_NT_CALL_FAILED_DNE>
      endif
      if Defined(RPC_S_PROTOCOL_ERROR)
      endif
      ifndef RPC_S_PROTOCOL_ERROR
      RPC_S_PROTOCOL_ERROR equ <RPC_NT_PROTOCOL_ERROR>
      endif
      if Defined(RPC_S_UNSUPPORTED_TRANS_SYN)
      endif
      ifndef RPC_S_UNSUPPORTED_TRANS_SYN
      RPC_S_UNSUPPORTED_TRANS_SYN equ <RPC_NT_UNSUPPORTED_TRANS_SYN>
      endif
      if Defined(RPC_S_SERVER_OUT_OF_MEMORY)
      endif
      ifndef RPC_S_SERVER_OUT_OF_MEMORY
      RPC_S_SERVER_OUT_OF_MEMORY equ <STATUS_INSUFF_SERVER_RESOURCES>
      endif
      if Defined(RPC_S_UNSUPPORTED_TYPE)
      endif
      ifndef RPC_S_UNSUPPORTED_TYPE
      RPC_S_UNSUPPORTED_TYPE equ <RPC_NT_UNSUPPORTED_TYPE>
      endif
      if Defined(RPC_S_INVALID_TAG)
      endif
      ifndef RPC_S_INVALID_TAG
      RPC_S_INVALID_TAG equ <RPC_NT_INVALID_TAG>
      endif
      if Defined(RPC_S_INVALID_BOUND)
      endif
      ifndef RPC_S_INVALID_BOUND
      RPC_S_INVALID_BOUND equ <RPC_NT_INVALID_BOUND>
      endif
      if Defined(RPC_S_NO_ENTRY_NAME)
      endif
      ifndef RPC_S_NO_ENTRY_NAME
      RPC_S_NO_ENTRY_NAME equ <RPC_NT_NO_ENTRY_NAME>
      endif
      if Defined(RPC_S_INVALID_NAME_SYNTAX)
      endif
      ifndef RPC_S_INVALID_NAME_SYNTAX
      RPC_S_INVALID_NAME_SYNTAX equ <RPC_NT_INVALID_NAME_SYNTAX>
      endif
      if Defined(RPC_S_UNSUPPORTED_NAME_SYNTAX)
      endif
      ifndef RPC_S_UNSUPPORTED_NAME_SYNTAX
      RPC_S_UNSUPPORTED_NAME_SYNTAX equ <RPC_NT_UNSUPPORTED_NAME_SYNTAX>
      endif
      if Defined(RPC_S_UUID_NO_ADDRESS)
      endif
      ifndef RPC_S_UUID_NO_ADDRESS
      RPC_S_UUID_NO_ADDRESS equ <RPC_NT_UUID_NO_ADDRESS>
      endif
      if Defined(RPC_S_DUPLICATE_ENDPOINT)
      endif
      ifndef RPC_S_DUPLICATE_ENDPOINT
      RPC_S_DUPLICATE_ENDPOINT equ <RPC_NT_DUPLICATE_ENDPOINT>
      endif
      if Defined(RPC_S_UNKNOWN_AUTHN_TYPE)
      endif
      ifndef RPC_S_UNKNOWN_AUTHN_TYPE
      RPC_S_UNKNOWN_AUTHN_TYPE equ <RPC_NT_UNKNOWN_AUTHN_TYPE>
      endif
      if Defined(RPC_S_MAX_CALLS_TOO_SMALL)
      endif
      ifndef RPC_S_MAX_CALLS_TOO_SMALL
      RPC_S_MAX_CALLS_TOO_SMALL equ <RPC_NT_MAX_CALLS_TOO_SMALL>
      endif
      if Defined(RPC_S_STRING_TOO_LONG)
      endif
      ifndef RPC_S_STRING_TOO_LONG
      RPC_S_STRING_TOO_LONG equ <RPC_NT_STRING_TOO_LONG>
      endif
      if Defined(RPC_S_PROTSEQ_NOT_FOUND)
      endif
      ifndef RPC_S_PROTSEQ_NOT_FOUND
      RPC_S_PROTSEQ_NOT_FOUND equ <RPC_NT_PROTSEQ_NOT_FOUND>
      endif
      if Defined(RPC_S_PROCNUM_OUT_OF_RANGE)
      endif
      ifndef RPC_S_PROCNUM_OUT_OF_RANGE
      RPC_S_PROCNUM_OUT_OF_RANGE equ <RPC_NT_PROCNUM_OUT_OF_RANGE>
      endif
      if Defined(RPC_S_BINDING_HAS_NO_AUTH)
      endif
      ifndef RPC_S_BINDING_HAS_NO_AUTH
      RPC_S_BINDING_HAS_NO_AUTH equ <RPC_NT_BINDING_HAS_NO_AUTH>
      endif
      if Defined(RPC_S_UNKNOWN_AUTHN_SERVICE)
      endif
      ifndef RPC_S_UNKNOWN_AUTHN_SERVICE
      RPC_S_UNKNOWN_AUTHN_SERVICE equ <RPC_NT_UNKNOWN_AUTHN_SERVICE>
      endif
      if Defined(RPC_S_UNKNOWN_AUTHN_LEVEL)
      endif
      ifndef RPC_S_UNKNOWN_AUTHN_LEVEL
      RPC_S_UNKNOWN_AUTHN_LEVEL equ <RPC_NT_UNKNOWN_AUTHN_LEVEL>
      endif
      if Defined(RPC_S_INVALID_AUTH_IDENTITY)
      endif
      ifndef RPC_S_INVALID_AUTH_IDENTITY
      RPC_S_INVALID_AUTH_IDENTITY equ <RPC_NT_INVALID_AUTH_IDENTITY>
      endif
      if Defined(RPC_S_UNKNOWN_AUTHZ_SERVICE)
      endif
      ifndef RPC_S_UNKNOWN_AUTHZ_SERVICE
      RPC_S_UNKNOWN_AUTHZ_SERVICE equ <RPC_NT_UNKNOWN_AUTHZ_SERVICE>
      endif
      if Defined(EPT_S_INVALID_ENTRY)
      endif
      ifndef EPT_S_INVALID_ENTRY
      EPT_S_INVALID_ENTRY equ <EPT_NT_INVALID_ENTRY>
      endif
      if Defined(EPT_S_CANT_PERFORM_OP)
      endif
      ifndef EPT_S_CANT_PERFORM_OP
      EPT_S_CANT_PERFORM_OP equ <EPT_NT_CANT_PERFORM_OP>
      endif
      if Defined(EPT_S_NOT_REGISTERED)
      endif
      ifndef EPT_S_NOT_REGISTERED
      EPT_S_NOT_REGISTERED equ <EPT_NT_NOT_REGISTERED>
      endif
      if Defined(RPC_S_NOTHING_TO_EXPORT)
      endif
      ifndef RPC_S_NOTHING_TO_EXPORT
      RPC_S_NOTHING_TO_EXPORT equ <RPC_NT_NOTHING_TO_EXPORT>
      endif
      if Defined(RPC_S_INCOMPLETE_NAME)
      endif
      ifndef RPC_S_INCOMPLETE_NAME
      RPC_S_INCOMPLETE_NAME equ <RPC_NT_INCOMPLETE_NAME>
      endif
      if Defined(RPC_S_INVALID_VERS_OPTION)
      endif
      ifndef RPC_S_INVALID_VERS_OPTION
      RPC_S_INVALID_VERS_OPTION equ <RPC_NT_INVALID_VERS_OPTION>
      endif
      if Defined(RPC_S_NO_MORE_MEMBERS)
      endif
      ifndef RPC_S_NO_MORE_MEMBERS
      RPC_S_NO_MORE_MEMBERS equ <RPC_NT_NO_MORE_MEMBERS>
      endif
      if Defined(RPC_S_NOT_ALL_OBJS_UNEXPORTED)
      endif
      ifndef RPC_S_NOT_ALL_OBJS_UNEXPORTED
      RPC_S_NOT_ALL_OBJS_UNEXPORTED equ <RPC_NT_NOT_ALL_OBJS_UNEXPORTED>
      endif
      if Defined(RPC_S_INTERFACE_NOT_FOUND)
      endif
      ifndef RPC_S_INTERFACE_NOT_FOUND
      RPC_S_INTERFACE_NOT_FOUND equ <RPC_NT_INTERFACE_NOT_FOUND>
      endif
      if Defined(RPC_S_ENTRY_ALREADY_EXISTS)
      endif
      ifndef RPC_S_ENTRY_ALREADY_EXISTS
      RPC_S_ENTRY_ALREADY_EXISTS equ <RPC_NT_ENTRY_ALREADY_EXISTS>
      endif
      if Defined(RPC_S_ENTRY_NOT_FOUND)
      endif
      ifndef RPC_S_ENTRY_NOT_FOUND
      RPC_S_ENTRY_NOT_FOUND equ <RPC_NT_ENTRY_NOT_FOUND>
      endif
      if Defined(RPC_S_NAME_SERVICE_UNAVAILABLE)
      endif
      ifndef RPC_S_NAME_SERVICE_UNAVAILABLE
      RPC_S_NAME_SERVICE_UNAVAILABLE equ <RPC_NT_NAME_SERVICE_UNAVAILABLE>
      endif
      if Defined(RPC_S_INVALID_NAF_ID)
      endif
      ifndef RPC_S_INVALID_NAF_ID
      RPC_S_INVALID_NAF_ID equ <RPC_NT_INVALID_NAF_ID>
      endif
      if Defined(RPC_S_CANNOT_SUPPORT)
      endif
      ifndef RPC_S_CANNOT_SUPPORT
      RPC_S_CANNOT_SUPPORT equ <RPC_NT_CANNOT_SUPPORT>
      endif
      if Defined(RPC_S_NO_CONTEXT_AVAILABLE)
      endif
      ifndef RPC_S_NO_CONTEXT_AVAILABLE
      RPC_S_NO_CONTEXT_AVAILABLE equ <RPC_NT_NO_CONTEXT_AVAILABLE>
      endif
      if Defined(RPC_S_INTERNAL_ERROR)
      endif
      ifndef RPC_S_INTERNAL_ERROR
      RPC_S_INTERNAL_ERROR equ <RPC_NT_INTERNAL_ERROR>
      endif
      if Defined(RPC_S_ZERO_DIVIDE)
      endif
      ifndef RPC_S_ZERO_DIVIDE
      RPC_S_ZERO_DIVIDE equ <RPC_NT_ZERO_DIVIDE>
      endif
      if Defined(RPC_S_ADDRESS_ERROR)
      endif
      ifndef RPC_S_ADDRESS_ERROR
      RPC_S_ADDRESS_ERROR equ <RPC_NT_ADDRESS_ERROR>
      endif
      if Defined(RPC_S_FP_DIV_ZERO)
      endif
      ifndef RPC_S_FP_DIV_ZERO
      RPC_S_FP_DIV_ZERO equ <RPC_NT_FP_DIV_ZERO>
      endif
      if Defined(RPC_S_FP_UNDERFLOW)
      endif
      ifndef RPC_S_FP_UNDERFLOW
      RPC_S_FP_UNDERFLOW equ <RPC_NT_FP_UNDERFLOW>
      endif
      if Defined(RPC_S_FP_OVERFLOW)
      endif
      ifndef RPC_S_FP_OVERFLOW
      RPC_S_FP_OVERFLOW equ <RPC_NT_FP_OVERFLOW>
      endif
      if Defined(RPC_S_PROXY_ACCESS_DENIED)
      endif
      ifndef RPC_S_PROXY_ACCESS_DENIED
      RPC_S_PROXY_ACCESS_DENIED equ <RPC_NT_PROXY_ACCESS_DENIED>
      endif
      if Defined(RPC_X_NO_MORE_ENTRIES)
      endif
      ifndef RPC_X_NO_MORE_ENTRIES
      RPC_X_NO_MORE_ENTRIES equ <RPC_NT_NO_MORE_ENTRIES>
      endif
      if Defined(RPC_X_SS_CHAR_TRANS_OPEN_FAIL)
      endif
      ifndef RPC_X_SS_CHAR_TRANS_OPEN_FAIL
      RPC_X_SS_CHAR_TRANS_OPEN_FAIL equ <RPC_NT_SS_CHAR_TRANS_OPEN_FAIL>
      endif
      if Defined(RPC_X_SS_CHAR_TRANS_SHORT_FILE)
      endif
      ifndef RPC_X_SS_CHAR_TRANS_SHORT_FILE
      RPC_X_SS_CHAR_TRANS_SHORT_FILE equ <RPC_NT_SS_CHAR_TRANS_SHORT_FILE>
      endif
      if Defined(RPC_X_SS_IN_NULL_CONTEXT)
      endif
      ifndef RPC_X_SS_IN_NULL_CONTEXT
      RPC_X_SS_IN_NULL_CONTEXT equ <RPC_NT_SS_IN_NULL_CONTEXT>
      endif
      if Defined(RPC_X_SS_CONTEXT_MISMATCH)
      endif
      ifndef RPC_X_SS_CONTEXT_MISMATCH
      RPC_X_SS_CONTEXT_MISMATCH equ <RPC_NT_SS_CONTEXT_MISMATCH>
      endif
      if Defined(RPC_X_SS_CONTEXT_DAMAGED)
      endif
      ifndef RPC_X_SS_CONTEXT_DAMAGED
      RPC_X_SS_CONTEXT_DAMAGED equ <RPC_NT_SS_CONTEXT_DAMAGED>
      endif
      if Defined(RPC_X_SS_HANDLES_MISMATCH)
      endif
      ifndef RPC_X_SS_HANDLES_MISMATCH
      RPC_X_SS_HANDLES_MISMATCH equ <RPC_NT_SS_HANDLES_MISMATCH>
      endif
      if Defined(RPC_X_SS_CANNOT_GET_CALL_HANDLE)
      endif
      ifndef RPC_X_SS_CANNOT_GET_CALL_HANDLE
      RPC_X_SS_CANNOT_GET_CALL_HANDLE equ <RPC_NT_SS_CANNOT_GET_CALL_HANDLE>
      endif
      if Defined(RPC_X_NULL_REF_POINTER)
      endif
      ifndef RPC_X_NULL_REF_POINTER
      RPC_X_NULL_REF_POINTER equ <RPC_NT_NULL_REF_POINTER>
      endif
      if Defined(RPC_X_ENUM_VALUE_OUT_OF_RANGE)
      endif
      ifndef RPC_X_ENUM_VALUE_OUT_OF_RANGE
      RPC_X_ENUM_VALUE_OUT_OF_RANGE equ <RPC_NT_ENUM_VALUE_OUT_OF_RANGE>
      endif
      if Defined(RPC_X_BYTE_COUNT_TOO_SMALL)
      endif
      ifndef RPC_X_BYTE_COUNT_TOO_SMALL
      RPC_X_BYTE_COUNT_TOO_SMALL equ <RPC_NT_BYTE_COUNT_TOO_SMALL>
      endif
      if Defined(RPC_X_BAD_STUB_DATA)
      endif
      ifndef RPC_X_BAD_STUB_DATA
      RPC_X_BAD_STUB_DATA equ <RPC_NT_BAD_STUB_DATA>
      endif
      if Defined(RPC_S_CALL_IN_PROGRESS)
      endif
      ifndef RPC_S_CALL_IN_PROGRESS
      RPC_S_CALL_IN_PROGRESS equ <RPC_NT_CALL_IN_PROGRESS>
      endif
      if Defined(RPC_S_GROUP_MEMBER_NOT_FOUND)
      endif
      ifndef RPC_S_GROUP_MEMBER_NOT_FOUND
      RPC_S_GROUP_MEMBER_NOT_FOUND equ <RPC_NT_GROUP_MEMBER_NOT_FOUND>
      endif
      if Defined(EPT_S_CANT_CREATE)
      endif
      ifndef EPT_S_CANT_CREATE
      EPT_S_CANT_CREATE equ <EPT_NT_CANT_CREATE>
      endif
      if Defined(RPC_S_INVALID_OBJECT)
      endif
      ifndef RPC_S_INVALID_OBJECT
      RPC_S_INVALID_OBJECT equ <RPC_NT_INVALID_OBJECT>
      endif
      if Defined(RPC_S_INVALID_ASYNC_HANDLE)
      endif
      ifndef RPC_S_INVALID_ASYNC_HANDLE
      RPC_S_INVALID_ASYNC_HANDLE equ <RPC_NT_INVALID_ASYNC_HANDLE>
      endif
      if Defined(RPC_S_INVALID_ASYNC_CALL)
      endif
      ifndef RPC_S_INVALID_ASYNC_CALL
      RPC_S_INVALID_ASYNC_CALL equ <RPC_NT_INVALID_ASYNC_CALL>
      endif
      if Defined(RPC_X_PIPE_CLOSED)
      endif
      ifndef RPC_X_PIPE_CLOSED
      RPC_X_PIPE_CLOSED equ <RPC_NT_PIPE_CLOSED>
      endif
      if Defined(RPC_X_PIPE_EMPTY)
      endif
      ifndef RPC_X_PIPE_EMPTY
      RPC_X_PIPE_EMPTY equ <RPC_NT_PIPE_EMPTY>
      endif
      if Defined(RPC_X_PIPE_DISCIPLINE_ERROR)
      endif
      ifndef RPC_X_PIPE_DISCIPLINE_ERROR
      RPC_X_PIPE_DISCIPLINE_ERROR equ <RPC_NT_PIPE_DISCIPLINE_ERROR>
      endif
      ifndef RPC_S_INVALID_ARG
      RPC_S_INVALID_ARG equ <STATUS_INVALID_PARAMETER>
      endif
      ifndef RPC_S_OUT_OF_MEMORY
      RPC_S_OUT_OF_MEMORY equ <STATUS_NO_MEMORY>
      endif
      ifndef RPC_S_OUT_OF_THREADS
      RPC_S_OUT_OF_THREADS equ <STATUS_NO_MEMORY>
      endif
      ifndef RPC_S_INVALID_LEVEL
      RPC_S_INVALID_LEVEL equ <STATUS_INVALID_PARAMETER>
      endif
      ifndef RPC_S_BUFFER_TOO_SMALL
      RPC_S_BUFFER_TOO_SMALL equ <STATUS_BUFFER_TOO_SMALL>
      endif
      ifndef RPC_S_INVALID_SECURITY_DESC
      RPC_S_INVALID_SECURITY_DESC equ <STATUS_INVALID_SECURITY_DESCR>
      endif
      ifndef RPC_S_ACCESS_DENIED
      RPC_S_ACCESS_DENIED equ <STATUS_ACCESS_DENIED>
      endif
      ifndef RPC_S_ASYNC_CALL_PENDING
      RPC_S_ASYNC_CALL_PENDING equ <STATUS_PENDING>
      endif
      ifndef RPC_S_UNKNOWN_PRINCIPAL
      RPC_S_UNKNOWN_PRINCIPAL equ <STATUS_NONE_MAPPED>
      endif
      ifndef RPC_S_NOT_ENOUGH_QUOTA
      RPC_S_NOT_ENOUGH_QUOTA equ <STATUS_QUOTA_EXCEEDED>
      endif
      ifndef RPC_X_NO_MEMORY
      RPC_X_NO_MEMORY equ <STATUS_NO_MEMORY>
      endif
      ifndef RPC_X_INVALID_BOUND
      RPC_X_INVALID_BOUND equ <RPC_NT_INVALID_BOUND>
      endif
      ifndef RPC_X_INVALID_TAG
      RPC_X_INVALID_TAG equ <RPC_NT_INVALID_TAG>
      endif
      ifndef RPC_X_ENUM_VALUE_TOO_LARGE
      RPC_X_ENUM_VALUE_TOO_LARGE equ <RPC_NT_ENUM_VALUE_OUT_OF_RANGE>
      endif
      ifndef RPC_X_SS_CONTEXT_MISMATCH
      RPC_X_SS_CONTEXT_MISMATCH equ <RPC_NT_SS_CONTEXT_MISMATCH>
      endif
      ifndef RPC_X_INVALID_BUFFER
      RPC_X_INVALID_BUFFER equ <STATUS_INVALID_BUFFER_SIZE>
      endif
      ifndef RPC_X_PIPE_APP_MEMORY
      RPC_X_PIPE_APP_MEMORY equ <STATUS_NO_MEMORY>
      endif
    endif
  endif
endif
