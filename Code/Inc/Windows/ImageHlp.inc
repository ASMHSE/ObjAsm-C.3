;Include file created by h2inc+ version C.2.3 on (UTC) 02/01/2027 07:15:01
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\n22\header\10.0.22000.0\um\imagehlp.h
;             Created on (UTC) 11/09/2021 17:27:40
;             Last modified on (UTC) 11/09/2021 17:27:40

ifndef _IMAGEHLP_
  _IMAGEHLP_ equ <>
  include winapifamily.inc
  ifndef NONGAMESPARTITIONS
  NONGAMESPARTITIONS equ WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_PKG_WER
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    ifdef _WIN64
      ifndef _IMAGEHLP64
        ifndef _IMAGEHLP64
        _IMAGEHLP64 equ <>
        endif
      endif
    endif
    @PackPush 8
    ifndef WINTRUST_H
      include wintrust.inc
    endif
    ;[...]
    ifdef _IMAGEHLP_SOURCE_
      ifndef IMAGEAPI
      IMAGEAPI equ <__stdcall>
      endif
      ifndef DBHLP_DEPRECIATED
      DBHLP_DEPRECIATED equ <>
      endif
    else
      ifndef IMAGEAPI
      IMAGEAPI equ <DECLSPEC_IMPORT __stdcall>
      endif
      ifndef DBHLP_DEPRECIATED
      DBHLP_DEPRECIATED equ <__declspec(deprecated)>
      endif
      ;[...]
    endif
    ifndef DBHLPAPI
    DBHLPAPI equ <IMAGEAPI>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    ifndef IMAGE_SEPARATION
    IMAGE_SEPARATION equ (64 * 1024)
    endif
    LOADED_IMAGE struct @Align
      ModuleName PSTR ?
      hFile HANDLE ?
      MappedAddress PUCHAR ?
      ifdef _IMAGEHLP64
        FileHeader PIMAGE_NT_HEADERS64 ?
      else
        FileHeader PIMAGE_NT_HEADERS32 ?
      endif
      LastRvaSection PIMAGE_SECTION_HEADER ?
      NumberOfSections ULONG ?
      Sections PIMAGE_SECTION_HEADER ?
      Characteristics ULONG ?
      fSystemImage BOOLEAN ?
      fDOSImage BOOLEAN ?
      fReadOnly BOOLEAN ?
      Version UCHAR ?
      Links LIST_ENTRY <>
      SizeOfImage ULONG ?
    LOADED_IMAGE ends
    _LOADED_IMAGE typedef LOADED_IMAGE
    PLOADED_IMAGE typedef ptr LOADED_IMAGE
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    ifndef MAX_SYM_NAME
    MAX_SYM_NAME equ 2000
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, BindImage, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PCSTR>, 12
    IMAGEHLP_STATUS_REASON typedef SDWORD
    BindOutOfMemory equ 0
    BindRvaToVaFailed equ 1
    BindNoRoomInImage equ 2
    BindImportModuleFailed equ 3
    BindImportProcedureFailed equ 4
    BindImportModule equ 5
    BindImportProcedure equ 6
    BindForwarder equ 7
    BindForwarderNOT equ 8
    BindImageModified equ 9
    BindExpandFileHeaders equ 10
    BindImageComplete equ 11
    BindMismatchedSymbols equ 12
    BindSymbolsNotUpdated equ 13
    BindImportProcedure32 equ 14
    BindImportProcedure64 equ 15
    BindForwarder32 equ 16
    BindForwarder64 equ 17
    BindForwarderNOT32 equ 18
    BindForwarderNOT64 equ 19
    _IMAGEHLP_STATUS_REASON typedef IMAGEHLP_STATUS_REASON

    TYPE_PIMAGEHLP_STATUS_ROUTINE typedef proto WIN_STD_CALL_CONV :IMAGEHLP_STATUS_REASON, :PCSTR, :PCSTR, :ULONG_PTR, :ULONG_PTR
    PIMAGEHLP_STATUS_ROUTINE typedef ptr TYPE_PIMAGEHLP_STATUS_ROUTINE

    TYPE_PIMAGEHLP_STATUS_ROUTINE32 typedef proto WIN_STD_CALL_CONV :IMAGEHLP_STATUS_REASON, :PCSTR, :PCSTR, :ULONG, :ULONG_PTR
    PIMAGEHLP_STATUS_ROUTINE32 typedef ptr TYPE_PIMAGEHLP_STATUS_ROUTINE32

    TYPE_PIMAGEHLP_STATUS_ROUTINE64 typedef proto WIN_STD_CALL_CONV :IMAGEHLP_STATUS_REASON, :PCSTR, :PCSTR, :ULONG64, :ULONG_PTR
    PIMAGEHLP_STATUS_ROUTINE64 typedef ptr TYPE_PIMAGEHLP_STATUS_ROUTINE64

    @DefProto DllImport, BindImageEx, WIN_STD_CALL_CONV,, <:DWORD, :PCSTR, :PCSTR, :PCSTR, :PIMAGEHLP_STATUS_ROUTINE>, 20
    BIND_NO_BOUND_IMPORTS equ 00000001h
    BIND_NO_UPDATE equ 00000002h
    BIND_ALL_IMAGES equ 00000004h
    BIND_CACHE_IMPORT_DLLS equ 00000008h
    BIND_REPORT_64BIT_VA equ 00000010h
    @DefProto DllImport, ReBaseImage, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :BOOL, :BOOL, :BOOL, :ULONG, :ptr ULONG, :ptr ULONG_PTR, :ptr ULONG, :ptr ULONG_PTR, :ULONG>, 44
    @DefProto DllImport, ReBaseImage64, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :BOOL, :BOOL, :BOOL, :ULONG, :ptr ULONG, :ptr ULONG64, :ptr ULONG, :ptr ULONG64, :ULONG>, 44
    CHECKSUM_SUCCESS equ 0
    CHECKSUM_OPEN_FAILURE equ 1
    CHECKSUM_MAP_FAILURE equ 2
    CHECKSUM_MAPVIEW_FAILURE equ 3
    CHECKSUM_UNICODE_FAILURE equ 4
    SPLITSYM_REMOVE_PRIVATE equ 00000001h
    SPLITSYM_EXTRACT_ALL equ 00000002h
    SPLITSYM_SYMBOLPATH_IS_SRC equ 00000004h
    @DefProto DllImport, CheckSumMappedFile, WIN_STD_CALL_CONV,, <:PVOID, :DWORD, :PDWORD, :PDWORD>, 16
    @DefProto DllImport, MapFileAndCheckSumA, WIN_STD_CALL_CONV,, <:PCSTR, :PDWORD, :PDWORD>, 12
    @DefProto DllImport, MapFileAndCheckSumW, WIN_STD_CALL_CONV,, <:PCWSTR, :PDWORD, :PDWORD>, 12
    ifdef UNICODE
      MapFileAndCheckSum equ <MapFileAndCheckSumW>
    else
      ifndef MapFileAndCheckSum
      MapFileAndCheckSum equ <MapFileAndCheckSumA>
      endif
    endif
    @DefProto DllImport, GetImageConfigInformation, WIN_STD_CALL_CONV,, <:PLOADED_IMAGE, :PIMAGE_LOAD_CONFIG_DIRECTORY>, 8
    @DefProto DllImport, GetImageUnusedHeaderBytes, WIN_STD_CALL_CONV,, <:PLOADED_IMAGE, :PDWORD>, 8
    @DefProto DllImport, SetImageConfigInformation, WIN_STD_CALL_CONV,, <:PLOADED_IMAGE, :PIMAGE_LOAD_CONFIG_DIRECTORY>, 8
    CERT_PE_IMAGE_DIGEST_DEBUG_INFO equ 01h
    CERT_PE_IMAGE_DIGEST_RESOURCES equ 02h
    CERT_PE_IMAGE_DIGEST_ALL_IMPORT_INFO equ 04h
    CERT_PE_IMAGE_DIGEST_NON_PE_INFO equ 08h
    CERT_SECTION_TYPE_ANY equ 0FFh
    DIGEST_HANDLE typedef PVOID
    TYPE_DIGEST_FUNCTION typedef proto WIN_STD_CALL_CONV :DIGEST_HANDLE, :PBYTE, :DWORD
    DIGEST_FUNCTION typedef ptr TYPE_DIGEST_FUNCTION

    @DefProto DllImport, ImageGetDigestStream, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :DIGEST_FUNCTION, :DIGEST_HANDLE>, 16
    @DefProto DllImport, ImageAddCertificate, WIN_STD_CALL_CONV,, <:HANDLE, :LPWIN_CERTIFICATE, :PDWORD>, 12
    @DefProto DllImport, ImageRemoveCertificate, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD>, 8
    @DefProto DllImport, ImageEnumerateCertificates, WIN_STD_CALL_CONV,, <:HANDLE, :WORD, :PDWORD, :PDWORD, :DWORD>, 20
    @DefProto DllImport, ImageGetCertificateData, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPWIN_CERTIFICATE, :PDWORD>, 16
    @DefProto DllImport, ImageGetCertificateHeader, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :LPWIN_CERTIFICATE>, 12
    @DefProto DllImport, ImageLoad, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR>, 8
    @DefProto DllImport, ImageUnload, WIN_STD_CALL_CONV,, <:PLOADED_IMAGE>, 4
    @DefProto DllImport, MapAndLoad, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PLOADED_IMAGE, :BOOL, :BOOL>, 20
    @DefProto DllImport, UnMapAndLoad, WIN_STD_CALL_CONV,, <:PLOADED_IMAGE>, 4
    @DefProto DllImport, TouchFileTimes, WIN_STD_CALL_CONV,, <:HANDLE, :PSYSTEMTIME>, 8
    @DefProto DllImport, SplitSymbols, WIN_STD_CALL_CONV,, <:PSTR, :PCSTR, :PSTR, :ULONG>, 16
    @DefProto DllImport, UpdateDebugInfoFile, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR, :PIMAGE_NT_HEADERS32>, 16
    @DefProto DllImport, UpdateDebugInfoFileEx, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR, :PIMAGE_NT_HEADERS32, :DWORD>, 20
    ifndef ERROR_IMAGE_NOT_STRIPPED
    ERROR_IMAGE_NOT_STRIPPED equ 8800h
    endif
    ifndef ERROR_NO_DBG_POINTER
    ERROR_NO_DBG_POINTER equ 8801h
    endif
    ifndef ERROR_NO_PDB_POINTER
    ERROR_NO_PDB_POINTER equ 8802h
    endif
    TYPE_PFIND_DEBUG_FILE_CALLBACK typedef proto WIN_STD_CALL_CONV :HANDLE, :PCSTR, :PVOID
    PFIND_DEBUG_FILE_CALLBACK typedef ptr TYPE_PFIND_DEBUG_FILE_CALLBACK

    @DefProto DllImport, SymFindDebugInfoFile, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PSTR, :PFIND_DEBUG_FILE_CALLBACK, :PVOID>, 20
    TYPE_PFIND_DEBUG_FILE_CALLBACKW typedef proto WIN_STD_CALL_CONV :HANDLE, :PCWSTR, :PVOID
    PFIND_DEBUG_FILE_CALLBACKW typedef ptr TYPE_PFIND_DEBUG_FILE_CALLBACKW

    @DefProto DllImport, SymFindDebugInfoFileW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PWSTR, :PFIND_DEBUG_FILE_CALLBACKW, :PVOID>, 20
    @DefProto DllImport, FindDebugInfoFile, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR>, 12
    @DefProto DllImport, FindDebugInfoFileEx, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR, :PFIND_DEBUG_FILE_CALLBACK, :PVOID>, 20
    @DefProto DllImport, FindDebugInfoFileExW, WIN_STD_CALL_CONV,, <:PCWSTR, :PCWSTR, :PWSTR, :PFIND_DEBUG_FILE_CALLBACKW, :PVOID>, 20
    TYPE_PFINDFILEINPATHCALLBACK typedef proto WIN_STD_CALL_CONV :PCSTR, :PVOID
    PFINDFILEINPATHCALLBACK typedef ptr TYPE_PFINDFILEINPATHCALLBACK

    @DefProto DllImport, SymFindFileInPath, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PVOID, :DWORD, :DWORD, :DWORD, :PSTR, :PFINDFILEINPATHCALLBACK, :PVOID>, 40
    TYPE_PFINDFILEINPATHCALLBACKW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PVOID
    PFINDFILEINPATHCALLBACKW typedef ptr TYPE_PFINDFILEINPATHCALLBACKW

    @DefProto DllImport, SymFindFileInPathW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PVOID, :DWORD, :DWORD, :DWORD, :PWSTR, :PFINDFILEINPATHCALLBACKW, :PVOID>, 40
    TYPE_PFIND_EXE_FILE_CALLBACK typedef proto WIN_STD_CALL_CONV :HANDLE, :PCSTR, :PVOID
    PFIND_EXE_FILE_CALLBACK typedef ptr TYPE_PFIND_EXE_FILE_CALLBACK

    @DefProto DllImport, SymFindExecutableImage, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PSTR, :PFIND_EXE_FILE_CALLBACK, :PVOID>, 20
    TYPE_PFIND_EXE_FILE_CALLBACKW typedef proto WIN_STD_CALL_CONV :HANDLE, :PCWSTR, :PVOID
    PFIND_EXE_FILE_CALLBACKW typedef ptr TYPE_PFIND_EXE_FILE_CALLBACKW

    @DefProto DllImport, SymFindExecutableImageW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PWSTR, :PFIND_EXE_FILE_CALLBACKW, :PVOID>, 20
    @DefProto DllImport, FindExecutableImage, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR>, 12
    @DefProto DllImport, FindExecutableImageEx, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR, :PFIND_EXE_FILE_CALLBACK, :PVOID>, 20
    @DefProto DllImport, FindExecutableImageExW, WIN_STD_CALL_CONV,, <:PCWSTR, :PCWSTR, :PWSTR, :PFIND_EXE_FILE_CALLBACKW, :PVOID>, 20
    @DefProto DllImport, ImageNtHeader, WIN_STD_CALL_CONV,, <:PVOID>, 4
    @DefProto DllImport, ImageDirectoryEntryToDataEx, WIN_STD_CALL_CONV,, <:PVOID, :BOOLEAN, :USHORT, :PULONG, :ptr PIMAGE_SECTION_HEADER>, 20
    @DefProto DllImport, ImageDirectoryEntryToData, WIN_STD_CALL_CONV,, <:PVOID, :BOOLEAN, :USHORT, :PULONG>, 16
    @DefProto DllImport, ImageRvaToSection, WIN_STD_CALL_CONV,, <:PIMAGE_NT_HEADERS, :PVOID, :ULONG>, 12
    @DefProto DllImport, ImageRvaToVa, WIN_STD_CALL_CONV,, <:PIMAGE_NT_HEADERS, :PVOID, :ULONG, :ptr PIMAGE_SECTION_HEADER>, 16
    ifndef _WIN64
      IMAGE_DEBUG_INFORMATION struct @Align
        List LIST_ENTRY <>
        ReservedSize DWORD ?
        ReservedMappedBase PVOID ?
        ReservedMachine USHORT ?
        ReservedCharacteristics USHORT ?
        ReservedCheckSum DWORD ?
        ImageBase DWORD ?
        SizeOfImage DWORD ?
        ReservedNumberOfSections DWORD ?
        ReservedSections PIMAGE_SECTION_HEADER ?
        ReservedExportedNamesSize DWORD ?
        ReservedExportedNames PSTR ?
        ReservedNumberOfFunctionTableEntries DWORD ?
        ReservedFunctionTableEntries PIMAGE_FUNCTION_ENTRY ?
        ReservedLowestFunctionStartingAddress DWORD ?
        ReservedHighestFunctionEndingAddress DWORD ?
        ReservedNumberOfFpoTableEntries DWORD ?
        ReservedFpoTableEntries PFPO_DATA ?
        SizeOfCoffSymbols DWORD ?
        CoffSymbols PIMAGE_COFF_SYMBOLS_HEADER ?
        ReservedSizeOfCodeViewSymbols DWORD ?
        ReservedCodeViewSymbols PVOID ?
        ImageFilePath PSTR ?
        ImageFileName PSTR ?
        ReservedDebugFilePath PSTR ?
        ReservedTimeDateStamp DWORD ?
        ReservedRomImage BOOL ?
        ReservedDebugDirectory PIMAGE_DEBUG_DIRECTORY ?
        ReservedNumberOfDebugDirectories DWORD ?
        ReservedOriginalFunctionTableBaseAddress DWORD ?
        Reserved DWORD 2 dup (?)
      IMAGE_DEBUG_INFORMATION ends
      _IMAGE_DEBUG_INFORMATION typedef IMAGE_DEBUG_INFORMATION
      PIMAGE_DEBUG_INFORMATION typedef ptr IMAGE_DEBUG_INFORMATION
      @DefProto DllImport, MapDebugInformation, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :ULONG>, 16
      @DefProto DllImport, UnmapDebugInformation, WIN_STD_CALL_CONV,, <:PIMAGE_DEBUG_INFORMATION>, 4
    endif
    @DefProto DllImport, SearchTreeForFile, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :PSTR>, 12
    @DefProto DllImport, SearchTreeForFileW, WIN_STD_CALL_CONV,, <:PCWSTR, :PCWSTR, :PWSTR>, 12
    TYPE_PENUMDIRTREE_CALLBACK typedef proto WIN_STD_CALL_CONV :PCSTR, :PVOID
    PENUMDIRTREE_CALLBACK typedef ptr TYPE_PENUMDIRTREE_CALLBACK

    @DefProto DllImport, EnumDirTree, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PSTR, :PENUMDIRTREE_CALLBACK, :PVOID>, 24
    TYPE_PENUMDIRTREE_CALLBACKW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PVOID
    PENUMDIRTREE_CALLBACKW typedef ptr TYPE_PENUMDIRTREE_CALLBACKW

    @DefProto DllImport, EnumDirTreeW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PWSTR, :PENUMDIRTREE_CALLBACKW, :PVOID>, 24
    @DefProto DllImport, MakeSureDirectoryPathExists, WIN_STD_CALL_CONV,, <:PCSTR>, 4
    ifndef UNDNAME_COMPLETE
    UNDNAME_COMPLETE equ (0000h)
    endif
    ifndef UNDNAME_NO_LEADING_UNDERSCORES
    UNDNAME_NO_LEADING_UNDERSCORES equ (0001h)
    endif
    ifndef UNDNAME_NO_MS_KEYWORDS
    UNDNAME_NO_MS_KEYWORDS equ (0002h)
    endif
    ifndef UNDNAME_NO_FUNCTION_RETURNS
    UNDNAME_NO_FUNCTION_RETURNS equ (0004h)
    endif
    ifndef UNDNAME_NO_ALLOCATION_MODEL
    UNDNAME_NO_ALLOCATION_MODEL equ (0008h)
    endif
    ifndef UNDNAME_NO_ALLOCATION_LANGUAGE
    UNDNAME_NO_ALLOCATION_LANGUAGE equ (0010h)
    endif
    ifndef UNDNAME_NO_MS_THISTYPE
    UNDNAME_NO_MS_THISTYPE equ (0020h)
    endif
    ifndef UNDNAME_NO_CV_THISTYPE
    UNDNAME_NO_CV_THISTYPE equ (0040h)
    endif
    ifndef UNDNAME_NO_THISTYPE
    UNDNAME_NO_THISTYPE equ (0060h)
    endif
    ifndef UNDNAME_NO_ACCESS_SPECIFIERS
    UNDNAME_NO_ACCESS_SPECIFIERS equ (0080h)
    endif
    ifndef UNDNAME_NO_THROW_SIGNATURES
    UNDNAME_NO_THROW_SIGNATURES equ (0100h)
    endif
    ifndef UNDNAME_NO_MEMBER_TYPE
    UNDNAME_NO_MEMBER_TYPE equ (0200h)
    endif
    ifndef UNDNAME_NO_RETURN_UDT_MODEL
    UNDNAME_NO_RETURN_UDT_MODEL equ (0400h)
    endif
    ifndef UNDNAME_32_BIT_DECODE
    UNDNAME_32_BIT_DECODE equ (0800h)
    endif
    ifndef UNDNAME_NAME_ONLY
    UNDNAME_NAME_ONLY equ (1000h)
    endif
    ifndef UNDNAME_NO_ARGUMENTS
    UNDNAME_NO_ARGUMENTS equ (2000h)
    endif
    ifndef UNDNAME_NO_SPECIAL_SYMS
    UNDNAME_NO_SPECIAL_SYMS equ (4000h)
    endif
    @DefProto DllImport, UnDecorateSymbolName, WIN_STD_CALL_CONV,, <:PCSTR, :PSTR, :DWORD, :DWORD>, 16
    @DefProto DllImport, UnDecorateSymbolNameW, WIN_STD_CALL_CONV,, <:PCWSTR, :PWSTR, :DWORD, :DWORD>, 16
    ifndef DBHHEADER_DEBUGDIRS
    DBHHEADER_DEBUGDIRS equ 1h
    endif
    ifndef DBHHEADER_CVMISC
    DBHHEADER_CVMISC equ 2h
    endif
    ifndef DBHHEADER_PDBGUID
    DBHHEADER_PDBGUID equ 3h
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    MODLOAD_DATA struct @Align
      ssize DWORD ?
      ssig DWORD ?
      data PVOID ?
      size_ DWORD ?
      flags DWORD ?
    MODLOAD_DATA ends
    _MODLOAD_DATA typedef MODLOAD_DATA
    PMODLOAD_DATA typedef ptr MODLOAD_DATA
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    MODLOAD_CVMISC struct @Align
      oCV DWORD ?
      cCV size_t ?
      oMisc DWORD ?
      cMisc size_t ?
      dtImage DWORD ?
      cImage DWORD ?
    MODLOAD_CVMISC ends
    _MODLOAD_CVMISC typedef MODLOAD_CVMISC
    PMODLOAD_CVMISC typedef ptr MODLOAD_CVMISC
    MODLOAD_PDBGUID_PDBAGE struct @Align
      PdbGuid GUID <>
      PdbAge DWORD ?
    MODLOAD_PDBGUID_PDBAGE ends
    _MODLOAD_PDBGUID_PDBAGE typedef MODLOAD_PDBGUID_PDBAGE
    PMODLOAD_PDBGUID_PDBAGE typedef ptr MODLOAD_PDBGUID_PDBAGE
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    ADDRESS_MODE typedef SDWORD
    AddrMode1616 equ 0
    AddrMode1632 equ 1
    AddrModeReal equ 2
    AddrModeFlat equ 3

    ADDRESS64 struct @Align
      Offset_ DWORD64 ?
      Segment_ WORD ?
      Mode ADDRESS_MODE ?
    ADDRESS64 ends
    _tagADDRESS64 typedef ADDRESS64
    LPADDRESS64 typedef ptr ADDRESS64
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef ADDRESS
      ADDRESS equ <ADDRESS64>
      endif
      ifndef LPADDRESS
      LPADDRESS equ <LPADDRESS64>
      endif
    else
      ADDRESS struct 4
        Offset_ DWORD ?
        Segment_ WORD ?
        Mode ADDRESS_MODE ?
      ADDRESS ends
      _tagADDRESS typedef ADDRESS
      LPADDRESS typedef ptr ADDRESS
      Address32To64 proto WIN_STD_CALL_CONV :LPADDRESS, :LPADDRESS64
      Address64To32 proto WIN_STD_CALL_CONV :LPADDRESS64, :LPADDRESS
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    KDHELP64 struct @Align
      Thread DWORD64 ?
      ThCallbackStack DWORD ?
      ThCallbackBStore DWORD ?
      NextCallback DWORD ?
      FramePointer DWORD ?
      KiCallUserMode DWORD64 ?
      KeUserCallbackDispatcher DWORD64 ?
      SystemRangeStart DWORD64 ?
      KiUserExceptionDispatcher DWORD64 ?
      StackBase DWORD64 ?
      StackLimit DWORD64 ?
      BuildVersion DWORD ?
      RetpolineStubFunctionTableSize DWORD ?
      RetpolineStubFunctionTable DWORD64 ?
      RetpolineStubOffset DWORD ?
      RetpolineStubSize DWORD ?
      Reserved0 DWORD64 2 dup (?)
    KDHELP64 ends
    _KDHELP64 typedef KDHELP64
    PKDHELP64 typedef ptr KDHELP64
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef KDHELP
      KDHELP equ <KDHELP64>
      endif
      ifndef PKDHELP
      PKDHELP equ <PKDHELP64>
      endif
    else
      KDHELP struct @Align
        Thread DWORD ?
        ThCallbackStack DWORD ?
        NextCallback DWORD ?
        FramePointer DWORD ?
        KiCallUserMode DWORD ?
        KeUserCallbackDispatcher DWORD ?
        SystemRangeStart DWORD ?
        ThCallbackBStore DWORD ?
        KiUserExceptionDispatcher DWORD ?
        StackBase DWORD ?
        StackLimit DWORD ?
        Reserved DWORD 5 dup (?)
      KDHELP ends
      _KDHELP typedef KDHELP
      PKDHELP typedef ptr KDHELP
    endif
    if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
      KdHelp32To64 proto WIN_STD_CALL_CONV :PKDHELP, :PKDHELP64
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    STACKFRAME64 struct @Align
      AddrPC ADDRESS64 <>
      AddrReturn ADDRESS64 <>
      AddrFrame ADDRESS64 <>
      AddrStack ADDRESS64 <>
      AddrBStore ADDRESS64 <>
      FuncTableEntry PVOID ?
      Params DWORD64 4 dup (?)
      Far_ BOOL ?
      Virtual BOOL ?
      Reserved DWORD64 3 dup (?)
      KdHelp KDHELP64 <>
    STACKFRAME64 ends
    _tagSTACKFRAME64 typedef STACKFRAME64
    LPSTACKFRAME64 typedef ptr STACKFRAME64
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    ifndef INLINE_FRAME_CONTEXT_INIT
    INLINE_FRAME_CONTEXT_INIT equ 0
    endif
    ifndef INLINE_FRAME_CONTEXT_IGNORE
    INLINE_FRAME_CONTEXT_IGNORE equ 0FFFFFFFFh
    endif
    STACKFRAME_EX struct @Align
      AddrPC ADDRESS64 <>
      AddrReturn ADDRESS64 <>
      AddrFrame ADDRESS64 <>
      AddrStack ADDRESS64 <>
      AddrBStore ADDRESS64 <>
      FuncTableEntry PVOID ?
      Params DWORD64 4 dup (?)
      Far_ BOOL ?
      Virtual BOOL ?
      Reserved DWORD64 3 dup (?)
      KdHelp KDHELP64 <>
      StackFrameSize DWORD ?
      InlineFrameContext DWORD ?
    STACKFRAME_EX ends
    _tagSTACKFRAME_EX typedef STACKFRAME_EX
    LPSTACKFRAME_EX typedef ptr STACKFRAME_EX
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef STACKFRAME
      STACKFRAME equ <STACKFRAME64>
      endif
      ifndef LPSTACKFRAME
      LPSTACKFRAME equ <LPSTACKFRAME64>
      endif
    else
      STACKFRAME struct @Align
        AddrPC ADDRESS <>
        AddrReturn ADDRESS <>
        AddrFrame ADDRESS <>
        AddrStack ADDRESS <>
        FuncTableEntry PVOID ?
        Params DWORD 4 dup (?)
        Far_ BOOL ?
        Virtual BOOL ?
        Reserved DWORD 3 dup (?)
        KdHelp KDHELP <>
        AddrBStore ADDRESS <>
      STACKFRAME ends
      _tagSTACKFRAME typedef STACKFRAME
      LPSTACKFRAME typedef ptr STACKFRAME
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    TYPE_PREAD_PROCESS_MEMORY_ROUTINE64 typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD64, :PVOID, :DWORD, :LPDWORD
    PREAD_PROCESS_MEMORY_ROUTINE64 typedef ptr TYPE_PREAD_PROCESS_MEMORY_ROUTINE64

    TYPE_PFUNCTION_TABLE_ACCESS_ROUTINE64 typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD64
    PFUNCTION_TABLE_ACCESS_ROUTINE64 typedef ptr TYPE_PFUNCTION_TABLE_ACCESS_ROUTINE64

    TYPE_PGET_MODULE_BASE_ROUTINE64 typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD64
    PGET_MODULE_BASE_ROUTINE64 typedef ptr TYPE_PGET_MODULE_BASE_ROUTINE64

    TYPE_PTRANSLATE_ADDRESS_ROUTINE64 typedef proto WIN_STD_CALL_CONV :HANDLE, :HANDLE, :LPADDRESS64
    PTRANSLATE_ADDRESS_ROUTINE64 typedef ptr TYPE_PTRANSLATE_ADDRESS_ROUTINE64

    @DefProto DllImport, StackWalk64, WIN_STD_CALL_CONV,, <:DWORD,:HANDLE,:HANDLE,:LPSTACKFRAME64,:PVOID,:PREAD_PROCESS_MEMORY_ROUTINE64,:PFUNCTION_TABLE_ACCESS_ROUTINE64,:PGET_MODULE_BASE_ROUTINE64,:PTRANSLATE_ADDRESS_ROUTINE64>, 36
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    ifndef SYM_STKWALK_DEFAULT
    SYM_STKWALK_DEFAULT equ 00000000h
    endif
    ifndef SYM_STKWALK_FORCE_FRAMEPTR
    SYM_STKWALK_FORCE_FRAMEPTR equ 00000001h
    endif
    ifndef SYM_STKWALK_ZEROEXTEND_PTRS
    SYM_STKWALK_ZEROEXTEND_PTRS equ 00000002h
    endif
    @DefProto DllImport, StackWalkEx, WIN_STD_CALL_CONV,, <:DWORD,:HANDLE,:HANDLE,:LPSTACKFRAME_EX,:PVOID,:PREAD_PROCESS_MEMORY_ROUTINE64,:PFUNCTION_TABLE_ACCESS_ROUTINE64,:PGET_MODULE_BASE_ROUTINE64,:PTRANSLATE_ADDRESS_ROUTINE64,:DWORD>, 40
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef PREAD_PROCESS_MEMORY_ROUTINE
      PREAD_PROCESS_MEMORY_ROUTINE equ <PREAD_PROCESS_MEMORY_ROUTINE64>
      endif
      ifndef PFUNCTION_TABLE_ACCESS_ROUTINE
      PFUNCTION_TABLE_ACCESS_ROUTINE equ <PFUNCTION_TABLE_ACCESS_ROUTINE64>
      endif
      ifndef PGET_MODULE_BASE_ROUTINE
      PGET_MODULE_BASE_ROUTINE equ <PGET_MODULE_BASE_ROUTINE64>
      endif
      ifndef PTRANSLATE_ADDRESS_ROUTINE
      PTRANSLATE_ADDRESS_ROUTINE equ <PTRANSLATE_ADDRESS_ROUTINE64>
      endif
      ifndef StackWalk
      StackWalk equ <StackWalk64>
      endif
    else
      TYPE_PREAD_PROCESS_MEMORY_ROUTINE typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD, :PVOID, :DWORD, :PDWORD
      PREAD_PROCESS_MEMORY_ROUTINE typedef ptr TYPE_PREAD_PROCESS_MEMORY_ROUTINE

      TYPE_PFUNCTION_TABLE_ACCESS_ROUTINE typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD
      PFUNCTION_TABLE_ACCESS_ROUTINE typedef ptr TYPE_PFUNCTION_TABLE_ACCESS_ROUTINE

      TYPE_PGET_MODULE_BASE_ROUTINE typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD
      PGET_MODULE_BASE_ROUTINE typedef ptr TYPE_PGET_MODULE_BASE_ROUTINE

      TYPE_PTRANSLATE_ADDRESS_ROUTINE typedef proto WIN_STD_CALL_CONV :HANDLE, :HANDLE, :LPADDRESS
      PTRANSLATE_ADDRESS_ROUTINE typedef ptr TYPE_PTRANSLATE_ADDRESS_ROUTINE

      @DefProto DllImport, StackWalk, WIN_STD_CALL_CONV,, <:DWORD, :HANDLE, :HANDLE, :LPSTACKFRAME, :PVOID, :PREAD_PROCESS_MEMORY_ROUTINE, :PFUNCTION_TABLE_ACCESS_ROUTINE, :PGET_MODULE_BASE_ROUTINE, :PTRANSLATE_ADDRESS_ROUTINE>, 36
    endif
    ifndef API_VERSION_NUMBER
    API_VERSION_NUMBER equ 12
    endif
    API_VERSION struct @Align
      MajorVersion USHORT ?
      MinorVersion USHORT ?
      Revision USHORT ?
      Reserved USHORT ?
    API_VERSION ends
    LPAPI_VERSION typedef ptr API_VERSION
    @DefProto DllImport, ImagehlpApiVersion, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, ImagehlpApiVersionEx, WIN_STD_CALL_CONV,, <:LPAPI_VERSION>, 4
    @DefProto DllImport, GetTimestampForLoadedLibrary, WIN_STD_CALL_CONV,, <:HMODULE>, 4
    TYPE_PSYM_ENUMMODULES_CALLBACK64 typedef proto WIN_STD_CALL_CONV :PCSTR, :DWORD64, :PVOID
    PSYM_ENUMMODULES_CALLBACK64 typedef ptr TYPE_PSYM_ENUMMODULES_CALLBACK64

    TYPE_PSYM_ENUMMODULES_CALLBACKW64 typedef proto WIN_STD_CALL_CONV :PCWSTR, :DWORD64, :PVOID
    PSYM_ENUMMODULES_CALLBACKW64 typedef ptr TYPE_PSYM_ENUMMODULES_CALLBACKW64

    TYPE_PENUMLOADED_MODULES_CALLBACK64 typedef proto WIN_STD_CALL_CONV :PCSTR, :DWORD64, :ULONG, :PVOID
    PENUMLOADED_MODULES_CALLBACK64 typedef ptr TYPE_PENUMLOADED_MODULES_CALLBACK64

    TYPE_PENUMLOADED_MODULES_CALLBACKW64 typedef proto WIN_STD_CALL_CONV :PCWSTR, :DWORD64, :ULONG, :PVOID
    PENUMLOADED_MODULES_CALLBACKW64 typedef ptr TYPE_PENUMLOADED_MODULES_CALLBACKW64

    TYPE_PSYM_ENUMSYMBOLS_CALLBACK64 typedef proto WIN_STD_CALL_CONV :PCSTR, :DWORD64, :ULONG, :PVOID
    PSYM_ENUMSYMBOLS_CALLBACK64 typedef ptr TYPE_PSYM_ENUMSYMBOLS_CALLBACK64

    TYPE_PSYM_ENUMSYMBOLS_CALLBACK64W typedef proto WIN_STD_CALL_CONV :PCWSTR, :DWORD64, :ULONG, :PVOID
    PSYM_ENUMSYMBOLS_CALLBACK64W typedef ptr TYPE_PSYM_ENUMSYMBOLS_CALLBACK64W

    TYPE_PSYMBOL_REGISTERED_CALLBACK64 typedef proto WIN_STD_CALL_CONV :HANDLE, :ULONG, :ULONG64, :ULONG64
    PSYMBOL_REGISTERED_CALLBACK64 typedef ptr TYPE_PSYMBOL_REGISTERED_CALLBACK64

    TYPE_PSYMBOL_FUNCENTRY_CALLBACK typedef proto WIN_STD_CALL_CONV :HANDLE, :DWORD, :PVOID
    PSYMBOL_FUNCENTRY_CALLBACK typedef ptr TYPE_PSYMBOL_FUNCENTRY_CALLBACK

    TYPE_PSYMBOL_FUNCENTRY_CALLBACK64 typedef proto WIN_STD_CALL_CONV :HANDLE, :ULONG64, :ULONG64
    PSYMBOL_FUNCENTRY_CALLBACK64 typedef ptr TYPE_PSYMBOL_FUNCENTRY_CALLBACK64

    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef PSYM_ENUMMODULES_CALLBACK
      PSYM_ENUMMODULES_CALLBACK equ <PSYM_ENUMMODULES_CALLBACK64>
      endif
      ifndef PSYM_ENUMSYMBOLS_CALLBACK
      PSYM_ENUMSYMBOLS_CALLBACK equ <PSYM_ENUMSYMBOLS_CALLBACK64>
      endif
      ifndef PSYM_ENUMSYMBOLS_CALLBACKW
      PSYM_ENUMSYMBOLS_CALLBACKW equ <PSYM_ENUMSYMBOLS_CALLBACK64W>
      endif
      ifndef PENUMLOADED_MODULES_CALLBACK
      PENUMLOADED_MODULES_CALLBACK equ <PENUMLOADED_MODULES_CALLBACK64>
      endif
      ifndef PSYMBOL_REGISTERED_CALLBACK
      PSYMBOL_REGISTERED_CALLBACK equ <PSYMBOL_REGISTERED_CALLBACK64>
      endif
      ifndef PSYMBOL_FUNCENTRY_CALLBACK
      PSYMBOL_FUNCENTRY_CALLBACK equ <PSYMBOL_FUNCENTRY_CALLBACK64>
      endif
    else
      TYPE_PSYM_ENUMMODULES_CALLBACK typedef proto WIN_STD_CALL_CONV :PCSTR, :ULONG, :PVOID
      PSYM_ENUMMODULES_CALLBACK typedef ptr TYPE_PSYM_ENUMMODULES_CALLBACK

      TYPE_PSYM_ENUMSYMBOLS_CALLBACK typedef proto WIN_STD_CALL_CONV :PCSTR, :ULONG, :ULONG, :PVOID
      PSYM_ENUMSYMBOLS_CALLBACK typedef ptr TYPE_PSYM_ENUMSYMBOLS_CALLBACK

      TYPE_PSYM_ENUMSYMBOLS_CALLBACKW typedef proto WIN_STD_CALL_CONV :PCWSTR, :ULONG, :ULONG, :PVOID
      PSYM_ENUMSYMBOLS_CALLBACKW typedef ptr TYPE_PSYM_ENUMSYMBOLS_CALLBACKW

      TYPE_PENUMLOADED_MODULES_CALLBACK typedef proto WIN_STD_CALL_CONV :PCSTR, :ULONG, :ULONG, :PVOID
      PENUMLOADED_MODULES_CALLBACK typedef ptr TYPE_PENUMLOADED_MODULES_CALLBACK

      TYPE_PSYMBOL_REGISTERED_CALLBACK typedef proto WIN_STD_CALL_CONV :HANDLE, :ULONG, :PVOID, :PVOID
      PSYMBOL_REGISTERED_CALLBACK typedef ptr TYPE_PSYMBOL_REGISTERED_CALLBACK

    endif
    ifdef _NO_CVCONST_H
      SymTagEnum typedef SDWORD
      SymTagNull equ 0
      SymTagExe equ 1
      SymTagCompiland equ 2
      SymTagCompilandDetails equ 3
      SymTagCompilandEnv equ 4
      SymTagFunction equ 5
      SymTagBlock equ 6
      SymTagData equ 7
      SymTagAnnotation equ 8
      SymTagLabel equ 9
      SymTagPublicSymbol equ 10
      SymTagUDT equ 11
      SymTagEnum equ 12
      SymTagFunctionType equ 13
      SymTagPointerType equ 14
      SymTagArrayType equ 15
      SymTagBaseType equ 16
      SymTagTypedef equ 17
      SymTagBaseClass equ 18
      SymTagFriend equ 19
      SymTagFunctionArgType equ 20
      SymTagFuncDebugStart equ 21
      SymTagFuncDebugEnd equ 22
      SymTagUsingNamespace equ 23
      SymTagVTableShape equ 24
      SymTagVTable equ 25
      SymTagCustom equ 26
      SymTagThunk equ 27
      SymTagCustomType equ 28
      SymTagManagedType equ 29
      SymTagDimension equ 30
      SymTagCallSite equ 31
      SymTagInlineSite equ 32
      SymTagBaseInterface equ 33
      SymTagVectorType equ 34
      SymTagMatrixType equ 35
      SymTagHLSLType equ 36
      SymTagCaller equ 37
      SymTagCallee equ 38
      SymTagExport equ 39
      SymTagHeapAllocationSite equ 40
      SymTagCoffGroup equ 41
      SymTagMax equ 42

    endif
    ifndef SYMFLAG_VALUEPRESENT
    SYMFLAG_VALUEPRESENT equ 00000001h
    endif
    ifndef SYMFLAG_REGISTER
    SYMFLAG_REGISTER equ 00000008h
    endif
    ifndef SYMFLAG_REGREL
    SYMFLAG_REGREL equ 00000010h
    endif
    ifndef SYMFLAG_FRAMEREL
    SYMFLAG_FRAMEREL equ 00000020h
    endif
    ifndef SYMFLAG_PARAMETER
    SYMFLAG_PARAMETER equ 00000040h
    endif
    ifndef SYMFLAG_LOCAL
    SYMFLAG_LOCAL equ 00000080h
    endif
    ifndef SYMFLAG_CONSTANT
    SYMFLAG_CONSTANT equ 00000100h
    endif
    ifndef SYMFLAG_EXPORT
    SYMFLAG_EXPORT equ 00000200h
    endif
    ifndef SYMFLAG_FORWARDER
    SYMFLAG_FORWARDER equ 00000400h
    endif
    ifndef SYMFLAG_FUNCTION
    SYMFLAG_FUNCTION equ 00000800h
    endif
    ifndef SYMFLAG_VIRTUAL
    SYMFLAG_VIRTUAL equ 00001000h
    endif
    ifndef SYMFLAG_THUNK
    SYMFLAG_THUNK equ 00002000h
    endif
    ifndef SYMFLAG_TLSREL
    SYMFLAG_TLSREL equ 00004000h
    endif
    ifndef SYMFLAG_SLOT
    SYMFLAG_SLOT equ 00008000h
    endif
    ifndef SYMFLAG_ILREL
    SYMFLAG_ILREL equ 00010000h
    endif
    ifndef SYMFLAG_METADATA
    SYMFLAG_METADATA equ 00020000h
    endif
    ifndef SYMFLAG_CLR_TOKEN
    SYMFLAG_CLR_TOKEN equ 00040000h
    endif
    ifndef SYMFLAG_NULL
    SYMFLAG_NULL equ 00080000h
    endif
    ifndef SYMFLAG_FUNC_NO_RETURN
    SYMFLAG_FUNC_NO_RETURN equ 00100000h
    endif
    ifndef SYMFLAG_SYNTHETIC_ZEROBASE
    SYMFLAG_SYNTHETIC_ZEROBASE equ 00200000h
    endif
    ifndef SYMFLAG_PUBLIC_CODE
    SYMFLAG_PUBLIC_CODE equ 00400000h
    endif
    ifndef SYMFLAG_REGREL_ALIASINDIR
    SYMFLAG_REGREL_ALIASINDIR equ 00800000h
    endif
    ifndef SYMFLAG_FIXUP_ARM64X
    SYMFLAG_FIXUP_ARM64X equ 01000000h
    endif
    ifndef SYMFLAG_GLOBAL
    SYMFLAG_GLOBAL equ 02000000h
    endif
    ifndef SYMFLAG_RESET
    SYMFLAG_RESET equ 80000000h
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    SYM_TYPE typedef SDWORD
    SymNone equ 0
    SymCoff equ 1
    SymCv equ 2
    SymPdb equ 3
    SymExport equ 4
    SymDeferred equ 5
    SymSym equ 6
    SymDia equ 7
    SymVirtual equ 8
    NumSymTypes equ 9

    IMAGEHLP_SYMBOL64 struct @Align
      SizeOfStruct DWORD ?
      Address DWORD64 ?
      Size_ DWORD ?
      Flags DWORD ?
      MaxNameLength DWORD ?
      Name_ CHAR 1 dup (?)
    IMAGEHLP_SYMBOL64 ends
    _IMAGEHLP_SYMBOL64 typedef IMAGEHLP_SYMBOL64
    PIMAGEHLP_SYMBOL64 typedef ptr IMAGEHLP_SYMBOL64
    IMAGEHLP_SYMBOL64_PACKAGE struct @Align
      sym IMAGEHLP_SYMBOL64 <>
      name_ CHAR MAX_SYM_NAME + 1 dup (?)
    IMAGEHLP_SYMBOL64_PACKAGE ends
    _IMAGEHLP_SYMBOL64_PACKAGE typedef IMAGEHLP_SYMBOL64_PACKAGE
    PIMAGEHLP_SYMBOL64_PACKAGE typedef ptr IMAGEHLP_SYMBOL64_PACKAGE
    IMAGEHLP_SYMBOLW64 struct @Align
      SizeOfStruct DWORD ?
      Address DWORD64 ?
      Size_ DWORD ?
      Flags DWORD ?
      MaxNameLength DWORD ?
      Name_ WCHAR 1 dup (?)
    IMAGEHLP_SYMBOLW64 ends
    _IMAGEHLP_SYMBOLW64 typedef IMAGEHLP_SYMBOLW64
    PIMAGEHLP_SYMBOLW64 typedef ptr IMAGEHLP_SYMBOLW64
    IMAGEHLP_SYMBOLW64_PACKAGE struct @Align
      sym IMAGEHLP_SYMBOLW64 <>
      name_ WCHAR MAX_SYM_NAME + 1 dup (?)
    IMAGEHLP_SYMBOLW64_PACKAGE ends
    _IMAGEHLP_SYMBOLW64_PACKAGE typedef IMAGEHLP_SYMBOLW64_PACKAGE
    PIMAGEHLP_SYMBOLW64_PACKAGE typedef ptr IMAGEHLP_SYMBOLW64_PACKAGE
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef IMAGEHLP_SYMBOL
      IMAGEHLP_SYMBOL equ <IMAGEHLP_SYMBOL64>
      endif
      ifndef PIMAGEHLP_SYMBOL
      PIMAGEHLP_SYMBOL equ <PIMAGEHLP_SYMBOL64>
      endif
      ifndef IMAGEHLP_SYMBOL_PACKAGE
      IMAGEHLP_SYMBOL_PACKAGE equ <IMAGEHLP_SYMBOL64_PACKAGE>
      endif
      ifndef PIMAGEHLP_SYMBOL_PACKAGE
      PIMAGEHLP_SYMBOL_PACKAGE equ <PIMAGEHLP_SYMBOL64_PACKAGE>
      endif
      ifndef IMAGEHLP_SYMBOLW
      IMAGEHLP_SYMBOLW equ <IMAGEHLP_SYMBOLW64>
      endif
      ifndef PIMAGEHLP_SYMBOLW
      PIMAGEHLP_SYMBOLW equ <PIMAGEHLP_SYMBOLW64>
      endif
      ifndef IMAGEHLP_SYMBOLW_PACKAGE
      IMAGEHLP_SYMBOLW_PACKAGE equ <IMAGEHLP_SYMBOLW64_PACKAGE>
      endif
      ifndef PIMAGEHLP_SYMBOLW_PACKAGE
      PIMAGEHLP_SYMBOLW_PACKAGE equ <PIMAGEHLP_SYMBOLW64_PACKAGE>
      endif
    else
      IMAGEHLP_SYMBOL struct @Align
        SizeOfStruct DWORD ?
        Address DWORD ?
        Size_ DWORD ?
        Flags DWORD ?
        MaxNameLength DWORD ?
        Name_ CHAR 1 dup (?)
      IMAGEHLP_SYMBOL ends
      _IMAGEHLP_SYMBOL typedef IMAGEHLP_SYMBOL
      PIMAGEHLP_SYMBOL typedef ptr IMAGEHLP_SYMBOL
      IMAGEHLP_SYMBOL_PACKAGE struct @Align
        sym IMAGEHLP_SYMBOL <>
        name_ CHAR MAX_SYM_NAME + 1 dup (?)
      IMAGEHLP_SYMBOL_PACKAGE ends
      _IMAGEHLP_SYMBOL_PACKAGE typedef IMAGEHLP_SYMBOL_PACKAGE
      PIMAGEHLP_SYMBOL_PACKAGE typedef ptr IMAGEHLP_SYMBOL_PACKAGE
      IMAGEHLP_SYMBOLW struct @Align
        SizeOfStruct DWORD ?
        Address DWORD ?
        Size_ DWORD ?
        Flags DWORD ?
        MaxNameLength DWORD ?
        Name_ WCHAR 1 dup (?)
      IMAGEHLP_SYMBOLW ends
      _IMAGEHLP_SYMBOLW typedef IMAGEHLP_SYMBOLW
      PIMAGEHLP_SYMBOLW typedef ptr IMAGEHLP_SYMBOLW
      IMAGEHLP_SYMBOLW_PACKAGE struct @Align
        sym IMAGEHLP_SYMBOLW <>
        name_ WCHAR MAX_SYM_NAME + 1 dup (?)
      IMAGEHLP_SYMBOLW_PACKAGE ends
      _IMAGEHLP_SYMBOLW_PACKAGE typedef IMAGEHLP_SYMBOLW_PACKAGE
      PIMAGEHLP_SYMBOLW_PACKAGE typedef ptr IMAGEHLP_SYMBOLW_PACKAGE
    endif
    IMAGEHLP_MODULE64 struct @Align
      SizeOfStruct DWORD ?
      BaseOfImage DWORD64 ?
      ImageSize DWORD ?
      TimeDateStamp DWORD ?
      CheckSum DWORD ?
      NumSyms DWORD ?
      SymType SYM_TYPE ?
      ModuleName CHAR 32 dup (?)
      ImageName CHAR 256 dup (?)
      LoadedImageName CHAR 256 dup (?)
      LoadedPdbName CHAR 256 dup (?)
      CVSig DWORD ?
      CVData CHAR MAX_PATH * 3 dup (?)
      PdbSig DWORD ?
      PdbSig70 GUID <>
      PdbAge DWORD ?
      PdbUnmatched BOOL ?
      DbgUnmatched BOOL ?
      LineNumbers BOOL ?
      GlobalSymbols BOOL ?
      TypeInfo BOOL ?
      SourceIndexed BOOL ?
      Publics BOOL ?
      MachineType DWORD ?
      Reserved DWORD ?
    IMAGEHLP_MODULE64 ends
    _IMAGEHLP_MODULE64 typedef IMAGEHLP_MODULE64
    PIMAGEHLP_MODULE64 typedef ptr IMAGEHLP_MODULE64
    IMAGEHLP_MODULE64_EX struct @Align
      Module IMAGEHLP_MODULE64 <>
      RegionFlags DWORD ?
    IMAGEHLP_MODULE64_EX ends
    _IMAGEHLP_MODULE64_EX typedef IMAGEHLP_MODULE64_EX
    PIMAGEHLP_MODULE64_EX typedef ptr IMAGEHLP_MODULE64_EX
    IMAGEHLP_MODULEW64 struct @Align
      SizeOfStruct DWORD ?
      BaseOfImage DWORD64 ?
      ImageSize DWORD ?
      TimeDateStamp DWORD ?
      CheckSum DWORD ?
      NumSyms DWORD ?
      SymType SYM_TYPE ?
      ModuleName WCHAR 32 dup (?)
      ImageName WCHAR 256 dup (?)
      LoadedImageName WCHAR 256 dup (?)
      LoadedPdbName WCHAR 256 dup (?)
      CVSig DWORD ?
      CVData WCHAR MAX_PATH * 3 dup (?)
      PdbSig DWORD ?
      PdbSig70 GUID <>
      PdbAge DWORD ?
      PdbUnmatched BOOL ?
      DbgUnmatched BOOL ?
      LineNumbers BOOL ?
      GlobalSymbols BOOL ?
      TypeInfo BOOL ?
      SourceIndexed BOOL ?
      Publics BOOL ?
      MachineType DWORD ?
      Reserved DWORD ?
    IMAGEHLP_MODULEW64 ends
    _IMAGEHLP_MODULEW64 typedef IMAGEHLP_MODULEW64
    PIMAGEHLP_MODULEW64 typedef ptr IMAGEHLP_MODULEW64
    IMAGEHLP_MODULEW64_EX struct @Align
      Module IMAGEHLP_MODULEW64 <>
      RegionFlags DWORD ?
    IMAGEHLP_MODULEW64_EX ends
    _IMAGEHLP_MODULEW64_EX typedef IMAGEHLP_MODULEW64_EX
    PIMAGEHLP_MODULEW64_EX typedef ptr IMAGEHLP_MODULEW64_EX
    ifndef IMAGEHLP_MODULE_REGION_DLLBASE
    IMAGEHLP_MODULE_REGION_DLLBASE equ 01h
    endif
    ifndef IMAGEHLP_MODULE_REGION_DLLRANGE
    IMAGEHLP_MODULE_REGION_DLLRANGE equ 02h
    endif
    ifndef IMAGEHLP_MODULE_REGION_ADDITIONAL
    IMAGEHLP_MODULE_REGION_ADDITIONAL equ 04h
    endif
    ifndef IMAGEHLP_MODULE_REGION_JIT
    IMAGEHLP_MODULE_REGION_JIT equ 08h
    endif
    ifndef IMAGEHLP_MODULE_REGION_ALL
    IMAGEHLP_MODULE_REGION_ALL equ 0FFh
    endif
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef IMAGEHLP_MODULE
      IMAGEHLP_MODULE equ <IMAGEHLP_MODULE64>
      endif
      ifndef PIMAGEHLP_MODULE
      PIMAGEHLP_MODULE equ <PIMAGEHLP_MODULE64>
      endif
      ifndef IMAGEHLP_MODULEW
      IMAGEHLP_MODULEW equ <IMAGEHLP_MODULEW64>
      endif
      ifndef PIMAGEHLP_MODULEW
      PIMAGEHLP_MODULEW equ <PIMAGEHLP_MODULEW64>
      endif
    else
      IMAGEHLP_MODULE struct @Align
        SizeOfStruct DWORD ?
        BaseOfImage DWORD ?
        ImageSize DWORD ?
        TimeDateStamp DWORD ?
        CheckSum DWORD ?
        NumSyms DWORD ?
        SymType SYM_TYPE ?
        ModuleName CHAR 32 dup (?)
        ImageName CHAR 256 dup (?)
        LoadedImageName CHAR 256 dup (?)
      IMAGEHLP_MODULE ends
      _IMAGEHLP_MODULE typedef IMAGEHLP_MODULE
      PIMAGEHLP_MODULE typedef ptr IMAGEHLP_MODULE
      IMAGEHLP_MODULEW struct @Align
        SizeOfStruct DWORD ?
        BaseOfImage DWORD ?
        ImageSize DWORD ?
        TimeDateStamp DWORD ?
        CheckSum DWORD ?
        NumSyms DWORD ?
        SymType SYM_TYPE ?
        ModuleName WCHAR 32 dup (?)
        ImageName WCHAR 256 dup (?)
        LoadedImageName WCHAR 256 dup (?)
      IMAGEHLP_MODULEW ends
      _IMAGEHLP_MODULEW typedef IMAGEHLP_MODULEW
      PIMAGEHLP_MODULEW typedef ptr IMAGEHLP_MODULEW
    endif
    IMAGEHLP_LINE64 struct @Align
      SizeOfStruct DWORD ?
      Key PVOID ?
      LineNumber DWORD ?
      FileName PCHAR ?
      Address DWORD64 ?
    IMAGEHLP_LINE64 ends
    _IMAGEHLP_LINE64 typedef IMAGEHLP_LINE64
    PIMAGEHLP_LINE64 typedef ptr IMAGEHLP_LINE64
    IMAGEHLP_LINEW64 struct @Align
      SizeOfStruct DWORD ?
      Key PVOID ?
      LineNumber DWORD ?
      FileName PWSTR ?
      Address DWORD64 ?
    IMAGEHLP_LINEW64 ends
    _IMAGEHLP_LINEW64 typedef IMAGEHLP_LINEW64
    PIMAGEHLP_LINEW64 typedef ptr IMAGEHLP_LINEW64
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef IMAGEHLP_LINE
      IMAGEHLP_LINE equ <IMAGEHLP_LINE64>
      endif
      ifndef PIMAGEHLP_LINE
      PIMAGEHLP_LINE equ <PIMAGEHLP_LINE64>
      endif
    else
      IMAGEHLP_LINE struct @Align
        SizeOfStruct DWORD ?
        Key PVOID ?
        LineNumber DWORD ?
        FileName PCHAR ?
        Address DWORD ?
      IMAGEHLP_LINE ends
      _IMAGEHLP_LINE typedef IMAGEHLP_LINE
      PIMAGEHLP_LINE typedef ptr IMAGEHLP_LINE
      IMAGEHLP_LINEW struct @Align
        SizeOfStruct DWORD ?
        Key PVOID ?
        LineNumber DWORD ?
        FileName PCHAR ?
        Address DWORD64 ?
      IMAGEHLP_LINEW ends
      _IMAGEHLP_LINEW typedef IMAGEHLP_LINEW
      PIMAGEHLP_LINEW typedef ptr IMAGEHLP_LINEW
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    SOURCEFILE struct @Align
      ModBase DWORD64 ?
      FileName PCHAR ?
    SOURCEFILE ends
    _SOURCEFILE typedef SOURCEFILE
    PSOURCEFILE typedef ptr SOURCEFILE
    SOURCEFILEW struct @Align
      ModBase DWORD64 ?
      FileName PWSTR ?
    SOURCEFILEW ends
    _SOURCEFILEW typedef SOURCEFILEW
    PSOURCEFILEW typedef ptr SOURCEFILEW
    ifndef CBA_DEFERRED_SYMBOL_LOAD_START
    CBA_DEFERRED_SYMBOL_LOAD_START equ 00000001h
    endif
    ifndef CBA_DEFERRED_SYMBOL_LOAD_COMPLETE
    CBA_DEFERRED_SYMBOL_LOAD_COMPLETE equ 00000002h
    endif
    ifndef CBA_DEFERRED_SYMBOL_LOAD_FAILURE
    CBA_DEFERRED_SYMBOL_LOAD_FAILURE equ 00000003h
    endif
    ifndef CBA_SYMBOLS_UNLOADED
    CBA_SYMBOLS_UNLOADED equ 00000004h
    endif
    ifndef CBA_DUPLICATE_SYMBOL
    CBA_DUPLICATE_SYMBOL equ 00000005h
    endif
    ifndef CBA_READ_MEMORY
    CBA_READ_MEMORY equ 00000006h
    endif
    ifndef CBA_DEFERRED_SYMBOL_LOAD_CANCEL
    CBA_DEFERRED_SYMBOL_LOAD_CANCEL equ 00000007h
    endif
    ifndef CBA_SET_OPTIONS
    CBA_SET_OPTIONS equ 00000008h
    endif
    ifndef CBA_EVENT
    CBA_EVENT equ 00000010h
    endif
    ifndef CBA_DEFERRED_SYMBOL_LOAD_PARTIAL
    CBA_DEFERRED_SYMBOL_LOAD_PARTIAL equ 00000020h
    endif
    ifndef CBA_DEBUG_INFO
    CBA_DEBUG_INFO equ 10000000h
    endif
    ifndef CBA_SRCSRV_INFO
    CBA_SRCSRV_INFO equ 20000000h
    endif
    ifndef CBA_SRCSRV_EVENT
    CBA_SRCSRV_EVENT equ 40000000h
    endif
    ifndef CBA_UPDATE_STATUS_BAR
    CBA_UPDATE_STATUS_BAR equ 50000000h
    endif
    ifndef CBA_ENGINE_PRESENT
    CBA_ENGINE_PRESENT equ 60000000h
    endif
    ifndef CBA_CHECK_ENGOPT_DISALLOW_NETWORK_PATHS
    CBA_CHECK_ENGOPT_DISALLOW_NETWORK_PATHS equ 70000000h
    endif
    ifndef CBA_CHECK_ARM_MACHINE_THUMB_TYPE_OVERRIDE
    CBA_CHECK_ARM_MACHINE_THUMB_TYPE_OVERRIDE equ 80000000h
    endif
    ifndef CBA_XML_LOG
    CBA_XML_LOG equ 90000000h
    endif
    ifndef CBA_MAP_JIT_SYMBOL
    CBA_MAP_JIT_SYMBOL equ 0A0000000h
    endif
    IMAGEHLP_CBA_READ_MEMORY struct @Align
      addr_ DWORD64 ?
      buf PVOID ?
      bytes DWORD ?
      bytesread POINTER ?
    IMAGEHLP_CBA_READ_MEMORY ends
    _IMAGEHLP_CBA_READ_MEMORY typedef IMAGEHLP_CBA_READ_MEMORY
    PIMAGEHLP_CBA_READ_MEMORY typedef ptr IMAGEHLP_CBA_READ_MEMORY
    sevInfo equ 0
    sevProblem equ 1
    sevAttn equ 2
    sevFatal equ 3
    sevMax equ 4

    ifndef EVENT_SRCSPEW_START
    EVENT_SRCSPEW_START equ 100
    endif
    ifndef EVENT_SRCSPEW
    EVENT_SRCSPEW equ 100
    endif
    ifndef EVENT_SRCSPEW_END
    EVENT_SRCSPEW_END equ 199
    endif
    IMAGEHLP_CBA_EVENT struct @Align
      severity DWORD ?
      if Defined(__UASM__) or (TARGET_BITNESS eq 32)
      code DWORD ?
      else
      code_ DWORD ?
      endif
      desc PCHAR ?
      object_ PVOID ?
    IMAGEHLP_CBA_EVENT ends
    _IMAGEHLP_CBA_EVENT typedef IMAGEHLP_CBA_EVENT
    PIMAGEHLP_CBA_EVENT typedef ptr IMAGEHLP_CBA_EVENT
    IMAGEHLP_CBA_EVENTW struct @Align
      severity DWORD ?
      if Defined(__UASM__) or (TARGET_BITNESS eq 32)
      code DWORD ?
      else
      code_ DWORD ?
      endif
      desc PCWSTR ?
      object_ PVOID ?
    IMAGEHLP_CBA_EVENTW ends
    _IMAGEHLP_CBA_EVENTW typedef IMAGEHLP_CBA_EVENTW
    PIMAGEHLP_CBA_EVENTW typedef ptr IMAGEHLP_CBA_EVENTW
    IMAGEHLP_DEFERRED_SYMBOL_LOAD64 struct @Align
      SizeOfStruct DWORD ?
      BaseOfImage DWORD64 ?
      CheckSum DWORD ?
      TimeDateStamp DWORD ?
      FileName CHAR MAX_PATH dup (?)
      Reparse BOOLEAN ?
      hFile HANDLE ?
      Flags DWORD ?
    IMAGEHLP_DEFERRED_SYMBOL_LOAD64 ends
    _IMAGEHLP_DEFERRED_SYMBOL_LOAD64 typedef IMAGEHLP_DEFERRED_SYMBOL_LOAD64
    PIMAGEHLP_DEFERRED_SYMBOL_LOAD64 typedef ptr IMAGEHLP_DEFERRED_SYMBOL_LOAD64
    IMAGEHLP_DEFERRED_SYMBOL_LOADW64 struct @Align
      SizeOfStruct DWORD ?
      BaseOfImage DWORD64 ?
      CheckSum DWORD ?
      TimeDateStamp DWORD ?
      FileName WCHAR MAX_PATH + 1 dup (?)
      Reparse BOOLEAN ?
      hFile HANDLE ?
      Flags DWORD ?
    IMAGEHLP_DEFERRED_SYMBOL_LOADW64 ends
    _IMAGEHLP_DEFERRED_SYMBOL_LOADW64 typedef IMAGEHLP_DEFERRED_SYMBOL_LOADW64
    PIMAGEHLP_DEFERRED_SYMBOL_LOADW64 typedef ptr IMAGEHLP_DEFERRED_SYMBOL_LOADW64
    ifndef DSLFLAG_MISMATCHED_PDB
    DSLFLAG_MISMATCHED_PDB equ 1h
    endif
    ifndef DSLFLAG_MISMATCHED_DBG
    DSLFLAG_MISMATCHED_DBG equ 2h
    endif
    ifndef FLAG_ENGINE_PRESENT
    FLAG_ENGINE_PRESENT equ 4h
    endif
    ifndef FLAG_ENGOPT_DISALLOW_NETWORK_PATHS
    FLAG_ENGOPT_DISALLOW_NETWORK_PATHS equ 8h
    endif
    ifndef FLAG_OVERRIDE_ARM_MACHINE_TYPE
    FLAG_OVERRIDE_ARM_MACHINE_TYPE equ 10h
    endif
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef IMAGEHLP_DEFERRED_SYMBOL_LOAD
      IMAGEHLP_DEFERRED_SYMBOL_LOAD equ <IMAGEHLP_DEFERRED_SYMBOL_LOAD64>
      endif
      ifndef PIMAGEHLP_DEFERRED_SYMBOL_LOAD
      PIMAGEHLP_DEFERRED_SYMBOL_LOAD equ <PIMAGEHLP_DEFERRED_SYMBOL_LOAD64>
      endif
    else
      IMAGEHLP_DEFERRED_SYMBOL_LOAD struct @Align
        SizeOfStruct DWORD ?
        BaseOfImage DWORD ?
        CheckSum DWORD ?
        TimeDateStamp DWORD ?
        FileName CHAR MAX_PATH dup (?)
        Reparse BOOLEAN ?
        hFile HANDLE ?
      IMAGEHLP_DEFERRED_SYMBOL_LOAD ends
      _IMAGEHLP_DEFERRED_SYMBOL_LOAD typedef IMAGEHLP_DEFERRED_SYMBOL_LOAD
      PIMAGEHLP_DEFERRED_SYMBOL_LOAD typedef ptr IMAGEHLP_DEFERRED_SYMBOL_LOAD
    endif
    IMAGEHLP_DUPLICATE_SYMBOL64 struct @Align
      SizeOfStruct DWORD ?
      NumberOfDups DWORD ?
      Symbol PIMAGEHLP_SYMBOL64 ?
      SelectedSymbol DWORD ?
    IMAGEHLP_DUPLICATE_SYMBOL64 ends
    _IMAGEHLP_DUPLICATE_SYMBOL64 typedef IMAGEHLP_DUPLICATE_SYMBOL64
    PIMAGEHLP_DUPLICATE_SYMBOL64 typedef ptr IMAGEHLP_DUPLICATE_SYMBOL64
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef IMAGEHLP_DUPLICATE_SYMBOL
      IMAGEHLP_DUPLICATE_SYMBOL equ <IMAGEHLP_DUPLICATE_SYMBOL64>
      endif
      ifndef PIMAGEHLP_DUPLICATE_SYMBOL
      PIMAGEHLP_DUPLICATE_SYMBOL equ <PIMAGEHLP_DUPLICATE_SYMBOL64>
      endif
    else
      IMAGEHLP_DUPLICATE_SYMBOL struct @Align
        SizeOfStruct DWORD ?
        NumberOfDups DWORD ?
        Symbol PIMAGEHLP_SYMBOL ?
        SelectedSymbol DWORD ?
      IMAGEHLP_DUPLICATE_SYMBOL ends
      _IMAGEHLP_DUPLICATE_SYMBOL typedef IMAGEHLP_DUPLICATE_SYMBOL
      PIMAGEHLP_DUPLICATE_SYMBOL typedef ptr IMAGEHLP_DUPLICATE_SYMBOL
    endif
    IMAGEHLP_JIT_SYMBOLMAP struct @Align
      SizeOfStruct DWORD ?
      Address DWORD64 ?
      BaseOfImage DWORD64 ?
    IMAGEHLP_JIT_SYMBOLMAP ends
    _IMAGEHLP_JIT_SYMBOL_MAP typedef IMAGEHLP_JIT_SYMBOLMAP
    PIMAGEHLP_JIT_SYMBOLMAP typedef ptr IMAGEHLP_JIT_SYMBOLMAP
    @DefProto DllImport, SymSetParentWindow, WIN_STD_CALL_CONV,, <:HWND>, 4
    @DefProto DllImport, SymSetHomeDirectory, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR>, 8
    @DefProto DllImport, SymSetHomeDirectoryW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR>, 8
    @DefProto DllImport, SymGetHomeDirectory, WIN_STD_CALL_CONV,, <:DWORD, :PSTR, :size_t>, 12
    @DefProto DllImport, SymGetHomeDirectoryW, WIN_STD_CALL_CONV,, <:DWORD, :PWSTR, :size_t>, 12
    IMAGEHLP_HD_TYPE typedef SDWORD
    hdBase equ 0
    hdSym equ 1
    hdSrc equ 2
    hdMax equ 3

    OMAP struct @Align
      rva ULONG ?
      rvaTo ULONG ?
    OMAP ends
    _OMAP typedef OMAP
    POMAP typedef ptr OMAP
    @DefProto DllImport, SymGetOmaps, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ptr POMAP, :PDWORD64, :ptr POMAP, :PDWORD64>, 28
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    ifndef SYMOPT_CASE_INSENSITIVE
    SYMOPT_CASE_INSENSITIVE equ 00000001h
    endif
    ifndef SYMOPT_UNDNAME
    SYMOPT_UNDNAME equ 00000002h
    endif
    ifndef SYMOPT_DEFERRED_LOADS
    SYMOPT_DEFERRED_LOADS equ 00000004h
    endif
    ifndef SYMOPT_NO_CPP
    SYMOPT_NO_CPP equ 00000008h
    endif
    ifndef SYMOPT_LOAD_LINES
    SYMOPT_LOAD_LINES equ 00000010h
    endif
    ifndef SYMOPT_OMAP_FIND_NEAREST
    SYMOPT_OMAP_FIND_NEAREST equ 00000020h
    endif
    ifndef SYMOPT_LOAD_ANYTHING
    SYMOPT_LOAD_ANYTHING equ 00000040h
    endif
    ifndef SYMOPT_IGNORE_CVREC
    SYMOPT_IGNORE_CVREC equ 00000080h
    endif
    ifndef SYMOPT_NO_UNQUALIFIED_LOADS
    SYMOPT_NO_UNQUALIFIED_LOADS equ 00000100h
    endif
    ifndef SYMOPT_FAIL_CRITICAL_ERRORS
    SYMOPT_FAIL_CRITICAL_ERRORS equ 00000200h
    endif
    ifndef SYMOPT_EXACT_SYMBOLS
    SYMOPT_EXACT_SYMBOLS equ 00000400h
    endif
    ifndef SYMOPT_ALLOW_ABSOLUTE_SYMBOLS
    SYMOPT_ALLOW_ABSOLUTE_SYMBOLS equ 00000800h
    endif
    ifndef SYMOPT_IGNORE_NT_SYMPATH
    SYMOPT_IGNORE_NT_SYMPATH equ 00001000h
    endif
    ifndef SYMOPT_INCLUDE_32BIT_MODULES
    SYMOPT_INCLUDE_32BIT_MODULES equ 00002000h
    endif
    ifndef SYMOPT_PUBLICS_ONLY
    SYMOPT_PUBLICS_ONLY equ 00004000h
    endif
    ifndef SYMOPT_NO_PUBLICS
    SYMOPT_NO_PUBLICS equ 00008000h
    endif
    ifndef SYMOPT_AUTO_PUBLICS
    SYMOPT_AUTO_PUBLICS equ 00010000h
    endif
    ifndef SYMOPT_NO_IMAGE_SEARCH
    SYMOPT_NO_IMAGE_SEARCH equ 00020000h
    endif
    ifndef SYMOPT_SECURE
    SYMOPT_SECURE equ 00040000h
    endif
    ifndef SYMOPT_NO_PROMPTS
    SYMOPT_NO_PROMPTS equ 00080000h
    endif
    ifndef SYMOPT_OVERWRITE
    SYMOPT_OVERWRITE equ 00100000h
    endif
    ifndef SYMOPT_IGNORE_IMAGEDIR
    SYMOPT_IGNORE_IMAGEDIR equ 00200000h
    endif
    ifndef SYMOPT_FLAT_DIRECTORY
    SYMOPT_FLAT_DIRECTORY equ 00400000h
    endif
    ifndef SYMOPT_FAVOR_COMPRESSED
    SYMOPT_FAVOR_COMPRESSED equ 00800000h
    endif
    ifndef SYMOPT_ALLOW_ZERO_ADDRESS
    SYMOPT_ALLOW_ZERO_ADDRESS equ 01000000h
    endif
    ifndef SYMOPT_DISABLE_SYMSRV_AUTODETECT
    SYMOPT_DISABLE_SYMSRV_AUTODETECT equ 02000000h
    endif
    ifndef SYMOPT_READONLY_CACHE
    SYMOPT_READONLY_CACHE equ 04000000h
    endif
    ifndef SYMOPT_SYMPATH_LAST
    SYMOPT_SYMPATH_LAST equ 08000000h
    endif
    ifndef SYMOPT_DISABLE_FAST_SYMBOLS
    SYMOPT_DISABLE_FAST_SYMBOLS equ 10000000h
    endif
    ifndef SYMOPT_DISABLE_SYMSRV_TIMEOUT
    SYMOPT_DISABLE_SYMSRV_TIMEOUT equ 20000000h
    endif
    ifndef SYMOPT_DISABLE_SRVSTAR_ON_STARTUP
    SYMOPT_DISABLE_SRVSTAR_ON_STARTUP equ 40000000h
    endif
    ifndef SYMOPT_DEBUG
    SYMOPT_DEBUG equ 80000000h
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    IMAGEHLP_EXTENDED_OPTIONS typedef SDWORD
    SYMOPT_EX_DISABLEACCESSTIMEUPDATE equ 0
    SYMOPT_EX_LASTVALIDDEBUGDIRECTORY equ 1
    SYMOPT_EX_NOIMPLICITPATTERNSEARCH equ 2
    SYMOPT_EX_NEVERLOADSYMBOLS equ 3
    SYMOPT_EX_MAX equ 4

  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymSetOptions, WIN_STD_CALL_CONV,, <:DWORD>, 4
    @DefProto DllImport, SymGetOptions, WIN_STD_CALL_CONV,, <>, 0
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymCleanup, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    @DefProto DllImport, SymGetExtendedOption, WIN_STD_CALL_CONV,, <:IMAGEHLP_EXTENDED_OPTIONS>, 4
    @DefProto DllImport, SymSetExtendedOption, WIN_STD_CALL_CONV,, <:IMAGEHLP_EXTENDED_OPTIONS, :BOOL>, 8
    @DefProto DllImport, SymMatchString, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :BOOL>, 12
    @DefProto DllImport, SymMatchStringA, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :BOOL>, 12
    @DefProto DllImport, SymMatchStringW, WIN_STD_CALL_CONV,, <:PCWSTR, :PCWSTR, :BOOL>, 12
    TYPE_PSYM_ENUMSOURCEFILES_CALLBACK typedef proto WIN_STD_CALL_CONV :PSOURCEFILE, :PVOID
    PSYM_ENUMSOURCEFILES_CALLBACK typedef ptr TYPE_PSYM_ENUMSOURCEFILES_CALLBACK

    ifndef PSYM_ENUMSOURCFILES_CALLBACK
    PSYM_ENUMSOURCFILES_CALLBACK equ <PSYM_ENUMSOURCEFILES_CALLBACK>
    endif
    @DefProto DllImport, SymEnumSourceFiles, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PSYM_ENUMSOURCEFILES_CALLBACK, :PVOID>, 24
    TYPE_PSYM_ENUMSOURCEFILES_CALLBACKW typedef proto WIN_STD_CALL_CONV :PSOURCEFILEW, :PVOID
    PSYM_ENUMSOURCEFILES_CALLBACKW typedef ptr TYPE_PSYM_ENUMSOURCEFILES_CALLBACKW

    @DefProto DllImport, SymEnumSourceFilesW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PSYM_ENUMSOURCEFILES_CALLBACKW, :PVOID>, 24
    @DefProto DllImport, SymEnumerateModules64, WIN_STD_CALL_CONV,, <:HANDLE, :PSYM_ENUMMODULES_CALLBACK64, :PVOID>, 12
    @DefProto DllImport, SymEnumerateModulesW64, WIN_STD_CALL_CONV,, <:HANDLE, :PSYM_ENUMMODULES_CALLBACKW64, :PVOID>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymEnumerateModules
      SymEnumerateModules equ <SymEnumerateModules64>
      endif
    else
      @DefProto DllImport, SymEnumerateModules, WIN_STD_CALL_CONV,, <:HANDLE, :PSYM_ENUMMODULES_CALLBACK, :PVOID>, 12
    endif
    @DefProto DllImport, EnumerateLoadedModulesEx, WIN_STD_CALL_CONV,, <:HANDLE, :PENUMLOADED_MODULES_CALLBACK64, :PVOID>, 12
    @DefProto DllImport, EnumerateLoadedModulesExW, WIN_STD_CALL_CONV,, <:HANDLE, :PENUMLOADED_MODULES_CALLBACKW64, :PVOID>, 12
    @DefProto DllImport, EnumerateLoadedModules64, WIN_STD_CALL_CONV,, <:HANDLE, :PENUMLOADED_MODULES_CALLBACK64, :PVOID>, 12
    @DefProto DllImport, EnumerateLoadedModulesW64, WIN_STD_CALL_CONV,, <:HANDLE, :PENUMLOADED_MODULES_CALLBACKW64, :PVOID>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef EnumerateLoadedModules
      EnumerateLoadedModules equ <EnumerateLoadedModules64>
      endif
    else
      @DefProto DllImport, EnumerateLoadedModules, WIN_STD_CALL_CONV,, <:HANDLE, :PENUMLOADED_MODULES_CALLBACK, :PVOID>, 12
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymFunctionTableAccess64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64>, 12
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymFunctionTableAccess64AccessRoutines, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PREAD_PROCESS_MEMORY_ROUTINE64, :PGET_MODULE_BASE_ROUTINE64>, 20
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymFunctionTableAccess
      SymFunctionTableAccess equ <SymFunctionTableAccess64>
      endif
    else
      @DefProto DllImport, SymFunctionTableAccess, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD>, 8
    endif
    @DefProto DllImport, SymGetUnwindInfo, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PVOID, :PULONG>, 20
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymGetModuleInfo64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PIMAGEHLP_MODULE64>, 16
    @DefProto DllImport, SymGetModuleInfoW64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PIMAGEHLP_MODULEW64>, 16
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetModuleInfo
      SymGetModuleInfo equ <SymGetModuleInfo64>
      endif
      ifndef SymGetModuleInfoW
      SymGetModuleInfoW equ <SymGetModuleInfoW64>
      endif
    else
      @DefProto DllImport, SymGetModuleInfo, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :PIMAGEHLP_MODULE>, 12
      @DefProto DllImport, SymGetModuleInfoW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :PIMAGEHLP_MODULEW>, 12
    endif
    @DefProto DllImport, SymGetModuleBase64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetModuleBase
      SymGetModuleBase equ <SymGetModuleBase64>
      endif
    else
      @DefProto DllImport, SymGetModuleBase, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD>, 8
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    SRCCODEINFO struct @Align
      SizeOfStruct DWORD ?
      Key PVOID ?
      ModBase DWORD64 ?
      Obj CHAR MAX_PATH + 1 dup (?)
      FileName CHAR MAX_PATH + 1 dup (?)
      LineNumber DWORD ?
      Address DWORD64 ?
    SRCCODEINFO ends
    _SRCCODEINFO typedef SRCCODEINFO
    PSRCCODEINFO typedef ptr SRCCODEINFO
    SRCCODEINFOW struct @Align
      SizeOfStruct DWORD ?
      Key PVOID ?
      ModBase DWORD64 ?
      Obj WCHAR MAX_PATH + 1 dup (?)
      FileName WCHAR MAX_PATH + 1 dup (?)
      LineNumber DWORD ?
      Address DWORD64 ?
    SRCCODEINFOW ends
    _SRCCODEINFOW typedef SRCCODEINFOW
    PSRCCODEINFOW typedef ptr SRCCODEINFOW
    TYPE_PSYM_ENUMLINES_CALLBACK typedef proto WIN_STD_CALL_CONV :PSRCCODEINFO, :PVOID
    PSYM_ENUMLINES_CALLBACK typedef ptr TYPE_PSYM_ENUMLINES_CALLBACK

    @DefProto DllImport, SymEnumLines, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PCSTR, :PSYM_ENUMLINES_CALLBACK, :PVOID>, 28
    TYPE_PSYM_ENUMLINES_CALLBACKW typedef proto WIN_STD_CALL_CONV :PSRCCODEINFOW, :PVOID
    PSYM_ENUMLINES_CALLBACKW typedef ptr TYPE_PSYM_ENUMLINES_CALLBACKW

    @DefProto DllImport, SymEnumLinesW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PCWSTR, :PSYM_ENUMLINES_CALLBACKW, :PVOID>, 28
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymGetLineFromAddr64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PDWORD, :PIMAGEHLP_LINE64>, 20
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymGetLineFromAddrW64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PDWORD, :PIMAGEHLP_LINEW64>, 20
    @DefProto DllImport, SymGetLineFromInlineContext, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ULONG, :DWORD64, :PDWORD, :PIMAGEHLP_LINE64>, 32
    @DefProto DllImport, SymGetLineFromInlineContextW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ULONG, :DWORD64, :PDWORD, :PIMAGEHLP_LINEW64>, 32
    @DefProto DllImport, SymEnumSourceLines, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PCSTR, :DWORD, :DWORD, :PSYM_ENUMLINES_CALLBACK, :PVOID>, 36
    @DefProto DllImport, SymEnumSourceLinesW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PCWSTR, :DWORD, :DWORD, :PSYM_ENUMLINES_CALLBACKW, :PVOID>, 36
    @DefProto DllImport, SymAddrIncludeInlineTrace, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64>, 12
    ifndef SYM_INLINE_COMP_ERROR
    SYM_INLINE_COMP_ERROR equ 0
    endif
    ifndef SYM_INLINE_COMP_IDENTICAL
    SYM_INLINE_COMP_IDENTICAL equ 1
    endif
    ifndef SYM_INLINE_COMP_STEPIN
    SYM_INLINE_COMP_STEPIN equ 2
    endif
    ifndef SYM_INLINE_COMP_STEPOUT
    SYM_INLINE_COMP_STEPOUT equ 3
    endif
    ifndef SYM_INLINE_COMP_STEPOVER
    SYM_INLINE_COMP_STEPOVER equ 4
    endif
    ifndef SYM_INLINE_COMP_DIFFERENT
    SYM_INLINE_COMP_DIFFERENT equ 5
    endif
    @DefProto DllImport, SymCompareInlineTrace, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :DWORD, :DWORD64, :DWORD64, :DWORD64>, 40
    @DefProto DllImport, SymQueryInlineTrace, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :DWORD, :DWORD64, :DWORD64, :LPDWORD, :LPDWORD>, 40
    ifndef ESLFLAG_FULLPATH
    ESLFLAG_FULLPATH equ 00000001h
    endif
    ifndef ESLFLAG_NEAREST
    ESLFLAG_NEAREST equ 00000002h
    endif
    ifndef ESLFLAG_PREV
    ESLFLAG_PREV equ 00000004h
    endif
    ifndef ESLFLAG_NEXT
    ESLFLAG_NEXT equ 00000008h
    endif
    ifndef ESLFLAG_INLINE_SITE
    ESLFLAG_INLINE_SITE equ 00000010h
    endif
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetLineFromAddr
      SymGetLineFromAddr equ <SymGetLineFromAddr64>
      endif
      ifndef SymGetLineFromAddrW
      SymGetLineFromAddrW equ <SymGetLineFromAddrW64>
      endif
    else
      @DefProto DllImport, SymGetLineFromAddr, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :PDWORD, :PIMAGEHLP_LINE>, 16
      @DefProto DllImport, SymGetLineFromAddrW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :PDWORD, :PIMAGEHLP_LINEW>, 16
    endif
    @DefProto DllImport, SymGetLineFromName64, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :DWORD, :PLONG, :PIMAGEHLP_LINE64>, 24
    @DefProto DllImport, SymGetLineFromNameW64, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :DWORD, :PLONG, :PIMAGEHLP_LINEW64>, 24
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetLineFromName
      SymGetLineFromName equ <SymGetLineFromName64>
      endif
    else
      @DefProto DllImport, SymGetLineFromName, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :DWORD, :PLONG, :PIMAGEHLP_LINE>, 24
    endif
    @DefProto DllImport, SymGetLineNext64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINE64>, 8
    @DefProto DllImport, SymGetLineNextW64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINEW64>, 8
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetLineNext
      SymGetLineNext equ <SymGetLineNext64>
      endif
    else
      @DefProto DllImport, SymGetLineNext, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINE>, 8
      @DefProto DllImport, SymGetLineNextW, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINEW>, 8
    endif
    @DefProto DllImport, SymGetLinePrev64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINE64>, 8
    @DefProto DllImport, SymGetLinePrevW64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINEW64>, 8
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetLinePrev
      SymGetLinePrev equ <SymGetLinePrev64>
      endif
    else
      @DefProto DllImport, SymGetLinePrev, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINE>, 8
      @DefProto DllImport, SymGetLinePrevW, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_LINEW>, 8
    endif
    @DefProto DllImport, SymGetFileLineOffsets64, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PDWORD64, :ULONG>, 20
    @DefProto DllImport, SymMatchFileName, WIN_STD_CALL_CONV,, <:PCSTR, :PCSTR, :ptr PSTR, :ptr PSTR>, 16
    @DefProto DllImport, SymMatchFileNameW, WIN_STD_CALL_CONV,, <:PCWSTR, :PCWSTR, :ptr PWSTR, :ptr PWSTR>, 16
    @DefProto DllImport, SymGetSourceFile, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PCSTR, :PSTR, :DWORD>, 28
    @DefProto DllImport, SymGetSourceFileW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PCWSTR, :PWSTR, :DWORD>, 28
    @DefProto DllImport, SymGetSourceFileToken, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :ptr PVOID, :ptr DWORD>, 24
    @DefProto DllImport, SymGetSourceFileTokenByTokenName, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PCSTR, :PCSTR, :ptr PVOID, :ptr DWORD>, 32
    @DefProto DllImport, SymGetSourceFileChecksumW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :ptr DWORD, :ptr BYTE, :DWORD, :ptr DWORD>, 32
    @DefProto DllImport, SymGetSourceFileChecksum, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :ptr DWORD, :ptr BYTE, :DWORD, :ptr DWORD>, 32
    @DefProto DllImport, SymGetSourceFileTokenW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :ptr PVOID, :ptr DWORD>, 24
    @DefProto DllImport, SymGetSourceFileTokenByTokenNameW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PCWSTR, :PCWSTR, :ptr PVOID, :ptr DWORD>, 32
    @DefProto DllImport, SymGetSourceFileFromToken, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCSTR, :PSTR, :DWORD>, 20
    @DefProto DllImport, SymGetSourceFileFromTokenByTokenName, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCSTR, :PCSTR, :PSTR, :DWORD>, 24
    @DefProto DllImport, SymGetSourceFileFromTokenW, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCWSTR, :PWSTR, :DWORD>, 20
    @DefProto DllImport, SymGetSourceFileFromTokenByTokenNameW, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCWSTR, :PCWSTR, :PWSTR, :DWORD>, 24
    @DefProto DllImport, SymGetSourceVarFromToken, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCSTR, :PCSTR, :PSTR, :DWORD>, 24
    @DefProto DllImport, SymGetSourceVarFromTokenW, WIN_STD_CALL_CONV,, <:HANDLE, :PVOID, :PCWSTR, :PCWSTR, :PWSTR, :DWORD>, 24
    TYPE_PENUMSOURCEFILETOKENSCALLBACK typedef proto WIN_STD_CALL_CONV :PVOID, :size_t
    PENUMSOURCEFILETOKENSCALLBACK typedef ptr TYPE_PENUMSOURCEFILETOKENSCALLBACK

    @DefProto DllImport, SymEnumSourceFileTokens, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PENUMSOURCEFILETOKENSCALLBACK>, 16
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymInitialize, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :BOOL>, 12
    @DefProto DllImport, SymInitializeW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :BOOL>, 12
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymGetSearchPath, WIN_STD_CALL_CONV,, <:HANDLE, :PSTR, :DWORD>, 12
    @DefProto DllImport, SymGetSearchPathW, WIN_STD_CALL_CONV,, <:HANDLE, :PWSTR, :DWORD>, 12
    @DefProto DllImport, SymSetSearchPath, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR>, 8
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymSetSearchPathW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR>, 8
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    ifndef SLMFLAG_VIRTUAL
    SLMFLAG_VIRTUAL equ 1h
    endif
    ifndef SLMFLAG_ALT_INDEX
    SLMFLAG_ALT_INDEX equ 2h
    endif
    ifndef SLMFLAG_NO_SYMBOLS
    SLMFLAG_NO_SYMBOLS equ 4h
    endif
    @DefProto DllImport, SymLoadModuleEx, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :PCSTR, :PCSTR, :DWORD64, :DWORD, :PMODLOAD_DATA, :DWORD>, 36
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymLoadModuleExW, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :PCWSTR, :PCWSTR, :DWORD64, :DWORD, :PMODLOAD_DATA, :DWORD>, 36
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymUnloadModule64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymUnloadModule
      SymUnloadModule equ <SymUnloadModule64>
      endif
    else
      @DefProto DllImport, SymUnloadModule, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD>, 8
    endif
    @DefProto DllImport, SymUnDName64, WIN_STD_CALL_CONV,, <:PIMAGEHLP_SYMBOL64, :PSTR, :DWORD>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymUnDName
      SymUnDName equ <SymUnDName64>
      endif
    else
      @DefProto DllImport, SymUnDName, WIN_STD_CALL_CONV,, <:PIMAGEHLP_SYMBOL, :PSTR, :DWORD>, 12
    endif
    @DefProto DllImport, SymRegisterCallback64, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_REGISTERED_CALLBACK64, :ULONG64>, 16
    @DefProto DllImport, SymRegisterCallbackW64, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_REGISTERED_CALLBACK64, :ULONG64>, 16
    @DefProto DllImport, SymRegisterFunctionEntryCallback64, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_FUNCENTRY_CALLBACK64, :ULONG64>, 16
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymRegisterCallback
      SymRegisterCallback equ <SymRegisterCallback64>
      endif
      ifndef SymRegisterFunctionEntryCallback
      SymRegisterFunctionEntryCallback equ <SymRegisterFunctionEntryCallback64>
      endif
    else
      @DefProto DllImport, SymRegisterCallback, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_REGISTERED_CALLBACK, :PVOID>, 12
      @DefProto DllImport, SymRegisterFunctionEntryCallback, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_FUNCENTRY_CALLBACK, :PVOID>, 12
    endif
    IMAGEHLP_SYMBOL_SRC struct @Align
      sizeofstruct DWORD ?
      type_ DWORD ?
      file SBYTE MAX_PATH dup (?)
    IMAGEHLP_SYMBOL_SRC ends
    _IMAGEHLP_SYMBOL_SRC typedef IMAGEHLP_SYMBOL_SRC
    PIMAGEHLP_SYMBOL_SRC typedef ptr IMAGEHLP_SYMBOL_SRC
    MODULE_TYPE_INFO struct @Align
      dataLength USHORT ?
      leaf USHORT ?
      data BYTE 1 dup (?)
    MODULE_TYPE_INFO ends
    _MODULE_TYPE_INFO typedef MODULE_TYPE_INFO
    PMODULE_TYPE_INFO typedef ptr MODULE_TYPE_INFO
    SYMBOL_INFO struct @Align
      SizeOfStruct ULONG ?
      TypeIndex ULONG ?
      Reserved ULONG64 2 dup (?)
      Index ULONG ?
      Size_ ULONG ?
      ModBase ULONG64 ?
      Flags ULONG ?
      Value ULONG64 ?
      Address ULONG64 ?
      Register ULONG ?
      Scope ULONG ?
      Tag ULONG ?
      NameLen ULONG ?
      MaxNameLen ULONG ?
      Name_ CHAR 1 dup (?)
    SYMBOL_INFO ends
    _SYMBOL_INFO typedef SYMBOL_INFO
    PSYMBOL_INFO typedef ptr SYMBOL_INFO
    SYMBOL_INFO_PACKAGE struct @Align
      si_ SYMBOL_INFO <>
      name_ CHAR MAX_SYM_NAME + 1 dup (?)
    SYMBOL_INFO_PACKAGE ends
    _SYMBOL_INFO_PACKAGE typedef SYMBOL_INFO_PACKAGE
    PSYMBOL_INFO_PACKAGE typedef ptr SYMBOL_INFO_PACKAGE
    SYMBOL_INFOW struct @Align
      SizeOfStruct ULONG ?
      TypeIndex ULONG ?
      Reserved ULONG64 2 dup (?)
      Index ULONG ?
      Size_ ULONG ?
      ModBase ULONG64 ?
      Flags ULONG ?
      Value ULONG64 ?
      Address ULONG64 ?
      Register ULONG ?
      Scope ULONG ?
      Tag ULONG ?
      NameLen ULONG ?
      MaxNameLen ULONG ?
      Name_ WCHAR 1 dup (?)
    SYMBOL_INFOW ends
    _SYMBOL_INFOW typedef SYMBOL_INFOW
    PSYMBOL_INFOW typedef ptr SYMBOL_INFOW
    SYMBOL_INFO_PACKAGEW struct @Align
      si_ SYMBOL_INFOW <>
      name_ WCHAR MAX_SYM_NAME + 1 dup (?)
    SYMBOL_INFO_PACKAGEW ends
    _SYMBOL_INFO_PACKAGEW typedef SYMBOL_INFO_PACKAGEW
    PSYMBOL_INFO_PACKAGEW typedef ptr SYMBOL_INFO_PACKAGEW
    IMAGEHLP_STACK_FRAME struct @Align
      InstructionOffset ULONG64 ?
      ReturnOffset ULONG64 ?
      FrameOffset ULONG64 ?
      StackOffset ULONG64 ?
      BackingStoreOffset ULONG64 ?
      FuncTableEntry ULONG64 ?
      Params ULONG64 4 dup (?)
      Reserved ULONG64 5 dup (?)
      Virtual BOOL ?
      Reserved2 ULONG ?
    IMAGEHLP_STACK_FRAME ends
    _IMAGEHLP_STACK_FRAME typedef IMAGEHLP_STACK_FRAME
    PIMAGEHLP_STACK_FRAME typedef ptr IMAGEHLP_STACK_FRAME
    IMAGEHLP_CONTEXT typedef VOID
    PIMAGEHLP_CONTEXT typedef ptr VOID
    @DefProto DllImport, SymSetContext, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_STACK_FRAME, :PIMAGEHLP_CONTEXT>, 12
    @DefProto DllImport, SymSetScopeFromAddr, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64>, 12
    @DefProto DllImport, SymSetScopeFromInlineContext, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :ULONG>, 16
    @DefProto DllImport, SymSetScopeFromIndex, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD>, 16
    TYPE_PSYM_ENUMPROCESSES_CALLBACK typedef proto WIN_STD_CALL_CONV :HANDLE, :PVOID
    PSYM_ENUMPROCESSES_CALLBACK typedef ptr TYPE_PSYM_ENUMPROCESSES_CALLBACK

    @DefProto DllImport, SymEnumProcesses, WIN_STD_CALL_CONV,, <:PSYM_ENUMPROCESSES_CALLBACK, :PVOID>, 8
    @DefProto DllImport, SymFromAddr, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PDWORD64, :PSYMBOL_INFO>, 20
    @DefProto DllImport, SymFromAddrW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PDWORD64, :PSYMBOL_INFOW>, 20
    @DefProto DllImport, SymFromInlineContext, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ULONG, :PDWORD64, :PSYMBOL_INFO>, 24
    @DefProto DllImport, SymFromInlineContextW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ULONG, :PDWORD64, :PSYMBOL_INFOW>, 24
    @DefProto DllImport, SymFromToken, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :DWORD, :PSYMBOL_INFO>, 20
    @DefProto DllImport, SymFromTokenW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :DWORD, :PSYMBOL_INFOW>, 20
    @DefProto DllImport, SymNext, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_INFO>, 8
    @DefProto DllImport, SymNextW, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_INFOW>, 8
    @DefProto DllImport, SymPrev, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_INFO>, 8
    @DefProto DllImport, SymPrevW, WIN_STD_CALL_CONV,, <:HANDLE, :PSYMBOL_INFOW>, 8
    @DefProto DllImport, SymFromName, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PSYMBOL_INFO>, 12
    @DefProto DllImport, SymFromNameW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PSYMBOL_INFOW>, 12
    ifndef SYMENUM_OPTIONS_DEFAULT
    SYMENUM_OPTIONS_DEFAULT equ 00000001h
    endif
    ifndef SYMENUM_OPTIONS_INLINE
    SYMENUM_OPTIONS_INLINE equ 00000002h
    endif
    TYPE_PSYM_ENUMERATESYMBOLS_CALLBACK typedef proto WIN_STD_CALL_CONV :PSYMBOL_INFO, :ULONG, :PVOID
    PSYM_ENUMERATESYMBOLS_CALLBACK typedef ptr TYPE_PSYM_ENUMERATESYMBOLS_CALLBACK

    @DefProto DllImport, SymEnumSymbols, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID>, 24
    @DefProto DllImport, SymEnumSymbolsEx, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID, :DWORD>, 28
    TYPE_PSYM_ENUMERATESYMBOLS_CALLBACKW typedef proto WIN_STD_CALL_CONV :PSYMBOL_INFOW, :ULONG, :PVOID
    PSYM_ENUMERATESYMBOLS_CALLBACKW typedef ptr TYPE_PSYM_ENUMERATESYMBOLS_CALLBACKW

    @DefProto DllImport, SymEnumSymbolsW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID>, 24
    @DefProto DllImport, SymEnumSymbolsExW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID, :DWORD>, 28
    @DefProto DllImport, SymEnumSymbolsForAddr, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID>, 20
    @DefProto DllImport, SymEnumSymbolsForAddrW, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID>, 20
    ifndef SYMSEARCH_MASKOBJS
    SYMSEARCH_MASKOBJS equ 01h
    endif
    ifndef SYMSEARCH_RECURSE
    SYMSEARCH_RECURSE equ 02h
    endif
    ifndef SYMSEARCH_GLOBALSONLY
    SYMSEARCH_GLOBALSONLY equ 04h
    endif
    ifndef SYMSEARCH_ALLITEMS
    SYMSEARCH_ALLITEMS equ 08h
    endif
    @DefProto DllImport, SymSearch, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :DWORD, :PCSTR, :DWORD64, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID, :DWORD>, 44
    @DefProto DllImport, SymSearchW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :DWORD, :PCWSTR, :DWORD64, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID, :DWORD>, 44
    @DefProto DllImport, SymGetScope, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :PSYMBOL_INFO>, 20
    @DefProto DllImport, SymGetScopeW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :PSYMBOL_INFOW>, 20
    @DefProto DllImport, SymFromIndex, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :PSYMBOL_INFO>, 20
    @DefProto DllImport, SymFromIndexW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :DWORD, :PSYMBOL_INFOW>, 20
    IMAGEHLP_SYMBOL_TYPE_INFO typedef SDWORD
    TI_GET_SYMTAG equ 0
    TI_GET_SYMNAME equ 1
    TI_GET_LENGTH equ 2
    TI_GET_TYPE equ 3
    TI_GET_TYPEID equ 4
    TI_GET_BASETYPE equ 5
    TI_GET_ARRAYINDEXTYPEID equ 6
    TI_FINDCHILDREN equ 7
    TI_GET_DATAKIND equ 8
    TI_GET_ADDRESSOFFSET equ 9
    TI_GET_OFFSET equ 10
    TI_GET_VALUE equ 11
    TI_GET_COUNT equ 12
    TI_GET_CHILDRENCOUNT equ 13
    TI_GET_BITPOSITION equ 14
    TI_GET_VIRTUALBASECLASS equ 15
    TI_GET_VIRTUALTABLESHAPEID equ 16
    TI_GET_VIRTUALBASEPOINTEROFFSET equ 17
    TI_GET_CLASSPARENTID equ 18
    TI_GET_NESTED equ 19
    TI_GET_SYMINDEX equ 20
    TI_GET_LEXICALPARENT equ 21
    TI_GET_ADDRESS equ 22
    TI_GET_THISADJUST equ 23
    TI_GET_UDTKIND equ 24
    TI_IS_EQUIV_TO equ 25
    TI_GET_CALLING_CONVENTION equ 26
    TI_IS_CLOSE_EQUIV_TO equ 27
    TI_GTIEX_REQS_VALID equ 28
    TI_GET_VIRTUALBASEOFFSET equ 29
    TI_GET_VIRTUALBASEDISPINDEX equ 30
    TI_GET_IS_REFERENCE equ 31
    TI_GET_INDIRECTVIRTUALBASECLASS equ 32
    TI_GET_VIRTUALBASETABLETYPE equ 33
    TI_GET_OBJECTPOINTERTYPE equ 34
    IMAGEHLP_SYMBOL_TYPE_INFO_MAX equ 35
    _IMAGEHLP_SYMBOL_TYPE_INFO typedef IMAGEHLP_SYMBOL_TYPE_INFO

    TI_FINDCHILDREN_PARAMS struct @Align
      Count ULONG ?
      Start ULONG ?
      ChildId ULONG 1 dup (?)
    TI_FINDCHILDREN_PARAMS ends
    _TI_FINDCHILDREN_PARAMS typedef TI_FINDCHILDREN_PARAMS
    @DefProto DllImport, SymGetTypeInfo, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :ULONG, :IMAGEHLP_SYMBOL_TYPE_INFO, :PVOID>, 24
    ifndef IMAGEHLP_GET_TYPE_INFO_UNCACHED
    IMAGEHLP_GET_TYPE_INFO_UNCACHED equ 00000001h
    endif
    ifndef IMAGEHLP_GET_TYPE_INFO_CHILDREN
    IMAGEHLP_GET_TYPE_INFO_CHILDREN equ 00000002h
    endif
    IMAGEHLP_GET_TYPE_INFO_PARAMS struct @Align
      SizeOfStruct ULONG ?
      Flags ULONG ?
      NumIds ULONG ?
      TypeIds PULONG ?
      TagFilter ULONG64 ?
      NumReqs ULONG ?
      ReqKinds POINTER ?
      ReqOffsets PULONG_PTR ?
      ReqSizes PULONG ?
      ReqStride ULONG_PTR ?
      BufferSize ULONG_PTR ?
      Buffer PVOID ?
      EntriesMatched ULONG ?
      EntriesFilled ULONG ?
      TagsFound ULONG64 ?
      AllReqsValid ULONG64 ?
      NumReqsValid ULONG ?
      ReqsValid PULONG64 ?
    IMAGEHLP_GET_TYPE_INFO_PARAMS ends
    _IMAGEHLP_GET_TYPE_INFO_PARAMS typedef IMAGEHLP_GET_TYPE_INFO_PARAMS
    PIMAGEHLP_GET_TYPE_INFO_PARAMS typedef ptr IMAGEHLP_GET_TYPE_INFO_PARAMS
    @DefProto DllImport, SymGetTypeInfoEx, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PIMAGEHLP_GET_TYPE_INFO_PARAMS>, 16
    @DefProto DllImport, SymEnumTypes, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID>, 20
    @DefProto DllImport, SymEnumTypesW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID>, 20
    @DefProto DllImport, SymEnumTypesByName, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID>, 24
    @DefProto DllImport, SymEnumTypesByNameW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PSYM_ENUMERATESYMBOLS_CALLBACKW, :PVOID>, 24
    @DefProto DllImport, SymGetTypeFromName, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PSYMBOL_INFO>, 20
    @DefProto DllImport, SymGetTypeFromNameW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PSYMBOL_INFOW>, 20
    @DefProto DllImport, SymAddSymbol, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :DWORD64, :DWORD, :DWORD>, 32
    @DefProto DllImport, SymAddSymbolW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :DWORD64, :DWORD, :DWORD>, 32
    @DefProto DllImport, SymDeleteSymbol, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :DWORD64, :DWORD>, 28
    @DefProto DllImport, SymDeleteSymbolW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :DWORD64, :DWORD>, 28
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymRefreshModuleList, WIN_STD_CALL_CONV,, <:HANDLE>, 4
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymAddSourceStream, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PBYTE, :size_t>, 24
    TYPE_SYMADDSOURCESTREAM typedef proto WIN_STD_CALL_CONV :HANDLE, :ULONG64, :PCSTR, :PBYTE, :size_t
    SYMADDSOURCESTREAM typedef ptr TYPE_SYMADDSOURCESTREAM

    @DefProto DllImport, SymAddSourceStreamA, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCSTR, :PBYTE, :size_t>, 24
    TYPE_SYMADDSOURCESTREAMA typedef proto WIN_STD_CALL_CONV :HANDLE, :ULONG64, :PCSTR, :PBYTE, :size_t
    SYMADDSOURCESTREAMA typedef ptr TYPE_SYMADDSOURCESTREAMA

    @DefProto DllImport, SymAddSourceStreamW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PCWSTR, :PBYTE, :size_t>, 24
    @DefProto DllImport, SymSrvIsStoreW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR>, 8
    @DefProto DllImport, SymSrvIsStore, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR>, 8
    @DefProto DllImport, SymSrvDeltaName, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PCSTR, :PCSTR>, 20
    @DefProto DllImport, SymSrvDeltaNameW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PCWSTR, :PCWSTR>, 20
    @DefProto DllImport, SymSrvGetSupplement, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PCSTR>, 16
    @DefProto DllImport, SymSrvGetSupplementW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PCWSTR>, 16
    @DefProto DllImport, SymSrvGetFileIndexes, WIN_STD_CALL_CONV,, <:PCSTR, :ptr GUID, :PDWORD, :PDWORD, :DWORD>, 20
    @DefProto DllImport, SymSrvGetFileIndexesW, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr GUID, :PDWORD, :PDWORD, :DWORD>, 20
    @DefProto DllImport, SymSrvGetFileIndexStringW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PWSTR, :size_t, :DWORD>, 24
    @DefProto DllImport, SymSrvGetFileIndexString, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PSTR, :size_t, :DWORD>, 24
    SYMSRV_INDEX_INFO struct @Align
      sizeofstruct DWORD ?
      file SBYTE MAX_PATH + 1 dup (?)
      stripped BOOL ?
      timestamp DWORD ?
      size_ DWORD ?
      dbgfile SBYTE MAX_PATH + 1 dup (?)
      pdbfile SBYTE MAX_PATH + 1 dup (?)
      guid GUID <>
      sig DWORD ?
      age DWORD ?
    SYMSRV_INDEX_INFO ends
    PSYMSRV_INDEX_INFO typedef ptr SYMSRV_INDEX_INFO
    SYMSRV_INDEX_INFOW struct @Align
      sizeofstruct DWORD ?
      file WCHAR MAX_PATH + 1 dup (?)
      stripped BOOL ?
      timestamp DWORD ?
      size_ DWORD ?
      dbgfile WCHAR MAX_PATH + 1 dup (?)
      pdbfile WCHAR MAX_PATH + 1 dup (?)
      guid GUID <>
      sig DWORD ?
      age DWORD ?
    SYMSRV_INDEX_INFOW ends
    PSYMSRV_INDEX_INFOW typedef ptr SYMSRV_INDEX_INFOW
    @DefProto DllImport, SymSrvGetFileIndexInfo, WIN_STD_CALL_CONV,, <:PCSTR, :PSYMSRV_INDEX_INFO, :DWORD>, 12
    @DefProto DllImport, SymSrvGetFileIndexInfoW, WIN_STD_CALL_CONV,, <:PCWSTR, :PSYMSRV_INDEX_INFOW, :DWORD>, 12
    @DefProto DllImport, SymSrvStoreSupplement, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PCSTR, :DWORD>, 20
    @DefProto DllImport, SymSrvStoreSupplementW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :PCWSTR, :DWORD>, 20
    @DefProto DllImport, SymSrvStoreFile, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :DWORD>, 16
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymSrvStoreFileW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :DWORD>, 16
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    IMAGEHLP_SF_TYPE typedef SDWORD
    sfImage equ 0
    sfDbg equ 1
    sfPdb equ 2
    sfMpd equ 3
    sfMax equ 4

    @DefProto DllImport, SymGetSymbolFile, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :DWORD, :PSTR, :size_t, :PSTR, :size_t>, 32
    @DefProto DllImport, SymGetSymbolFileW, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PCWSTR, :DWORD, :PWSTR, :size_t, :PWSTR, :size_t>, 32
    TYPE_PDBGHELP_CREATE_USER_DUMP_CALLBACK typedef proto WIN_STD_CALL_CONV :DWORD, :ptr PVOID, :LPDWORD, :PVOID
    PDBGHELP_CREATE_USER_DUMP_CALLBACK typedef ptr TYPE_PDBGHELP_CREATE_USER_DUMP_CALLBACK

    DbgHelpCreateUserDump proto WIN_STD_CALL_CONV :LPCSTR, :PDBGHELP_CREATE_USER_DUMP_CALLBACK, :PVOID
    DbgHelpCreateUserDumpW proto WIN_STD_CALL_CONV :LPCWSTR, :PDBGHELP_CREATE_USER_DUMP_CALLBACK, :PVOID
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    @DefProto DllImport, SymGetSymFromAddr64, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD64, :PDWORD64, :PIMAGEHLP_SYMBOL64>, 20
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetSymFromAddr
      SymGetSymFromAddr equ <SymGetSymFromAddr64>
      endif
    else
      @DefProto DllImport, SymGetSymFromAddr, WIN_STD_CALL_CONV,, <:HANDLE, :DWORD, :PDWORD, :PIMAGEHLP_SYMBOL>, 16
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    @DefProto DllImport, SymGetSymFromName64, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PIMAGEHLP_SYMBOL64>, 12
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetSymFromName
      SymGetSymFromName equ <SymGetSymFromName64>
      endif
    else
      @DefProto DllImport, SymGetSymFromName, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PIMAGEHLP_SYMBOL>, 12
    endif
    ifndef EXT_OUTPUT_VER
    EXT_OUTPUT_VER equ 1
    endif
    SYMSRV_EXTENDED_OUTPUT_DATA struct @Align
      sizeOfStruct DWORD ?
      version DWORD ?
      filePtrMsg WCHAR MAX_PATH + 1 dup (?)
    SYMSRV_EXTENDED_OUTPUT_DATA ends
    PSYMSRV_EXTENDED_OUTPUT_DATA typedef ptr SYMSRV_EXTENDED_OUTPUT_DATA
    TYPE_PSYMBOLSERVERPROC typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PVOID, :DWORD, :DWORD, :PSTR
    PSYMBOLSERVERPROC typedef ptr TYPE_PSYMBOLSERVERPROC

    TYPE_PSYMBOLSERVERPROCA typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PVOID, :DWORD, :DWORD, :PSTR
    PSYMBOLSERVERPROCA typedef ptr TYPE_PSYMBOLSERVERPROCA

    TYPE_PSYMBOLSERVERPROCW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PVOID, :DWORD, :DWORD, :PWSTR
    PSYMBOLSERVERPROCW typedef ptr TYPE_PSYMBOLSERVERPROCW

    TYPE_PSYMBOLSERVERBYINDEXPROC typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PCSTR, :PSTR
    PSYMBOLSERVERBYINDEXPROC typedef ptr TYPE_PSYMBOLSERVERBYINDEXPROC

    TYPE_PSYMBOLSERVERBYINDEXPROCA typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PCSTR, :PSTR
    PSYMBOLSERVERBYINDEXPROCA typedef ptr TYPE_PSYMBOLSERVERBYINDEXPROCA

    TYPE_PSYMBOLSERVERBYINDEXPROCW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PCWSTR, :PWSTR
    PSYMBOLSERVERBYINDEXPROCW typedef ptr TYPE_PSYMBOLSERVERBYINDEXPROCW

    TYPE_PSYMBOLSERVEROPENPROC typedef proto WIN_STD_CALL_CONV
    PSYMBOLSERVEROPENPROC typedef ptr TYPE_PSYMBOLSERVEROPENPROC

    TYPE_PSYMBOLSERVERCLOSEPROC typedef proto WIN_STD_CALL_CONV
    PSYMBOLSERVERCLOSEPROC typedef ptr TYPE_PSYMBOLSERVERCLOSEPROC

    TYPE_PSYMBOLSERVERSETOPTIONSPROC typedef proto WIN_STD_CALL_CONV :UINT_PTR, :ULONG64
    PSYMBOLSERVERSETOPTIONSPROC typedef ptr TYPE_PSYMBOLSERVERSETOPTIONSPROC

    TYPE_PSYMBOLSERVERSETOPTIONSWPROC typedef proto WIN_STD_CALL_CONV :UINT_PTR, :ULONG64
    PSYMBOLSERVERSETOPTIONSWPROC typedef ptr TYPE_PSYMBOLSERVERSETOPTIONSWPROC

    TYPE_PSYMBOLSERVERCALLBACKPROC typedef proto WIN_STD_CALL_CONV :UINT_PTR, :ULONG64, :ULONG64
    PSYMBOLSERVERCALLBACKPROC typedef ptr TYPE_PSYMBOLSERVERCALLBACKPROC

    TYPE_PSYMBOLSERVERGETOPTIONSPROC typedef proto WIN_STD_CALL_CONV
    PSYMBOLSERVERGETOPTIONSPROC typedef ptr TYPE_PSYMBOLSERVERGETOPTIONSPROC

    TYPE_PSYMBOLSERVERPINGPROC typedef proto WIN_STD_CALL_CONV :PCSTR
    PSYMBOLSERVERPINGPROC typedef ptr TYPE_PSYMBOLSERVERPINGPROC

    TYPE_PSYMBOLSERVERPINGPROCA typedef proto WIN_STD_CALL_CONV :PCSTR
    PSYMBOLSERVERPINGPROCA typedef ptr TYPE_PSYMBOLSERVERPINGPROCA

    TYPE_PSYMBOLSERVERPINGPROCW typedef proto WIN_STD_CALL_CONV :PCWSTR
    PSYMBOLSERVERPINGPROCW typedef ptr TYPE_PSYMBOLSERVERPINGPROCW

    TYPE_PSYMBOLSERVERGETVERSION typedef proto WIN_STD_CALL_CONV :LPAPI_VERSION
    PSYMBOLSERVERGETVERSION typedef ptr TYPE_PSYMBOLSERVERGETVERSION

    TYPE_PSYMBOLSERVERDELTANAME typedef proto WIN_STD_CALL_CONV :PCSTR, :PVOID, :DWORD, :DWORD, :PVOID, :DWORD, :DWORD, :PSTR, :size_t
    PSYMBOLSERVERDELTANAME typedef ptr TYPE_PSYMBOLSERVERDELTANAME

    TYPE_PSYMBOLSERVERDELTANAMEW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PVOID, :DWORD, :DWORD, :PVOID, :DWORD, :DWORD, :PWSTR, :size_t
    PSYMBOLSERVERDELTANAMEW typedef ptr TYPE_PSYMBOLSERVERDELTANAMEW

    TYPE_PSYMBOLSERVERGETSUPPLEMENT typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PCSTR, :PSTR, :size_t
    PSYMBOLSERVERGETSUPPLEMENT typedef ptr TYPE_PSYMBOLSERVERGETSUPPLEMENT

    TYPE_PSYMBOLSERVERGETSUPPLEMENTW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PCWSTR, :PWSTR, :size_t
    PSYMBOLSERVERGETSUPPLEMENTW typedef ptr TYPE_PSYMBOLSERVERGETSUPPLEMENTW

    TYPE_PSYMBOLSERVERSTORESUPPLEMENT typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PCSTR, :PSTR, :size_t, :DWORD
    PSYMBOLSERVERSTORESUPPLEMENT typedef ptr TYPE_PSYMBOLSERVERSTORESUPPLEMENT

    TYPE_PSYMBOLSERVERSTORESUPPLEMENTW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PCWSTR, :PWSTR, :size_t, :DWORD
    PSYMBOLSERVERSTORESUPPLEMENTW typedef ptr TYPE_PSYMBOLSERVERSTORESUPPLEMENTW

    TYPE_PSYMBOLSERVERGETINDEXSTRING typedef proto WIN_STD_CALL_CONV :PVOID, :DWORD, :DWORD, :PSTR, :size_t
    PSYMBOLSERVERGETINDEXSTRING typedef ptr TYPE_PSYMBOLSERVERGETINDEXSTRING

    TYPE_PSYMBOLSERVERGETINDEXSTRINGW typedef proto WIN_STD_CALL_CONV :PVOID, :DWORD, :DWORD, :PWSTR, :size_t
    PSYMBOLSERVERGETINDEXSTRINGW typedef ptr TYPE_PSYMBOLSERVERGETINDEXSTRINGW

    TYPE_PSYMBOLSERVERSTOREFILE typedef proto WIN_STD_CALL_CONV :PCSTR, :PCSTR, :PVOID, :DWORD, :DWORD, :PSTR, :size_t, :DWORD
    PSYMBOLSERVERSTOREFILE typedef ptr TYPE_PSYMBOLSERVERSTOREFILE

    TYPE_PSYMBOLSERVERSTOREFILEW typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PVOID, :DWORD, :DWORD, :PWSTR, :size_t, :DWORD
    PSYMBOLSERVERSTOREFILEW typedef ptr TYPE_PSYMBOLSERVERSTOREFILEW

    TYPE_PSYMBOLSERVERISSTORE typedef proto WIN_STD_CALL_CONV :PCSTR
    PSYMBOLSERVERISSTORE typedef ptr TYPE_PSYMBOLSERVERISSTORE

    TYPE_PSYMBOLSERVERISSTOREW typedef proto WIN_STD_CALL_CONV :PCWSTR
    PSYMBOLSERVERISSTOREW typedef ptr TYPE_PSYMBOLSERVERISSTOREW

    TYPE_PSYMBOLSERVERVERSION typedef proto WIN_STD_CALL_CONV
    PSYMBOLSERVERVERSION typedef ptr TYPE_PSYMBOLSERVERVERSION

    TYPE_PSYMBOLSERVERMESSAGEPROC typedef proto WIN_STD_CALL_CONV :UINT_PTR, :ULONG64, :ULONG64
    PSYMBOLSERVERMESSAGEPROC typedef ptr TYPE_PSYMBOLSERVERMESSAGEPROC

    TYPE_PSYMBOLSERVERWEXPROC typedef proto WIN_STD_CALL_CONV :PCWSTR, :PCWSTR, :PVOID, :DWORD, :DWORD, :PWSTR, :PSYMSRV_EXTENDED_OUTPUT_DATA
    PSYMBOLSERVERWEXPROC typedef ptr TYPE_PSYMBOLSERVERWEXPROC

    TYPE_PSYMBOLSERVERPINGPROCWEX typedef proto WIN_STD_CALL_CONV :PCWSTR
    PSYMBOLSERVERPINGPROCWEX typedef ptr TYPE_PSYMBOLSERVERPINGPROCWEX

    TYPE_PSYMBOLSERVERGETOPTIONDATAPROC typedef proto WIN_STD_CALL_CONV :UINT_PTR, :PULONG64
    PSYMBOLSERVERGETOPTIONDATAPROC typedef ptr TYPE_PSYMBOLSERVERGETOPTIONDATAPROC

    TYPE_PSYMBOLSERVERSETHTTPAUTHHEADER typedef proto WIN_STD_CALL_CONV :PCWSTR
    PSYMBOLSERVERSETHTTPAUTHHEADER typedef ptr TYPE_PSYMBOLSERVERSETHTTPAUTHHEADER

    ifndef SYMSRV_VERSION
    SYMSRV_VERSION equ 2
    endif
    ifndef SSRVOPT_CALLBACK
    SSRVOPT_CALLBACK equ 00000001h
    endif
    ifndef SSRVOPT_DWORD
    SSRVOPT_DWORD equ 00000002h
    endif
    ifndef SSRVOPT_DWORDPTR
    SSRVOPT_DWORDPTR equ 00000004h
    endif
    ifndef SSRVOPT_GUIDPTR
    SSRVOPT_GUIDPTR equ 00000008h
    endif
    ifndef SSRVOPT_OLDGUIDPTR
    SSRVOPT_OLDGUIDPTR equ 00000010h
    endif
    ifndef SSRVOPT_UNATTENDED
    SSRVOPT_UNATTENDED equ 00000020h
    endif
    ifndef SSRVOPT_NOCOPY
    SSRVOPT_NOCOPY equ 00000040h
    endif
    ifndef SSRVOPT_GETPATH
    SSRVOPT_GETPATH equ 00000040h
    endif
    ifndef SSRVOPT_PARENTWIN
    SSRVOPT_PARENTWIN equ 00000080h
    endif
    ifndef SSRVOPT_PARAMTYPE
    SSRVOPT_PARAMTYPE equ 00000100h
    endif
    ifndef SSRVOPT_SECURE
    SSRVOPT_SECURE equ 00000200h
    endif
    ifndef SSRVOPT_TRACE
    SSRVOPT_TRACE equ 00000400h
    endif
    ifndef SSRVOPT_SETCONTEXT
    SSRVOPT_SETCONTEXT equ 00000800h
    endif
    ifndef SSRVOPT_PROXY
    SSRVOPT_PROXY equ 00001000h
    endif
    ifndef SSRVOPT_DOWNSTREAM_STORE
    SSRVOPT_DOWNSTREAM_STORE equ 00002000h
    endif
    ifndef SSRVOPT_OVERWRITE
    SSRVOPT_OVERWRITE equ 00004000h
    endif
    ifndef SSRVOPT_RESETTOU
    SSRVOPT_RESETTOU equ 00008000h
    endif
    ifndef SSRVOPT_CALLBACKW
    SSRVOPT_CALLBACKW equ 00010000h
    endif
    ifndef SSRVOPT_FLAT_DEFAULT_STORE
    SSRVOPT_FLAT_DEFAULT_STORE equ 00020000h
    endif
    ifndef SSRVOPT_PROXYW
    SSRVOPT_PROXYW equ 00040000h
    endif
    ifndef SSRVOPT_MESSAGE
    SSRVOPT_MESSAGE equ 00080000h
    endif
    ifndef SSRVOPT_SERVICE
    SSRVOPT_SERVICE equ 00100000h
    endif
    ifndef SSRVOPT_FAVOR_COMPRESSED
    SSRVOPT_FAVOR_COMPRESSED equ 00200000h
    endif
    ifndef SSRVOPT_STRING
    SSRVOPT_STRING equ 00400000h
    endif
    ifndef SSRVOPT_WINHTTP
    SSRVOPT_WINHTTP equ 00800000h
    endif
    ifndef SSRVOPT_WININET
    SSRVOPT_WININET equ 01000000h
    endif
    ifndef SSRVOPT_DONT_UNCOMPRESS
    SSRVOPT_DONT_UNCOMPRESS equ 02000000h
    endif
    ifndef SSRVOPT_DISABLE_PING_HOST
    SSRVOPT_DISABLE_PING_HOST equ 04000000h
    endif
    ifndef SSRVOPT_DISABLE_TIMEOUT
    SSRVOPT_DISABLE_TIMEOUT equ 08000000h
    endif
    ifndef SSRVOPT_ENABLE_COMM_MSG
    SSRVOPT_ENABLE_COMM_MSG equ 10000000h
    endif
    ifndef SSRVOPT_URI_FILTER
    SSRVOPT_URI_FILTER equ 20000000h
    endif
    ifndef SSRVOPT_URI_TIERS
    SSRVOPT_URI_TIERS equ 40000000h
    endif
    ifndef SSRVOPT_RETRY_APP_HANG
    SSRVOPT_RETRY_APP_HANG equ 80000000h
    endif
    ifndef SSRVOPT_MAX
    SSRVOPT_MAX equ 80000000h
    endif
    ifndef SSRVOPT_RESET
    SSRVOPT_RESET equ (- 1)
    endif
    ifndef NUM_SSRVOPTS
    NUM_SSRVOPTS equ 32
    endif
    ifndef SSRVURI_HTTP_NORMAL
    SSRVURI_HTTP_NORMAL equ 01h
    endif
    ifndef SSRVURI_HTTP_COMPRESSED
    SSRVURI_HTTP_COMPRESSED equ 02h
    endif
    ifndef SSRVURI_HTTP_FILEPTR
    SSRVURI_HTTP_FILEPTR equ 04h
    endif
    ifndef SSRVURI_UNC_NORMAL
    SSRVURI_UNC_NORMAL equ 10h
    endif
    ifndef SSRVURI_UNC_COMPRESSED
    SSRVURI_UNC_COMPRESSED equ 20h
    endif
    ifndef SSRVURI_UNC_FILEPTR
    SSRVURI_UNC_FILEPTR equ 40h
    endif
    ifndef SSRVURI_HTTP_MASK
    SSRVURI_HTTP_MASK equ 0Fh
    endif
    ifndef SSRVURI_UNC_MASK
    SSRVURI_UNC_MASK equ 0F0h
    endif
    ifndef SSRVURI_ALL
    SSRVURI_ALL equ 0FFh
    endif
    ifndef SSRVURI_NORMAL
    SSRVURI_NORMAL equ <SSRVURI_HTTP_NORMAL>
    endif
    ifndef SSRVURI_COMPRESSED
    SSRVURI_COMPRESSED equ <SSRVURI_HTTP_COMPRESSED>
    endif
    ifndef SSRVURI_FILEPTR
    SSRVURI_FILEPTR equ <SSRVURI_HTTP_FILEPTR>
    endif
    ifndef SSRVACTION_TRACE
    SSRVACTION_TRACE equ 1
    endif
    ifndef SSRVACTION_QUERYCANCEL
    SSRVACTION_QUERYCANCEL equ 2
    endif
    ifndef SSRVACTION_EVENT
    SSRVACTION_EVENT equ 3
    endif
    ifndef SSRVACTION_EVENTW
    SSRVACTION_EVENTW equ 4
    endif
    ifndef SSRVACTION_SIZE
    SSRVACTION_SIZE equ 5
    endif
    ifndef SSRVACTION_HTTPSTATUS
    SSRVACTION_HTTPSTATUS equ 6
    endif
    ifndef SSRVACTION_XMLOUTPUT
    SSRVACTION_XMLOUTPUT equ 7
    endif
    ifndef SSRVACTION_CHECKSUMSTATUS
    SSRVACTION_CHECKSUMSTATUS equ 8
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    ifndef SYMSTOREOPT_COMPRESS
    SYMSTOREOPT_COMPRESS equ 01h
    endif
    ifndef SYMSTOREOPT_OVERWRITE
    SYMSTOREOPT_OVERWRITE equ 02h
    endif
    ifndef SYMSTOREOPT_RETURNINDEX
    SYMSTOREOPT_RETURNINDEX equ 04h
    endif
    ifndef SYMSTOREOPT_POINTER
    SYMSTOREOPT_POINTER equ 08h
    endif
    ifndef SYMSTOREOPT_ALT_INDEX
    SYMSTOREOPT_ALT_INDEX equ 10h
    endif
    ifndef SYMSTOREOPT_UNICODE
    SYMSTOREOPT_UNICODE equ 20h
    endif
    ifndef SYMSTOREOPT_PASS_IF_EXISTS
    SYMSTOREOPT_PASS_IF_EXISTS equ 40h
    endif
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS)
    ifdef DBGHELP_TRANSLATE_TCHAR
      ifndef SymInitialize
      SymInitialize equ <SymInitializeW>
      endif
      ifndef SymAddSymbol
      SymAddSymbol equ <SymAddSymbolW>
      endif
      ifndef SymDeleteSymbol
      SymDeleteSymbol equ <SymDeleteSymbolW>
      endif
      ifndef SearchTreeForFile
      SearchTreeForFile equ <SearchTreeForFileW>
      endif
      ifndef UnDecorateSymbolName
      UnDecorateSymbolName equ <UnDecorateSymbolNameW>
      endif
      ifndef SymGetLineFromName64
      SymGetLineFromName64 equ <SymGetLineFromNameW64>
      endif
      ifndef SymGetLineFromAddr64
      SymGetLineFromAddr64 equ <SymGetLineFromAddrW64>
      endif
      ifndef SymGetLineFromInlineContext
      SymGetLineFromInlineContext equ <SymGetLineFromInlineContextW>
      endif
      ifndef SymGetLineNext64
      SymGetLineNext64 equ <SymGetLineNextW64>
      endif
      ifndef SymGetLinePrev64
      SymGetLinePrev64 equ <SymGetLinePrevW64>
      endif
      ifndef SymFromName
      SymFromName equ <SymFromNameW>
      endif
      ifndef SymFindExecutableImage
      SymFindExecutableImage equ <SymFindExecutableImageW>
      endif
      ifndef FindExecutableImageEx
      FindExecutableImageEx equ <FindExecutableImageExW>
      endif
      ifndef SymSearch
      SymSearch equ <SymSearchW>
      endif
      ifndef SymEnumLines
      SymEnumLines equ <SymEnumLinesW>
      endif
      ifndef SymEnumSourceLines
      SymEnumSourceLines equ <SymEnumSourceLinesW>
      endif
      ifndef SymGetTypeFromName
      SymGetTypeFromName equ <SymGetTypeFromNameW>
      endif
      ifndef SymEnumSymbolsForAddr
      SymEnumSymbolsForAddr equ <SymEnumSymbolsForAddrW>
      endif
      ifndef SymFromAddr
      SymFromAddr equ <SymFromAddrW>
      endif
      ifndef SymFromInlineContext
      SymFromInlineContext equ <SymFromInlineContextW>
      endif
      ifndef SymMatchString
      SymMatchString equ <SymMatchStringW>
      endif
      ifndef SymEnumSourceFiles
      SymEnumSourceFiles equ <SymEnumSourceFilesW>
      endif
      ifndef SymEnumSymbols
      SymEnumSymbols equ <SymEnumSymbolsW>
      endif
      ifndef SymEnumSymbolsEx
      SymEnumSymbolsEx equ <SymEnumSymbolsExW>
      endif
      ifndef SymLoadModuleEx
      SymLoadModuleEx equ <SymLoadModuleExW>
      endif
      ifndef SymSetSearchPath
      SymSetSearchPath equ <SymSetSearchPathW>
      endif
      ifndef SymGetSearchPath
      SymGetSearchPath equ <SymGetSearchPathW>
      endif
      ifndef EnumDirTree
      EnumDirTree equ <EnumDirTreeW>
      endif
      ifndef SymFromToken
      SymFromToken equ <SymFromTokenW>
      endif
      ifndef SymFromIndex
      SymFromIndex equ <SymFromIndexW>
      endif
      ifndef SymGetScope
      SymGetScope equ <SymGetScopeW>
      endif
      ifndef SymNext
      SymNext equ <SymNextW>
      endif
      ifndef SymPrev
      SymPrev equ <SymPrevW>
      endif
      ifndef SymEnumTypes
      SymEnumTypes equ <SymEnumTypesW>
      endif
      ifndef SymEnumTypesByName
      SymEnumTypesByName equ <SymEnumTypesByNameW>
      endif
      ifndef SymRegisterCallback64
      SymRegisterCallback64 equ <SymRegisterCallbackW64>
      endif
      ifndef SymFindDebugInfoFile
      SymFindDebugInfoFile equ <SymFindDebugInfoFileW>
      endif
      ifndef FindDebugInfoFileEx
      FindDebugInfoFileEx equ <FindDebugInfoFileExW>
      endif
      ifndef SymFindFileInPath
      SymFindFileInPath equ <SymFindFileInPathW>
      endif
      ifndef SymEnumerateModules64
      SymEnumerateModules64 equ <SymEnumerateModulesW64>
      endif
      ifndef SymSetHomeDirectory
      SymSetHomeDirectory equ <SymSetHomeDirectoryW>
      endif
      ifndef SymGetHomeDirectory
      SymGetHomeDirectory equ <SymGetHomeDirectoryW>
      endif
      ifndef SymGetSourceFile
      SymGetSourceFile equ <SymGetSourceFileW>
      endif
      ifndef SymGetSourceFileToken
      SymGetSourceFileToken equ <SymGetSourceFileTokenW>
      endif
      ifndef SymGetSourceFileFromToken
      SymGetSourceFileFromToken equ <SymGetSourceFileFromTokenW>
      endif
      ifndef SymGetSourceVarFromToken
      SymGetSourceVarFromToken equ <SymGetSourceVarFromTokenW>
      endif
      ifndef SymGetSourceFileTokenByTokenName
      SymGetSourceFileTokenByTokenName equ <SymGetSourceFileTokenByTokenNameW>
      endif
      ifndef SymGetFileLineOffsets64
      SymGetFileLineOffsets64 equ <SymGetFileLineOffsetsW64>
      endif
      ifndef SymFindFileInPath
      SymFindFileInPath equ <SymFindFileInPathW>
      endif
      ifndef SymMatchFileName
      SymMatchFileName equ <SymMatchFileNameW>
      endif
      ifndef SymGetSourceFileFromTokenByTokenName
      SymGetSourceFileFromTokenByTokenName equ <SymGetSourceFileFromTokenByTokenNameW>
      endif
      ifndef SymGetModuleInfo64
      SymGetModuleInfo64 equ <SymGetModuleInfoW64>
      endif
      ifndef SymAddSourceStream
      SymAddSourceStream equ <SymAddSourceStreamW>
      endif
      ifndef SymSrvIsStore
      SymSrvIsStore equ <SymSrvIsStoreW>
      endif
      ifndef SymSrvDeltaName
      SymSrvDeltaName equ <SymSrvDeltaNameW>
      endif
      ifndef SymSrvGetSupplement
      SymSrvGetSupplement equ <SymSrvGetSupplementW>
      endif
      ifndef SymSrvStoreSupplement
      SymSrvStoreSupplement equ <SymSrvStoreSupplementW>
      endif
      ifndef SymSrvGetFileIndexes
      SymSrvGetFileIndexes equ <SymSrvGetFileIndexes>
      endif
      ifndef SymSrvGetFileIndexString
      SymSrvGetFileIndexString equ <SymSrvGetFileIndexStringW>
      endif
      ifndef SymSrvStoreFile
      SymSrvStoreFile equ <SymSrvStoreFileW>
      endif
      ifndef SymGetSymbolFile
      SymGetSymbolFile equ <SymGetSymbolFileW>
      endif
      ifndef EnumerateLoadedModules64
      EnumerateLoadedModules64 equ <EnumerateLoadedModulesW64>
      endif
      ifndef EnumerateLoadedModulesEx
      EnumerateLoadedModulesEx equ <EnumerateLoadedModulesExW>
      endif
      ifndef SymSrvGetFileIndexInfo
      SymSrvGetFileIndexInfo equ <SymSrvGetFileIndexInfoW>
      endif
      ifndef IMAGEHLP_LINE64
      IMAGEHLP_LINE64 equ <IMAGEHLP_LINEW64>
      endif
      ifndef PIMAGEHLP_LINE64
      PIMAGEHLP_LINE64 equ <PIMAGEHLP_LINEW64>
      endif
      ifndef SYMBOL_INFO
      SYMBOL_INFO equ <SYMBOL_INFOW>
      endif
      ifndef PSYMBOL_INFO
      PSYMBOL_INFO equ <PSYMBOL_INFOW>
      endif
      ifndef SYMBOL_INFO_PACKAGE
      SYMBOL_INFO_PACKAGE equ <SYMBOL_INFO_PACKAGEW>
      endif
      ifndef PSYMBOL_INFO_PACKAGE
      PSYMBOL_INFO_PACKAGE equ <PSYMBOL_INFO_PACKAGEW>
      endif
      ifndef FIND_EXE_FILE_CALLBACK
      FIND_EXE_FILE_CALLBACK equ <FIND_EXE_FILE_CALLBACKW>
      endif
      ifndef PFIND_EXE_FILE_CALLBACK
      PFIND_EXE_FILE_CALLBACK equ <PFIND_EXE_FILE_CALLBACKW>
      endif
      ifndef SYM_ENUMERATESYMBOLS_CALLBACK
      SYM_ENUMERATESYMBOLS_CALLBACK equ <SYM_ENUMERATESYMBOLS_CALLBACKW>
      endif
      ifndef PSYM_ENUMERATESYMBOLS_CALLBACK
      PSYM_ENUMERATESYMBOLS_CALLBACK equ <PSYM_ENUMERATESYMBOLS_CALLBACKW>
      endif
      ifndef SRCCODEINFO
      SRCCODEINFO equ <SRCCODEINFOW>
      endif
      ifndef PSRCCODEINFO
      PSRCCODEINFO equ <PSRCCODEINFOW>
      endif
      ifndef SOURCEFILE
      SOURCEFILE equ <SOURCEFILEW>
      endif
      ifndef PSOURCEFILE
      PSOURCEFILE equ <PSOURCEFILEW>
      endif
      ifndef SYM_ENUMSOURECFILES_CALLBACK
      SYM_ENUMSOURECFILES_CALLBACK equ <SYM_ENUMSOURCEFILES_CALLBACKW>
      endif
      ifndef PSYM_ENUMSOURCEFILES_CALLBACK
      PSYM_ENUMSOURCEFILES_CALLBACK equ <PSYM_ENUMSOURECFILES_CALLBACKW>
      endif
      ifndef IMAGEHLP_CBA_EVENT
      IMAGEHLP_CBA_EVENT equ <IMAGEHLP_CBA_EVENTW>
      endif
      ifndef PIMAGEHLP_CBA_EVENT
      PIMAGEHLP_CBA_EVENT equ <PIMAGEHLP_CBA_EVENTW>
      endif
      ifndef PENUMDIRTREE_CALLBACK
      PENUMDIRTREE_CALLBACK equ <PENUMDIRTREE_CALLBACKW>
      endif
      ifndef IMAGEHLP_DEFERRED_SYMBOL_LOAD64
      IMAGEHLP_DEFERRED_SYMBOL_LOAD64 equ <IMAGEHLP_DEFERRED_SYMBOL_LOADW64>
      endif
      ifndef PIMAGEHLP_DEFERRED_SYMBOL_LOAD64
      PIMAGEHLP_DEFERRED_SYMBOL_LOAD64 equ <PIMAGEHLP_DEFERRED_SYMBOL_LOADW64>
      endif
      ifndef PFIND_DEBUG_FILE_CALLBACK
      PFIND_DEBUG_FILE_CALLBACK equ <PFIND_DEBUG_FILE_CALLBACKW>
      endif
      ifndef PFINDFILEINPATHCALLBACK
      PFINDFILEINPATHCALLBACK equ <PFINDFILEINPATHCALLBACKW>
      endif
      ifndef IMAGEHLP_MODULE64
      IMAGEHLP_MODULE64 equ <IMAGEHLP_MODULEW64>
      endif
      ifndef PIMAGEHLP_MODULE64
      PIMAGEHLP_MODULE64 equ <PIMAGEHLP_MODULEW64>
      endif
      ifndef SYMSRV_INDEX_INFO
      SYMSRV_INDEX_INFO equ <SYMSRV_INDEX_INFOW>
      endif
      ifndef PSYMSRV_INDEX_INFO
      PSYMSRV_INDEX_INFO equ <PSYMSRV_INDEX_INFOW>
      endif
      ifndef PSYMBOLSERVERPROC
      PSYMBOLSERVERPROC equ <PSYMBOLSERVERPROCW>
      endif
      ifndef PSYMBOLSERVERPINGPROC
      PSYMBOLSERVERPINGPROC equ <PSYMBOLSERVERPINGPROCW>
      endif
    endif
    @DefProto DllImport, FindFileInPath, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :PVOID, :DWORD, :DWORD, :DWORD, :PSTR>, 32
    @DefProto DllImport, FindFileInSearchPath, WIN_STD_CALL_CONV,, <:HANDLE, :PCSTR, :PCSTR, :DWORD, :DWORD, :DWORD, :PSTR>, 28
    @DefProto DllImport, SymEnumSym, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PSYM_ENUMERATESYMBOLS_CALLBACK, :PVOID>, 20
    @DefProto DllImport, SymEnumerateSymbols64, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PSYM_ENUMSYMBOLS_CALLBACK64, :PVOID>, 20
    @DefProto DllImport, SymEnumerateSymbolsW64, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG64, :PSYM_ENUMSYMBOLS_CALLBACK64W, :PVOID>, 20
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymEnumerateSymbols
      SymEnumerateSymbols equ <SymEnumerateSymbols64>
      endif
      ifndef SymEnumerateSymbolsW
      SymEnumerateSymbolsW equ <SymEnumerateSymbolsW64>
      endif
    else
      @DefProto DllImport, SymEnumerateSymbols, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG, :PSYM_ENUMSYMBOLS_CALLBACK, :PVOID>, 16
      @DefProto DllImport, SymEnumerateSymbolsW, WIN_STD_CALL_CONV,, <:HANDLE, :ULONG, :PSYM_ENUMSYMBOLS_CALLBACKW, :PVOID>, 16
    endif
    @DefProto DllImport, SymLoadModule64, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :PCSTR, :PCSTR, :DWORD64, :DWORD>, 28
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymLoadModule
      SymLoadModule equ <SymLoadModule64>
      endif
    else
      @DefProto DllImport, SymLoadModule, WIN_STD_CALL_CONV,, <:HANDLE, :HANDLE, :PCSTR, :PCSTR, :DWORD, :DWORD>, 24
    endif
    @DefProto DllImport, SymGetSymNext64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOL64>, 8
    @DefProto DllImport, SymGetSymNextW64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOLW64>, 8
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetSymNext
      SymGetSymNext equ <SymGetSymNext64>
      endif
      ifndef SymGetSymNextW
      SymGetSymNextW equ <SymGetSymNextW64>
      endif
    else
      @DefProto DllImport, SymGetSymNext, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOL>, 8
      @DefProto DllImport, SymGetSymNextW, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOLW>, 8
    endif
    @DefProto DllImport, SymGetSymPrev64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOL64>, 8
    @DefProto DllImport, SymGetSymPrevW64, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOLW64>, 8
    if  not Defined(_IMAGEHLP_SOURCE_) and Defined(_IMAGEHLP64)
      ifndef SymGetSymPrev
      SymGetSymPrev equ <SymGetSymPrev64>
      endif
      ifndef SymGetSymPrevW
      SymGetSymPrevW equ <SymGetSymPrevW64>
      endif
    else
      @DefProto DllImport, SymGetSymPrev, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOL>, 8
      @DefProto DllImport, SymGetSymPrevW, WIN_STD_CALL_CONV,, <:HANDLE, :PIMAGEHLP_SYMBOLW>, 8
    endif
    TYPE_LPCALL_BACK_USER_INTERRUPT_ROUTINE typedef proto WIN_STD_CALL_CONV
    LPCALL_BACK_USER_INTERRUPT_ROUTINE typedef ptr TYPE_LPCALL_BACK_USER_INTERRUPT_ROUTINE

    DBGHELP_DATA_REPORT_STRUCT struct @Align
      pBinPathNonExist PCWSTR ?
      pSymbolPathNonExist PCWSTR ?
    DBGHELP_DATA_REPORT_STRUCT ends
    PDBGHELP_DATA_REPORT_STRUCT typedef ptr DBGHELP_DATA_REPORT_STRUCT
    @DefProto DllImport, SetCheckUserInterruptShared, WIN_STD_CALL_CONV,, <:LPCALL_BACK_USER_INTERRUPT_ROUTINE>, 4
    @DefProto DllImport, GetCheckUserInterruptShared, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, GetSymLoadError, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, SetSymLoadError, WIN_STD_CALL_CONV,, <:DWORD>, 4
    @DefProto DllImport, ReportSymbolLoadSummary, WIN_STD_CALL_CONV,, <:HANDLE, :PCWSTR, :PDBGHELP_DATA_REPORT_STRUCT>, 12
    @DefProto DllImport, RemoveInvalidModuleList, WIN_STD_CALL_CONV,, <:HANDLE>, 4
    ifndef SYMF_OMAP_GENERATED
    SYMF_OMAP_GENERATED equ 00000001h
    endif
    ifndef SYMF_OMAP_MODIFIED
    SYMF_OMAP_MODIFIED equ 00000002h
    endif
    ifndef SYMF_REGISTER
    SYMF_REGISTER equ 00000008h
    endif
    ifndef SYMF_REGREL
    SYMF_REGREL equ 00000010h
    endif
    ifndef SYMF_FRAMEREL
    SYMF_FRAMEREL equ 00000020h
    endif
    ifndef SYMF_PARAMETER
    SYMF_PARAMETER equ 00000040h
    endif
    ifndef SYMF_LOCAL
    SYMF_LOCAL equ 00000080h
    endif
    ifndef SYMF_CONSTANT
    SYMF_CONSTANT equ 00000100h
    endif
    ifndef SYMF_EXPORT
    SYMF_EXPORT equ 00000200h
    endif
    ifndef SYMF_FORWARDER
    SYMF_FORWARDER equ 00000400h
    endif
    ifndef SYMF_FUNCTION
    SYMF_FUNCTION equ 00000800h
    endif
    ifndef SYMF_VIRTUAL
    SYMF_VIRTUAL equ 00001000h
    endif
    ifndef SYMF_THUNK
    SYMF_THUNK equ 00002000h
    endif
    ifndef SYMF_TLSREL
    SYMF_TLSREL equ 00004000h
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_VALUEPRESENT
    IMAGEHLP_SYMBOL_INFO_VALUEPRESENT equ 1
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_REGISTER
    IMAGEHLP_SYMBOL_INFO_REGISTER equ <SYMF_REGISTER>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_REGRELATIVE
    IMAGEHLP_SYMBOL_INFO_REGRELATIVE equ <SYMF_REGREL>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_FRAMERELATIVE
    IMAGEHLP_SYMBOL_INFO_FRAMERELATIVE equ <SYMF_FRAMEREL>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_PARAMETER
    IMAGEHLP_SYMBOL_INFO_PARAMETER equ <SYMF_PARAMETER>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_LOCAL
    IMAGEHLP_SYMBOL_INFO_LOCAL equ <SYMF_LOCAL>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_CONSTANT
    IMAGEHLP_SYMBOL_INFO_CONSTANT equ <SYMF_CONSTANT>
    endif
    ifndef IMAGEHLP_SYMBOL_FUNCTION
    IMAGEHLP_SYMBOL_FUNCTION equ <SYMF_FUNCTION>
    endif
    ifndef IMAGEHLP_SYMBOL_VIRTUAL
    IMAGEHLP_SYMBOL_VIRTUAL equ <SYMF_VIRTUAL>
    endif
    ifndef IMAGEHLP_SYMBOL_THUNK
    IMAGEHLP_SYMBOL_THUNK equ <SYMF_THUNK>
    endif
    ifndef IMAGEHLP_SYMBOL_INFO_TLSRELATIVE
    IMAGEHLP_SYMBOL_INFO_TLSRELATIVE equ <SYMF_TLSREL>
    endif
    @DefProto DllImport, RangeMapCreate, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, RangeMapFree, WIN_STD_CALL_CONV,, <:PVOID>, 4
    ifndef IMAGEHLP_RMAP_MAPPED_FLAT
    IMAGEHLP_RMAP_MAPPED_FLAT equ 00000001h
    endif
    ifndef IMAGEHLP_RMAP_BIG_ENDIAN
    IMAGEHLP_RMAP_BIG_ENDIAN equ 00000002h
    endif
    ifndef IMAGEHLP_RMAP_IGNORE_MISCOMPARE
    IMAGEHLP_RMAP_IGNORE_MISCOMPARE equ 00000004h
    endif
    ifndef IMAGEHLP_RMAP_FIXUP_ARM64X
    IMAGEHLP_RMAP_FIXUP_ARM64X equ 10000000h
    endif
    ifndef IMAGEHLP_RMAP_LOAD_RW_DATA_SECTIONS
    IMAGEHLP_RMAP_LOAD_RW_DATA_SECTIONS equ 20000000h
    endif
    ifndef IMAGEHLP_RMAP_OMIT_SHARED_RW_DATA_SECTIONS
    IMAGEHLP_RMAP_OMIT_SHARED_RW_DATA_SECTIONS equ 40000000h
    endif
    ifndef IMAGEHLP_RMAP_FIXUP_IMAGEBASE
    IMAGEHLP_RMAP_FIXUP_IMAGEBASE equ 80000000h
    endif
    @DefProto DllImport, RangeMapAddPeImageSections, WIN_STD_CALL_CONV,, <:PVOID, :PCWSTR, :PVOID, :DWORD, :DWORD64, :DWORD64, :DWORD>, 36
    @DefProto DllImport, RangeMapRemove, WIN_STD_CALL_CONV,, <:PVOID, :DWORD64>, 12
    @DefProto DllImport, RangeMapRead, WIN_STD_CALL_CONV,, <:PVOID, :DWORD64, :PVOID, :DWORD, :DWORD, :PDWORD>, 28
    @DefProto DllImport, RangeMapWrite, WIN_STD_CALL_CONV,, <:PVOID, :DWORD64, :PVOID, :DWORD, :DWORD, :PDWORD>, 28
  endif
  if WINAPI_FAMILY_PARTITION(NONGAMESPARTITIONS or WINAPI_PARTITION_GAMES)
    ;[...]
    @PackPop
    include minidumpapiset.inc
  endif
endif
