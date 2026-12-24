REM Called by OA_BUILD.cmd after linking: place the bass.dll that matches the bitness of the EXE
if "!TARGET_BITNESS!" == "64" (
  copy /Y Bass\x64\*.dll . >nul
) else (
  copy /Y Bass\x86\*.dll . >nul
)
