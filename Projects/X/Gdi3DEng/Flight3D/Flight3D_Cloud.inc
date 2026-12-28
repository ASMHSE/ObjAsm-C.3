; ==================================================================================================
; Title:      Flight3D_Cloud.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Clouds with a real volume. The plane can fly around, through and above them.
; Notes:      - The clouds are a box of 256 x 32 x 256 cells of 40 m, repeated after 10.24 km.
;               Clouds.jpg (see Res\Flight3D_Pictures.c) contains a value for each cell. The chosen
;               weather is only a limit: the cells above it belong to a cloud.
;             - Choose calculates the density of the cells, the light of the sun that reaches them, the
;               shadows on the ground and a table with the distances to the next cloud. A view through
;               clear air needs only a few steps with it.
;             - CloudRows follows the views through the box, one for 4 x 4 pixels. Per picture only
;               each fourth view is calculated again, the others are taken from the picture before and
;               moved to their new place. CloudMixRow puts the result on the finished landscape.
;             - The threads of FlightLight do the work. The work memory is a part of LIGHTCTX.
; ==================================================================================================


FlightCloudID       equ   900051                        ;Used only in this application

CLOUD_SIZE          equ   256                           ;Cells in x and z
CLOUD_HIGH          equ   32                            ;Cells in y
CLOUD_ROW           equ   (CLOUD_SIZE + 1)*2            ;BYTEs: density and light. The first cells are repeated
CLOUD_LAYER         equ   CLOUD_ROW*(CLOUD_SIZE + 1)
CLOUD_SKIP          equ   128                           ;Table of the distances: blocks of 2 x 2 x 2 cells
CLOUD_SKIPHIGH      equ   16
CLOUD_SKIPS         equ   CLOUD_SKIP*CLOUD_SKIP*CLOUD_SKIPHIGH
CLOUD_REACH         equ   8                             ;Largest distance in the table [blocks]
CLOUD_STEPS         equ   160                           ;Per view
CLOUD_TONES         equ   1024                          ;Table from the light to the color, 1/256 per element
CLOUD_DEPTHS        equ   512                           ;Tables of the light in a cloud, 1/16 per element

CLOUDS_NONE         equ   0
CLOUDS_FEW          equ   1
CLOUDS_MANY         equ   2
CLOUDS_FULL         equ   3

Object FlightCloud, FlightCloudID, Primer
  VirtualMethod   Choose,           DWORD, POINTER
  RedefineMethod  Done
  RedefineMethod  Init,             POINTER
  StaticMethod    MakeSkips
  VirtualMethod   Prepare,          $ObjPtr(D3RasterCamera), POINTER

  DefineVariable  dChoice,          DWORD,        CLOUDS_NONE ;CLOUDS_xxx
  DefineVariable  pBase,            POINTER,      NULL    ;Cells of Clouds.jpg
  DefineVariable  pCells,           POINTER,      NULL    ;Density and light
  DefineVariable  pSkips,           POINTER,      NULL    ;Distances to the next cloud, behind them 2 work tables
  DefineVariable  pWork,            POINTER,      NULL    ;Shadow of 2 layers, REAL4
  DefineVariable  r4Tones,          REAL4,        CLOUD_TONES dup(0.0)
  DefineVariable  r4Near,           REAL4,        CLOUD_DEPTHS dup(0.0) ;Light by the depth in the cloud
  DefineVariable  r4Far,            REAL4,        CLOUD_DEPTHS dup(0.0)
  DefineVariable  r4Edge,           REAL4,        256 dup(0.0) ;Light by the density
  DefineVariable  DriftX,           REAL4,        0.0     ;Way with the wind [m]
  DefineVariable  DriftZ,           REAL4,        0.0
  DefineVariable  pNow,             POINTER,      NULL    ;Views: 4 WORDs, color*64 and clear part*32767
  DefineVariable  pOld,             POINTER,      NULL    ;The same of the last picture
  DefineVariable  dBytes,           DWORD,        0       ;Size of both
  DefineVariable  dViewsX,          DWORD,        0
  DefineVariable  dViewsY,          DWORD,        0
  DefineVariable  dOldValid,        DWORD,        FALSE
  DefineVariable  dUseOld,          DWORD,        FALSE   ;Use the last picture for the present one
  DefineVariable  dPhase,           DWORD,        0       ;0..3: views that are calculated in this picture
  DefineVariable  OldX,             D3Vector,     {}      ;Camera of the last picture
  DefineVariable  OldY,             D3Vector,     {}
  DefineVariable  OldZ,             D3Vector,     {}
  DefineVariable  OldPos,           D3Vector,     {}
  DefineVariable  pDepth,           POINTER,      NULL    ;Depths of the picture
  DefineVariable  xDepthRow,        XWORD,        0       ;BYTEs of 4 rows
  DefineVariable  r4OldPixel,       REAL4,        0.0
ObjectEnd

.const
align 16
ClColor         WORD      0FFFFh, 0FFFFh, 0FFFFh, 0, 0FFFFh, 0FFFFh, 0FFFFh, 0
ClClear         WORD      0, 0, 0, 32767, 0, 0, 0, 32767
ClRound         WORD      8 dup(32)
ClHalf          REAL4     0.5, 0.5, 0.5, 0.0
ClMax           REAL4     1.0e6, 30.999, 1.0e6, 1.0e6   ;The layer above is read too
Cl128           REAL4     4 dup(128.0)
ClNear          REAL4     4 dup(0.025)                  ;1/40 m: the own plane is before the clouds
ClSunColor      REAL4     334.08, 360.06, 371.20, 0.0   ;Blue, green, red*1.45*256
ClAirColor      REAL4     430.59, 371.20, 334.08, 0.0
ClToneMax       REAL4     4 dup(1023.0)                 ;CLOUD_TONES - 1
Cl64            REAL4     4 dup(64.0)
ClJitter        REAL4     0.0, 0.5, 0.125, 0.625, 0.75, 0.25, 0.875, 0.375, 0.1875, 0.6875, 0.0625, 0.5625, 0.9375, 0.4375, 0.8125, 0.3125
ClJump          REAL4     0.0, 0.0, 1.0, 3.0, 5.0, 7.0, 9.0, 11.0, 13.0  ;Safe way for each distance [cells]
r4ClLow         REAL4     900.0                         ;Lower side of the clouds [m]
r4ClCells       REAL4     0.025                         ;1/40 m
r4ClBox         REAL4     9.765625e-5                   ;1/10240 m
r4ClBottom      REAL4     -0.5
r4ClTop         REAL4     31.5
r4ClFar         REAL4     800.0                         ;32 km
r4ClDense       REAL4     0.0043922                     ;0.028/m*40 m/255
r4ClFog         REAL4     3.5714e-4                     ;40 m/14 km/8
r4ClLimits      REAL4     256.0, 172.0, 150.0, 118.0    ;CLOUDS_xxx

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CloudView
; Purpose:    Follow a view through the clouds.
; Arguments:  Arg1: -> LIGHTCTX. ClDir = direction, not of length 1.
;             Arg2: -> FlightCloud.
;             Arg3: -> Result, 4 WORDs.
;             Arg4: Delay of the first step, 0..1.
; Return:     Nothing.
; Note:       Changes all xmm.

CloudView proc uses xbx xdi xsi, pCtx:POINTER, pCloud:POINTER, pResult:POINTER, r4Delay:REAL4
  local r4End:REAL4, dLeft:DWORD, dFirst:DWORD, r4Part:REAL4, r4Mu:REAL4, r4Keep:REAL4, r4Way:REAL4, dTone:DWORD

  mov xbx, pCtx
  mov xsi, pCloud
  mov xdi, [xsi].$Obj(FlightCloud).pCells
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClDir
  movaps xmm1, xmm0
  mulps xmm1, xmm1
  pshufd xmm2, xmm1, 01010101b
  pshufd xmm3, xmm1, 10101010b
  addss xmm1, xmm2
  addss xmm1, xmm3
  sqrtss xmm1, xmm1
  shufps xmm1, xmm1, 0
  divps xmm0, xmm1
  movaps OWORD ptr [xbx].LIGHTCTX.ClDir, xmm0

  ;Part of the view inside of the layer
  movss xmm4, [xbx].LIGHTCTX.ClDir[4]
  movaps xmm5, xmm4
  andps xmm5, OWORD ptr [xbx].LIGHTCTX.dAbs
  comiss xmm5, $CReal4(1.0e-4)
  .if CARRY?
    movss xmm4, $CReal4(1.0e-4)
  .endif
  movss xmm0, r4ClBottom
  subss xmm0, [xbx].LIGHTCTX.ClPlace[4]
  divss xmm0, xmm4
  movss xmm1, r4ClTop
  subss xmm1, [xbx].LIGHTCTX.ClPlace[4]
  divss xmm1, xmm4
  movss xmm7, xmm0
  minss xmm7, xmm1                                      ;xmm7 = way [cells]
  maxss xmm0, xmm1
  minss xmm0, r4ClFar
  movss r4End, xmm0
  xorps xmm5, xmm5                                      ;Sums: light, way
  maxss xmm7, xmm5
  movss xmm6, r4MtOne                                   ;Clear part
  mov dLeft, CLOUD_STEPS
  mov dFirst, TRUE
  comiss xmm7, r4End
  jae @@Clear

@@Next:
  movaps xmm0, xmm7
  shufps xmm0, xmm0, 0
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.ClDir
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.ClPlace
  movaps xmm1, xmm0
  addps xmm1, OWORD ptr ClHalf
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Half
  cvttps2dq xmm1, xmm1                                  ;Block
  movd eax, xmm1
  pextrw ecx, xmm1, 2
  pextrw edx, xmm1, 4
  and eax, CLOUD_SKIP - 1
  and edx, CLOUD_SKIP - 1
  and ecx, CLOUD_SKIPHIGH - 1                           ;Exactly at the upper border: any block is right
  shl edx, 7                                            ;CLOUD_SKIP
  shl ecx, 14                                           ;CLOUD_SKIP^2
  add eax, edx
  add eax, ecx
  add xax, [xsi].$Obj(FlightCloud).pSkips
  movzx eax, BYTE ptr [xax]
  cmp eax, 2
  jb @@Near
  lea xdx, ClJump
  addss xmm7, REAL4 ptr [xdx + 4*xax]
  jmp @@Test

@@Near:
  movss xmm3, xmm7                                      ;Next step: 30 m + 1.2 % of the way
  mulss xmm3, $CReal4(0.012)
  addss xmm3, $CReal4(0.75)
  .if dFirst != FALSE
    mov dFirst, FALSE
    mulss xmm3, r4Delay
    addss xmm7, xmm3
    jmp @@Test
  .endif
  movss r4Way, xmm3
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm0, OWORD ptr ClMax
  cvttps2dq xmm1, xmm0                                  ;Cell
  cvtdq2ps xmm2, xmm1
  subps xmm0, xmm2
  mulps xmm0, OWORD ptr Cl128
  cvttps2dq xmm0, xmm0
  packssdw xmm0, xmm0                                   ;Place between the cells, 0..127
  movd eax, xmm1
  pextrw ecx, xmm1, 2
  pextrw edx, xmm1, 4
  and eax, CLOUD_SIZE - 1
  and edx, CLOUD_SIZE - 1
  imul ecx, ecx, CLOUD_SIZE + 1
  add ecx, edx
  imul ecx, ecx, CLOUD_SIZE + 1
  add eax, ecx
  lea xax, [xdi + 2*xax]                                ;2 = BYTEs per cell
  movd xmm1, DWORD ptr [xax]
  movd xmm2, DWORD ptr [xax + CLOUD_ROW]
  punpckldq xmm1, xmm2
  movd xmm2, DWORD ptr [xax + CLOUD_LAYER]
  movd xmm3, DWORD ptr [xax + CLOUD_LAYER + CLOUD_ROW]
  punpckldq xmm2, xmm3
  pxor xmm4, xmm4
  punpcklbw xmm1, xmm4
  punpcklbw xmm2, xmm4
  psubw xmm2, xmm1                                      ;Up
  pshuflw xmm3, xmm0, 01010101b
  punpcklqdq xmm3, xmm3
  pmullw xmm2, xmm3
  psraw xmm2, 7
  paddw xmm1, xmm2
  pshufd xmm2, xmm1, 11101110b                          ;Ahead
  psubw xmm2, xmm1
  pshuflw xmm3, xmm0, 10101010b
  pmullw xmm2, xmm3
  psraw xmm2, 7
  paddw xmm1, xmm2
  pshuflw xmm2, xmm1, 11101110b                         ;Right
  psubw xmm2, xmm1
  pshuflw xmm3, xmm0, 0
  pmullw xmm2, xmm3
  psraw xmm2, 7
  paddw xmm1, xmm2
  pextrw eax, xmm1, 0                                   ;Density
  test eax, eax
  jz @@Step
  pextrw edx, xmm1, 1                                   ;Light
  cvtsi2ss xmm0, eax
  mulss xmm0, r4ClDense
  mulss xmm0, r4Way
  movss xmm2, xmm0                                      ;exp(-x) is about 1/(1 + x + x^2/2)
  mulss xmm2, r4MtHalf
  addss xmm2, r4MtOne
  mulss xmm2, xmm0
  addss xmm2, r4MtOne
  movss xmm1, r4MtOne
  divss xmm1, xmm2
  movss xmm2, xmm6
  mulss xmm6, xmm1
  subss xmm2, xmm6                                      ;Part of this step
  shufps xmm2, xmm2, 0
  cvtsi2ss xmm0, edx
  unpcklps xmm0, xmm7
  mulps xmm0, xmm2
  addps xmm5, xmm0
  comiss xmm6, $CReal4(0.02)
  jb @@End
@@Step:
  addss xmm7, r4Way
@@Test:
  dec dLeft
  jz @@End
  comiss xmm7, r4End
  jb @@Next

@@End:
  movss xmm0, r4MtOne
  subss xmm0, xmm6                                      ;Cover
  comiss xmm0, $CReal4(0.004)
  jb @@Clear
  comiss xmm6, $CReal4(0.02)
  .if CARRY?
    xorps xmm6, xmm6
  .endif
  movss xmm1, r4MtOne
  divss xmm1, xmm0
  movss xmm0, r4MtOne
  subss xmm0, xmm6
  movss r4Part, xmm0
  shufps xmm1, xmm1, 0
  mulps xmm5, xmm1                                      ;Mean light and way
  pshufd xmm4, xmm5, 01010101b
  ;Bright border around the sun
  movss xmm0, [xbx].LIGHTCTX.ClDir[0]
  mulss xmm0, [xbx].LIGHTCTX.r4SunX
  movss xmm1, [xbx].LIGHTCTX.ClDir[4]
  mulss xmm1, [xbx].LIGHTCTX.r4SunY
  addss xmm0, xmm1
  movss xmm1, [xbx].LIGHTCTX.ClDir[8]
  mulss xmm1, [xbx].LIGHTCTX.r4SunZ
  addss xmm0, xmm1
  maxss xmm0, [xbx].LIGHTCTX.r4Zero
  mulss xmm0, xmm0
  movss xmm1, xmm0
  mulss xmm0, xmm0
  mulss xmm0, xmm1                                      ;^6
  mulss xmm0, $CReal4(0.9)
  addss xmm0, $CReal4(1.15)
  mulss xmm0, xmm5
  mulss xmm0, r4LtByte
  shufps xmm0, xmm0, 0
  mulps xmm0, OWORD ptr ClSunColor
  ;Light of the sky, more at the top
  movss xmm1, [xbx].LIGHTCTX.ClDir[4]
  mulss xmm1, xmm4
  addss xmm1, [xbx].LIGHTCTX.ClPlace[4]
  mulss xmm1, $CReal4(0.03125)                          ;1/CLOUD_HIGH
  maxss xmm1, [xbx].LIGHTCTX.r4Zero
  minss xmm1, r4MtOne
  mulss xmm1, $CReal4(0.34)
  addss xmm1, $CReal4(0.26)
  shufps xmm1, xmm1, 0
  mulps xmm1, OWORD ptr ClAirColor
  addps xmm0, xmm1
  minps xmm0, OWORD ptr ClToneMax
  cvtps2dq xmm0, xmm0
  for Index, <0, 1, 2>
    if Index ne 0
      psrldq xmm0, 4
    endif
    movd eax, xmm0
    m2m [xbx].LIGHTCTX.ClTone[4*Index], [xsi + 4*xax].$Obj(FlightCloud).r4Tones, ecx
  endm
  ;Haze: the sky at the horizon in this direction, the same as in LightRow
  mulss xmm4, r4ClFog
  movss xmm3, r4MtOne
  subss xmm3, xmm4
  maxss xmm3, [xbx].LIGHTCTX.r4Zero
  repeat 3
    mulss xmm3, xmm3                                    ;;^8
  endm
  shufps xmm3, xmm3, 0
  movss xmm0, [xbx].LIGHTCTX.ClDir[0]
  movss xmm1, [xbx].LIGHTCTX.ClDir[8]
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm4, xmm1
  mulss xmm4, xmm4
  addss xmm2, xmm4
  addss xmm2, r4MtTiny
  rsqrtss xmm2, xmm2
  mulss xmm2, $CReal4(121.0)                            ;SKY_SMALL/2/1.11*1.05: a little below the horizon
  mulss xmm0, xmm2
  mulss xmm1, xmm2
  cvtss2si eax, xmm0
  cvtss2si ecx, xmm1
  add ecx, SKY_SMALL/2
  shl ecx, 8                                            ;SKY_SMALL
  lea eax, [xax + xcx + SKY_SMALL/2]
  mov xcx, [xbx].LIGHTCTX.pSmall
  movd xmm1, DWORD ptr [xcx + 4*xax]
  pxor xmm2, xmm2
  punpcklbw xmm1, xmm2
  punpcklwd xmm1, xmm2
  cvtdq2ps xmm1, xmm1
  mulps xmm1, OWORD ptr Cl64
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClTone
  subps xmm0, xmm1
  mulps xmm0, xmm3
  addps xmm0, xmm1
  movss xmm1, r4Part
  shufps xmm1, xmm1, 0
  mulps xmm0, xmm1
  cvtps2dq xmm0, xmm0
  packssdw xmm0, xmm0
  mulss xmm6, $CReal4(32767.0)
  cvtss2si eax, xmm6
  pinsrw xmm0, eax, 3
  mov xax, pResult
  movq QWORD ptr [xax], xmm0
  ret

@@Clear:
  mov xax, pResult
  movq xmm0, QWORD ptr ClClear
  movq QWORD ptr [xax], xmm0
  ret
CloudView endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CloudRows
; Purpose:    Calculate rows of views.
; Arguments:  Arg1: -> LIGHTCTX of the thread.
;             Arg2: -> FlightCloud.
;             Arg3: First row.
;             Arg4: First row that does not belong to the band.
; Return:     Nothing.
; Note:       Changes all xmm.

CloudRows proc uses xbx xdi xsi, pCtx:POINTER, pCloud:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local dCol:DWORD, r4Spare:REAL4

  mov xbx, pCtx
  mov xsi, pCloud
  mov eax, sdFrom
  .while eax < sdTo
    cvtsi2ss xmm2, eax
    shufps xmm2, xmm2, 0
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClDown
    mulps xmm0, xmm2
    addps xmm0, OWORD ptr [xbx].LIGHTCTX.ClRow
    movaps OWORD ptr [xbx].LIGHTCTX.ClView, xmm0
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOldDown
    mulps xmm0, xmm2
    addps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOldRow
    movaps OWORD ptr [xbx].LIGHTCTX.ClOld, xmm0
    imul eax, [xsi].$Obj(FlightCloud).dViewsX
    mov xdi, [xsi].$Obj(FlightCloud).pNow
    lea xdi, [xdi + 8*xax]                              ;8 = BYTEs of a view
    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= [xsi].$Obj(FlightCloud).dViewsX
      ;Behind the cockpit? Then the pixels around it belong to the cockpit too
      mov ecx, sdFrom
      lea edx, [xcx + 2]
      .if eax != 0 && ecx != 0 && edx < [xsi].$Obj(FlightCloud).dViewsY
        lea edx, [xax + 2]
        .if edx < [xsi].$Obj(FlightCloud).dViewsX
          mov xdx, [xsi].$Obj(FlightCloud).xDepthRow
          imul xcx, xdx
          shl xax, 4                                    ;4 pixels of 4 BYTEs
          add xax, xcx
          add xax, [xsi].$Obj(FlightCloud).pDepth
          mov xcx, xax
          sub xax, xdx
          add xdx, xcx
          movss xmm0, REAL4 ptr [xcx]
          minss xmm0, REAL4 ptr [xcx - 16]
          minss xmm0, REAL4 ptr [xcx + 16]
          comiss xmm0, $CReal4(0.1)                     ;1/10 m
          jb @@Visible
          for Reg, <xax, xdx>
            minss xmm0, REAL4 ptr [Reg]
            minss xmm0, REAL4 ptr [Reg - 16]
            minss xmm0, REAL4 ptr [Reg + 16]
          endm
          comiss xmm0, $CReal4(0.1)
          jb @@Visible
          pcmpeqw xmm0, xmm0                            ;-1: not calculated
          movq QWORD ptr [xdi], xmm0
          jmp @@Done
        .endif
      .endif
@@Visible:
      mov eax, dCol
      .if [xsi].$Obj(FlightCloud).dUseOld != FALSE
        mov ecx, sdFrom
        and eax, 1
        and ecx, 1
        lea eax, [xax + 2*xcx]
        cmp eax, [xsi].$Obj(FlightCloud).dPhase
        je @@Follow
        ;Place in the last picture
        movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOld
        pshufd xmm1, xmm0, 10101010b
        comiss xmm1, $CReal4(0.1)
        jb @@Follow                                     ;Behind the camera
        divps xmm0, xmm1
        minps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOldMax
        movaps xmm2, OWORD ptr [xbx].LIGHTCTX.ClOldMax
        cmpleps xmm2, xmm0
        movmskps eax, xmm2
        movaps xmm3, xmm0
        cmpltps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Zero
        movmskps ecx, xmm3
        or eax, ecx
        test eax, 3
        jnz @@Follow                                    ;Outside
        cvttps2dq xmm1, xmm0
        cvtdq2ps xmm2, xmm1
        subps xmm0, xmm2
        mulps xmm0, OWORD ptr Cl128
        cvtps2dq xmm0, xmm0
        pslld xmm0, 8                                   ;0..32768
        packssdw xmm0, xmm0
        movd eax, xmm1
        pshufd xmm1, xmm1, 01010101b
        movd ecx, xmm1
        mov edx, [xsi].$Obj(FlightCloud).dViewsX
        imul ecx, edx
        add eax, ecx
        mov xcx, [xsi].$Obj(FlightCloud).pOld
        lea xcx, [xcx + 8*xax]
        movdqu xmm1, OWORD ptr [xcx]
        movdqu xmm2, OWORD ptr [xcx + 8*xdx]
        movdqa xmm3, xmm1
        pminsw xmm3, xmm2
        pmovmskb eax, xmm3
        test eax, eax
        jnz @@Follow                                    ;Was behind the cockpit
        psubw xmm2, xmm1
        pshuflw xmm3, xmm0, 01010101b
        punpcklqdq xmm3, xmm3
        pmulhw xmm2, xmm3
        paddw xmm2, xmm2
        paddw xmm1, xmm2
        pshufd xmm2, xmm1, 11101110b
        psubw xmm2, xmm1
        pshuflw xmm3, xmm0, 0
        pmulhw xmm2, xmm3
        paddw xmm2, xmm2
        paddw xmm1, xmm2
        pxor xmm2, xmm2
        pmaxsw xmm1, xmm2                               ;Rounding can give -2
        movq QWORD ptr [xdi], xmm1
        jmp @@Done
      .endif
@@Follow:
      movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClView
      movaps OWORD ptr [xbx].LIGHTCTX.ClDir, xmm0
      mov eax, sdFrom
      and eax, 3
      mov ecx, dCol
      and ecx, 3
      lea eax, [xcx + 4*xax]
      lea xcx, ClJitter
      m2m r4Spare, REAL4 ptr [xcx + 4*xax], edx
      invoke CloudView, xbx, xsi, xdi, r4Spare
@@Done:
      movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClView
      addps xmm0, OWORD ptr [xbx].LIGHTCTX.ClStep
      movaps OWORD ptr [xbx].LIGHTCTX.ClView, xmm0
      movaps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOld
      addps xmm0, OWORD ptr [xbx].LIGHTCTX.ClOldStep
      movaps OWORD ptr [xbx].LIGHTCTX.ClOld, xmm0
      add xdi, 8
      inc dCol
    .endw
    inc sdFrom
    mov eax, sdFrom
  .endw
  ret
CloudRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CloudMixRow
; Purpose:    Put the clouds on a row of the picture.
; Arguments:  Arg1: -> LIGHTCTX of the thread.
;             Arg2: -> FlightCloud.
;             Arg3: -> First pixel.
;             Arg4: Row.
;             Arg5: Groups of 4 pixels.
; Return:     Nothing.
; Note:       Changes all xmm. A view belongs to the first pixel of each group in each fourth row.

CloudMixRow proc uses xbx xdi xsi, pCtx:POINTER, pCloud:POINTER, pFirst:POINTER, dRow:DWORD, dGroups:DWORD
  mov xbx, pCtx
  mov xsi, pCloud
  mov xdi, pFirst
  cvtsi2ss xmm7, dRow                                   ;xmm7 = height of the view
  shufps xmm7, xmm7, 0
  mulps xmm7, OWORD ptr [xbx].LIGHTCTX.r4DownY
  addps xmm7, OWORD ptr [xbx].LIGHTCTX.r4RowY
  mov ecx, [xsi].$Obj(FlightCloud).dViewsX
  mov eax, dRow
  shr eax, 2
  imul eax, ecx
  mov xsi, [xsi].$Obj(FlightCloud).pNow
  lea xsi, [xsi + 8*xax]
  lea xcx, [8*xcx]                                      ;Next row
  mov xdx, [xbx].LIGHTCTX.xDelta
  mov eax, dRow
  and eax, 3
  mov dRow, eax
@@Next:
    movdqu xmm0, OWORD ptr [xsi]
    movdqu xmm1, OWORD ptr [xsi + xcx]
    psubw xmm1, xmm0
    psraw xmm1, 1
    .if dRow != 0
      .if dRow == 1
        psraw xmm1, 1
        paddw xmm0, xmm1
      .elseif dRow == 2
        paddw xmm0, xmm1
      .else
        paddw xmm0, xmm1
        psraw xmm1, 1
        paddw xmm0, xmm1
      .endif
    .endif
    movdqa xmm1, OWORD ptr ClClear
    pcmpeqw xmm1, xmm0
    pmovmskb eax, xmm1
    cmp eax, 0FFFFh
    je @@Skip
    ;Pixels that can be behind the clouds: sky, or below the view and not near
    movaps xmm4, OWORD ptr [xdi + xdx]
    movaps xmm5, xmm4
    cmpltps xmm5, OWORD ptr ClNear
    movaps xmm6, xmm7
    cmpltps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Zero
    andps xmm5, xmm6
    cmpeqps xmm4, OWORD ptr [xbx].LIGHTCTX.r4Zero
    orps xmm5, xmm4                                     ;xmm5 = mask
    movmskps eax, xmm5
    test eax, eax
    jz @@Skip
    pshufd xmm1, xmm0, 11101110b
    psubw xmm1, xmm0
    psraw xmm1, 1
    movdqa xmm3, xmm0
    paddw xmm3, xmm1                                    ;Pixel 2
    psraw xmm1, 1
    movdqa xmm2, xmm0
    paddw xmm2, xmm1                                    ;Pixel 1
    punpcklqdq xmm0, xmm2                               ;0 and 1
    movdqa xmm2, xmm3
    paddw xmm2, xmm1
    punpcklqdq xmm3, xmm2                               ;2 and 3
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pmaxsw xmm0, xmm1                                   ;Rounding can give -1
    pmaxsw xmm3, xmm1
    punpcklbw xmm1, OWORD ptr [xdi]
    punpckhbw xmm2, OWORD ptr [xdi]
    psrlw xmm1, 1                                       ;Color*128
    psrlw xmm2, 1
    pshuflw xmm4, xmm0, 11111111b
    pshufhw xmm4, xmm4, 11111111b
    pmulhuw xmm1, xmm4                                  ;Color*64*clear part
    pshuflw xmm4, xmm3, 11111111b
    pshufhw xmm4, xmm4, 11111111b
    pmulhuw xmm2, xmm4
    pand xmm0, OWORD ptr ClColor
    pand xmm3, OWORD ptr ClColor
    paddw xmm1, xmm0
    paddw xmm2, xmm3
    paddw xmm1, OWORD ptr ClRound
    paddw xmm2, OWORD ptr ClRound
    psrlw xmm1, 6
    psrlw xmm2, 6
    packuswb xmm1, xmm2
    pand xmm1, xmm5
    pandn xmm5, OWORD ptr [xdi]
    por xmm1, xmm5
    movdqa OWORD ptr [xdi], xmm1
@@Skip:
    addps xmm7, OWORD ptr [xbx].LIGHTCTX.r4StepY
    add xdi, 16                                         ;4 pixels
    add xsi, 8
  dec dGroups
  jnz @@Next
  ret
CloudMixRow endp

; ==================================================================================================
;    FlightCloud implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightCloud.Choose
; Purpose:    Calculate the clouds and their shadows for the chosen weather.
; Arguments:  Arg1: CLOUDS_xxx.
;             Arg2: -> Table of the shadows, DETAIL_ROW x DETAIL_ROW BYTEs, can be NULL.
; Return:     Nothing.
; Note:       Called when a flight begins, the threads must not work. About 0.1 s.

Method FlightCloud.Choose, uses xbx xdi xsi, dNewChoice:DWORD, pShadows:POINTER
  local r4Limit:REAL4, r4DX:REAL4, r4DZ:REAL4, r4Deep:REAL4, dLayer:DWORD, dAtZ:DWORD, dAtX:DWORD, pAbove:POINTER, pBelow:POINTER
  local pSource:POINTER, pTarget:POINTER, dRowA:DWORD, dRowB:DWORD

  SetObject xsi
  mov eax, dNewChoice
  .if eax == [xsi].dChoice
    ExitMethod
  .endif
  mov [xsi].dChoice, eax
  mov [xsi].dOldValid, FALSE
  .if eax == CLOUDS_NONE || [xsi].pBase == NULL || [xsi].pCells == NULL || [xsi].pSkips == NULL || [xsi].pWork == NULL
    mov [xsi].dChoice, CLOUDS_NONE
    .if pShadows != NULL
      invoke MemZero, pShadows, DETAIL_ROW*DETAIL_ROW
    .endif
    ExitMethod
  .endif
  lea xcx, r4ClLimits
  m2m r4Limit, REAL4 ptr [xcx + 4*xax], edx

  ;Light by the cloud above: 0.72*exp(-0.55*d) and 0.36*exp(-0.1*d)
  movss xmm0, $CReal4(169.2)                            ;0.72*235
  movss xmm1, $CReal4(84.6)
  xor ecx, ecx
  .while ecx < CLOUD_DEPTHS
    movss [xsi + 4*xcx].$Obj(FlightCloud).r4Near, xmm0
    movss [xsi + 4*xcx].$Obj(FlightCloud).r4Far, xmm1
    mulss xmm0, $CReal4(0.9662090)                      ;exp(-0.55/16)
    mulss xmm1, $CReal4(0.9937695)                      ;exp(-0.1/16)
    inc ecx
  .endw
  ;Thin parts of a cloud send less light: 1 - 0.45*exp(-4*density)
  movss xmm0, $CReal4(0.45)
  xor ecx, ecx
  .while ecx < 256
    movss xmm1, r4MtOne
    subss xmm1, xmm0
    movss [xsi + 4*xcx].$Obj(FlightCloud).r4Edge, xmm1
    mulss xmm0, $CReal4(0.9844362)                      ;exp(-4/255)
    inc ecx
  .endw

  ;From the upper layer down. A cell gets the light from the layer above, moved toward the sun
  invoke MemZero, [xsi].pWork, 2*CLOUD_SIZE*CLOUD_SIZE*4 ;4 = sizeof REAL4
  m2m pAbove, [xsi].pWork, xax
  add xax, CLOUD_SIZE*CLOUD_SIZE*4
  mov pBelow, xax
  lea xdx, LandTheme
  movss xmm0, [xdx].LANDTHEME.Sun.r4X
  divss xmm0, [xdx].LANDTHEME.Sun.r4Y
  movss r4DX, xmm0                                      ;0..1 for this sun
  movss xmm0, [xdx].LANDTHEME.Sun.r4Z
  divss xmm0, [xdx].LANDTHEME.Sun.r4Y
  movss r4DZ, xmm0
  movss xmm0, $CReal4(0.0034510)                        ;0.022/m*40 m/255
  divss xmm0, [xdx].LANDTHEME.Sun.r4Y
  movss r4Deep, xmm0
  mov dLayer, CLOUD_HIGH
  .while dLayer != 0
    dec dLayer
    mov eax, dLayer
    shl eax, 16                                         ;CLOUD_SIZE^2
    add xax, [xsi].pBase
    mov pSource, xax
    imul eax, dLayer, CLOUD_LAYER
    add xax, [xsi].pCells
    mov pTarget, xax
    mov dAtZ, 0
    .while dAtZ < CLOUD_SIZE
      mov eax, dAtZ
      mov ecx, eax
      inc ecx
      and ecx, CLOUD_SIZE - 1
      shl eax, 8                                        ;CLOUD_SIZE
      shl ecx, 8
      mov dRowA, eax
      mov dRowB, ecx
      mov dAtX, 0
      .while dAtX < CLOUD_SIZE
        mov edx, dAtX
        lea ecx, [xdx + 1]
        and ecx, CLOUD_SIZE - 1
        mov xbx, pAbove
        mov eax, dRowA
        lea edi, [xax + xdx]
        movss xmm0, REAL4 ptr [xbx + 4*xdi]
        lea edi, [xax + xcx]
        movss xmm1, REAL4 ptr [xbx + 4*xdi]
        subss xmm1, xmm0
        mulss xmm1, r4DX
        addss xmm0, xmm1
        mov eax, dRowB
        lea edi, [xax + xdx]
        movss xmm2, REAL4 ptr [xbx + 4*xdi]
        lea edi, [xax + xcx]
        movss xmm1, REAL4 ptr [xbx + 4*xdi]
        subss xmm1, xmm2
        mulss xmm1, r4DX
        addss xmm2, xmm1
        subss xmm2, xmm0
        mulss xmm2, r4DZ
        addss xmm0, xmm2                                ;Cloud between the sun and this cell
        mov xbx, pSource
        movzx eax, BYTE ptr [xbx]
        inc pSource
        cvtsi2ss xmm3, eax
        subss xmm3, r4Limit
        mulss xmm3, $CReal4(6.375)                      ;255/40
        xorps xmm1, xmm1
        maxss xmm3, xmm1
        minss xmm3, $CReal4(255.0)
        cvtss2si ecx, xmm3                              ;Density
        mulss xmm3, r4Deep
        movss xmm2, xmm0
        addss xmm2, xmm3
        mov eax, dRowA
        add eax, dAtX
        mov xbx, pBelow
        movss REAL4 ptr [xbx + 4*xax], xmm2
        mulss xmm3, r4MtHalf                            ;Half of the own cell
        addss xmm0, xmm3
        mulss xmm0, $CReal4(16.0)
        cvttss2si eax, xmm0
        .if eax > CLOUD_DEPTHS - 1
          mov eax, CLOUD_DEPTHS - 1
        .endif
        movss xmm0, [xsi + 4*xax].$Obj(FlightCloud).r4Near
        mulss xmm0, [xsi + 4*xcx].$Obj(FlightCloud).r4Edge
        addss xmm0, [xsi + 4*xax].$Obj(FlightCloud).r4Far
        cvtss2si eax, xmm0
        mov xbx, pTarget
        mov [xbx], cl
        mov [xbx + 1], al
        add pTarget, 2
        inc dAtX
      .endw
      mov xbx, pTarget                                  ;Repeated cell
      mov ax, [xbx - 2*CLOUD_SIZE]
      mov [xbx], ax
      add pTarget, 2
      inc dAtZ
    .endw
    mov xax, pTarget
    sub xax, CLOUD_ROW*CLOUD_SIZE
    invoke MemClone, pTarget, xax, CLOUD_ROW            ;Repeated row
    mov xax, pAbove
    mov xcx, pBelow
    mov pAbove, xcx
    mov pBelow, xax
  .endw

  ;Shadows on the ground: 255*(1 - exp(-0.55*d)), twice as fine
  .if pShadows != NULL
    mov xdi, pShadows
    mov dAtZ, 0
    .while dAtZ < DETAIL_ROW
      mov eax, dAtZ
      mov ecx, eax
      inc ecx
      shr eax, 1
      shr ecx, 1
      and eax, CLOUD_SIZE - 1
      and ecx, CLOUD_SIZE - 1
      shl eax, 8
      shl ecx, 8
      mov dRowA, eax
      mov dRowB, ecx
      mov dAtX, 0
      .while dAtX < DETAIL_ROW
        mov edx, dAtX
        lea ecx, [xdx + 1]
        shr edx, 1
        shr ecx, 1
        and edx, CLOUD_SIZE - 1
        and ecx, CLOUD_SIZE - 1
        mov xbx, pAbove
        mov eax, dRowA
        add eax, edx
        movss xmm0, REAL4 ptr [xbx + 4*xax]
        mov eax, dRowA
        add eax, ecx
        addss xmm0, REAL4 ptr [xbx + 4*xax]
        mov eax, dRowB
        add eax, edx
        addss xmm0, REAL4 ptr [xbx + 4*xax]
        mov eax, dRowB
        add eax, ecx
        addss xmm0, REAL4 ptr [xbx + 4*xax]
        mulss xmm0, $CReal4(4.0)                        ;16/4
        cvttss2si eax, xmm0
        .if eax > CLOUD_DEPTHS - 1
          mov eax, CLOUD_DEPTHS - 1
        .endif
        movss xmm0, [xsi + 4*xax].$Obj(FlightCloud).r4Near
        mulss xmm0, $CReal4(-1.5070922)                 ;255/169.2
        addss xmm0, $CReal4(255.0)
        cvtss2si eax, xmm0
        mov [xdi], al
        inc xdi
        inc dAtX
      .endw
      inc dAtZ
    .endw
  .endif
  OCall xsi.MakeSkips
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCloud.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightCloud.Done, uses xsi
  SetObject xsi
  for Item, <pBase, pCells, pSkips, pWork, pNow, pOld>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCloud.Init
; Purpose:    Initialize the object: no clouds.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method FlightCloud.Init, uses xbx xdi xsi, pOwner:POINTER
  local pPix:POINTER, r4Rest:REAL4

  SetObject xsi
  ACall xsi.Init, pOwner
  .if $invoke(LoadPixels, $OfsCStr("PIC_CLOUDS"), CLOUD_SIZE*8, CLOUD_SIZE*4) != NULL
    mov pPix, xax
    invoke VirtualAlloc, NULL, CLOUD_SIZE*CLOUD_SIZE*CLOUD_HIGH, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov [xsi].pBase, xax
    .if xax != NULL
      ;The picture contains 4 rows of 8 layers
      mov xdi, xax
      xor ebx, ebx                                      ;Layer
      .while ebx < CLOUD_HIGH
        mov eax, ebx
        shr eax, 3
        imul eax, eax, CLOUD_SIZE*CLOUD_SIZE*8
        mov ecx, ebx
        and ecx, 7
        shl ecx, 8                                      ;CLOUD_SIZE
        add eax, ecx
        mov xdx, pPix
        lea xdx, [xdx + 4*xax]                          ;4 = BYTEs of a pixel
        push xsi
        mov esi, CLOUD_SIZE
        .while esi != 0
          xor ecx, ecx
          .while ecx < CLOUD_SIZE
            mov al, [xdx + 4*xcx + 1]
            mov [xdi], al
            inc xdi
            inc ecx
          .endw
          add xdx, CLOUD_SIZE*8*4
          dec esi
        .endw
        pop xsi
        inc ebx
      .endw
    .endif
    invoke VirtualFree, pPix, 0, MEM_RELEASE
  .endif
  invoke VirtualAlloc, NULL, CLOUD_LAYER*(CLOUD_HIGH + 1), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pCells, xax
  invoke VirtualAlloc, NULL, 3*CLOUD_SKIPS, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pSkips, xax
  invoke VirtualAlloc, NULL, 2*CLOUD_SIZE*CLOUD_SIZE*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4 = sizeof REAL4
  mov [xsi].pWork, xax

  ;Color*64 = 16320*(1 - exp(-1.55*light))^(1/2.2), the same as in Flight3D_Pictures.c
  m2m r4Rest, r4MtOne, eax
  xor ebx, ebx
  .while ebx < CLOUD_TONES
    .if ebx != 0
      fld $CReal4(0.45454545)                           ;1/2.2
      fld1
      fsub r4Rest
      fyl2x                                             ;Power of 2 = integer part + rest
      fld st(0)
      frndint
      fsub st(1), st(0)
      fxch st(1)
      f2xm1
      fld1
      faddp st(1), st(0)
      fscale
      fstp st(1)
      fmul $CReal4(16320.0)
      fstp [xsi + 4*xbx].$Obj(FlightCloud).r4Tones
    .endif
    movss xmm0, r4Rest
    mulss xmm0, $CReal4(0.9939636)                      ;exp(-1.55/256)
    movss r4Rest, xmm0
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCloud.MakeSkips
; Purpose:    Calculate the distance to the next cloud for all blocks: 0..CLOUD_REACH.
; Arguments:  None.
; Return:     Nothing.

Method FlightCloud.MakeSkips, uses xbx xdi xsi
  local dPass:DWORD, dAxis:DWORD, dStep:DWORD, dMask:DWORD, pFrom:POINTER, pTo:POINTER

  SetObject xsi
  invoke MemZero, [xsi].pSkips, 2*CLOUD_SKIPS
  mov xax, [xsi].pSkips
  add xax, CLOUD_SKIPS
  mov pFrom, xax
  add xax, CLOUD_SKIPS
  mov pTo, xax
  ;Blocks with a part of a cloud
  mov xbx, [xsi].pCells
  mov xdi, pFrom
  xor ecx, ecx                                          ;Number of the cell
  .while ecx < CLOUD_SIZE*CLOUD_SIZE*CLOUD_HIGH
    .if BYTE ptr [xbx] != 0
      mov eax, ecx
      shr eax, 1
      and eax, CLOUD_SKIP - 1
      mov edx, ecx
      shr edx, 2
      and edx, (CLOUD_SKIP - 1) shl 7
      add eax, edx
      mov edx, ecx
      shr edx, 3
      and edx, (CLOUD_SKIPHIGH - 1) shl 14
      add eax, edx
      mov BYTE ptr [xdi + xax], 1
    .endif
    add xbx, 2
    inc ecx
    .if cl == 0                                         ;Behind the repeated cells
      add xbx, 2
      test ecx, CLOUD_SIZE*CLOUD_SIZE - 1
      .if ZERO?
        add xbx, CLOUD_ROW
      .endif
    .endif
  .endw
  ;The marked area grows by a block per pass
  mov dPass, CLOUD_REACH
  .while dPass != 0
    mov xbx, [xsi].pSkips
    mov xdx, pFrom
    xor ecx, ecx
    .while ecx < CLOUD_SKIPS
      mov al, [xdx + xcx]
      xor al, 1
      add [xbx + xcx], al
      inc ecx
    .endw
    mov dStep, 1
    mov dMask, CLOUD_SKIP - 1
    mov dAxis, 3
    .while dAxis != 0
      mov xbx, pFrom
      mov xdi, pTo
      xor ecx, ecx
      .while ecx < CLOUD_SKIPS
        mov al, [xbx + xcx]
        .if al == 0
          mov edx, ecx                                  ;Neighbors, the last one is beside the first one
          add edx, dStep
          xor edx, ecx
          and edx, dMask
          xor edx, ecx
          mov al, [xbx + xdx]
          mov edx, ecx
          sub edx, dStep
          xor edx, ecx
          and edx, dMask
          xor edx, ecx
          or al, [xbx + xdx]
        .endif
        mov [xdi + xcx], al
        inc ecx
      .endw
      mov xax, pFrom
      mov xcx, pTo
      mov pFrom, xcx
      mov pTo, xax
      shl dStep, 7                                      ;CLOUD_SKIP
      shl dMask, 7
      .if dStep == CLOUD_SKIP*CLOUD_SKIP
        mov dMask, (CLOUD_SKIPHIGH - 1) shl 14
      .endif
      dec dAxis
    .endw
    dec dPass
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightCloud.Prepare
; Purpose:    Begin a picture: set the values of LIGHTCTX. Called by FlightLight.Draw.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> LIGHTCTX of the first thread. The directions of the pixels are set.
; Return:     Nothing.

Method FlightCloud.Prepare, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pCtx:POINTER
  local dNeed:DWORD, r4Pixel:REAL4, r4Value:REAL4, r4MidX:REAL4, r4MidY:REAL4, r4Scale:REAL4

  SetObject xsi
  .if [xsi].dChoice == CLOUDS_NONE
    ExitMethod
  .endif
  mov xdi, pCam
  mov xbx, pCtx
  mov eax, [xdi].$Obj(D3RasterCamera).dRowPixels
  shr eax, 2
  inc eax                                               ;A view more, behind the last pixel
  mov ecx, [xdi].$Obj(D3RasterCamera).dSizeY
  add ecx, 3
  shr ecx, 2
  inc ecx
  .if eax != [xsi].dViewsX || ecx != [xsi].dViewsY
    mov [xsi].dViewsX, eax
    mov [xsi].dViewsY, ecx
    mov [xsi].dOldValid, FALSE
    imul eax, ecx
    shl eax, 3                                          ;8 = BYTEs of a view
    add eax, 64
    mov dNeed, eax
    .if eax > [xsi].dBytes
      for Item, <pNow, pOld>
        .if [xsi].Item != NULL
          invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
        .endif
        invoke VirtualAlloc, NULL, dNeed, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
        mov [xsi].Item, xax
      endm
      m2m [xsi].dBytes, dNeed, eax
      .if [xsi].pNow == NULL || [xsi].pOld == NULL
        mov [xsi].dBytes, 0
        mov [xsi].dViewsX, 0
        mov [xsi].dChoice, CLOUDS_NONE                  ;No memory: no clouds
        ExitMethod
      .endif
    .endif
  .endif
  ;The last picture becomes the old one
  mov xax, [xsi].pNow
  mov xcx, [xsi].pOld
  mov [xsi].pNow, xcx
  mov [xsi].pOld, xax
  mov eax, [xsi].dPhase
  inc eax
  and eax, 3
  mov [xsi].dPhase, eax

  m2m [xsi].pDepth, [xdi].$Obj(D3RasterCamera).pDepth, xax
  mov eax, [xdi].$Obj(D3RasterCamera).dRowPixels
  shl eax, 4                                            ;4 rows of REAL4
  mov [xsi].xDepthRow, xax

  ;Views: each fourth pixel
  for Pair, <X0, Y1, Z2>
    PairName SUBSTR <Pair>, 1, 1
    PairPos  SUBSTR <Pair>, 2, 1
%   m2m [xbx].LIGHTCTX.ClRow[4*PairPos], [xbx].LIGHTCTX.r4Row&PairName, eax
%   m2m [xbx].LIGHTCTX.ClStep[4*PairPos], [xbx].LIGHTCTX.r4Step&PairName, eax
%   movss xmm0, [xbx].LIGHTCTX.r4Down&PairName
    mulss xmm0, $CReal4(4.0)
    movss [xbx].LIGHTCTX.ClDown[4*PairPos], xmm0
  endm
  m2z DWORD ptr [xbx].LIGHTCTX.ClRow[12]
  m2z DWORD ptr [xbx].LIGHTCTX.ClStep[12]
  m2z DWORD ptr [xbx].LIGHTCTX.ClDown[12]
  m2z DWORD ptr [xbx].LIGHTCTX.ClTone[12]

  ;Place of the camera [cells]
  for Item, <X, Z>
    fld [xdi].$Obj(D3RasterCamera).Displacement.r4&Item
    fsub [xsi].Drift&Item
    fmul r4ClBox
    fld st(0)
    frndint
    fsubp st(1), st(0)                                  ;-0.5..0.5
    fmul $CReal4(256.0)                                 ;CLOUD_SIZE
    fadd $CReal4(4095.5)                                ;Many boxes away, so that the values are always positive
    ifidn <Item>, <X>
      fstp [xbx].LIGHTCTX.ClPlace[0]
    else
      fstp [xbx].LIGHTCTX.ClPlace[8]
    endif
  endm
  m2z DWORD ptr [xbx].LIGHTCTX.ClPlace[12]
  movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Y
  subss xmm0, r4ClLow
  mulss xmm0, r4ClCells
  subss xmm0, r4MtHalf
  movss [xbx].LIGHTCTX.ClPlace[4], xmm0

  ;Is the last picture near enough?
  xorps xmm3, xmm3
  for Item, <X, Y, Z>
    movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4&Item
    movss xmm1, xmm0
    subss xmm1, [xsi].OldPos.r4&Item
    mulss xmm1, xmm1
    addss xmm3, xmm1
    movss [xsi].OldPos.r4&Item, xmm0
  endm
  comiss xmm3, $CReal4(900.0)                           ;(30 m)^2
  .if !CARRY?
    mov [xsi].dOldValid, FALSE
  .endif
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, r4MtHalf
  movss xmm1, [xdi].$Obj(D3RasterCamera).r4ViewTan
  divss xmm1, xmm0
  movss r4Pixel, xmm1
  subss xmm0, r4MtHalf
  mulss xmm0, $CReal4(0.25)
  movss r4MidY, xmm0                                    ;Middle of the picture [views]
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeX
  mulss xmm0, r4MtHalf
  subss xmm0, r4MtHalf
  mulss xmm0, $CReal4(0.25)
  movss r4MidX, xmm0
  .if [xsi].dOldValid != FALSE
    ;Column = MidX + (D*X)/(D*Z)*Scale. The dividend and the divisor change evenly from view to view
    movss xmm0, $CReal4(0.25)
    divss xmm0, [xsi].r4OldPixel
    movss r4Scale, xmm0
    for Item, <Row, Step, Down>
      for Axis, <X, Y, Z>
        movss xmm0, [xbx].LIGHTCTX.Cl&Item&[0]
        mulss xmm0, [xsi].Old&Axis&.r4X
        movss xmm1, [xbx].LIGHTCTX.Cl&Item&[4]
        mulss xmm1, [xsi].Old&Axis&.r4Y
        addss xmm0, xmm1
        movss xmm1, [xbx].LIGHTCTX.Cl&Item&[8]
        mulss xmm1, [xsi].Old&Axis&.r4Z
        addss xmm0, xmm1
        ifidn <Axis>, <X>
          mulss xmm0, r4Scale
          movss xmm4, xmm0
        elseifidn <Axis>, <Y>
          mulss xmm0, r4Scale
          movss xmm5, xmm0
        else
          movss [xbx].LIGHTCTX.ClOld&Item&[8], xmm0
          movss xmm1, xmm0
          mulss xmm1, r4MidX
          addss xmm4, xmm1
          movss [xbx].LIGHTCTX.ClOld&Item&[0], xmm4
          mulss xmm0, r4MidY
          subss xmm0, xmm5
          movss [xbx].LIGHTCTX.ClOld&Item&[4], xmm0
        endif
      endm
      m2z DWORD ptr [xbx].LIGHTCTX.ClOld&Item&[12]
    endm
    mov eax, [xsi].dViewsX
    dec eax
    cvtsi2ss xmm0, eax
    movss [xbx].LIGHTCTX.ClOldMax[0], xmm0
    mov eax, [xsi].dViewsY
    dec eax
    cvtsi2ss xmm0, eax
    movss [xbx].LIGHTCTX.ClOldMax[4], xmm0
    m2m [xbx].LIGHTCTX.ClOldMax[8], $CReal4(1.0e6), eax
    m2m [xbx].LIGHTCTX.ClOldMax[12], $CReal4(1.0e6), eax
  .endif
  for Axis, <X, Y, Z>
    for Item, <X, Y, Z>
      m2m [xsi].Old&Axis&.r4&Item, [xdi].$Obj(D3RasterCamera).Vectron&Axis&.Vt.r4&Item, eax
    endm
  endm
  m2m [xsi].r4OldPixel, r4Pixel, eax
  m2m [xsi].dUseOld, [xsi].dOldValid, eax
  mov [xsi].dOldValid, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  CloudBegin
; Purpose:    Prepare the clouds for a picture.
; Arguments:  Arg1: -> FlightCloud.
;             Arg2: -> D3RasterCamera.
;             Arg3: -> LIGHTCTX of the first thread.
; Return:     eax = Number of rows for CloudRows, 0 = no clouds.

CloudBegin proc uses xsi, pCloud:POINTER, pCam:POINTER, pCtx:POINTER
  mov xsi, pCloud
  OCall xsi::FlightCloud.Prepare, pCam, pCtx
  xor eax, eax
  .if [xsi].$Obj(FlightCloud).dChoice != CLOUDS_NONE
    mov eax, [xsi].$Obj(FlightCloud).dViewsY
  .endif
  ret
CloudBegin endp
