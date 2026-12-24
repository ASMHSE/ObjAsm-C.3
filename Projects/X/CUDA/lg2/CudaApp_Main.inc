; ==================================================================================================
; Title:      CudaApp_Main.inc
; Author:     G. Friedrich
; Version:    See Application.asm
; Purpose:    ObjAsm CUDA application.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    Dialog main application.

Object Application,, DlgApp
  RedefineMethod    Init

  VirtualEvent      OnClose,            WM_CLOSE
  VirtualEvent      OnQueryEndSession,  WM_QUERYENDSESSION
ObjectEnd


;Runs on a NVIDIA GeForce GTX 660
;Architectur        = Kepler
;Shader Model       = 5.1
;Compute capability = 3.0
;Shader Model       = 5.1
;CUDA Cores         = 960
;Warp size          = 32
;Block dimemsions   = 1024x1024x64
;Threads / Block    = 1024
;Texture units      = 80
;ROPs               = 24
;Base Clock         = 980 MHz
;Boost Clock        = 1033 MHz
;Texture Fill Rate  = 78.4 billion/sec

;Memory:
;VRAM               = 2048 MB
;L2 cache           = 384KB
;Shared / Block     = 48 KB
;Total constant     = 64 KB
;Controllers        = 3x64bit
;Tex. alignment     = 512 Bytes


;log_2(*inout, length):
;xind =  %ctaid.x * %ntid.x + %tid.x
;if xind < length , [inout + 4 * xind] = log2([inout + 4 * xind])
;return

CStr szErrorFormat, "CUDA calculation failed.", 10, 10, "%s: error %u", 10, "%hs"

.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadPtxRes
; Purpose:    Load a PTX from a resource and append the terminating zero that CUDA expects.
; Arguments:  Arg1: Module instance handle where the resource is placed.
;             Arg2: -> Resource name.
; Return:     xax -> PTX or NULL if failed. The caller releases it with HeapFree.

LoadPtxRes proc uses xbx xdi hInst:HANDLE, pResName:PSTRING
  local hRes:HRSRC, dSize:DWORD

  invoke FindResource, hInst, pResName, $OfsCStr("PTX")
  test xax, xax
  jz @F
  mov hRes, xax
  invoke SizeofResource, hInst, hRes
  mov dSize, eax
  invoke LoadResource, hInst, hRes
  test xax, xax
  jz @F
  invoke LockResource, xax
  test xax, xax
  jz @F
  mov xbx, xax
  mov edi, dSize
  inc edi                                               ;Room for the terminating zero
  invoke HeapAlloc, $invoke(GetProcessHeap), HEAP_ZERO_MEMORY, xdi
  test xax, xax
  jz @F
  mov xdi, xax
  invoke MemClone, xdi, xbx, dSize
  mov xax, xdi
@@:
  ret
LoadPtxRes endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application object.
; Arguments:  None.
; Return:     Nothing.

CudaCheckResult macro FuncName:req
  .if eax != CUDA_SUCCESS
    mov dResult, eax
    mov xax, $OfsCStr("&FuncName")
    mov pFuncName, xax
    jmp CudaFailed
  .endif
endm

Method Application.Init, uses xbx xdi xsi
  local CudaDevice:CUdevice, CudaModule:CUmodule, CudaFunction:CUfunction
  local CudaContext:CUcontext, pPtx:POINTER, Params[2]:POINTER, dCount:DWORD
  local NumberArray       [256]:REAL4
  local LogNumberArray    [256]:REAL4
  local CudaLogNumberArray[256]:REAL4, pCudaNumberArray:CUdeviceptr
  local Message[2560]:CHR, pErrStr:PSTRINGA, pFuncName:PSTRING, dResult:DWORD

  SetObject xsi
  ACall xsi.Init

  xor eax, eax                                            ;Nothing to release yet
  mov CudaContext, xax
  mov pCudaNumberArray, xax

  ;Fill in NumberArray and LogNumberArray with x87 calculations for comparision
  fld1
  fld1
  mov ecx, 256*sizeof(REAL4)
  lea xax, NumberArray
  add xax, xcx
  lea xbx, LogNumberArray
  add xbx, xcx
  neg xcx
  .while !ZERO?
    fst REAL4 ptr [xax + xcx]
    fld1
    fld  st(1)
    fyl2x
    fstp REAL4 ptr [xbx + xcx]
    fadd st, st(1)
    add xcx, sizeof(REAL4)
  .endw
  fcompp

  ;Initialize
  invoke cuInit, 0
  CudaCheckResult cuInit
  invoke cuDeviceGet, addr CudaDevice, 0                  ;Returns a handle to a compute device
  CudaCheckResult cuDeviceGet
  invoke cuCtxCreate_v2, addr CudaContext, CU_CTX_SCHED_SPIN, CudaDevice  ;Get a CUDA context
  CudaCheckResult cuCtxCreate

  ;Setup
  invoke cuMemAlloc_v2, addr pCudaNumberArray, 256*sizeof(REAL4) ;Allocates n bytes of linear memory on the device
  CudaCheckResult cuMemAlloc
  if TARGET_BITNESS eq 32
    invoke LoadPtxRes, hInstance, $OfsCStr("LOG2_32")
  else
    invoke LoadPtxRes, hInstance, $OfsCStr("LOG2_64")
  endif
  .if xax == NULL
    mov eax, CUDA_ERROR_NOT_FOUND
    CudaCheckResult LoadPtxRes
  .endif
  mov pPtx, xax
  invoke cuModuleLoadData, addr CudaModule, pPtx
  mov ebx, eax
  invoke HeapFree, $invoke(GetProcessHeap), 0, pPtx       ;CUDA keeps its own copy
  mov eax, ebx
  CudaCheckResult cuModuleLoadData
  invoke cuModuleGetFunction, addr CudaFunction, CudaModule, $OfsCStrA("log_2")
  CudaCheckResult cuModuleGetFunction
  invoke cuMemcpyHtoD_v2, pCudaNumberArray, addr NumberArray, 256*sizeof(REAL4)
  CudaCheckResult cuMemcpyHtoD
  mov dCount, 256
  lea xax, pCudaNumberArray                               ;Fill in the pointers to the arguments
  mov Params[0*sizeof(POINTER)], xax
  lea xax, dCount
  mov Params[1*sizeof(POINTER)], xax

  ;Calculate
  invoke cuLaunchKernel, CudaFunction, 1, 1, 1, 256, 1, 1, 0, 0, addr Params, NULL  ;1 block of 256 threads
  CudaCheckResult cuLaunchKernel
  invoke cuCtxSynchronize                                 ;Blocks until the device has completed all preceding requested tasks
  CudaCheckResult cuCtxSynchronize
  invoke cuMemcpyDtoH_v2, addr CudaLogNumberArray, pCudaNumberArray, 256*sizeof(REAL4)
  CudaCheckResult cuMemcpyDtoH

  ;Clean up
  invoke cuMemFree_v2, pCudaNumberArray                   ;Frees device memory
  CudaCheckResult cuMemFree
  mov xbx, CudaContext
  m2z CudaContext                                         ;Don't destroy it a second time on failure
  invoke cuCtxDestroy_v2, xbx                             ;Destroy a CUDA context
  CudaCheckResult cuCtxDestroy

  ;Build output message
  lea xdi, Message
  mov CHR ptr [xdi], 0                                    ;Set ZTC

  FillString CHR ptr [xdi], < 32bit floats: x       lg2.approx.f32(x)        fyl2x(x,1.0)>
  add xdi, 60*sizeof(CHR)
  mov CHR ptr [xdi], 10
  add xdi, sizeof(CHR)

  xor ebx, ebx
  .repeat
    lea xax, NumberArray
    fld REAL4 ptr [xax + sizeof(REAL4)*xbx]
    invoke St0ToStr, xdi, 0, 6, f_SCI
    fUnload
    invoke StrEnd, xdi
    mov DCHR ptr [xax], " " shl (8*sizeof(CHR)) + " "
    lea xdi, [xax + 2*sizeof(CHR)]

    lea xax, CudaLogNumberArray
    fld REAL4 ptr [xax + sizeof(REAL4)*xbx]
    invoke St0ToStr, xdi, 0, 6, f_SCI
    fUnload
    invoke StrEnd, xdi
    mov DCHR ptr [xax], " " shl (8*sizeof(CHR)) + " "
    lea xdi, [xax + 2*sizeof(CHR)]

    lea xax, LogNumberArray
    fld REAL4 ptr [xax + sizeof(REAL4)*xbx]
    invoke St0ToStr, xdi, 0, 6, f_SCI
    fUnload
    invoke StrEnd, xdi
    mov CHR ptr [xax], 10
    lea xdi, [xax + sizeof(CHR)]

    inc ebx
  .until ebx == 40
  mov CHR ptr [xdi], 0                                  ;Set ZTC
  jmp ShowDialog

CudaFailed:
  mov xax, $OfsCStrA("Unknown error")
  mov pErrStr, xax
  invoke cuGetErrorString, dResult, addr pErrStr
  invoke wsprintf, addr Message, offset szErrorFormat, pFuncName, dResult, pErrStr
  .if CudaContext != 0
    invoke cuCtxDestroy_v2, CudaContext                   ;Releases the device memory and the module
  .endif

ShowDialog:
  invoke CreateDialogParam, hInstance, IDD_DLG_MAIN, 0, $MethodAddr(DlgApp.WndProc), xsi
  invoke SetDlgItemText, [xsi].hWnd, IDC_STC_MESSAGE, addr Message

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                     MB_YESNO or MB_ICONQUESTION
  .if eax == IDNO
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_CLOSE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnQueryEndSession
; Purpose:    Event procedure for WM_QUERYENDSESSION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE (handled). The answer to the system is placed in DWLP_MSGRESULT, since this
;             is a dialog: TRUE if the session can end, otherwise FALSE.

Method Application.OnQueryEndSession, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor ebx, ebx                                            ;FALSE = block the session end
  invoke MessageBox, [xsi].hWnd, $OfsCStr("Are you sure ?"), $OfsCStr("Application exit"), \
                     MB_YESNO or MB_ICONQUESTION
  .if eax != IDNO
    inc ebx                                               ;TRUE = allow the session end
  .endif
  invoke SetWindowLongPtr, [xsi].hWnd, DWLP_MSGRESULT, xbx
  mov eax, TRUE
MethodEnd
