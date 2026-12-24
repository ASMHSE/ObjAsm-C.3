REM ================================================================================================
REM Title:    BUILD_PRE.cmd
REM Purpose:  Select the build configuration of the PixelCanvas benchmark (called by OA_BUILD.cmd).
REM           Argument of Make.cmd or environment variable:
REM             - 32 or 64     or  PXC_BENCH_CFG     (default: 64)
REM Notes:    PixelCanvasBench.asm reads this variable. The release code is always measured.
REM ================================================================================================

if not defined PXC_BENCH_CFG set PXC_BENCH_CFG=64
for %%A in (%*) do for %%C in (32 64) do if "%%~A" == "%%C" set PXC_BENCH_CFG=%%C
set TARGET_BITNESS=!PXC_BENCH_CFG!
set TARGET_MODE=RLS
set TARGET_MODE_STR=RELEASE
set TARGET_SUFFIX_STR=_!PXC_BENCH_CFG!
exit /b 0
