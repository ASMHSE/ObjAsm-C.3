;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\sphelper.h
;             Created on (UTC) 01/09/2021 18:15:06
;             Last modified on (UTC) 01/09/2021 18:15:06

ifndef SPHelper_h
  SPHelper_h equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _INC_MALLOC
      ;include malloc.h ;skipped (Header Mapping)
    endif
    ifndef __sapi_h__
      include sapi.inc
    endif
    ifndef __sapiddk_h__
      include sapiddk.inc
    endif
    ifndef SPError_h
      include SPError.inc
    endif
    ifndef _INC_LIMITS
      include limits.inc ;limits.h (Header Mapping)
    endif
    ifndef _INC_MMSYSTEM
      include mmsystem.inc
    endif
    ifndef __comcat_h__
      include comcat.inc
    endif
    ifndef _INC_MMREG
      include mmreg.inc
    endif
    ifndef __ATLBASE_H__
      include atlbase.inc
    endif
    ;include wchar.h ;skipped (Header Mapping)
    ;include tchar.h ;skipped (Header Mapping)
    include strsafe.inc
    include intsafe.inc
    ifndef REG_MUI_STRING_TRUNCATE
      ifndef REG_MUI_STRING_TRUNCATE
      REG_MUI_STRING_TRUNCATE equ 00000001h
      endif
    endif
    sp_countof macro x
      .err <sp_countof: C code, not translated>
      exitm <0>
    endm
    SpIsRunningInAppContainer proto WIN_STD_CALL_CONV :PBOOL
    SpHexFromUlong proto WIN_STD_CALL_CONV :ptr WCHAR, :ULONG
    if Defined(_WIN32_WCE) and (DefinedValue(_WIN32_WCE) lt 600h)
    else
    endif
    SpULongFromHex proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr DWORD
    SpGetTokenFromId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr ISpObjectToken, :BOOL
    SpGetCategoryFromId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr ISpObjectTokenCategory, :BOOL
    SpGetDefaultTokenIdFromCategoryId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr WCHAR
    SpSetDefaultTokenIdForCategoryId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr WCHAR
    SpGetDefaultTokenFromCategoryId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr ISpObjectToken, :BOOL
    SpSetDefaultTokenForCategoryId proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ISpObjectToken
    SpSetCommonTokenData proto WIN_STD_CALL_CONV :ptr ISpObjectToken, :ptr CLSID, :ptr WCHAR, :LANGID, :ptr WCHAR, :ptr ptr ISpDataKey
    @ProtoOnce SpCreateNewToken, <WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr ISpObjectToken>
    SPCoCreateGuid proto WIN_STD_CALL_CONV :ptr GUID
    @ProtoOnce SpCreateNewToken, <WIN_STD_CALL_CONV :ptr WCHAR, :ptr WCHAR, :ptr ptr ISpObjectToken>
    @ProtoOnce SpCreateNewTokenEx, <WIN_STD_CALL_CONV :ptr WCHAR, :ptr WCHAR, :ptr CLSID, :ptr WCHAR, :LANGID, :ptr WCHAR, :ptr ptr ISpObjectToken, :ptr ptr ISpDataKey>
    @ProtoOnce SpCreateNewTokenEx, <WIN_STD_CALL_CONV :ptr WCHAR, :ptr CLSID, :ptr WCHAR, :LANGID, :ptr WCHAR, :ptr ptr ISpObjectToken, :ptr ptr ISpDataKey>
    SpEnumTokens proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr WCHAR, :ptr WCHAR, :ptr ptr IEnumSpObjectTokens
    SpFindBestToken proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr WCHAR, :ptr WCHAR, :ptr ptr ISpObjectToken
    SpCreatePhoneConverter proto WIN_STD_CALL_CONV :LANGID, :ptr WCHAR, :ptr WCHAR, :ptr ptr ISpPhoneConverter
    if _SAPI_VER ge 053h
    endif
    SpGetLanguageFromToken proto WIN_STD_CALL_CONV :ptr ISpObjectToken, :ptr LANGID
    SpGetLanguageFromVoiceToken proto WIN_STD_CALL_CONV :ptr ISpObjectToken, :ptr LANGID
    SpHrFromWin32 proto WIN_STD_CALL_CONV :DWORD
    SpHrFromLastWin32Error proto WIN_STD_CALL_CONV
    SpGetUserDefaultUILanguage proto WIN_STD_CALL_CONV
    SpGetDescription proto WIN_STD_CALL_CONV :ptr ISpObjectToken, :ptr PWSTR, :LANGID
    if _SAPI_VER ge 053h
    else
    endif
    SpSetDescription proto WIN_STD_CALL_CONV :ptr ISpObjectToken, :ptr WCHAR, :LANGID, :BOOL
    SpConvertStreamFormatEnum proto WIN_STD_CALL_CONV :SPSTREAMFORMAT, :ptr GUID, :ptr ptr WAVEFORMATEX
    SpCodePageFromLcid proto WIN_STD_CALL_CONV :LCID
    @ProtoOnce SPBindToFile, <WIN_STD_CALL_CONV :LPCWSTR, :SPFILEMODE, :ptr ptr ISpStream, :ptr GUID, :ptr WAVEFORMATEX, :ULONGLONG>
    @ProtoOnce SPBindToFile, <WIN_STD_CALL_CONV :ptr CHAR, :SPFILEMODE, :ptr ptr ISpStream, :ptr GUID, :ptr WAVEFORMATEX, :ULONGLONG>
    CheckStringSizeBytes proto WIN_STD_CALL_CONV :ptr WCHAR, :size_t, :ptr size_t
    SpClearEvent proto WIN_STD_CALL_CONV :ptr SPEVENT
    SpInitEvent proto WIN_STD_CALL_CONV :ptr SPEVENT
    if _SAPI_VER ge 053h
    endif
    if _SAPI_VER ge 053h
    endif
    CreatePhraseFromWordArray proto WIN_STD_CALL_CONV :ptr ptr WCHAR, :ULONG, :ptr SPDISPLYATTRIBUTES, :ptr ptr ISpPhraseBuilder, :LANGID, :CComPtr, :BOOL
    ifdef SP_SPPHRASESIZE_500
    else
    endif
    CreatePhraseFromText proto WIN_STD_CALL_CONV :ptr WCHAR, :ptr ptr ISpPhraseBuilder, :LANGID, :CComPtr, :BOOL
  endif
endif
