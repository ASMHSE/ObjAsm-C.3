;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\propidl.h
;             Created on (UTC) 11/09/2021 17:33:08
;             Last modified on (UTC) 11/09/2021 17:33:08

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
ifndef __propidl_h__
  __propidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IPropertyStorage_FWD_DEFINED__
    ifndef __IPropertyStorage_FWD_DEFINED__
    __IPropertyStorage_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IPropertySetStorage_FWD_DEFINED__
    ifndef __IPropertySetStorage_FWD_DEFINED__
    __IPropertySetStorage_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumSTATPROPSTG_FWD_DEFINED__
    ifndef __IEnumSTATPROPSTG_FWD_DEFINED__
    __IEnumSTATPROPSTG_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IEnumSTATPROPSETSTG_FWD_DEFINED__
    ifndef __IEnumSTATPROPSETSTG_FWD_DEFINED__
    __IEnumSTATPROPSETSTG_FWD_DEFINED__ equ <>
    endif
  endif
  include objidl.inc
  include oaidl.inc
  ;[...]
  include winapifamily.inc
  ifndef _PROPIDLBASE_
    if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
      VERSIONEDSTREAM struct @Align
        guidVersion GUID <>
        pStream POINTER ?
      VERSIONEDSTREAM ends
      tagVersionedStream typedef VERSIONEDSTREAM
      LPVERSIONEDSTREAM typedef ptr VERSIONEDSTREAM
      ifndef PROPSETFLAG_DEFAULT
      PROPSETFLAG_DEFAULT equ (0)
      endif
      ifndef PROPSETFLAG_NONSIMPLE
      PROPSETFLAG_NONSIMPLE equ (1)
      endif
      ifndef PROPSETFLAG_ANSI
      PROPSETFLAG_ANSI equ (2)
      endif
      ifndef PROPSETFLAG_UNBUFFERED
      PROPSETFLAG_UNBUFFERED equ (4)
      endif
      ifndef PROPSETFLAG_CASE_SENSITIVE
      PROPSETFLAG_CASE_SENSITIVE equ (8)
      endif
      ifndef PROPSET_BEHAVIOR_CASE_SENSITIVE
      PROPSET_BEHAVIOR_CASE_SENSITIVE equ (1)
      endif
      ;[...]
      PROPVARIANT typedef tagPROPVARIANT
      CAC struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAC ends
      tagCAC typedef CAC
      CAUB struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAUB ends
      tagCAUB typedef CAUB
      CAI struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAI ends
      tagCAI typedef CAI
      CAUI struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAUI ends
      tagCAUI typedef CAUI
      CAL struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAL ends
      tagCAL typedef CAL
      CAUL struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAUL ends
      tagCAUL typedef CAUL
      CAFLT struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAFLT ends
      tagCAFLT typedef CAFLT
      CADBL struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CADBL ends
      tagCADBL typedef CADBL
      CACY struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CACY ends
      tagCACY typedef CACY
      CADATE struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CADATE ends
      tagCADATE typedef CADATE
      CABSTR struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CABSTR ends
      tagCABSTR typedef CABSTR
      CABSTRBLOB struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CABSTRBLOB ends
      tagCABSTRBLOB typedef CABSTRBLOB
      CABOOL struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CABOOL ends
      tagCABOOL typedef CABOOL
      CASCODE struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CASCODE ends
      tagCASCODE typedef CASCODE
      CAPROPVARIANT struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAPROPVARIANT ends
      tagCAPROPVARIANT typedef CAPROPVARIANT
      CAH struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAH ends
      tagCAH typedef CAH
      CAUH struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAUH ends
      tagCAUH typedef CAUH
      CALPSTR struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CALPSTR ends
      tagCALPSTR typedef CALPSTR
      CALPWSTR struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CALPWSTR ends
      tagCALPWSTR typedef CALPWSTR
      CAFILETIME struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CAFILETIME ends
      tagCAFILETIME typedef CAFILETIME
      CACLIPDATA struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CACLIPDATA ends
      tagCACLIPDATA typedef CACLIPDATA
      CACLSID struct @Align
        cElems ULONG ?
        pElems POINTER ?
      CACLSID ends
      tagCACLSID typedef CACLSID
      PROPVAR_PAD1 typedef WORD
      PROPVAR_PAD2 typedef WORD
      PROPVAR_PAD3 typedef WORD
      ifndef tag_inner_PROPVARIANT
      tag_inner_PROPVARIANT equ <>
      endif
      if  not Defined(_MSC_EXTENSIONS)
      else
        tagPROPVARIANT struct @Align
          union
            struct
              vt VARTYPE ?
              wReserved1 PROPVAR_PAD1 ?
              wReserved2 PROPVAR_PAD2 ?
              wReserved3 PROPVAR_PAD3 ?
              union
                cVal CHAR ?
                bVal UCHAR ?
                iVal SHORT_ ?
                uiVal USHORT ?
                lVal LONG ?
                ulVal ULONG ?
                intVal INT_ ?
                uintVal UINT ?
                hVal LARGE_INTEGER <>
                uhVal ULARGE_INTEGER <>
                fltVal FLOAT ?
                dblVal DOUBLE ?
                boolVal VARIANT_BOOL ?
                __OBSOLETE__VARIANT_BOOL VARIANT_BOOL ?
                scode SCODE ?
                cyVal CY <>
                date DATE ?
                filetime FILETIME <>
                puuid POINTER ?
                pclipdata POINTER ?
                bstrVal BSTR ?
                bstrblobVal BSTRBLOB <>
                blob BLOB <>
                pszVal LPSTR ?
                pwszVal LPWSTR ?
                punkVal POINTER ?
                pdispVal POINTER ?
                pStream POINTER ?
                pStorage POINTER ?
                pVersionedStream LPVERSIONEDSTREAM ?
                parray LPSAFEARRAY ?
                cac CAC <>
                caub CAUB <>
                cai CAI <>
                caui CAUI <>
                cal CAL <>
                caul CAUL <>
                cah CAH <>
                cauh CAUH <>
                caflt CAFLT <>
                cadbl CADBL <>
                cabool CABOOL <>
                cascode CASCODE <>
                cacy CACY <>
                cadate CADATE <>
                cafiletime CAFILETIME <>
                cauuid CACLSID <>
                caclipdata CACLIPDATA <>
                cabstr CABSTR <>
                cabstrblob CABSTRBLOB <>
                calpstr CALPSTR <>
                calpwstr CALPWSTR <>
                capropvar CAPROPVARIANT <>
                pcVal POINTER ?
                pbVal POINTER ?
                piVal POINTER ?
                puiVal POINTER ?
                plVal POINTER ?
                pulVal POINTER ?
                pintVal POINTER ?
                puintVal POINTER ?
                pfltVal POINTER ?
                pdblVal POINTER ?
                pboolVal POINTER ?
                pdecVal POINTER ?
                pscode POINTER ?
                pcyVal POINTER ?
                pdate POINTER ?
                pbstrVal POINTER ?
                ppunkVal POINTER ?
                ppdispVal POINTER ?
                pparray POINTER ?
                pvarVal POINTER ?
              ends
            ends
            decVal DECIMAL <>
          ends
        tagPROPVARIANT ends
        PROPVARIANT typedef tagPROPVARIANT
      endif
      ;[...]
      LPPROPVARIANT typedef ptr tagPROPVARIANT
      ifndef _REFPROPVARIANT_DEFINED
        ifndef _REFPROPVARIANT_DEFINED
        _REFPROPVARIANT_DEFINED equ <>
        endif
        ;[...]
        REFPROPVARIANT typedef ptr PROPVARIANT
      endif
      ifndef PID_DICTIONARY
      PID_DICTIONARY equ (0)
      endif
      ifndef PID_CODEPAGE
      PID_CODEPAGE equ (1h)
      endif
      ifndef PID_FIRST_USABLE
      PID_FIRST_USABLE equ (2h)
      endif
      ifndef PID_FIRST_NAME_DEFAULT
      PID_FIRST_NAME_DEFAULT equ (0fffh)
      endif
      ifndef PID_LOCALE
      PID_LOCALE equ (80000000h)
      endif
      ifndef PID_MODIFY_TIME
      PID_MODIFY_TIME equ (80000001h)
      endif
      ifndef PID_SECURITY
      PID_SECURITY equ (80000002h)
      endif
      ifndef PID_BEHAVIOR
      PID_BEHAVIOR equ (80000003h)
      endif
      ifndef PID_ILLEGAL
      PID_ILLEGAL equ (0ffffffffh)
      endif
      ifndef PID_MIN_READONLY
      PID_MIN_READONLY equ (80000000h)
      endif
      ifndef PID_MAX_READONLY
      PID_MAX_READONLY equ (0bfffffffh)
      endif
      ifndef PRSPEC_INVALID
      PRSPEC_INVALID equ (0ffffffffh)
      endif
      ifndef PRSPEC_LPWSTR
      PRSPEC_LPWSTR equ (0)
      endif
      ifndef PRSPEC_PROPID
      PRSPEC_PROPID equ (1)
      endif
      PROPSPEC struct @Align
        ulKind ULONG ?
        align TARGET_BITNESS/8
        union
          propid PROPID ?
          lpwstr LPOLESTR ?
        ends
      PROPSPEC ends
      tagPROPSPEC typedef PROPSPEC
      STATPROPSTG struct @Align
        lpwstrName LPOLESTR ?
        propid PROPID ?
        vt VARTYPE ?
      STATPROPSTG ends
      tagSTATPROPSTG typedef STATPROPSTG
      PROPSETHDR_OSVER_KIND macro dwOSVer
        exitm <HIWORD((dwOSVer))>
      endm
      PROPSETHDR_OSVER_MAJOR macro dwOSVer
        exitm <LOBYTE(LOWORD((dwOSVer)))>
      endm
      PROPSETHDR_OSVER_MINOR macro dwOSVer
        exitm <HIBYTE(LOWORD((dwOSVer)))>
      endm
      ifndef PROPSETHDR_OSVERSION_UNKNOWN
      PROPSETHDR_OSVERSION_UNKNOWN equ 0FFFFFFFFh
      endif
      STATPROPSETSTG struct @Align
        fmtid FMTID <>
        clsid CLSID <>
        grfFlags DWORD ?
        mtime FILETIME <>
        ctime FILETIME <>
        atime FILETIME <>
        dwOSVersion DWORD ?
      STATPROPSETSTG ends
      tagSTATPROPSETSTG typedef STATPROPSETSTG
      externdef __MIDL_itf_propidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_propidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IPropertyStorage_INTERFACE_DEFINED__
        ifndef __IPropertyStorage_INTERFACE_DEFINED__
        __IPropertyStorage_INTERFACE_DEFINED__ equ <>
        endif
        externdef IID_IPropertyStorage:IID
        ;[...]
        COM_INTERFACE_BEG IPropertyStorage, IUnknown, <00000138-0000-0000-C000-000000000046>
          COM_MTD_STD ReadMultiple, ULONG, ptr PROPSPEC, ptr PROPVARIANT
          COM_MTD_STD WriteMultiple, ULONG, ptr PROPSPEC, ptr PROPVARIANT, PROPID
          COM_MTD_STD DeleteMultiple, ULONG, ptr PROPSPEC
          COM_MTD_STD ReadPropertyNames, ULONG, ptr PROPID, ptr LPOLESTR
          COM_MTD_STD WritePropertyNames, ULONG, ptr PROPID, ptr LPOLESTR
          COM_MTD_STD DeletePropertyNames, ULONG, ptr PROPID
          COM_MTD_STD Commit, DWORD
          COM_MTD_STD Revert
          COM_MTD_STD Enum, ptr ptr IEnumSTATPROPSTG
          COM_MTD_STD SetTimes, ptr FILETIME, ptr FILETIME, ptr FILETIME
          COM_MTD_STD SetClass, REFCLSID
          COM_MTD_STD Stat, ptr STATPROPSETSTG
        COM_INTERFACE_END
      endif
      ifndef __IPropertySetStorage_INTERFACE_DEFINED__
        ifndef __IPropertySetStorage_INTERFACE_DEFINED__
        __IPropertySetStorage_INTERFACE_DEFINED__ equ <>
        endif
        LPPROPERTYSETSTORAGE typedef ptr IPropertySetStorage
        externdef IID_IPropertySetStorage:IID
        ;[...]
        COM_INTERFACE_BEG IPropertySetStorage, IUnknown, <0000013A-0000-0000-C000-000000000046>
          COM_MTD_STD Create, REFFMTID, ptr CLSID, DWORD, DWORD, ptr ptr IPropertyStorage
          COM_MTD_STD Open, REFFMTID, DWORD, ptr ptr IPropertyStorage
          COM_MTD_STD Delete, REFFMTID
          COM_MTD_STD Enum, ptr ptr IEnumSTATPROPSETSTG
        COM_INTERFACE_END
      endif
      ifndef __IEnumSTATPROPSTG_INTERFACE_DEFINED__
        ifndef __IEnumSTATPROPSTG_INTERFACE_DEFINED__
        __IEnumSTATPROPSTG_INTERFACE_DEFINED__ equ <>
        endif
        LPENUMSTATPROPSTG typedef ptr IEnumSTATPROPSTG
        externdef IID_IEnumSTATPROPSTG:IID
        ;[...]
        COM_INTERFACE_BEG IEnumSTATPROPSTG, IUnknown, <00000139-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr STATPROPSTG, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumSTATPROPSTG
        COM_INTERFACE_END
        @ProtoOnce IEnumSTATPROPSTG_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSTG, :ULONG, :ptr STATPROPSTG, :ptr ULONG>
        @ProtoOnce IEnumSTATPROPSTG_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      ifndef __IEnumSTATPROPSETSTG_INTERFACE_DEFINED__
        ifndef __IEnumSTATPROPSETSTG_INTERFACE_DEFINED__
        __IEnumSTATPROPSETSTG_INTERFACE_DEFINED__ equ <>
        endif
        LPENUMSTATPROPSETSTG typedef ptr IEnumSTATPROPSETSTG
        externdef IID_IEnumSTATPROPSETSTG:IID
        ;[...]
        COM_INTERFACE_BEG IEnumSTATPROPSETSTG, IUnknown, <0000013B-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr STATPROPSETSTG, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumSTATPROPSETSTG
        COM_INTERFACE_END
        @ProtoOnce IEnumSTATPROPSETSTG_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSETSTG, :ULONG, :ptr STATPROPSETSTG, :ptr ULONG>
        @ProtoOnce IEnumSTATPROPSETSTG_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      LPPROPERTYSTORAGE typedef ptr IPropertyStorage
    endif
    ifndef _PROPIDLBASE_
    _PROPIDLBASE_ equ <>
    endif
  endif
  include coml2api.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    PIDDI_THUMBNAIL equ 00000002h
    PIDSI_TITLE equ 00000002h
    PIDSI_SUBJECT equ 00000003h
    PIDSI_AUTHOR equ 00000004h
    PIDSI_KEYWORDS equ 00000005h
    PIDSI_COMMENTS equ 00000006h
    PIDSI_TEMPLATE equ 00000007h
    PIDSI_LASTAUTHOR equ 00000008h
    PIDSI_REVNUMBER equ 00000009h
    PIDSI_EDITTIME equ 0000000ah
    PIDSI_LASTPRINTED equ 0000000bh
    PIDSI_CREATE_DTM equ 0000000ch
    PIDSI_LASTSAVE_DTM equ 0000000dh
    PIDSI_PAGECOUNT equ 0000000eh
    PIDSI_WORDCOUNT equ 0000000fh
    PIDSI_CHARCOUNT equ 00000010h
    PIDSI_THUMBNAIL equ 00000011h
    PIDSI_APPNAME equ 00000012h
    PIDSI_DOC_SECURITY equ 00000013h
    PIDDSI_CATEGORY equ 00000002h
    PIDDSI_PRESFORMAT equ 00000003h
    PIDDSI_BYTECOUNT equ 00000004h
    PIDDSI_LINECOUNT equ 00000005h
    PIDDSI_PARCOUNT equ 00000006h
    PIDDSI_SLIDECOUNT equ 00000007h
    PIDDSI_NOTECOUNT equ 00000008h
    PIDDSI_HIDDENCOUNT equ 00000009h
    PIDDSI_MMCLIPCOUNT equ 0000000Ah
    PIDDSI_SCALE equ 0000000Bh
    PIDDSI_HEADINGPAIR equ 0000000Ch
    PIDDSI_DOCPARTS equ 0000000Dh
    PIDDSI_MANAGER equ 0000000Eh
    PIDDSI_COMPANY equ 0000000Fh
    PIDDSI_LINKSDIRTY equ 00000010h
    PIDMSI_EDITOR equ 00000002h
    PIDMSI_SUPPLIER equ 00000003h
    PIDMSI_SOURCE equ 00000004h
    PIDMSI_SEQUENCE_NO equ 00000005h
    PIDMSI_PROJECT equ 00000006h
    PIDMSI_STATUS equ 00000007h
    PIDMSI_OWNER equ 00000008h
    PIDMSI_RATING equ 00000009h
    PIDMSI_PRODUCTION equ 0000000Ah
    PIDMSI_COPYRIGHT equ 0000000Bh
    PIDMSI_STATUS_VALUE typedef SDWORD
    PIDMSI_STATUS_NORMAL equ 0
    PIDMSI_STATUS_NEW equ (PIDMSI_STATUS_NORMAL + 1)
    PIDMSI_STATUS_PRELIM equ (PIDMSI_STATUS_NEW + 1)
    PIDMSI_STATUS_DRAFT equ (PIDMSI_STATUS_PRELIM + 1)
    PIDMSI_STATUS_INPROGRESS equ (PIDMSI_STATUS_DRAFT + 1)
    PIDMSI_STATUS_EDIT equ (PIDMSI_STATUS_INPROGRESS + 1)
    PIDMSI_STATUS_REVIEW equ (PIDMSI_STATUS_EDIT + 1)
    PIDMSI_STATUS_PROOF equ (PIDMSI_STATUS_REVIEW + 1)
    PIDMSI_STATUS_FINAL equ (PIDMSI_STATUS_PROOF + 1)
    PIDMSI_STATUS_OTHER equ 7fffh

  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, PropVariantCopy, WIN_STD_CALL_CONV,, <:ptr PROPVARIANT, :ptr PROPVARIANT>, 8
    @DefProto DllImport, PropVariantClear, WIN_STD_CALL_CONV,, <:ptr PROPVARIANT>, 4
    @DefProto DllImport, FreePropVariantArray, WIN_STD_CALL_CONV,, <:ULONG, :ptr PROPVARIANT>, 8
    if Defined(_MSC_EXTENSIONS)
      _PROPVARIANTINIT_DEFINED_ equ <>
      ;[...]
      PropVariantInit macro pvar
        exitm <memset ((pvar), 0, sizeof(PROPVARIANT))>
      endm
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _SERIALIZEDPROPERTYVALUE_DEFINED_
      _SERIALIZEDPROPERTYVALUE_DEFINED_ equ <>
      SERIALIZEDPROPERTYVALUE struct @Align
        dwType DWORD ?
        rgb BYTE 1 dup (?)
      SERIALIZEDPROPERTYVALUE ends
      tagSERIALIZEDPROPERTYVALUE typedef SERIALIZEDPROPERTYVALUE
    endif
    StgConvertVariantToProperty proto WIN_STD_CALL_CONV :ptr PROPVARIANT, :USHORT, :ptr SERIALIZEDPROPERTYVALUE, :ptr ULONG, :PROPID, :BOOLEAN, :ptr ULONG
    ;[...]
  endif
  ;[...]
  externdef __MIDL_itf_propidl_0000_0004_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_propidl_0000_0004_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce LPSAFEARRAY_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce LPSAFEARRAY_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce IEnumSTATPROPSTG_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSTG, :ULONG, :ptr STATPROPSTG, :ptr ULONG>
  @ProtoOnce IEnumSTATPROPSTG_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSTG, :ULONG, :ptr STATPROPSTG, :ptr ULONG>
  @ProtoOnce IEnumSTATPROPSETSTG_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSETSTG, :ULONG, :ptr STATPROPSETSTG, :ptr ULONG>
  @ProtoOnce IEnumSTATPROPSETSTG_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumSTATPROPSETSTG, :ULONG, :ptr STATPROPSETSTG, :ptr ULONG>
endif
