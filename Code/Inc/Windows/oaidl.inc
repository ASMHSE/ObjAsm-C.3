;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:52:12
;(C) G. Friedrich April 2024
;Source file: z:\fx\gen2\header\10.0.22000.0\um\oaidl.h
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
ifndef __oaidl_h__
  __oaidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __ICreateTypeInfo_FWD_DEFINED__
    __ICreateTypeInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateTypeInfo2_FWD_DEFINED__
    __ICreateTypeInfo2_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateTypeLib_FWD_DEFINED__
    __ICreateTypeLib_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateTypeLib2_FWD_DEFINED__
    __ICreateTypeLib2_FWD_DEFINED__ equ <>
  endif
  ifndef __IDispatch_FWD_DEFINED__
    __IDispatch_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumVARIANT_FWD_DEFINED__
    __IEnumVARIANT_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeComp_FWD_DEFINED__
    __ITypeComp_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeInfo_FWD_DEFINED__
    __ITypeInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeInfo2_FWD_DEFINED__
    __ITypeInfo2_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeLib_FWD_DEFINED__
    __ITypeLib_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeLib2_FWD_DEFINED__
    __ITypeLib2_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeChangeEvents_FWD_DEFINED__
    __ITypeChangeEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IErrorInfo_FWD_DEFINED__
    __IErrorInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateErrorInfo_FWD_DEFINED__
    __ICreateErrorInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ISupportErrorInfo_FWD_DEFINED__
    __ISupportErrorInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeFactory_FWD_DEFINED__
    __ITypeFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeMarshal_FWD_DEFINED__
    __ITypeMarshal_FWD_DEFINED__ equ <>
  endif
  ifndef __IRecordInfo_FWD_DEFINED__
    __IRecordInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IErrorLog_FWD_DEFINED__
    __IErrorLog_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyBag_FWD_DEFINED__
    __IPropertyBag_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeLibRegistrationReader_FWD_DEFINED__
    __ITypeLibRegistrationReader_FWD_DEFINED__ equ <>
  endif
  ifndef __ITypeLibRegistration_FWD_DEFINED__
    __ITypeLibRegistration_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_oaidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOleAutomationTypes_INTERFACE_DEFINED__
      __IOleAutomationTypes_INTERFACE_DEFINED__ equ <>
      CURRENCY typedef CY
      SAFEARRAYBOUND struct @Align
        cElements ULONG ?
        lLbound LONG ?
      SAFEARRAYBOUND ends
      tagSAFEARRAYBOUND typedef SAFEARRAYBOUND
      LPSAFEARRAYBOUND typedef ptr SAFEARRAYBOUND
      wireVARIANT typedef ptr _wireVARIANT
      wireBRECORD typedef ptr _wireBRECORD
      SAFEARR_BSTR struct @Align
        Size_ ULONG ?
        aBstr POINTER ?
      SAFEARR_BSTR ends
      _wireSAFEARR_BSTR typedef SAFEARR_BSTR
      SAFEARR_UNKNOWN struct @Align
        Size_ ULONG ?
        apUnknown POINTER ?
      SAFEARR_UNKNOWN ends
      _wireSAFEARR_UNKNOWN typedef SAFEARR_UNKNOWN
      SAFEARR_DISPATCH struct @Align
        Size_ ULONG ?
        apDispatch POINTER ?
      SAFEARR_DISPATCH ends
      _wireSAFEARR_DISPATCH typedef SAFEARR_DISPATCH
      SAFEARR_VARIANT struct @Align
        Size_ ULONG ?
        aVariant POINTER ?
      SAFEARR_VARIANT ends
      _wireSAFEARR_VARIANT typedef SAFEARR_VARIANT
      SAFEARR_BRECORD struct @Align
        Size_ ULONG ?
        aRecord POINTER ?
      SAFEARR_BRECORD ends
      _wireSAFEARR_BRECORD typedef SAFEARR_BRECORD
      SAFEARR_HAVEIID struct @Align
        Size_ ULONG ?
        apUnknown POINTER ?
        iid IID <>
      SAFEARR_HAVEIID ends
      _wireSAFEARR_HAVEIID typedef SAFEARR_HAVEIID
      SF_TYPE typedef SDWORD
      SF_ERROR equ VT_ERROR
      SF_I1 equ VT_I1
      SF_I2 equ VT_I2
      SF_I4 equ VT_I4
      SF_I8 equ VT_I8
      SF_BSTR equ VT_BSTR
      SF_UNKNOWN equ VT_UNKNOWN
      SF_DISPATCH equ VT_DISPATCH
      SF_VARIANT equ VT_VARIANT
      SF_RECORD equ VT_RECORD
      SF_HAVEIID equ (VT_UNKNOWN or VT_RESERVED)
      tagSF_TYPE typedef SF_TYPE

      SAFEARRAYUNION struct @Align
        sfType ULONG ?
        union u
          BstrStr SAFEARR_BSTR <>
          UnknownStr SAFEARR_UNKNOWN <>
          DispatchStr SAFEARR_DISPATCH <>
          VariantStr SAFEARR_VARIANT <>
          RecordStr SAFEARR_BRECORD <>
          HaveIidStr SAFEARR_HAVEIID <>
          ByteStr BYTE_SIZEDARR <>
          WordStr WORD_SIZEDARR <>
          LongStr DWORD_SIZEDARR <>
          HyperStr HYPER_SIZEDARR <>
        ends
      SAFEARRAYUNION ends
      _wireSAFEARRAY_UNION typedef SAFEARRAYUNION
      _wireSAFEARRAY struct @Align
        cDims USHORT ?
        fFeatures USHORT ?
        cbElements ULONG ?
        cLocks ULONG ?
        uArrayStructs SAFEARRAYUNION <>
        rgsabound SAFEARRAYBOUND 1 dup (<>)
      _wireSAFEARRAY ends
      wireSAFEARRAY typedef ptr _wireSAFEARRAY
      wirePSAFEARRAY typedef ptr wireSAFEARRAY
      SAFEARRAY struct @Align
        cDims USHORT ?
        fFeatures USHORT ?
        cbElements ULONG ?
        cLocks ULONG ?
        pvData PVOID ?
        rgsabound SAFEARRAYBOUND 1 dup (<>)
      SAFEARRAY ends
      tagSAFEARRAY typedef SAFEARRAY
      LPSAFEARRAY typedef ptr SAFEARRAY
      FADF_AUTO equ (1h)
      FADF_STATIC equ (2h)
      FADF_EMBEDDED equ (4h)
      FADF_FIXEDSIZE equ (10h)
      FADF_RECORD equ (20h)
      FADF_HAVEIID equ (40h)
      FADF_HAVEVARTYPE equ (80h)
      FADF_BSTR equ (100h)
      FADF_UNKNOWN equ (200h)
      FADF_DISPATCH equ (400h)
      FADF_VARIANT equ (800h)
      FADF_RESERVED equ (0f008h)
      if (__STDC__ and  not Defined(_FORCENAMELESSUNION)) or Defined(NONAMELESSUNION) or ( not Defined(_MSC_EXTENSIONS) and  not Defined(_FORCENAMELESSUNION))
        __VARIANT_NAME_1 equ <n1>
        __VARIANT_NAME_2 equ <n2>
        __VARIANT_NAME_3 equ <n3>
        __VARIANT_NAME_4 equ <brecVal>
      else
        __tagVARIANT equ <>
        ifndef __VARIANT_NAME_1
        __VARIANT_NAME_1 equ <>
        endif
        ifndef __VARIANT_NAME_2
        __VARIANT_NAME_2 equ <>
        endif
        ifndef __VARIANT_NAME_3
        __VARIANT_NAME_3 equ <>
        endif
        __tagBRECORD equ <>
        ifndef __VARIANT_NAME_4
        __VARIANT_NAME_4 equ <>
        endif
      endif
      ;VARIANT typedef tagVARIANT (written after tagVARIANT)
      tagVARIANT struct @Align
        union __VARIANT_NAME_1
          struct __VARIANT_NAME_2
            vt VARTYPE ?
            wReserved1 WORD ?
            wReserved2 WORD ?
            wReserved3 WORD ?
            union __VARIANT_NAME_3
              llVal LONGLONG ?
              lVal LONG ?
              bVal BYTE ?
              iVal SHORT_ ?
              fltVal FLOAT ?
              dblVal DOUBLE ?
              boolVal VARIANT_BOOL ?
              __OBSOLETE__VARIANT_BOOL VARIANT_BOOL ?
              scode SCODE ?
              cyVal CY <>
              date DATE ?
              bstrVal BSTR ?
              punkVal POINTER ?
              pdispVal POINTER ?
              parray POINTER ?
              pbVal POINTER ?
              piVal POINTER ?
              plVal POINTER ?
              pllVal POINTER ?
              pfltVal POINTER ?
              pdblVal POINTER ?
              pboolVal POINTER ?
              __OBSOLETE__VARIANT_PBOOL POINTER ?
              pscode POINTER ?
              pcyVal POINTER ?
              pdate POINTER ?
              pbstrVal POINTER ?
              ppunkVal POINTER ?
              ppdispVal POINTER ?
              pparray POINTER ?
              pvarVal POINTER ?
              byref PVOID ?
              cVal CHAR ?
              uiVal USHORT ?
              ulVal ULONG ?
              ullVal ULONGLONG ?
              intVal INT_ ?
              uintVal UINT ?
              pdecVal POINTER ?
              pcVal POINTER ?
              puiVal POINTER ?
              pulVal POINTER ?
              pullVal POINTER ?
              pintVal POINTER ?
              puintVal POINTER ?
              struct __VARIANT_NAME_4
                pvRecord PVOID ?
                pRecInfo POINTER ?
              ends
            ends
          ends
          decVal DECIMAL <>
        ends
      tagVARIANT ends
      VARIANT typedef tagVARIANT
      LPVARIANT typedef ptr VARIANT
      VARIANTARG typedef VARIANT
      LPVARIANTARG typedef ptr VARIANT
      ;[...]
      ifndef _REFVARIANT_DEFINED
        _REFVARIANT_DEFINED equ <>
        ;[...]
        REFVARIANT typedef ptr VARIANT
      endif
      _wireBRECORD struct @Align
        fFlags ULONG ?
        clSize ULONG ?
        pRecInfo POINTER ?
        pRecord POINTER ?
      _wireBRECORD ends
      _wireVARIANT struct @Align
        clSize DWORD ?
        rpcReserved DWORD ?
        vt USHORT ?
        wReserved1 USHORT ?
        wReserved2 USHORT ?
        wReserved3 USHORT ?
        union
          llVal LONGLONG ?
          lVal LONG ?
          bVal BYTE ?
          iVal SHORT_ ?
          fltVal FLOAT ?
          dblVal DOUBLE ?
          boolVal VARIANT_BOOL ?
          scode SCODE ?
          cyVal CY <>
          date DATE ?
          bstrVal wireBSTR ?
          punkVal POINTER ?
          pdispVal POINTER ?
          parray wirePSAFEARRAY ?
          brecVal wireBRECORD ?
          pbVal POINTER ?
          piVal POINTER ?
          plVal POINTER ?
          pllVal POINTER ?
          pfltVal POINTER ?
          pdblVal POINTER ?
          pboolVal POINTER ?
          pscode POINTER ?
          pcyVal POINTER ?
          pdate POINTER ?
          pbstrVal POINTER ?
          ppunkVal POINTER ?
          ppdispVal POINTER ?
          pparray POINTER ?
          pvarVal POINTER ?
          cVal CHAR ?
          uiVal USHORT ?
          ulVal ULONG ?
          ullVal ULONGLONG ?
          intVal INT_ ?
          uintVal UINT ?
          decVal DECIMAL <>
          pdecVal POINTER ?
          pcVal POINTER ?
          puiVal POINTER ?
          pulVal POINTER ?
          pullVal POINTER ?
          pintVal POINTER ?
          puintVal POINTER ?
        ends
      _wireVARIANT ends
      DISPID typedef LONG
      MEMBERID typedef DISPID
      HREFTYPE typedef DWORD
      TYPEKIND typedef SDWORD
      TKIND_ENUM equ 0
      TKIND_RECORD equ (TKIND_ENUM + 1)
      TKIND_MODULE equ (TKIND_RECORD + 1)
      TKIND_INTERFACE equ (TKIND_MODULE + 1)
      TKIND_DISPATCH equ (TKIND_INTERFACE + 1)
      TKIND_COCLASS equ (TKIND_DISPATCH + 1)
      TKIND_ALIAS equ (TKIND_COCLASS + 1)
      TKIND_UNION equ (TKIND_ALIAS + 1)
      TKIND_MAX equ (TKIND_UNION + 1)
      tagTYPEKIND typedef TYPEKIND

      TYPEDESC struct @Align
        union
          lptdesc POINTER ?
          lpadesc POINTER ?
          hreftype HREFTYPE ?
        ends
        vt VARTYPE ?
      TYPEDESC ends
      tagTYPEDESC typedef TYPEDESC
      ARRAYDESC struct @Align
        tdescElem TYPEDESC <>
        cDims USHORT ?
        rgbounds SAFEARRAYBOUND 1 dup (<>)
      ARRAYDESC ends
      tagARRAYDESC typedef ARRAYDESC
      PARAMDESCEX struct 8
        cBytes ULONG ?
        varDefaultValue VARIANTARG <>
      PARAMDESCEX ends
      tagPARAMDESCEX typedef PARAMDESCEX
      LPPARAMDESCEX typedef ptr PARAMDESCEX
      PARAMDESC struct @Align
        pparamdescex LPPARAMDESCEX ?
        wParamFlags USHORT ?
      PARAMDESC ends
      tagPARAMDESC typedef PARAMDESC
      LPPARAMDESC typedef ptr PARAMDESC
      PARAMFLAG_NONE equ (0)
      PARAMFLAG_FIN equ (1h)
      PARAMFLAG_FOUT equ (2h)
      PARAMFLAG_FLCID equ (4h)
      PARAMFLAG_FRETVAL equ (8h)
      PARAMFLAG_FOPT equ (10h)
      PARAMFLAG_FHASDEFAULT equ (20h)
      PARAMFLAG_FHASCUSTDATA equ (40h)
      IDLDESC struct @Align
        dwReserved ULONG_PTR ?
        wIDLFlags USHORT ?
      IDLDESC ends
      tagIDLDESC typedef IDLDESC
      LPIDLDESC typedef ptr IDLDESC
      IDLFLAG_NONE equ <(PARAMFLAG_NONE)>
      IDLFLAG_FIN equ <(PARAMFLAG_FIN)>
      IDLFLAG_FOUT equ <(PARAMFLAG_FOUT)>
      IDLFLAG_FLCID equ <(PARAMFLAG_FLCID)>
      IDLFLAG_FRETVAL equ <(PARAMFLAG_FRETVAL)>
      ;[...]
      ELEMDESC struct @Align
        tdesc TYPEDESC <>
        union
          idldesc IDLDESC <>
          paramdesc PARAMDESC <>
        ends
      ELEMDESC ends
      tagELEMDESC typedef ELEMDESC
      LPELEMDESC typedef ptr ELEMDESC
      TYPEATTR struct @Align
        guid GUID <>
        lcid LCID ?
        dwReserved DWORD ?
        memidConstructor MEMBERID ?
        memidDestructor MEMBERID ?
        lpstrSchema LPOLESTR ?
        cbSizeInstance ULONG ?
        typekind TYPEKIND ?
        cFuncs WORD ?
        cVars WORD ?
        cImplTypes WORD ?
        cbSizeVft WORD ?
        cbAlignment WORD ?
        wTypeFlags WORD ?
        wMajorVerNum WORD ?
        wMinorVerNum WORD ?
        tdescAlias TYPEDESC <>
        idldescType IDLDESC <>
      TYPEATTR ends
      tagTYPEATTR typedef TYPEATTR
      LPTYPEATTR typedef ptr TYPEATTR
      DISPPARAMS struct @Align
        rgvarg POINTER ?
        rgdispidNamedArgs POINTER ?
        cArgs UINT ?
        cNamedArgs UINT ?
      DISPPARAMS ends
      tagDISPPARAMS typedef DISPPARAMS
      EXCEPINFO struct @Align
        wCode WORD ?
        wReserved WORD ?
        bstrSource BSTR ?
        bstrDescription BSTR ?
        bstrHelpFile BSTR ?
        dwHelpContext DWORD ?
        pvReserved PVOID ?
        TYPE_EXCEPINFO_pfnDeferredFillIn typedef proto WIN_STD_CALL_CONV :ptr EXCEPINFO
        PEXCEPINFO_pfnDeferredFillIn typedef ptr TYPE_EXCEPINFO_pfnDeferredFillIn
        pfnDeferredFillIn PEXCEPINFO_pfnDeferredFillIn ?
        scode SCODE ?
      EXCEPINFO ends
      tagEXCEPINFO typedef EXCEPINFO
      LPEXCEPINFO typedef ptr EXCEPINFO
      CALLCONV typedef SDWORD
      CC_FASTCALL equ 0
      CC_CDECL equ 1
      CC_MSCPASCAL equ (CC_CDECL + 1)
      CC_PASCAL equ CC_MSCPASCAL
      CC_MACPASCAL equ (CC_PASCAL + 1)
      CC_STDCALL equ (CC_MACPASCAL + 1)
      CC_FPFASTCALL equ (CC_STDCALL + 1)
      CC_SYSCALL equ (CC_FPFASTCALL + 1)
      CC_MPWCDECL equ (CC_SYSCALL + 1)
      CC_MPWPASCAL equ (CC_MPWCDECL + 1)
      CC_MAX equ (CC_MPWPASCAL + 1)
      tagCALLCONV typedef CALLCONV

      FUNCKIND typedef SDWORD
      FUNC_VIRTUAL equ 0
      FUNC_PUREVIRTUAL equ (FUNC_VIRTUAL + 1)
      FUNC_NONVIRTUAL equ (FUNC_PUREVIRTUAL + 1)
      FUNC_STATIC equ (FUNC_NONVIRTUAL + 1)
      FUNC_DISPATCH equ (FUNC_STATIC + 1)
      tagFUNCKIND typedef FUNCKIND

      INVOKEKIND typedef SDWORD
      INVOKE_FUNC equ 1
      INVOKE_PROPERTYGET equ 2
      INVOKE_PROPERTYPUT equ 4
      INVOKE_PROPERTYPUTREF equ 8
      tagINVOKEKIND typedef INVOKEKIND

      FUNCDESC struct @Align
        memid MEMBERID ?
        lprgscode POINTER ?
        lprgelemdescParam POINTER ?
        funckind FUNCKIND ?
        invkind INVOKEKIND ?
        callconv CALLCONV ?
        cParams SHORT_ ?
        cParamsOpt SHORT_ ?
        oVft SHORT_ ?
        cScodes SHORT_ ?
        elemdescFunc ELEMDESC <>
        wFuncFlags WORD ?
      FUNCDESC ends
      tagFUNCDESC typedef FUNCDESC
      LPFUNCDESC typedef ptr FUNCDESC
      VARKIND typedef SDWORD
      VAR_PERINSTANCE equ 0
      VAR_STATIC equ (VAR_PERINSTANCE + 1)
      VAR_CONST equ (VAR_STATIC + 1)
      VAR_DISPATCH equ (VAR_CONST + 1)
      tagVARKIND typedef VARKIND

      IMPLTYPEFLAG_FDEFAULT equ (1h)
      IMPLTYPEFLAG_FSOURCE equ (2h)
      IMPLTYPEFLAG_FRESTRICTED equ (4h)
      IMPLTYPEFLAG_FDEFAULTVTABLE equ (8h)
      VARDESC struct @Align
        memid MEMBERID ?
        lpstrSchema LPOLESTR ?
        union
          oInst ULONG ?
          lpvarValue POINTER ?
        ends
        elemdescVar ELEMDESC <>
        wVarFlags WORD ?
        varkind VARKIND ?
      VARDESC ends
      tagVARDESC typedef VARDESC
      LPVARDESC typedef ptr VARDESC
      TYPEFLAGS typedef SDWORD
      TYPEFLAG_FAPPOBJECT equ 1h
      TYPEFLAG_FCANCREATE equ 2h
      TYPEFLAG_FLICENSED equ 4h
      TYPEFLAG_FPREDECLID equ 8h
      TYPEFLAG_FHIDDEN equ 10h
      TYPEFLAG_FCONTROL equ 20h
      TYPEFLAG_FDUAL equ 40h
      TYPEFLAG_FNONEXTENSIBLE equ 80h
      TYPEFLAG_FOLEAUTOMATION equ 100h
      TYPEFLAG_FRESTRICTED equ 200h
      TYPEFLAG_FAGGREGATABLE equ 400h
      TYPEFLAG_FREPLACEABLE equ 800h
      TYPEFLAG_FDISPATCHABLE equ 1000h
      TYPEFLAG_FREVERSEBIND equ 2000h
      TYPEFLAG_FPROXY equ 4000h
      tagTYPEFLAGS typedef TYPEFLAGS

      FUNCFLAGS typedef SDWORD
      FUNCFLAG_FRESTRICTED equ 1h
      FUNCFLAG_FSOURCE equ 2h
      FUNCFLAG_FBINDABLE equ 4h
      FUNCFLAG_FREQUESTEDIT equ 8h
      FUNCFLAG_FDISPLAYBIND equ 10h
      FUNCFLAG_FDEFAULTBIND equ 20h
      FUNCFLAG_FHIDDEN equ 40h
      FUNCFLAG_FUSESGETLASTERROR equ 80h
      FUNCFLAG_FDEFAULTCOLLELEM equ 100h
      FUNCFLAG_FUIDEFAULT equ 200h
      FUNCFLAG_FNONBROWSABLE equ 400h
      FUNCFLAG_FREPLACEABLE equ 800h
      FUNCFLAG_FIMMEDIATEBIND equ 1000h
      tagFUNCFLAGS typedef FUNCFLAGS

      VARFLAGS typedef SDWORD
      VARFLAG_FREADONLY equ 1h
      VARFLAG_FSOURCE equ 2h
      VARFLAG_FBINDABLE equ 4h
      VARFLAG_FREQUESTEDIT equ 8h
      VARFLAG_FDISPLAYBIND equ 10h
      VARFLAG_FDEFAULTBIND equ 20h
      VARFLAG_FHIDDEN equ 40h
      VARFLAG_FRESTRICTED equ 80h
      VARFLAG_FDEFAULTCOLLELEM equ 100h
      VARFLAG_FUIDEFAULT equ 200h
      VARFLAG_FNONBROWSABLE equ 400h
      VARFLAG_FREPLACEABLE equ 800h
      VARFLAG_FIMMEDIATEBIND equ 1000h
      tagVARFLAGS typedef VARFLAGS

      CLEANLOCALSTORAGE struct @Align
        pInterface POINTER ?
        pStorage PVOID ?
        flags DWORD ?
      CLEANLOCALSTORAGE ends
      tagCLEANLOCALSTORAGE typedef CLEANLOCALSTORAGE
      CUSTDATAITEM struct @Align
        guid GUID <>
        varValue VARIANTARG <>
      CUSTDATAITEM ends
      tagCUSTDATAITEM typedef CUSTDATAITEM
      LPCUSTDATAITEM typedef ptr CUSTDATAITEM
      CUSTDATA struct @Align
        cCustData DWORD ?
        prgCustData LPCUSTDATAITEM ?
      CUSTDATA ends
      tagCUSTDATA typedef CUSTDATA
      LPCUSTDATA typedef ptr CUSTDATA
      externdef IOleAutomationTypes_v1_0_c_ifspec:RPC_IF_HANDLE
      externdef IOleAutomationTypes_v1_0_s_ifspec:RPC_IF_HANDLE
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oaidl_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ICreateTypeInfo_INTERFACE_DEFINED__
      __ICreateTypeInfo_INTERFACE_DEFINED__ equ <>
      LPCREATETYPEINFO typedef ptr ICreateTypeInfo
      externdef IID_ICreateTypeInfo:IID
      ;[...]
      COM_INTERFACE_BEG ICreateTypeInfo, IUnknown, <00020405-0000-0000-C000-000000000046>
        COM_MTD_STD SetGuid, REFGUID
        COM_MTD_STD SetTypeFlags, UINT
        COM_MTD_STD SetDocString, LPOLESTR
        COM_MTD_STD SetHelpContext, DWORD
        COM_MTD_STD SetVersion, WORD, WORD
        COM_MTD_STD AddRefTypeInfo, ptr ITypeInfo, ptr HREFTYPE
        COM_MTD_STD AddFuncDesc, UINT, ptr FUNCDESC
        COM_MTD_STD AddImplType, UINT, HREFTYPE
        COM_MTD_STD SetImplTypeFlags, UINT, INT_
        COM_MTD_STD SetAlignment, WORD
        COM_MTD_STD SetSchema, LPOLESTR
        COM_MTD_STD AddVarDesc, UINT, ptr VARDESC
        COM_MTD_STD SetFuncAndParamNames, UINT, ptr LPOLESTR, UINT
        COM_MTD_STD SetVarName, UINT, LPOLESTR
        COM_MTD_STD SetTypeDescAlias, ptr TYPEDESC
        COM_MTD_STD DefineFuncAsDllEntry, UINT, LPOLESTR, LPOLESTR
        COM_MTD_STD SetFuncDocString, UINT, LPOLESTR
        COM_MTD_STD SetVarDocString, UINT, LPOLESTR
        COM_MTD_STD SetFuncHelpContext, UINT, DWORD
        COM_MTD_STD SetVarHelpContext, UINT, DWORD
        COM_MTD_STD SetMops, UINT, BSTR
        COM_MTD_STD SetTypeIdldesc, ptr IDLDESC
        COM_MTD_STD LayOut
      COM_INTERFACE_END
    endif
    ifndef __ICreateTypeInfo2_INTERFACE_DEFINED__
      __ICreateTypeInfo2_INTERFACE_DEFINED__ equ <>
      LPCREATETYPEINFO2 typedef ptr ICreateTypeInfo2
      externdef IID_ICreateTypeInfo2:IID
      ;[...]
      COM_INTERFACE_BEG ICreateTypeInfo2, ICreateTypeInfo, <0002040E-0000-0000-C000-000000000046>
        COM_MTD_STD DeleteFuncDesc, UINT
        COM_MTD_STD DeleteFuncDescByMemId, MEMBERID, INVOKEKIND
        COM_MTD_STD DeleteVarDesc, UINT
        COM_MTD_STD DeleteVarDescByMemId, MEMBERID
        COM_MTD_STD DeleteImplType, UINT
        COM_MTD_STD SetCustData, REFGUID, ptr VARIANT
        COM_MTD_STD SetFuncCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD SetParamCustData, UINT, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD SetVarCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD SetImplTypeCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD SetHelpStringContext, ULONG
        COM_MTD_STD SetFuncHelpStringContext, UINT, ULONG
        COM_MTD_STD SetVarHelpStringContext, UINT, ULONG
        COM_MTD_STD Invalidate
        COM_MTD_STD SetName, LPOLESTR
      COM_INTERFACE_END
    endif
    ifndef __ICreateTypeLib_INTERFACE_DEFINED__
      __ICreateTypeLib_INTERFACE_DEFINED__ equ <>
      LPCREATETYPELIB typedef ptr ICreateTypeLib
      externdef IID_ICreateTypeLib:IID
      ;[...]
      COM_INTERFACE_BEG ICreateTypeLib, IUnknown, <00020406-0000-0000-C000-000000000046>
        COM_MTD_STD CreateTypeInfo, LPOLESTR, TYPEKIND, ptr ptr ICreateTypeInfo
        COM_MTD_STD SetName, LPOLESTR
        COM_MTD_STD SetVersion, WORD, WORD
        COM_MTD_STD SetGuid, REFGUID
        COM_MTD_STD SetDocString, LPOLESTR
        COM_MTD_STD SetHelpFileName, LPOLESTR
        COM_MTD_STD SetHelpContext, DWORD
        COM_MTD_STD SetLcid, LCID
        COM_MTD_STD SetLibFlags, UINT
        COM_MTD_STD SaveAllChanges
      COM_INTERFACE_END
    endif
    ifndef __ICreateTypeLib2_INTERFACE_DEFINED__
      __ICreateTypeLib2_INTERFACE_DEFINED__ equ <>
      LPCREATETYPELIB2 typedef ptr ICreateTypeLib2
      externdef IID_ICreateTypeLib2:IID
      ;[...]
      COM_INTERFACE_BEG ICreateTypeLib2, ICreateTypeLib, <0002040F-0000-0000-C000-000000000046>
        COM_MTD_STD DeleteTypeInfo, LPOLESTR
        COM_MTD_STD SetCustData, REFGUID, ptr VARIANT
        COM_MTD_STD SetHelpStringContext, ULONG
        COM_MTD_STD SetHelpStringDll, LPOLESTR
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_oaidl_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDispatch_INTERFACE_DEFINED__
      __IDispatch_INTERFACE_DEFINED__ equ <>
      LPDISPATCH typedef ptr IDispatch
      DISPID_UNKNOWN equ (- 1)
      DISPID_VALUE equ (0)
      DISPID_PROPERTYPUT equ (- 3)
      DISPID_NEWENUM equ (- 4)
      DISPID_EVALUATE equ (- 5)
      DISPID_CONSTRUCTOR equ (- 6)
      DISPID_DESTRUCTOR equ (- 7)
      DISPID_COLLECT equ (- 8)
      externdef IID_IDispatch:IID
      ;[...]
      COM_INTERFACE_BEG IDispatch, IUnknown, <00020400-0000-0000-C000-000000000046>
        COM_MTD_STD GetTypeInfoCount, ptr UINT
        COM_MTD_STD GetTypeInfo, UINT, LCID, ptr ptr ITypeInfo
        COM_MTD_STD GetIDsOfNames, REFIID, ptr LPOLESTR, UINT, LCID, ptr DISPID
        COM_MTD_STD Invoke, DISPID, REFIID, LCID, WORD, ptr DISPPARAMS, ptr VARIANT, ptr EXCEPINFO, ptr UINT
      COM_INTERFACE_END
      @ProtoOnce IDispatch_RemoteInvoke_Proxy, <WIN_STD_CALL_CONV :ptr IDispatch, :DISPID, :REFIID, :LCID, :DWORD, :ptr DISPPARAMS, :ptr VARIANT, :ptr EXCEPINFO, :ptr UINT, :UINT, :ptr UINT, :ptr VARIANTARG>
      @ProtoOnce IDispatch_RemoteInvoke_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IEnumVARIANT_INTERFACE_DEFINED__
      __IEnumVARIANT_INTERFACE_DEFINED__ equ <>
      LPENUMVARIANT typedef ptr IEnumVARIANT
      externdef IID_IEnumVARIANT:IID
      ;[...]
      COM_INTERFACE_BEG IEnumVARIANT, IUnknown, <00020404-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr VARIANT, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumVARIANT
      COM_INTERFACE_END
      @ProtoOnce IEnumVARIANT_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumVARIANT, :ULONG, :ptr VARIANT, :ptr ULONG>
      @ProtoOnce IEnumVARIANT_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ITypeComp_INTERFACE_DEFINED__
      __ITypeComp_INTERFACE_DEFINED__ equ <>
      LPTYPECOMP typedef ptr ITypeComp
      DESCKIND typedef SDWORD
      DESCKIND_NONE equ 0
      DESCKIND_FUNCDESC equ (DESCKIND_NONE + 1)
      DESCKIND_VARDESC equ (DESCKIND_FUNCDESC + 1)
      DESCKIND_TYPECOMP equ (DESCKIND_VARDESC + 1)
      DESCKIND_IMPLICITAPPOBJ equ (DESCKIND_TYPECOMP + 1)
      DESCKIND_MAX equ (DESCKIND_IMPLICITAPPOBJ + 1)
      tagDESCKIND typedef DESCKIND

      BINDPTR union @Align
        lpfuncdesc POINTER ?
        lpvardesc POINTER ?
        lptcomp POINTER ?
      BINDPTR ends
      tagBINDPTR typedef BINDPTR
      LPBINDPTR typedef ptr BINDPTR
      externdef IID_ITypeComp:IID
      ;[...]
      COM_INTERFACE_BEG ITypeComp, IUnknown, <00020403-0000-0000-C000-000000000046>
        COM_MTD_STD Bind, LPOLESTR, ULONG, WORD, ptr ptr ITypeInfo, ptr DESCKIND, ptr BINDPTR
        COM_MTD_STD BindType, LPOLESTR, ULONG, ptr ptr ITypeInfo, ptr ptr ITypeComp
      COM_INTERFACE_END
      @ProtoOnce ITypeComp_RemoteBind_Proxy, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :WORD, :ptr ptr ITypeInfo, :ptr DESCKIND, :ptr LPFUNCDESC, :ptr LPVARDESC, :ptr ptr ITypeComp, :ptr CLEANLOCALSTORAGE>
      @ProtoOnce ITypeComp_RemoteBind_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeComp_RemoteBindType_Proxy, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo>
      @ProtoOnce ITypeComp_RemoteBindType_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oaidl_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ITypeInfo_INTERFACE_DEFINED__
      __ITypeInfo_INTERFACE_DEFINED__ equ <>
      LPTYPEINFO typedef ptr ITypeInfo
      externdef IID_ITypeInfo:IID
      ;[...]
      COM_INTERFACE_BEG ITypeInfo, IUnknown, <00020401-0000-0000-C000-000000000046>
        COM_MTD_STD GetTypeAttr, ptr ptr TYPEATTR
        COM_MTD_STD GetTypeComp, ptr ptr ITypeComp
        COM_MTD_STD GetFuncDesc, UINT, ptr ptr FUNCDESC
        COM_MTD_STD GetVarDesc, UINT, ptr ptr VARDESC
        COM_MTD_STD GetNames, MEMBERID, ptr BSTR, UINT, ptr UINT
        COM_MTD_STD GetRefTypeOfImplType, UINT, ptr HREFTYPE
        COM_MTD_STD GetImplTypeFlags, UINT, ptr INT_
        COM_MTD_STD GetIDsOfNames, ptr LPOLESTR, UINT, ptr MEMBERID
        COM_MTD_STD Invoke, PVOID, MEMBERID, WORD, ptr DISPPARAMS, ptr VARIANT, ptr EXCEPINFO, ptr UINT
        COM_MTD_STD GetDocumentation, MEMBERID, ptr BSTR, ptr BSTR, ptr DWORD, ptr BSTR
        COM_MTD_STD GetDllEntry, MEMBERID, INVOKEKIND, ptr BSTR, ptr BSTR, ptr WORD
        COM_MTD_STD GetRefTypeInfo, HREFTYPE, ptr ptr ITypeInfo
        COM_MTD_STD AddressOfMember, MEMBERID, INVOKEKIND, ptr PVOID
        COM_MTD_STD CreateInstance, ptr IUnknown, REFIID, ptr PVOID
        COM_MTD_STD GetMops, MEMBERID, ptr BSTR
        COM_MTD_STD GetContainingTypeLib, ptr ptr ITypeLib, ptr UINT
        COM_MTD_STD ReleaseTypeAttr, ptr TYPEATTR
        COM_MTD_STD ReleaseFuncDesc, ptr FUNCDESC
        COM_MTD_STD ReleaseVarDesc, ptr VARDESC
      COM_INTERFACE_END
      @ProtoOnce ITypeInfo_RemoteGetTypeAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr LPTYPEATTR, :ptr CLEANLOCALSTORAGE>
      @ProtoOnce ITypeInfo_RemoteGetTypeAttr_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetFuncDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr LPFUNCDESC, :ptr CLEANLOCALSTORAGE>
      @ProtoOnce ITypeInfo_RemoteGetFuncDesc_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetVarDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr LPVARDESC, :ptr CLEANLOCALSTORAGE>
      @ProtoOnce ITypeInfo_RemoteGetVarDesc_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetNames_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :ptr BSTR, :UINT, :ptr UINT>
      @ProtoOnce ITypeInfo_RemoteGetNames_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalGetIDsOfNames_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalGetIDsOfNames_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalInvoke_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalInvoke_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetDocumentation_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :DWORD, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
      @ProtoOnce ITypeInfo_RemoteGetDocumentation_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetDllEntry_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :INVOKEKIND, :DWORD, :ptr BSTR, :ptr BSTR, :ptr WORD>
      @ProtoOnce ITypeInfo_RemoteGetDllEntry_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalAddressOfMember_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalAddressOfMember_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteCreateInstance_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :REFIID, :ptr ptr IUnknown>
      @ProtoOnce ITypeInfo_RemoteCreateInstance_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_RemoteGetContainingTypeLib_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr ptr ITypeLib, :ptr UINT>
      @ProtoOnce ITypeInfo_RemoteGetContainingTypeLib_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalReleaseTypeAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalReleaseTypeAttr_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalReleaseFuncDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalReleaseFuncDesc_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeInfo_LocalReleaseVarDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo>
      @ProtoOnce ITypeInfo_LocalReleaseVarDesc_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ITypeInfo2_INTERFACE_DEFINED__
      __ITypeInfo2_INTERFACE_DEFINED__ equ <>
      LPTYPEINFO2 typedef ptr ITypeInfo2
      externdef IID_ITypeInfo2:IID
      ;[...]
      COM_INTERFACE_BEG ITypeInfo2, ITypeInfo, <00020412-0000-0000-C000-000000000046>
        COM_MTD_STD GetTypeKind, ptr TYPEKIND
        COM_MTD_STD GetTypeFlags, ptr ULONG
        COM_MTD_STD GetFuncIndexOfMemId, MEMBERID, INVOKEKIND, ptr UINT
        COM_MTD_STD GetVarIndexOfMemId, MEMBERID, ptr UINT
        COM_MTD_STD GetCustData, REFGUID, ptr VARIANT
        COM_MTD_STD GetFuncCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD GetParamCustData, UINT, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD GetVarCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD GetImplTypeCustData, UINT, REFGUID, ptr VARIANT
        COM_MTD_STD GetDocumentation2, MEMBERID, LCID, ptr BSTR, ptr DWORD, ptr BSTR
        COM_MTD_STD GetAllCustData, ptr CUSTDATA
        COM_MTD_STD GetAllFuncCustData, UINT, ptr CUSTDATA
        COM_MTD_STD GetAllParamCustData, UINT, UINT, ptr CUSTDATA
        COM_MTD_STD GetAllVarCustData, UINT, ptr CUSTDATA
        COM_MTD_STD GetAllImplTypeCustData, UINT, ptr CUSTDATA
      COM_INTERFACE_END
      @ProtoOnce ITypeInfo2_RemoteGetDocumentation2_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo2, :MEMBERID, :LCID, :DWORD, :ptr BSTR, :ptr DWORD, :ptr BSTR>
      @ProtoOnce ITypeInfo2_RemoteGetDocumentation2_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_oaidl_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ITypeLib_INTERFACE_DEFINED__
      __ITypeLib_INTERFACE_DEFINED__ equ <>
      SYSKIND typedef SDWORD
      SYS_WIN16 equ 0
      SYS_WIN32 equ (SYS_WIN16 + 1)
      SYS_MAC equ (SYS_WIN32 + 1)
      SYS_WIN64 equ (SYS_MAC + 1)
      tagSYSKIND typedef SYSKIND

      LIBFLAGS typedef SDWORD
      LIBFLAG_FRESTRICTED equ 1h
      LIBFLAG_FCONTROL equ 2h
      LIBFLAG_FHIDDEN equ 4h
      LIBFLAG_FHASDISKIMAGE equ 8h
      tagLIBFLAGS typedef LIBFLAGS

      LPTYPELIB typedef ptr ITypeLib
      TLIBATTR struct 4
        guid GUID <>
        lcid LCID ?
        syskind SYSKIND ?
        wMajorVerNum WORD ?
        wMinorVerNum WORD ?
        wLibFlags WORD ?
      TLIBATTR ends
      tagTLIBATTR typedef TLIBATTR
      LPTLIBATTR typedef ptr TLIBATTR
      externdef IID_ITypeLib:IID
      ;[...]
      COM_INTERFACE_BEG ITypeLib, IUnknown, <00020402-0000-0000-C000-000000000046>
        COM_MTD_STD GetTypeInfoCount
        COM_MTD_STD GetTypeInfo, UINT, ptr ptr ITypeInfo
        COM_MTD_STD GetTypeInfoType, UINT, ptr TYPEKIND
        COM_MTD_STD GetTypeInfoOfGuid, REFGUID, ptr ptr ITypeInfo
        COM_MTD_STD GetLibAttr, ptr ptr TLIBATTR
        COM_MTD_STD GetTypeComp, ptr ptr ITypeComp
        COM_MTD_STD GetDocumentation, INT_, ptr BSTR, ptr BSTR, ptr DWORD, ptr BSTR
        COM_MTD_STD IsName, LPOLESTR, ULONG, ptr BOOL
        COM_MTD_STD FindName, LPOLESTR, ULONG, ptr ptr ITypeInfo, ptr MEMBERID, ptr USHORT
        COM_MTD_STD ReleaseTLibAttr, ptr TLIBATTR
      COM_INTERFACE_END
      @ProtoOnce ITypeLib_RemoteGetTypeInfoCount_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr UINT>
      @ProtoOnce ITypeLib_RemoteGetTypeInfoCount_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib_RemoteGetLibAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr LPTLIBATTR, :ptr CLEANLOCALSTORAGE>
      @ProtoOnce ITypeLib_RemoteGetLibAttr_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib_RemoteGetDocumentation_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :INT_, :DWORD, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
      @ProtoOnce ITypeLib_RemoteGetDocumentation_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib_RemoteIsName_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr BOOL, :ptr BSTR>
      @ProtoOnce ITypeLib_RemoteIsName_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib_RemoteFindName_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo, :ptr MEMBERID, :ptr USHORT, :ptr BSTR>
      @ProtoOnce ITypeLib_RemoteFindName_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib_LocalReleaseTLibAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib>
      @ProtoOnce ITypeLib_LocalReleaseTLibAttr_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oaidl_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oaidl_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ITypeLib2_INTERFACE_DEFINED__
      __ITypeLib2_INTERFACE_DEFINED__ equ <>
      LPTYPELIB2 typedef ptr ITypeLib2
      externdef IID_ITypeLib2:IID
      ;[...]
      COM_INTERFACE_BEG ITypeLib2, ITypeLib, <00020411-0000-0000-C000-000000000046>
        COM_MTD_STD GetCustData, REFGUID, ptr VARIANT
        COM_MTD_STD GetLibStatistics, ptr ULONG, ptr ULONG
        COM_MTD_STD GetDocumentation2, INT_, LCID, ptr BSTR, ptr DWORD, ptr BSTR
        COM_MTD_STD GetAllCustData, ptr CUSTDATA
      COM_INTERFACE_END
      @ProtoOnce ITypeLib2_RemoteGetLibStatistics_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib2, :ptr ULONG, :ptr ULONG>
      @ProtoOnce ITypeLib2_RemoteGetLibStatistics_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ITypeLib2_RemoteGetDocumentation2_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib2, :INT_, :LCID, :DWORD, :ptr BSTR, :ptr DWORD, :ptr BSTR>
      @ProtoOnce ITypeLib2_RemoteGetDocumentation2_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ITypeChangeEvents_INTERFACE_DEFINED__
      __ITypeChangeEvents_INTERFACE_DEFINED__ equ <>
      LPTYPECHANGEEVENTS typedef ptr ITypeChangeEvents
      CHANGEKIND typedef SDWORD
      CHANGEKIND_ADDMEMBER equ 0
      CHANGEKIND_DELETEMEMBER equ (CHANGEKIND_ADDMEMBER + 1)
      CHANGEKIND_SETNAMES equ (CHANGEKIND_DELETEMEMBER + 1)
      CHANGEKIND_SETDOCUMENTATION equ (CHANGEKIND_SETNAMES + 1)
      CHANGEKIND_GENERAL equ (CHANGEKIND_SETDOCUMENTATION + 1)
      CHANGEKIND_INVALIDATE equ (CHANGEKIND_GENERAL + 1)
      CHANGEKIND_CHANGEFAILED equ (CHANGEKIND_INVALIDATE + 1)
      CHANGEKIND_MAX equ (CHANGEKIND_CHANGEFAILED + 1)
      tagCHANGEKIND typedef CHANGEKIND

      externdef IID_ITypeChangeEvents:IID
      ;[...]
      COM_INTERFACE_BEG ITypeChangeEvents, IUnknown, <00020410-0000-0000-C000-000000000046>
        COM_MTD_STD RequestTypeChange, CHANGEKIND, ptr ITypeInfo, LPOLESTR, ptr INT_
        COM_MTD_STD AfterTypeChange, CHANGEKIND, ptr ITypeInfo, LPOLESTR
      COM_INTERFACE_END
    endif
    ifndef __IErrorInfo_INTERFACE_DEFINED__
      __IErrorInfo_INTERFACE_DEFINED__ equ <>
      LPERRORINFO typedef ptr IErrorInfo
      externdef IID_IErrorInfo:IID
      ;[...]
      COM_INTERFACE_BEG IErrorInfo, IUnknown, <1CF2B120-547D-101B-8E65-08002B2BD119>
        COM_MTD_STD GetGUID, ptr GUID
        COM_MTD_STD GetSource, ptr BSTR
        COM_MTD_STD GetDescription, ptr BSTR
        COM_MTD_STD GetHelpFile, ptr BSTR
        COM_MTD_STD GetHelpContext, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __ICreateErrorInfo_INTERFACE_DEFINED__
      __ICreateErrorInfo_INTERFACE_DEFINED__ equ <>
      LPCREATEERRORINFO typedef ptr ICreateErrorInfo
      externdef IID_ICreateErrorInfo:IID
      ;[...]
      COM_INTERFACE_BEG ICreateErrorInfo, IUnknown, <22F03340-547D-101B-8E65-08002B2BD119>
        COM_MTD_STD SetGUID, REFGUID
        COM_MTD_STD SetSource, LPOLESTR
        COM_MTD_STD SetDescription, LPOLESTR
        COM_MTD_STD SetHelpFile, LPOLESTR
        COM_MTD_STD SetHelpContext, DWORD
      COM_INTERFACE_END
    endif
    ifndef __ISupportErrorInfo_INTERFACE_DEFINED__
      __ISupportErrorInfo_INTERFACE_DEFINED__ equ <>
      LPSUPPORTERRORINFO typedef ptr ISupportErrorInfo
      externdef IID_ISupportErrorInfo:IID
      ;[...]
      COM_INTERFACE_BEG ISupportErrorInfo, IUnknown, <DF0B3D60-548F-101B-8E65-08002B2BD119>
        COM_MTD_STD InterfaceSupportsErrorInfo, REFIID
      COM_INTERFACE_END
    endif
    ifndef __ITypeFactory_INTERFACE_DEFINED__
      __ITypeFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_ITypeFactory:IID
      ;[...]
      COM_INTERFACE_BEG ITypeFactory, IUnknown, <0000002E-0000-0000-C000-000000000046>
        COM_MTD_STD CreateFromTypeInfo, ptr ITypeInfo, REFIID, ptr ptr IUnknown
      COM_INTERFACE_END
    endif
    ifndef __ITypeMarshal_INTERFACE_DEFINED__
      __ITypeMarshal_INTERFACE_DEFINED__ equ <>
      externdef IID_ITypeMarshal:IID
      ;[...]
      COM_INTERFACE_BEG ITypeMarshal, IUnknown, <0000002D-0000-0000-C000-000000000046>
        COM_MTD_STD Size_, PVOID, DWORD, PVOID, ptr ULONG
        COM_MTD_STD Marshal, PVOID, DWORD, PVOID, ULONG, ptr BYTE, ptr ULONG
        COM_MTD_STD Unmarshal, PVOID, DWORD, ULONG, ptr BYTE, ptr ULONG
        COM_MTD_STD Free, PVOID
      COM_INTERFACE_END
    endif
    ifndef __IRecordInfo_INTERFACE_DEFINED__
      __IRecordInfo_INTERFACE_DEFINED__ equ <>
      LPRECORDINFO typedef ptr IRecordInfo
      externdef IID_IRecordInfo:IID
      ;[...]
      COM_INTERFACE_BEG IRecordInfo, IUnknown, <0000002F-0000-0000-C000-000000000046>
        COM_MTD_STD RecordInit, PVOID
        COM_MTD_STD RecordClear, PVOID
        COM_MTD_STD RecordCopy, PVOID, PVOID
        COM_MTD_STD GetGuid, ptr GUID
        COM_MTD_STD GetName, ptr BSTR
        COM_MTD_STD GetSize, ptr ULONG
        COM_MTD_STD GetTypeInfo, ptr ptr ITypeInfo
        COM_MTD_STD GetField, PVOID, LPCOLESTR, ptr VARIANT
        COM_MTD_STD GetFieldNoCopy, PVOID, LPCOLESTR, ptr VARIANT, ptr PVOID
        COM_MTD_STD PutField, ULONG, PVOID, LPCOLESTR, ptr VARIANT
        COM_MTD_STD PutFieldNoCopy, ULONG, PVOID, LPCOLESTR, ptr VARIANT
        COM_MTD_STD GetFieldNames, ptr ULONG, ptr BSTR
        COM_MTD_STD IsMatchingType, ptr IRecordInfo
        COM_MTD_STD RecordCreate
        COM_MTD_STD RecordCreateCopy, PVOID, ptr PVOID
        COM_MTD_STD RecordDestroy, PVOID
      COM_INTERFACE_END
    endif
    ifndef __IErrorLog_INTERFACE_DEFINED__
      __IErrorLog_INTERFACE_DEFINED__ equ <>
      LPERRORLOG typedef ptr IErrorLog
      externdef IID_IErrorLog:IID
      ;[...]
      COM_INTERFACE_BEG IErrorLog, IUnknown, <3127CA40-446E-11CE-8135-00AA004BB851>
        COM_MTD_STD AddError, LPCOLESTR, ptr EXCEPINFO
      COM_INTERFACE_END
    endif
    ifndef __IPropertyBag_INTERFACE_DEFINED__
      __IPropertyBag_INTERFACE_DEFINED__ equ <>
      LPPROPERTYBAG typedef ptr IPropertyBag
      externdef IID_IPropertyBag:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyBag, IUnknown, <55272A00-42CB-11CE-8135-00AA004BB851>
        COM_MTD_STD Read, LPCOLESTR, ptr VARIANT, ptr IErrorLog
        COM_MTD_STD Write, LPCOLESTR, ptr VARIANT
      COM_INTERFACE_END
      @ProtoOnce IPropertyBag_RemoteRead_Proxy, <WIN_STD_CALL_CONV :ptr IPropertyBag, :LPCOLESTR, :ptr VARIANT, :ptr IErrorLog, :DWORD, :ptr IUnknown>
      @ProtoOnce IPropertyBag_RemoteRead_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ITypeLibRegistrationReader_INTERFACE_DEFINED__
      __ITypeLibRegistrationReader_INTERFACE_DEFINED__ equ <>
      externdef IID_ITypeLibRegistrationReader:IID
      ;[...]
      COM_INTERFACE_BEG ITypeLibRegistrationReader, IUnknown, <ED6A8A2A-B160-4E77-8F73-AA7435CD5C27>
        COM_MTD_STD EnumTypeLibRegistrations, ptr ptr IEnumUnknown
      COM_INTERFACE_END
    endif
    ifndef __ITypeLibRegistration_INTERFACE_DEFINED__
      __ITypeLibRegistration_INTERFACE_DEFINED__ equ <>
      externdef IID_ITypeLibRegistration:IID
      ;[...]
      COM_INTERFACE_BEG ITypeLibRegistration, IUnknown, <76A3E735-02DF-4A12-98EB-043AD3600AF3>
        COM_MTD_STD GetGuid, ptr GUID
        COM_MTD_STD GetVersion, ptr BSTR
        COM_MTD_STD GetLcid, ptr LCID
        COM_MTD_STD GetWin32Path, ptr BSTR
        COM_MTD_STD GetWin64Path, ptr BSTR
        COM_MTD_STD GetDisplayName, ptr BSTR
        COM_MTD_STD GetFlags, ptr DWORD
        COM_MTD_STD GetHelpDir, ptr BSTR
      COM_INTERFACE_END
    endif
    externdef CLSID_TypeLibRegistrationReader:CLSID
  endif
  ;[...]
  externdef __MIDL_itf_oaidl_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_oaidl_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce CLEANLOCALSTORAGE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce VARIANT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce CLEANLOCALSTORAGE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce CLEANLOCALSTORAGE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce VARIANT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce IDispatch_Invoke_Proxy, <WIN_STD_CALL_CONV :ptr IDispatch, :DISPID, :REFIID, :LCID, :WORD, :ptr DISPPARAMS, :ptr VARIANT, :ptr EXCEPINFO, :ptr UINT>
  @ProtoOnce IDispatch_Invoke_Stub, <WIN_STD_CALL_CONV :ptr IDispatch, :DISPID, :REFIID, :LCID, :DWORD, :ptr DISPPARAMS, :ptr VARIANT, :ptr EXCEPINFO, :ptr UINT, :UINT, :ptr UINT, :ptr VARIANTARG>
  @ProtoOnce IEnumVARIANT_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumVARIANT, :ULONG, :ptr VARIANT, :ptr ULONG>
  @ProtoOnce IEnumVARIANT_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumVARIANT, :ULONG, :ptr VARIANT, :ptr ULONG>
  @ProtoOnce ITypeComp_Bind_Proxy, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :WORD, :ptr ptr ITypeInfo, :ptr DESCKIND, :ptr BINDPTR>
  @ProtoOnce ITypeComp_Bind_Stub, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :WORD, :ptr ptr ITypeInfo, :ptr DESCKIND, :ptr LPFUNCDESC, :ptr LPVARDESC, :ptr ptr ITypeComp, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce ITypeComp_BindType_Proxy, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo, :ptr ptr ITypeComp>
  @ProtoOnce ITypeComp_BindType_Stub, <WIN_STD_CALL_CONV :ptr ITypeComp, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo>
  @ProtoOnce ITypeInfo_GetTypeAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr ptr TYPEATTR>
  @ProtoOnce ITypeInfo_GetTypeAttr_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr LPTYPEATTR, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce ITypeInfo_GetFuncDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr ptr FUNCDESC>
  @ProtoOnce ITypeInfo_GetFuncDesc_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr LPFUNCDESC, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce ITypeInfo_GetVarDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr ptr VARDESC>
  @ProtoOnce ITypeInfo_GetVarDesc_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :UINT, :ptr LPVARDESC, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce ITypeInfo_GetNames_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :ptr BSTR, :UINT, :ptr UINT>
  @ProtoOnce ITypeInfo_GetNames_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :ptr BSTR, :UINT, :ptr UINT>
  @ProtoOnce ITypeInfo_GetIDsOfNames_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr LPOLESTR, :UINT, :ptr MEMBERID>
  @ProtoOnce ITypeInfo_GetIDsOfNames_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo_Invoke_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :PVOID, :MEMBERID, :WORD, :ptr DISPPARAMS, :ptr VARIANT, :ptr EXCEPINFO, :ptr UINT>
  @ProtoOnce ITypeInfo_Invoke_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo_GetDocumentation_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeInfo_GetDocumentation_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :DWORD, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeInfo_GetDllEntry_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :INVOKEKIND, :ptr BSTR, :ptr BSTR, :ptr WORD>
  @ProtoOnce ITypeInfo_GetDllEntry_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :INVOKEKIND, :DWORD, :ptr BSTR, :ptr BSTR, :ptr WORD>
  @ProtoOnce ITypeInfo_AddressOfMember_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :MEMBERID, :INVOKEKIND, :ptr PVOID>
  @ProtoOnce ITypeInfo_AddressOfMember_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo_CreateInstance_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr IUnknown, :REFIID, :ptr PVOID>
  @ProtoOnce ITypeInfo_CreateInstance_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :REFIID, :ptr ptr IUnknown>
  @ProtoOnce ITypeInfo_GetContainingTypeLib_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr ptr ITypeLib, :ptr UINT>
  @ProtoOnce ITypeInfo_GetContainingTypeLib_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr ptr ITypeLib, :ptr UINT>
  @ProtoOnce ITypeInfo_ReleaseTypeAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr TYPEATTR>
  @ProtoOnce ITypeInfo_ReleaseTypeAttr_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo_ReleaseFuncDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr FUNCDESC>
  @ProtoOnce ITypeInfo_ReleaseFuncDesc_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo_ReleaseVarDesc_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo, :ptr VARDESC>
  @ProtoOnce ITypeInfo_ReleaseVarDesc_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo>
  @ProtoOnce ITypeInfo2_GetDocumentation2_Proxy, <WIN_STD_CALL_CONV :ptr ITypeInfo2, :MEMBERID, :LCID, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeInfo2_GetDocumentation2_Stub, <WIN_STD_CALL_CONV :ptr ITypeInfo2, :MEMBERID, :LCID, :DWORD, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeLib_GetTypeInfoCount_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib>
  @ProtoOnce ITypeLib_GetTypeInfoCount_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr UINT>
  @ProtoOnce ITypeLib_GetLibAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr ptr TLIBATTR>
  @ProtoOnce ITypeLib_GetLibAttr_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr LPTLIBATTR, :ptr CLEANLOCALSTORAGE>
  @ProtoOnce ITypeLib_GetDocumentation_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :INT_, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeLib_GetDocumentation_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib, :INT_, :DWORD, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeLib_IsName_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr BOOL>
  @ProtoOnce ITypeLib_IsName_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr BOOL, :ptr BSTR>
  @ProtoOnce ITypeLib_FindName_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo, :ptr MEMBERID, :ptr USHORT>
  @ProtoOnce ITypeLib_FindName_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib, :LPOLESTR, :ULONG, :ptr ptr ITypeInfo, :ptr MEMBERID, :ptr USHORT, :ptr BSTR>
  @ProtoOnce ITypeLib_ReleaseTLibAttr_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib, :ptr TLIBATTR>
  @ProtoOnce ITypeLib_ReleaseTLibAttr_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib>
  @ProtoOnce ITypeLib2_GetLibStatistics_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib2, :ptr ULONG, :ptr ULONG>
  @ProtoOnce ITypeLib2_GetLibStatistics_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib2, :ptr ULONG, :ptr ULONG>
  @ProtoOnce ITypeLib2_GetDocumentation2_Proxy, <WIN_STD_CALL_CONV :ptr ITypeLib2, :INT_, :LCID, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce ITypeLib2_GetDocumentation2_Stub, <WIN_STD_CALL_CONV :ptr ITypeLib2, :INT_, :LCID, :DWORD, :ptr BSTR, :ptr DWORD, :ptr BSTR>
  @ProtoOnce IPropertyBag_Read_Proxy, <WIN_STD_CALL_CONV :ptr IPropertyBag, :LPCOLESTR, :ptr VARIANT, :ptr IErrorLog>
  @ProtoOnce IPropertyBag_Read_Stub, <WIN_STD_CALL_CONV :ptr IPropertyBag, :LPCOLESTR, :ptr VARIANT, :ptr IErrorLog, :DWORD, :ptr IUnknown>
endif
