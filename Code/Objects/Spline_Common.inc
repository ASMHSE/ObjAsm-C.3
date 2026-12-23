; ==================================================================================================
; Title:      Spline_Common.inc
; Author:     Leith Ketchell (July 2010), port and corrections G. Friedrich (December 2026)
; Version:    C.4.0
; Purpose:    Spline object: declaration and all methods. The procedures that depend on the
;             instruction set are called through a table (SPL_KERNEL).
; Notes:      Version C.4.0, December 2026
;               - Separated from Spline.inc. New methods CalcCurve and LerpPoints.
;
;             This file is included once for each version of the object by Spline_XXX.inc.
;             These files define before:
;               SPL_THIS:            Name of the object.
;               SPL_GetKernel Reg:   Macro that loads the address of the SPL_KERNEL table.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     Spline
; Purpose:    List of points with B-spline and Catmull-Rom interpolation. Don't create instances of
;             this object, it has no axes.

%Object &SPL_THIS&, &SPL_THIS&_ID, Real4Vector
  StaticMethod    Advance,            REAL8
  StaticMethod    CalcCurve,          POINTER, DWORD, DWORD
  StaticMethod    Init_Segment,       POINTER, POINTER, POINTER, POINTER
  StaticMethod    Init_TimeSpline,    REAL8, REAL8
  StaticMethod    Lerp,               REAL8
  StaticMethod    LerpPoints,         POINTER, DWORD
  StaticMethod    WalkPoints_First
  StaticMethod    WalkPoints_Next,    REAL8

  Private
  StaticMethod    AppendPoint,        POINTER           ;For descendants
  StaticMethod    ReplacePoint,       DWORD, POINTER    ;For descendants
  StaticMethod    SetSegment,         DWORD
  PrivateEnd

  DefineVariable  dAxes,              DWORD,      0     ;Coordinates per point, set by descendants
  DefineVariable  dCurve,             DWORD,      SPL_CATMULL_ROM   ;Curve type
  DefineVariable  bLooping,           BOOL,       FALSE ;TRUE = closed curve
  DefineVariable  Position,           DWORD,      0     ;Current segment = index of its first point
  DefineVariable  p1,                 POINTER,    NULL  ;Points of the current segment. SetSegment
  DefineVariable  p2,                 POINTER,    NULL  ;  needs them in this order
  DefineVariable  p3,                 POINTER,    NULL
  DefineVariable  p4,                 POINTER,    NULL
  DefineVariable  dValid,             DWORD,      SPL_NONE  ;Curve type of the coefficients
  DefineVariable  Coeff,              SPL_COEFF,  SPL_MAX_AXES dup({})
  DefineVariable  bFinished,          BOOL,       FALSE ;Advance has reached the end
  DefineVariable  fStartTime,         REAL8,      0.0   ;Start time of the current segment
  DefineVariable  fTimePerKeyframe,   REAL8,      0.0   ;Duration of a segment
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     Spline.Advance
; Purpose:    Calculate the point for a time. Init_TimeSpline must have been called before.
; Arguments:  Arg1: Current time. It must not decrease from call to call.
; Return:     eax = TRUE:  point on the FPU stack, see Lerp.
;             eax = FALSE: FPU stack unchanged.
;                          edx = 0: start time not yet reached.
;                          edx = 1: end of the curve reached. Closed curves have no end.

%Method &SPL_THIS&.Advance, uses xsi, fCurrentTime:REAL8
  local t:REAL8

  SetObject xsi
  fld [xsi].fTimePerKeyframe
  fstpReg eax                                           ;REAL4, can be compared like an integer
  .if [xsi].bFinished != FALSE || eax == 0 || eax > 7F800000h  ;End, zero, negative or NaN
    mov edx, 1
    xor eax, eax
    ExitMethod
  .endif

  fld fCurrentTime
  fsub [xsi].fStartTime
  fstpReg eax
  .ifBitSet eax, BIT31                                  ;Not yet started
    xor edx, edx
    xor eax, eax
    ExitMethod
  .endif

  .while TRUE
    fld fCurrentTime
    fsub [xsi].fStartTime
    fdiv [xsi].fTimePerKeyframe
    fstp t
    OCall xsi.WalkPoints_Next, t
    .break .if eax != FALSE
    .if edx != 0
      .if [xsi].bLooping == FALSE || [xsi].p1 == NULL
        mov [xsi].bFinished, TRUE
        .break
      .endif
    .endif
    fld [xsi].fStartTime                                ;Start time of the next segment
    fadd [xsi].fTimePerKeyframe
    fstp [xsi].fStartTime
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.AppendPoint (private)
; Purpose:    Insert a point at the end of the list.
; Arguments:  Arg1: -> Coordinates, dAxes REAL4.
; Return:     eax = TRUE if succeeded, otherwise FALSE (list unchanged).

%Method &SPL_THIS&.AppendPoint, uses xbx xdi xsi, pPoint:POINTER
  local dOldCount:DWORD

  SetObject xsi
  mov [xsi].p1, NULL                                    ;The items may move to another address
  m2m dOldCount, [xsi].dCount, eax
  mov xdi, pPoint
  mov ebx, [xsi].dAxes
  .while ebx != 0
    OCall xsi.Insert, REAL4 ptr [xdi]
    .if eax == FALSE
      m2m [xsi].dCount, dOldCount, ecx                  ;No incomplete points
      ExitMethod
    .endif
    add xdi, sizeof(REAL4)
    dec ebx
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.CalcCurve
; Purpose:    Calculate points of the whole curve, evenly spaced in each segment. This is much faster
;             than the WalkPoints methods.
; Arguments:  Arg1: -> Buffer for the points, dAxes REAL4 each (x, y or x, y, z).
;             Arg2: Size of the buffer in points.
;             Arg3: Steps per segment, > 0.
; Return:     eax = Number of written points. 0: nothing written.
;             edx = Number of points of the curve, segments*steps + 1. 0: less than 4 points or no
;                   steps. -1: too many points.
; Notes:      - Pass a buffer size of 0 to get the required size in edx.
;             - The end of a segment is the start of the next one and is only written once. The last
;               point of a closed curve is equal to the first one.
;             - The calculation is done with REAL8 values, only the results are REAL4.
;             - The position of the WalkPoints and Advance methods doesn't change.

%Method &SPL_THIS&.CalcCurve, uses xbx xdi xsi, pBuffer:POINTER, dMaxPoints:DWORD, dSteps:DWORD
  local dSegments:DWORD, dNeeded:DWORD, dBytes:DWORD, dOldPosition:DWORD, bOldActive:BOOL
  local pCoeffProc:PSPL_CoeffProc, pPointsProc:PSPL_PointsProc, Coeffs[SPL_MAX_AXES]:SPL_COEFF

  SetObject xsi
  xor eax, eax
  xor edx, edx
  .if dSteps == eax || [xsi].dAxes == eax
    ExitMethod
  .endif
  mov eax, [xsi].dCount
  div [xsi].dAxes                                       ;eax = number of points
  .if eax < 4
    xor eax, eax
    xor edx, edx
    ExitMethod
  .endif
  .if [xsi].bLooping == FALSE
    sub eax, 3
  .endif
  mov dSegments, eax
  mul dSteps
  .if edx != 0 || eax >= 7FFFFFFFh
    mov edx, -1
    xor eax, eax
    ExitMethod
  .endif
  inc eax
  mov dNeeded, eax
  .if eax > dMaxPoints || pBuffer == NULL
    mov edx, eax
    xor eax, eax
    ExitMethod
  .endif

  m2m dOldPosition, [xsi].Position, eax
  xor eax, eax
  .if [xsi].p1 != NULL
    inc eax
  .endif
  mov bOldActive, eax

  SPL_GetKernel xax
  m2m pCoeffProc, [xax].SPL_KERNEL.pCoeff, xcx
  .if [xsi].dAxes == 3
    m2m pPointsProc, [xax].SPL_KERNEL.pPoints3, xcx
  .else
    m2m pPointsProc, [xax].SPL_KERNEL.pPoints2, xcx
  .endif
  mov eax, dSteps
  imul eax, [xsi].dAxes
  shl eax, $Log2(sizeof(REAL4))
  mov dBytes, eax                                       ;BYTEs per segment

  mov xdi, pBuffer
  xor ebx, ebx
  .while ebx < dSegments
    OCall xsi.SetSegment, ebx
    invoke pCoeffProc, addr Coeffs, addr [xsi].p1, [xsi].dAxes, [xsi].dCurve
    inc ebx
    mov eax, dSteps
    .if ebx == dSegments
      inc eax                                           ;End of the curve
    .endif
    invoke pPointsProc, xdi, addr Coeffs, eax, dSteps
    mov eax, dBytes
    add xdi, xax
  .endw

  .if bOldActive != FALSE
    OCall xsi.SetSegment, dOldPosition
  .else
    mov [xsi].p1, NULL
  .endif
  mov eax, dNeeded
  mov edx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.Init_Segment
; Purpose:    Calculate the coefficients of a segment for the curve type dCurve.
; Arguments:  Arg1-4: -> 4 adjacent points, dAxes REAL4 each.
; Return:     Nothing.

%Method &SPL_THIS&.Init_Segment, uses xsi, pPoint1:POINTER, pPoint2:POINTER, \
                                          pPoint3:POINTER, pPoint4:POINTER
  local Points[4]:POINTER, pCoeffProc:PSPL_CoeffProc

  SetObject xsi
  mov [xsi].dValid, SPL_NONE                            ;WalkPoints_Next can't use these points
  m2m Points[0*sizeof(POINTER)], pPoint1, xax
  m2m Points[1*sizeof(POINTER)], pPoint2, xax
  m2m Points[2*sizeof(POINTER)], pPoint3, xax
  m2m Points[3*sizeof(POINTER)], pPoint4, xax
  SPL_GetKernel xax
  m2m pCoeffProc, [xax].SPL_KERNEL.pCoeff, xcx
  invoke pCoeffProc, addr [xsi].Coeff, addr Points, [xsi].dAxes, [xsi].dCurve
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.Init_TimeSpline
; Purpose:    Set the start time and the duration of a segment and go to the first segment.
; Arguments:  Arg1: Start time.
;             Arg2: Time per segment, must be positive.
; Return:     eax = TRUE if succeeded, FALSE if there are less than 4 points.

%Method &SPL_THIS&.Init_TimeSpline, uses xsi, fStart:REAL8, fDuration:REAL8
  SetObject xsi
  fld fStart
  fstp [xsi].fStartTime
  fld fDuration
  fstp [xsi].fTimePerKeyframe
  mov [xsi].bFinished, FALSE
  OCall xsi.WalkPoints_First
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.Lerp
; Purpose:    Calculate a point of the current segment.
; Arguments:  Arg1: Position on the segment, 0.0 to 1.0.
; Return:     Point on the FPU stack: st(1) = x, st(0) = y  or  st(2) = x, st(1) = y, st(0) = z.

%Method &SPL_THIS&.Lerp, uses xsi, t:REAL8
  SetObject xsi
  mov ecx, [xsi].dAxes
  lea xax, [xsi].Coeff
  .while ecx != 0
    fld [xax].SPL_COEFF.c3                              ;c0 + t*(c1 + t*(c2 + t*c3))
    fmul t
    fadd [xax].SPL_COEFF.c2
    fmul t
    fadd [xax].SPL_COEFF.c1
    fmul t
    fadd [xax].SPL_COEFF.c0
    add xax, sizeof(SPL_COEFF)
    dec ecx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.LerpPoints
; Purpose:    Calculate evenly spaced points of the segment that was passed to Init_Segment.
; Arguments:  Arg1: -> Buffer for dSteps + 1 points, dAxes REAL4 each (x, y or x, y, z).
;             Arg2: Steps, 1 to 7FFFFFFEh. The last point is the end of the segment.
; Return:     Nothing.

%Method &SPL_THIS&.LerpPoints, uses xsi, pBuffer:POINTER, dSteps:DWORD
  local pPointsProc:PSPL_PointsProc, dPoints:DWORD

  SetObject xsi
  mov eax, dSteps
  .if eax != 0 && eax < 7FFFFFFFh
    inc eax
    mov dPoints, eax
    SPL_GetKernel xax
    .if [xsi].dAxes == 3
      m2m pPointsProc, [xax].SPL_KERNEL.pPoints3, xcx
    .else
      m2m pPointsProc, [xax].SPL_KERNEL.pPoints2, xcx
    .endif
    invoke pPointsProc, pBuffer, addr [xsi].Coeff, dPoints, dSteps
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.ReplacePoint (private)
; Purpose:    Change the coordinates of a point.
; Arguments:  Arg1: Index of the point.
;             Arg2: -> Coordinates, dAxes REAL4.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

%Method &SPL_THIS&.ReplacePoint, uses xdi xsi, dIndex:DWORD, pPoint:POINTER
  SetObject xsi
  mov [xsi].dValid, SPL_NONE
  mov ecx, [xsi].dAxes
  mov edx, dIndex
  .if edx < [xsi].dCount                                ;Also prevents an overflow of imul
    imul edx, ecx
    .if edx < [xsi].dCount
      lea xdi, [sizeof(REAL4)*xdx]
      add xdi, [xsi].pItems
      mov xdx, pPoint
      .while ecx != 0
        m2m DWORD ptr [xdi], DWORD ptr [xdx], eax
        add xdi, sizeof(REAL4)
        add xdx, sizeof(REAL4)
        dec ecx
      .endw
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  OCall xsi.ErrorReport, NULL, VEC_INDEX_ERROR
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.SetSegment (private)
; Purpose:    Select a segment of the point list.
; Arguments:  Arg1: Index of the segment.
; Return:     eax = TRUE if the segment exists, otherwise FALSE (p1 to p4 are NULL).

%Method &SPL_THIS&.SetSegment, uses xbx xdi xsi, dSegment:DWORD
  SetObject xsi
  mov [xsi].dValid, SPL_NONE
  lea xdi, [xsi].p1
  xor ebx, ebx
  .if [xsi].dAxes != 0
    mov eax, [xsi].dCount
    xor edx, edx
    div [xsi].dAxes
    mov ebx, eax                                        ;ebx = number of points
  .endif

  .if ebx >= 4
    mov eax, dSegment
    mov edx, ebx                                        ;edx = number of segments
    .if [xsi].bLooping == FALSE
      sub edx, 3
    .endif
    .if eax < edx
      mov [xsi].Position, eax
      mov ecx, 4
      .repeat
        .if eax >= ebx
          sub eax, ebx                                  ;Closed curve: continue with the first point
        .endif
        mov edx, eax
        imul edx, [xsi].dAxes
        shl edx, $Log2(sizeof(REAL4))
        add xdx, [xsi].pItems
        mov [xdi], xdx
        add xdi, sizeof(POINTER)
        inc eax
        dec ecx
      .until ZERO?
      ExitMethod TRUE
    .endif
  .endif

  xor eax, eax
  mov [xsi].Position, eax
  mov ecx, 4
  .repeat
    mov [xdi], xax
    add xdi, sizeof(POINTER)
    dec ecx
  .until ZERO?
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.WalkPoints_First
; Purpose:    Go to the first segment of the point list.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, FALSE if there are less than 4 points.

%Method &SPL_THIS&.WalkPoints_First, uses xsi
  SetObject xsi
  OCall xsi.SetSegment, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Spline.WalkPoints_Next
; Purpose:    Calculate a point of the current segment or go to the next segment.
; Arguments:  Arg1: Position on the segment, 0.0 to 1.0. Bigger values select the next segment.
; Return:     eax = TRUE:  point on the FPU stack, see Lerp.
;             eax = FALSE: FPU stack unchanged.
;                          edx = 0: moved to the next segment, restart with t = 0.0.
;                          edx = 1: the list was at its end, moved to the first segment.

%Method &SPL_THIS&.WalkPoints_Next, uses xsi, t:REAL8
  SetObject xsi
  .if [xsi].p1 == NULL                                  ;No segment selected
    mov edx, 1
    xor eax, eax
    ExitMethod
  .endif

  fld1
  fsub t
  fstpReg eax
  .ifBitSet eax, BIT31                                  ;t > 1
    mov eax, [xsi].Position
    inc eax
    OCall xsi.SetSegment, eax
    .if eax != FALSE
      xor edx, edx
    .else
      OCall xsi.SetSegment, 0
      mov edx, 1
    .endif
    xor eax, eax
    ExitMethod
  .endif

  mov eax, [xsi].dCurve
  .if eax != [xsi].dValid
    OCall xsi.Init_Segment, [xsi].p1, [xsi].p2, [xsi].p3, [xsi].p4
    m2m [xsi].dValid, [xsi].dCurve, eax
  .endif
  OCall xsi.Lerp, t
  mov eax, TRUE
MethodEnd

endif
