;Include file created by h2inc+ version C.2.3 on (UTC) 02/01/2027 07:15:01
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\n22\header\10.0.22000.0\um\psapi.h
;             Created on (UTC) 11/09/2021 17:28:12
;             Last modified on (UTC) 11/09/2021 17:28:12

ifndef _PSAPI_H_
  _PSAPI_H_ equ <>
  include winapifamily.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    LIST_MODULES_DEFAULT equ 0h
    LIST_MODULES_32BIT equ 01h
    LIST_MODULES_64BIT equ 02h
    LIST_MODULES_ALL equ (LIST_MODULES_32BIT or LIST_MODULES_64BIT)
    ifndef PSAPI_VERSION
      if (NTDDI_VERSION ge NTDDI_WIN7)
        PSAPI_VERSION equ 2
      else
        ifndef PSAPI_VERSION
        PSAPI_VERSION equ 1
        endif
      endif
    endif
    if (PSAPI_VERSION gt 1)
      EnumProcessModules equ <K32EnumProcessModules>
      EnumProcessModulesEx equ <K32EnumProcessModulesEx>
      InitializeProcessForWsWatch equ <K32InitializeProcessForWsWatch>
      GetWsChanges equ <K32GetWsChanges>
      GetWsChangesEx equ <K32GetWsChangesEx>
      GetMappedFileNameW equ <K32GetMappedFileNameW>
      GetMappedFileNameA equ <K32GetMappedFileNameA>
      EnumDeviceDrivers equ <K32EnumDeviceDrivers>
      GetDeviceDriverBaseNameA equ <K32GetDeviceDriverBaseNameA>
      GetDeviceDriverBaseNameW equ <K32GetDeviceDriverBaseNameW>
      GetDeviceDriverFileNameA equ <K32GetDeviceDriverFileNameA>
      GetDeviceDriverFileNameW equ <K32GetDeviceDriverFileNameW>
      GetPerformanceInfo equ <K32GetPerformanceInfo>
      GetProcessImageFileNameA equ <K32GetProcessImageFileNameA>
      GetProcessImageFileNameW equ <K32GetProcessImageFileNameW>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    ifndef PSAPI_VERSION
      if (NTDDI_VERSION ge NTDDI_WIN7)
        ifndef PSAPI_VERSION
        PSAPI_VERSION equ 2
        endif
      else
        ifndef PSAPI_VERSION
        PSAPI_VERSION equ 1
        endif
      endif
    endif
    if (PSAPI_VERSION gt 1)
      GetModuleBaseNameA equ <K32GetModuleBaseNameA>
      GetModuleBaseNameW equ <K32GetModuleBaseNameW>
      GetModuleFileNameExA equ <K32GetModuleFileNameExA>
      GetModuleFileNameExW equ <K32GetModuleFileNameExW>
      EmptyWorkingSet equ <K32EmptyWorkingSet>
      EnumPageFilesW equ <K32EnumPageFilesW>
      EnumPageFilesA equ <K32EnumPageFilesA>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    ifndef PSAPI_VERSION
      if (NTDDI_VERSION ge NTDDI_WIN7)
        ifndef PSAPI_VERSION
        PSAPI_VERSION equ 2
        endif
      else
        ifndef PSAPI_VERSION
        PSAPI_VERSION equ 1
        endif
      endif
    endif
    if (PSAPI_VERSION gt 1)
      EnumProcesses equ <K32EnumProcesses>
      GetProcessMemoryInfo equ <K32GetProcessMemoryInfo>
      GetModuleInformation equ <K32GetModuleInformation>
      ifndef GetModuleBaseNameA
      GetModuleBaseNameA equ <K32GetModuleBaseNameA>
      endif
      ifndef GetModuleBaseNameW
      GetModuleBaseNameW equ <K32GetModuleBaseNameW>
      endif
      ifndef GetModuleFileNameExA
      GetModuleFileNameExA equ <K32GetModuleFileNameExA>
      endif
      ifndef GetModuleFileNameExW
      GetModuleFileNameExW equ <K32GetModuleFileNameExW>
      endif
      QueryWorkingSet equ <K32QueryWorkingSet>
      QueryWorkingSetEx equ <K32QueryWorkingSetEx>
    endif
    EnumProcesses proto WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :LPDWORD
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    EnumProcessModules proto WIN_STD_CALL_CONV :HANDLE, :ptr HMODULE, :DWORD, :LPDWORD
    EnumProcessModulesEx proto WIN_STD_CALL_CONV :HANDLE, :ptr HMODULE, :DWORD, :LPDWORD, :DWORD
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    GetModuleBaseNameA proto WIN_STD_CALL_CONV :HANDLE, :HMODULE, :LPSTR, :DWORD
    GetModuleBaseNameW proto WIN_STD_CALL_CONV :HANDLE, :HMODULE, :LPWSTR, :DWORD
    ifdef UNICODE
      GetModuleBaseName equ <GetModuleBaseNameW>
    else
      ifndef GetModuleBaseName
      GetModuleBaseName equ <GetModuleBaseNameA>
      endif
    endif
    GetModuleFileNameExA proto WIN_STD_CALL_CONV :HANDLE, :HMODULE, :LPSTR, :DWORD
    GetModuleFileNameExW proto WIN_STD_CALL_CONV :HANDLE, :HMODULE, :LPWSTR, :DWORD
    ifdef UNICODE
      GetModuleFileNameEx equ <GetModuleFileNameExW>
    else
      ifndef GetModuleFileNameEx
      GetModuleFileNameEx equ <GetModuleFileNameExA>
      endif
    endif
    MODULEINFO struct
      lpBaseOfDll LPVOID ?
      SizeOfImage DWORD ?
      EntryPoint LPVOID ?
    MODULEINFO ends
    _MODULEINFO typedef MODULEINFO
    LPMODULEINFO typedef ptr MODULEINFO
    GetModuleInformation proto WIN_STD_CALL_CONV :HANDLE, :HMODULE, :LPMODULEINFO, :DWORD
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    EmptyWorkingSet proto WIN_STD_CALL_CONV :HANDLE
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    InitializeProcessForWsWatch proto WIN_STD_CALL_CONV :HANDLE
    PSAPI_WS_WATCH_INFORMATION struct
      FaultingPc LPVOID ?
      FaultingVa LPVOID ?
    PSAPI_WS_WATCH_INFORMATION ends
    _PSAPI_WS_WATCH_INFORMATION typedef PSAPI_WS_WATCH_INFORMATION
    PPSAPI_WS_WATCH_INFORMATION typedef ptr PSAPI_WS_WATCH_INFORMATION
    PSAPI_WS_WATCH_INFORMATION_EX struct
      BasicInfo PSAPI_WS_WATCH_INFORMATION <>
      FaultingThreadId ULONG_PTR ?
      Flags ULONG_PTR ?
    PSAPI_WS_WATCH_INFORMATION_EX ends
    _PSAPI_WS_WATCH_INFORMATION_EX typedef PSAPI_WS_WATCH_INFORMATION_EX
    PPSAPI_WS_WATCH_INFORMATION_EX typedef ptr PSAPI_WS_WATCH_INFORMATION_EX
    GetWsChanges proto WIN_STD_CALL_CONV :HANDLE, :PPSAPI_WS_WATCH_INFORMATION, :DWORD
    GetWsChangesEx proto WIN_STD_CALL_CONV :HANDLE, :PPSAPI_WS_WATCH_INFORMATION_EX, :PDWORD
    GetMappedFileNameW proto WIN_STD_CALL_CONV :HANDLE, :LPVOID, :LPWSTR, :DWORD
    GetMappedFileNameA proto WIN_STD_CALL_CONV :HANDLE, :LPVOID, :LPSTR, :DWORD
    ifdef UNICODE
      GetMappedFileName equ <GetMappedFileNameW>
    else
      ifndef GetMappedFileName
      GetMappedFileName equ <GetMappedFileNameA>
      endif
    endif
    EnumDeviceDrivers proto WIN_STD_CALL_CONV :ptr LPVOID, :DWORD, :LPDWORD
    GetDeviceDriverBaseNameA proto WIN_STD_CALL_CONV :LPVOID, :LPSTR, :DWORD
    GetDeviceDriverBaseNameW proto WIN_STD_CALL_CONV :LPVOID, :LPWSTR, :DWORD
    ifdef UNICODE
      GetDeviceDriverBaseName equ <GetDeviceDriverBaseNameW>
    else
      ifndef GetDeviceDriverBaseName
      GetDeviceDriverBaseName equ <GetDeviceDriverBaseNameA>
      endif
    endif
    GetDeviceDriverFileNameA proto WIN_STD_CALL_CONV :LPVOID, :LPSTR, :DWORD
    GetDeviceDriverFileNameW proto WIN_STD_CALL_CONV :LPVOID, :LPWSTR, :DWORD
    ifdef UNICODE
      GetDeviceDriverFileName equ <GetDeviceDriverFileNameW>
    else
      ifndef GetDeviceDriverFileName
      GetDeviceDriverFileName equ <GetDeviceDriverFileNameA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    PSAPI_WORKING_SET_BLOCK union
      Flags ULONG_PTR ?
      struct
        if Defined(_WIN64)
          ifdef __UASM__
          ANONYMOUS_REC49 record ANONYMOUS_REC49_VirtualPage:52, \
ANONYMOUS_REC49_Reserved:3, \
ANONYMOUS_REC49_Shared:1, \
ANONYMOUS_REC49_ShareCount:3, \
ANONYMOUS_REC49_Protection:5
          ANONYMOUS_REC49 <>
          else
          QWORD ?
          endif
        else
          ANONYMOUS_REC50 record ANONYMOUS_REC50_VirtualPage:20, ANONYMOUS_REC50_Reserved:3, ANONYMOUS_REC50_Shared:1, ANONYMOUS_REC50_ShareCount:3, ANONYMOUS_REC50_Protection:5
          ifdef __UASM__
          ANONYMOUS_REC50 <>
          else
          DWORD ?
          endif
        endif
      ends
    PSAPI_WORKING_SET_BLOCK ends
    _PSAPI_WORKING_SET_BLOCK typedef PSAPI_WORKING_SET_BLOCK
    PPSAPI_WORKING_SET_BLOCK typedef ptr PSAPI_WORKING_SET_BLOCK
    PSAPI_WORKING_SET_INFORMATION struct
      NumberOfEntries ULONG_PTR ?
      WorkingSetInfo PSAPI_WORKING_SET_BLOCK 1 dup (<>)
    PSAPI_WORKING_SET_INFORMATION ends
    _PSAPI_WORKING_SET_INFORMATION typedef PSAPI_WORKING_SET_INFORMATION
    PPSAPI_WORKING_SET_INFORMATION typedef ptr PSAPI_WORKING_SET_INFORMATION
    PSAPI_WORKING_SET_EX_BLOCK union
      Flags ULONG_PTR ?
      union
        struct
          if Defined(_WIN64)
            ifdef __UASM__
            ANONYMOUS_REC51 record ANONYMOUS_REC51_ReservedUlong:32, \
ANONYMOUS_REC51_Bad:1, \
ANONYMOUS_REC51_Reserved:7, \
ANONYMOUS_REC51_LargePage:1, \
ANONYMOUS_REC51_Locked:1, \
ANONYMOUS_REC51_Node:6, \
ANONYMOUS_REC51_Shared:1, \
ANONYMOUS_REC51_Win32Protection:11, \
ANONYMOUS_REC51_ShareCount:3, \
ANONYMOUS_REC51_Valid:1
            ANONYMOUS_REC51 <>
            else
            QWORD ?
            endif
          else
            ANONYMOUS_REC52 record ANONYMOUS_REC52_Bad:1, ANONYMOUS_REC52_Reserved:7, ANONYMOUS_REC52_LargePage:1, ANONYMOUS_REC52_Locked:1, ANONYMOUS_REC52_Node:6, ANONYMOUS_REC52_Shared:1, ANONYMOUS_REC52_Win32Protection:11, ANONYMOUS_REC52_ShareCount:3, ANONYMOUS_REC52_Valid:1
            ifdef __UASM__
            ANONYMOUS_REC52 <>
            else
            DWORD ?
            endif
          endif
        ends
        struct Invalid
          if Defined(_WIN64)
            ifdef __UASM__
            PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC record PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_ReservedUlong:32, \
PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Bad:1, \
PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Reserved1:15, \
PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Shared:1, \
PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Reserved0:14, \
PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Valid:1
            Invalid_BITS PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC <>
            else
            Invalid_BITS QWORD ?
            endif
          else
            PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC record PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Bad:1, PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Reserved1:15, PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Shared:1, PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Reserved0:14, PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC_Valid:1
            ifdef __UASM__
            Invalid_BITS PSAPI_WORKING_SET_EX_BLOCK_Invalid_REC <>
            else
            Invalid_BITS DWORD ?
            endif
          endif
        ends
      ends
    PSAPI_WORKING_SET_EX_BLOCK ends
    _PSAPI_WORKING_SET_EX_BLOCK typedef PSAPI_WORKING_SET_EX_BLOCK
    PPSAPI_WORKING_SET_EX_BLOCK typedef ptr PSAPI_WORKING_SET_EX_BLOCK
    PSAPI_WORKING_SET_EX_INFORMATION struct
      VirtualAddress PVOID ?
      VirtualAttributes PSAPI_WORKING_SET_EX_BLOCK <>
    PSAPI_WORKING_SET_EX_INFORMATION ends
    _PSAPI_WORKING_SET_EX_INFORMATION typedef PSAPI_WORKING_SET_EX_INFORMATION
    PPSAPI_WORKING_SET_EX_INFORMATION typedef ptr PSAPI_WORKING_SET_EX_INFORMATION
    ;[...]
    QueryWorkingSet proto WIN_STD_CALL_CONV :HANDLE, :PVOID, :DWORD
    QueryWorkingSetEx proto WIN_STD_CALL_CONV :HANDLE, :PVOID, :DWORD
    PROCESS_MEMORY_COUNTERS struct
      cb DWORD ?
      PageFaultCount DWORD ?
      PeakWorkingSetSize SIZE_T ?
      WorkingSetSize SIZE_T ?
      QuotaPeakPagedPoolUsage SIZE_T ?
      QuotaPagedPoolUsage SIZE_T ?
      QuotaPeakNonPagedPoolUsage SIZE_T ?
      QuotaNonPagedPoolUsage SIZE_T ?
      PagefileUsage SIZE_T ?
      PeakPagefileUsage SIZE_T ?
    PROCESS_MEMORY_COUNTERS ends
    _PROCESS_MEMORY_COUNTERS typedef PROCESS_MEMORY_COUNTERS
    PPROCESS_MEMORY_COUNTERS typedef ptr PROCESS_MEMORY_COUNTERS
    if (_WIN32_WINNT ge 0501h)
      PROCESS_MEMORY_COUNTERS_EX struct
        cb DWORD ?
        PageFaultCount DWORD ?
        PeakWorkingSetSize SIZE_T ?
        WorkingSetSize SIZE_T ?
        QuotaPeakPagedPoolUsage SIZE_T ?
        QuotaPagedPoolUsage SIZE_T ?
        QuotaPeakNonPagedPoolUsage SIZE_T ?
        QuotaNonPagedPoolUsage SIZE_T ?
        PagefileUsage SIZE_T ?
        PeakPagefileUsage SIZE_T ?
        PrivateUsage SIZE_T ?
      PROCESS_MEMORY_COUNTERS_EX ends
      _PROCESS_MEMORY_COUNTERS_EX typedef PROCESS_MEMORY_COUNTERS_EX
      PPROCESS_MEMORY_COUNTERS_EX typedef ptr PROCESS_MEMORY_COUNTERS_EX
    endif
    GetProcessMemoryInfo proto WIN_STD_CALL_CONV :HANDLE, :PPROCESS_MEMORY_COUNTERS, :DWORD
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    PERFORMANCE_INFORMATION struct
      cb DWORD ?
      CommitTotal SIZE_T ?
      CommitLimit SIZE_T ?
      CommitPeak SIZE_T ?
      PhysicalTotal SIZE_T ?
      PhysicalAvailable SIZE_T ?
      SystemCache SIZE_T ?
      KernelTotal SIZE_T ?
      KernelPaged SIZE_T ?
      KernelNonpaged SIZE_T ?
      PageSize SIZE_T ?
      HandleCount DWORD ?
      ProcessCount DWORD ?
      ThreadCount DWORD ?
    PERFORMANCE_INFORMATION ends
    _PERFORMANCE_INFORMATION typedef PERFORMANCE_INFORMATION
    PPERFORMANCE_INFORMATION typedef ptr PERFORMANCE_INFORMATION
    PERFORMACE_INFORMATION typedef PERFORMANCE_INFORMATION
    PPERFORMACE_INFORMATION typedef ptr PERFORMANCE_INFORMATION
    GetPerformanceInfo proto WIN_STD_CALL_CONV :PPERFORMANCE_INFORMATION, :DWORD
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    ENUM_PAGE_FILE_INFORMATION struct
      cb DWORD ?
      Reserved DWORD ?
      TotalSize SIZE_T ?
      TotalInUse SIZE_T ?
      PeakUsage SIZE_T ?
    ENUM_PAGE_FILE_INFORMATION ends
    _ENUM_PAGE_FILE_INFORMATION typedef ENUM_PAGE_FILE_INFORMATION
    PENUM_PAGE_FILE_INFORMATION typedef ptr ENUM_PAGE_FILE_INFORMATION
    TYPE_PENUM_PAGE_FILE_CALLBACKW typedef proto WIN_STD_CALL_CONV :LPVOID, :PENUM_PAGE_FILE_INFORMATION, :LPCWSTR
    PENUM_PAGE_FILE_CALLBACKW typedef ptr TYPE_PENUM_PAGE_FILE_CALLBACKW

    TYPE_PENUM_PAGE_FILE_CALLBACKA typedef proto WIN_STD_CALL_CONV :LPVOID, :PENUM_PAGE_FILE_INFORMATION, :LPCSTR
    PENUM_PAGE_FILE_CALLBACKA typedef ptr TYPE_PENUM_PAGE_FILE_CALLBACKA

    EnumPageFilesW proto WIN_STD_CALL_CONV :PENUM_PAGE_FILE_CALLBACKW, :LPVOID
    EnumPageFilesA proto WIN_STD_CALL_CONV :PENUM_PAGE_FILE_CALLBACKA, :LPVOID
    ifdef UNICODE
      PENUM_PAGE_FILE_CALLBACK equ <PENUM_PAGE_FILE_CALLBACKW>
      EnumPageFiles equ <EnumPageFilesW>
    else
      ifndef PENUM_PAGE_FILE_CALLBACK
      PENUM_PAGE_FILE_CALLBACK equ <PENUM_PAGE_FILE_CALLBACKA>
      endif
      ifndef EnumPageFiles
      EnumPageFiles equ <EnumPageFilesA>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    GetProcessImageFileNameA proto WIN_STD_CALL_CONV :HANDLE, :LPSTR, :DWORD
    GetProcessImageFileNameW proto WIN_STD_CALL_CONV :HANDLE, :LPWSTR, :DWORD
    ifdef UNICODE
      GetProcessImageFileName equ <GetProcessImageFileNameW>
    else
      ifndef GetProcessImageFileName
      GetProcessImageFileName equ <GetProcessImageFileNameA>
      endif
    endif
  endif
  ;[...]
endif
