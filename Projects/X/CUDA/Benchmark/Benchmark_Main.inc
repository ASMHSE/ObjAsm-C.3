; ==================================================================================================
; Title:      Benchmark_Main.inc
; Author:     G. Friedrich
; Version:    See Benchmark.asm
; Purpose:    ObjAsm CUDA benchmark demo.
; Notes:      - The CPU code runs on one core and uses SSE (4 floats per instruction).
;             - The GPU times are measured with CUDA events. "With copies" adds the time to copy
;               the input to the GPU and the result back (pageable host memory).
;             - Every kernel is launched once before it is timed.
; ==================================================================================================


VEC_COUNT       equ   16*1024*1024                      ;Floats of SAXPY and the sum
MAT_SIZE        equ   1024                              ;Matrix side, multiple of 16
SUM_BLOCKS      equ   512                               ;Blocks of the sum kernel (256 threads)
WM_RUN_BENCH    equ   WM_APP + 1

.const
align 16
AbsMask         DWORD   4 dup(7FFFFFFFh)                ;Clears the sign of 4 floats

.data?
cSpeedText      CHR     64 dup(?)

.data
dRandSeed       DWORD   12345
qCpuFreq        QWORD   0
qCpuStart       QWORD   0

; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    Dialog application that runs the benchmark and shows the report.

Object Application,, DlgApp
  RedefineMethod    Done
  RedefineMethod    Init
  VirtualMethod     RunBench
  VirtualMethod     Show

  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnRunBench,     WM_RUN_BENCH

  Embed   Cuda,     CudaContext

  DefineVariable    hFuncSaxpy,     CUfunction, 0
  DefineVariable    hFuncSum,       CUfunction, 0
  DefineVariable    hFuncGemm,      CUfunction, 0
ObjectEnd


.code
; ==================================================================================================
;    CPU code
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuTimerStart
; Purpose:    Start a CPU time measurement.
; Arguments:  None.
; Return:     Nothing.

CpuTimerStart proc
  invoke QueryPerformanceCounter, offset qCpuStart
  ret
CpuTimerStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuTimerStop
; Purpose:    Return the time since CpuTimerStart.
; Arguments:  Arg1: -> REAL8 that receives the time in ms.
; Return:     Nothing.

CpuTimerStop proc pr8Ms:ptr REAL8
  local qNow:QWORD

  invoke QueryPerformanceCounter, addr qNow
  fild qNow
  fild qCpuStart
  fsubp st(1), st(0)
  fmul $CReal8(1000.0)
  fild qCpuFreq
  fdivp st(1), st(0)
  mov xax, pr8Ms
  fstp REAL8 ptr [xax]
  ret
CpuTimerStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuName
; Purpose:    Read the processor brand string.
; Arguments:  Arg1: -> ANSI buffer of at least 49 CHRAs.
; Return:     xax -> First non blank character.

CpuName proc uses xbx xdi xsi pBuffer:POINTER
  mov xdi, pBuffer
  mov BYTE ptr [xdi], 0
  mov eax, 80000000h
  cpuid
  .if eax >= 80000004h
    mov esi, 80000002h
    .repeat
      mov eax, esi
      cpuid
      mov [xdi], eax
      mov [xdi + 4], ebx
      mov [xdi + 8], ecx
      mov [xdi + 12], edx
      add xdi, 16
      inc esi
    .until esi > 80000004h
    mov BYTE ptr [xdi], 0
  .endif
  mov xax, pBuffer
  .while BYTE ptr [xax] == ' '
    inc xax
  .endw
  ret
CpuName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FillRandom
; Purpose:    Fill an array with pseudo random floats in [1 - Sub, 2 - Sub).
; Arguments:  Arg1: -> Array.
;             Arg2: Number of floats.
;             Arg3: Value subtracted from a number in [1, 2).
; Return:     Nothing.

FillRandom proc uses xbx xdi pDst:POINTER, dCount:DWORD, r4Sub:REAL4
  mov xdi, pDst
  mov ebx, dRandSeed
  xor ecx, ecx
  .repeat
    imul ebx, ebx, 1664525                              ;Linear congruential generator
    add ebx, 1013904223
    mov eax, ebx
    shr eax, 9                                          ;23 random mantissa bits
    or eax, 3F800000h                                   ;Exponent of 1.0 => [1, 2)
    movd xmm0, eax
    subss xmm0, r4Sub
    movss REAL4 ptr [xdi + sizeof(REAL4)*xcx], xmm0
    inc ecx
  .until ecx >= dCount
  mov dRandSeed, ebx
  ret
FillRandom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuSaxpy
; Purpose:    y = a * x + y with SSE.
; Arguments:  Arg1: -> x.
;             Arg2: -> y.
;             Arg3: Number of floats (multiple of 8).
;             Arg4: a.
; Return:     Nothing.

CpuSaxpy proc pX:POINTER, pY:POINTER, dCount:DWORD, r4A:REAL4
  mov xax, pX
  mov xdx, pY
  movss xmm0, r4A
  shufps xmm0, xmm0, 0
  mov ecx, dCount
  shr ecx, 3
  .repeat
    movups xmm1, [xax]
    movups xmm2, [xax + 16]
    mulps xmm1, xmm0
    mulps xmm2, xmm0
    movups xmm3, [xdx]
    movups xmm4, [xdx + 16]
    addps xmm1, xmm3
    addps xmm2, xmm4
    movups [xdx], xmm1
    movups [xdx + 16], xmm2
    add xax, 32
    add xdx, 32
    dec ecx
  .until ZERO?
  ret
CpuSaxpy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuSum
; Purpose:    Sum of floats with SSE (8 float accumulators).
; Arguments:  Arg1: -> Floats.
;             Arg2: Number of floats (multiple of 8).
;             Arg3: -> REAL4 that receives the sum.
; Return:     Nothing.

CpuSum proc pX:POINTER, dCount:DWORD, pr4Sum:ptr REAL4
  xorps xmm0, xmm0
  xorps xmm1, xmm1
  mov xax, pX
  mov ecx, dCount
  shr ecx, 3
  .repeat
    movups xmm2, [xax]
    movups xmm3, [xax + 16]
    addps xmm0, xmm2
    addps xmm1, xmm3
    add xax, 32
    dec ecx
  .until ZERO?
  addps xmm0, xmm1
  movhlps xmm1, xmm0
  addps xmm0, xmm1
  movaps xmm1, xmm0
  shufps xmm1, xmm1, 1
  addss xmm0, xmm1
  mov xax, pr4Sum
  movss REAL4 ptr [xax], xmm0
  ret
CpuSum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RefSum
; Purpose:    Sum of floats in extended precision (reference).
; Arguments:  Arg1: -> Floats.
;             Arg2: Number of floats.
;             Arg3: -> REAL8 that receives the sum.
; Return:     Nothing.

RefSum proc pX:POINTER, dCount:DWORD, pr8Sum:ptr REAL8
  mov xax, pX
  xor ecx, ecx
  fldz
  .while ecx < dCount
    fadd REAL4 ptr [xax + sizeof(REAL4)*xcx]
    inc ecx
  .endw
  mov xax, pr8Sum
  fstp REAL8 ptr [xax]
  ret
RefSum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MaxDiff
; Purpose:    Largest absolute difference of two float arrays.
; Arguments:  Arg1: -> First array.
;             Arg2: -> Second array.
;             Arg3: Number of floats (multiple of 4).
;             Arg4: -> REAL8 that receives the difference.
; Return:     Nothing.

MaxDiff proc pA:POINTER, pB:POINTER, dCount:DWORD, pr8Diff:ptr REAL8
  movups xmm3, XMMWORD ptr AbsMask
  xorps xmm0, xmm0
  mov xax, pA
  mov xdx, pB
  mov ecx, dCount
  shr ecx, 2
  .repeat
    movups xmm1, [xax]
    movups xmm2, [xdx]
    subps xmm1, xmm2
    andps xmm1, xmm3
    maxps xmm0, xmm1
    add xax, 16
    add xdx, 16
    dec ecx
  .until ZERO?
  movhlps xmm1, xmm0
  maxps xmm0, xmm1
  movaps xmm1, xmm0
  shufps xmm1, xmm1, 1
  maxss xmm0, xmm1
  cvtss2sd xmm0, xmm0
  mov xax, pr8Diff
  movsd REAL8 ptr [xax], xmm0
  ret
MaxDiff endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CpuSgemm
; Purpose:    C = A * B for square row major matrices with SSE. Loop order i, k, j: a row of C
;             stays in the L1 cache while the rows of B stream through it.
; Arguments:  Arg1: -> A.
;             Arg2: -> B.
;             Arg3: -> C.
;             Arg4: Matrix side (multiple of 8).
; Return:     Nothing.

CpuSgemm proc uses xbx xdi xsi pA:POINTER, pB:POINTER, pC:POINTER, dN:DWORD
  local dRow:DWORD, dCol:DWORD, xRowBytes:XWORD

  mov eax, dN
  shl eax, 2
  mov xRowBytes, xax
  mov eax, dN
  mul eax
  shl eax, 2
  invoke MemZero, pC, eax
  mov xsi, pA                                           ;-> A[i][k], walks through A
  mov xdi, pC                                           ;-> Row i of C
  mov dRow, 0
  .repeat
    mov xbx, pB                                         ;-> Row k of B
    mov dCol, 0
    .repeat
      movss xmm0, REAL4 ptr [xsi]
      shufps xmm0, xmm0, 0                              ;A[i][k] in all 4 lanes
      xor ecx, ecx                                      ;Byte offset of column j
      mov xdx, xRowBytes
      .repeat
        movups xmm1, [xbx + xcx]
        movups xmm2, [xbx + xcx + 16]
        mulps xmm1, xmm0
        mulps xmm2, xmm0
        movups xmm3, [xdi + xcx]
        movups xmm4, [xdi + xcx + 16]
        addps xmm3, xmm1
        addps xmm4, xmm2
        movups [xdi + xcx], xmm3
        movups [xdi + xcx + 16], xmm4
        add xcx, 32
      .until xcx >= xdx
      add xsi, sizeof(REAL4)
      add xbx, xRowBytes
      inc dCol
      mov eax, dCol
    .until eax >= dN
    add xdi, xRowBytes
    inc dRow
    mov eax, dRow
  .until eax >= dN
  ret
CpuSgemm endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SpeedText
; Purpose:    Format a speed ratio as "n.n times faster" or "n.n times slower".
; Arguments:  Arg1: CPU time / GPU time.
; Return:     xax -> Text (static buffer, valid until the next call).

SpeedText proc r8Ratio:REAL8
  local pNum:PSTRING, pWord:PSTRING

  mov xax, $OfsCStr("faster")
  mov pWord, xax
  fld r8Ratio
  fld1
  fcomip st(0), st(1)
  fUnload
  .if !CARRY? && !ZERO?                                 ;1 > ratio
    fld1
    fdiv r8Ratio
    fstp r8Ratio
    mov xax, $OfsCStr("slower")
    mov pWord, xax
  .endif
  invoke CudaNum, r8Ratio, 1
  mov pNum, xax
  invoke wsprintf, offset cSpeedText, $OfsCStr("%s times %s"), pNum, pWord
  mov xax, offset cSpeedText
  ret
SpeedText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ReportTimes
; Purpose:    Add the CPU, GPU kernel and GPU with copies lines to the report.
; Arguments:  Arg1: CPU time in ms.
;             Arg2: Time to copy the input to the GPU in ms.
;             Arg3: Kernel time in ms.
;             Arg4: Time to copy the result back in ms.
;             Arg5: Work amount; amount / ms = rate.
;             Arg6: -> Rate unit.
; Return:     Nothing.

ReportTimes proc r8CpuMs:REAL8, r4Up:REAL4, r4Kernel:REAL4, r4Down:REAL4, r8Work:REAL8, \
                 pUnit:PSTRING
  local r8Tmp:REAL8, r8Ratio:REAL8, pNum1:PSTRING, pNum2:PSTRING, pNum3:PSTRING, pNum4:PSTRING

  invoke CudaNum, r8CpuMs, 2
  mov pNum1, xax
  fld r8Work
  fdiv r8CpuMs
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 1
  mov pNum2, xax
  TextLine "  CPU, one core, SSE    %10s ms   %7s %s", pNum1, pNum2, pUnit

  fld r4Kernel
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 2
  mov pNum1, xax
  fld r8Work
  fdiv r4Kernel
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 1
  mov pNum2, xax
  fld r8CpuMs
  fdiv r4Kernel
  fstp r8Tmp
  invoke SpeedText, r8Tmp
  mov pNum3, xax
  TextLine "  GPU kernel            %10s ms   %7s %s   %s", pNum1, pNum2, pUnit, pNum3

  fld r4Up
  fadd r4Kernel
  fadd r4Down
  fst r8Tmp
  fdivr r8CpuMs
  fstp r8Ratio
  invoke CudaNum, r8Tmp, 2
  mov pNum1, xax
  invoke SpeedText, r8Ratio
  mov pNum2, xax
  fld r4Up
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 2
  mov pNum3, xax
  fld r4Down
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 2
  mov pNum4, xax
  TextLine "  GPU with copies       %10s ms   %s (copies %s + %s ms)", \
           pNum1, pNum2, pNum3, pNum4
  ret
ReportTimes endp


; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].Cuda::CudaContext.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Load the kernels, show the dialog and start the benchmark.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xsi
  SetObject xsi
  ACall xsi.Init
  invoke QueryPerformanceFrequency, offset qCpuFreq
  OCall [xsi].Cuda::CudaContext.Init, xsi, 0
  OCall [xsi].Cuda::CudaContext.LoadModule, $OfsCStr("BASIC")
  OCall [xsi].Cuda::CudaContext.GetFunction, addr [xsi].hFuncSaxpy, $OfsCStrA("saxpy")
  OCall [xsi].Cuda::CudaContext.GetFunction, addr [xsi].hFuncSum, $OfsCStrA("reduce_sum")
  OCall [xsi].Cuda::CudaContext.GetFunction, addr [xsi].hFuncGemm, $OfsCStrA("sgemm")

  invoke CreateDialogParam, hInstance, IDD_DLG_MAIN, 0, $MethodAddr(DlgApp.WndProc), xsi
  invoke LoadIcon, hInstance, $OfsCStr("ICON_APP")
  mov xbx, xax
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_BIG, xbx
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_SMALL, xbx
  TextReset
  TextLine "Starting ..."
  OCall xsi.Show
  invoke PostMessage, [xsi].hWnd, WM_RUN_BENCH, 0, 0    ;Run when the dialog is visible
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Run again or close the dialog.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled, otherwise FALSE.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDCANCEL
    invoke DestroyWindow, [xsi].hWnd
    mov eax, TRUE
  .elseif ax == IDC_BTN_RUN
    OCall xsi.RunBench
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRunBench
; Purpose:    First run, posted by Init.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method Application.OnRunBench, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.RunBench
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RunBench
; Purpose:    Run all benchmarks and show the report. The window does not respond while a test
;             runs, but the report is updated after each test.
; Arguments:  None.
; Return:     Nothing.

Method Application.RunBench, uses xbx xdi xsi
  local pX:POINTER, pY:POINTER, pYg:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pCg:POINTER
  local DevX:DEVPTR, DevY:DEVPTR, DevP:DEVPTR, DevA:DEVPTR, DevB:DEVPTR, DevC:DEVPTR
  local r8Cpu:REAL8, r8Tmp:REAL8, r8Ref:REAL8, r8Gpu:REAL8
  local r4Up:REAL4, r4Kernel:REAL4, r4Down:REAL4, r4Sum:REAL4, r4A:REAL4
  local dCount:DWORD, dSide:DWORD, Params[4]:POINTER, hCursor:HCURSOR
  local pNum1:PSTRING, pNum2:PSTRING, pNum3:PSTRING
  local cError[512]:CHR, cCpuA[64]:CHRA, cGpuA[256]:CHRA

  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDC_BTN_RUN
  invoke EnableWindow, xax, FALSE
  invoke SetCursor, $invoke(LoadCursor, 0, IDC_WAIT)
  mov hCursor, xax

  xor eax, eax
  for Buffer, <pX, pY, pYg, pA, pB, pC, pCg>
    mov Buffer, xax
  endm
  for DevBuffer, <DevX, DevY, DevP, DevA, DevB, DevC>
    mov DWORD ptr DevBuffer, eax
    mov DWORD ptr DevBuffer[4], eax
  endm

  TextReset
  if TARGET_BITNESS eq 32
    TextLine "32 bit process"
  else
    TextLine "64 bit process"
  endif
  invoke CpuName, addr cCpuA
  TextLine "CPU  %hs", xax
  mov cGpuA, 0
  invoke cuDeviceGetName, addr cGpuA, lengthof cGpuA, [xsi].Cuda.hDevice
  TextLine "GPU  %hs", addr cGpuA
  TextLine ""
  .if [xsi].Cuda.dResult != CUDA_SUCCESS
    jmp @@Error
  .endif

  ;Host memory
  mov ebx, VEC_COUNT*sizeof(REAL4)
  mov pX, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov pY, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov pYg, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov ebx, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  mov pA, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov pB, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov pC, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  mov pCg, $invoke(HeapAlloc, $invoke(GetProcessHeap), 0, xbx)
  .if pX == NULL || pY == NULL || pYg == NULL || pA == NULL || pB == NULL || pC == NULL || pCg == NULL
    TextLine "Not enough host memory."
    jmp @@Done
  .endif
  invoke MemZero, pYg, VEC_COUNT*sizeof(REAL4)          ;Commit the pages before measuring
  invoke MemZero, pCg, MAT_SIZE*MAT_SIZE*sizeof(REAL4)

  ;Device memory
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevX, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevY, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevP, SUM_BLOCKS*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevA, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevB, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevC, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  test eax, eax
  jnz @@Error

  ; ------------------------------------------------------------------------------------------------
  TextLine "SAXPY  y = a * x + y  with 16M floats (192 MB of memory traffic)"
  OCall xsi.Show
  invoke FillRandom, pX, VEC_COUNT, $CReal4(1.0)
  invoke FillRandom, pY, VEC_COUNT, $CReal4(1.0)
  mov dCount, VEC_COUNT
  mov DWORD ptr r4A, 0BFC00000h                         ;-1.5
  lea xax, dCount
  mov Params[0*sizeof(POINTER)], xax
  lea xax, r4A
  mov Params[1*sizeof(POINTER)], xax
  lea xax, DevX
  mov Params[2*sizeof(POINTER)], xax
  lea xax, DevY
  mov Params[3*sizeof(POINTER)], xax
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncSaxpy, 1024, 1, 256, 1, addr Params ;Warm up
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevX, pX, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevY, pY, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Up, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncSaxpy, 1024, 1, 256, 1, addr Params
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Kernel, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToHost, pYg, addr DevY, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Down, [xsi].Cuda.r4ElapsedMs, eax
  .if [xsi].Cuda.dResult != CUDA_SUCCESS
    jmp @@Error
  .endif
  invoke CpuTimerStart
  invoke CpuSaxpy, pX, pY, VEC_COUNT, r4A
  invoke CpuTimerStop, addr r8Cpu
  invoke ReportTimes, r8Cpu, r4Up, r4Kernel, r4Down, $CReal8(201.326592), $OfsCStr("GB/s")
  invoke MaxDiff, pY, pYg, VEC_COUNT, addr r8Tmp
  invoke CudaNum, r8Tmp, 7
  TextLine "  Largest difference    %s (the GPU uses fused multiply-add)", xax
  TextLine ""
  OCall xsi.Show

  ; ------------------------------------------------------------------------------------------------
  TextLine "Sum of 16M floats (64 MB read)"
  OCall xsi.Show
  invoke FillRandom, pX, VEC_COUNT, $CReal4(1.0)
  mov dCount, VEC_COUNT
  lea xax, DevX
  mov Params[0*sizeof(POINTER)], xax
  lea xax, DevP
  mov Params[1*sizeof(POINTER)], xax
  lea xax, dCount
  mov Params[2*sizeof(POINTER)], xax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevX, pX, VEC_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Up, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncSum, SUM_BLOCKS, 1, 256, 1, addr Params ;Warm up
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncSum, SUM_BLOCKS, 1, 256, 1, addr Params
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Kernel, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToHost, pYg, addr DevP, SUM_BLOCKS*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Down, [xsi].Cuda.r4ElapsedMs, eax
  .if [xsi].Cuda.dResult != CUDA_SUCCESS
    jmp @@Error
  .endif
  invoke RefSum, pYg, SUM_BLOCKS, addr r8Gpu            ;Add the partial sums of the blocks
  invoke CpuTimerStart
  invoke CpuSum, pX, VEC_COUNT, addr r4Sum
  invoke CpuTimerStop, addr r8Cpu
  invoke ReportTimes, r8Cpu, r4Up, r4Kernel, r4Down, $CReal8(67.108864), $OfsCStr("GB/s")
  invoke RefSum, pX, VEC_COUNT, addr r8Ref
  invoke CudaNum, r8Ref, 1
  TextLine "  Exact sum             %s", xax
  fld r4Sum
  fst r8Tmp
  invoke CudaNum, r8Tmp, 1
  mov pNum1, xax
  fsub r8Ref
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 1
  TextLine "  CPU float sum         %s (error %s)", pNum1, xax
  invoke CudaNum, r8Gpu, 1
  mov pNum1, xax
  fld r8Gpu
  fsub r8Ref
  fstp r8Tmp
  invoke CudaNum, r8Tmp, 1
  TextLine "  GPU float sum         %s (error %s, the tree sum is more accurate)", pNum1, xax
  TextLine ""
  OCall xsi.Show

  ; ------------------------------------------------------------------------------------------------
  TextLine "Matrix product C = A * B, 1024 x 1024 floats (2.1 GFLOP)"
  OCall xsi.Show
  invoke FillRandom, pA, MAT_SIZE*MAT_SIZE, $CReal4(1.5)
  invoke FillRandom, pB, MAT_SIZE*MAT_SIZE, $CReal4(1.5)
  mov dSide, MAT_SIZE
  lea xax, dSide
  mov Params[0*sizeof(POINTER)], xax
  lea xax, DevA
  mov Params[1*sizeof(POINTER)], xax
  lea xax, DevB
  mov Params[2*sizeof(POINTER)], xax
  lea xax, DevC
  mov Params[3*sizeof(POINTER)], xax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevA, pA, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevB, pB, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Up, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncGemm, MAT_SIZE/16, MAT_SIZE/16, 16, 16, \
                                        addr Params     ;Warm up
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.Launch, [xsi].hFuncGemm, MAT_SIZE/16, MAT_SIZE/16, 16, 16, \
                                        addr Params
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Kernel, [xsi].Cuda.r4ElapsedMs, eax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToHost, pCg, addr DevC, MAT_SIZE*MAT_SIZE*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.TimerStop
  m2m r4Down, [xsi].Cuda.r4ElapsedMs, eax
  .if [xsi].Cuda.dResult != CUDA_SUCCESS
    jmp @@Error
  .endif
  invoke CpuTimerStart
  invoke CpuSgemm, pA, pB, pC, MAT_SIZE
  invoke CpuTimerStop, addr r8Cpu
  invoke ReportTimes, r8Cpu, r4Up, r4Kernel, r4Down, $CReal8(2147.483648), $OfsCStr("GFLOPS")
  invoke MaxDiff, pC, pCg, MAT_SIZE*MAT_SIZE, addr r8Tmp
  invoke CudaNum, r8Tmp, 6
  TextLine "  Largest difference    %s (values up to about 8)", xax
  TextLine ""
  TextLine "Notes: the CPU code uses one core. The copies use pageable host memory."
  jmp @@Done

@@Error:
  OCall [xsi].Cuda::CudaContext.GetErrorText, addr cError
  TextLine "%s", addr cError

@@Done:
  for DevBuffer, <DevX, DevY, DevP, DevA, DevB, DevC>
    OCall [xsi].Cuda::CudaContext.Free, addr DevBuffer
  endm
  for Buffer, <pX, pY, pYg, pA, pB, pC, pCg>
    .if Buffer != NULL
      invoke HeapFree, $invoke(GetProcessHeap), 0, Buffer
    .endif
  endm
  OCall xsi.Show
  invoke SetCursor, hCursor
  invoke GetDlgItem, [xsi].hWnd, IDC_BTN_RUN
  invoke EnableWindow, xax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Show
; Purpose:    Show the report as it is now.
; Arguments:  None.
; Return:     Nothing.

Method Application.Show, uses xbx xsi
  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDC_EDT_INFO
  mov xbx, xax
  TextGet
  invoke SetWindowText, xbx, xax
  invoke UpdateWindow, xbx
MethodEnd
