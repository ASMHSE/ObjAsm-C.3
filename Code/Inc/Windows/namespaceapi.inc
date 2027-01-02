;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\namespaceapi.h
;             Created on (UTC) 27/11/2026 12:29:25
;             Last modified on (UTC) 11/09/2021 15:27:52

ifndef _APISETNAMESPACE_
  _APISETNAMESPACE_ equ <>
  include apiset.inc
  include apisetcconv.inc
  include minwindef.inc
  include minwinbase.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    PRIVATE_NAMESPACE_FLAG_DESTROY equ 00000001h
    @DefProto DllImport, CreatePrivateNamespaceW, WIN_STD_CALL_CONV,, <:LPSECURITY_ATTRIBUTES, :LPVOID, :LPCWSTR>, 12
    @DefProto DllImport, OpenPrivateNamespaceW, WIN_STD_CALL_CONV,, <:LPVOID, :LPCWSTR>, 8
    @DefProto DllImport, ClosePrivateNamespace, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG>, 8
    @DefProto DllImport, CreateBoundaryDescriptorW, WIN_STD_CALL_CONV,, <:LPCWSTR, :ULONG>, 8
    @DefProto DllImport, AddSIDToBoundaryDescriptor, WIN_STD_CALL_CONV,, <:ptr HANDLE, :PSID>, 8
    @DefProto DllImport, DeleteBoundaryDescriptor, WIN_STD_CALL_CONV,, <:HANDLE>, 4
  endif
  ;[...]
endif
