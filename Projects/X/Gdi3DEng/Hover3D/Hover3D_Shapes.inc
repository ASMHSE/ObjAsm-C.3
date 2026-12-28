; ==================================================================================================
; Title:      Hover3D_Shapes.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    Shape of the glider.
; Notes:      - A part (PART_xxx) is a D3Object made of the rows of HoverShapes: boxes with rounded
;               edges, cylinders, balls and crystals. They can be tapered and tilted. ShapeAdd is the
;               same code as in Maze3D_Models.inc.
;             - Units: meters. +z is the front, +y is up.
; ==================================================================================================


PART_HULL           equ   0
PART_FLAME          equ   1
PART_SHADOW         equ   2
PART_CRYSTAL        equ   3
PART_WAVE           equ   4                             ;Half width 1 m
PART_ARMOR          equ   5
PART_COUNT          equ   6

SHAPE_BOX           equ   0                             ;Ends at the bottom and at the top
SHAPE_CYL_X         equ   1                             ;Cylinder along the x axis
SHAPE_CYL_Y         equ   2
SHAPE_CYL_Z         equ   3
SHAPE_BALL          equ   4
SHAPE_GEM           equ   5                             ;6 sides with 2 points

SHAPE_MIRROR        equ   1                             ;The same shape on the left side (-x) too
SHAPE_NEAR          equ   2                             ;Only in the fine part
SHAPE_BOTH          equ   SHAPE_MIRROR or SHAPE_NEAR

SHAPE_MAX_POINTS    equ   12                            ;Corners of a cylinder and of a ball
SHAPE_BALL_STEPS    equ   6

HOVERSHAPE struc
  dPart         DWORD     ?
  r4X0          REAL4     ?
  r4Y0          REAL4     ?
  r4Z0          REAL4     ?
  r4X1          REAL4     ?
  r4Y1          REAL4     ?
  r4Z1          REAL4     ?
  r4Top         REAL4     ?                             ;Size of the end / size of the start
  dColor        DWORD     ?
  dShape        DWORD     ?                             ;SHAPE_xxx
  dFlags        DWORD     ?
  r4Edge        REAL4     ?                             ;Size of the rounded edges, less than half of the shape
  r4TiltX       REAL4     ?                             ;[degrees] around the middle, positive: top to the back
  r4TiltZ       REAL4     ?                             ;[degrees] positive: top to the left (-x)
HOVERSHAPE ends

.const
;                           Part           X0       Y0       Z0       X1       Y1       Z1      Top   Color             Shape         Flags         Edge    TiltX  TiltZ
HoverShapes     HOVERSHAPE {PART_HULL,   -0.5600,  -0.0200,  -2.0000,   0.5600,   0.6200,   0.9000,  0.96, $RGB(214, 52, 40), SHAPE_CYL_Z, 0,            0.0800,   0.0,   0.0}  ;Body
                HOVERSHAPE {PART_HULL,   -0.5400,   0.0000,   0.8800,   0.5400,   0.6000,   3.1000,  0.12, $RGB(214, 52, 40), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}  ;Nose
                HOVERSHAPE {PART_HULL,   -0.0900,   0.5800,  -1.6000,   0.0900,   0.7000,   0.0000,  1.00, $RGB(228,228,222), SHAPE_BOX,   0,            0.0300,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,   -0.3300,   0.3600,  -0.5500,   0.3300,   0.8600,   1.1500,  1.00, $RGB( 34, 58, 92), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}  ;Cockpit
                HOVERSHAPE {PART_HULL,   -0.3800,   0.4000,  -0.7500,   0.3800,   0.8000,  -0.4500,  1.00, $RGB( 46, 50, 60), SHAPE_CYL_Z, 0,            0.0500,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,    0.4200,   0.1000,  -1.5000,   1.4200,   0.2400,   0.3500,  1.00, $RGB(228,228,222), SHAPE_BOX,   SHAPE_MIRROR, 0.0400,   0.0,  -8.0}  ;Wings
                HOVERSHAPE {PART_HULL,    0.6200,   0.1300,  -0.9000,   1.2200,   0.2700,  -0.4500,  1.00, $RGB(214, 52, 40), SHAPE_BOX,   SHAPE_MIRROR, 0.0200,   0.0,  -8.0}
                HOVERSHAPE {PART_HULL,    1.1800,  -0.1800,  -2.1000,   1.8600,   0.4600,   0.5500,  1.00, $RGB( 96,106,122), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0700,   0.0,   0.0}  ;Engines
                HOVERSHAPE {PART_HULL,    1.2000,  -0.1600,   0.5300,   1.8400,   0.4400,   1.5500,  0.12, $RGB(214, 52, 40), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,    1.1300,  -0.2300,  -1.1500,   1.9100,   0.5100,  -0.8500,  1.00, $RGB(244,186, 50), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0500,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,    1.1300,  -0.2300,   0.0500,   1.9100,   0.5100,   0.2500,  1.00, $RGB( 46, 50, 60), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0500,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,    1.2800,  -0.0800,  -2.3600,   1.7600,   0.3600,  -2.0600,  1.20, $RGB( 26, 26, 30), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0300,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,   -0.3400,   0.0800,  -2.2800,   0.3400,   0.5600,  -1.9600,  1.10, $RGB( 26, 26, 30), SHAPE_CYL_Z, 0,            0.0300,   0.0,   0.0}
                HOVERSHAPE {PART_HULL,    1.4600,   0.4000,  -2.0500,   1.5800,   1.2200,  -1.0500,  0.55, $RGB(214, 52, 40), SHAPE_BOX,   SHAPE_MIRROR, 0.0300,  16.0,   0.0}  ;Fins
                HOVERSHAPE {PART_HULL,    0.2400,   0.2000,   1.5500,   0.9800,   0.2800,   2.0000,  1.00, $RGB(244,186, 50), SHAPE_BOX,   SHAPE_MIRROR, 0.0200,   0.0,  -6.0}  ;Front wings
                HOVERSHAPE {PART_FLAME,   1.4850,   0.1050,  -1.0000,   1.5550,   0.1750,   0.0000,  5.00, $RGB(120,214,255), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_FLAME,  -0.0300,   0.2900,  -0.8000,   0.0300,   0.3500,   0.0000,  7.00, $RGB(255,190, 90), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_SHADOW, -0.5200,   0.0000,  -2.0000,   0.5200,   0.0120,   1.9000,  1.00, $RGB( 52, 50, 54), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_SHADOW, -0.2600,   0.0000,   1.9000,   0.2600,   0.0120,   2.9000,  1.00, $RGB( 52, 50, 54), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_SHADOW, -1.4000,   0.0000,  -1.5000,   1.4000,   0.0120,   0.3500,  1.00, $RGB( 52, 50, 54), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_SHADOW,  1.2000,   0.0000,  -2.2000,   1.8400,   0.0120,   1.3000,  1.00, $RGB( 52, 50, 54), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_CRYSTAL, -0.7500,  -1.0000,  -0.7500,   0.7500,   1.0000,   0.7500,  1.00, $RGB(235,120,255), SHAPE_GEM,   0,            0.0000,   0.0,   0.0}  ;Extra
                HOVERSHAPE {PART_WAVE,   -1.0000,   0.1000,  -0.1200,   1.0000,   0.5000,   0.1200,  0.50, $RGB(110,225,255), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}  ;Pulse
                HOVERSHAPE {PART_ARMOR,   2.4600,   0.0100,  -0.2400,   2.9400,   0.4900,   0.2400,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_ARMOR,   1.1100,   0.0100,   2.0983,   1.5900,   0.4900,   2.5783,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_ARMOR,  -1.5900,   0.0100,   2.0983,  -1.1100,   0.4900,   2.5783,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_ARMOR,  -2.9400,   0.0100,  -0.2400,  -2.4600,   0.4900,   0.2400,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_ARMOR,  -1.5900,   0.0100,  -2.5783,  -1.1100,   0.4900,  -2.0983,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                HOVERSHAPE {PART_ARMOR,   1.1100,   0.0100,  -2.5783,   1.5900,   0.4900,  -2.0983,  1.00, $RGB(120,255,190), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
HOVER_SHAPES        equ   ($ - offset HoverShapes)/sizeof HOVERSHAPE

;Corners of a box: signs of u and v, 1 = moved in by the rounded edge
ShapeCorners    REAL4      1.0,  1.0, 0.0, 1.0
                REAL4      1.0,  1.0, 1.0, 0.0
                REAL4     -1.0,  1.0, 1.0, 0.0
                REAL4     -1.0,  1.0, 0.0, 1.0
                REAL4     -1.0, -1.0, 0.0, 1.0
                REAL4     -1.0, -1.0, 1.0, 0.0
                REAL4      1.0, -1.0, 1.0, 0.0
                REAL4      1.0, -1.0, 0.0, 1.0
ShapeGem        REAL4     0.0, 0.0,  0.25, 1.0,  0.7, 1.0,  1.0, 0.0    ;Place and size of the rings
r4ShDegree      REAL4     0.01745329
r4ShTwoPi       REAL4     6.28318531                    ;2*pi
r4ShCorner      REAL4     0.6                           ;Rounding of the long edges

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeAddFace
; Purpose:    Add a face to a D3Object, and the same face on the left side if needed.
; Arguments:  Arg1: -> D3Object.
;             Arg2-5: -> Corners, counterclockwise from outside. The last one can be NULL.
;             Arg6: Color.
;             Arg7: TRUE = add the mirrored face too.
; Return:     Nothing.

ShapeAddFace proc uses xbx xdi xsi, pObject:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pD:POINTER, \
                                    dColor:DWORD, dMirror:DWORD
  local Corner[4]:D3Vector

  .if pD == NULL
    OCall pObject::D3Object.AddTriangle, pA, pB, pC, dColor
  .else
    OCall pObject::D3Object.AddRectangle, pA, pB, pC, pD, dColor
  .endif
  .if dMirror != FALSE
    lea xbx, Corner
    for Item, <pA, pB, pC, pD>
      mov xcx, Item
      .if xcx != NULL
        movss xmm0, REAL4 ptr [xcx]
        xorps xmm1, xmm1
        subss xmm1, xmm0
        movss REAL4 ptr [xbx], xmm1
        m2m DWORD ptr [xbx + 4], DWORD ptr [xcx + 4], eax
        m2m DWORD ptr [xbx + 8], DWORD ptr [xcx + 8], eax
      .endif
      add xbx, sizeof D3Vector
    endm
    .if pD == NULL
      OCall pObject::D3Object.AddTriangle, addr Corner[2*12], addr Corner[1*12], addr Corner[0*12], dColor ;12 = D3Vector
    .else
      OCall pObject::D3Object.AddRectangle, addr Corner[3*12], addr Corner[2*12], addr Corner[1*12], addr Corner[0*12], dColor
    .endif
  .endif
  ret
ShapeAddFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeAdd
; Purpose:    Add a shape to a D3Object. The shape is made of rings of points along its axis.
; Arguments:  Arg1: -> D3Object.
;             Arg2: -> HOVERSHAPE.
;             Arg3: Factor of the size.
;             Arg4: Color.
;             Arg5: TRUE = fine, FALSE = simple.
; Return:     Nothing.

ShapeAdd proc uses xbx xdi xsi, pObject:POINTER, pShape:POINTER, r4Size:REAL4, dColor:DWORD, dFine:DWORD
  local Rings[2*SHAPE_MAX_POINTS]:D3Vector, r4Middle[3]:REAL4, r4Half[3]:REAL4, r4Point[3]:REAL4
  local r4SinX:REAL4, r4CosX:REAL4, r4SinZ:REAL4, r4CosZ:REAL4, r4Edge:REAL4, r4Long:REAL4
  local r4Place:REAL4, r4Wide:REAL4, r4In:REAL4, r4SizeU:REAL4, r4SizeV:REAL4, r4Angle:REAL4, r4Cut:REAL4
  local dAxisU:DWORD, dAxisV:DWORD, dAxis:DWORD, dPoints:DWORD, dRings:DWORD, dRing:DWORD
  local dOpen:DWORD, dOldOpen:DWORD, dMirror:DWORD, pNew:POINTER, pOld:POINTER, dValue:DWORD, pPoint1:POINTER, pPoint2:POINTER

  mov xsi, pShape
  mov eax, [xsi].HOVERSHAPE.dFlags
  and eax, SHAPE_MIRROR
  mov dMirror, eax
  .if dFine == FALSE
    test [xsi].HOVERSHAPE.dFlags, SHAPE_NEAR
    jnz @@Exit
  .endif

  ;Middle and half size
  xor ebx, ebx
  .while ebx < 3
    movss xmm0, [xsi + 4*xbx].HOVERSHAPE.r4X0
    movss xmm1, [xsi + 4*xbx].HOVERSHAPE.r4X1
    movss xmm2, xmm1
    addss xmm1, xmm0
    subss xmm2, xmm0
    mulss xmm1, r4TkHalf
    mulss xmm2, r4TkHalf
    mulss xmm1, r4Size
    mulss xmm2, r4Size
    movss r4Middle[4*xbx], xmm1
    movss r4Half[4*xbx], xmm2
    inc ebx
  .endw
  fld [xsi].HOVERSHAPE.r4TiltX
  fmul r4ShDegree
  fsincos
  fstp r4CosX
  fstp r4SinX
  fld [xsi].HOVERSHAPE.r4TiltZ
  fmul r4ShDegree
  fsincos
  fstp r4CosZ
  fstp r4SinZ
  xorps xmm0, xmm0
  .if dFine != FALSE
    movss xmm0, [xsi].HOVERSHAPE.r4Edge
    mulss xmm0, r4Size
  .endif
  movss r4Edge, xmm0

  ;Axis, u and v are the other two directions
  mov dAxis, 1
  .if [xsi].HOVERSHAPE.dShape == SHAPE_CYL_X
    mov dAxis, 0
  .elseif [xsi].HOVERSHAPE.dShape == SHAPE_CYL_Z
    mov dAxis, 2
  .endif
  mov eax, dAxis
  inc eax
  .if eax == 3
    xor eax, eax
  .endif
  mov dAxisU, eax
  inc eax
  .if eax == 3
    xor eax, eax
  .endif
  mov dAxisV, eax
  mov eax, dAxis
  movss xmm0, r4Half[4*xax]
  addss xmm0, xmm0
  movss r4Long, xmm0

  ;Number of rings and of points
  mov eax, [xsi].HOVERSHAPE.dShape
  .if eax == SHAPE_BALL
    mov ecx, SHAPE_BALL_STEPS/2 + 1
    .if dFine != FALSE
      mov ecx, SHAPE_BALL_STEPS + 1
    .endif
  .elseif eax == SHAPE_GEM
    mov ecx, 4
  .elseif r4Edge != 0
    mov ecx, 4
  .else
    mov ecx, 2
  .endif
  mov dRings, ecx
  .if eax == SHAPE_BOX
    mov ecx, 4
    .if r4Edge != 0
      mov ecx, 8
    .endif
  .elseif eax == SHAPE_GEM || dFine == FALSE
    mov ecx, 6                                          ;A simple shape has 6 corners
  .else
    mov ecx, SHAPE_MAX_POINTS
  .endif
  mov dPoints, ecx
  lea xax, Rings
  mov pOld, xax
  add xax, SHAPE_MAX_POINTS*sizeof D3Vector
  mov pNew, xax
  mov dOldOpen, FALSE

  mov dRing, 0
  .while TRUE
    mov eax, dRing
    .break .if eax >= dRings

    ;Place on the axis (0..1), size of the ring and how far it is moved in
    mov r4In, 0
    mov ecx, [xsi].HOVERSHAPE.dShape
    .if ecx == SHAPE_BALL
      mov ecx, dRings
      dec ecx
      mov dValue, ecx
      fldpi
      fimul dRing
      fidiv dValue
      fsincos
      fsubr r4TkOne
      fmul r4TkHalf
      fstp r4Place
      fstp r4Wide
      mov eax, dRing
      .if eax == 0 || eax == dValue
        mov r4Wide, 0
      .endif
    .elseif ecx == SHAPE_GEM
      lea xcx, ShapeGem
      m2m r4Place, DWORD ptr [xcx + 8*xax], edx
      m2m r4Wide, DWORD ptr [xcx + 8*xax + 4], edx
    .else
      m2m r4Wide, r4TkOne, ecx
      mov r4Place, 0                                    ;First ring
      inc eax
      .if eax == dRings                                 ;Last ring
        m2m r4Place, r4TkOne, ecx
      .endif
      .if r4Edge != 0
        .if eax == 1 || eax == 4
          m2m r4In, r4Edge, ecx
        .else
          movss xmm0, r4Edge
          divss xmm0, r4Long
          .if eax == 3
            movss xmm1, r4TkOne
            subss xmm1, xmm0
            movss xmm0, xmm1
          .endif
          movss r4Place, xmm0
        .endif
      .endif
    .endif
    m2m dOpen, r4Wide, eax                              ;0 = the ring is only a point

    ;Half size of the ring: Wide*(1 + (Top - 1)*Place)*Half - In
    movss xmm0, [xsi].HOVERSHAPE.r4Top
    subss xmm0, r4TkOne
    mulss xmm0, r4Place
    addss xmm0, r4TkOne
    mulss xmm0, r4Wide
    mov eax, dAxisU
    movss xmm1, r4Half[4*xax]
    mulss xmm1, xmm0
    subss xmm1, r4In
    movss r4SizeU, xmm1
    mov eax, dAxisV
    movss xmm1, r4Half[4*xax]
    mulss xmm1, xmm0
    subss xmm1, r4In
    movss r4SizeV, xmm1
    movss xmm0, r4Edge
    mulss xmm0, r4ShCorner
    movss r4Cut, xmm0

    mov xdi, pNew
    xor ebx, ebx
    .while ebx < dPoints
      mov eax, dAxis
      movss xmm0, r4Place
      subss xmm0, r4TkHalf
      mulss xmm0, r4Long
      movss r4Point[4*xax], xmm0
      .if [xsi].HOVERSHAPE.dShape == SHAPE_BOX
        mov ecx, ebx
        .if dPoints == 4
          add ecx, ecx
        .endif
        shl ecx, 4
        lea xdx, ShapeCorners
        add xdx, xcx
        movss xmm2, r4Cut
        movss xmm0, r4SizeU
        movss xmm1, REAL4 ptr [xdx + 8]
        mulss xmm1, xmm2
        subss xmm0, xmm1
        mulss xmm0, REAL4 ptr [xdx]
        mov eax, dAxisU
        movss r4Point[4*xax], xmm0
        movss xmm0, r4SizeV
        movss xmm1, REAL4 ptr [xdx + 12]
        mulss xmm1, xmm2
        subss xmm0, xmm1
        mulss xmm0, REAL4 ptr [xdx + 4]
        mov eax, dAxisV
        movss r4Point[4*xax], xmm0
      .else
        mov dValue, ebx
        fild dValue
        fadd r4TkHalf
        fmul r4ShTwoPi
        fidiv dPoints
        fsincos
        fmul r4SizeU
        mov eax, dAxisU
        fstp r4Point[4*xax]
        fmul r4SizeV
        mov eax, dAxisV
        fstp r4Point[4*xax]
      .endif

      ;Tilt around x, then around z
      movss xmm0, r4Point[4]
      movss xmm1, r4Point[8]
      movss xmm2, xmm0
      movss xmm3, xmm1
      mulss xmm0, r4CosX
      mulss xmm3, r4SinX
      subss xmm0, xmm3                                  ;y
      mulss xmm2, r4SinX
      mulss xmm1, r4CosX
      addss xmm1, xmm2                                  ;z
      addss xmm1, r4Middle[8]
      movss [xdi].D3Vector.r4Z, xmm1
      movss xmm1, r4Point[0]
      movss xmm2, xmm1
      movss xmm3, xmm0
      mulss xmm1, r4CosZ
      mulss xmm3, r4SinZ
      subss xmm1, xmm3
      addss xmm1, r4Middle[0]
      movss [xdi].D3Vector.r4X, xmm1
      mulss xmm2, r4SinZ
      mulss xmm0, r4CosZ
      addss xmm0, xmm2
      addss xmm0, r4Middle[4]
      movss [xdi].D3Vector.r4Y, xmm0
      add xdi, sizeof D3Vector
      inc ebx
    .endw

    ;Faces between this ring and the one before
    .if dRing != 0
      xor ebx, ebx
      .while ebx < dPoints
        imul eax, ebx, sizeof D3Vector
        lea ecx, [ebx + 1]
        .if ecx == dPoints
          xor ecx, ecx
        .endif
        imul ecx, ecx, sizeof D3Vector
        mov xdi, pOld
        lea xsi, [xdi + xcx]                            ;Next point, old ring
        add xdi, xax
        mov xdx, pNew
        add xax, xdx
        add xcx, xdx
        mov pPoint1, xax
        mov pPoint2, xcx
        .if dOldOpen == 0
          invoke ShapeAddFace, pObject, xsi, pPoint2, pPoint1, NULL, dColor, dMirror
        .elseif dOpen == 0
          invoke ShapeAddFace, pObject, xdi, xsi, pPoint1, NULL, dColor, dMirror
        .else
          invoke ShapeAddFace, pObject, xdi, xsi, pPoint2, pPoint1, dColor, dMirror
        .endif
        inc ebx
      .endw
      mov xsi, pShape
    .endif

    ;First or last ring: close the shape
    mov eax, dRing
    inc eax
    .if dOpen != 0 && (eax == 1 || eax == dRings)
      mov xdi, pNew
      mov ebx, dPoints
      sub ebx, 2
      .while ebx != 0
        add xdi, sizeof D3Vector
        lea xax, [xdi + sizeof D3Vector]
        mov pPoint1, xax
        .if dRing == 0
          invoke ShapeAddFace, pObject, pNew, pPoint1, xdi, NULL, dColor, dMirror
        .else
          invoke ShapeAddFace, pObject, pNew, xdi, pPoint1, NULL, dColor, dMirror
        .endif
        dec ebx
      .endw
    .endif

    m2m dOldOpen, dOpen, eax
    mov xax, pOld
    mov xcx, pNew
    mov pOld, xcx
    mov pNew, xax
    inc dRing
  .endw
@@Exit:
  ret
ShapeAdd endp
