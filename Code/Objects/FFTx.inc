; ==================================================================================================
; Title:      FFTx.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Fast Fourier Transform (FFT) and its inverse (iFFT) of complex REAL4 values.
;             Scalar (FPU), SSE2 and AVX code, with and without multithreading.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Inspired by the FFT object (2022), by the routines of Siekmanski
;                 (2015) and by the CUDA FFT demo. The code is new.
;
;             Objects:
;               FFTPow2_SCL, FFTPow2_SSE2, FFTPow2_AVX:  Speed. Only sizes that are powers of 2.
;               FFTAny_SCL, FFTAny_SSE2, FFTAny_AVX:     Flexibility. Any size, also prime numbers.
;             FFTPow2 and FFTAny are aliases, they depend on the CPU(...) option of SysSetup:
;               - CPU(AVX) or better selects the _AVX objects.
;               - CPU(SSE2) or better and all 64 bit targets select the _SSE2 objects.
;               - Otherwise the _SCL objects are selected.
;             All objects are always available with their own names. It is not checked if the CPU and
;             the operating system support AVX.
;
;             Definition:  y(k) = Sum(x(n)*exp(-2*pi*i*n*k/N)), the inverse has the sign +.
;             FFT_FLAG_NORMALIZE divides the result by N. An FFT followed by an iFFT returns the
;             original values if one of both calls is normalized.
;
;             Algorithm:
;               - Stockham autosort FFT, decimation in frequency. No bit reversal is necessary. The
;                 stages use the radices 8, 4, 2 (FFTPow2) and also 3, 5 and all prime numbers up
;                 to FFT_MAX_RADIX (FFTAny).
;               - Large transforms are split into N1 columns x N2 rows. FFT_BLOCK columns are
;                 processed at once in a buffer that fits into the cache. The blocks are
;                 distributed among the threads.
;               - Sizes with a larger prime factor use the algorithm of Bluestein: a convolution
;                 calculated with 3 FFTs of a size >= 2*N - 1. The first one is done by Init.
; ==================================================================================================


ifndef FFT_FLAG_INVERSE                                 ;Same values as in FFT.inc
  FFT_FLAG_INVERSE    equ   BIT00
  FFT_FLAG_NORMALIZE  equ   BIT01
endif

FFT_MAX_SIZE          equ   1 shl 27                    ;Largest transform
FFT_MAX_RADIX         equ   31                          ;Largest prime factor without Bluestein
FFT_MAX_THREADS       equ   64
FFT_MAX_STAGES        equ   28
FFT_BLOCK             equ   8                           ;Columns processed at once, 8 = 64 BYTEs
FFT_OUTER             equ   16                          ;Rows of the first table of outer factors
FFT_SPLIT_SIZE        equ   65536                       ;Transforms from this size on are split
FFT_SPLIT_SIZE_MT     equ   4096                        ;The same with more than one thread
FFT_BATCH_LIMIT       equ   65536                       ;CalcBatch: from this size on one after the other
FFT_CHUNK             equ   4096                        ;Values per task in simple loops

FFT_ERR_SIZE          equ   1001                        ;Size not supported by the object
FFT_ERR_RESOURCES     equ   1002                        ;Not enough memory, no threads

FFT_COMPLEX struct
  r4Re            REAL4     ?
  r4Im            REAL4     ?
FFT_COMPLEX ends

FFT_STAGE struct                                        ;Stage of a transform
  dRadix          DWORD     ?
  dGroups         DWORD     ?                           ;Remaining size after this stage
  dStride         DWORD     ?                           ;Product of the preceding radices
  dInPlace        DWORD     ?                           ;TRUE: source and destination can be the same
  pTwiddles       POINTER   ?
  pMatrix         POINTER   ?                           ;Sine and cosine table, odd radices only
  pProcs          POINTER   2 dup(?)                    ;Forward, inverse
FFT_STAGE ends
PFFT_STAGE typedef ptr FFT_STAGE

FFT_PLAN struct                                         ;Transform without splitting
  dSize           DWORD     ?
  dStages         DWORD     ?
  Stages          FFT_STAGE FFT_MAX_STAGES dup({})
FFT_PLAN ends
PFFT_PLAN typedef ptr FFT_PLAN

FFT_CORE struct
  dSize           DWORD     ?
  dSplit          DWORD     ?                           ;TRUE: N1 x N2
  PlanA           FFT_PLAN  {}                          ;N1, or the complete transform
  PlanB           FFT_PLAN  {}                          ;N2
  pInner          POINTER   ?                           ;Factors that connect both dimensions
  pOuterA         POINTER   ?
  pOuterB         POINTER   ?
  xBlockSize      XWORD     ?                           ;BYTEs per block of FFT_BLOCK rows, see Transpose
FFT_CORE ends
PFFT_CORE typedef ptr FFT_CORE

FFT_WORK struct                                         ;Buffers of a thread
  pPool           POINTER   ?
  pBuffer         POINTER   ?                           ;2 x FFT_BLOCK columns
  pOuter          POINTER   ?                           ;Outer factors of the current block
  pAux            POINTER   ?                           ;Odd radices
  pScratch        POINTER   ?                           ;Size of the transform
  pConvolution    POINTER   ?                           ;Bluestein
FFT_WORK ends
PFFT_WORK typedef ptr FFT_WORK

FFT_POOL struct
  dThreads        DWORD     ?                           ;Including the calling thread
  dQuit           DWORD     ?
  hStart          HANDLE    ?                           ;Semaphore, only used by sleeping threads
  hReady          HANDLE    ?                           ;Event, only used if the caller sleeps
  pTask           POINTER   ?                           ;Current job
  pJob            POINTER   ?
  dTasks          DWORD     ?
  dNext           DWORD     ?
  dActive         DWORD     ?                           ;Participations not finished yet
  dTickets        SDWORD    ?                           ;> 0: free participations, < 0: sleeping threads
  hThreads        HANDLE    FFT_MAX_THREADS dup(?)      ;Ends with 0
FFT_POOL ends
PFFT_POOL typedef ptr FFT_POOL

FFT_JOB struct
  pCore           POINTER   ?
  pKernel         POINTER   ?
  pSrc            POINTER   ?
  pDst            POINTER   ?
  pFactors        POINTER   ?
  dSize           DWORD     ?
  dInverse        DWORD     ?                           ;0 = forward, 1 = inverse
  r4Factor        REAL4     ?
FFT_JOB ends
PFFT_JOB typedef ptr FFT_JOB

FftStageProc      typedef proto :POINTER, :POINTER, :POINTER, :POINTER
FftTwiddleProc    typedef proto :POINTER, :POINTER, :POINTER, :DWORD
FftGatherProc     typedef proto :POINTER, :POINTER, :XWORD, :DWORD
FftScatterProc    typedef proto :POINTER, :POINTER, :XWORD, :DWORD, :POINTER
FftScaleProc      typedef proto :POINTER, :DWORD, :POINTER
FftTaskProc       typedef proto :POINTER, :DWORD, :POINTER
PFftStageProc     typedef ptr FftStageProc
PFftTwiddleProc   typedef ptr FftTwiddleProc
PFftGatherProc    typedef ptr FftGatherProc
PFftScatterProc   typedef ptr FftScatterProc
PFftScaleProc     typedef ptr FftScaleProc
PFftTaskProc      typedef ptr FftTaskProc

FFT_KERNEL struct                                       ;Procedures of an instruction set
  dWidth          DWORD     ?                           ;Complex numbers per register
  dReserved       DWORD     ?
  pNarrow         POINTER   ?                           ;-> FFT_KERNEL for smaller strides
  pFirst          POINTER   12 dup(?)                   ;Radix 2, 3, 4, 5, 8, odd; forward, inverse
  pPass           POINTER   12 dup(?)
  pBlockTwiddle   PFftTwiddleProc 2 dup(?)
  pMul            PFftTwiddleProc 2 dup(?)
  pGather         PFftGatherProc  ?
  pScatter        PFftScatterProc ?
  pTranspose      PFftGatherProc  ?
  pScale          PFftScaleProc   ?
FFT_KERNEL ends
PFFT_KERNEL typedef ptr FFT_KERNEL

externdef FftKernel_SCL:FFT_KERNEL
externdef FftKernel_SSE2:FFT_KERNEL
externdef FftKernel_AVX:FFT_KERNEL


if IMPLEMENT

; ==================================================================================================
;    Kernels
; ==================================================================================================

FFT_DATA segment align(32) readonly 'CONST'
align 32
Fft_NegOdd    DWORD     4 dup(0, 80000000h)
Fft_NegEven   DWORD     4 dup(80000000h, 0)
Fft_NegHalf   REAL4     8 dup(-0.5)
Fft_Sin60     REAL4     8 dup(0.86602540378443864676)
Fft_Sin45     REAL4     8 dup(0.70710678118654752440)
Fft_Cos72     REAL4     8 dup(0.30901699437494742410)
Fft_Cos144    REAL4     8 dup(-0.80901699437494742410)
Fft_Sin72     REAL4     8 dup(0.95105651629515357212)
Fft_Sin144    REAL4     8 dup(0.58778525229247312917)
Fft_r8NegHalf REAL8     -0.5
Fft_r8Sin60   REAL8     0.86602540378443864676
Fft_r8Cos72   REAL8     0.30901699437494742410
Fft_r8Cos144  REAL8     -0.80901699437494742410
Fft_r8Sin72   REAL8     0.95105651629515357212
Fft_r8Sin144  REAL8     0.58778525229247312917
Fft_r4One     REAL4     1.0
FFT_DATA ends

.code

%include &ObjPath&FFTx_SCL.inc

FFT_VW = 2
%include &ObjPath&FFTx_SIMD.inc
FftMakeAll SSE2, FftKernel_SCL

FFT_VW = 4
%include &ObjPath&FFTx_SIMD.inc
FftMakeAll AVX, FftKernel_SSE2

%include &ObjPath&FFTx_Core.inc

endif

%include &ObjPath&FFTx_Objects.inc
