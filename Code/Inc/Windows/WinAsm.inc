; ==================================================================================================
; Title:    WinAsm.inc
; Author:   G. Friedrich
; Version:  B.01.01
; Purpose:  This file is intended to be used with the translated header files of the h2incX project.
;           It must be included ahead of Windows.inc file.
;           This include file is *NOT* automatically generated.
; Notes:
; - 1. 'guiddef.inc': replace the following macros
;       ifdef INITGUID
;         DEFINE_GUID macro GUID_Name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8
;          GUID_Name GUID { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8}}
;         endm
;       else
;         DEFINE_GUID macro GUID_Name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8
;          externdef GUID_Name:GUID
;          s&GUID_Name textequ <GUID {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}>
;         endm
;       endif
;
;       DEFINE_OLEGUID macro GUID_Name, l, w1, w2
;         DEFINE_GUID GUID_Name, l, w1, w2, 0C0h, 0, 0, 0, 0, 0, 0, 46h
;       endm
;
; - 2. 'guiddef.inc': replace occurences of REFGUID, REFIID, REFCLSID, REFFMTID, etc.
;       REFxxxx typedef ptr GUID
;
; - 3. 'WinNT.inc': replace DECLARE_HANDLE macro
;       DECLARE_HANDLE macro name
;         name typedef HANDLE
;       endm
;
; - 4. 'ComBaseApi.inc': Replace the following macro
;       STDMETHOD macro Mthd: Args:vararg
;       endm
;       STDMETHOD_ macro type, Mthd
;       endm
;       STDMETHODV macro Mthd
;       endm
;       STDMETHODV_ macro type, Mthd
;       endm
;
; - 5. For MASM, size_t must be defined earlier as it is in C.
;      'CrtDefs.inc': remove size_t definitions. The definition is added in this file.
;
; - 6. The PP logic must be changed a bit, since MASM and UASM fully check all params
;      in an 'AND' conditional statement. That leads to problems when we check for the
;      exitance of a symbol 'AND' for some value of the same. In example ('basetsd.inc'):
;
;                                                       ??AND_001 = 0
;      if (defined(__midl) and (501 lt __midl))         if defined(__midl)
;        INT_PTR typedef SDWORD                           if 501 lt __midl
;        …                                                  INT_PTR typedef SDWORD
;      else                                                 …
;        if defined(_WIN64)                               else
;          INT_PTR typedef QWORD                            ??AND_001 = 1
;          …                                              endif
;        else                                           else
;          INT_PTR typedef _W64               ---\           ??AND_001 = 1
;          …                                  ---/      endif
;        endif
;      endif                                            if ??AND_001 eq 1
;                                                         if defined(_WIN64)
;                                                           INT_PTR typedef QWORD
;                                                           …
;                                                         else
;                                                           INT_PTR typedef _W64
;                                                           …
;                                                         endif
;                                                       endif
;
; - 7. 'wincrypt.inc': replace 'CryptSignCertificate' with this definition
;
;      ifdef CMSG_SIGNER_ENCODE_INFO_HAS_IUM_FIELDS
;        @DefProto DllImport, CryptSignCertificate, <:BCRYPT_KEY_HANDLE,:DWORD, :DWORD, :ptr BYTE, :DWORD, :PCRYPT_ALGORITHM_IDENTIFIER, :ptr , :ptr BYTE, :ptr DWORD>, 40
;        @DefProto DllImport, CryptSignAndEncodeCertificate, <:BCRYPT_KEY_HANDLE,:DWORD, :DWORD, :LPSTR, :ptr , :PCRYPT_ALGORITHM_IDENTIFIER, :ptr , :ptr BYTE, :ptr DWORD>, 40
;      else
;        @DefProto DllImport, CryptSignCertificate, <:HCRYPTPROV_OR_NCRYPT_KEY_HANDLE,:DWORD, :DWORD, :ptr BYTE, :DWORD, :PCRYPT_ALGORITHM_IDENTIFIER, :ptr , :ptr BYTE, :ptr DWORD>, 40
;        @DefProto DllImport, CryptSignAndEncodeCertificate, <:HCRYPTPROV_OR_NCRYPT_KEY_HANDLE,:DWORD, :DWORD, :LPSTR, :ptr , :PCRYPT_ALGORITHM_IDENTIFIER, :ptr , :ptr BYTE, :ptr DWORD>, 40
;      endif
;
; - 8. 'winnt.inc': replace with the following lines
;      PENCLAVE_TARGET_FUNCTION typedef proto :ptr ENCLAVE_TARGET_FUNCTION
;      IMAGE_ARCHIVE_START equ <"!<arch!>",0Ah>
;
; - 9. 'shlobj_core.inc': replace with the following lines
;      if (NTDDI_VERSION ge NTDDI_VISTA)
;        SHELLFLAGSTATE struct
;          SHELLFLAGSTATE_??74 record fShowAllObjects_??74:1, fShowExtensions_??74:1, fNoConfirmRecycle_??74:1, fShowSysFiles_??74:1, fShowCompColor_??74:1, fDoubleClickInWebView_??74:1, fDesktopHTML_??74:1, fWin95Classic_??74:1, fDontPrettyPath_??74:1, fShowAttribCol_??74:1, fMapNetDrvBtn_??74:1, fShowInfoTip_??74:1, fHideIcons_??74:1, fAutoCheckSelect_??74:1, fIconsOnly_??74:1, fRestFlags_??74:1
;        SHELLFLAGSTATE ends
;      else
;        SHELLFLAGSTATE struct
;          SHELLFLAGSTATE_??74 record fShowAllObjects_??74:1, fShowExtensions_??74:1, fNoConfirmRecycle_??74:1, fShowSysFiles_??74:1, fShowCompColor_??74:1, fDoubleClickInWebView_??74:1, fDesktopHTML_??74:1, fWin95Classic_??74:1, fDontPrettyPath_??74:1, fShowAttribCol_??74:1, fMapNetDrvBtn_??74:1, fShowInfoTip_??74:1, fHideIcons_??74:1, fRestFlags_??74:3
;        SHELLFLAGSTATE ends
;      endif


; ==================================================================================================


ifndef _INC_WINASM
  _INC_WINASM equ <>

  option nokeyword:<this>
  option nokeyword:<name>

  ifdef __UASM__
  elseifdef __JWASM__
  elseifdef __ASMC__
  elseif @Version lt 800
    SQWORD typedef QWORD    ;Ugly, but MASM 6.15 does not know about SQWORD
  endif

  void                      equ   <>
  TRUE                      equ   1                     ;Compatible with Windows_XX.inc
  FALSE                     equ   0
  NULL                      equ   0

  _WIN32_WINNT_NT4          equ   0400h                 ;Windows NT 4.0
  _WIN32_WINNT_WIN2K        equ   0500h                 ;Windows 2000
  _WIN32_WINNT_WINXP        equ   0501h                 ;Windows Server 2003, Windows XP
  _WIN32_WINNT_WS03         equ   0502h                 ;Windows Server 2003 with SP1, Windows XP with SP2
  _WIN32_WINNT_WIN6         equ   0600h                 ;Windows Vista
  _WIN32_WINNT_VISTA        equ   0600h                 ;Windows Vista
  _WIN32_WINNT_WS08         equ   0600h                 ;Windows Server 2008
  _WIN32_WINNT_LONGHORN     equ   0600h                 ;Windows Vista
  _WIN32_WINNT_WIN7         equ   0601h                 ;Windows 7
  _WIN32_WINNT_WIN8         equ   0602h                 ;Windows 8
  _WIN32_WINNT_WINBLUE      equ   0603h                 ;Windows 8.1
  _WIN32_WINNT_WINTHRESHOLD equ   0A00h                 ;Windows 10
  _WIN32_WINNT_WIN10        equ   0A00h                 ;Windows 10

  _WIN32_IE_IE100           equ   0A00h                 ;Internet Explorer 10.0
  _WIN32_IE_IE90            equ   0900h                 ;Internet Explorer 9.0
  _WIN32_IE_IE80            equ   0800h                 ;Internet Explorer 8.0
  _WIN32_IE_IE70            equ   0700h                 ;Internet Explorer 7.0
  _WIN32_IE_IE60SP2         equ   0603h                 ;Internet Explorer 6.0 SP2
  _WIN32_IE_IE60SP1         equ   0601h                 ;Internet Explorer 6.0 SP1
  _WIN32_IE_IE60            equ   0600h                 ;Internet Explorer 6.0
  _WIN32_IE_IE55            equ   0550h                 ;Internet Explorer 5.5
  _WIN32_IE_IE501           equ   0501h                 ;Internet Explorer 5.01
  _WIN32_IE_IE50            equ   0500h                 ;Internet Explorer 5.0, 5.0a, 5.0b

  ;WIN32_LEAN_AND_MEAN       equ   1
  WINVER                    equ   _WIN32_WINNT_WIN10
  _WIN32_WINNT              equ   _WIN32_WINNT_WIN10

  _WIN32_IE                 equ   _WIN32_IE_IE100
  _M_HYBRID                 equ   0
  _WIN32_FUSION             equ   100h                  ;This causes activation context structs and APIs to be included.
  _INTEGRAL_MAX_BITS        equ   64                    ;Defined as the integer literal value 64, the maximum size (in bits) for a non-vector integral type. This macro is always defined.
  _WINSOCK_DEPRECATED_NO_WARNINGS equ <>

  ISOLATION_AWARE_ENABLED   equ   0
  OEMRESOURCE               equ   1                     ;Various resource system IDC_... , used by CommCtrl.inc

  NTDDI_WIN2K               equ   05000000h
  NTDDI_WIN2KSP1            equ   05000100h
  NTDDI_WIN2KSP2            equ   05000200h
  NTDDI_WIN2KSP3            equ   05000300h
  NTDDI_WIN2KSP4            equ   05000400h

  NTDDI_WINXP               equ   05010000h
  NTDDI_WINXPSP1            equ   05010100h
  NTDDI_WINXPSP2            equ   05010200h
  NTDDI_WINXPSP3            equ   05010300h
  NTDDI_WINXPSP4            equ   05010400h

  NTDDI_WS03                equ   05020000h
  NTDDI_WS03SP1             equ   05020100h
  NTDDI_WS03SP2             equ   05020200h
  NTDDI_WS03SP3             equ   05020300h
  NTDDI_WS03SP4             equ   05020400h

  NTDDI_WIN6                equ   06000000h
  NTDDI_WIN6SP1             equ   06000100h
  NTDDI_WIN6SP2             equ   06000200h
  NTDDI_WIN6SP3             equ   06000300h
  NTDDI_WIN6SP4             equ   06000400h

  NTDDI_VISTA               equ   DDI_WIN6
  NTDDI_VISTASP1            equ   DDI_WIN6SP1
  NTDDI_VISTASP2            equ   DDI_WIN6SP2
  NTDDI_VISTASP3            equ   DDI_WIN6SP3
  NTDDI_VISTASP4            equ   DDI_WIN6SP4

  NTDDI_WIN7                equ   06010000h
  NTDDI_WIN7SP1             equ   06010100h

  NTDDI_WS08                equ   DDI_WIN6SP1
  NTDDI_WS08SP2             equ   DDI_WIN6SP2
  NTDDI_WS08SP3             equ   DDI_WIN6SP3
  NTDDI_WS08SP4             equ   DDI_WIN6SP4

  NTDDI_LONGHORN            equ   NTDDI_VISTA

  _NT_TARGET_VERSION_WIN10_RS4 equ <_WIN32_WINNT_WIN10> ;Compared with _WIN32_WINNT, missing

  _WIN32_WINNT_WIN10_TH1    equ   0A000000h             ;Threshold 1, Windows 10 version 1507
  _WIN32_WINNT_WIN10_TH2    equ   0A000001h             ;Threshold 2, Windows 10 version 1511 "November Update"
  _WIN32_WINNT_WIN10_RS1    equ   0A000002h             ;Redstone 1,  Windows 10 version 1607 "Anniversary Update"
  _WIN32_WINNT_WIN10_RS2    equ   0A000003h             ;Redstone 2,  Windows 10 version 1703 "Creators Update"
  _WIN32_WINNT_WIN10_RS3    equ   0A000004h             ;Redstone 3,  Windows 10 version 1709 "Fall Creators Update"
  _WIN32_WINNT_WIN10_RS4    equ   0A000005h             ;Redstone 4,  Windows 10 version 1803 "April 2018 Update"
  _WIN32_WINNT_WIN10_RS5    equ   0A000006h             ;Redstone 5,  Windows 10 version 1809 "October 2018 Update"
  _WIN32_WINNT_WIN10_19H2   equ   0A000007h             ;19H2,        Windows 10 version 1909 (like 19H1)
  _WIN32_WINNT_WIN10_FE     equ   0A00000Ah             ;Iron,        Windows Server 2022
  _WIN32_WINNT_WIN10_NI     equ   0A00000Ch             ;Nickel,      Windows 11 version 22H2

  NTDDI_WIN10_RS1           equ   _WIN32_WINNT_WIN10_RS1
  NTDDI_WIN10_RS2           equ   _WIN32_WINNT_WIN10_RS2
  NTDDI_WIN10_RS3           equ   _WIN32_WINNT_WIN10_RS3
  NTDDI_WIN10_RS4           equ   _WIN32_WINNT_WIN10_RS4
  NTDDI_WIN10_RS5           equ   _WIN32_WINNT_WIN10_RS5
  NTDDI_VERSION             equ   NTDDI_WIN10_RS5

  ;Used by the headers of the SDK 10.0.26100.0, but not defined there => 0, like the C preprocessor
  NTDDI_WIN11_SV3           equ   0
  NTDDI_WIN11_SV4           equ   0
  NTDDI_WIN11_DT            equ   0A000011h             ;Same value as in the SDK 10.0.28000.0

  _MSC_VER                  equ   1900                  ;Major & minor number of C compiler's version number
  _MSC_FULL_VER             equ   190024210
  __STDC__                  equ   0                     ;1 only when compiled as std C, otherwise 0.
  _FORCENAMELESSUNION       equ   -1                    ;required for VARIANT definition

  WINAPI_PARTITION_PHONE_RESTRICTED   equ   -1          ;Missing

  ;Some basic type definitions
  POINTER               typedef     ptr
  HANDLE                typedef     ptr


  ;Required for some forward definitions in WinNT.inc
  _TP_CALLBACK_INSTANCE typedef     POINTER
  _TP_POOL              typedef     DWORD
  _TP_WORK              typedef     DWORD
  _TP_CLEANUP_GROUP     typedef     DWORD
  _TP_TIMER             typedef     DWORD
  _TP_WAIT              typedef     DWORD
  _TP_IO                typedef     DWORD


  ifndef Defined
    Defined macro x
      ifdef x
        exitm <-1>                                      ;-1 to be able to use the 'NOT' operator.
      else                                              ;Not(-1) = 0 (FALSE)
        exitm <0>
      endif
    endm
  endif

  ;Used by h2inc+ in translated "#if" expressions: C evaluates an undefined identifier as 0 and
  ;doesn't evaluate the rest of an "&&"/"||" once the result is known. MASM evaluates the whole
  ;expression and fails on undefined symbols, e.g. "if Defined(X) and X gt 5".
  ifndef DefinedValue
    DefinedValue macro x
      ifdef x
        exitm <x>
      else
        exitm <0>
      endif
    endm
  endif

  ;C99 boolean type
  _Bool                 typedef     BYTE

  ;Assembler versions of macros and types that h2inc+ doesn't translate.
  ;They are listed in the h2inc+ list "Skip Defines" (h2inc+.ini / H2I_KnwSkipDefs.lst).
  ;See also the notes 1 to 4 at the top of this file.
  DEFINE_GUID macro GUID_Name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8
    ifdef INITGUID
      GUID_Name GUID {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}
    else
      externdef GUID_Name:GUID
      s&GUID_Name textequ <{l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}>
    endif
  endm

  DEFINE_OLEGUID macro GUID_Name, l, w1, w2
    DEFINE_GUID GUID_Name, l, w1, w2, 0C0h, 0, 0, 0, 0, 0, 0, 46h
  endm

  DECLARE_HANDLE macro name_
    name_ typedef HANDLE
  endm

  STDMETHOD macro Mthd, Args:vararg
  endm
  STDMETHOD_ macro type_, Mthd, Args:vararg
  endm
  STDMETHODV macro Mthd, Args:vararg
  endm
  STDMETHODV_ macro type_, Mthd, Args:vararg
  endm

  REFGUID               typedef     ptr GUID
  REFIID                typedef     ptr GUID
  REFCLSID              typedef     ptr GUID
  REFFMTID              typedef     ptr GUID

  ifndef @Align                                         ;Structure alignment: "Name struct @Align"
    @Align equ <>                                       ;Empty = default (-Zp switch)
  endif

  ;Structure packing. h2inc+ writes @PackPush, @PackPop and @PackSet for "#pragma pack",
  ;pshpackN.h and poppack.h. They control the value of @Align.
  ifndef @PackLevel
    @PackLevel = 0                                      ;Number of saved values
    @PackValue = 0                                      ;Current value, 0 = default

    @PackApply macro
      if @PackValue eq 0
        @Align equ <>
      else
        @Align textequ %@PackValue
      endif
    endm

    @PackSet macro Value                                ;#pragma pack([n])
      ifb <Value>
        @PackValue = 0
      else
        @PackValue = Value
      endif
      @PackApply
    endm

    @PackPush macro Value                               ;#pragma pack(push[, n])
      @CatStr(<@PackSave>, %@PackLevel) = @PackValue
      @PackLevel = @PackLevel + 1
      ifnb <Value>
        @PackValue = Value
      endif
      @PackApply
    endm

    @PackPop macro                                      ;#pragma pack(pop)
      if @PackLevel gt 0
        @PackLevel = @PackLevel - 1
        @PackValue = @CatStr(<@PackSave>, %@PackLevel)
      endif
      @PackApply
    endm
  endif

  ifndef _WIN64                                         ;"type(near)" returns in 16-bit 0FF02h,
    if type(near) eq 0ff08h   ;64-bit enabled?          ; in 32-bit 0FF04h and in 64-bit 0FF08h.
      _WIN64 equ 1
    endif
  endif

  ifdef _WIN64
    XWORD               typedef   QWORD
    SXWORD              typedef   SQWORD
    size_t              typedef   QWORD
    __w64               typedef   QWORD
    _M_X64              equ   1
    _M_AMD64            equ   1
    _AMD64_             equ   1
    _WIN32              equ   1
  else
    XWORD               typedef   DWORD
    SXWORD              typedef   SDWORD
    size_t              typedef   DWORD
    __w64               typedef   DWORD
    _M_IX86             equ   1
    _X86_               equ   1
    _WIN32              equ   1
  endif

  if not Defined(_WIN64) and not Defined(_M_IX86)
    _M_IX86 equ 300
  endif

  ifndef _WIN32_WINNT
    ifndef WINVER
      _WIN32_WINNT    equ 400h        ;Windows NT 4.0 - minimum
    else
      _WIN32_WINNT    equ WINVER
    endif
  endif

  ifndef _WIN32_WINDOWS
    ifndef WINVER
      _WIN32_WINDOWS  equ 400h        ;Windows NT 4.0 - minimum
    else
      _WIN32_WINDOWS  equ WINVER
    endif
  endif


  ;Macro to define a prototype that is declared several times, e.g. in different files. ML treats a
  ;symbol with 2 declarations as used, and the linker fails if it is not available.
  ifdef __UASM__
    @ProtoOnce macro ProcName:req, Params
      ifndef ??PROTO_&ProcName
        ??PROTO_&ProcName equ 1
        ProcName proto Params
      endif
    endm
  else
    @ProtoOnce macro ProcName:req, Params
      local RealName
      ifndef ??PROTO_&ProcName
        ??PROTO_&ProcName equ 1
        ;;_InterlockedXxx are compiler intrinsics, they can't be linked
        %RealName equ <ProcName>
        ??Pos instr 1, RealName, <_Interlocked>
        if ??Pos ne 1
          ProcName proto Params
        endif
      endif
    endm
  endif

  ;Macro to define a prototype, either using an indirect call or an IAT thunk
  ;Link: https://msdn.microsoft.com/en-us/library/56h2zst2.aspx
  ;      https://msdn.microsoft.com/en-us/library/zxk0tw93.aspx
  ;      https://msdn.microsoft.com/en-us/library/zkwh89ks.aspx
  ;Note: in Windows x64, the only calling Convention is 'fastcall' or its extension 'vectorcall',
  ;      whereas in x86, we can find 'c', 'pascal', 'stdcall', 'thiscall', etc.

  ifdef _WIN64
    WIN_STD_CALL_CONV equ <fastcall>
    @DefProto macro ApiQual, ProcName, CallConv, NameSuffix, Params, DecorSuffix
      ifdif <CallConv>, <vectorcall>
        ??CallConv equ <fastcall>
      else
        ??CallConv equ <&CallConv>
      endif

      %ifidn <ApiQual>, <DllImport>                     ;;Call [IAT], a bit faster
        ifndef TYPE_&ProcName                           ;;ML: 2 declarations = used symbol
          TYPE_&ProcName typedef proto ??CallConv Params
          externdef __imp_&ProcName: ptr TYPE_&ProcName
        endif
        ProcName&NameSuffix equ <__imp_&ProcName>
      else
        ProcName&NameSuffix proto ??CallConv Params     ;;Call thunk (jmp [IAT])
      endif
    endm

  else
    WIN_STD_CALL_CONV equ <stdcall>
    @DefProto macro ApiQual, ProcName, CallConv, NameSuffix, Params, DecorSuffix

      %ifidn <ApiQual>, <DllImport>                     ;;Call [IAT], a bit faster
        ifndef TYPE_&ProcName                           ;;ML: 2 declarations = used symbol
          TYPE_&ProcName typedef proto CallConv Params
          ifnb <DecorSuffix>
            externdef CallConv _imp__&ProcName&@&DecorSuffix: ptr TYPE_&ProcName
          else
            externdef c _imp__&ProcName: ptr TYPE_&ProcName
          endif
        endif
        ifnb <DecorSuffix>
          ProcName&NameSuffix equ <_imp__&ProcName&@&DecorSuffix>
        else
          ProcName&NameSuffix equ <_imp__&ProcName>
        endif
      else
        ProcName&NameSuffix proto CallConv Params       ;;Call thunk (jmp [IAT])
      endif
    endm
  endif


  ;ifdef COBJMACROS
  ; --------------------------------------------------------------------------------------------------
  ; vf() is used to call a virtual method.
  ; it is intended to be used internally. MIDL will create C helper
  ; macros to access virtual methods with the following syntax:
  ;   #define Interface_Method() (This)->lpVtbl->Method(This,...)
  ; h2incX will translate this to:
  ;   Interface_Method macro This, ...
  ;   exitm <vf(This, Interface, Method), ...>
  ;   endm
  ; --------------------------------------------------------------------------------------------------
  ; edx/r11 is used, so it cannot be used as a parameter!
  ; and global textequate ??ThisReg is used
  ; --------------------------------------------------------------------------------------------------

  vf macro @This:req, Interface, Func:req
    ifdef _WIN64
      ifidni <@This>, <r11>
        ??ThisReg equ <r10>
      else
        ??ThisReg equ <r11>
      endif
    else
      ifidni <@This>, <edx>
        ??ThisReg equ <ecx>
      else
        ??ThisReg equ <edx>
      endif
    endif
    mov ??ThisReg, @This
    mov ??ThisReg, [??ThisReg].Interface.lpVtbl
    exitm <[??ThisReg].&Interface&Vtbl.&Func&, @This>
  endm


  ; --------------------------------------------------------------------------------------------------
  ; L() macro function to define a WIDE string
  ; examples: L("abc"), L("abc",10,"def")
  ; terminating 0 is *not* appended!
  ; --------------------------------------------------------------------------------------------------

  L macro Params:vararg
    local wStr

    wStr textequ <>
    for Param, <Params>
      ifidn <">, @SubStr(Param, 1, 1)
%       forc Char$, <@SubStr(Param, 2, @SizeStr(Param) - 2)>
          ifnb wStr
            wStr CatStr wStr, <,>
          endif
          wStr CatStr wStr, <'&Char$'>
        endm
      else
        ifnb wStr
          wStr CatStr wStr, <,>
        endif
        wStr CatStr wStr, <Param>
      endif
    endm
    exitm <wStr>
  endm


  ; --------------------------------------------------------------------------------------------------
  ; SNDMSG is mainly used in COMMCTRL.INC and WINDOWSX.INC
  ; --------------------------------------------------------------------------------------------------

  SNDMSG macro hWnd, Message, wParam, lParam
    exitm <SendMessage, hWnd, Message, wParam, lParam>
  endm


  ; --------------------------------------------------------------------------------------------------
  ; COM helper macros
  ; --------------------------------------------------------------------------------------------------

  ; --------------------------------------------------------------------------------------------------
  ; Macro:     STD_METHOD
  ; Purpose:   Define a method in the interface definition.
  ; Arguments: Arg1: Method name.
  ;            Arg2: Method arguments (with or without colons & pSelf (or This) is passed explicitly).

  STD_METHOD macro MtdName:req, Args:vararg
    @CatStr(%??Interface, <_>, <MtdName>, <_Args>) textequ <&Args>
    if TARGET_BITNESS eq 32
      %@CatStr(%??Interface, <_>, MtdName) proto stdcall, Args      ;;First argument is pSelf
      %@CatStr(<TYPE_>, %??Interface, <_>, MtdName) typedef proto stdcall, Args
    else
      %@CatStr(%??Interface, <_>, MtdName) proto fastcall Args     ;;First argument is pSelf
      %@CatStr(<TYPE_>, %??Interface, <_>, MtdName) typedef proto fastcall Args
    endif
    @CatStr(<_>, <MtdName>) POINTER ?                   ;;Make an entry in the interface structure
  endm

  ; --------------------------------------------------------------------------------------------------

  DECLARE_INTERFACE_ macro Params:vararg
  endm
  END_DECLARE_INTERFACE_ macro
  endm

  ; --------------------------------------------------------------------------------------------------

  DECLARE_INTERFACE_IID_ macro IName:req, AName:=<>, sIID
    ifnb <sIID>
      sIID_&IName textequ <sIID>                        ;;Create symbolic IID
    endif

    ??InterfaceName equ <IName>
    ??Interface CatStr <IName>, <Vtbl>

    ??Interface struct
      ifnb <AName>
        AName&Vtbl {}
      endif
  endm

  ; --------------------------------------------------------------------------------------------------

  END_DECLARE_INTERFACE_IID_ macro
    ;; Terminate structure definition
    ??Interface ends
  endm

  ; --------------------------------------------------------------------------------------------------

  DECLARE_INTERFACE macro Params:vararg
  endm
  END_DECLARE_INTERFACE macro
  endm

  ; --------------------------------------------------------------------------------------------------

  DECLARE_INTERFACE_IID macro Params:vararg
  endm
  END_DECLARE_INTERFACE_IID macro
  endm

  ; --------------------------------------------------------------------------------------------------
  ;COM interface declaration, same macros as in Code\Inc\COM\COM.inc. The translated headers use them.

  COM_INTERFACE_BEG macro IfcName:req, AncName:=<>, sIID
    ifnb <sIID>
      sIID_&IfcName textequ <sIID>                        ;;Create symbolic IID
    endif

    ??Interface CatStr <IfcName>, <Vtbl>                  ;;Interface struc is suffixed with "Vtbl"

    ??Interface struct
    ifnb <AncName>
      $$sz1 CatStr <AncName>, <Vtbl>
      %$$sz1 {}                                           ;;Include ancestor methods
    else
      $$sz1 textequ <>
    endif

    ??InterfaceName equ <IfcName>                         ;;Declaration used by other COM macros
    @CatStr(%??Interface, <_Inherit>) textequ $$sz1       ;;Remember the interface ancestor
  endm

  COM_INTERFACE_END macro
    ;;Terminate structure definition
    ??Interface ends
  endm

  COM_MTD_STD macro MtdName:req, Args:vararg
    COM_MTD_DSP MtdName, Args
    @CatStr(<_>, MtdName) POINTER ?                     ;;Make an entry in the structure
  endm

  COM_MTD_DSP macro MtdName:req, Args:vararg
    ;; Accept arguments with and without colon => build from Args a new list called $$ArgList
    ;;Only a few IF levels are used, since the headers are deeply nested (UASM limit = 20)
    $$ArgList textequ <:ptr>
    for $$Arg:req, <Args>
      ifidn @SubStr($$Arg, 1, 1), <:>
        $$ArgList CatStr $$ArgList, <,>, <$$Arg>
      else
        $$ArgList CatStr $$ArgList, <,:>, <$$Arg>
      endif
    endm

    ;; Argument string, required for ICall
    @CatStr(%??Interface, <_>, <MtdName>, <_Args>) catStr $$ArgList

    ;; Prototype the inferface procedure
    if TARGET_BITNESS eq 32
      %@CatStr(%??Interface, <_>, MtdName) proto stdcall, $$ArgList
      %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto stdcall, $$ArgList
    else
      %@CatStr(%??Interface, <_>, MtdName) proto fastcall $$ArgList
      %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto fastcall $$ArgList
    endif
  endm

  COM_MTD_ARGS macro Args:vararg
    $$ArgList textequ <>
    for $$Arg:req, <Args>
      ifidn @SubStr($$Arg, 1, 1), <:>
        %ifb <$$ArgList>
          $$ArgList textequ <$$Arg>
        else
          $$ArgList CatStr $$ArgList, <,>, <$$Arg>
        endif
      else
        %ifb <$$ArgList>
          $$ArgList CatStr <:>, <$$Arg>
        else
          $$ArgList CatStr $$ArgList, <,:>, <$$Arg>
        endif
      endif
    endm
  endm

  COM_MTD_THIS macro MtdName:req, Args:vararg
    if TARGET_BITNESS eq 32
      COM_MTD_ARGS Args
      @CatStr(%??Interface, <_>, <MtdName>, <_ThisCall>) = 1
      @CatStr(%??Interface, <_>, <MtdName>, <_Args>) catStr $$ArgList
      %ifb <$$ArgList>
        %@CatStr(%??Interface, <_>, <MtdName>) proto stdcall
        %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto stdcall
      else
        %@CatStr(%??Interface, <_>, <MtdName>) proto stdcall, $$ArgList
        %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto stdcall, $$ArgList
      endif
      @CatStr(<_>, MtdName) POINTER ?                     ;;Make an entry in the structure
    else
      COM_MTD_STD MtdName, Args
    endif
  endm

  COM_MTD_CDECL macro MtdName:req, Args:vararg
    if TARGET_BITNESS eq 32
      COM_MTD_ARGS Args
      %ifb <$$ArgList>
        %@CatStr(%??Interface, <_>, <MtdName>) proto c, :ptr
        %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto c, :ptr
      else
        %@CatStr(%??Interface, <_>, <MtdName>) proto c, :ptr, $$ArgList
        %@CatStr(<TYPE_>, %??Interface, <_>, <MtdName>) typedef proto c, :ptr, $$ArgList
      endif
      @CatStr(<_>, MtdName) POINTER ?                     ;;Make an entry in the structure
    else
      COM_MTD_STD MtdName, Args
    endif
  endm

endif
