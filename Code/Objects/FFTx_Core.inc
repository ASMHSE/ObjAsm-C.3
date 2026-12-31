; ==================================================================================================
; Title:      FFTx_Core.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Preparation, control and multithreading of the transforms.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code, the same for all instruction sets.
;             See FFTx.inc for the description of the algorithm.
; ==================================================================================================


; ==================================================================================================
;    Memory
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FftAlloc
; Purpose:    Allocate a cleared memory block that is aligned to 64 BYTEs.
; Arguments:  Arg1: Size in BYTEs.
; Return:     xax -> Memory block or NULL if failed.

align ALIGN_CODE
FftAlloc proc xSize:XWORD
  mov xax, xSize
  add xax, 64 + sizeof(POINTER)
  .if CARRY?
    xor eax, eax
    ret
  .endif
  MemAlloc xax, MEM_INIT_ZERO
  .if xax != NULL
    mov xcx, xax
    add xax, 63 + sizeof(POINTER)
    and xax, -64
    mov [xax - sizeof(POINTER)], xcx                    ;Address returned by the OS
  .endif
  ret
FftAlloc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftFree
; Purpose:    Free a memory block allocated with FftAlloc and set the pointer to NULL.
; Arguments:  Arg1: -> Pointer to the memory block, the pointer can be NULL.
; Return:     Nothing.

align ALIGN_CODE
FftFree proc ppMem:POINTER
  mov xcx, ppMem
  mov xax, [xcx]
  .if xax != NULL
    m2z POINTER ptr [xcx]
    mov xax, [xax - sizeof(POINTER)]
    MemFree xax
  .endif
  ret
FftFree endp

; ==================================================================================================
;    Preparation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FftPolar
; Purpose:    Calculate exp(-2*pi*i*Num/Den).
; Arguments:  Arg1: Num, 0 <= Num < Den.
;             Arg2: Den.
; Return:     st(0) = real part, st(1) = imaginary part.

align ALIGN_CODE
FftPolar proc dNum:DWORD, dDen:DWORD
  local dArg:SDWORD, dDiv:SDWORD

  mov eax, dNum
  mov ecx, dDen
  mov dDiv, ecx
  lea edx, [2*eax]
  .if edx > ecx                                         ;Small angles are more precise
    sub eax, ecx
  .endif
  neg eax
  mov dArg, eax
  fild dArg
  fadd st(0), st(0)
  fldpi
  fmulp st(1), st(0)
  fidiv dDiv
  fsincos                                               ;st(0) = cos, st(1) = sin
  ret
FftPolar endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftStoreFactors
; Purpose:    Store a twiddle factor in the format of the kernels.
; Arguments:  st(0) = real part, st(1) = imaginary part. They are removed.
;             Arg1: -> Destination of the real part.
;             Arg2: -> Destination of the imaginary part.
;             Arg3: Repetitions: (Re, Re), (-Im, Im).
; Return:     Nothing.

align ALIGN_CODE
FftStoreFactors proc pRe:POINTER, pIm:POINTER, dRepeat:DWORD
  mov xax, pRe
  mov xdx, pIm
  mov ecx, dRepeat
  .repeat
    fst REAL4 ptr [xax]
    fst REAL4 ptr [xax + 4]
    fxch st(1)
    fst REAL4 ptr [xdx + 4]
    fchs
    fst REAL4 ptr [xdx]
    fchs
    fxch st(1)
    add xax, 8
    add xdx, 8
    dec ecx
  .until ZERO?
  fstp st(0)
  fstp st(0)
  ret
FftStoreFactors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftPolarRow
; Purpose:    Store the values exp(-2*pi*i*k*Step/Size), k = 0 .. Count - 1.
; Arguments:  Arg1: -> Destination, FFT_COMPLEX.
;             Arg2: Count.
;             Arg3: Step, Count*Step <= Size.
;             Arg4: Size.
; Return:     Nothing.

align ALIGN_CODE
FftPolarRow proc uses xbx xdi pDst:POINTER, dCount:DWORD, dStep:DWORD, dSize:DWORD
  mov xdi, pDst
  xor ebx, ebx
  .while dCount != 0
    invoke FftPolar, ebx, dSize
    fstp [xdi].FFT_COMPLEX.r4Re
    fstp [xdi].FFT_COMPLEX.r4Im
    add ebx, dStep
    add xdi, sizeof(FFT_COMPLEX)
    dec dCount
  .endw
  ret
FftPolarRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftFactorize
; Purpose:    Find the radices of all stages.
; Arguments:  Arg1: Size, > 0.
;             Arg2: -> Array of FFT_MAX_STAGES DWORDs.
;             Arg3: Stride of the first stage.
;             Arg4: Complex numbers per register. The scalar code has no radix 8.
; Return:     eax = Number of stages or 0 if there is a prime factor greater than FFT_MAX_RADIX.

align ALIGN_CODE
FftFactorize proc uses xbx xdi xsi dSize:DWORD, pRadices:POINTER, dStride:DWORD, dWidth:DWORD
  local dCount:DWORD, dTwos:DWORD, dValue:DWORD

  mov xdi, pRadices
  xor esi, esi                                          ;esi = number of stages
  mov eax, dSize
  bsf ecx, eax
  mov dTwos, ecx
  shr eax, cl
  mov dValue, eax

  ;Powers of 2: 4 and 8 as far as possible, the scalar code uses only 4 and 2
  mov ebx, dTwos
  .while ebx != 0
    mov edx, 2                                          ;edx = Log2(radix)
    .if ebx == 1
      dec edx
    .elseif dWidth > 1
      mov eax, ebx                                      ;Remainder 0: radix 8, otherwise radix 4 first
      mov ecx, 3
      xor edx, edx
      div ecx
      mov ecx, edx
      mov edx, 2
      .if ecx == 0
        inc edx
      .endif
    .endif
    sub ebx, edx
    mov ecx, edx
    mov eax, 1
    shl eax, cl
    mov [xdi + sizeof(DWORD)*xsi], eax
    inc esi
  .endw

  ;Odd factors
  mov ebx, 5                                            ;5, 3, 7, 9, 11, ...
  .while dValue > 1
    mov eax, dValue
    xor edx, edx
    div ebx
    .if edx == 0
      mov dValue, eax
      mov [xdi + sizeof(DWORD)*xsi], ebx
      inc esi
    .elseif ebx == 5
      mov ebx, 3
    .elseif ebx == 3
      mov ebx, 7
    .else
      add ebx, 2
      .if ebx > FFT_MAX_RADIX
        xor eax, eax
        ret
      .endif
    .endif
  .endw

  ;Size 8: a single first stage would have only 1 group and there is no scalar radix 8
  .if dStride == 1 && dSize == 8 && esi == 1
    mov DWORD ptr [xdi], 4
    mov DWORD ptr [xdi + sizeof(DWORD)], 2
    inc esi
  .endif

  ;The second stage needs a stride of a whole register: begin with a radix >= 4, if possible
  .if dStride == 1 && esi > 1
    mov eax, [xdi]
    .if eax < 4
      mov ecx, 1
      .while ecx < esi
        mov edx, [xdi + sizeof(DWORD)*xcx]
        .if edx >= 4
          mov [xdi], edx
          mov [xdi + sizeof(DWORD)*xcx], eax
          .break
        .endif
        inc ecx
      .endw
    .endif
  .endif

  mov eax, esi
  ret
FftFactorize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftIsSmooth
; Purpose:    Check if a size has no prime factor greater than FFT_MAX_RADIX.
; Arguments:  Arg1: Size, > 0.
; Return:     eax = TRUE or FALSE.

align ALIGN_CODE
FftIsSmooth proc dSize:DWORD
  local dRadices[FFT_MAX_STAGES]:DWORD

  .if dSize == 1                                        ;No stages
    mov eax, TRUE
  .else
    invoke FftFactorize, dSize, addr dRadices, 1, 1
    .if eax != 0
      mov eax, TRUE
    .endif
  .endif
  ret
FftIsSmooth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftInitStage
; Purpose:    Select the kernel and create the tables of a stage.
; Arguments:  Arg1: -> FFT_STAGE. dRadix, dGroups and dStride are set.
;             Arg2: -> FFT_KERNEL.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

align ALIGN_CODE
FftInitStage proc uses xbx xdi xsi pStage:PFFT_STAGE, pKernel:PFFT_KERNEL
  local dWidth:DWORD, dSize:DWORD, dGroup:DWORD, dGroupEnd:DWORD, dIndex:DWORD, dLane:DWORD
  local dHalf:DWORD, dFirst:DWORD, dOdd:DWORD, dStep:DWORD, dTemp:DWORD

  mov xbx, pStage
  xor eax, eax
  .if [xbx].FFT_STAGE.dStride == 1
    inc eax
  .endif
  mov dFirst, eax

  ;Use the widest registers that fit
  mov xsi, pKernel
  mov ecx, [xbx].FFT_STAGE.dStride
  .if dFirst != 0
    mov ecx, [xbx].FFT_STAGE.dGroups
  .endif
  .while ecx < [xsi].FFT_KERNEL.dWidth
    mov xsi, [xsi].FFT_KERNEL.pNarrow
  .endw
  m2m dWidth, [xsi].FFT_KERNEL.dWidth, eax

  ;The kernel overlaps registers if the stride is no multiple of the width
  mov eax, [xbx].FFT_STAGE.dStride
  mov ecx, dWidth
  dec ecx
  xor edx, edx
  test eax, ecx
  setz dl
  mov [xbx].FFT_STAGE.dInPlace, edx

  ;Select the procedures
  m2z dOdd
  mov eax, [xbx].FFT_STAGE.dRadix
  .if eax == 8
    mov eax, 4
  .elseif eax <= 5
    sub eax, 2
  .else
    mov eax, 5
    inc dOdd
  .endif
  shl eax, $Log2(2*sizeof(POINTER))
  lea xcx, [xsi + xax].FFT_KERNEL.pPass
  .if dFirst != 0
    lea xcx, [xsi + xax].FFT_KERNEL.pFirst
  .endif
  m2m [xbx].FFT_STAGE.pProcs[0*sizeof(POINTER)], [xcx], xax
  m2m [xbx].FFT_STAGE.pProcs[1*sizeof(POINTER)], [xcx + sizeof(POINTER)], xax

  mov eax, [xbx].FFT_STAGE.dRadix
  mul [xbx].FFT_STAGE.dGroups
  mov dSize, eax                                        ;w = exp(-2*pi*i/dSize)

  ;Twiddle factors. Group 0 is left out if the kernel doesn't use it
  mov eax, [xbx].FFT_STAGE.dRadix
  dec eax
  mov ecx, [xbx].FFT_STAGE.dGroups
  .if dWidth == 1
    shl ecx, 3                                          ;1 x (Re, Im)
  .elseif dFirst != 0
    add ecx, dWidth
    shl ecx, 4                                          ;dWidth x (Re, Re), dWidth x (-Im, Im)
  .else
    shl ecx, 5                                          ;2 x (Re, Re), 2 x (-Im, Im)
  .endif
  imul xax, xcx
  invoke FftAlloc, xax
  .if xax == NULL
    ret
  .endif
  mov [xbx].FFT_STAGE.pTwiddles, xax
  mov xdi, xax

  .if dWidth > 1 && dFirst != 0
    m2z dGroup
    .while TRUE
      mov eax, [xbx].FFT_STAGE.dGroups
      sub eax, dWidth
      .if dGroup > eax                                  ;The last register overlaps the preceding one
        mov dGroup, eax
      .endif
      mov dIndex, 1
      .while TRUE
        mov eax, dIndex
        .break .if eax >= [xbx].FFT_STAGE.dRadix
        m2z dLane
        .while TRUE
          mov eax, dLane
          .break .if eax >= dWidth
          add eax, dGroup
          mul dIndex
          invoke FftPolar, eax, dSize
          mov eax, dLane
          lea xcx, [xdi + sizeof(FFT_COMPLEX)*xax]
          mov eax, dWidth
          lea xdx, [xcx + sizeof(FFT_COMPLEX)*xax]
          invoke FftStoreFactors, xcx, xdx, 1
          inc dLane
        .endw
        mov eax, dWidth
        shl eax, 4
        add xdi, xax
        inc dIndex
      .endw
      mov eax, dWidth
      add dGroup, eax
      mov eax, dGroup
      .break .if eax >= [xbx].FFT_STAGE.dGroups
    .endw

  .else
    xor eax, eax
    .if dOdd == 0
      inc eax
    .endif
    mov dGroup, eax
    .while TRUE
      mov eax, dGroup
      .break .if eax >= [xbx].FFT_STAGE.dGroups
      mov dIndex, 1
      .while TRUE
        mov eax, dIndex
        .break .if eax >= [xbx].FFT_STAGE.dRadix
        mul dGroup
        invoke FftPolar, eax, dSize
        .if dWidth == 1
          fstp [xdi].FFT_COMPLEX.r4Re
          fstp [xdi].FFT_COMPLEX.r4Im
          add xdi, sizeof(FFT_COMPLEX)
        .else
          lea xdx, [xdi + 16]
          invoke FftStoreFactors, xdi, xdx, 2
          add xdi, 32
        .endif
        inc dIndex
      .endw
      inc dGroup
    .endw
  .endif

  ;Matrix of odd radices: row j, column k: 4 x cos(2*pi*j*k/r), 4 x sin(2*pi*j*k/r)
  .if dOdd != 0
    mov eax, [xbx].FFT_STAGE.dRadix
    shr eax, 1
    mov dHalf, eax
    mul eax
    shl eax, 5
    invoke FftAlloc, xax
    .if xax == NULL
      ret
    .endif
    mov [xbx].FFT_STAGE.pMatrix, xax
    mov xdi, xax
    mov dIndex, 1
    .while TRUE
      mov eax, dIndex
      .break .if eax > dHalf
      mov dLane, 1
      .while TRUE
        mov eax, dLane
        .break .if eax > dHalf
        mul dIndex
        div [xbx].FFT_STAGE.dRadix
        invoke FftPolar, edx, [xbx].FFT_STAGE.dRadix
        fxch st(1)
        fchs                                            ;+sin
        for Offs, <0, 4, 8, 12>
          fst REAL4 ptr [xdi + 16 + Offs]
        endm
        fstp st(0)
        for Offs, <0, 4, 8, 12>
          fst REAL4 ptr [xdi + Offs]
        endm
        fstp st(0)
        add xdi, 32
        inc dLane
      .endw
      inc dIndex
    .endw
  .endif

  mov eax, TRUE
  ret
FftInitStage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftInitPlan
; Purpose:    Prepare a transform without splitting.
; Arguments:  Arg1: -> Cleared FFT_PLAN.
;             Arg2: -> FFT_KERNEL.
;             Arg3: Size.
;             Arg4: Stride of the first stage: 1, or FFT_BLOCK to transform the columns of a buffer.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

align ALIGN_CODE
FftInitPlan proc uses xbx xdi xsi pPlan:PFFT_PLAN, pKernel:PFFT_KERNEL, dSize:DWORD, dFirstStride:DWORD
  local dRadices[FFT_MAX_STAGES]:DWORD, dRest:DWORD, dStride:DWORD, dStages:DWORD

  mov xbx, pPlan
  mov eax, dSize
  mov [xbx].FFT_PLAN.dSize, eax
  mov dRest, eax
  m2m dStride, dFirstStride, eax
  mov xcx, pKernel
  mov eax, [xcx].FFT_KERNEL.dWidth
  invoke FftFactorize, dSize, addr dRadices, dFirstStride, eax
  mov dStages, eax
  lea xdi, [xbx].FFT_PLAN.Stages
  xor esi, esi
  .while esi < dStages
    mov ecx, dRadices[sizeof(DWORD)*xsi]
    mov [xdi].FFT_STAGE.dRadix, ecx
    mov eax, dRest
    xor edx, edx
    div ecx
    mov dRest, eax
    mov [xdi].FFT_STAGE.dGroups, eax
    mov eax, dStride
    mov [xdi].FFT_STAGE.dStride, eax
    mul ecx
    mov dStride, eax
    inc [xbx].FFT_PLAN.dStages                          ;FftDonePlan frees also incomplete stages
    invoke FftInitStage, xdi, pKernel
    .if eax == FALSE
      ret
    .endif
    add xdi, sizeof(FFT_STAGE)
    inc esi
  .endw
  mov eax, TRUE
  ret
FftInitPlan endp

align ALIGN_CODE
FftDonePlan proc uses xbx xdi pPlan:PFFT_PLAN
  mov xax, pPlan
  mov ebx, [xax].FFT_PLAN.dStages
  lea xdi, [xax].FFT_PLAN.Stages
  .while ebx != 0
    invoke FftFree, addr [xdi].FFT_STAGE.pTwiddles
    invoke FftFree, addr [xdi].FFT_STAGE.pMatrix
    add xdi, sizeof(FFT_STAGE)
    dec ebx
  .endw
  ret
FftDonePlan endp

FFT_BUFFER_GAP    equ   240h                            ;Different address bits 0..11, >= FFT_BLOCK rows

; --------------------------------------------------------------------------------------------------
; Procedure:  FftInitCore
; Purpose:    Prepare a transform whose size has no large prime factor.
; Arguments:  Arg1: -> Cleared FFT_CORE.
;             Arg2: -> FFT_KERNEL.
;             Arg3: Size.
;             Arg4: Transforms from this size on are split.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

align ALIGN_CODE
FftInitCore proc uses xbx xdi xsi pCore:PFFT_CORE, pKernel:PFFT_KERNEL, dSize:DWORD, dSplitSize:DWORD
  local dRows:DWORD, dCols:DWORD, dRow:DWORD, dCol:DWORD, dWidth:DWORD, dStep:DWORD

  mov xbx, pCore
  mov eax, dSize
  mov [xbx].FFT_CORE.dSize, eax
  .if eax < dSplitSize
    invoke FftInitPlan, addr [xbx].FFT_CORE.PlanA, pKernel, dSize, 1
    ret
  .endif

  ;N1 = largest divisor <= sqrt(N)
  mov [xbx].FFT_CORE.dSplit, TRUE
  fild dSize
  fsqrt
  fistp dRows
  mov eax, dRows
  mul eax
  .if eax > dSize
    dec dRows
  .endif
  .while TRUE
    mov eax, dSize
    xor edx, edx
    div dRows
    .break .if edx == 0
    dec dRows
  .endw
  mov dCols, eax

  invoke FftInitPlan, addr [xbx].FFT_CORE.PlanA, pKernel, dRows, FFT_BLOCK
  .if eax == FALSE
    ret
  .endif
  invoke FftInitPlan, addr [xbx].FFT_CORE.PlanB, pKernel, dCols, FFT_BLOCK
  .if eax == FALSE
    ret
  .endif

  ;The intermediate matrix consists of blocks with FFT_BLOCK rows of the result of the first part. Such
  ;a block is the input of a task of the second part. It is contiguous and already transposed.
  ;The gap between the blocks avoids that sizes that are powers of 2 use only a few cache sets
  mov eax, dCols
  add eax, FFT_BLOCK - 1
  and eax, -FFT_BLOCK
  imul xax, xax, FFT_BLOCK*sizeof(FFT_COMPLEX)
  add xax, FFT_BUFFER_GAP
  mov [xbx].FFT_CORE.xBlockSize, xax

  ;Element (row k, column n) is multiplied by w^(k*n), n = FFT_BLOCK*(FFT_OUTER*b + a) + q
  ;Inner table: w^(k*q), row k, column q. The SSE2 code needs separate real and imaginary parts
  mov xcx, pKernel
  m2m dWidth, [xcx].FFT_KERNEL.dWidth, eax
  mov eax, dRows
  imul xax, xax, 2*FFT_BLOCK*sizeof(FFT_COMPLEX)
  invoke FftAlloc, xax
  .if xax == NULL
    ret
  .endif
  mov [xbx].FFT_CORE.pInner, xax
  mov xdi, xax
  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= dRows
    m2z dCol
    .while dCol < FFT_BLOCK
      mov eax, dRow
      mul dCol
      invoke FftPolar, eax, dSize
      .if dWidth != 2
        fstp [xdi].FFT_COMPLEX.r4Re
        fstp [xdi].FFT_COMPLEX.r4Im
        add xdi, sizeof(FFT_COMPLEX)
      .else
        mov eax, dWidth
        lea xdx, [xdi + sizeof(FFT_COMPLEX)*xax]
        invoke FftStoreFactors, xdi, xdx, 1
        add xdi, sizeof(FFT_COMPLEX)
        inc dCol                                        ;Skip the imaginary parts after each register
        mov eax, dWidth
        dec eax
        and eax, dCol
        dec dCol
        .if eax == 0
          mov eax, dWidth
          lea xdi, [xdi + sizeof(FFT_COMPLEX)*xax]
        .endif
      .endif
      inc dCol
    .endw
    inc dRow
  .endw

  ;Outer table A: w^(k*FFT_BLOCK*a), a = 0 .. FFT_OUTER - 1
  mov eax, dRows
  shl eax, $Log2(sizeof(FFT_COMPLEX))
  mov xsi, xax                                          ;xsi = BYTEs per row
  imul xax, xax, FFT_OUTER
  invoke FftAlloc, xax
  .if xax == NULL
    ret
  .endif
  mov [xbx].FFT_CORE.pOuterA, xax
  mov xdi, xax
  m2z dCol
  .while dCol < FFT_OUTER
    mov eax, dCol
    shl eax, $Log2(FFT_BLOCK)
    .break .if eax >= dCols
    invoke FftPolarRow, xdi, dRows, eax, dSize
    add xdi, xsi
    inc dCol
  .endw

  ;Outer table B: w^(k*FFT_BLOCK*FFT_OUTER*b)
  mov eax, dCols
  add eax, FFT_BLOCK*FFT_OUTER - 1
  shr eax, $Log2(FFT_BLOCK*FFT_OUTER)
  imul xax, xsi
  invoke FftAlloc, xax
  .if xax == NULL
    ret
  .endif
  mov [xbx].FFT_CORE.pOuterB, xax
  mov xdi, xax
  m2z dStep
  .while TRUE
    mov eax, dStep
    .break .if eax >= dCols
    invoke FftPolarRow, xdi, dRows, eax, dSize
    add xdi, xsi
    add dStep, FFT_BLOCK*FFT_OUTER
  .endw

  mov eax, TRUE
  ret
FftInitCore endp

align ALIGN_CODE
FftDoneCore proc uses xbx pCore:PFFT_CORE
  mov xbx, pCore
  invoke FftDonePlan, addr [xbx].FFT_CORE.PlanA
  invoke FftDonePlan, addr [xbx].FFT_CORE.PlanB
  invoke FftFree, addr [xbx].FFT_CORE.pInner
  invoke FftFree, addr [xbx].FFT_CORE.pOuterA
  invoke FftFree, addr [xbx].FFT_CORE.pOuterB
  invoke MemZero, xbx, sizeof(FFT_CORE)
  ret
FftDoneCore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftScratchSize
; Purpose:    Calculate the size of the intermediate buffer of a transform.
; Arguments:  Arg1: -> FFT_CORE.
; Return:     xax = Size in BYTEs.

align ALIGN_CODE
FftScratchSize proc pCore:PFFT_CORE
  mov xcx, pCore
  .if [xcx].FFT_CORE.dSplit != FALSE
    mov eax, [xcx].FFT_CORE.PlanA.dSize
    add eax, FFT_BLOCK - 1
    shr eax, $Log2(FFT_BLOCK)                           ;The last block is always complete
    imul xax, [xcx].FFT_CORE.xBlockSize
  .else
    mov eax, [xcx].FFT_CORE.dSize
    shl xax, $Log2(sizeof(FFT_COMPLEX))
  .endif
  ret
FftScratchSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftInitWork
; Purpose:    Allocate the small buffers that each thread needs.
; Arguments:  Arg1: -> Cleared FFT_WORK.
;             Arg2: -> FFT_CORE.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

align ALIGN_CODE
FftInitWork proc uses xbx xdi pWork:PFFT_WORK, pCore:PFFT_CORE
  mov xbx, pWork
  mov xdi, pCore
  invoke FftAlloc, (FFT_MAX_RADIX + 1)*32
  mov [xbx].FFT_WORK.pAux, xax
  .if xax != NULL && [xdi].FFT_CORE.dSplit != FALSE
    mov eax, [xdi].FFT_CORE.PlanB.dSize                 ;N2 >= N1
    imul xax, xax, 2*FFT_BLOCK*sizeof(FFT_COMPLEX)
    add xax, 2*FFT_BUFFER_GAP                           ;Transpose reads up to FFT_BLOCK - 1 rows more
    invoke FftAlloc, xax
    mov [xbx].FFT_WORK.pBuffer, xax
    .if xax != NULL
      mov eax, [xdi].FFT_CORE.PlanA.dSize
      shl eax, $Log2(sizeof(FFT_COMPLEX))
      invoke FftAlloc, xax
      mov [xbx].FFT_WORK.pOuter, xax
    .endif
  .endif
  xor ecx, ecx
  .if xax != NULL
    inc ecx
  .endif
  mov eax, ecx
  ret
FftInitWork endp

align ALIGN_CODE
FftDoneWork proc uses xbx pWork:PFFT_WORK
  mov xbx, pWork
  invoke FftFree, addr [xbx].FFT_WORK.pBuffer
  invoke FftFree, addr [xbx].FFT_WORK.pOuter
  invoke FftFree, addr [xbx].FFT_WORK.pAux
  invoke FftFree, addr [xbx].FFT_WORK.pScratch
  invoke FftFree, addr [xbx].FFT_WORK.pConvolution
  ret
FftDoneWork endp

; ==================================================================================================
;    Threads
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FftDoTasks
; Purpose:    Execute the tasks of the current job until none is left.
; Arguments:  Arg1: -> FFT_POOL.
;             Arg2: -> FFT_WORK of the thread.
; Return:     Nothing.

align ALIGN_CODE
FftDoTasks proc uses xbx pPool:PFFT_POOL, pWork:PFFT_WORK
  local dTask:DWORD, pTask:PFftTaskProc

  mov xbx, pPool
  .while TRUE
    mov eax, 1
    lock xadd [xbx].FFT_POOL.dNext, eax
    .break .if eax >= [xbx].FFT_POOL.dTasks
    mov dTask, eax
    m2m pTask, [xbx].FFT_POOL.pTask, xax
    invoke pTask, [xbx].FFT_POOL.pJob, dTask, pWork
  .endw
  ret
FftDoTasks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftRelease
; Purpose:    Hand out participations in a job. The OS is only called for threads that sleep.
; Arguments:  Arg1: -> FFT_POOL.
;             Arg2: Number of participations.
; Return:     Nothing.

align ALIGN_CODE
FftRelease proc pPool:PFFT_POOL, dCount:DWORD
  mov xcx, pPool
  mov eax, dCount
  lock xadd [xcx].FFT_POOL.dTickets, eax
  neg eax                                               ;Number of sleeping threads
  .if SDWORD ptr eax > 0
    .if eax > dCount
      mov eax, dCount
    .endif
    mov xcx, [xcx].FFT_POOL.hStart
    invoke ReleaseSemaphore, xcx, eax, NULL
  .endif
  ret
FftRelease endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftTryAcquire
; Purpose:    Take a participation if there is one.
; Arguments:  Arg1: -> FFT_POOL.
; Return:     ecx = TRUE if succeeded, otherwise FALSE.

align ALIGN_CODE
FftTryAcquire proc pPool:PFFT_POOL
  mov xdx, pPool
  mov eax, [xdx].FFT_POOL.dTickets
  .while SDWORD ptr eax > 0
    lea ecx, [eax - 1]
    lock cmpxchg [xdx].FFT_POOL.dTickets, ecx
    .if ZERO?
      mov ecx, TRUE
      ret
    .endif
  .endw
  xor ecx, ecx
  ret
FftTryAcquire endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftThreadProc
; Purpose:    Worker thread. After a job it waits a moment actively, because the next one often
;             follows immediately, and sleeps then.
; Arguments:  Arg1: -> FFT_WORK.
; Return:     eax = 0.

FFT_SPIN_TICKS    equ   150000                          ;Active waiting in CPU clocks (TSC), about 40 us
FFT_SLEEP_FLAG    equ   40000000h                       ;dActive: the caller sleeps

align ALIGN_CODE
FftThreadProc proc uses xbx xdi xsi pWork:PFFT_WORK
  mov xsi, pWork
  mov xbx, [xsi].FFT_WORK.pPool
  .while TRUE
    rdtsc
    mov edi, eax
    .while TRUE
      invoke FftTryAcquire, xbx
      .break .if ecx != FALSE
      pause
      rdtsc
      sub eax, edi
      .if eax > FFT_SPIN_TICKS
        mov eax, -1
        lock xadd [xbx].FFT_POOL.dTickets, eax
        .if SDWORD ptr eax <= 0
          invoke WaitForSingleObject, [xbx].FFT_POOL.hStart, INFINITE
        .endif
        .break
      .endif
    .endw
    .break .if [xbx].FFT_POOL.dQuit != FALSE
    invoke FftDoTasks, xbx, xsi
    mov eax, -1
    lock xadd [xbx].FFT_POOL.dActive, eax
    .if eax == FFT_SLEEP_FLAG + 1                       ;The last one wakes the caller up
      invoke SetEvent, [xbx].FFT_POOL.hReady
    .endif
  .endw
  xor eax, eax
  ret
FftThreadProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftRun
; Purpose:    Execute all tasks of a job and wait until they are done.
; Arguments:  Arg1: -> FFT_POOL or NULL to use only the calling thread.
;             Arg2: -> FFT_WORK of the calling thread.
;             Arg3: -> Task procedure.
;             Arg4: -> FFT_JOB.
;             Arg5: Number of tasks.
; Return:     Nothing.

align ALIGN_CODE
FftRun proc uses xbx xsi pPool:PFFT_POOL, pWork:PFFT_WORK, pTask:POINTER, pJob:PFFT_JOB, dTasks:DWORD
  local pProc:PFftTaskProc

  mov xbx, pPool
  .if xbx == NULL || dTasks < 2
    m2m pProc, pTask, xax
    xor esi, esi
    .while esi < dTasks
      invoke pProc, pJob, esi, pWork
      inc esi
    .endw
    ret
  .endif

  m2m [xbx].FFT_POOL.pTask, pTask, xax
  m2m [xbx].FFT_POOL.pJob, pJob, xax
  mov eax, dTasks
  mov [xbx].FFT_POOL.dTasks, eax
  m2z [xbx].FFT_POOL.dNext
  .if eax > [xbx].FFT_POOL.dThreads
    mov eax, [xbx].FFT_POOL.dThreads
  .endif
  dec eax
  mov [xbx].FFT_POOL.dActive, eax
  invoke FftRelease, xbx, eax
  invoke FftDoTasks, xbx, pWork

  ;Take back what no thread has started yet, there is nothing left to do
  .while TRUE
    invoke FftTryAcquire, xbx
    .break .if ecx == FALSE
    lock dec [xbx].FFT_POOL.dActive
  .endw

  rdtsc
  mov esi, eax
  .while [xbx].FFT_POOL.dActive != 0
    pause
    rdtsc
    sub eax, esi
    .if eax > FFT_SPIN_TICKS
      mov eax, FFT_SLEEP_FLAG
      lock xadd [xbx].FFT_POOL.dActive, eax
      .if eax != 0
        invoke WaitForSingleObject, [xbx].FFT_POOL.hReady, INFINITE
      .endif
      .break
    .endif
  .endw
  ret
FftRun endp

; ==================================================================================================
;    Transforms
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FftExecPlan
; Purpose:    Calculate a transform without splitting.
; Arguments:  Arg1: -> FFT_PLAN.
;             Arg2: -> Data.
;             Arg3: -> Buffer of the same size.
;             Arg4: 0 = forward, 1 = inverse.
;             Arg5: -> Auxiliar buffer.
;             Arg6: TRUE: the result must be in Data.
; Return:     xax -> Result: Arg2 or Arg3.

align ALIGN_CODE
FftExecPlan proc uses xbx xdi xsi pPlan:PFFT_PLAN, pData:POINTER, pBuffer:POINTER, dInverse:DWORD, pAux:POINTER, dForce:DWORD
  local dRest:DWORD, xProc:XWORD, pProc:PFftStageProc

  mov xbx, pPlan
  m2m dRest, [xbx].FFT_PLAN.dStages, eax
  lea xbx, [xbx].FFT_PLAN.Stages
  mov eax, dInverse
  lea xax, [sizeof(POINTER)*xax]
  mov xProc, xax
  mov xsi, pData
  mov xdi, pBuffer
  .while dRest != 0
    .if dRest == 1 && dForce != FALSE && [xbx].FFT_STAGE.dInPlace != FALSE
      .if xsi == pData
        mov xdi, xsi                                    ;The last stage can work in place
      .endif
    .endif
    mov xax, xProc
    mov xax, [xbx + xax].FFT_STAGE.pProcs
    mov pProc, xax
    invoke pProc, xbx, xsi, xdi, pAux
    xchg xsi, xdi                                       ;xsi -> result
    add xbx, sizeof(FFT_STAGE)
    dec dRest
  .endw
  .if dForce != FALSE && xsi != pData
    mov xax, pPlan
    mov ecx, [xax].FFT_PLAN.dSize
    shl ecx, 1                                          ;DWORDs
    mov xdi, pData
    rep movsd
    mov xsi, pData
  .endif
  mov xax, xsi
  ret
FftExecPlan endp

; --------------------------------------------------------------------------------------------------
; Procedures: FftGatherPart, FftScatterPart
; Purpose:    Same as the kernel procedures Gather and Scatter, but for less than FFT_BLOCK columns.
; Arguments:  See Fft_SCL_Gather and Fft_SCL_Scatter. Last argument: number of columns.
; Return:     Nothing.

align ALIGN_CODE
FftGatherPart proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD, dCols:DWORD
  mov xbx, pSrc
  mov xdi, pDst
  .while dRows != 0
    mov xsi, xbx
    mov ecx, dCols
    shl ecx, 1
    rep movsd
    mov ecx, FFT_BLOCK
    sub ecx, dCols
    shl ecx, 1
    xor eax, eax
    rep stosd
    add xbx, xStep
    dec dRows
  .endw
  ret
FftGatherPart endp

align ALIGN_CODE
FftScatterPart proc uses xbx pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD, pFactor:POINTER, dCols:DWORD
  mov xax, pFactor
  fld REAL4 ptr [xax]
  shl dCols, 1
  mov xbx, pSrc
  mov xdx, pDst
  .while dRows != 0
    xor ecx, ecx
    .while ecx < dCols
      fld REAL4 ptr [xbx + sizeof(REAL4)*xcx]
      fmul st(0), st(1)
      fstp REAL4 ptr [xdx + sizeof(REAL4)*xcx]
      inc ecx
    .endw
    add xbx, FFT_BLOCK*sizeof(FFT_COMPLEX)
    add xdx, xStep
    dec dRows
  .endw
  fstp st(0)
  ret
FftScatterPart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftTaskColumns
; Purpose:    First part of a split transform: transform FFT_BLOCK columns, multiply them by the
;             connecting factors and store them as rows of the intermediate matrix.
; Arguments:  Arg1: -> FFT_JOB.
;             Arg2: Index of the block.
;             Arg3: -> FFT_WORK of the thread.
; Return:     Nothing.

align ALIGN_CODE
FftTaskColumns proc uses xbx xdi xsi pJob:POINTER, dTask:DWORD, pWork:POINTER
  local pCore:PFFT_CORE, pKernel:PFFT_KERNEL, dRows:DWORD, dCols:DWORD, pResult:POINTER
  local pFirst:POINTER, xStep:XWORD, pSecond:POINTER, xInverse:XWORD, pFactorA:POINTER
  local pGather:PFftGatherProc, pTwiddle:PFftTwiddleProc

  mov xbx, pJob
  mov xdi, pWork
  mov xsi, [xbx].FFT_JOB.pCore
  mov pCore, xsi
  m2m pKernel, [xbx].FFT_JOB.pKernel, xax
  m2m dRows, [xsi].FFT_CORE.PlanA.dSize, eax
  mov eax, [xbx].FFT_JOB.dInverse
  shl eax, $Log2(sizeof(POINTER))
  mov xInverse, xax

  ;Read the columns
  mov eax, dTask
  shl eax, $Log2(FFT_BLOCK)
  mov ecx, [xsi].FFT_CORE.PlanB.dSize
  lea xdx, [sizeof(FFT_COMPLEX)*xcx]
  mov xStep, xdx
  sub ecx, eax
  mov dCols, ecx
  shl xax, $Log2(sizeof(FFT_COMPLEX))
  add xax, [xbx].FFT_JOB.pSrc
  mov pFirst, xax
  .if dCols >= FFT_BLOCK
    mov xcx, pKernel
    m2m pGather, [xcx].FFT_KERNEL.pGather, xax
    invoke pGather, [xdi].FFT_WORK.pBuffer, pFirst, xStep, dRows
  .else
    invoke FftGatherPart, [xdi].FFT_WORK.pBuffer, pFirst, xStep, dRows, dCols
  .endif

  ;Transform
  mov eax, dRows
  imul xax, xax, FFT_BLOCK*sizeof(FFT_COMPLEX)
  add xax, [xdi].FFT_WORK.pBuffer
  add xax, FFT_BUFFER_GAP
  mov pSecond, xax
  invoke FftExecPlan, addr [xsi].FFT_CORE.PlanA, [xdi].FFT_WORK.pBuffer, pSecond, \
                      [xbx].FFT_JOB.dInverse, [xdi].FFT_WORK.pAux, FALSE
  mov pResult, xax

  ;Outer factors of this block = factors A*factors B
  mov eax, dRows
  shl eax, $Log2(sizeof(FFT_COMPLEX))
  mov ecx, dTask
  mov edx, ecx
  and ecx, FFT_OUTER - 1
  shr edx, $Log2(FFT_OUTER)
  imul xcx, xax
  imul xdx, xax
  add xcx, [xsi].FFT_CORE.pOuterA
  add xdx, [xsi].FFT_CORE.pOuterB
  mov pFactorA, xcx
  mov pFirst, xdx
  mov xax, pKernel
  m2m pTwiddle, [xax].FFT_KERNEL.pMul[0], xcx
  invoke pTwiddle, [xdi].FFT_WORK.pOuter, pFactorA, pFirst, dRows

  mov xax, pKernel
  add xax, xInverse
  m2m pTwiddle, [xax].FFT_KERNEL.pBlockTwiddle[0], xcx
  invoke pTwiddle, pResult, [xsi].FFT_CORE.pInner, [xdi].FFT_WORK.pOuter, dRows

  ;Store one tile in each block of the intermediate matrix
  mov eax, dTask
  imul xax, xax, FFT_BLOCK*FFT_BLOCK*sizeof(FFT_COMPLEX)
  add xax, [xbx].FFT_JOB.pDst
  mov pFirst, xax
  mov xax, pKernel
  m2m pGather, [xax].FFT_KERNEL.pTranspose, xcx
  invoke pGather, pFirst, pResult, [xsi].FFT_CORE.xBlockSize, dRows
  ret
FftTaskColumns endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftTaskRows
; Purpose:    Second part of a split transform: transform FFT_BLOCK columns of the intermediate matrix
;             and store them as columns of the result.
; Arguments:  Arg1: -> FFT_JOB.
;             Arg2: Index of the block.
;             Arg3: -> FFT_WORK of the thread.
; Return:     Nothing.

align ALIGN_CODE
FftTaskRows proc uses xbx xdi xsi pJob:POINTER, dTask:DWORD, pWork:POINTER
  local pKernel:PFFT_KERNEL, dRows:DWORD, dCols:DWORD, pResult:POINTER
  local xOffset:XWORD, pFirst:POINTER, xStep:XWORD, pScatter:PFftScatterProc

  mov xbx, pJob
  mov xdi, pWork
  mov xsi, [xbx].FFT_JOB.pCore
  m2m pKernel, [xbx].FFT_JOB.pKernel, xax
  m2m dRows, [xsi].FFT_CORE.PlanB.dSize, eax
  mov eax, dTask
  shl eax, $Log2(FFT_BLOCK)
  mov ecx, [xsi].FFT_CORE.PlanA.dSize
  lea xdx, [sizeof(FFT_COMPLEX)*xcx]
  mov xStep, xdx
  sub ecx, eax
  mov dCols, ecx
  shl xax, $Log2(sizeof(FFT_COMPLEX))
  mov xOffset, xax

  ;The block with the input is not needed any more later, so it is also a buffer
  mov eax, dTask
  imul xax, [xsi].FFT_CORE.xBlockSize
  add xax, [xbx].FFT_JOB.pDst
  mov pFirst, xax
  invoke FftExecPlan, addr [xsi].FFT_CORE.PlanB, pFirst, [xdi].FFT_WORK.pBuffer, \
                      [xbx].FFT_JOB.dInverse, [xdi].FFT_WORK.pAux, FALSE
  mov pResult, xax

  mov xax, xOffset
  add xax, [xbx].FFT_JOB.pSrc
  mov pFirst, xax
  .if dCols >= FFT_BLOCK
    mov xax, pKernel
    m2m pScatter, [xax].FFT_KERNEL.pScatter, xcx
    invoke pScatter, pFirst, pResult, xStep, dRows, addr [xbx].FFT_JOB.r4Factor
  .else
    invoke FftScatterPart, pFirst, pResult, xStep, dRows, addr [xbx].FFT_JOB.r4Factor, dCols
  .endif
  ret
FftTaskRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftExecCore
; Purpose:    Calculate a transform whose size has no large prime factor.
; Arguments:  Arg1: -> FFT_CORE.
;             Arg2: -> FFT_KERNEL.
;             Arg3: -> FFT_POOL or NULL to use only the calling thread.
;             Arg4: -> FFT_WORK of the calling thread.
;             Arg5: -> Data, replaced by the result.
;             Arg6: 0 = forward, 1 = inverse.
;             Arg7: -> Factor (REAL4), the result is multiplied by it.
; Return:     Nothing.

align ALIGN_CODE
FftExecCore proc uses xbx xdi pCore:PFFT_CORE, pKernel:PFFT_KERNEL, pPool:PFFT_POOL, pWork:PFFT_WORK, pData:POINTER, dInverse:DWORD, pFactor:POINTER
  local Job:FFT_JOB, pScale:PFftScaleProc

  mov xbx, pCore
  mov xdi, pWork
  .if [xbx].FFT_CORE.dSplit != FALSE
    mov Job.pCore, xbx
    m2m Job.pKernel, pKernel, xax
    m2m Job.pSrc, pData, xax
    m2m Job.pDst, [xdi].FFT_WORK.pScratch, xax
    m2m Job.dInverse, dInverse, eax
    mov xax, pFactor
    mov eax, [xax]
    mov DWORD ptr Job.r4Factor, eax
    mov eax, [xbx].FFT_CORE.PlanB.dSize
    add eax, FFT_BLOCK - 1
    shr eax, $Log2(FFT_BLOCK)
    invoke FftRun, pPool, xdi, offset FftTaskColumns, addr Job, eax
    mov eax, [xbx].FFT_CORE.PlanA.dSize
    add eax, FFT_BLOCK - 1
    shr eax, $Log2(FFT_BLOCK)
    invoke FftRun, pPool, xdi, offset FftTaskRows, addr Job, eax
  .else
    invoke FftExecPlan, addr [xbx].FFT_CORE.PlanA, pData, [xdi].FFT_WORK.pScratch, dInverse, \
                        [xdi].FFT_WORK.pAux, TRUE
    mov xax, pFactor
    .if DWORD ptr [xax] != 3F800000h                    ;1.0
      mov xax, pKernel
      m2m pScale, [xax].FFT_KERNEL.pScale, xcx
      invoke pScale, pData, [xbx].FFT_CORE.dSize, pFactor
    .endif
  .endif
  ret
FftExecCore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftTaskMul
; Purpose:    Multiply FFT_CHUNK complex numbers by complex factors.
; Arguments:  Arg1: -> FFT_JOB. dSize = number of values of the whole job.
;             Arg2: Index of the chunk.
;             Arg3: -> FFT_WORK of the thread, not used.
; Return:     Nothing.

align ALIGN_CODE
FftTaskMul proc uses xbx xdi xsi pJob:POINTER, dTask:DWORD, pWork:POINTER
  local dCount:DWORD, pFactors:POINTER, pTwiddle:PFftTwiddleProc

  mov xbx, pJob
  mov eax, dTask
  shl eax, $Log2(FFT_CHUNK)
  mov ecx, [xbx].FFT_JOB.dSize
  sub ecx, eax
  .if ecx > FFT_CHUNK
    mov ecx, FFT_CHUNK
  .endif
  mov dCount, ecx
  shl xax, $Log2(sizeof(FFT_COMPLEX))
  mov xsi, [xbx].FFT_JOB.pSrc
  mov xdi, [xbx].FFT_JOB.pDst
  add xsi, xax
  add xdi, xax
  add xax, [xbx].FFT_JOB.pFactors
  mov pFactors, xax
  mov eax, [xbx].FFT_JOB.dInverse
  shl eax, $Log2(sizeof(POINTER))
  add xax, [xbx].FFT_JOB.pKernel
  m2m pTwiddle, [xax].FFT_KERNEL.pMul[0], xcx
  invoke pTwiddle, xdi, xsi, pFactors, dCount
  ret
FftTaskMul endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FftMul
; Purpose:    Multiply complex numbers by complex factors: D = S*F or S*conj(F).
; Arguments:  Arg1: -> FFT_KERNEL.
;             Arg2: -> FFT_POOL or NULL to use only the calling thread.
;             Arg3: -> Destination.
;             Arg4: -> Source.
;             Arg5: -> Factors.
;             Arg6: Number of values.
;             Arg7: 0 = F, 1 = conj(F).
; Return:     Nothing.

align ALIGN_CODE
FftMul proc pKernel:PFFT_KERNEL, pPool:PFFT_POOL, pDst:POINTER, pSrc:POINTER, pFactors:POINTER, dCount:DWORD, dConjugate:DWORD
  local Job:FFT_JOB

  m2m Job.pKernel, pKernel, xax
  m2m Job.pSrc, pSrc, xax
  m2m Job.pDst, pDst, xax
  m2m Job.pFactors, pFactors, xax
  m2m Job.dInverse, dConjugate, eax
  mov eax, dCount
  mov Job.dSize, eax
  add eax, FFT_CHUNK - 1
  shr eax, $Log2(FFT_CHUNK)
  invoke FftRun, pPool, NULL, offset FftTaskMul, addr Job, eax
  ret
FftMul endp
