@echo off
REM ================================================================================================
REM Title:    RunBenchmark.cmd
REM Purpose:  Build and run the PixelCanvas benchmark in 32 and 64 bit, one after the other.
REM           The results are written to PixelCanvasBench_32.txt and PixelCanvasBench_64.txt.
REM Notes:    Close other programs, they disturb the measurement.
REM ================================================================================================

setlocal
pushd "%~dp0"
for %%C in (32 64) do (
  set PXC_BENCH_CFG=%%C
  call ".\Make.cmd" NOPAUSE > nul < nul
  if exist "PixelCanvasBench_%%C.exe" (start "" /wait "PixelCanvasBench_%%C.exe") else echo %%C bit: not built, see Make.log
)
popd
if not "%1" == "NOPAUSE" pause
endlocal
