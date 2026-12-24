; ==================================================================================================
; Title:      DeviceInfo_Main.inc
; Author:     G. Friedrich
; Version:    See DeviceInfo.asm
; Purpose:    ObjAsm CUDA device information demo.
; ==================================================================================================


TEST_COUNT          equ   1024*1024                     ;Elements of the SAXPY self test
COPY_SIZE           equ   64*1024*1024                  ;Bytes of the bandwidth test
MAX_DEVICES         equ   4

; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    Dialog application that shows the report in an edit control.

Object Application,, DlgApp
  RedefineMethod    Done
  RedefineMethod    Init

  VirtualEvent      OnCommand,      WM_COMMAND

  Embed   Cuda,     CudaContext
ObjectEnd


.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  ReportDevices
; Purpose:    Add the driver version and the properties of every CUDA device to the report.
; Arguments:  None.
; Return:     eax = Number of devices (0 if the driver is not usable).

ReportDevices proc uses xbx xdi
  local dValue:DWORD, dCount:DWORD, hDev:CUdevice, xTotal:XWORD, r8Tmp:REAL8
  local dMajor:DWORD, dMinor:DWORD, cNameA[256]:CHRA

  invoke cuInit, 0
  .if eax != CUDA_SUCCESS
    TextLine "cuInit failed with error %u. Is an NVIDIA driver with CUDA support installed?", eax
    xor eax, eax
    ret
  .endif
  invoke cuDriverGetVersion, addr dValue
  mov eax, dValue                                       ;11040 -> 11.4
  xor edx, edx
  mov ecx, 1000
  div ecx
  mov dMajor, eax
  mov eax, edx
  xor edx, edx
  mov ecx, 10
  div ecx
  TextLine "Driver supports CUDA %u.%u", dMajor, eax
  invoke cuDeviceGetCount, addr dCount
  TextLine "CUDA devices: %u", dCount
  TextLine ""

  xor edi, edi
  .while edi < dCount && edi < MAX_DEVICES
    invoke cuDeviceGet, addr hDev, edi
    .break .if eax != CUDA_SUCCESS
    invoke cuDeviceGetName, addr cNameA, lengthof cNameA, hDev
    TextLine "Device %u: %hs", edi, addr cNameA
    invoke cuDeviceGetAttribute, addr dMajor, CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR, hDev
    invoke cuDeviceGetAttribute, addr dMinor, CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR, hDev
    TextLine "  Compute capability          %u.%u", dMajor, dMinor

    invoke cuDeviceTotalMem_v2, addr xTotal, hDev
    mov xax, xTotal
    shr xax, 20
    TextLine "  Global memory               %u MB", eax

    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT, hDev
    mov ebx, dValue
    ;CUDA cores per multiprocessor depend on the architecture
    mov eax, 192                                        ;Kepler (3.x)
    .if dMajor == 2
      mov eax, 32
      .if dMinor == 1
        mov eax, 48
      .endif
    .elseif dMajor == 5
      mov eax, 128
    .elseif dMajor == 6
      mov eax, 128
      .if dMinor == 0
        mov eax, 64
      .endif
    .elseif dMajor == 7
      mov eax, 64
    .elseif dMajor >= 8
      mov eax, 128
      .if dMajor == 8 && dMinor == 0
        mov eax, 64
      .endif
    .endif
    imul eax, ebx
    TextLine "  Multiprocessors             %u (about %u CUDA cores)", ebx, eax

    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_CLOCK_RATE, hDev
    mov eax, dValue
    xor edx, edx
    mov ecx, 1000
    div ecx
    TextLine "  GPU clock                   %u MHz", eax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MEMORY_CLOCK_RATE, hDev
    mov eax, dValue
    xor edx, edx
    mov ecx, 1000
    div ecx
    mov ebx, eax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_GLOBAL_MEMORY_BUS_WIDTH, hDev
    TextLine "  Memory clock, bus width     %u MHz, %u bit", ebx, dValue
    ;Peak bandwidth = 2 (DDR) * clock * bus width / 8
    fild dValue
    mov dValue, ebx
    fimul dValue
    fmul $CReal8(0.00025)
    fstp r8Tmp
    invoke CudaNum, r8Tmp, 1
    TextLine "  Peak memory bandwidth       %s GB/s", xax

    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_L2_CACHE_SIZE, hDev
    mov eax, dValue
    shr eax, 10
    TextLine "  L2 cache                    %u KB", eax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_WARP_SIZE, hDev
    TextLine "  Warp size                   %u threads", dValue
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_THREADS_PER_BLOCK, hDev
    TextLine "  Threads per block           %u", dValue
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_THREADS_PER_MULTIPROCESSOR, hDev
    TextLine "  Threads per multiprocessor  %u", dValue
    invoke cuDeviceGetAttribute, addr dMajor, CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_X, hDev
    invoke cuDeviceGetAttribute, addr dMinor, CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Y, hDev
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Z, hDev
    TextLine "  Block dimensions            %u x %u x %u", dMajor, dMinor, dValue
    invoke cuDeviceGetAttribute, addr dMajor, CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_X, hDev
    invoke cuDeviceGetAttribute, addr dMinor, CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Y, hDev
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Z, hDev
    TextLine "  Grid dimensions             %u x %u x %u", dMajor, dMinor, dValue
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK, hDev
    mov eax, dValue
    shr eax, 10
    TextLine "  Shared memory per block     %u KB", eax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_TOTAL_CONSTANT_MEMORY, hDev
    mov eax, dValue
    shr eax, 10
    TextLine "  Constant memory             %u KB", eax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_MAX_REGISTERS_PER_BLOCK, hDev
    TextLine "  Registers per block         %u", dValue
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_ASYNC_ENGINE_COUNT, hDev
    TextLine "  Copy engines                %u", dValue
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_PCI_BUS_ID, hDev
    TextLine "  PCI bus                     %u", dValue

    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_TCC_DRIVER, hDev
    mov xax, $OfsCStr("WDDM (display driver)")
    .if dValue != 0
      mov xax, $OfsCStr("TCC (compute only)")
    .endif
    TextLine "  Driver model                %s", xax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_KERNEL_EXEC_TIMEOUT, hDev
    mov xax, $OfsCStr("no")
    .if dValue != 0
      mov xax, $OfsCStr("yes (long kernels are stopped by Windows)")
    .endif
    TextLine "  Kernel time limit           %s", xax
    invoke cuDeviceGetAttribute, addr dValue, CU_DEVICE_ATTRIBUTE_ECC_ENABLED, hDev
    mov xax, $OfsCStr("off")
    .if dValue != 0
      mov xax, $OfsCStr("on")
    .endif
    TextLine "  ECC                         %s", xax
    TextLine ""
    inc edi
  .endw
  mov eax, dCount
  ret
ReportDevices endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CopyBandwidth
; Purpose:    Return the bandwidth in GB/s of a copy that took a given time.
; Arguments:  Arg1: Elapsed time in ms.
;             Arg2: -> REAL8 that receives the bandwidth.
; Return:     Nothing.

CopyBandwidth proc r4Ms:REAL4, pr8Result:ptr REAL8
  mov xax, pr8Result
  fld $CReal8(67.108864)                      ;MB
  fdiv r4Ms                                             ;MB/ms = GB/s
  fstp REAL8 ptr [xax]
  ret
CopyBandwidth endp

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
; Purpose:    Build the report and show it.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  local hFunc:CUfunction, pHostX:POINTER, pHostY:POINTER, DevX:DEVPTR, DevY:DEVPTR
  local dCount:DWORD, r4A:REAL4, dBlocks:DWORD, r8Tmp:REAL8, r8Tmp2:REAL8, r4Err:REAL4
  local Params[4]:POINTER, pNum:PSTRING, xFree:XWORD, xTotal:XWORD, cError[512]:CHR

  SetObject xsi
  ACall xsi.Init
  TextReset
  mov DWORD ptr DevX, 0
  mov DWORD ptr DevX[4], 0
  mov DWORD ptr DevY, 0
  mov DWORD ptr DevY[4], 0
  mov pHostX, NULL
  mov pHostY, NULL

  if TARGET_BITNESS eq 32
    TextLine "32 bit process"
  else
    TextLine "64 bit process"
  endif
  invoke ReportDevices
  test eax, eax
  jz @@Show

  ;Self test on the first device using the CudaContext object
  TextLine "Self test on device 0"
  OCall [xsi].Cuda::CudaContext.Init, xsi, 0
  OCall [xsi].Cuda::CudaContext.LoadModule, $OfsCStr("BASIC")
  OCall [xsi].Cuda::CudaContext.GetFunction, addr hFunc, $OfsCStrA("saxpy")
  test eax, eax
  jnz @@Error

  invoke cuMemGetInfo_v2, addr xFree, addr xTotal
  mov xax, xFree
  shr xax, 20
  mov xcx, xTotal
  shr xcx, 20
  TextLine "  Free memory                 %u of %u MB", eax, ecx

  ;Host buffers for the bandwidth test (pageable memory) and the self test
  invoke HeapAlloc, $invoke(GetProcessHeap), 0, COPY_SIZE
  mov pHostX, xax
  invoke HeapAlloc, $invoke(GetProcessHeap), 0, COPY_SIZE
  mov pHostY, xax
  .if pHostX == NULL || pHostY == NULL
    TextLine "  Not enough host memory."
    jmp @@Show
  .endif
  invoke MemZero, pHostX, COPY_SIZE                     ;Commit the pages before measuring
  invoke MemZero, pHostY, COPY_SIZE

  OCall [xsi].Cuda::CudaContext.Alloc, addr DevX, COPY_SIZE
  OCall [xsi].Cuda::CudaContext.Alloc, addr DevY, COPY_SIZE

  ;Bandwidth host -> device and device -> host
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevX, pHostX, COPY_SIZE   ;Warm up
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevX, pHostX, COPY_SIZE
  OCall [xsi].Cuda::CudaContext.TimerStop
  test eax, eax
  jnz @@Error
  invoke CopyBandwidth, [xsi].Cuda.r4ElapsedMs, addr r8Tmp
  invoke CudaNum, r8Tmp, 2
  TextLine "  Copy host to device         %s GB/s", xax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.CopyToHost, pHostY, addr DevX, COPY_SIZE
  OCall [xsi].Cuda::CudaContext.TimerStop
  test eax, eax
  jnz @@Error
  invoke CopyBandwidth, [xsi].Cuda.r4ElapsedMs, addr r8Tmp
  invoke CudaNum, r8Tmp, 2
  TextLine "  Copy device to host         %s GB/s", xax

  ;SAXPY: y = 2 * x + y with x[i] = i, y[i] = 1  =>  y[i] = 2 * i + 1
  mov xdi, pHostX
  mov xbx, pHostY
  xor ecx, ecx
  fld1
  fldz
  .repeat
    fst REAL4 ptr [xdi + sizeof(REAL4)*xcx]
    fxch
    fst REAL4 ptr [xbx + sizeof(REAL4)*xcx]
    fxch
    fadd st(0), st(1)
    inc ecx
  .until ecx == TEST_COUNT
  fUnload 2
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevX, pHostX, TEST_COUNT*sizeof(REAL4)
  OCall [xsi].Cuda::CudaContext.CopyToDevice, addr DevY, pHostY, TEST_COUNT*sizeof(REAL4)

  mov dCount, TEST_COUNT
  mov r4A, 2.0
  lea xax, dCount
  mov Params[0*sizeof(POINTER)], xax
  lea xax, r4A
  mov Params[1*sizeof(POINTER)], xax
  lea xax, DevX
  mov Params[2*sizeof(POINTER)], xax
  lea xax, DevY
  mov Params[3*sizeof(POINTER)], xax
  OCall [xsi].Cuda::CudaContext.TimerStart
  OCall [xsi].Cuda::CudaContext.Launch, hFunc, TEST_COUNT/256, 1, 256, 1, addr Params
  OCall [xsi].Cuda::CudaContext.TimerStop
  OCall [xsi].Cuda::CudaContext.CopyToHost, pHostY, addr DevY, TEST_COUNT*sizeof(REAL4)
  test eax, eax
  jnz @@Error

  ;Check the result
  mov xdi, pHostX
  mov xbx, pHostY
  xor ecx, ecx
  xor edx, edx                                          ;Error count
  .repeat
    fld REAL4 ptr [xdi + sizeof(REAL4)*xcx]
    fadd st(0), st(0)
    fld1
    faddp st(1), st(0)
    fsub REAL4 ptr [xbx + sizeof(REAL4)*xcx]
    fabs
    fstp r4Err
    .if r4Err != 0
      inc edx
    .endif
    inc ecx
  .until ecx == TEST_COUNT
  mov ebx, edx
  fld [xsi].Cuda.r4ElapsedMs
  fstp r8Tmp
  ;3 accesses of 4 bytes per element
  fld $CReal8(12.582912)
  fdiv [xsi].Cuda.r4ElapsedMs
  fstp r8Tmp2
  invoke CudaNum, r8Tmp, 3
  mov pNum, xax
  invoke CudaNum, r8Tmp2, 1
  TextLine "  SAXPY of 1M floats          %s ms (%s GB/s)", pNum, xax
  .if ebx == 0
    TextLine "  Result                      correct"
  .else
    TextLine "  Result                      %u WRONG values", ebx
  .endif
  jmp @@Show

@@Error:
  OCall [xsi].Cuda::CudaContext.GetErrorText, addr cError
  TextLine "  %s", addr cError

@@Show:
  OCall [xsi].Cuda::CudaContext.Free, addr DevX
  OCall [xsi].Cuda::CudaContext.Free, addr DevY
  .if pHostX != NULL
    invoke HeapFree, $invoke(GetProcessHeap), 0, pHostX
  .endif
  .if pHostY != NULL
    invoke HeapFree, $invoke(GetProcessHeap), 0, pHostY
  .endif

  invoke CreateDialogParam, hInstance, IDD_DLG_MAIN, 0, $MethodAddr(DlgApp.WndProc), xsi
  invoke LoadIcon, hInstance, $OfsCStr("ICON_APP")
  mov xbx, xax
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_BIG, xbx
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_SMALL, xbx
  TextGet
  invoke SetDlgItemText, [xsi].hWnd, IDC_EDT_INFO, xax
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_EDT_INFO, EM_SETSEL, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Close the dialog on IDCANCEL (Esc, close box).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled, otherwise FALSE.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDCANCEL
    invoke DestroyWindow, [xsi].hWnd
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd
