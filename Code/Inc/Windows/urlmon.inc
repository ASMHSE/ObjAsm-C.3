;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 18:28:22
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\urlmon.h
;             Created on (UTC) 11/09/2021 17:31:50
;             Last modified on (UTC) 11/09/2021 17:31:50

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
ifndef __urlmon_h__
  __urlmon_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IPersistMoniker_FWD_DEFINED__
    __IPersistMoniker_FWD_DEFINED__ equ <>
  endif
  ifndef __IMonikerProp_FWD_DEFINED__
    __IMonikerProp_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindProtocol_FWD_DEFINED__
    __IBindProtocol_FWD_DEFINED__ equ <>
  endif
  ifndef __IBinding_FWD_DEFINED__
    __IBinding_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindStatusCallback_FWD_DEFINED__
    __IBindStatusCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindStatusCallbackEx_FWD_DEFINED__
    __IBindStatusCallbackEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IAuthenticate_FWD_DEFINED__
    __IAuthenticate_FWD_DEFINED__ equ <>
  endif
  ifndef __IAuthenticateEx_FWD_DEFINED__
    __IAuthenticateEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IHttpNegotiate_FWD_DEFINED__
    __IHttpNegotiate_FWD_DEFINED__ equ <>
  endif
  ifndef __IHttpNegotiate2_FWD_DEFINED__
    __IHttpNegotiate2_FWD_DEFINED__ equ <>
  endif
  ifndef __IHttpNegotiate3_FWD_DEFINED__
    __IHttpNegotiate3_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetFileStream_FWD_DEFINED__
    __IWinInetFileStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IWindowForBindingUI_FWD_DEFINED__
    __IWindowForBindingUI_FWD_DEFINED__ equ <>
  endif
  ifndef __ICodeInstall_FWD_DEFINED__
    __ICodeInstall_FWD_DEFINED__ equ <>
  endif
  ifndef __IUri_FWD_DEFINED__
    __IUri_FWD_DEFINED__ equ <>
  endif
  ifndef __IUriContainer_FWD_DEFINED__
    __IUriContainer_FWD_DEFINED__ equ <>
  endif
  ifndef __IUriBuilder_FWD_DEFINED__
    __IUriBuilder_FWD_DEFINED__ equ <>
  endif
  ifndef __IUriBuilderFactory_FWD_DEFINED__
    __IUriBuilderFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetInfo_FWD_DEFINED__
    __IWinInetInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IHttpSecurity_FWD_DEFINED__
    __IHttpSecurity_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetHttpInfo_FWD_DEFINED__
    __IWinInetHttpInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetHttpTimeouts_FWD_DEFINED__
    __IWinInetHttpTimeouts_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetCacheHints_FWD_DEFINED__
    __IWinInetCacheHints_FWD_DEFINED__ equ <>
  endif
  ifndef __IWinInetCacheHints2_FWD_DEFINED__
    __IWinInetCacheHints2_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindHost_FWD_DEFINED__
    __IBindHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternet_FWD_DEFINED__
    __IInternet_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetBindInfo_FWD_DEFINED__
    __IInternetBindInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetBindInfoEx_FWD_DEFINED__
    __IInternetBindInfoEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocolRoot_FWD_DEFINED__
    __IInternetProtocolRoot_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocol_FWD_DEFINED__
    __IInternetProtocol_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocolEx_FWD_DEFINED__
    __IInternetProtocolEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocolSink_FWD_DEFINED__
    __IInternetProtocolSink_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocolSinkStackable_FWD_DEFINED__
    __IInternetProtocolSinkStackable_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetSession_FWD_DEFINED__
    __IInternetSession_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetThreadSwitch_FWD_DEFINED__
    __IInternetThreadSwitch_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetPriority_FWD_DEFINED__
    __IInternetPriority_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetProtocolInfo_FWD_DEFINED__
    __IInternetProtocolInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetSecurityMgrSite_FWD_DEFINED__
    __IInternetSecurityMgrSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetSecurityManager_FWD_DEFINED__
    __IInternetSecurityManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetSecurityManagerEx_FWD_DEFINED__
    __IInternetSecurityManagerEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetSecurityManagerEx2_FWD_DEFINED__
    __IInternetSecurityManagerEx2_FWD_DEFINED__ equ <>
  endif
  ifndef __IZoneIdentifier_FWD_DEFINED__
    __IZoneIdentifier_FWD_DEFINED__ equ <>
  endif
  ifndef __IZoneIdentifier2_FWD_DEFINED__
    __IZoneIdentifier2_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetHostSecurityManager_FWD_DEFINED__
    __IInternetHostSecurityManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetZoneManager_FWD_DEFINED__
    __IInternetZoneManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetZoneManagerEx_FWD_DEFINED__
    __IInternetZoneManagerEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IInternetZoneManagerEx2_FWD_DEFINED__
    __IInternetZoneManagerEx2_FWD_DEFINED__ equ <>
  endif
  ifndef __ISoftDistExt_FWD_DEFINED__
    __ISoftDistExt_FWD_DEFINED__ equ <>
  endif
  ifndef __ICatalogFileInfo_FWD_DEFINED__
    __ICatalogFileInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataFilter_FWD_DEFINED__
    __IDataFilter_FWD_DEFINED__ equ <>
  endif
  ifndef __IEncodingFilterFactory_FWD_DEFINED__
    __IEncodingFilterFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IWrappedProtocol_FWD_DEFINED__
    __IWrappedProtocol_FWD_DEFINED__ equ <>
  endif
  ifndef __IGetBindHandle_FWD_DEFINED__
    __IGetBindHandle_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindCallbackRedirect_FWD_DEFINED__
    __IBindCallbackRedirect_FWD_DEFINED__ equ <>
  endif
  ifndef __IBindHttpSecurity_FWD_DEFINED__
    __IBindHttpSecurity_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  include oleidl.inc
  include servprov.inc
  include msxml.inc
  ;[...]
  include winapifamily.inc
  ifndef _MSC_EXTENSIONS
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef CLSID_SBS_StdURLMoniker:IID
    externdef CLSID_SBS_HttpProtocol:IID
    externdef CLSID_SBS_FtpProtocol:IID
    externdef CLSID_SBS_GopherProtocol:IID
    externdef CLSID_SBS_HttpSProtocol:IID
    externdef CLSID_SBS_FileProtocol:IID
    externdef CLSID_SBS_MkProtocol:IID
    externdef CLSID_SBS_UrlMkBindCtx:IID
    externdef CLSID_SBS_SoftDistExt:IID
    externdef CLSID_SBS_CdlProtocol:IID
    externdef CLSID_SBS_ClassInstallFilter:IID
    externdef CLSID_SBS_InternetSecurityManager:IID
    externdef CLSID_SBS_InternetZoneManager:IID
    BINDF_DONTUSECACHE equ <BINDF_GETNEWESTVERSION>
    BINDF_DONTPUTINCACHE equ <BINDF_NOWRITECACHE>
    BINDF_NOCOPYDATA equ <BINDF_PULLDATA>
    INVALID_P_ROOT_SECURITY_ID equ (- 1)
    PI_DOCFILECLSIDLOOKUP equ <PI_CLSIDLOOKUP>
    externdef IID_IAsyncMoniker:IID
    externdef CLSID_StdURLMoniker:IID
    externdef CLSID_HttpProtocol:IID
    externdef CLSID_FtpProtocol:IID
    externdef CLSID_GopherProtocol:IID
    externdef CLSID_HttpSProtocol:IID
    externdef CLSID_FileProtocol:IID
    externdef CLSID_ResProtocol:IID
    externdef CLSID_AboutProtocol:IID
    externdef CLSID_JSProtocol:IID
    externdef CLSID_MailtoProtocol:IID
    externdef CLSID_IE4_PROTOCOLS:IID
    externdef CLSID_MkProtocol:IID
    externdef CLSID_StdURLProtocol:IID
    externdef CLSID_TBAuthProtocol:IID
    externdef CLSID_UrlMkBindCtx:IID
    externdef CLSID_CdlProtocol:IID
    externdef CLSID_ClassInstallFilter:IID
    externdef IID_IAsyncBindCtx:IID
    SZ_URLCONTEXT equ <OLESTR("URL Context")>
    SZ_ASYNC_CALLEE equ <OLESTR("AsyncCallee")>
    MKSYS_URLMONIKER equ 6
    URL_MK_LEGACY equ 0
    URL_MK_UNIFORM equ 1
    URL_MK_NO_CANONICALIZE equ 2
    @DefProto DllImport, CreateURLMoniker, WIN_STD_CALL_CONV,, <:LPMONIKER, :LPCWSTR, :ptr LPMONIKER>, 12
    @DefProto DllImport, CreateURLMonikerEx, WIN_STD_CALL_CONV,, <:LPMONIKER, :LPCWSTR, :ptr LPMONIKER, :DWORD>, 16
    @DefProto DllImport, GetClassURL, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr CLSID>, 8
    @DefProto DllImport, CreateAsyncBindCtx, WIN_STD_CALL_CONV,, <:DWORD, :ptr IBindStatusCallback, :ptr IEnumFORMATETC, :ptr ptr IBindCtx>, 16
    if (_WIN32_IE ge _WIN32_IE_IE70)
      @DefProto DllImport, CreateURLMonikerEx2, WIN_STD_CALL_CONV,, <:LPMONIKER, :ptr IUri, :ptr LPMONIKER, :DWORD>, 16
    endif
    @DefProto DllImport, CreateAsyncBindCtxEx, WIN_STD_CALL_CONV,, <:ptr IBindCtx, :DWORD, :ptr IBindStatusCallback, :ptr IEnumFORMATETC, :ptr ptr IBindCtx, :DWORD>, 24
    @DefProto DllImport, MkParseDisplayNameEx, WIN_STD_CALL_CONV,, <:ptr IBindCtx, :LPCWSTR, :ptr ULONG, :ptr LPMONIKER>, 16
    @DefProto DllImport, RegisterBindStatusCallback, WIN_STD_CALL_CONV,, <:LPBC, :ptr IBindStatusCallback, :ptr ptr IBindStatusCallback, :DWORD>, 16
    @DefProto DllImport, RevokeBindStatusCallback, WIN_STD_CALL_CONV,, <:LPBC, :ptr IBindStatusCallback>, 8
    @DefProto DllImport, GetClassFileOrMime, WIN_STD_CALL_CONV,, <:LPBC, :LPCWSTR, :LPVOID, :DWORD, :LPCWSTR, :DWORD, :ptr CLSID>, 28
    @DefProto DllImport, IsValidURL, WIN_STD_CALL_CONV,, <:LPBC, :LPCWSTR, :DWORD>, 12
    @DefProto DllImport, CoGetClassObjectFromURL, WIN_STD_CALL_CONV,, <:REFCLSID, :LPCWSTR, :DWORD, :DWORD, :LPCWSTR, :LPBINDCTX, :DWORD, :LPVOID, :REFIID, :ptr LPVOID>, 40
    @DefProto DllImport, IEInstallScope, WIN_STD_CALL_CONV,, <:LPDWORD>, 4
    @DefProto DllImport, FaultInIEFeature, WIN_STD_CALL_CONV,, <:HWND, :ptr uCLSSPEC, :ptr QUERYCONTEXT, :DWORD>, 16
    @DefProto DllImport, GetComponentIDFromCLSSPEC, WIN_STD_CALL_CONV,, <:ptr uCLSSPEC, :ptr LPSTR>, 8
    FIEF_FLAG_FORCE_JITUI equ 1h
    FIEF_FLAG_PEEK equ 2h
    FIEF_FLAG_SKIP_INSTALLED_VERSION_CHECK equ 4h
    FIEF_FLAG_RESERVED_0 equ 8h
    @DefProto DllImport, IsAsyncMoniker, WIN_STD_CALL_CONV,, <:ptr IMoniker>, 4
    @DefProto DllImport, CreateURLBinding, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr IBindCtx, :ptr ptr IBinding>, 12
    @DefProto DllImport, RegisterMediaTypes, WIN_STD_CALL_CONV,, <:UINT, :ptr LPCSTR, :ptr CLIPFORMAT>, 12
    @DefProto DllImport, FindMediaType, WIN_STD_CALL_CONV,, <:LPCSTR, :ptr CLIPFORMAT>, 8
    @DefProto DllImport, CreateFormatEnumerator, WIN_STD_CALL_CONV,, <:UINT, :ptr FORMATETC, :ptr ptr IEnumFORMATETC>, 12
    @DefProto DllImport, RegisterFormatEnumerator, WIN_STD_CALL_CONV,, <:LPBC, :ptr IEnumFORMATETC, :DWORD>, 12
    @DefProto DllImport, RevokeFormatEnumerator, WIN_STD_CALL_CONV,, <:LPBC, :ptr IEnumFORMATETC>, 8
    @DefProto DllImport, RegisterMediaTypeClass, WIN_STD_CALL_CONV,, <:LPBC, :UINT, :ptr LPCSTR, :ptr CLSID, :DWORD>, 20
    @DefProto DllImport, FindMediaTypeClass, WIN_STD_CALL_CONV,, <:LPBC, :LPCSTR, :ptr CLSID, :DWORD>, 16
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    @DefProto DllImport, UrlMkSetSessionOption, WIN_STD_CALL_CONV,, <:DWORD, :LPVOID, :DWORD, :DWORD>, 16
    @DefProto DllImport, UrlMkGetSessionOption, WIN_STD_CALL_CONV,, <:DWORD, :LPVOID, :DWORD, :ptr DWORD, :DWORD>, 20
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    @DefProto DllImport, FindMimeFromData, WIN_STD_CALL_CONV,, <:LPBC, :LPCWSTR, :LPVOID, :DWORD, :LPCWSTR, :DWORD, :ptr LPWSTR, :DWORD>, 32
    FMFD_DEFAULT equ 00000000h
    FMFD_URLASFILENAME equ 00000001h
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      FMFD_ENABLEMIMESNIFFING equ 00000002h
      FMFD_IGNOREMIMETEXTPLAIN equ 00000004h
    endif
    FMFD_SERVERMIME equ 00000008h
    FMFD_RESPECTTEXTPLAIN equ 00000010h
    FMFD_RETURNUPDATEDIMGMIMES equ 00000020h
    FMFD_RESERVED_1 equ 00000040h
    FMFD_RESERVED_2 equ 00000080h
    UAS_EXACTLEGACY equ 00001000h
    @DefProto DllImport, ObtainUserAgentString, WIN_STD_CALL_CONV,, <:DWORD, :LPSTR, :ptr DWORD>, 12
    @DefProto DllImport, CompareSecurityIds, WIN_STD_CALL_CONV,, <:ptr BYTE, :DWORD, :ptr BYTE, :DWORD, :DWORD>, 20
    @DefProto DllImport, CompatFlagsFromClsid, WIN_STD_CALL_CONV,, <:ptr CLSID, :LPDWORD, :LPDWORD>, 12
    if (NTDDI_VERSION gt NTDDI_WINBLUE or (NTDDI_VERSION eq NTDDI_WINBLUE and Defined(WINBLUE_KBSPRING14)))
      IEObjectType typedef SDWORD
      IE_EPM_OBJECT_EVENT equ 0
      IE_EPM_OBJECT_MUTEX equ 1
      IE_EPM_OBJECT_SEMAPHORE equ 2
      IE_EPM_OBJECT_SHARED_MEMORY equ 3
      IE_EPM_OBJECT_WAITABLE_TIMER equ 4
      IE_EPM_OBJECT_FILE equ 5
      IE_EPM_OBJECT_NAMED_PIPE equ 6
      IE_EPM_OBJECT_REGISTRY equ 7

      @DefProto DllImport, SetAccessForIEAppContainer, WIN_STD_CALL_CONV,, <:HANDLE, :IEObjectType, :DWORD>, 12
    endif
    URLMON_OPTION_USERAGENT equ 10000001h
    URLMON_OPTION_USERAGENT_REFRESH equ 10000002h
    URLMON_OPTION_URL_ENCODING equ 10000004h
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      URLMON_OPTION_USE_BINDSTRINGCREDS equ 10000008h
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      URLMON_OPTION_USE_BROWSERAPPSDOCUMENTS equ 10000010h
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    CF_NULL equ 0
    CFSTR_MIME_NULL equ <NULL>
    CFSTR_MIME_TEXT equ <(TEXT("text/plain"))>
    CFSTR_MIME_RICHTEXT equ <(TEXT("text/richtext"))>
    CFSTR_MIME_MANIFEST equ <(TEXT("text/cache-manifest"))>
    CFSTR_MIME_WEBVTT equ <(TEXT("text/vtt"))>
    CFSTR_MIME_X_BITMAP equ <(TEXT("image/x-xbitmap"))>
    CFSTR_MIME_POSTSCRIPT equ <(TEXT("application/postscript"))>
    CFSTR_MIME_AIFF equ <(TEXT("audio/aiff"))>
    CFSTR_MIME_BASICAUDIO equ <(TEXT("audio/basic"))>
    CFSTR_MIME_WAV equ <(TEXT("audio/wav"))>
    CFSTR_MIME_X_WAV equ <(TEXT("audio/x-wav"))>
    CFSTR_MIME_GIF equ <(TEXT("image/gif"))>
    CFSTR_MIME_PJPEG equ <(TEXT("image/pjpeg"))>
    CFSTR_MIME_JPEG equ <(TEXT("image/jpeg"))>
    CFSTR_MIME_TIFF equ <(TEXT("image/tiff"))>
    CFSTR_MIME_JPEG_XR equ <(TEXT("image/vnd.ms-photo"))>
    CFSTR_MIME_PNG equ <(TEXT("image/png"))>
    CFSTR_MIME_DDS equ <(TEXT("image/vnd.ms-dds"))>
    CFSTR_MIME_X_PNG equ <(TEXT("image/x-png"))>
    CFSTR_MIME_X_ICON equ <(TEXT("image/x-icon"))>
    CFSTR_MIME_SVG_XML equ <(TEXT("image/svg+xml"))>
    CFSTR_MIME_BMP equ <(TEXT("image/bmp"))>
    CFSTR_MIME_X_EMF equ <(TEXT("image/x-emf"))>
    CFSTR_MIME_X_WMF equ <(TEXT("image/x-wmf"))>
    CFSTR_MIME_AVI equ <(TEXT("video/avi"))>
    CFSTR_MIME_MPEG equ <(TEXT("video/mpeg"))>
    CFSTR_MIME_FRACTALS equ <(TEXT("application/fractals"))>
    CFSTR_MIME_RAWDATA equ <(TEXT("application/octet-stream"))>
    CFSTR_MIME_RAWDATASTRM equ <(TEXT("application/octet-stream"))>
    CFSTR_MIME_PDF equ <(TEXT("application/pdf"))>
    CFSTR_MIME_HTA equ <(TEXT("application/hta"))>
    CFSTR_MIME_APP_XML equ <(TEXT("application/xml"))>
    CFSTR_MIME_XHTML equ <(TEXT("application/xhtml+xml"))>
    CFSTR_MIME_X_AIFF equ <(TEXT("audio/x-aiff"))>
    CFSTR_MIME_X_REALAUDIO equ <(TEXT("audio/x-pn-realaudio"))>
    CFSTR_MIME_XBM equ <(TEXT("image/xbm"))>
    CFSTR_MIME_QUICKTIME equ <(TEXT("video/quicktime"))>
    CFSTR_MIME_X_MSVIDEO equ <(TEXT("video/x-msvideo"))>
    CFSTR_MIME_X_SGI_MOVIE equ <(TEXT("video/x-sgi-movie"))>
    CFSTR_MIME_X_MIXED_REPLACE equ <(TEXT("multipart/x-mixed-replace"))>
    CFSTR_MIME_HTML equ <(TEXT("text/html"))>
    CFSTR_MIME_XML equ <(TEXT("text/xml"))>
    CFSTR_MIME_TTML equ <(TEXT("application/ttml+xml"))>
    CFSTR_MIME_TTAF equ <(TEXT("application/ttaf+xml"))>
    CFSTR_MIME_X_JAVASCRIPT equ <(TEXT("application/x-javascript"))>
    CFSTR_MIME_TEXT_JSON equ <(TEXT("text/json"))>
    CFSTR_MIME_APPLICATION_JAVASCRIPT equ <(TEXT("application/javascript"))>
    MK_S_ASYNCHRONOUS equ _HRESULT_TYPEDEF_(000401E8h)
    ifndef S_ASYNCHRONOUS
      S_ASYNCHRONOUS equ <MK_S_ASYNCHRONOUS>
    endif
    ifndef E_PENDING
      ifndef E_PENDING
      E_PENDING equ _HRESULT_TYPEDEF_(8000000Ah)
      endif
    endif
    ifndef INET_E_INVALID_URL
    INET_E_INVALID_URL equ _HRESULT_TYPEDEF_(800C0002h)
    endif
    ifndef INET_E_NO_SESSION
    INET_E_NO_SESSION equ _HRESULT_TYPEDEF_(800C0003h)
    endif
    ifndef INET_E_CANNOT_CONNECT
    INET_E_CANNOT_CONNECT equ _HRESULT_TYPEDEF_(800C0004h)
    endif
    ifndef INET_E_RESOURCE_NOT_FOUND
    INET_E_RESOURCE_NOT_FOUND equ _HRESULT_TYPEDEF_(800C0005h)
    endif
    ifndef INET_E_OBJECT_NOT_FOUND
    INET_E_OBJECT_NOT_FOUND equ _HRESULT_TYPEDEF_(800C0006h)
    endif
    ifndef INET_E_DATA_NOT_AVAILABLE
    INET_E_DATA_NOT_AVAILABLE equ _HRESULT_TYPEDEF_(800C0007h)
    endif
    ifndef INET_E_DOWNLOAD_FAILURE
    INET_E_DOWNLOAD_FAILURE equ _HRESULT_TYPEDEF_(800C0008h)
    endif
    ifndef INET_E_AUTHENTICATION_REQUIRED
    INET_E_AUTHENTICATION_REQUIRED equ _HRESULT_TYPEDEF_(800C0009h)
    endif
    ifndef INET_E_NO_VALID_MEDIA
    INET_E_NO_VALID_MEDIA equ _HRESULT_TYPEDEF_(800C000Ah)
    endif
    ifndef INET_E_CONNECTION_TIMEOUT
    INET_E_CONNECTION_TIMEOUT equ _HRESULT_TYPEDEF_(800C000Bh)
    endif
    ifndef INET_E_INVALID_REQUEST
    INET_E_INVALID_REQUEST equ _HRESULT_TYPEDEF_(800C000Ch)
    endif
    ifndef INET_E_UNKNOWN_PROTOCOL
    INET_E_UNKNOWN_PROTOCOL equ _HRESULT_TYPEDEF_(800C000Dh)
    endif
    ifndef INET_E_SECURITY_PROBLEM
    INET_E_SECURITY_PROBLEM equ _HRESULT_TYPEDEF_(800C000Eh)
    endif
    ifndef INET_E_CANNOT_LOAD_DATA
    INET_E_CANNOT_LOAD_DATA equ _HRESULT_TYPEDEF_(800C000Fh)
    endif
    ifndef INET_E_CANNOT_INSTANTIATE_OBJECT
    INET_E_CANNOT_INSTANTIATE_OBJECT equ _HRESULT_TYPEDEF_(800C0010h)
    endif
    ifndef INET_E_INVALID_CERTIFICATE
    INET_E_INVALID_CERTIFICATE equ _HRESULT_TYPEDEF_(800C0019h)
    endif
    ifndef INET_E_REDIRECT_FAILED
    INET_E_REDIRECT_FAILED equ _HRESULT_TYPEDEF_(800C0014h)
    endif
    ifndef INET_E_REDIRECT_TO_DIR
    INET_E_REDIRECT_TO_DIR equ _HRESULT_TYPEDEF_(800C0015h)
    endif
    INET_E_CANNOT_LOCK_REQUEST equ _HRESULT_TYPEDEF_(800C0016h)
    INET_E_USE_EXTEND_BINDING equ _HRESULT_TYPEDEF_(800C0017h)
    INET_E_TERMINATED_BIND equ _HRESULT_TYPEDEF_(800C0018h)
    INET_E_RESERVED_1 equ _HRESULT_TYPEDEF_(800C001Ah)
    INET_E_BLOCKED_REDIRECT_XSECURITYID equ _HRESULT_TYPEDEF_(800C001Bh)
    INET_E_DOMINJECTIONVALIDATION equ _HRESULT_TYPEDEF_(800C001Ch)
    INET_E_VTAB_SWITCH_FORCE_ENGINE equ _HRESULT_TYPEDEF_(800C001Dh)
    INET_E_HSTS_CERTIFICATE_ERROR equ _HRESULT_TYPEDEF_(800C001Eh)
    INET_E_RESERVED_2 equ _HRESULT_TYPEDEF_(800C001Fh)
    INET_E_RESERVED_3 equ _HRESULT_TYPEDEF_(800C0020h)
    INET_E_RESERVED_4 equ _HRESULT_TYPEDEF_(800C0021h)
    INET_E_RESERVED_5 equ _HRESULT_TYPEDEF_(800C0022h)
    INET_E_ERROR_FIRST equ _HRESULT_TYPEDEF_(800C0002h)
    INET_E_CODE_DOWNLOAD_DECLINED equ _HRESULT_TYPEDEF_(800C0100h)
    INET_E_RESULT_DISPATCHED equ _HRESULT_TYPEDEF_(800C0200h)
    INET_E_CANNOT_REPLACE_SFP_FILE equ _HRESULT_TYPEDEF_(800C0300h)
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      INET_E_CODE_INSTALL_SUPPRESSED equ _HRESULT_TYPEDEF_(800C0400h)
    endif
    INET_E_CODE_INSTALL_BLOCKED_BY_HASH_POLICY equ _HRESULT_TYPEDEF_(800C0500h)
    INET_E_DOWNLOAD_BLOCKED_BY_INPRIVATE equ _HRESULT_TYPEDEF_(800C0501h)
    INET_E_CODE_INSTALL_BLOCKED_IMMERSIVE equ _HRESULT_TYPEDEF_(800C0502h)
    INET_E_FORBIDFRAMING equ _HRESULT_TYPEDEF_(800C0503h)
    INET_E_CODE_INSTALL_BLOCKED_ARM equ _HRESULT_TYPEDEF_(800C0504h)
    INET_E_BLOCKED_PLUGGABLE_PROTOCOL equ _HRESULT_TYPEDEF_(800C0505h)
    INET_E_BLOCKED_ENHANCEDPROTECTEDMODE equ _HRESULT_TYPEDEF_(800C0506h)
    INET_E_CODE_INSTALL_BLOCKED_BITNESS equ _HRESULT_TYPEDEF_(800C0507h)
    INET_E_DOWNLOAD_BLOCKED_BY_CSP equ _HRESULT_TYPEDEF_(800C0508h)
    INET_E_ERROR_LAST equ <INET_E_DOWNLOAD_BLOCKED_BY_CSP>
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _LPPERSISTMONIKER_DEFINED
      _LPPERSISTMONIKER_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IPersistMoniker_INTERFACE_DEFINED__
        __IPersistMoniker_INTERFACE_DEFINED__ equ <>
        LPPERSISTMONIKER typedef ptr IPersistMoniker
        externdef IID_IPersistMoniker:IID
        ;[...]
        COM_INTERFACE_BEG IPersistMoniker, IUnknown, <79eac9c9-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD GetClassID, ptr CLSID
          COM_MTD_STD IsDirty
          COM_MTD_STD Load, BOOL, ptr IMoniker, LPBC, DWORD
          COM_MTD_STD Save, ptr IMoniker, LPBC, BOOL
          COM_MTD_STD SaveCompleted, ptr IMoniker, LPBC
          COM_MTD_STD GetCurMoniker, ptr ptr IMoniker
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPMONIKERPROP_DEFINED
      _LPMONIKERPROP_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IMonikerProp_INTERFACE_DEFINED__
        __IMonikerProp_INTERFACE_DEFINED__ equ <>
        LPMONIKERPROP typedef ptr IMonikerProp
        MONIKERPROPERTY typedef SDWORD
        MIMETYPEPROP equ 0
        USE_SRC_URL equ 1h
        CLASSIDPROP equ 2h
        TRUSTEDDOWNLOADPROP equ 3h
        POPUPLEVELPROP equ 4h
        __MIDL_IMonikerProp_0001 typedef MONIKERPROPERTY

        externdef IID_IMonikerProp:IID
        ;[...]
        COM_INTERFACE_BEG IMonikerProp, IUnknown, <a5ca5f7f-1847-4d87-9c5b-918509f7511d>
          COM_MTD_STD PutProperty, MONIKERPROPERTY, LPCWSTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPBINDPROTOCOL_DEFINED
      _LPBINDPROTOCOL_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindProtocol_INTERFACE_DEFINED__
        __IBindProtocol_INTERFACE_DEFINED__ equ <>
        LPBINDPROTOCOL typedef ptr IBindProtocol
        externdef IID_IBindProtocol:IID
        ;[...]
        COM_INTERFACE_BEG IBindProtocol, IUnknown, <79eac9cd-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD CreateBinding, LPCWSTR, ptr IBindCtx, ptr ptr IBinding
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPBINDING_DEFINED
      _LPBINDING_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBinding_INTERFACE_DEFINED__
        __IBinding_INTERFACE_DEFINED__ equ <>
        LPBINDING typedef ptr IBinding
        externdef IID_IBinding:IID
        ;[...]
        COM_INTERFACE_BEG IBinding, IUnknown, <79eac9c0-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD Abort
          COM_MTD_STD Suspend
          COM_MTD_STD Resume
          COM_MTD_STD SetPriority, LONG
          COM_MTD_STD GetPriority, ptr LONG
          COM_MTD_STD GetBindResult, ptr CLSID, ptr DWORD, ptr LPOLESTR, ptr DWORD
        COM_INTERFACE_END
        @ProtoOnce IBinding_RemoteGetBindResult_Proxy, <WIN_STD_CALL_CONV :ptr IBinding, :ptr CLSID, :ptr DWORD, :ptr LPOLESTR, :DWORD>
        @ProtoOnce IBinding_RemoteGetBindResult_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    ifndef _LPBINDSTATUSCALLBACK_DEFINED
      _LPBINDSTATUSCALLBACK_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0004_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0004_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindStatusCallback_INTERFACE_DEFINED__
        __IBindStatusCallback_INTERFACE_DEFINED__ equ <>
        LPBINDSTATUSCALLBACK typedef ptr IBindStatusCallback
        BINDVERB typedef SDWORD
        BINDVERB_GET equ 0
        BINDVERB_POST equ 1h
        BINDVERB_PUT equ 2h
        BINDVERB_CUSTOM equ 3h
        BINDVERB_RESERVED1 equ 4h
        __MIDL_IBindStatusCallback_0001 typedef BINDVERB

        BINDINFOF typedef SDWORD
        BINDINFOF_URLENCODESTGMEDDATA equ 1h
        BINDINFOF_URLENCODEDEXTRAINFO equ 2h
        __MIDL_IBindStatusCallback_0002 typedef BINDINFOF

        BINDF typedef SDWORD
        BINDF_ASYNCHRONOUS equ 1h
        BINDF_ASYNCSTORAGE equ 2h
        BINDF_NOPROGRESSIVERENDERING equ 4h
        BINDF_OFFLINEOPERATION equ 8h
        BINDF_GETNEWESTVERSION equ 10h
        BINDF_NOWRITECACHE equ 20h
        BINDF_NEEDFILE equ 40h
        BINDF_PULLDATA equ 80h
        BINDF_IGNORESECURITYPROBLEM equ 100h
        BINDF_RESYNCHRONIZE equ 200h
        BINDF_HYPERLINK equ 400h
        BINDF_NO_UI equ 800h
        BINDF_SILENTOPERATION equ 1000h
        BINDF_PRAGMA_NO_CACHE equ 2000h
        BINDF_GETCLASSOBJECT equ 4000h
        BINDF_RESERVED_1 equ 8000h
        BINDF_FREE_THREADED equ 10000h
        BINDF_DIRECT_READ equ 20000h
        BINDF_FORMS_SUBMIT equ 40000h
        BINDF_GETFROMCACHE_IF_NET_FAIL equ 80000h
        BINDF_FROMURLMON equ 100000h
        BINDF_FWD_BACK equ 200000h
        BINDF_PREFERDEFAULTHANDLER equ 400000h
        BINDF_ENFORCERESTRICTED equ 800000h
        BINDF_RESERVED_2 equ 80000000h
        BINDF_RESERVED_3 equ 1000000h
        BINDF_RESERVED_4 equ 2000000h
        BINDF_RESERVED_5 equ 4000000h
        BINDF_RESERVED_6 equ 8000000h
        BINDF_RESERVED_7 equ 40000000h
        BINDF_RESERVED_8 equ 20000000h
        __MIDL_IBindStatusCallback_0003 typedef BINDF

        URL_ENCODING typedef SDWORD
        URL_ENCODING_NONE equ 0
        URL_ENCODING_ENABLE_UTF8 equ 10000000h
        URL_ENCODING_DISABLE_UTF8 equ 20000000h
        __MIDL_IBindStatusCallback_0004 typedef URL_ENCODING

        BINDINFO struct @Align
          cbSize ULONG ?
          szExtraInfo LPWSTR ?
          stgmedData STGMEDIUM <>
          grfBindInfoF DWORD ?
          dwBindVerb DWORD ?
          szCustomVerb LPWSTR ?
          cbstgmedData DWORD ?
          dwOptions DWORD ?
          dwOptionsFlags DWORD ?
          dwCodePage DWORD ?
          securityAttributes SECURITY_ATTRIBUTES <>
          iid IID <>
          pUnk POINTER ?
          dwReserved DWORD ?
        BINDINFO ends
        _tagBINDINFO typedef BINDINFO
        REMSECURITY_ATTRIBUTES struct @Align
          nLength DWORD ?
          lpSecurityDescriptor DWORD ?
          bInheritHandle BOOL ?
        REMSECURITY_ATTRIBUTES ends
        _REMSECURITY_ATTRIBUTES typedef REMSECURITY_ATTRIBUTES
        PREMSECURITY_ATTRIBUTES typedef ptr REMSECURITY_ATTRIBUTES
        LPREMSECURITY_ATTRIBUTES typedef ptr REMSECURITY_ATTRIBUTES
        RemBINDINFO struct @Align
          cbSize ULONG ?
          szExtraInfo LPWSTR ?
          grfBindInfoF DWORD ?
          dwBindVerb DWORD ?
          szCustomVerb LPWSTR ?
          cbstgmedData DWORD ?
          dwOptions DWORD ?
          dwOptionsFlags DWORD ?
          dwCodePage DWORD ?
          securityAttributes REMSECURITY_ATTRIBUTES <>
          iid IID <>
          pUnk POINTER ?
          dwReserved DWORD ?
        RemBINDINFO ends
        _tagRemBINDINFO typedef RemBINDINFO
        RemFORMATETC struct @Align
          cfFormat DWORD ?
          ptd DWORD ?
          dwAspect DWORD ?
          lindex LONG ?
          tymed DWORD ?
        RemFORMATETC ends
        tagRemFORMATETC typedef RemFORMATETC
        LPREMFORMATETC typedef ptr RemFORMATETC
        BINDINFO_OPTIONS typedef SDWORD
        BINDINFO_OPTIONS_WININETFLAG equ 10000h
        BINDINFO_OPTIONS_ENABLE_UTF8 equ 20000h
        BINDINFO_OPTIONS_DISABLE_UTF8 equ 40000h
        BINDINFO_OPTIONS_USE_IE_ENCODING equ 80000h
        BINDINFO_OPTIONS_BINDTOOBJECT equ 100000h
        BINDINFO_OPTIONS_SECURITYOPTOUT equ 200000h
        BINDINFO_OPTIONS_IGNOREMIMETEXTPLAIN equ 400000h
        BINDINFO_OPTIONS_USEBINDSTRINGCREDS equ 800000h
        BINDINFO_OPTIONS_IGNOREHTTPHTTPSREDIRECTS equ 1000000h
        BINDINFO_OPTIONS_IGNORE_SSLERRORS_ONCE equ 2000000h
        BINDINFO_WPC_DOWNLOADBLOCKED equ 8000000h
        BINDINFO_WPC_LOGGING_ENABLED equ 10000000h
        BINDINFO_OPTIONS_ALLOWCONNECTDATA equ 20000000h
        BINDINFO_OPTIONS_DISABLEAUTOREDIRECTS equ 40000000h
        BINDINFO_OPTIONS_SHDOCVW_NAVIGATE equ 80000000h
        __MIDL_IBindStatusCallback_0005 typedef BINDINFO_OPTIONS

        BSCF typedef SDWORD
        BSCF_FIRSTDATANOTIFICATION equ 1h
        BSCF_INTERMEDIATEDATANOTIFICATION equ 2h
        BSCF_LASTDATANOTIFICATION equ 4h
        BSCF_DATAFULLYAVAILABLE equ 8h
        BSCF_AVAILABLEDATASIZEUNKNOWN equ 10h
        BSCF_SKIPDRAINDATAFORFILEURLS equ 20h
        BSCF_64BITLENGTHDOWNLOAD equ 40h
        __MIDL_IBindStatusCallback_0006 typedef BSCF

        BINDSTATUS typedef SDWORD
        BINDSTATUS_FINDINGRESOURCE equ 1
        BINDSTATUS_CONNECTING equ (BINDSTATUS_FINDINGRESOURCE + 1)
        BINDSTATUS_REDIRECTING equ (BINDSTATUS_CONNECTING + 1)
        BINDSTATUS_BEGINDOWNLOADDATA equ (BINDSTATUS_REDIRECTING + 1)
        BINDSTATUS_DOWNLOADINGDATA equ (BINDSTATUS_BEGINDOWNLOADDATA + 1)
        BINDSTATUS_ENDDOWNLOADDATA equ (BINDSTATUS_DOWNLOADINGDATA + 1)
        BINDSTATUS_BEGINDOWNLOADCOMPONENTS equ (BINDSTATUS_ENDDOWNLOADDATA + 1)
        BINDSTATUS_INSTALLINGCOMPONENTS equ (BINDSTATUS_BEGINDOWNLOADCOMPONENTS + 1)
        BINDSTATUS_ENDDOWNLOADCOMPONENTS equ (BINDSTATUS_INSTALLINGCOMPONENTS + 1)
        BINDSTATUS_USINGCACHEDCOPY equ (BINDSTATUS_ENDDOWNLOADCOMPONENTS + 1)
        BINDSTATUS_SENDINGREQUEST equ (BINDSTATUS_USINGCACHEDCOPY + 1)
        BINDSTATUS_CLASSIDAVAILABLE equ (BINDSTATUS_SENDINGREQUEST + 1)
        BINDSTATUS_MIMETYPEAVAILABLE equ (BINDSTATUS_CLASSIDAVAILABLE + 1)
        BINDSTATUS_CACHEFILENAMEAVAILABLE equ (BINDSTATUS_MIMETYPEAVAILABLE + 1)
        BINDSTATUS_BEGINSYNCOPERATION equ (BINDSTATUS_CACHEFILENAMEAVAILABLE + 1)
        BINDSTATUS_ENDSYNCOPERATION equ (BINDSTATUS_BEGINSYNCOPERATION + 1)
        BINDSTATUS_BEGINUPLOADDATA equ (BINDSTATUS_ENDSYNCOPERATION + 1)
        BINDSTATUS_UPLOADINGDATA equ (BINDSTATUS_BEGINUPLOADDATA + 1)
        BINDSTATUS_ENDUPLOADDATA equ (BINDSTATUS_UPLOADINGDATA + 1)
        BINDSTATUS_PROTOCOLCLASSID equ (BINDSTATUS_ENDUPLOADDATA + 1)
        BINDSTATUS_ENCODING equ (BINDSTATUS_PROTOCOLCLASSID + 1)
        BINDSTATUS_VERIFIEDMIMETYPEAVAILABLE equ (BINDSTATUS_ENCODING + 1)
        BINDSTATUS_CLASSINSTALLLOCATION equ (BINDSTATUS_VERIFIEDMIMETYPEAVAILABLE + 1)
        BINDSTATUS_DECODING equ (BINDSTATUS_CLASSINSTALLLOCATION + 1)
        BINDSTATUS_LOADINGMIMEHANDLER equ (BINDSTATUS_DECODING + 1)
        BINDSTATUS_CONTENTDISPOSITIONATTACH equ (BINDSTATUS_LOADINGMIMEHANDLER + 1)
        BINDSTATUS_FILTERREPORTMIMETYPE equ (BINDSTATUS_CONTENTDISPOSITIONATTACH + 1)
        BINDSTATUS_CLSIDCANINSTANTIATE equ (BINDSTATUS_FILTERREPORTMIMETYPE + 1)
        BINDSTATUS_IUNKNOWNAVAILABLE equ (BINDSTATUS_CLSIDCANINSTANTIATE + 1)
        BINDSTATUS_DIRECTBIND equ (BINDSTATUS_IUNKNOWNAVAILABLE + 1)
        BINDSTATUS_RAWMIMETYPE equ (BINDSTATUS_DIRECTBIND + 1)
        BINDSTATUS_PROXYDETECTING equ (BINDSTATUS_RAWMIMETYPE + 1)
        BINDSTATUS_ACCEPTRANGES equ (BINDSTATUS_PROXYDETECTING + 1)
        BINDSTATUS_COOKIE_SENT equ (BINDSTATUS_ACCEPTRANGES + 1)
        BINDSTATUS_COMPACT_POLICY_RECEIVED equ (BINDSTATUS_COOKIE_SENT + 1)
        BINDSTATUS_COOKIE_SUPPRESSED equ (BINDSTATUS_COMPACT_POLICY_RECEIVED + 1)
        BINDSTATUS_COOKIE_STATE_UNKNOWN equ (BINDSTATUS_COOKIE_SUPPRESSED + 1)
        BINDSTATUS_COOKIE_STATE_ACCEPT equ (BINDSTATUS_COOKIE_STATE_UNKNOWN + 1)
        BINDSTATUS_COOKIE_STATE_REJECT equ (BINDSTATUS_COOKIE_STATE_ACCEPT + 1)
        BINDSTATUS_COOKIE_STATE_PROMPT equ (BINDSTATUS_COOKIE_STATE_REJECT + 1)
        BINDSTATUS_COOKIE_STATE_LEASH equ (BINDSTATUS_COOKIE_STATE_PROMPT + 1)
        BINDSTATUS_COOKIE_STATE_DOWNGRADE equ (BINDSTATUS_COOKIE_STATE_LEASH + 1)
        BINDSTATUS_POLICY_HREF equ (BINDSTATUS_COOKIE_STATE_DOWNGRADE + 1)
        BINDSTATUS_P3P_HEADER equ (BINDSTATUS_POLICY_HREF + 1)
        BINDSTATUS_SESSION_COOKIE_RECEIVED equ (BINDSTATUS_P3P_HEADER + 1)
        BINDSTATUS_PERSISTENT_COOKIE_RECEIVED equ (BINDSTATUS_SESSION_COOKIE_RECEIVED + 1)
        BINDSTATUS_SESSION_COOKIES_ALLOWED equ (BINDSTATUS_PERSISTENT_COOKIE_RECEIVED + 1)
        BINDSTATUS_CACHECONTROL equ (BINDSTATUS_SESSION_COOKIES_ALLOWED + 1)
        BINDSTATUS_CONTENTDISPOSITIONFILENAME equ (BINDSTATUS_CACHECONTROL + 1)
        BINDSTATUS_MIMETEXTPLAINMISMATCH equ (BINDSTATUS_CONTENTDISPOSITIONFILENAME + 1)
        BINDSTATUS_PUBLISHERAVAILABLE equ (BINDSTATUS_MIMETEXTPLAINMISMATCH + 1)
        BINDSTATUS_DISPLAYNAMEAVAILABLE equ (BINDSTATUS_PUBLISHERAVAILABLE + 1)
        BINDSTATUS_SSLUX_NAVBLOCKED equ (BINDSTATUS_DISPLAYNAMEAVAILABLE + 1)
        BINDSTATUS_SERVER_MIMETYPEAVAILABLE equ (BINDSTATUS_SSLUX_NAVBLOCKED + 1)
        BINDSTATUS_SNIFFED_CLASSIDAVAILABLE equ (BINDSTATUS_SERVER_MIMETYPEAVAILABLE + 1)
        BINDSTATUS_64BIT_PROGRESS equ (BINDSTATUS_SNIFFED_CLASSIDAVAILABLE + 1)
        BINDSTATUS_LAST equ BINDSTATUS_64BIT_PROGRESS
        BINDSTATUS_RESERVED_0 equ (BINDSTATUS_LAST + 1)
        BINDSTATUS_RESERVED_1 equ (BINDSTATUS_RESERVED_0 + 1)
        BINDSTATUS_RESERVED_2 equ (BINDSTATUS_RESERVED_1 + 1)
        BINDSTATUS_RESERVED_3 equ (BINDSTATUS_RESERVED_2 + 1)
        BINDSTATUS_RESERVED_4 equ (BINDSTATUS_RESERVED_3 + 1)
        BINDSTATUS_RESERVED_5 equ (BINDSTATUS_RESERVED_4 + 1)
        BINDSTATUS_RESERVED_6 equ (BINDSTATUS_RESERVED_5 + 1)
        BINDSTATUS_RESERVED_7 equ (BINDSTATUS_RESERVED_6 + 1)
        BINDSTATUS_RESERVED_8 equ (BINDSTATUS_RESERVED_7 + 1)
        BINDSTATUS_RESERVED_9 equ (BINDSTATUS_RESERVED_8 + 1)
        BINDSTATUS_RESERVED_A equ (BINDSTATUS_RESERVED_9 + 1)
        BINDSTATUS_RESERVED_B equ (BINDSTATUS_RESERVED_A + 1)
        BINDSTATUS_RESERVED_C equ (BINDSTATUS_RESERVED_B + 1)
        BINDSTATUS_RESERVED_D equ (BINDSTATUS_RESERVED_C + 1)
        BINDSTATUS_RESERVED_E equ (BINDSTATUS_RESERVED_D + 1)
        BINDSTATUS_RESERVED_F equ (BINDSTATUS_RESERVED_E + 1)
        BINDSTATUS_RESERVED_10 equ (BINDSTATUS_RESERVED_F + 1)
        BINDSTATUS_RESERVED_11 equ (BINDSTATUS_RESERVED_10 + 1)
        BINDSTATUS_RESERVED_12 equ (BINDSTATUS_RESERVED_11 + 1)
        BINDSTATUS_RESERVED_13 equ (BINDSTATUS_RESERVED_12 + 1)
        BINDSTATUS_RESERVED_14 equ (BINDSTATUS_RESERVED_13 + 1)
        BINDSTATUS_LAST_PRIVATE equ BINDSTATUS_RESERVED_14
        tagBINDSTATUS typedef BINDSTATUS

        externdef IID_IBindStatusCallback:IID
        ;[...]
        COM_INTERFACE_BEG IBindStatusCallback, IUnknown, <79eac9c1-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD OnStartBinding, DWORD, ptr IBinding
          COM_MTD_STD GetPriority, ptr LONG
          COM_MTD_STD OnLowResource, DWORD
          COM_MTD_STD OnProgress, ULONG, ULONG, ULONG, LPCWSTR
          COM_MTD_STD OnStopBinding, HRESULT, LPCWSTR
          COM_MTD_STD GetBindInfo, ptr DWORD, ptr BINDINFO
          COM_MTD_STD OnDataAvailable, DWORD, DWORD, ptr FORMATETC, ptr STGMEDIUM
          COM_MTD_STD OnObjectAvailable, REFIID, ptr IUnknown
        COM_INTERFACE_END
        @ProtoOnce IBindStatusCallback_RemoteGetBindInfo_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :ptr DWORD, :ptr RemBINDINFO, :ptr RemSTGMEDIUM>
        @ProtoOnce IBindStatusCallback_RemoteGetBindInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        @ProtoOnce IBindStatusCallback_RemoteOnDataAvailable_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :DWORD, :DWORD, :ptr RemFORMATETC, :ptr RemSTGMEDIUM>
        @ProtoOnce IBindStatusCallback_RemoteOnDataAvailable_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _LPBINDSTATUSCALLBACKEX_DEFINED
      _LPBINDSTATUSCALLBACKEX_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindStatusCallbackEx_INTERFACE_DEFINED__
        __IBindStatusCallbackEx_INTERFACE_DEFINED__ equ <>
        LPBINDSTATUSCALLBACKEX typedef ptr IBindStatusCallbackEx
        BINDF2 typedef SDWORD
        BINDF2_DISABLEBASICOVERHTTP equ 1h
        BINDF2_DISABLEAUTOCOOKIEHANDLING equ 2h
        BINDF2_READ_DATA_GREATER_THAN_4GB equ 4h
        BINDF2_DISABLE_HTTP_REDIRECT_XSECURITYID equ 8h
        BINDF2_SETDOWNLOADMODE equ 20h
        BINDF2_DISABLE_HTTP_REDIRECT_CACHING equ 40h
        BINDF2_KEEP_CALLBACK_MODULE_LOADED equ 80h
        BINDF2_ALLOW_PROXY_CRED_PROMPT equ 100h
        BINDF2_RESERVED_17 equ 200h
        BINDF2_RESERVED_16 equ 400h
        BINDF2_RESERVED_15 equ 800h
        BINDF2_RESERVED_14 equ 1000h
        BINDF2_RESERVED_13 equ 2000h
        BINDF2_RESERVED_12 equ 4000h
        BINDF2_RESERVED_11 equ 8000h
        BINDF2_RESERVED_10 equ 10000h
        BINDF2_RESERVED_F equ 20000h
        BINDF2_RESERVED_E equ 40000h
        BINDF2_RESERVED_D equ 80000h
        BINDF2_RESERVED_C equ 100000h
        BINDF2_RESERVED_B equ 200000h
        BINDF2_RESERVED_A equ 400000h
        BINDF2_RESERVED_9 equ 800000h
        BINDF2_RESERVED_8 equ 1000000h
        BINDF2_RESERVED_7 equ 2000000h
        BINDF2_RESERVED_6 equ 4000000h
        BINDF2_RESERVED_5 equ 8000000h
        BINDF2_RESERVED_4 equ 10000000h
        BINDF2_RESERVED_3 equ 20000000h
        BINDF2_RESERVED_2 equ 40000000h
        BINDF2_RESERVED_1 equ 80000000h
        __MIDL_IBindStatusCallbackEx_0001 typedef BINDF2

        externdef IID_IBindStatusCallbackEx:IID
        ;[...]
        COM_INTERFACE_BEG IBindStatusCallbackEx, IBindStatusCallback, <aaa74ef9-8ee7-4659-88d9-f8c504da73cc>
          COM_MTD_STD GetBindInfoEx, ptr DWORD, ptr BINDINFO, ptr DWORD, ptr DWORD
        COM_INTERFACE_END
        @ProtoOnce IBindStatusCallbackEx_RemoteGetBindInfoEx_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallbackEx, :ptr DWORD, :ptr RemBINDINFO, :ptr RemSTGMEDIUM, :ptr DWORD, :ptr DWORD>
        @ProtoOnce IBindStatusCallbackEx_RemoteGetBindInfoEx_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
    ifndef _LPAUTHENTICATION_DEFINED
      _LPAUTHENTICATION_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0006_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0006_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAuthenticate_INTERFACE_DEFINED__
        __IAuthenticate_INTERFACE_DEFINED__ equ <>
        LPAUTHENTICATION typedef ptr IAuthenticate
        externdef IID_IAuthenticate:IID
        ;[...]
        COM_INTERFACE_BEG IAuthenticate, IUnknown, <79eac9d0-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD Authenticate, ptr HWND, ptr LPWSTR, ptr LPWSTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPAUTHENTICATIONEX_DEFINED
      _LPAUTHENTICATIONEX_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0007_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0007_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAuthenticateEx_INTERFACE_DEFINED__
        __IAuthenticateEx_INTERFACE_DEFINED__ equ <>
        LPAUTHENTICATIONEX typedef ptr IAuthenticateEx
        AUTHENTICATEF typedef SDWORD
        AUTHENTICATEF_PROXY equ 1h
        AUTHENTICATEF_BASIC equ 2h
        AUTHENTICATEF_HTTP equ 4h
        __MIDL_IAuthenticateEx_0001 typedef AUTHENTICATEF

        AUTHENTICATEINFO struct @Align
          dwFlags DWORD ?
          dwReserved DWORD ?
        AUTHENTICATEINFO ends
        _tagAUTHENTICATEINFO typedef AUTHENTICATEINFO
        externdef IID_IAuthenticateEx:IID
        ;[...]
        COM_INTERFACE_BEG IAuthenticateEx, IAuthenticate, <2ad1edaf-d83d-48b5-9adf-03dbe19f53bd>
          COM_MTD_STD AuthenticateEx, ptr HWND, ptr LPWSTR, ptr LPWSTR, ptr AUTHENTICATEINFO
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPHTTPNEGOTIATE_DEFINED
      _LPHTTPNEGOTIATE_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IHttpNegotiate_INTERFACE_DEFINED__
        __IHttpNegotiate_INTERFACE_DEFINED__ equ <>
        LPHTTPNEGOTIATE typedef ptr IHttpNegotiate
        externdef IID_IHttpNegotiate:IID
        ;[...]
        COM_INTERFACE_BEG IHttpNegotiate, IUnknown, <79eac9d2-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD BeginningTransaction, LPCWSTR, LPCWSTR, DWORD, ptr LPWSTR
          COM_MTD_STD OnResponse, DWORD, LPCWSTR, LPCWSTR, ptr LPWSTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPHTTPNEGOTIATE2_DEFINED
      _LPHTTPNEGOTIATE2_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IHttpNegotiate2_INTERFACE_DEFINED__
        __IHttpNegotiate2_INTERFACE_DEFINED__ equ <>
        LPHTTPNEGOTIATE2 typedef ptr IHttpNegotiate2
        externdef IID_IHttpNegotiate2:IID
        ;[...]
        COM_INTERFACE_BEG IHttpNegotiate2, IHttpNegotiate, <4F9F9FCB-E0F4-48eb-B7AB-FA2EA9365CB4>
          COM_MTD_STD GetRootSecurityId, ptr BYTE, ptr DWORD, DWORD_PTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPHTTPNEGOTIATE3_DEFINED
      _LPHTTPNEGOTIATE3_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IHttpNegotiate3_INTERFACE_DEFINED__
        __IHttpNegotiate3_INTERFACE_DEFINED__ equ <>
        LPHTTPNEGOTIATE3 typedef ptr IHttpNegotiate3
        externdef IID_IHttpNegotiate3:IID
        ;[...]
        COM_INTERFACE_BEG IHttpNegotiate3, IHttpNegotiate2, <57b6c80a-34c2-4602-bc26-66a02fc57153>
          COM_MTD_STD GetSerializedClientCertContext, ptr ptr BYTE, ptr DWORD
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPWININETFILESTREAM_DEFINED
      _LPWININETFILESTREAM_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWinInetFileStream_INTERFACE_DEFINED__
        __IWinInetFileStream_INTERFACE_DEFINED__ equ <>
        LPWININETFILESTREAM typedef ptr IWinInetFileStream
        externdef IID_IWinInetFileStream:IID
        ;[...]
        COM_INTERFACE_BEG IWinInetFileStream, IUnknown, <F134C4B7-B1F8-4e75-B886-74B90943BECB>
          COM_MTD_STD SetHandleForUnlock, DWORD_PTR, DWORD_PTR
          COM_MTD_STD SetDeleteFile, DWORD_PTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPWINDOWFORBINDINGUI_DEFINED
      _LPWINDOWFORBINDINGUI_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0012_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0012_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWindowForBindingUI_INTERFACE_DEFINED__
        __IWindowForBindingUI_INTERFACE_DEFINED__ equ <>
        LPWINDOWFORBINDINGUI typedef ptr IWindowForBindingUI
        externdef IID_IWindowForBindingUI:IID
        ;[...]
        COM_INTERFACE_BEG IWindowForBindingUI, IUnknown, <79eac9d5-bafa-11ce-8c82-00aa004ba90b>
          COM_MTD_STD GetWindow, REFGUID, ptr HWND
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPCODEINSTALL_DEFINED
      _LPCODEINSTALL_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0013_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0013_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICodeInstall_INTERFACE_DEFINED__
        __ICodeInstall_INTERFACE_DEFINED__ equ <>
        LPCODEINSTALL typedef ptr ICodeInstall
        CIP_STATUS typedef SDWORD
        CIP_DISK_FULL equ 0
        CIP_ACCESS_DENIED equ (CIP_DISK_FULL + 1)
        CIP_NEWER_VERSION_EXISTS equ (CIP_ACCESS_DENIED + 1)
        CIP_OLDER_VERSION_EXISTS equ (CIP_NEWER_VERSION_EXISTS + 1)
        CIP_NAME_CONFLICT equ (CIP_OLDER_VERSION_EXISTS + 1)
        CIP_TRUST_VERIFICATION_COMPONENT_MISSING equ (CIP_NAME_CONFLICT + 1)
        CIP_EXE_SELF_REGISTERATION_TIMEOUT equ (CIP_TRUST_VERIFICATION_COMPONENT_MISSING + 1)
        CIP_UNSAFE_TO_ABORT equ (CIP_EXE_SELF_REGISTERATION_TIMEOUT + 1)
        CIP_NEED_REBOOT equ (CIP_UNSAFE_TO_ABORT + 1)
        CIP_NEED_REBOOT_UI_PERMISSION equ (CIP_NEED_REBOOT + 1)
        __MIDL_ICodeInstall_0001 typedef CIP_STATUS

        externdef IID_ICodeInstall:IID
        ;[...]
        COM_INTERFACE_BEG ICodeInstall, IWindowForBindingUI, <79eac9d1-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD OnCodeInstallProblem, ULONG, LPCWSTR, LPCWSTR, DWORD
        COM_INTERFACE_END
      endif
    endif
  endif
  if (_WIN32_IE ge _WIN32_IE_IE70)
    ifndef _LPUri_DEFINED
      _LPUri_DEFINED equ <>
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
        externdef __MIDL_itf_urlmon_0000_0014_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0014_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IUri_INTERFACE_DEFINED__
          __IUri_INTERFACE_DEFINED__ equ <>
          Uri_PROPERTY typedef SDWORD
          Uri_PROPERTY_ABSOLUTE_URI equ 0
          Uri_PROPERTY_STRING_START equ Uri_PROPERTY_ABSOLUTE_URI
          Uri_PROPERTY_AUTHORITY equ 1
          Uri_PROPERTY_DISPLAY_URI equ 2
          Uri_PROPERTY_DOMAIN equ 3
          Uri_PROPERTY_EXTENSION equ 4
          Uri_PROPERTY_FRAGMENT equ 5
          Uri_PROPERTY_HOST equ 6
          Uri_PROPERTY_PASSWORD equ 7
          Uri_PROPERTY_PATH equ 8
          Uri_PROPERTY_PATH_AND_QUERY equ 9
          Uri_PROPERTY_QUERY equ 10
          Uri_PROPERTY_RAW_URI equ 11
          Uri_PROPERTY_SCHEME_NAME equ 12
          Uri_PROPERTY_USER_INFO equ 13
          Uri_PROPERTY_USER_NAME equ 14
          Uri_PROPERTY_STRING_LAST equ Uri_PROPERTY_USER_NAME
          Uri_PROPERTY_HOST_TYPE equ 15
          Uri_PROPERTY_DWORD_START equ Uri_PROPERTY_HOST_TYPE
          Uri_PROPERTY_PORT equ 16
          Uri_PROPERTY_SCHEME equ 17
          Uri_PROPERTY_ZONE equ 18
          Uri_PROPERTY_DWORD_LAST equ Uri_PROPERTY_ZONE
          __MIDL_IUri_0001 typedef Uri_PROPERTY

          Uri_HOST_TYPE typedef SDWORD
          Uri_HOST_UNKNOWN equ 0
          Uri_HOST_DNS equ (Uri_HOST_UNKNOWN + 1)
          Uri_HOST_IPV4 equ (Uri_HOST_DNS + 1)
          Uri_HOST_IPV6 equ (Uri_HOST_IPV4 + 1)
          Uri_HOST_IDN equ (Uri_HOST_IPV6 + 1)
          __MIDL_IUri_0002 typedef Uri_HOST_TYPE

          externdef IID_IUri:IID
          ;[...]
          COM_INTERFACE_BEG IUri, IUnknown, <A39EE748-6A27-4817-A6F2-13914BEF5890>
            COM_MTD_STD GetPropertyBSTR, Uri_PROPERTY, ptr BSTR, DWORD
            COM_MTD_STD GetPropertyLength, Uri_PROPERTY, ptr DWORD, DWORD
            COM_MTD_STD GetPropertyDWORD, Uri_PROPERTY, ptr DWORD, DWORD
            COM_MTD_STD HasProperty, Uri_PROPERTY, ptr BOOL
            COM_MTD_STD GetAbsoluteUri, ptr BSTR
            COM_MTD_STD GetAuthority, ptr BSTR
            COM_MTD_STD GetDisplayUri, ptr BSTR
            COM_MTD_STD GetDomain, ptr BSTR
            COM_MTD_STD GetExtension, ptr BSTR
            COM_MTD_STD GetFragment, ptr BSTR
            COM_MTD_STD GetHost, ptr BSTR
            COM_MTD_STD GetPassword, ptr BSTR
            COM_MTD_STD GetPath, ptr BSTR
            COM_MTD_STD GetPathAndQuery, ptr BSTR
            COM_MTD_STD GetQuery, ptr BSTR
            COM_MTD_STD GetRawUri, ptr BSTR
            COM_MTD_STD GetSchemeName, ptr BSTR
            COM_MTD_STD GetUserInfo, ptr BSTR
            COM_MTD_STD GetUserName, ptr BSTR
            COM_MTD_STD GetHostType, ptr DWORD
            COM_MTD_STD GetPort, ptr DWORD
            COM_MTD_STD GetScheme, ptr DWORD
            COM_MTD_STD GetZone, ptr DWORD
            COM_MTD_STD GetProperties, LPDWORD
            COM_MTD_STD IsEqual, ptr IUri, ptr BOOL
          COM_INTERFACE_END
        endif
        @DefProto DllImport, CreateUri, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :DWORD_PTR, :ptr ptr IUri>, 16
        @DefProto DllImport, CreateUriWithFragment, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :DWORD, :DWORD_PTR, :ptr ptr IUri>, 20
      endif
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
        @DefProto DllImport, CreateUriFromMultiByteString, WIN_STD_CALL_CONV,, <:LPCSTR, :DWORD, :DWORD, :DWORD, :DWORD_PTR, :ptr ptr IUri>, 24
      endif
      if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
        Uri_HAS_ABSOLUTE_URI equ (1 shl Uri_PROPERTY_ABSOLUTE_URI)
        Uri_HAS_AUTHORITY equ (1 shl Uri_PROPERTY_AUTHORITY)
        Uri_HAS_DISPLAY_URI equ (1 shl Uri_PROPERTY_DISPLAY_URI)
        Uri_HAS_DOMAIN equ (1 shl Uri_PROPERTY_DOMAIN)
        Uri_HAS_EXTENSION equ (1 shl Uri_PROPERTY_EXTENSION)
        Uri_HAS_FRAGMENT equ (1 shl Uri_PROPERTY_FRAGMENT)
        Uri_HAS_HOST equ (1 shl Uri_PROPERTY_HOST)
        Uri_HAS_PASSWORD equ (1 shl Uri_PROPERTY_PASSWORD)
        Uri_HAS_PATH equ (1 shl Uri_PROPERTY_PATH)
        Uri_HAS_QUERY equ (1 shl Uri_PROPERTY_QUERY)
        Uri_HAS_RAW_URI equ (1 shl Uri_PROPERTY_RAW_URI)
        Uri_HAS_SCHEME_NAME equ (1 shl Uri_PROPERTY_SCHEME_NAME)
        Uri_HAS_USER_NAME equ (1 shl Uri_PROPERTY_USER_NAME)
        Uri_HAS_PATH_AND_QUERY equ (1 shl Uri_PROPERTY_PATH_AND_QUERY)
        Uri_HAS_USER_INFO equ (1 shl Uri_PROPERTY_USER_INFO)
        Uri_HAS_HOST_TYPE equ (1 shl Uri_PROPERTY_HOST_TYPE)
        Uri_HAS_PORT equ (1 shl Uri_PROPERTY_PORT)
        Uri_HAS_SCHEME equ (1 shl Uri_PROPERTY_SCHEME)
        Uri_HAS_ZONE equ (1 shl Uri_PROPERTY_ZONE)
        Uri_CREATE_ALLOW_RELATIVE equ 00000001h
        Uri_CREATE_ALLOW_IMPLICIT_WILDCARD_SCHEME equ 00000002h
        Uri_CREATE_ALLOW_IMPLICIT_FILE_SCHEME equ 00000004h
        Uri_CREATE_NOFRAG equ 00000008h
        Uri_CREATE_NO_CANONICALIZE equ 00000010h
        Uri_CREATE_CANONICALIZE equ 00000100h
        Uri_CREATE_FILE_USE_DOS_PATH equ 00000020h
        Uri_CREATE_DECODE_EXTRA_INFO equ 00000040h
        Uri_CREATE_NO_DECODE_EXTRA_INFO equ 00000080h
        Uri_CREATE_CRACK_UNKNOWN_SCHEMES equ 00000200h
        Uri_CREATE_NO_CRACK_UNKNOWN_SCHEMES equ 00000400h
        Uri_CREATE_PRE_PROCESS_HTML_URI equ 00000800h
        Uri_CREATE_NO_PRE_PROCESS_HTML_URI equ 00001000h
        Uri_CREATE_IE_SETTINGS equ 00002000h
        Uri_CREATE_NO_IE_SETTINGS equ 00004000h
        Uri_CREATE_NO_ENCODE_FORBIDDEN_CHARACTERS equ 00008000h
        Uri_CREATE_NORMALIZE_INTL_CHARACTERS equ 00010000h
        Uri_CREATE_CANONICALIZE_ABSOLUTE equ 00020000h
        Uri_DISPLAY_NO_FRAGMENT equ 00000001h
        Uri_PUNYCODE_IDN_HOST equ 00000002h
        Uri_DISPLAY_IDN_HOST equ 00000004h
        Uri_DISPLAY_NO_PUNYCODE equ 00000008h
        Uri_ENCODING_USER_INFO_AND_PATH_IS_PERCENT_ENCODED_UTF8 equ 00000001h
        Uri_ENCODING_USER_INFO_AND_PATH_IS_CP equ 00000002h
        Uri_ENCODING_HOST_IS_IDN equ 00000004h
        Uri_ENCODING_HOST_IS_PERCENT_ENCODED_UTF8 equ 00000008h
        Uri_ENCODING_HOST_IS_PERCENT_ENCODED_CP equ 00000010h
        Uri_ENCODING_QUERY_AND_FRAGMENT_IS_PERCENT_ENCODED_UTF8 equ 00000020h
        Uri_ENCODING_QUERY_AND_FRAGMENT_IS_CP equ 00000040h
        Uri_ENCODING_RFC equ (Uri_ENCODING_USER_INFO_AND_PATH_IS_PERCENT_ENCODED_UTF8 or Uri_ENCODING_HOST_IS_PERCENT_ENCODED_UTF8 or Uri_ENCODING_QUERY_AND_FRAGMENT_IS_PERCENT_ENCODED_UTF8)
        UriBuilder_USE_ORIGINAL_FLAGS equ 00000001h
      endif
    endif
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
      externdef __MIDL_itf_urlmon_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IUriContainer_INTERFACE_DEFINED__
        __IUriContainer_INTERFACE_DEFINED__ equ <>
        externdef IID_IUriContainer:IID
        ;[...]
        COM_INTERFACE_BEG IUriContainer, IUnknown, <a158a630-ed6f-45fb-b987-f68676f57752>
          COM_MTD_STD GetIUri, ptr ptr IUri
        COM_INTERFACE_END
      endif
      ifndef __IUriBuilder_INTERFACE_DEFINED__
        __IUriBuilder_INTERFACE_DEFINED__ equ <>
        externdef IID_IUriBuilder:IID
        ;[...]
        COM_INTERFACE_BEG IUriBuilder, IUnknown, <4221B2E1-8955-46c0-BD5B-DE9897565DE7>
          COM_MTD_STD CreateUriSimple, DWORD, DWORD_PTR, ptr ptr IUri
          COM_MTD_STD CreateUri, DWORD, DWORD, DWORD_PTR, ptr ptr IUri
          COM_MTD_STD CreateUriWithFlags, DWORD, DWORD, DWORD, DWORD_PTR, ptr ptr IUri
          COM_MTD_STD GetIUri, ptr ptr IUri
          COM_MTD_STD SetIUri, ptr IUri
          COM_MTD_STD GetFragment, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetHost, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetPassword, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetPath, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetPort, ptr BOOL, ptr DWORD
          COM_MTD_STD GetQuery, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetSchemeName, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD GetUserName, ptr DWORD, ptr LPCWSTR
          COM_MTD_STD SetFragment, LPCWSTR
          COM_MTD_STD SetHost, LPCWSTR
          COM_MTD_STD SetPassword, LPCWSTR
          COM_MTD_STD SetPath, LPCWSTR
          COM_MTD_STD SetPort, BOOL, DWORD
          COM_MTD_STD SetQuery, LPCWSTR
          COM_MTD_STD SetSchemeName, LPCWSTR
          COM_MTD_STD SetUserName, LPCWSTR
          COM_MTD_STD RemoveProperties, DWORD
          COM_MTD_STD HasBeenModified, ptr BOOL
        COM_INTERFACE_END
      endif
      ifndef __IUriBuilderFactory_INTERFACE_DEFINED__
        __IUriBuilderFactory_INTERFACE_DEFINED__ equ <>
        externdef IID_IUriBuilderFactory:IID
        ;[...]
        COM_INTERFACE_BEG IUriBuilderFactory, IUnknown, <E982CE48-0B96-440c-BC37-0C869B27A29E>
          COM_MTD_STD CreateIUriBuilder, DWORD, DWORD_PTR, ptr ptr IUriBuilder
          COM_MTD_STD CreateInitializedIUriBuilder, DWORD, DWORD_PTR, ptr ptr IUriBuilder
        COM_INTERFACE_END
      endif
      @DefProto DllImport, CreateIUriBuilder, WIN_STD_CALL_CONV,, <:ptr IUri, :DWORD, :DWORD_PTR, :ptr ptr IUriBuilder>, 16
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _LPWININETINFO_DEFINED
      _LPWININETINFO_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0018_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0018_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWinInetInfo_INTERFACE_DEFINED__
        __IWinInetInfo_INTERFACE_DEFINED__ equ <>
        LPWININETINFO typedef ptr IWinInetInfo
        externdef IID_IWinInetInfo:IID
        ;[...]
        COM_INTERFACE_BEG IWinInetInfo, IUnknown, <79eac9d6-bafa-11ce-8c82-00aa004ba90b>
          COM_MTD_STD QueryOption, DWORD, LPVOID, ptr DWORD
        COM_INTERFACE_END
        @ProtoOnce IWinInetInfo_RemoteQueryOption_Proxy, <WIN_STD_CALL_CONV :ptr IWinInetInfo, :DWORD, :ptr BYTE, :ptr DWORD>
        @ProtoOnce IWinInetInfo_RemoteQueryOption_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
    WININETINFO_OPTION_LOCK_HANDLE equ 65534
    ifndef _LPHTTPSECURITY_DEFINED
      _LPHTTPSECURITY_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0019_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0019_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IHttpSecurity_INTERFACE_DEFINED__
        __IHttpSecurity_INTERFACE_DEFINED__ equ <>
        LPHTTPSECURITY typedef ptr IHttpSecurity
        externdef IID_IHttpSecurity:IID
        ;[...]
        COM_INTERFACE_BEG IHttpSecurity, IWindowForBindingUI, <79eac9d7-bafa-11ce-8c82-00aa004ba90b>
          COM_MTD_STD OnSecurityProblem, DWORD
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPWININETHTTPINFO_DEFINED
      _LPWININETHTTPINFO_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWinInetHttpInfo_INTERFACE_DEFINED__
        __IWinInetHttpInfo_INTERFACE_DEFINED__ equ <>
        LPWININETHTTPINFO typedef ptr IWinInetHttpInfo
        externdef IID_IWinInetHttpInfo:IID
        ;[...]
        COM_INTERFACE_BEG IWinInetHttpInfo, IWinInetInfo, <79eac9d8-bafa-11ce-8c82-00aa004ba90b>
          COM_MTD_STD QueryInfo, DWORD, LPVOID, ptr DWORD, ptr DWORD, ptr DWORD
        COM_INTERFACE_END
        @ProtoOnce IWinInetHttpInfo_RemoteQueryInfo_Proxy, <WIN_STD_CALL_CONV :ptr IWinInetHttpInfo, :DWORD, :ptr BYTE, :ptr DWORD, :ptr DWORD, :ptr DWORD>
        @ProtoOnce IWinInetHttpInfo_RemoteQueryInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
    ifndef _LPWININETHTTPTIMEOUTS_DEFINED
      _LPWININETHTTPTIMEOUTS_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0021_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0021_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWinInetHttpTimeouts_INTERFACE_DEFINED__
        __IWinInetHttpTimeouts_INTERFACE_DEFINED__ equ <>
        externdef IID_IWinInetHttpTimeouts:IID
        ;[...]
        COM_INTERFACE_BEG IWinInetHttpTimeouts, IUnknown, <F286FA56-C1FD-4270-8E67-B3EB790A81E8>
          COM_MTD_STD GetRequestTimeouts, ptr DWORD, ptr DWORD, ptr DWORD
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      ifndef _LPWININETCACHEHINTS_DEFINED
        _LPWININETCACHEHINTS_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IWinInetCacheHints_INTERFACE_DEFINED__
          __IWinInetCacheHints_INTERFACE_DEFINED__ equ <>
          LPWININETCACHEHINTS typedef ptr IWinInetCacheHints
          externdef IID_IWinInetCacheHints:IID
          ;[...]
          COM_INTERFACE_BEG IWinInetCacheHints, IUnknown, <DD1EC3B3-8391-4fdb-A9E6-347C3CAAA7DD>
            COM_MTD_STD SetCacheExtension, LPCWSTR, LPVOID, ptr DWORD, ptr DWORD, ptr DWORD
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      ifndef _LPWININETCACHEHINTS2_DEFINED
        _LPWININETCACHEHINTS2_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IWinInetCacheHints2_INTERFACE_DEFINED__
          __IWinInetCacheHints2_INTERFACE_DEFINED__ equ <>
          LPWININETCACHEHINTS2 typedef ptr IWinInetCacheHints2
          externdef IID_IWinInetCacheHints2:IID
          ;[...]
          COM_INTERFACE_BEG IWinInetCacheHints2, IWinInetCacheHints, <7857AEAC-D31F-49bf-884E-DD46DF36780A>
            COM_MTD_STD SetCacheExtension2, LPCWSTR, ptr WCHAR, ptr DWORD, ptr DWORD, ptr DWORD
          COM_INTERFACE_END
        endif
      endif
    endif
    SID_IBindHost equ <IID_IBindHost>
    SID_SBindHost equ <IID_IBindHost>
    ifndef _LPBINDHOST_DEFINED
      _LPBINDHOST_DEFINED equ <>
      externdef SID_BindHost:GUID
      externdef __MIDL_itf_urlmon_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindHost_INTERFACE_DEFINED__
        __IBindHost_INTERFACE_DEFINED__ equ <>
        LPBINDHOST typedef ptr IBindHost
        externdef IID_IBindHost:IID
        ;[...]
        COM_INTERFACE_BEG IBindHost, IUnknown, <fc4801a1-2ba9-11cf-a229-00aa003d7352>
          COM_MTD_STD CreateMoniker, LPOLESTR, ptr IBindCtx, ptr ptr IMoniker, DWORD
          COM_MTD_STD MonikerBindToStorage, ptr IMoniker, ptr IBindCtx, ptr IBindStatusCallback, REFIID, ptr ptr
          COM_MTD_STD MonikerBindToObject, ptr IMoniker, ptr IBindCtx, ptr IBindStatusCallback, REFIID, ptr ptr
        COM_INTERFACE_END
        @ProtoOnce IBindHost_RemoteMonikerBindToStorage_Proxy, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr IUnknown>
        @ProtoOnce IBindHost_RemoteMonikerBindToStorage_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        @ProtoOnce IBindHost_RemoteMonikerBindToObject_Proxy, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr IUnknown>
        @ProtoOnce IBindHost_RemoteMonikerBindToObject_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
    URLOSTRM_USECACHEDCOPY_ONLY equ 1h
    URLOSTRM_USECACHEDCOPY equ 2h
    URLOSTRM_GETNEWESTVERSION equ 3h
    @DefProto DllImport, HlinkSimpleNavigateToString, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :LPCWSTR, :ptr IUnknown, :ptr IBindCtx, :ptr IBindStatusCallback, :DWORD, :DWORD>, 32
    @DefProto DllImport, HlinkSimpleNavigateToMoniker, WIN_STD_CALL_CONV,, <:ptr IMoniker, :LPCWSTR, :LPCWSTR, :ptr IUnknown, :ptr IBindCtx, :ptr IBindStatusCallback, :DWORD, :DWORD>, 32
    @DefProto DllImport, URLOpenStreamA, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 16
    @DefProto DllImport, URLOpenStreamW, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCWSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 16
    @DefProto DllImport, URLOpenPullStreamA, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 16
    @DefProto DllImport, URLOpenPullStreamW, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCWSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 16
    @DefProto DllImport, URLDownloadToFileA, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCSTR, :LPCSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 20
    @DefProto DllImport, URLDownloadToFileW, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCWSTR, :LPCWSTR, :DWORD, :LPBINDSTATUSCALLBACK>, 20
    @DefProto DllImport, URLDownloadToCacheFileA, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCSTR, :LPSTR, :DWORD, :DWORD, :LPBINDSTATUSCALLBACK>, 24
    @DefProto DllImport, URLDownloadToCacheFileW, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCWSTR, :LPWSTR, :DWORD, :DWORD, :LPBINDSTATUSCALLBACK>, 24
    @DefProto DllImport, URLOpenBlockingStreamA, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCSTR, :ptr LPSTREAM, :DWORD, :LPBINDSTATUSCALLBACK>, 20
    @DefProto DllImport, URLOpenBlockingStreamW, WIN_STD_CALL_CONV,, <:LPUNKNOWN, :LPCWSTR, :ptr LPSTREAM, :DWORD, :LPBINDSTATUSCALLBACK>, 20
    ifdef UNICODE
      URLOpenStream equ <URLOpenStreamW>
      URLOpenPullStream equ <URLOpenPullStreamW>
      URLDownloadToFile equ <URLDownloadToFileW>
      URLDownloadToCacheFile equ <URLDownloadToCacheFileW>
      URLOpenBlockingStream equ <URLOpenBlockingStreamW>
    else
      ifndef URLOpenStream
      URLOpenStream equ <URLOpenStreamA>
      endif
      ifndef URLOpenPullStream
      URLOpenPullStream equ <URLOpenPullStreamA>
      endif
      ifndef URLDownloadToFile
      URLDownloadToFile equ <URLDownloadToFileA>
      endif
      ifndef URLDownloadToCacheFile
      URLDownloadToCacheFile equ <URLDownloadToCacheFileA>
      endif
      ifndef URLOpenBlockingStream
      URLOpenBlockingStream equ <URLOpenBlockingStreamA>
      endif
    endif
    @DefProto DllImport, HlinkGoBack, WIN_STD_CALL_CONV,, <:ptr IUnknown>, 4
    @DefProto DllImport, HlinkGoForward, WIN_STD_CALL_CONV,, <:ptr IUnknown>, 4
    @DefProto DllImport, HlinkNavigateString, WIN_STD_CALL_CONV,, <:ptr IUnknown, :LPCWSTR>, 8
    @DefProto DllImport, HlinkNavigateMoniker, WIN_STD_CALL_CONV,, <:ptr IUnknown, :ptr IMoniker>, 8
    ifndef _URLMON_NO_ASYNC_PLUGABLE_PROTOCOLS_
      ifndef _LPIINTERNET
        _LPIINTERNET equ <>
        externdef __MIDL_itf_urlmon_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternet_INTERFACE_DEFINED__
          __IInternet_INTERFACE_DEFINED__ equ <>
          LPIINTERNET typedef ptr IInternet
          externdef IID_IInternet:IID
          ;[...]
          COM_INTERFACE_BEG IInternet, IUnknown, <79eac9e0-baf9-11ce-8c82-00aa004ba90b>
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETBINDINFO
        _LPIINTERNETBINDINFO equ <>
        externdef __MIDL_itf_urlmon_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetBindInfo_INTERFACE_DEFINED__
          __IInternetBindInfo_INTERFACE_DEFINED__ equ <>
          LPIINTERNETBINDINFO typedef ptr IInternetBindInfo
          BINDSTRING typedef SDWORD
          BINDSTRING_HEADERS equ 1
          BINDSTRING_ACCEPT_MIMES equ (BINDSTRING_HEADERS + 1)
          BINDSTRING_EXTRA_URL equ (BINDSTRING_ACCEPT_MIMES + 1)
          BINDSTRING_LANGUAGE equ (BINDSTRING_EXTRA_URL + 1)
          BINDSTRING_USERNAME equ (BINDSTRING_LANGUAGE + 1)
          BINDSTRING_PASSWORD equ (BINDSTRING_USERNAME + 1)
          BINDSTRING_UA_PIXELS equ (BINDSTRING_PASSWORD + 1)
          BINDSTRING_UA_COLOR equ (BINDSTRING_UA_PIXELS + 1)
          BINDSTRING_OS equ (BINDSTRING_UA_COLOR + 1)
          BINDSTRING_USER_AGENT equ (BINDSTRING_OS + 1)
          BINDSTRING_ACCEPT_ENCODINGS equ (BINDSTRING_USER_AGENT + 1)
          BINDSTRING_POST_COOKIE equ (BINDSTRING_ACCEPT_ENCODINGS + 1)
          BINDSTRING_POST_DATA_MIME equ (BINDSTRING_POST_COOKIE + 1)
          BINDSTRING_URL equ (BINDSTRING_POST_DATA_MIME + 1)
          BINDSTRING_IID equ (BINDSTRING_URL + 1)
          BINDSTRING_FLAG_BIND_TO_OBJECT equ (BINDSTRING_IID + 1)
          BINDSTRING_PTR_BIND_CONTEXT equ (BINDSTRING_FLAG_BIND_TO_OBJECT + 1)
          BINDSTRING_XDR_ORIGIN equ (BINDSTRING_PTR_BIND_CONTEXT + 1)
          BINDSTRING_DOWNLOADPATH equ (BINDSTRING_XDR_ORIGIN + 1)
          BINDSTRING_ROOTDOC_URL equ (BINDSTRING_DOWNLOADPATH + 1)
          BINDSTRING_INITIAL_FILENAME equ (BINDSTRING_ROOTDOC_URL + 1)
          BINDSTRING_PROXY_USERNAME equ (BINDSTRING_INITIAL_FILENAME + 1)
          BINDSTRING_PROXY_PASSWORD equ (BINDSTRING_PROXY_USERNAME + 1)
          BINDSTRING_ENTERPRISE_ID equ (BINDSTRING_PROXY_PASSWORD + 1)
          BINDSTRING_DOC_URL equ (BINDSTRING_ENTERPRISE_ID + 1)
          BINDSTRING_SAMESITE_COOKIE_LEVEL equ (BINDSTRING_DOC_URL + 1)
          tagBINDSTRING typedef BINDSTRING

          externdef IID_IInternetBindInfo:IID
          ;[...]
          COM_INTERFACE_BEG IInternetBindInfo, IUnknown, <79eac9e1-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD GetBindInfo, ptr DWORD, ptr BINDINFO
            COM_MTD_STD GetBindString, ULONG, ptr LPOLESTR, ULONG, ptr ULONG
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETBINDINFOEX
        _LPIINTERNETBINDINFOEX equ <>
        externdef __MIDL_itf_urlmon_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetBindInfoEx_INTERFACE_DEFINED__
          __IInternetBindInfoEx_INTERFACE_DEFINED__ equ <>
          LPIINTERNETBINDINFOEX typedef ptr IInternetBindInfoEx
          externdef IID_IInternetBindInfoEx:IID
          ;[...]
          COM_INTERFACE_BEG IInternetBindInfoEx, IInternetBindInfo, <a3e015b7-a82c-4dcd-a150-569aeeed36ab>
            COM_MTD_STD GetBindInfoEx, ptr DWORD, ptr BINDINFO, ptr DWORD, ptr DWORD
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETPROTOCOLROOT_DEFINED
        _LPIINTERNETPROTOCOLROOT_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0028_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0028_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetProtocolRoot_INTERFACE_DEFINED__
          __IInternetProtocolRoot_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPROTOCOLROOT typedef ptr IInternetProtocolRoot
          PI_FLAGS typedef SDWORD
          PI_PARSE_URL equ 1h
          PI_FILTER_MODE equ 2h
          PI_FORCE_ASYNC equ 4h
          PI_USE_WORKERTHREAD equ 8h
          PI_MIMEVERIFICATION equ 10h
          PI_CLSIDLOOKUP equ 20h
          PI_DATAPROGRESS equ 40h
          PI_SYNCHRONOUS equ 80h
          PI_APARTMENTTHREADED equ 100h
          PI_CLASSINSTALL equ 200h
          PI_PASSONBINDCTX equ 2000h
          PI_NOMIMEHANDLER equ 8000h
          PI_LOADAPPDIRECT equ 4000h
          PD_FORCE_SWITCH equ 10000h
          PI_PREFERDEFAULTHANDLER equ 20000h
          _tagPI_FLAGS typedef PI_FLAGS

          PROTOCOLDATA struct @Align
            grfFlags DWORD ?
            dwState DWORD ?
            pData LPVOID ?
            cbData ULONG ?
          PROTOCOLDATA ends
          _tagPROTOCOLDATA typedef PROTOCOLDATA
          StartParam struct @Align
            iid IID <>
            pIBindCtx POINTER ?
            pItf POINTER ?
          StartParam ends
          _tagStartParam typedef StartParam
          externdef IID_IInternetProtocolRoot:IID
          ;[...]
          COM_INTERFACE_BEG IInternetProtocolRoot, IUnknown, <79eac9e3-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD Start, LPCWSTR, ptr IInternetProtocolSink, ptr IInternetBindInfo, DWORD, HANDLE_PTR
            COM_MTD_STD Continue, ptr PROTOCOLDATA
            COM_MTD_STD Abort, HRESULT, DWORD
            COM_MTD_STD Terminate, DWORD
            COM_MTD_STD Suspend
            COM_MTD_STD Resume
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETPROTOCOL_DEFINED
        _LPIINTERNETPROTOCOL_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetProtocol_INTERFACE_DEFINED__
          __IInternetProtocol_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPROTOCOL typedef ptr IInternetProtocol
          externdef IID_IInternetProtocol:IID
          ;[...]
          COM_INTERFACE_BEG IInternetProtocol, IInternetProtocolRoot, <79eac9e4-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD Read, ptr, ULONG, ptr ULONG
            COM_MTD_STD Seek, LARGE_INTEGER, DWORD, ptr ULARGE_INTEGER
            COM_MTD_STD LockRequest, DWORD
            COM_MTD_STD UnlockRequest
          COM_INTERFACE_END
        endif
      endif
      if (_WIN32_IE ge _WIN32_IE_IE70)
        ifndef _LPIINTERNETPROTOCOLEX_DEFINED
          _LPIINTERNETPROTOCOLEX_DEFINED equ <>
          externdef __MIDL_itf_urlmon_0000_0030_v0_0_c_ifspec:RPC_IF_HANDLE
          externdef __MIDL_itf_urlmon_0000_0030_v0_0_s_ifspec:RPC_IF_HANDLE
          ifndef __IInternetProtocolEx_INTERFACE_DEFINED__
            __IInternetProtocolEx_INTERFACE_DEFINED__ equ <>
            externdef IID_IInternetProtocolEx:IID
            ;[...]
            COM_INTERFACE_BEG IInternetProtocolEx, IInternetProtocol, <C7A98E66-1010-492c-A1C8-C809E1F75905>
              COM_MTD_STD StartEx, ptr IUri, ptr IInternetProtocolSink, ptr IInternetBindInfo, DWORD, HANDLE_PTR
            COM_INTERFACE_END
          endif
        endif
      endif
      ifndef _LPIINTERNETPROTOCOLSINK_DEFINED
        _LPIINTERNETPROTOCOLSINK_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0031_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0031_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetProtocolSink_INTERFACE_DEFINED__
          __IInternetProtocolSink_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPROTOCOLSINK typedef ptr IInternetProtocolSink
          externdef IID_IInternetProtocolSink:IID
          ;[...]
          COM_INTERFACE_BEG IInternetProtocolSink, IUnknown, <79eac9e5-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD Switch, ptr PROTOCOLDATA
            COM_MTD_STD ReportProgress, ULONG, LPCWSTR
            COM_MTD_STD ReportData, DWORD, ULONG, ULONG
            COM_MTD_STD ReportResult, HRESULT, DWORD, LPCWSTR
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETPROTOCOLSINKSTACKABLE_DEFINED
        _LPIINTERNETPROTOCOLSINKSTACKABLE_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0032_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0032_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetProtocolSinkStackable_INTERFACE_DEFINED__
          __IInternetProtocolSinkStackable_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPROTOCOLSINKStackable typedef ptr IInternetProtocolSinkStackable
          externdef IID_IInternetProtocolSinkStackable:IID
          ;[...]
          COM_INTERFACE_BEG IInternetProtocolSinkStackable, IUnknown, <79eac9f0-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD SwitchSink, ptr IInternetProtocolSink
            COM_MTD_STD CommitSwitch
            COM_MTD_STD RollbackSwitch
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETSESSION_DEFINED
        _LPIINTERNETSESSION_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0033_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0033_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetSession_INTERFACE_DEFINED__
          __IInternetSession_INTERFACE_DEFINED__ equ <>
          LPIINTERNETSESSION typedef ptr IInternetSession
          OIBDG_FLAGS typedef SDWORD
          OIBDG_APARTMENTTHREADED equ 100h
          OIBDG_DATAONLY equ 1000h
          _tagOIBDG_FLAGS typedef OIBDG_FLAGS

          externdef IID_IInternetSession:IID
          ;[...]
          COM_INTERFACE_BEG IInternetSession, IUnknown, <79eac9e7-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD RegisterNameSpace, ptr IClassFactory, REFCLSID, LPCWSTR, ULONG, ptr LPCWSTR, DWORD
            COM_MTD_STD UnregisterNameSpace, ptr IClassFactory, LPCWSTR
            COM_MTD_STD RegisterMimeFilter, ptr IClassFactory, REFCLSID, LPCWSTR
            COM_MTD_STD UnregisterMimeFilter, ptr IClassFactory, LPCWSTR
            COM_MTD_STD CreateBinding, LPBC, LPCWSTR, ptr IUnknown, ptr ptr IUnknown, ptr ptr IInternetProtocol, DWORD
            COM_MTD_STD SetSessionOption, DWORD, LPVOID, DWORD, DWORD
            COM_MTD_STD GetSessionOption, DWORD, LPVOID, ptr DWORD, DWORD
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETTHREADSWITCH_DEFINED
        _LPIINTERNETTHREADSWITCH_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0034_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0034_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetThreadSwitch_INTERFACE_DEFINED__
          __IInternetThreadSwitch_INTERFACE_DEFINED__ equ <>
          LPIINTERNETTHREADSWITCH typedef ptr IInternetThreadSwitch
          externdef IID_IInternetThreadSwitch:IID
          ;[...]
          COM_INTERFACE_BEG IInternetThreadSwitch, IUnknown, <79eac9e8-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD Prepare
            COM_MTD_STD Continue
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETPRIORITY_DEFINED
        _LPIINTERNETPRIORITY_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0035_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0035_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetPriority_INTERFACE_DEFINED__
          __IInternetPriority_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPRIORITY typedef ptr IInternetPriority
          externdef IID_IInternetPriority:IID
          ;[...]
          COM_INTERFACE_BEG IInternetPriority, IUnknown, <79eac9eb-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD SetPriority, LONG
            COM_MTD_STD GetPriority, ptr LONG
          COM_INTERFACE_END
        endif
      endif
      ifndef _LPIINTERNETPROTOCOLINFO_DEFINED
        _LPIINTERNETPROTOCOLINFO_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0036_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0036_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetProtocolInfo_INTERFACE_DEFINED__
          __IInternetProtocolInfo_INTERFACE_DEFINED__ equ <>
          LPIINTERNETPROTOCOLINFO typedef ptr IInternetProtocolInfo
          PARSEACTION typedef SDWORD
          PARSE_CANONICALIZE equ 1
          PARSE_FRIENDLY equ (PARSE_CANONICALIZE + 1)
          PARSE_SECURITY_URL equ (PARSE_FRIENDLY + 1)
          PARSE_ROOTDOCUMENT equ (PARSE_SECURITY_URL + 1)
          PARSE_DOCUMENT equ (PARSE_ROOTDOCUMENT + 1)
          PARSE_ANCHOR equ (PARSE_DOCUMENT + 1)
          PARSE_ENCODE_IS_UNESCAPE equ (PARSE_ANCHOR + 1)
          PARSE_DECODE_IS_ESCAPE equ (PARSE_ENCODE_IS_UNESCAPE + 1)
          PARSE_PATH_FROM_URL equ (PARSE_DECODE_IS_ESCAPE + 1)
          PARSE_URL_FROM_PATH equ (PARSE_PATH_FROM_URL + 1)
          PARSE_MIME equ (PARSE_URL_FROM_PATH + 1)
          PARSE_SERVER equ (PARSE_MIME + 1)
          PARSE_SCHEMA equ (PARSE_SERVER + 1)
          PARSE_SITE equ (PARSE_SCHEMA + 1)
          PARSE_DOMAIN equ (PARSE_SITE + 1)
          PARSE_LOCATION equ (PARSE_DOMAIN + 1)
          PARSE_SECURITY_DOMAIN equ (PARSE_LOCATION + 1)
          PARSE_ESCAPE equ (PARSE_SECURITY_DOMAIN + 1)
          PARSE_UNESCAPE equ (PARSE_ESCAPE + 1)
          _tagPARSEACTION typedef PARSEACTION

          PSUACTION typedef SDWORD
          PSU_DEFAULT equ 1
          PSU_SECURITY_URL_ONLY equ (PSU_DEFAULT + 1)
          _tagPSUACTION typedef PSUACTION

          QUERYOPTION typedef SDWORD
          QUERY_EXPIRATION_DATE equ 1
          QUERY_TIME_OF_LAST_CHANGE equ (QUERY_EXPIRATION_DATE + 1)
          QUERY_CONTENT_ENCODING equ (QUERY_TIME_OF_LAST_CHANGE + 1)
          QUERY_CONTENT_TYPE equ (QUERY_CONTENT_ENCODING + 1)
          QUERY_REFRESH equ (QUERY_CONTENT_TYPE + 1)
          QUERY_RECOMBINE equ (QUERY_REFRESH + 1)
          QUERY_CAN_NAVIGATE equ (QUERY_RECOMBINE + 1)
          QUERY_USES_NETWORK equ (QUERY_CAN_NAVIGATE + 1)
          QUERY_IS_CACHED equ (QUERY_USES_NETWORK + 1)
          QUERY_IS_INSTALLEDENTRY equ (QUERY_IS_CACHED + 1)
          QUERY_IS_CACHED_OR_MAPPED equ (QUERY_IS_INSTALLEDENTRY + 1)
          QUERY_USES_CACHE equ (QUERY_IS_CACHED_OR_MAPPED + 1)
          QUERY_IS_SECURE equ (QUERY_USES_CACHE + 1)
          QUERY_IS_SAFE equ (QUERY_IS_SECURE + 1)
          QUERY_USES_HISTORYFOLDER equ (QUERY_IS_SAFE + 1)
          QUERY_IS_CACHED_AND_USABLE_OFFLINE equ (QUERY_USES_HISTORYFOLDER + 1)
          _tagQUERYOPTION typedef QUERYOPTION

          externdef IID_IInternetProtocolInfo:IID
          ;[...]
          COM_INTERFACE_BEG IInternetProtocolInfo, IUnknown, <79eac9ec-baf9-11ce-8c82-00aa004ba90b>
            COM_MTD_STD ParseUrl, LPCWSTR, PARSEACTION, DWORD, LPWSTR, DWORD, ptr DWORD, DWORD
            COM_MTD_STD CombineUrl, LPCWSTR, LPCWSTR, DWORD, LPWSTR, DWORD, ptr DWORD, DWORD
            COM_MTD_STD CompareUrl, LPCWSTR, LPCWSTR, DWORD
            COM_MTD_STD QueryInfo, LPCWSTR, QUERYOPTION, DWORD, LPVOID, DWORD, ptr DWORD, DWORD
          COM_INTERFACE_END
        endif
        ifndef URLMON_STRICT
          PARSE_ENCODE equ <PARSE_ENCODE_IS_UNESCAPE>
          PARSE_DECODE equ <PARSE_DECODE_IS_ESCAPE>
        endif
      endif
      IOInet equ <IInternet>
      IOInetBindInfo equ <IInternetBindInfo>
      IOInetBindInfoEx equ <IInternetBindInfoEx>
      IOInetProtocolRoot equ <IInternetProtocolRoot>
      IOInetProtocol equ <IInternetProtocol>
      if (_WIN32_IE ge _WIN32_IE_IE70)
        IOInetProtocolEx equ <IInternetProtocolEx>
      endif
      IOInetProtocolSink equ <IInternetProtocolSink>
      IOInetProtocolInfo equ <IInternetProtocolInfo>
      IOInetSession equ <IInternetSession>
      IOInetPriority equ <IInternetPriority>
      IOInetThreadSwitch equ <IInternetThreadSwitch>
      IOInetProtocolSinkStackable equ <IInternetProtocolSinkStackable>
      LPOINET equ <LPIINTERNET>
      LPOINETPROTOCOLINFO equ <LPIINTERNETPROTOCOLINFO>
      LPOINETBINDINFO equ <LPIINTERNETBINDINFO>
      LPOINETPROTOCOLROOT equ <LPIINTERNETPROTOCOLROOT>
      LPOINETPROTOCOL equ <LPIINTERNETPROTOCOL>
      if (_WIN32_IE ge _WIN32_IE_IE70)
        LPOINETPROTOCOLEX equ <LPIINTERNETPROTOCOLEX>
      endif
      LPOINETPROTOCOLSINK equ <LPIINTERNETPROTOCOLSINK>
      LPOINETSESSION equ <LPIINTERNETSESSION>
      LPOINETTHREADSWITCH equ <LPIINTERNETTHREADSWITCH>
      LPOINETPRIORITY equ <LPIINTERNETPRIORITY>
      ifndef LPOINETPROTOCOLINFO
      LPOINETPROTOCOLINFO equ <LPIINTERNETPROTOCOLINFO>
      endif
      LPOINETPROTOCOLSINKSTACKABLE equ <LPIINTERNETPROTOCOLSINKSTACKABLE>
      IID_IOInet equ <IID_IInternet>
      IID_IOInetBindInfo equ <IID_IInternetBindInfo>
      IID_IOInetBindInfoEx equ <IID_IInternetBindInfoEx>
      IID_IOInetProtocolRoot equ <IID_IInternetProtocolRoot>
      IID_IOInetProtocol equ <IID_IInternetProtocol>
      if (_WIN32_IE ge _WIN32_IE_IE70)
        IID_IOInetProtocolEx equ <IID_IInternetProtocolEx>
      endif
      IID_IOInetProtocolSink equ <IID_IInternetProtocolSink>
      IID_IOInetProtocolInfo equ <IID_IInternetProtocolInfo>
      IID_IOInetSession equ <IID_IInternetSession>
      IID_IOInetPriority equ <IID_IInternetPriority>
      IID_IOInetThreadSwitch equ <IID_IInternetThreadSwitch>
      IID_IOInetProtocolSinkStackable equ <IID_IInternetProtocolSinkStackable>
      @DefProto DllImport, CoInternetParseUrl, WIN_STD_CALL_CONV,, <:LPCWSTR, :PARSEACTION, :DWORD, :LPWSTR, :DWORD, :ptr DWORD, :DWORD>, 28
      if (_WIN32_IE ge _WIN32_IE_IE70)
        @DefProto DllImport, CoInternetParseIUri, WIN_STD_CALL_CONV,, <:ptr IUri, :PARSEACTION, :DWORD, :LPWSTR, :DWORD, :ptr DWORD, :DWORD_PTR>, 28
      endif
      @DefProto DllImport, CoInternetCombineUrl, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :DWORD, :LPWSTR, :DWORD, :ptr DWORD, :DWORD>, 28
      if (_WIN32_IE ge _WIN32_IE_IE70)
        @DefProto DllImport, CoInternetCombineUrlEx, WIN_STD_CALL_CONV,, <:ptr IUri, :LPCWSTR, :DWORD, :ptr ptr IUri, :DWORD_PTR>, 20
        @DefProto DllImport, CoInternetCombineIUri, WIN_STD_CALL_CONV,, <:ptr IUri, :ptr IUri, :DWORD, :ptr ptr IUri, :DWORD_PTR>, 20
      endif
      @DefProto DllImport, CoInternetCompareUrl, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :DWORD>, 12
      @DefProto DllImport, CoInternetGetProtocolFlags, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr DWORD, :DWORD>, 12
      @DefProto DllImport, CoInternetQueryInfo, WIN_STD_CALL_CONV,, <:LPCWSTR, :QUERYOPTION, :DWORD, :LPVOID, :DWORD, :ptr DWORD, :DWORD>, 28
      @DefProto DllImport, CoInternetGetSession, WIN_STD_CALL_CONV,, <:DWORD, :ptr ptr IInternetSession, :DWORD>, 12
      @DefProto DllImport, CoInternetGetSecurityUrl, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr LPWSTR, :PSUACTION, :DWORD>, 16
      @DefProto DllImport, AsyncInstallDistributionUnit, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :LPCWSTR, :DWORD, :DWORD, :LPCWSTR, :ptr IBindCtx, :LPVOID, :DWORD>, 36
      if (_WIN32_IE ge _WIN32_IE_IE70)
        @DefProto DllImport, CoInternetGetSecurityUrlEx, WIN_STD_CALL_CONV,, <:ptr IUri, :ptr ptr IUri, :PSUACTION, :DWORD_PTR>, 16
      endif
      if (_WIN32_IE ge _WIN32_IE_IE60SP2)
        ifndef _INTERNETFEATURELIST_DEFINED
          _INTERNETFEATURELIST_DEFINED equ <>
          INTERNETFEATURELIST typedef SDWORD
          FEATURE_OBJECT_CACHING equ 0
          FEATURE_ZONE_ELEVATION equ (FEATURE_OBJECT_CACHING + 1)
          FEATURE_MIME_HANDLING equ (FEATURE_ZONE_ELEVATION + 1)
          FEATURE_MIME_SNIFFING equ (FEATURE_MIME_HANDLING + 1)
          FEATURE_WINDOW_RESTRICTIONS equ (FEATURE_MIME_SNIFFING + 1)
          FEATURE_WEBOC_POPUPMANAGEMENT equ (FEATURE_WINDOW_RESTRICTIONS + 1)
          FEATURE_BEHAVIORS equ (FEATURE_WEBOC_POPUPMANAGEMENT + 1)
          FEATURE_DISABLE_MK_PROTOCOL equ (FEATURE_BEHAVIORS + 1)
          FEATURE_LOCALMACHINE_LOCKDOWN equ (FEATURE_DISABLE_MK_PROTOCOL + 1)
          FEATURE_SECURITYBAND equ (FEATURE_LOCALMACHINE_LOCKDOWN + 1)
          FEATURE_RESTRICT_ACTIVEXINSTALL equ (FEATURE_SECURITYBAND + 1)
          FEATURE_VALIDATE_NAVIGATE_URL equ (FEATURE_RESTRICT_ACTIVEXINSTALL + 1)
          FEATURE_RESTRICT_FILEDOWNLOAD equ (FEATURE_VALIDATE_NAVIGATE_URL + 1)
          FEATURE_ADDON_MANAGEMENT equ (FEATURE_RESTRICT_FILEDOWNLOAD + 1)
          FEATURE_PROTOCOL_LOCKDOWN equ (FEATURE_ADDON_MANAGEMENT + 1)
          FEATURE_HTTP_USERNAME_PASSWORD_DISABLE equ (FEATURE_PROTOCOL_LOCKDOWN + 1)
          FEATURE_SAFE_BINDTOOBJECT equ (FEATURE_HTTP_USERNAME_PASSWORD_DISABLE + 1)
          FEATURE_UNC_SAVEDFILECHECK equ (FEATURE_SAFE_BINDTOOBJECT + 1)
          FEATURE_GET_URL_DOM_FILEPATH_UNENCODED equ (FEATURE_UNC_SAVEDFILECHECK + 1)
          FEATURE_TABBED_BROWSING equ (FEATURE_GET_URL_DOM_FILEPATH_UNENCODED + 1)
          FEATURE_SSLUX equ (FEATURE_TABBED_BROWSING + 1)
          FEATURE_DISABLE_NAVIGATION_SOUNDS equ (FEATURE_SSLUX + 1)
          FEATURE_DISABLE_LEGACY_COMPRESSION equ (FEATURE_DISABLE_NAVIGATION_SOUNDS + 1)
          FEATURE_FORCE_ADDR_AND_STATUS equ (FEATURE_DISABLE_LEGACY_COMPRESSION + 1)
          FEATURE_XMLHTTP equ (FEATURE_FORCE_ADDR_AND_STATUS + 1)
          FEATURE_DISABLE_TELNET_PROTOCOL equ (FEATURE_XMLHTTP + 1)
          FEATURE_FEEDS equ (FEATURE_DISABLE_TELNET_PROTOCOL + 1)
          FEATURE_BLOCK_INPUT_PROMPTS equ (FEATURE_FEEDS + 1)
          FEATURE_ENTRY_COUNT equ (FEATURE_BLOCK_INPUT_PROMPTS + 1)
          _tagINTERNETFEATURELIST typedef INTERNETFEATURELIST

          SET_FEATURE_ON_THREAD equ 00000001h
          SET_FEATURE_ON_PROCESS equ 00000002h
          SET_FEATURE_IN_REGISTRY equ 00000004h
          SET_FEATURE_ON_THREAD_LOCALMACHINE equ 00000008h
          SET_FEATURE_ON_THREAD_INTRANET equ 00000010h
          SET_FEATURE_ON_THREAD_TRUSTED equ 00000020h
          SET_FEATURE_ON_THREAD_INTERNET equ 00000040h
          SET_FEATURE_ON_THREAD_RESTRICTED equ 00000080h
          GET_FEATURE_FROM_THREAD equ 00000001h
          GET_FEATURE_FROM_PROCESS equ 00000002h
          GET_FEATURE_FROM_REGISTRY equ 00000004h
          GET_FEATURE_FROM_THREAD_LOCALMACHINE equ 00000008h
          GET_FEATURE_FROM_THREAD_INTRANET equ 00000010h
          GET_FEATURE_FROM_THREAD_TRUSTED equ 00000020h
          GET_FEATURE_FROM_THREAD_INTERNET equ 00000040h
          GET_FEATURE_FROM_THREAD_RESTRICTED equ 00000080h
        endif
        @DefProto DllImport, CoInternetSetFeatureEnabled, WIN_STD_CALL_CONV,, <:INTERNETFEATURELIST, :DWORD, :BOOL>, 12
        @DefProto DllImport, CoInternetIsFeatureEnabled, WIN_STD_CALL_CONV,, <:INTERNETFEATURELIST, :DWORD>, 8
        @DefProto DllImport, CoInternetIsFeatureEnabledForUrl, WIN_STD_CALL_CONV,, <:INTERNETFEATURELIST, :DWORD, :LPCWSTR, :ptr IInternetSecurityManager>, 16
        @DefProto DllImport, CoInternetIsFeatureEnabledForIUri, WIN_STD_CALL_CONV,, <:INTERNETFEATURELIST, :DWORD, :ptr IUri, :ptr IInternetSecurityManagerEx2>, 16
        @DefProto DllImport, CoInternetIsFeatureZoneElevationEnabled, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPCWSTR, :ptr IInternetSecurityManager, :DWORD>, 16
      endif
      @DefProto DllImport, CopyStgMedium, WIN_STD_CALL_CONV,, <:ptr STGMEDIUM, :ptr STGMEDIUM>, 8
      @DefProto DllImport, CopyBindInfo, WIN_STD_CALL_CONV,, <:ptr BINDINFO, :ptr BINDINFO>, 8
      @DefProto DllImport, ReleaseBindInfo, WIN_STD_CALL_CONV,, <:ptr BINDINFO>, 4
      INET_E_USE_DEFAULT_PROTOCOLHANDLER equ _HRESULT_TYPEDEF_(800C0011h)
      INET_E_USE_DEFAULT_SETTING equ _HRESULT_TYPEDEF_(800C0012h)
      INET_E_DEFAULT_ACTION equ <INET_E_USE_DEFAULT_PROTOCOLHANDLER>
      INET_E_QUERYOPTION_UNKNOWN equ _HRESULT_TYPEDEF_(800C0013h)
      INET_E_REDIRECTING equ _HRESULT_TYPEDEF_(800C0014h)
      OInetParseUrl equ <CoInternetParseUrl>
      OInetCombineUrl equ <CoInternetCombineUrl>
      if (_WIN32_IE ge _WIN32_IE_IE70)
        OInetCombineUrlEx equ <CoInternetCombineUrlEx>
        OInetCombineIUri equ <CoInternetCombineIUri>
      endif
      OInetCompareUrl equ <CoInternetCompareUrl>
      OInetQueryInfo equ <CoInternetQueryInfo>
      OInetGetSession equ <CoInternetGetSession>
    endif
    PROTOCOLFLAG_NO_PICS_CHECK equ 00000001h
    @DefProto DllImport, IEGetUserPrivateNamespaceName, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, CoInternetCreateSecurityManager, WIN_STD_CALL_CONV,, <:ptr IServiceProvider, :ptr ptr IInternetSecurityManager, :DWORD>, 12
    @DefProto DllImport, CoInternetCreateZoneManager, WIN_STD_CALL_CONV,, <:ptr IServiceProvider, :ptr ptr IInternetZoneManager, :DWORD>, 12
    externdef CLSID_InternetSecurityManager:IID
    externdef CLSID_InternetZoneManager:IID
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      externdef CLSID_PersistentZoneIdentifier:IID
    endif
    SID_SInternetSecurityManager equ <IID_IInternetSecurityManager>
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      SID_SInternetSecurityManagerEx equ <IID_IInternetSecurityManagerEx>
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      SID_SInternetSecurityManagerEx2 equ <IID_IInternetSecurityManagerEx2>
    endif
    SID_SInternetHostSecurityManager equ <IID_IInternetHostSecurityManager>
    ifndef _LPINTERNETSECURITYMGRSITE_DEFINED
      _LPINTERNETSECURITYMGRSITE_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0037_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0037_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternetSecurityMgrSite_INTERFACE_DEFINED__
        __IInternetSecurityMgrSite_INTERFACE_DEFINED__ equ <>
        externdef IID_IInternetSecurityMgrSite:IID
        ;[...]
        COM_INTERFACE_BEG IInternetSecurityMgrSite, IUnknown, <79eac9ed-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD GetWindow, ptr HWND
          COM_MTD_STD EnableModeless, BOOL
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPINTERNETSECURITYMANANGER_DEFINED
      _LPINTERNETSECURITYMANANGER_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0038_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0038_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternetSecurityManager_INTERFACE_DEFINED__
        __IInternetSecurityManager_INTERFACE_DEFINED__ equ <>
        MUTZ_NOSAVEDFILECHECK equ 00000001h
        MUTZ_ISFILE equ 00000002h
        MUTZ_ACCEPT_WILDCARD_SCHEME equ 00000080h
        MUTZ_ENFORCERESTRICTED equ 00000100h
        MUTZ_RESERVED equ 00000200h
        MUTZ_REQUIRESAVEDFILECHECK equ 00000400h
        MUTZ_DONT_UNESCAPE equ 00000800h
        MUTZ_DONT_USE_CACHE equ 00001000h
        MUTZ_FORCE_INTRANET_FLAGS equ 00002000h
        MUTZ_IGNORE_ZONE_MAPPINGS equ 00004000h
        MAX_SIZE_SECURITY_ID equ 512
        PUAF typedef SDWORD
        PUAF_DEFAULT equ 0
        PUAF_NOUI equ 1h
        PUAF_ISFILE equ 2h
        PUAF_WARN_IF_DENIED equ 4h
        PUAF_FORCEUI_FOREGROUND equ 8h
        PUAF_CHECK_TIFS equ 10h
        PUAF_DONTCHECKBOXINDIALOG equ 20h
        PUAF_TRUSTED equ 40h
        PUAF_ACCEPT_WILDCARD_SCHEME equ 80h
        PUAF_ENFORCERESTRICTED equ 100h
        PUAF_NOSAVEDFILECHECK equ 200h
        PUAF_REQUIRESAVEDFILECHECK equ 400h
        PUAF_DONT_USE_CACHE equ 1000h
        PUAF_RESERVED1 equ 2000h
        PUAF_RESERVED2 equ 4000h
        PUAF_LMZ_UNLOCKED equ 10000h
        PUAF_LMZ_LOCKED equ 20000h
        PUAF_DEFAULTZONEPOL equ 40000h
        PUAF_NPL_USE_LOCKED_IF_RESTRICTED equ 80000h
        PUAF_NOUIIFLOCKED equ 100000h
        PUAF_DRAGPROTOCOLCHECK equ 200000h
        __MIDL_IInternetSecurityManager_0001 typedef PUAF

        PUAFOUT typedef SDWORD
        PUAFOUT_DEFAULT equ 0
        PUAFOUT_ISLOCKZONEPOLICY equ 1h
        __MIDL_IInternetSecurityManager_0002 typedef PUAFOUT

        SZM_FLAGS typedef SDWORD
        SZM_CREATE equ 0
        SZM_DELETE equ 1h
        __MIDL_IInternetSecurityManager_0003 typedef SZM_FLAGS

        externdef IID_IInternetSecurityManager:IID
        ;[...]
        COM_INTERFACE_BEG IInternetSecurityManager, IUnknown, <79eac9ee-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD SetSecuritySite, ptr IInternetSecurityMgrSite
          COM_MTD_STD GetSecuritySite, ptr ptr IInternetSecurityMgrSite
          COM_MTD_STD MapUrlToZone, LPCWSTR, ptr DWORD, DWORD
          COM_MTD_STD GetSecurityId, LPCWSTR, ptr BYTE, ptr DWORD, DWORD_PTR
          COM_MTD_STD ProcessUrlAction, LPCWSTR, DWORD, ptr BYTE, DWORD, ptr BYTE, DWORD, DWORD, DWORD
          COM_MTD_STD QueryCustomPolicy, LPCWSTR, REFGUID, ptr ptr BYTE, ptr DWORD, ptr BYTE, DWORD, DWORD
          COM_MTD_STD SetZoneMapping, DWORD, LPCWSTR, DWORD
          COM_MTD_STD GetZoneMappings, DWORD, ptr ptr IEnumString, DWORD
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      ifndef _LPINTERNETSECURITYMANANGEREX_DEFINED
        _LPINTERNETSECURITYMANANGEREX_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0039_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0039_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetSecurityManagerEx_INTERFACE_DEFINED__
          __IInternetSecurityManagerEx_INTERFACE_DEFINED__ equ <>
          externdef IID_IInternetSecurityManagerEx:IID
          ;[...]
          COM_INTERFACE_BEG IInternetSecurityManagerEx, IInternetSecurityManager, <F164EDF1-CC7C-4f0d-9A94-34222625C393>
            COM_MTD_STD ProcessUrlActionEx, LPCWSTR, DWORD, ptr BYTE, DWORD, ptr BYTE, DWORD, DWORD, DWORD, ptr DWORD
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      ifndef _LPINTERNETSECURITYMANANGEREx2_DEFINED
        _LPINTERNETSECURITYMANANGEREx2_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0040_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0040_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetSecurityManagerEx2_INTERFACE_DEFINED__
          __IInternetSecurityManagerEx2_INTERFACE_DEFINED__ equ <>
          externdef IID_IInternetSecurityManagerEx2:IID
          ;[...]
          COM_INTERFACE_BEG IInternetSecurityManagerEx2, IInternetSecurityManagerEx, <F1E50292-A795-4117-8E09-2B560A72AC60>
            COM_MTD_STD MapUrlToZoneEx2, ptr IUri, ptr DWORD, DWORD, ptr LPWSTR, ptr DWORD
            COM_MTD_STD ProcessUrlActionEx2, ptr IUri, DWORD, ptr BYTE, DWORD, ptr BYTE, DWORD, DWORD, DWORD_PTR, ptr DWORD
            COM_MTD_STD GetSecurityIdEx2, ptr IUri, ptr BYTE, ptr DWORD, DWORD_PTR
            COM_MTD_STD QueryCustomPolicyEx2, ptr IUri, REFGUID, ptr ptr BYTE, ptr DWORD, ptr BYTE, DWORD, DWORD_PTR
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      externdef __MIDL_itf_urlmon_0000_0041_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0041_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IZoneIdentifier_INTERFACE_DEFINED__
        __IZoneIdentifier_INTERFACE_DEFINED__ equ <>
        externdef IID_IZoneIdentifier:IID
        ;[...]
        COM_INTERFACE_BEG IZoneIdentifier, IUnknown, <cd45f185-1b21-48e2-967b-ead743a8914e>
          COM_MTD_STD GetId, ptr DWORD
          COM_MTD_STD SetId, DWORD
          COM_MTD_STD Remove
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_WIN10)
      externdef __MIDL_itf_urlmon_0000_0042_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0042_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IZoneIdentifier2_INTERFACE_DEFINED__
        __IZoneIdentifier2_INTERFACE_DEFINED__ equ <>
        externdef IID_IZoneIdentifier2:IID
        ;[...]
        COM_INTERFACE_BEG IZoneIdentifier2, IZoneIdentifier, <EB5E760C-09EF-45C0-B510-70830CE31E6A>
          COM_MTD_STD GetLastWriterPackageFamilyName, ptr LPWSTR
          COM_MTD_STD SetLastWriterPackageFamilyName, LPCWSTR
          COM_MTD_STD RemoveLastWriterPackageFamilyName
          COM_MTD_STD GetAppZoneId, ptr DWORD
          COM_MTD_STD SetAppZoneId, DWORD
          COM_MTD_STD RemoveAppZoneId
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPINTERNETHOSTSECURITYMANANGER_DEFINED
      _LPINTERNETHOSTSECURITYMANANGER_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0043_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0043_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternetHostSecurityManager_INTERFACE_DEFINED__
        __IInternetHostSecurityManager_INTERFACE_DEFINED__ equ <>
        externdef IID_IInternetHostSecurityManager:IID
        ;[...]
        COM_INTERFACE_BEG IInternetHostSecurityManager, IUnknown, <3af280b6-cb3f-11d0-891e-00c04fb6bfc4>
          COM_MTD_STD GetSecurityId, ptr BYTE, ptr DWORD, DWORD_PTR
          COM_MTD_STD ProcessUrlAction, DWORD, ptr BYTE, DWORD, ptr BYTE, DWORD, DWORD, DWORD
          COM_MTD_STD QueryCustomPolicy, REFGUID, ptr ptr BYTE, ptr DWORD, ptr BYTE, DWORD, DWORD
        COM_INTERFACE_END
      endif
    endif
    URLACTION_MIN equ 00001000h
    URLACTION_DOWNLOAD_MIN equ 00001000h
    URLACTION_DOWNLOAD_SIGNED_ACTIVEX equ 00001001h
    URLACTION_DOWNLOAD_UNSIGNED_ACTIVEX equ 00001004h
    URLACTION_DOWNLOAD_CURR_MAX equ 00001004h
    URLACTION_DOWNLOAD_MAX equ 000011FFh
    URLACTION_ACTIVEX_MIN equ 00001200h
    URLACTION_ACTIVEX_RUN equ 00001200h
    URLPOLICY_ACTIVEX_CHECK_LIST equ 00010000h
    URLACTION_ACTIVEX_OVERRIDE_OBJECT_SAFETY equ 00001201h
    URLACTION_ACTIVEX_OVERRIDE_DATA_SAFETY equ 00001202h
    URLACTION_ACTIVEX_OVERRIDE_SCRIPT_SAFETY equ 00001203h
    URLACTION_SCRIPT_OVERRIDE_SAFETY equ 00001401h
    URLACTION_ACTIVEX_CONFIRM_NOOBJECTSAFETY equ 00001204h
    URLACTION_ACTIVEX_TREATASUNTRUSTED equ 00001205h
    URLACTION_ACTIVEX_NO_WEBOC_SCRIPT equ 00001206h
    URLACTION_ACTIVEX_OVERRIDE_REPURPOSEDETECTION equ 00001207h
    URLACTION_ACTIVEX_OVERRIDE_OPTIN equ 00001208h
    URLACTION_ACTIVEX_SCRIPTLET_RUN equ 00001209h
    URLACTION_ACTIVEX_DYNSRC_VIDEO_AND_ANIMATION equ 0000120Ah
    URLACTION_ACTIVEX_OVERRIDE_DOMAINLIST equ 0000120Bh
    URLACTION_ACTIVEX_ALLOW_TDC equ 0000120Ch
    URLACTION_ACTIVEX_CURR_MAX equ 0000120Ch
    URLACTION_ACTIVEX_MAX equ 000013ffh
    URLACTION_SCRIPT_MIN equ 00001400h
    URLACTION_SCRIPT_RUN equ 00001400h
    URLACTION_SCRIPT_JAVA_USE equ 00001402h
    URLACTION_SCRIPT_SAFE_ACTIVEX equ 00001405h
    URLACTION_CROSS_DOMAIN_DATA equ 00001406h
    URLACTION_SCRIPT_PASTE equ 00001407h
    URLACTION_ALLOW_XDOMAIN_SUBFRAME_RESIZE equ 00001408h
    URLACTION_SCRIPT_XSSFILTER equ 00001409h
    URLACTION_SCRIPT_NAVIGATE equ 0000140Ah
    URLACTION_PLUGGABLE_PROTOCOL_XHR equ 0000140Bh
    URLACTION_ALLOW_VBSCRIPT_IE equ 0000140Ch
    URLACTION_ALLOW_JSCRIPT_IE equ 0000140Dh
    URLACTION_SCRIPT_CURR_MAX equ 0000140Dh
    URLACTION_SCRIPT_MAX equ 000015ffh
    URLACTION_HTML_MIN equ 00001600h
    URLACTION_HTML_SUBMIT_FORMS equ 00001601h
    URLACTION_HTML_SUBMIT_FORMS_FROM equ 00001602h
    URLACTION_HTML_SUBMIT_FORMS_TO equ 00001603h
    URLACTION_HTML_FONT_DOWNLOAD equ 00001604h
    URLACTION_HTML_JAVA_RUN equ 00001605h
    URLACTION_HTML_USERDATA_SAVE equ 00001606h
    URLACTION_HTML_SUBFRAME_NAVIGATE equ 00001607h
    URLACTION_HTML_META_REFRESH equ 00001608h
    URLACTION_HTML_MIXED_CONTENT equ 00001609h
    URLACTION_HTML_INCLUDE_FILE_PATH equ 0000160Ah
    URLACTION_HTML_ALLOW_INJECTED_DYNAMIC_HTML equ 0000160Bh
    URLACTION_HTML_REQUIRE_UTF8_DOCUMENT_CODEPAGE equ 0000160Ch
    URLACTION_HTML_ALLOW_CROSS_DOMAIN_CANVAS equ 0000160Dh
    URLACTION_HTML_ALLOW_WINDOW_CLOSE equ 0000160Eh
    URLACTION_HTML_ALLOW_CROSS_DOMAIN_WEBWORKER equ 0000160Fh
    URLACTION_HTML_ALLOW_CROSS_DOMAIN_TEXTTRACK equ 00001610h
    URLACTION_HTML_ALLOW_INDEXEDDB equ 00001611h
    URLACTION_HTML_MAX equ 000017ffh
    URLACTION_SHELL_MIN equ 00001800h
    URLACTION_SHELL_INSTALL_DTITEMS equ 00001800h
    URLACTION_SHELL_MOVE_OR_COPY equ 00001802h
    URLACTION_SHELL_FILE_DOWNLOAD equ 00001803h
    URLACTION_SHELL_VERB equ 00001804h
    URLACTION_SHELL_WEBVIEW_VERB equ 00001805h
    URLACTION_SHELL_SHELLEXECUTE equ 00001806h
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      URLACTION_SHELL_EXECUTE_HIGHRISK equ 00001806h
      URLACTION_SHELL_EXECUTE_MODRISK equ 00001807h
      URLACTION_SHELL_EXECUTE_LOWRISK equ 00001808h
      URLACTION_SHELL_POPUPMGR equ 00001809h
      URLACTION_SHELL_RTF_OBJECTS_LOAD equ 0000180Ah
      URLACTION_SHELL_ENHANCED_DRAGDROP_SECURITY equ 0000180Bh
      URLACTION_SHELL_EXTENSIONSECURITY equ 0000180Ch
      URLACTION_SHELL_SECURE_DRAGSOURCE equ 0000180Dh
    endif
    if (_WIN32_IE ge _WIN32_IE_WIN7)
      URLACTION_SHELL_REMOTEQUERY equ 0000180Eh
      URLACTION_SHELL_PREVIEW equ 0000180Fh
      URLACTION_SHELL_SHARE equ 00001810h
      URLACTION_SHELL_ALLOW_CROSS_SITE_SHARE equ 00001811h
    endif
    URLACTION_SHELL_TOCTOU_RISK equ 00001812h
    URLACTION_SHELL_CURR_MAX equ 00001812h
    URLACTION_SHELL_MAX equ 000019ffh
    URLACTION_NETWORK_MIN equ 00001A00h
    URLACTION_CREDENTIALS_USE equ 00001A00h
    URLPOLICY_CREDENTIALS_SILENT_LOGON_OK equ 00000000h
    URLPOLICY_CREDENTIALS_MUST_PROMPT_USER equ 00010000h
    URLPOLICY_CREDENTIALS_CONDITIONAL_PROMPT equ 00020000h
    URLPOLICY_CREDENTIALS_ANONYMOUS_ONLY equ 00030000h
    URLACTION_AUTHENTICATE_CLIENT equ 00001A01h
    URLPOLICY_AUTHENTICATE_CLEARTEXT_OK equ 00000000h
    URLPOLICY_AUTHENTICATE_CHALLENGE_RESPONSE equ 00010000h
    URLPOLICY_AUTHENTICATE_MUTUAL_ONLY equ 00030000h
    URLACTION_COOKIES equ 00001A02h
    URLACTION_COOKIES_SESSION equ 00001A03h
    URLACTION_CLIENT_CERT_PROMPT equ 00001A04h
    URLACTION_COOKIES_THIRD_PARTY equ 00001A05h
    URLACTION_COOKIES_SESSION_THIRD_PARTY equ 00001A06h
    URLACTION_COOKIES_ENABLED equ 00001A10h
    URLACTION_NETWORK_CURR_MAX equ 00001A10h
    URLACTION_NETWORK_MAX equ 00001Bffh
    URLACTION_JAVA_MIN equ 00001C00h
    URLACTION_JAVA_PERMISSIONS equ 00001C00h
    URLPOLICY_JAVA_PROHIBIT equ 00000000h
    URLPOLICY_JAVA_HIGH equ 00010000h
    URLPOLICY_JAVA_MEDIUM equ 00020000h
    URLPOLICY_JAVA_LOW equ 00030000h
    URLPOLICY_JAVA_CUSTOM equ 00800000h
    URLACTION_JAVA_CURR_MAX equ 00001C00h
    URLACTION_JAVA_MAX equ 00001Cffh
    URLACTION_INFODELIVERY_MIN equ 00001D00h
    URLACTION_INFODELIVERY_NO_ADDING_CHANNELS equ 00001D00h
    URLACTION_INFODELIVERY_NO_EDITING_CHANNELS equ 00001D01h
    URLACTION_INFODELIVERY_NO_REMOVING_CHANNELS equ 00001D02h
    URLACTION_INFODELIVERY_NO_ADDING_SUBSCRIPTIONS equ 00001D03h
    URLACTION_INFODELIVERY_NO_EDITING_SUBSCRIPTIONS equ 00001D04h
    URLACTION_INFODELIVERY_NO_REMOVING_SUBSCRIPTIONS equ 00001D05h
    URLACTION_INFODELIVERY_NO_CHANNEL_LOGGING equ 00001D06h
    URLACTION_INFODELIVERY_CURR_MAX equ 00001D06h
    URLACTION_INFODELIVERY_MAX equ 00001Dffh
    URLACTION_CHANNEL_SOFTDIST_MIN equ 00001E00h
    URLACTION_CHANNEL_SOFTDIST_PERMISSIONS equ 00001E05h
    URLPOLICY_CHANNEL_SOFTDIST_PROHIBIT equ 00010000h
    URLPOLICY_CHANNEL_SOFTDIST_PRECACHE equ 00020000h
    URLPOLICY_CHANNEL_SOFTDIST_AUTOINSTALL equ 00030000h
    URLACTION_CHANNEL_SOFTDIST_MAX equ 00001Effh
    if (_WIN32_IE ge _WIN32_IE_IE80)
      URLACTION_DOTNET_USERCONTROLS equ 00002005h
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      URLACTION_BEHAVIOR_MIN equ 00002000h
      URLACTION_BEHAVIOR_RUN equ 00002000h
      URLPOLICY_BEHAVIOR_CHECK_LIST equ 00010000h
      URLACTION_FEATURE_MIN equ 00002100h
      URLACTION_FEATURE_MIME_SNIFFING equ 00002100h
      URLACTION_FEATURE_ZONE_ELEVATION equ 00002101h
      URLACTION_FEATURE_WINDOW_RESTRICTIONS equ 00002102h
      URLACTION_FEATURE_SCRIPT_STATUS_BAR equ 00002103h
      URLACTION_FEATURE_FORCE_ADDR_AND_STATUS equ 00002104h
      URLACTION_FEATURE_BLOCK_INPUT_PROMPTS equ 00002105h
      URLACTION_FEATURE_DATA_BINDING equ 00002106h
      URLACTION_FEATURE_CROSSDOMAIN_FOCUS_CHANGE equ 00002107h
      URLACTION_AUTOMATIC_DOWNLOAD_UI_MIN equ 00002200h
      URLACTION_AUTOMATIC_DOWNLOAD_UI equ 00002200h
      URLACTION_AUTOMATIC_ACTIVEX_UI equ 00002201h
      URLACTION_ALLOW_RESTRICTEDPROTOCOLS equ 00002300h
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      URLACTION_ALLOW_APEVALUATION equ 00002301h
      URLACTION_ALLOW_XHR_EVALUATION equ 00002302h
      URLACTION_WINDOWS_BROWSER_APPLICATIONS equ 00002400h
      URLACTION_XPS_DOCUMENTS equ 00002401h
      URLACTION_LOOSE_XAML equ 00002402h
      URLACTION_LOWRIGHTS equ 00002500h
      URLACTION_WINFX_SETUP equ 00002600h
      URLACTION_INPRIVATE_BLOCKING equ 00002700h
    endif
    URLACTION_ALLOW_AUDIO_VIDEO equ 00002701h
    URLACTION_ALLOW_ACTIVEX_FILTERING equ 00002702h
    URLACTION_ALLOW_STRUCTURED_STORAGE_SNIFFING equ 00002703h
    URLACTION_ALLOW_AUDIO_VIDEO_PLUGINS equ 00002704h
    URLACTION_ALLOW_ZONE_ELEVATION_VIA_OPT_OUT equ 00002705h
    URLACTION_ALLOW_ZONE_ELEVATION_OPT_OUT_ADDITION equ 00002706h
    URLACTION_ALLOW_CROSSDOMAIN_DROP_WITHIN_WINDOW equ 00002708h
    URLACTION_ALLOW_CROSSDOMAIN_DROP_ACROSS_WINDOWS equ 00002709h
    URLACTION_ALLOW_CROSSDOMAIN_APPCACHE_MANIFEST equ 0000270Ah
    URLACTION_ALLOW_RENDER_LEGACY_DXTFILTERS equ 0000270Bh
    URLACTION_ALLOW_ANTIMALWARE_SCANNING_OF_ACTIVEX equ 0000270Ch
    URLACTION_ALLOW_CSS_EXPRESSIONS equ 0000270Dh
    URLPOLICY_ALLOW equ 00h
    URLPOLICY_QUERY equ 01h
    URLPOLICY_DISALLOW equ 03h
    URLPOLICY_NOTIFY_ON_ALLOW equ 10h
    URLPOLICY_NOTIFY_ON_DISALLOW equ 20h
    URLPOLICY_LOG_ON_ALLOW equ 40h
    URLPOLICY_LOG_ON_DISALLOW equ 80h
    URLPOLICY_MASK_PERMISSIONS equ 0fh
    GetUrlPolicyPermissions macro dw_
      exitm <(dw_ and URLPOLICY_MASK_PERMISSIONS)>
    endm
    SetUrlPolicyPermissions macro dw_, dw2
      .err <SetUrlPolicyPermissions: C code, not translated>
      exitm <0>
    endm
    URLPOLICY_DONTCHECKDLGBOX equ 100h
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      externdef GUID_CUSTOM_LOCALMACHINEZONEUNLOCKED:GUID
    endif
    ifndef _LPINTERNETZONEMANAGER_DEFINED
      _LPINTERNETZONEMANAGER_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0044_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0044_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInternetZoneManager_INTERFACE_DEFINED__
        __IInternetZoneManager_INTERFACE_DEFINED__ equ <>
        LPURLZONEMANAGER typedef ptr IInternetZoneManager
        URLZONE typedef SDWORD
        URLZONE_INVALID equ -1
        URLZONE_PREDEFINED_MIN equ 0
        URLZONE_LOCAL_MACHINE equ 0
        URLZONE_INTRANET equ (URLZONE_LOCAL_MACHINE + 1)
        URLZONE_TRUSTED equ (URLZONE_INTRANET + 1)
        URLZONE_INTERNET equ (URLZONE_TRUSTED + 1)
        URLZONE_UNTRUSTED equ (URLZONE_INTERNET + 1)
        URLZONE_PREDEFINED_MAX equ 999
        URLZONE_USER_MIN equ 1000
        URLZONE_USER_MAX equ 10000
        tagURLZONE typedef URLZONE

        URLZONE_ESC_FLAG equ 100h
        URLTEMPLATE typedef SDWORD
        URLTEMPLATE_CUSTOM equ 0
        URLTEMPLATE_PREDEFINED_MIN equ 10000h
        URLTEMPLATE_LOW equ 10000h
        URLTEMPLATE_MEDLOW equ 10500h
        URLTEMPLATE_MEDIUM equ 11000h
        URLTEMPLATE_MEDHIGH equ 11500h
        URLTEMPLATE_HIGH equ 12000h
        URLTEMPLATE_PREDEFINED_MAX equ 20000h
        tagURLTEMPLATE typedef URLTEMPLATE

        __MIDL_IInternetZoneManager_0001 typedef SDWORD
        MAX_ZONE_PATH equ 260
        MAX_ZONE_DESCRIPTION equ 200

        ZAFLAGS typedef SDWORD
        ZAFLAGS_CUSTOM_EDIT equ 1h
        ZAFLAGS_ADD_SITES equ 2h
        ZAFLAGS_REQUIRE_VERIFICATION equ 4h
        ZAFLAGS_INCLUDE_PROXY_OVERRIDE equ 8h
        ZAFLAGS_INCLUDE_INTRANET_SITES equ 10h
        ZAFLAGS_NO_UI equ 20h
        ZAFLAGS_SUPPORTS_VERIFICATION equ 40h
        ZAFLAGS_UNC_AS_INTRANET equ 80h
        ZAFLAGS_DETECT_INTRANET equ 100h
        ZAFLAGS_USE_LOCKED_ZONES equ 10000h
        ZAFLAGS_VERIFY_TEMPLATE_SETTINGS equ 20000h
        ZAFLAGS_NO_CACHE equ 40000h
        __MIDL_IInternetZoneManager_0002 typedef ZAFLAGS

        ZONEATTRIBUTES struct @Align
          cbSize ULONG ?
          szDisplayName WCHAR 260 dup (?)
          szDescription WCHAR 200 dup (?)
          szIconPath WCHAR 260 dup (?)
          dwTemplateMinLevel DWORD ?
          dwTemplateRecommended DWORD ?
          dwTemplateCurrentLevel DWORD ?
          dwFlags DWORD ?
        ZONEATTRIBUTES ends
        _ZONEATTRIBUTES typedef ZONEATTRIBUTES
        LPZONEATTRIBUTES typedef ptr ZONEATTRIBUTES
        URLZONEREG typedef SDWORD
        URLZONEREG_DEFAULT equ 0
        URLZONEREG_HKLM equ (URLZONEREG_DEFAULT + 1)
        URLZONEREG_HKCU equ (URLZONEREG_HKLM + 1)
        _URLZONEREG typedef URLZONEREG

        externdef IID_IInternetZoneManager:IID
        ;[...]
        COM_INTERFACE_BEG IInternetZoneManager, IUnknown, <79eac9ef-baf9-11ce-8c82-00aa004ba90b>
          COM_MTD_STD GetZoneAttributes, DWORD, ptr ZONEATTRIBUTES
          COM_MTD_STD SetZoneAttributes, DWORD, ptr ZONEATTRIBUTES
          COM_MTD_STD GetZoneCustomPolicy, DWORD, REFGUID, ptr ptr BYTE, ptr DWORD, URLZONEREG
          COM_MTD_STD SetZoneCustomPolicy, DWORD, REFGUID, ptr BYTE, DWORD, URLZONEREG
          COM_MTD_STD GetZoneActionPolicy, DWORD, DWORD, ptr BYTE, DWORD, URLZONEREG
          COM_MTD_STD SetZoneActionPolicy, DWORD, DWORD, ptr BYTE, DWORD, URLZONEREG
          COM_MTD_STD PromptAction, DWORD, HWND, LPCWSTR, LPCWSTR, DWORD
          COM_MTD_STD LogAction, DWORD, LPCWSTR, LPCWSTR, DWORD
          COM_MTD_STD CreateZoneEnumerator, ptr DWORD, ptr DWORD, DWORD
          COM_MTD_STD GetZoneAt, DWORD, DWORD, ptr DWORD
          COM_MTD_STD DestroyZoneEnumerator, DWORD
          COM_MTD_STD CopyTemplatePoliciesToZone, DWORD, DWORD, DWORD
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      ifndef _LPINTERNETZONEMANAGEREX_DEFINED
        _LPINTERNETZONEMANAGEREX_DEFINED equ <>
        externdef __MIDL_itf_urlmon_0000_0045_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0045_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetZoneManagerEx_INTERFACE_DEFINED__
          __IInternetZoneManagerEx_INTERFACE_DEFINED__ equ <>
          externdef IID_IInternetZoneManagerEx:IID
          ;[...]
          COM_INTERFACE_BEG IInternetZoneManagerEx, IInternetZoneManager, <A4C23339-8E06-431e-9BF4-7E711C085648>
            COM_MTD_STD GetZoneActionPolicyEx, DWORD, DWORD, ptr BYTE, DWORD, URLZONEREG, DWORD
            COM_MTD_STD SetZoneActionPolicyEx, DWORD, DWORD, ptr BYTE, DWORD, URLZONEREG, DWORD
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      ifndef _LPINTERNETZONEMANAGEREX2_DEFINED
        _LPINTERNETZONEMANAGEREX2_DEFINED equ <>
        SECURITY_IE_STATE_GREEN equ 00000000h
        SECURITY_IE_STATE_RED equ 00000001h
        externdef __MIDL_itf_urlmon_0000_0046_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_urlmon_0000_0046_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IInternetZoneManagerEx2_INTERFACE_DEFINED__
          __IInternetZoneManagerEx2_INTERFACE_DEFINED__ equ <>
          externdef IID_IInternetZoneManagerEx2:IID
          ;[...]
          COM_INTERFACE_BEG IInternetZoneManagerEx2, IInternetZoneManagerEx, <EDC17559-DD5D-4846-8EEF-8BECBA5A4ABF>
            COM_MTD_STD GetZoneAttributesEx, DWORD, ptr ZONEATTRIBUTES, DWORD
            COM_MTD_STD GetZoneSecurityState, DWORD, BOOL, LPDWORD, ptr BOOL
            COM_MTD_STD GetIESecurityState, BOOL, LPDWORD, ptr BOOL, BOOL
            COM_MTD_STD FixUnsecureSettings
          COM_INTERFACE_END
        endif
      endif
    endif
    externdef CLSID_SoftDistExt:IID
    ifndef _LPSOFTDISTEXT_DEFINED
      _LPSOFTDISTEXT_DEFINED equ <>
      SOFTDIST_FLAG_USAGE_EMAIL equ 00000001h
      SOFTDIST_FLAG_USAGE_PRECACHE equ 00000002h
      SOFTDIST_FLAG_USAGE_AUTOINSTALL equ 00000004h
      SOFTDIST_FLAG_DELETE_SUBSCRIPTION equ 00000008h
      SOFTDIST_ADSTATE_NONE equ 00000000h
      SOFTDIST_ADSTATE_AVAILABLE equ 00000001h
      SOFTDIST_ADSTATE_DOWNLOADED equ 00000002h
      SOFTDIST_ADSTATE_INSTALLED equ 00000003h
      CODEBASEHOLD struct @Align
        cbSize ULONG ?
        szDistUnit LPWSTR ?
        szCodeBase LPWSTR ?
        dwVersionMS DWORD ?
        dwVersionLS DWORD ?
        dwStyle DWORD ?
      CODEBASEHOLD ends
      _tagCODEBASEHOLD typedef CODEBASEHOLD
      LPCODEBASEHOLD typedef ptr CODEBASEHOLD
      SOFTDISTINFO struct @Align
        cbSize ULONG ?
        dwFlags DWORD ?
        dwAdState DWORD ?
        szTitle LPWSTR ?
        szAbstract LPWSTR ?
        szHREF LPWSTR ?
        dwInstalledVersionMS DWORD ?
        dwInstalledVersionLS DWORD ?
        dwUpdateVersionMS DWORD ?
        dwUpdateVersionLS DWORD ?
        dwAdvertisedVersionMS DWORD ?
        dwAdvertisedVersionLS DWORD ?
        dwReserved DWORD ?
      SOFTDISTINFO ends
      _tagSOFTDISTINFO typedef SOFTDISTINFO
      LPSOFTDISTINFO typedef ptr SOFTDISTINFO
      externdef __MIDL_itf_urlmon_0000_0047_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0047_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISoftDistExt_INTERFACE_DEFINED__
        __ISoftDistExt_INTERFACE_DEFINED__ equ <>
        externdef IID_ISoftDistExt:IID
        ;[...]
        COM_INTERFACE_BEG ISoftDistExt, IUnknown, <B15B8DC1-C7E1-11d0-8680-00AA00BDCB71>
          COM_MTD_STD ProcessSoftDist, LPCWSTR, ptr IXMLElement, LPSOFTDISTINFO
          COM_MTD_STD GetFirstCodeBase, ptr LPWSTR, LPDWORD
          COM_MTD_STD GetNextCodeBase, ptr LPWSTR, LPDWORD
          COM_MTD_STD AsyncInstallDistributionUnit, ptr IBindCtx, LPVOID, DWORD, LPCODEBASEHOLD
        COM_INTERFACE_END
      endif
      @DefProto DllImport, GetSoftwareUpdateInfo, WIN_STD_CALL_CONV,, <:LPCWSTR, :LPSOFTDISTINFO>, 8
      @DefProto DllImport, SetSoftwareUpdateAdvertisementState, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD, :DWORD, :DWORD>, 16
    endif
    ifndef _LPCATALOGFILEINFO_DEFINED
      _LPCATALOGFILEINFO_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICatalogFileInfo_INTERFACE_DEFINED__
        __ICatalogFileInfo_INTERFACE_DEFINED__ equ <>
        LPCATALOGFILEINFO typedef ptr ICatalogFileInfo
        externdef IID_ICatalogFileInfo:IID
        ;[...]
        COM_INTERFACE_BEG ICatalogFileInfo, IUnknown, <711C7600-6B48-11d1-B403-00AA00B92AF1>
          COM_MTD_STD GetCatalogFile, ptr LPSTR
          COM_MTD_STD GetJavaTrust, ptr ptr
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPDATAFILTER_DEFINED
      _LPDATAFILTER_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0049_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0049_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDataFilter_INTERFACE_DEFINED__
        __IDataFilter_INTERFACE_DEFINED__ equ <>
        LPDATAFILTER typedef ptr IDataFilter
        externdef IID_IDataFilter:IID
        ;[...]
        COM_INTERFACE_BEG IDataFilter, IUnknown, <69d14c80-c18e-11d0-a9ce-006097942311>
          COM_MTD_STD DoEncode, DWORD, LONG, ptr BYTE, LONG, ptr BYTE, LONG, ptr LONG, ptr LONG, DWORD
          COM_MTD_STD DoDecode, DWORD, LONG, ptr BYTE, LONG, ptr BYTE, LONG, ptr LONG, ptr LONG, DWORD
          COM_MTD_STD SetEncodingLevel, DWORD
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPENCODINGFILTERFACTORY_DEFINED
      _LPENCODINGFILTERFACTORY_DEFINED equ <>
      PROTOCOLFILTERDATA struct @Align
        cbSize DWORD ?
        pProtocolSink POINTER ?
        pProtocol POINTER ?
        pUnk POINTER ?
        dwFilterFlags DWORD ?
      PROTOCOLFILTERDATA ends
      _tagPROTOCOLFILTERDATA typedef PROTOCOLFILTERDATA
      externdef __MIDL_itf_urlmon_0000_0050_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0050_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEncodingFilterFactory_INTERFACE_DEFINED__
        __IEncodingFilterFactory_INTERFACE_DEFINED__ equ <>
        LPENCODINGFILTERFACTORY typedef ptr IEncodingFilterFactory
        DATAINFO struct @Align
          ulTotalSize ULONG ?
          ulavrPacketSize ULONG ?
          ulConnectSpeed ULONG ?
          ulProcessorSpeed ULONG ?
        DATAINFO ends
        _tagDATAINFO typedef DATAINFO
        externdef IID_IEncodingFilterFactory:IID
        ;[...]
        COM_INTERFACE_BEG IEncodingFilterFactory, IUnknown, <70bdde00-c18e-11d0-a9ce-006097942311>
          COM_MTD_STD FindBestFilter, LPCWSTR, LPCWSTR, DATAINFO, ptr ptr IDataFilter
          COM_MTD_STD GetDefaultFilter, LPCWSTR, LPCWSTR, ptr ptr IDataFilter
        COM_INTERFACE_END
      endif
    endif
    ifndef _HITLOGGING_DEFINED
      _HITLOGGING_DEFINED equ <>
      IsLoggingEnabledA proto WIN_STD_CALL_CONV :LPCSTR
      IsLoggingEnabledW proto WIN_STD_CALL_CONV :LPCWSTR
      ifdef UNICODE
        IsLoggingEnabled equ <IsLoggingEnabledW>
      else
        ifndef IsLoggingEnabled
        IsLoggingEnabled equ <IsLoggingEnabledA>
        endif
      endif
      HIT_LOGGING_INFO struct @Align
        dwStructSize DWORD ?
        lpszLoggedUrlName LPSTR ?
        StartTime SYSTEMTIME <>
        EndTime SYSTEMTIME <>
        lpszExtendedInfo LPSTR ?
      HIT_LOGGING_INFO ends
      _tagHIT_LOGGING_INFO typedef HIT_LOGGING_INFO
      LPHIT_LOGGING_INFO typedef ptr HIT_LOGGING_INFO
      WriteHitLogging proto WIN_STD_CALL_CONV :LPHIT_LOGGING_INFO
      CONFIRMSAFETYACTION_LOADOBJECT equ 00000001h
      CONFIRMSAFETY struct @Align
        clsid CLSID <>
        pUnk POINTER ?
        dwFlags DWORD ?
      CONFIRMSAFETY ends
      externdef GUID_CUSTOM_CONFIRMOBJECTSAFETY:GUID
    endif
    ifndef _LPIWRAPPEDPROTOCOL_DEFINED
      _LPIWRAPPEDPROTOCOL_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0051_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0051_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IWrappedProtocol_INTERFACE_DEFINED__
        __IWrappedProtocol_INTERFACE_DEFINED__ equ <>
        LPIWRAPPEDPROTOCOL typedef ptr IWrappedProtocol
        externdef IID_IWrappedProtocol:IID
        ;[...]
        COM_INTERFACE_BEG IWrappedProtocol, IUnknown, <53c84785-8425-4dc5-971b-e58d9c19f9b6>
          COM_MTD_STD GetWrapperCode, ptr LONG, DWORD_PTR
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPGETBINDHANDLE_DEFINED
      _LPGETBINDHANDLE_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0052_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0052_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IGetBindHandle_INTERFACE_DEFINED__
        __IGetBindHandle_INTERFACE_DEFINED__ equ <>
        LPGETBINDHANDLE typedef ptr IGetBindHandle
        BINDHANDLETYPES typedef SDWORD
        BINDHANDLETYPES_APPCACHE equ 0
        BINDHANDLETYPES_DEPENDENCY equ 1h
        BINDHANDLETYPES_COUNT equ (BINDHANDLETYPES_DEPENDENCY + 1)
        __MIDL_IGetBindHandle_0001 typedef BINDHANDLETYPES

        externdef IID_IGetBindHandle:IID
        ;[...]
        COM_INTERFACE_BEG IGetBindHandle, IUnknown, <AF0FF408-129D-4b20-91F0-02BD23D88352>
          COM_MTD_STD GetBindHandle, BINDHANDLETYPES, ptr HANDLE
        COM_INTERFACE_END
      endif
    endif
    ifndef _XHRPLUGGABLEPROTOCOL_DEFINED
      _XHRPLUGGABLEPROTOCOL_DEFINED equ <>
      PROTOCOL_ARGUMENT struct @Align
        szMethod LPCWSTR ?
        szTargetUrl LPCWSTR ?
      PROTOCOL_ARGUMENT ends
      _tagPROTOCOL_ARGUMENT typedef PROTOCOL_ARGUMENT
      LPPROTOCOL_ARGUMENT typedef ptr PROTOCOL_ARGUMENT
    endif
    ifndef _LPBINDCALLBACKREDIRECT_DEFINED
      _LPBINDCALLBACKREDIRECT_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0053_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0053_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindCallbackRedirect_INTERFACE_DEFINED__
        __IBindCallbackRedirect_INTERFACE_DEFINED__ equ <>
        LPBINDCALLBACKREDIRECT typedef ptr IBindCallbackRedirect
        externdef IID_IBindCallbackRedirect:IID
        ;[...]
        COM_INTERFACE_BEG IBindCallbackRedirect, IUnknown, <11C81BC2-121E-4ed5-B9C4-B430BD54F2C0>
          COM_MTD_STD Redirect, LPCWSTR, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPIBINDHTTPSECURITY_DEFINED
      _LPIBINDHTTPSECURITY_DEFINED equ <>
      externdef __MIDL_itf_urlmon_0000_0054_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_urlmon_0000_0054_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBindHttpSecurity_INTERFACE_DEFINED__
        __IBindHttpSecurity_INTERFACE_DEFINED__ equ <>
        externdef IID_IBindHttpSecurity:IID
        ;[...]
        COM_INTERFACE_BEG IBindHttpSecurity, IUnknown, <a9eda967-f50e-4a33-b358-206f6ef3086d>
          COM_MTD_STD GetIgnoreCertMask, ptr DWORD
        COM_INTERFACE_END
      endif
    endif
  endif
  externdef __MIDL_itf_urlmon_0000_0055_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_urlmon_0000_0055_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce IBinding_GetBindResult_Proxy, <WIN_STD_CALL_CONV :ptr IBinding, :ptr CLSID, :ptr DWORD, :ptr LPOLESTR, :ptr DWORD>
  @ProtoOnce IBinding_GetBindResult_Stub, <WIN_STD_CALL_CONV :ptr IBinding, :ptr CLSID, :ptr DWORD, :ptr LPOLESTR, :DWORD>
  @ProtoOnce IBindStatusCallback_GetBindInfo_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :ptr DWORD, :ptr BINDINFO>
  @ProtoOnce IBindStatusCallback_GetBindInfo_Stub, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :ptr DWORD, :ptr RemBINDINFO, :ptr RemSTGMEDIUM>
  @ProtoOnce IBindStatusCallback_OnDataAvailable_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :DWORD, :DWORD, :ptr FORMATETC, :ptr STGMEDIUM>
  @ProtoOnce IBindStatusCallback_OnDataAvailable_Stub, <WIN_STD_CALL_CONV :ptr IBindStatusCallback, :DWORD, :DWORD, :ptr RemFORMATETC, :ptr RemSTGMEDIUM>
  @ProtoOnce IBindStatusCallbackEx_GetBindInfoEx_Proxy, <WIN_STD_CALL_CONV :ptr IBindStatusCallbackEx, :ptr DWORD, :ptr BINDINFO, :ptr DWORD, :ptr DWORD>
  @ProtoOnce IBindStatusCallbackEx_GetBindInfoEx_Stub, <WIN_STD_CALL_CONV :ptr IBindStatusCallbackEx, :ptr DWORD, :ptr RemBINDINFO, :ptr RemSTGMEDIUM, :ptr DWORD, :ptr DWORD>
  @ProtoOnce IWinInetInfo_QueryOption_Proxy, <WIN_STD_CALL_CONV :ptr IWinInetInfo, :DWORD, :LPVOID, :ptr DWORD>
  @ProtoOnce IWinInetInfo_QueryOption_Stub, <WIN_STD_CALL_CONV :ptr IWinInetInfo, :DWORD, :ptr BYTE, :ptr DWORD>
  @ProtoOnce IWinInetHttpInfo_QueryInfo_Proxy, <WIN_STD_CALL_CONV :ptr IWinInetHttpInfo, :DWORD, :LPVOID, :ptr DWORD, :ptr DWORD, :ptr DWORD>
  @ProtoOnce IWinInetHttpInfo_QueryInfo_Stub, <WIN_STD_CALL_CONV :ptr IWinInetHttpInfo, :DWORD, :ptr BYTE, :ptr DWORD, :ptr DWORD, :ptr DWORD>
  @ProtoOnce IBindHost_MonikerBindToStorage_Proxy, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr>
  @ProtoOnce IBindHost_MonikerBindToStorage_Stub, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr IUnknown>
  @ProtoOnce IBindHost_MonikerBindToObject_Proxy, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr>
  @ProtoOnce IBindHost_MonikerBindToObject_Stub, <WIN_STD_CALL_CONV :ptr IBindHost, :ptr IMoniker, :ptr IBindCtx, :ptr IBindStatusCallback, :REFIID, :ptr ptr IUnknown>
  ;[...]
endif
