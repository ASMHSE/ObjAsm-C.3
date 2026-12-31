; ==================================================================================================
; Title:      FFTx_Objects.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Objects FFTPow2_xxx and FFTAny_xxx, xxx = SCL, SSE2 or AVX.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             See FFTx.inc for the selection of the code and the description of the algorithm.
; ==================================================================================================


FFT_METHOD_NONE       equ   0                           ;dMethod: not initialized
FFT_METHOD_DIRECT     equ   1                           ;One piece
FFT_METHOD_SPLIT      equ   2                           ;Columns and rows
FFT_METHOD_BLUESTEIN  equ   3                           ;Convolution

; --------------------------------------------------------------------------------------------------
; Object:     FFTPow2_SCL
; Purpose:    FFT and iFFT. It is the ancestor of all other FFT objects, which only change the
;             instruction set and the allowed sizes.
; Notes:      - Calc processes one transform, large ones with all threads.
;             - CalcBatch processes many transforms of the same size, each one with a single thread
;               and several at the same time.
;             - An instance must not be used by several threads at the same time.
;             - The data needs no alignment. Aligned to 32 BYTEs it is a little faster.

Object FFTPow2_SCL, FFTPow2_SCL_ID, Streamable
  VirtualMethod     Calc,               POINTER, DWORD
  VirtualMethod     CalcBatch,          POINTER, DWORD, DWORD
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER, DWORD, DWORD
  RedefineMethod    Load,               $ObjPtr(Stream), PDESER_INFO
  VirtualMethod     SetSize,            DWORD, DWORD
  RedefineMethod    Store,              $ObjPtr(Stream)

  StaticMethod      Execute,            POINTER, DWORD, POINTER, POINTER
  StaticMethod      FreeAll
  StaticMethod      InitBluestein,      DWORD, DWORD
  StaticMethod      InitScratch,        POINTER

  DefineVariable    dSize,              DWORD,    0     ;Read only: size, 0 = not usable
  DefineVariable    dThreads,           DWORD,    0     ;Read only: number of threads
  DefineVariable    dMethod,            DWORD,    FFT_METHOD_NONE   ;Read only
  DefineVariable    dAnySize,           DWORD,    FALSE ;FALSE: only powers of 2
  DefineVariable    dBatchReady,        DWORD,    FALSE ;All threads have a scratch buffer
  DefineVariable    pKernel,            POINTER,  offset FftKernel_SCL
  DefineVariable    pCore,              POINTER,  NULL  ;-> FFT_CORE
  DefineVariable    pPool,              POINTER,  NULL  ;-> FFT_POOL
  DefineVariable    pWorks,             POINTER,  NULL  ;-> FFT_WORK, one per thread
  DefineVariable    pChirp,             POINTER,  NULL  ;Bluestein: exp(-pi*i*n*n/N)
  DefineVariable    pResponse,          POINTER,  NULL  ;Bluestein: FFT of the conjugated chirp/M
ObjectEnd

Object FFTPow2_SSE2, FFTPow2_SSE2_ID, FFTPow2_SCL
  RedefineVariable  pKernel,            offset FftKernel_SSE2
ObjectEnd

Object FFTPow2_AVX, FFTPow2_AVX_ID, FFTPow2_SCL
  RedefineVariable  pKernel,            offset FftKernel_AVX
ObjectEnd

Object FFTAny_SCL, FFTAny_SCL_ID, FFTPow2_SCL
  RedefineVariable  dAnySize,           TRUE
ObjectEnd

Object FFTAny_SSE2, FFTAny_SSE2_ID, FFTAny_SCL
  RedefineVariable  pKernel,            offset FftKernel_SSE2
ObjectEnd

Object FFTAny_AVX, FFTAny_AVX_ID, FFTAny_SCL
  RedefineVariable  pKernel,            offset FftKernel_AVX
ObjectEnd

for Name, <FFTPow2, FFTAny>
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
    @CatStr(%??ObjPfx, <Name>) textequ @CatStr(%??ObjPfx, <Name&_AVX>)
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    @CatStr(%??ObjPfx, <Name>) textequ @CatStr(%??ObjPfx, <Name&_SSE2>)
  else
    @CatStr(%??ObjPfx, <Name>) textequ @CatStr(%??ObjPfx, <Name&_SCL>)
  endif
endm


if IMPLEMENT

.code

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Calc
; Purpose:    Calculate the FFT or iFFT of the input data.
; Arguments:  Arg1: -> Data, dSize complex numbers (REAL4 Re, REAL4 Im). Replaced by the result.
;             Arg2: Flags (FFT_FLAG_INVERSE, FFT_FLAG_NORMALIZE).
; Return:     Nothing.

Method FFTPow2_SCL.Calc, uses xsi, pData:POINTER, dFlags:DWORD
  SetObject xsi
  .if [xsi].dSize != 0
    OCall xsi.Execute, pData, dFlags, [xsi].pPool, [xsi].pWorks
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FftTaskBatch
; Purpose:    Calculate one transform of a batch.
; Arguments:  Arg1: -> FFT_JOB. pCore -> object, dSize = flags.
;             Arg2: Index of the transform.
;             Arg3: -> FFT_WORK of the thread.
; Return:     Nothing.

align ALIGN_CODE
FftTaskBatch proc uses xbx xsi pJob:POINTER, dTask:DWORD, pWork:POINTER
  local pData:POINTER, dFlags:DWORD

  mov xbx, pJob
  mov xsi, [xbx].FFT_JOB.pCore
  mov eax, dTask
  mov ecx, [xsi].$Obj(FFTPow2_SCL).dSize
  imul xcx, xax
  shl xcx, $Log2(sizeof(FFT_COMPLEX))
  add xcx, [xbx].FFT_JOB.pSrc
  mov pData, xcx
  m2m dFlags, [xbx].FFT_JOB.dSize, eax
  OCall xsi::FFTPow2_SCL.Execute, pData, dFlags, NULL, pWork
  ret
FftTaskBatch endp

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.CalcBatch
; Purpose:    Calculate the FFT or iFFT of several data sets that follow each other in memory.
; Arguments:  Arg1: -> Data, Count*dSize complex numbers. Replaced by the results.
;             Arg2: Count.
;             Arg3: Flags (FFT_FLAG_INVERSE, FFT_FLAG_NORMALIZE).
; Return:     eax = TRUE if succeeded, FALSE if there is not enough memory.

Method FFTPow2_SCL.CalcBatch, uses xbx xdi xsi, pData:POINTER, dCount:DWORD, dFlags:DWORD
  local Job:FFT_JOB

  SetObject xsi
  xor eax, eax
  .if [xsi].dSize == 0
    ExitMethod
  .endif

  ;The buffers of several large transforms don't fit in the cache: calculate them one after the other
  mov xcx, [xsi].pCore
  .if [xsi].pPool != NULL && [xcx].FFT_CORE.dSize >= FFT_BATCH_LIMIT
    mov xdi, pData
    mov ebx, dCount
    .while ebx != 0
      OCall xsi.Calc, xdi, dFlags
      mov eax, [xsi].dSize
      lea xdi, [xdi + sizeof(FFT_COMPLEX)*xax]
      dec ebx
    .endw
    mov eax, TRUE

  .else
    .if [xsi].dBatchReady == FALSE                      ;First call
      mov ebx, [xsi].dThreads
      mov xdi, [xsi].pWorks
      .while ebx != 0
        OCall xsi.InitScratch, xdi
        .if eax == FALSE
          ExitMethod
        .endif
        add xdi, sizeof(FFT_WORK)
        dec ebx
      .endw
      mov [xsi].dBatchReady, TRUE
    .endif
    mov Job.pCore, xsi
    m2m Job.pSrc, pData, xax
    m2m Job.dSize, dFlags, eax
    invoke FftRun, [xsi].pPool, [xsi].pWorks, offset FftTaskBatch, addr Job, dCount
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Done
; Purpose:    Finalize the object and free allocated resources.
; Arguments:  None.
; Return:     Nothing.

Method FFTPow2_SCL.Done, uses xsi
  SetObject xsi
  OCall xsi.FreeAll
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Execute
; Purpose:    Calculate a transform.
; Arguments:  Arg1: -> Data.
;             Arg2: Flags.
;             Arg3: -> FFT_POOL or NULL to use only the calling thread.
;             Arg4: -> FFT_WORK of the calling thread.
; Return:     Nothing.

Method FFTPow2_SCL.Execute, uses xbx xdi xsi, pData:POINTER, dFlags:DWORD, pThreadPool:POINTER, pWork:POINTER
  local r4Factor:REAL4, r4Unit:REAL4, dInverse:DWORD, dConvSize:DWORD

  SetObject xsi
  mov xdi, pWork
  mov eax, dFlags
  and eax, FFT_FLAG_INVERSE
  mov dInverse, eax
  fld1
  fst r4Unit
  .ifBitSet dFlags, FFT_FLAG_NORMALIZE
    fidiv [xsi].dSize
  .endif
  fstp r4Factor

  .if [xsi].dMethod != FFT_METHOD_BLUESTEIN
    invoke FftExecCore, [xsi].pCore, [xsi].pKernel, pThreadPool, xdi, pData, dInverse, addr r4Factor
  .else
    ;y(k) = c(k)*Sum((x(n)*c(n))*conj(c(k - n))), c(n) = exp(-pi*i*n*n/N)
    ;Inverse: all factors c are conjugated. c is symmetric, so its FFT is simply conjugated, too
    mov xbx, [xdi].FFT_WORK.pConvolution
    invoke FftMul, [xsi].pKernel, pThreadPool, xbx, pData, [xsi].pChirp, [xsi].dSize, dInverse
    mov eax, [xsi].dSize
    mov xcx, [xsi].pCore
    mov ecx, [xcx].FFT_CORE.dSize
    sub ecx, eax
    shl ecx, 1
    lea xdi, [xbx + sizeof(FFT_COMPLEX)*xax]
    xor eax, eax
    rep stosd
    mov xdi, pWork
    invoke FftExecCore, [xsi].pCore, [xsi].pKernel, pThreadPool, xdi, xbx, 0, addr r4Unit
    mov xax, [xsi].pCore
    m2m dConvSize, [xax].FFT_CORE.dSize, ecx
    invoke FftMul, [xsi].pKernel, pThreadPool, xbx, xbx, [xsi].pResponse, dConvSize, dInverse
    invoke FftExecCore, [xsi].pCore, [xsi].pKernel, pThreadPool, xdi, xbx, 1, addr r4Factor
    invoke FftMul, [xsi].pKernel, pThreadPool, pData, xbx, [xsi].pChirp, [xsi].dSize, dInverse
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.FreeAll
; Purpose:    Stop the threads and free all resources.
; Arguments:  None.
; Return:     Nothing.

Method FFTPow2_SCL.FreeAll, uses xbx xdi xsi
  local dCount:DWORD

  SetObject xsi
  mov [xsi].dSize, 0
  mov [xsi].dMethod, FFT_METHOD_NONE
  mov [xsi].dBatchReady, FALSE

  mov xbx, [xsi].pPool
  .if xbx != NULL
    mov [xbx].FFT_POOL.dQuit, TRUE
    .if [xbx].FFT_POOL.hStart != 0
      invoke FftRelease, xbx, FFT_MAX_THREADS
    .endif
    lea xdi, [xbx].FFT_POOL.hThreads
    .while HANDLE ptr [xdi] != 0
      invoke WaitForSingleObject, HANDLE ptr [xdi], INFINITE
      invoke CloseHandle, HANDLE ptr [xdi]
      add xdi, sizeof(HANDLE)
    .endw
    .if [xbx].FFT_POOL.hStart != 0
      invoke CloseHandle, [xbx].FFT_POOL.hStart
    .endif
    .if [xbx].FFT_POOL.hReady != 0
      invoke CloseHandle, [xbx].FFT_POOL.hReady
    .endif
    invoke FftFree, addr [xsi].pPool
  .endif

  mov xdi, [xsi].pWorks
  .if xdi != NULL
    m2m dCount, [xsi].dThreads, eax
    .while dCount != 0
      invoke FftDoneWork, xdi
      add xdi, sizeof(FFT_WORK)
      dec dCount
    .endw
    invoke FftFree, addr [xsi].pWorks
  .endif

  .if [xsi].pCore != NULL
    invoke FftDoneCore, [xsi].pCore
    invoke FftFree, addr [xsi].pCore
  .endif
  invoke FftFree, addr [xsi].pChirp
  invoke FftFree, addr [xsi].pResponse
  mov [xsi].dThreads, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Init
; Purpose:    Initialize the FFT object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Size, see SetSize.
;             Arg3: Number of threads, see SetSize.
; Return:     Nothing. If it failed, dSize is 0 and dErrorCode is set.

Method FFTPow2_SCL.Init, uses xsi, pOwner:POINTER, dNewSize:DWORD, dNewThreads:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner
  OCall xsi.SetSize, dNewSize, dNewThreads
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.InitBluestein
; Purpose:    Prepare a transform whose size has a large prime factor.
; Arguments:  Arg1: Size.
;             Arg2: Transforms from this size on are split.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FFTPow2_SCL.InitBluestein, uses xbx xdi xsi, dTransform:DWORD, dSplitSize:DWORD
  local dConvolution:DWORD, dIndex:DWORD, dPeriod:DWORD, r4Factor:REAL4

  SetObject xsi
  ;Smallest size >= 2*N - 1 of the form (1, 3, 5, 9, 15)*2^n, n >= 3
  mov eax, dTransform
  lea ebx, [2*eax - 1]
  mov dConvolution, -1
  for Factor, <1, 3, 5, 9, 15>
    mov eax, 8*Factor
    .while eax < ebx
      shl eax, 1
    .endw
    .if eax < dConvolution
      mov dConvolution, eax
    .endif
  endm
  invoke FftInitCore, [xsi].pCore, [xsi].pKernel, dConvolution, dSplitSize
  .if eax == FALSE
    ExitMethod
  .endif

  mov eax, dTransform
  shl xax, $Log2(sizeof(FFT_COMPLEX))
  invoke FftAlloc, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov [xsi].pChirp, xax
  mov eax, dConvolution
  shl xax, $Log2(sizeof(FFT_COMPLEX))
  invoke FftAlloc, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov [xsi].pResponse, xax

  mov eax, dTransform
  shl eax, 1
  mov dPeriod, eax
  m2z dIndex
  mov xdi, [xsi].pChirp
  mov xbx, [xsi].pResponse
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dTransform
    mul eax                                             ;c(n) = exp(-2*pi*i*(n*n mod 2N)/2N)
    div dPeriod
    invoke FftPolar, edx, dPeriod
    fstp [xdi].FFT_COMPLEX.r4Re
    fst [xdi].FFT_COMPLEX.r4Im
    fchs
    mov eax, dIndex
    fst [xbx + sizeof(FFT_COMPLEX)*xax].FFT_COMPLEX.r4Im
    mov ecx, [xdi].FFT_COMPLEX.r4Re
    mov DWORD ptr [xbx + sizeof(FFT_COMPLEX)*xax].FFT_COMPLEX.r4Re, ecx
    .if eax != 0                                        ;Negative indices are at the end
      mov edx, dConvolution
      sub edx, eax
      fst [xbx + sizeof(FFT_COMPLEX)*xdx].FFT_COMPLEX.r4Im
      mov DWORD ptr [xbx + sizeof(FFT_COMPLEX)*xdx].FFT_COMPLEX.r4Re, ecx
    .endif
    fstp st(0)
    add xdi, sizeof(FFT_COMPLEX)
    inc dIndex
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.InitScratch
; Purpose:    Allocate the buffers that a thread needs to calculate a whole transform.
; Arguments:  Arg1: -> FFT_WORK.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method FFTPow2_SCL.InitScratch, uses xdi xsi, pWork:POINTER
  SetObject xsi
  mov xdi, pWork
  .if [xdi].FFT_WORK.pScratch == NULL
    invoke FftScratchSize, [xsi].pCore
    invoke FftAlloc, xax
    .if xax == NULL
      ExitMethod
    .endif
    mov [xdi].FFT_WORK.pScratch, xax
  .endif
  .if [xsi].dMethod == FFT_METHOD_BLUESTEIN && [xdi].FFT_WORK.pConvolution == NULL
    mov xax, [xsi].pCore
    mov eax, [xax].FFT_CORE.dSize
    shl xax, $Log2(sizeof(FFT_COMPLEX))
    invoke FftAlloc, xax
    .if xax == NULL
      ExitMethod
    .endif
    mov [xdi].FFT_WORK.pConvolution, xax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Load
; Purpose:    Load and initialize the object from a stream object.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     eax = Status code.

Method FFTPow2_SCL.Load, uses xbx xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo
  OCall pStream::Stream.BinRead32                       ;Size
  mov ebx, eax
  OCall pStream::Stream.BinRead32                       ;Number of threads
  .if ebx != 0
    OCall xsi.SetSize, ebx, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.SetSize
; Purpose:    Prepare the object for another size or number of threads.
; Arguments:  Arg1: Size, 1 .. FFT_MAX_SIZE. FFTPow2_xxx accept only powers of 2.
;             Arg2: Number of threads including the calling one, 1 .. FFT_MAX_THREADS.
;                   1 = no multithreading, 0 = number of logical processors.
; Return:     eax = TRUE if succeeded. Otherwise FALSE, dSize is 0 and dErrorCode is set.

Method FFTPow2_SCL.SetSize, uses xbx xdi xsi, dNewSize:DWORD, dNewThreads:DWORD
  local dSplitSize:DWORD, SysInfo:SYSTEM_INFO

  SetObject xsi
  OCall xsi.FreeAll

  mov eax, dNewSize
  lea ecx, [eax - 1]
  .if ecx >= FFT_MAX_SIZE
    OCall xsi.ErrorReport, NULL, FFT_ERR_SIZE
    xor eax, eax
    ExitMethod
  .endif
  and ecx, eax
  .if ecx != 0 && [xsi].dAnySize == FALSE
    OCall xsi.ErrorReport, NULL, FFT_ERR_SIZE
    xor eax, eax
    ExitMethod
  .endif

  .if dNewThreads == 0
    invoke GetSystemInfo, addr SysInfo
    m2m dNewThreads, SysInfo.dwNumberOfProcessors, eax
  .endif
  .if dNewThreads > FFT_MAX_THREADS
    mov dNewThreads, FFT_MAX_THREADS
  .endif
  mov dSplitSize, FFT_SPLIT_SIZE
  .if dNewThreads > 1
    mov dSplitSize, FFT_SPLIT_SIZE_MT
  .endif

  ;Tables
  invoke FftAlloc, sizeof(FFT_CORE)
  .if xax == NULL
    jmp @@Failed
  .endif
  mov [xsi].pCore, xax
  invoke FftIsSmooth, dNewSize
  .if eax != FALSE
    invoke FftInitCore, [xsi].pCore, [xsi].pKernel, dNewSize, dSplitSize
    test eax, eax
    jz @@Failed
    mov xax, [xsi].pCore
    mov ecx, FFT_METHOD_DIRECT
    .if [xax].FFT_CORE.dSplit != FALSE
      mov ecx, FFT_METHOD_SPLIT
    .endif
    mov [xsi].dMethod, ecx
  .else
    mov [xsi].dMethod, FFT_METHOD_BLUESTEIN
    OCall xsi.InitBluestein, dNewSize, dSplitSize
    test eax, eax
    jz @@Failed
  .endif

  ;Buffers of the threads
  mov eax, dNewThreads
  imul xax, xax, sizeof(FFT_WORK)
  invoke FftAlloc, xax
  .if xax == NULL
    jmp @@Failed
  .endif
  mov [xsi].pWorks, xax
  mov xdi, xax
  m2m [xsi].dThreads, dNewThreads, eax
  mov ebx, eax
  .while ebx != 0
    invoke FftInitWork, xdi, [xsi].pCore
    test eax, eax
    jz @@Failed
    add xdi, sizeof(FFT_WORK)
    dec ebx
  .endw
  OCall xsi.InitScratch, [xsi].pWorks
  test eax, eax
  jz @@Failed

  ;Threads
  .if dNewThreads > 1
    invoke FftAlloc, sizeof(FFT_POOL)
    .if xax == NULL
      jmp @@Failed
    .endif
    mov [xsi].pPool, xax
    mov xbx, xax
    m2m [xbx].FFT_POOL.dThreads, dNewThreads, eax
    invoke CreateSemaphore, NULL, 0, 2*FFT_MAX_THREADS, NULL
    test xax, xax
    jz @@Failed
    mov [xbx].FFT_POOL.hStart, xax
    invoke CreateEvent, NULL, FALSE, FALSE, NULL
    test xax, xax
    jz @@Failed
    mov [xbx].FFT_POOL.hReady, xax
    lea xbx, [xbx].FFT_POOL.hThreads
    mov xdi, [xsi].pWorks
    dec dNewThreads
    .while dNewThreads != 0
      add xdi, sizeof(FFT_WORK)
      m2m [xdi].FFT_WORK.pPool, [xsi].pPool, xax
      invoke CreateThread, NULL, 0, offset FftThreadProc, xdi, 0, NULL
      test xax, xax
      jz @@Failed
      mov [xbx], xax
      add xbx, sizeof(HANDLE)
      dec dNewThreads
    .endw
  .endif

  ;Bluestein: transform the conjugated chirp once, it includes the factor 1/M
  .if [xsi].dMethod == FFT_METHOD_BLUESTEIN
    fld1
    mov xax, [xsi].pCore
    fidiv [xax].FFT_CORE.dSize
    fstp REAL4 ptr dSplitSize
    invoke FftExecCore, [xsi].pCore, [xsi].pKernel, [xsi].pPool, [xsi].pWorks, [xsi].pResponse, 0, \
                        addr dSplitSize
  .endif
  m2m [xsi].dSize, dNewSize, eax
  mov eax, TRUE
  ExitMethod

@@Failed:
  OCall xsi.FreeAll
  OCall xsi.ErrorReport, NULL, FFT_ERR_RESOURCES
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FFTPow2_SCL.Store
; Purpose:    Store the object in a stream object.
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method FFTPow2_SCL.Store, uses xsi, pStream:$ObjPtr(Stream)
  SetObject xsi
  ACall xsi.Store, pStream
  OCall pStream::Stream.BinWrite32, [xsi].dSize
  OCall pStream::Stream.BinWrite32, [xsi].dThreads
MethodEnd

endif
