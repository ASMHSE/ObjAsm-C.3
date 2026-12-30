if exist %ProjectName%.obj (
  REM Use a separate mspdbsrv instance for each build to prevent LNK1318 RPC errors
  set _MSPDBSRV_ENDPOINT_=OA_!RANDOM!!RANDOM!

  if exist !ProjectName!.res set AuxRes=!ProjectName!.res

  if !TARGET_BIN_FORMAT! == LIB (
    set Extension=lib

    REM --- LibraryCompiler version ---
    set "LibraryCompiler_VER="
    if exist !LibraryCompiler! (
      set "LIB_UNQ=!LibraryCompiler!"
      set "LIB_UNQ=!LIB_UNQ:"=!"
      for /f "delims=" %%L in ('""!LIB_UNQ!" 2^>&1"') do (
        if not defined LibraryCompiler_VER (
          set "LIB_LINE=%%L"
          if "!LIB_LINE!" neq "!LIB_LINE:Version=!" set "LibraryCompiler_VER=!LIB_LINE:*Version =!"
        )
      )
    )

    echo Archiving object modules to !Extension!-file ... ^(LIB !LibraryCompiler_VER!^)
    if not [!LogFile!] == [] (
      echo Archiving object modules to !Extension!-file ... ^(LIB !LibraryCompiler_VER!^)>> !LogFile!
    )

    if [!LogFile!] == [] (
      if exist !LibraryCompiler! (
        !LibraryCompiler! @"%OBJASM_PATH%\Build\Options\OPT_LIB_!TARGET_MODE!_!TARGET_BITNESS!.txt" !ProjectName!.obj !AuxRes! /OUT:!ProjectName!!TARGET_SUFFIX_STR!.!Extension!
        if errorlevel 1 exit /b 1
      ) else (
        echo [93;101mERROR: LibraryCompiler not found[0m
        exit /b 1
      )
    ) else (
      if exist !LibraryCompiler! (
        !LibraryCompiler! @"%OBJASM_PATH%\Build\Options\OPT_LIB_!TARGET_MODE!_!TARGET_BITNESS!.txt" !ProjectName!.obj !AuxRes! /OUT:!ProjectName!!TARGET_SUFFIX_STR!.!Extension!>> !LogFile!
        if errorlevel 1 (echo.>> !LogFile! & exit /b 1)
        echo.>> !LogFile!
      ) else (
        echo ERROR: LibraryCompiler not found>> !LogFile!
        exit /b 1
      )
    )

  ) else (

    REM ------------------------------------------------------------------
    REM EXE / DLL target: link with link.exe
    REM ------------------------------------------------------------------

    REM Select VS linker based on target bitness
    if "!TARGET_BITNESS!" == "64" (
      set ActiveLinker=!Linker64!
    ) else (
      set ActiveLinker=!Linker32!
    )

    REM --- Linker version ---
    set "Linker_VER="
    if exist !ActiveLinker! (
      set "LNK_UNQ=!ActiveLinker!"
      set "LNK_UNQ=!LNK_UNQ:"=!"
      for /f "delims=" %%L in ('""!LNK_UNQ!" 2^>&1"') do (
        if not defined Linker_VER (
          set "LNK_LINE=%%L"
          if "!LNK_LINE!" neq "!LNK_LINE:Version=!" set "Linker_VER=!LNK_LINE:*Version =!"
        )
      )
    )

    set OutFormat=!TARGET_BIN_FORMAT!
    if !TARGET_PLATFORM! == UEFI set OutFormat=EFI
    echo Linking object modules to !OutFormat!-file ... ^(Linker !Linker_VER!^)
    if not [!LogFile!] == [] (
      echo Linking object modules to !OutFormat!-file ... ^(Linker !Linker_VER!^)>> !LogFile!
    )

    if !TARGET_BIN_FORMAT! == DLL set OptDLL=/DLL /DEF:!ProjectName!.def

    set Extension=exe
    if !TARGET_BIN_FORMAT! == DLL set Extension=dll

    if !TARGET_USER_INTERFACE! == GUI (
      set Subsystem=WIN
    ) else (
      set Subsystem=CON
    )

    REM UEFI: the linker creates the EFI image directly. fwimage.exe is not needed.
    if !TARGET_PLATFORM! == UEFI (
      set Subsystem=EFI
      set Extension=efi
      REM A .def file makes the linker create an import library, which it rejects for EFI images (LNK1294).
      if !TARGET_BIN_FORMAT! == DLL set OptDLL=/DLL
    )

    if [!LogFile!] == [] (
      if exist !ActiveLinker! (
        !ActiveLinker! @"%OBJASM_PATH%\Build\Options\OPT_LNK_!Subsystem!_!TARGET_MODE!_!TARGET_BITNESS!.txt" !OptDLL! !ProjectName!.obj !AuxRes! /OUT:!ProjectName!!TARGET_SUFFIX_STR!.!Extension!
        if errorlevel 1 exit /b 1
      ) else (
        echo [93;101mERROR: Linker not found[0m
        exit /b 1
      )
    ) else (
      if exist !ActiveLinker! (
        !ActiveLinker! @"%OBJASM_PATH%\Build\Options\OPT_LNK_!Subsystem!_!TARGET_MODE!_!TARGET_BITNESS!.txt" !OptDLL! !ProjectName!.obj !AuxRes! /OUT:!ProjectName!!TARGET_SUFFIX_STR!.!Extension!>> !LogFile!
        if errorlevel 1 (echo.>> !LogFile! & exit /b 1)
        echo.>> !LogFile!
      ) else (
        echo ERROR: Linker not found>> !LogFile!
        exit /b 1
      )
    )
  )
)
