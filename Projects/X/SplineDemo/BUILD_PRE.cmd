REM ================================================================================================
REM Title:    BUILD_PRE.cmd
REM Purpose:  Select the bitness of the demo (called by OA_BUILD.cmd).
REM           Argument of Make.cmd (32 or 64) or environment variable SPL_DEMO_CFG. Default: 64.
REM Notes:    SplineDemo.asm reads the variable.
REM ================================================================================================

if not defined SPL_DEMO_CFG set SPL_DEMO_CFG=64
for %%A in (%*) do for %%C in (32 64) do if "%%~A" == "%%C" set SPL_DEMO_CFG=%%C
set TARGET_BITNESS=!SPL_DEMO_CFG!
set TARGET_SUFFIX_STR=!SPL_DEMO_CFG!
echo.  Selected bitness: !TARGET_BITNESS!
exit /b 0
