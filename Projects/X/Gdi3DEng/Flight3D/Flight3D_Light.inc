; ==================================================================================================
; Title:      Flight3D_Light.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Second pass over the picture: sky, water, fine structure of the ground, shadows of the
;             clouds, haze and trees.
; Notes:      - D3RasterCamera draws colors and depths. This object then calculates the direction and
;               the place of each pixel from its depth and completes the picture with SSE2 on all
;               processor cores.
;             - The upper byte of a pixel contains its material (MAT_xxx). The camera interpolates it
;               like a color, see SetMaterial in Flight3D_Land.inc.
;             - Sky.jpg shows the half sphere of the sky, seen from below: the direction x y z is at the
;               place x/(1 + y), z/(1 + y). So no angles are needed.
;             - The trees are pictures with normal vectors, not with colors. So the sun always shines
;               from the right side. They are turned with the picture, but always face the camera.
; ==================================================================================================


FlightLightID       equ   900049                        ;Used only in this application

TREE_SOLID          equ   224                           ;Cover of the solid part of a tree

SHADOW_SIZE         equ   128                           ;Shadow of the plane, elements
SHADOW_METERS       equ   24

STAGE_LIGHT         equ   0                             ;Work of the threads
STAGE_EDGES         equ   1
STAGE_TREES         equ   2                             ;Store the smooth edges, draw the trees
STAGE_ENLARGE       equ   3
STAGE_CABIN         equ   4                             ;Cockpit, see Flight3D_Cabin.inc
STAGE_CLOUDS        equ   5                             ;Views through the clouds, see Flight3D_Cloud.inc

EDGE_REACH          equ   10                            ;Length of the steps that are made smooth, to each side [pixel]

SKY_SIZE            equ   2048                          ;Sky.jpg
SKY_SMALL           equ   256                           ;Blurred, for haze and reflections
DETAIL_SIZE         equ   512
DETAIL_ROW          equ   DETAIL_SIZE + 1               ;The first column and row are repeated
WAVE_SIZE           equ   256
TREE_CELL           equ   128                           ;Size of a tree in the picture
TREE_COLS           equ   8                             ;Shapes
TREE_ROWS           equ   16                            ;Heights of the camera, steps of 5.5 degrees
TREE_MIPS           equ   5
SPRITE_MAX          equ   16000                         ;Trees per picture
SPRITE_SLOTS        equ   2048                          ;Distances for sorting [m]
LIGHT_BAND          equ   16                            ;Rows per step of a thread
LIGHT_THREADS       equ   32

;Work area of a thread. All values exist 4 times
LIGHTCTX struc
  r4DX          REAL4     4 dup(?)                      ;Direction of 4 pixels, z of the camera = 1
  r4DY          REAL4     4 dup(?)
  r4DZ          REAL4     4 dup(?)
  r4StepX       REAL4     4 dup(?)                      ;Change per 4 pixels
  r4StepY       REAL4     4 dup(?)
  r4StepZ       REAL4     4 dup(?)
  r4RowX        REAL4     4 dup(?)                      ;Direction of the first pixels in row 0
  r4RowY        REAL4     4 dup(?)
  r4RowZ        REAL4     4 dup(?)
  r4DownX       REAL4     4 dup(?)                      ;Change per row
  r4DownY       REAL4     4 dup(?)
  r4DownZ       REAL4     4 dup(?)
  r4SunX        REAL4     4 dup(?)
  r4SunY        REAL4     4 dup(?)
  r4SunZ        REAL4     4 dup(?)
  r4One         REAL4     4 dup(?)
  r4Half        REAL4     4 dup(?)
  r4Tiny        REAL4     4 dup(?)
  r4Zero        REAL4     4 dup(?)
  r4SkyLow      REAL4     4 dup(?)                      ;Lowest direction in Sky.jpg
  r4SkyMid      REAL4     4 dup(?)
  r4SkyRad      REAL4     4 dup(?)
  r4SmallMid    REAL4     4 dup(?)
  r4SmallRad    REAL4     4 dup(?)
  r4HazeCube    REAL4     4 dup(?)                      ;1/m
  r4HazeLine    REAL4     4 dup(?)
  r4Eighth      REAL4     4 dup(?)
  r4FineU       REAL4     4 dup(?)                      ;Place of the camera in the pictures that are repeated
  r4FineV       REAL4     4 dup(?)
  r4FineK       REAL4     4 dup(?)                      ;Pictures per meter
  r4MidU        REAL4     4 dup(?)
  r4MidV        REAL4     4 dup(?)
  r4MidK        REAL4     4 dup(?)
  r4SpotU       REAL4     4 dup(?)
  r4SpotV       REAL4     4 dup(?)
  r4SpotK       REAL4     4 dup(?)
  r4CloudU      REAL4     4 dup(?)
  r4CloudV      REAL4     4 dup(?)
  r4CloudK      REAL4     4 dup(?)
  r4WaveU       REAL4     4 dup(?)
  r4WaveV       REAL4     4 dup(?)
  r4WaveK       REAL4     4 dup(?)
  r4SwellU      REAL4     4 dup(?)
  r4SwellV      REAL4     4 dup(?)
  r4SwellK      REAL4     4 dup(?)
  r4FinePix     REAL4     4 dup(?)                      ;Fades out where the structure is smaller than the pixels
  r4MidPix      REAL4     4 dup(?)
  r4FineAmp     REAL4     4 dup(?)
  r4MidAmp      REAL4     4 dup(?)
  r4SpotAmp     REAL4     4 dup(?)
  r4CloudAmp    REAL4     4 dup(?)
  r4Texel       REAL4     4 dup(?)                      ;DETAIL_SIZE*128
  r4Unit        REAL4     4 dup(?)                      ;1/(255*128*128)
  r4WaveAmp     REAL4     4 dup(?)
  r4WaveFar     REAL4     4 dup(?)
  r4Byte        REAL4     4 dup(?)                      ;255.0
  r4Shade       REAL4     4 dup(?)                      ;256.0
  r4Glint       REAL4     4 dup(?)
  r4DeepB       REAL4     4 dup(?)                      ;Color of the water, seen from above
  r4DeepG       REAL4     4 dup(?)
  r4DeepR       REAL4     4 dup(?)
  r4Fres0       REAL4     4 dup(?)
  dMask7F       DWORD     4 dup(?)
  dWrap         DWORD     4 dup(?)                      ;DETAIL_SIZE - 1
  dWrapWave     DWORD     4 dup(?)
  wRowStep      WORD      8 dup(?)                      ;1, DETAIL_ROW
  wInvert       WORD      8 dup(?)                      ;128, 0
  wColor        WORD      8 dup(?)                      ;255, 255, 255, 0
  dAbs          DWORD     4 dup(?)
  ;Results
  r4Z4          REAL4     4 dup(?)
  r4Len         REAL4     4 dup(?)                      ;Length of the direction
  r4Dist        REAL4     4 dup(?)                      ;[m]
  r4PX          REAL4     4 dup(?)                      ;Place, seen from the camera
  r4PZ          REAL4     4 dup(?)
  r4NX          REAL4     4 dup(?)
  r4NZ          REAL4     4 dup(?)
  r4Sum         REAL4     4 dup(?)
  r4Tmp         REAL4     4 dup(?)
  r4Fade        REAL4     4 dup(?)
  r4RX          REAL4     4 dup(?)
  r4RY          REAL4     4 dup(?)
  r4RZ          REAL4     4 dup(?)
  dU            DWORD     4 dup(?)
  dV            DWORD     4 dup(?)
  dIdx          DWORD     4 dup(?)
  dWet          DWORD     4 dup(?)                      ;Masks
  dLand         DWORD     4 dup(?)
  dSky          DWORD     4 dup(?)
  dPlain        DWORD     4 dup(?)
  r4ShadowU     REAL4     4 dup(?)                      ;First corner of the shadow, seen from the camera
  r4ShadowV     REAL4     4 dup(?)
  r4ShadowK     REAL4     4 dup(?)                      ;Elements per meter
  r4ShadowEnd   REAL4     4 dup(?)
  wHaze         WORD      8 dup(?)                      ;Color of the haze, 2 times
  dPix          DWORD     4 dup(?)
  ClPlace       REAL4     4 dup(?)                      ;Clouds: camera [cells]
  ClDir         REAL4     4 dup(?)                      ;Present view
  ClTone        REAL4     4 dup(?)
  ClRow         REAL4     4 dup(?)                      ;Direction of the first view, x y z 0
  ClStep        REAL4     4 dup(?)                      ;Change per view
  ClDown        REAL4     4 dup(?)                      ;Change per row
  ClView        REAL4     4 dup(?)
  ClOldRow      REAL4     4 dup(?)                      ;Place in the last picture: column, row, divisor
  ClOldStep     REAL4     4 dup(?)
  ClOldDown     REAL4     4 dup(?)
  ClOld         REAL4     4 dup(?)
  ClOldMax      REAL4     4 dup(?)
  xDelta        XWORD     ?                             ;Depth buffer - pixels
  pSky          POINTER   ?
  pSkyTable     POINTER   ?                             ;Offsets of the columns and the rows of the sky
  pSmall        POINTER   ?
  pFine         POINTER   ?                             ;DETAIL_ROW x DETAIL_ROW BYTEs each
  pCloud        POINTER   ?
  pSpot         POINTER   ?
  pWaves        POINTER   ?
  pShadow       POINTER   ?                             ;SHADOW_SIZE x SHADOW_SIZE REAL4
  r4Shadow      REAL4     ?                             ;Strength, 0 = no shadow of the plane
  pLight        POINTER   ?
  dGroups       DWORD     ?
LIGHTCTX ends
CTX_BYTES           equ   (sizeof(LIGHTCTX) + 63) and (not 63)

;Tree in the picture
ENLARGECOL struc
  dPlace        DWORD     ?                             ;Bytes to the left pixel
  dUnused       DWORD     ?
  wPart         WORD      4 dup(?)                      ;Part of the right pixel, 0..128
ENLARGECOL ends

TREESPRITE struc
  wLit          WORD      8 dup(?)                      ;Direction of the sun in the picture of the tree
  wTint         WORD      8 dup(?)                      ;Color
  wAdd          WORD      8 dup(?)                      ;Haze
  sdTop         SDWORD    ?
  sdBottom      SDWORD    ?
  r4X           REAL4     ?                             ;Middle
  r4Y           REAL4     ?
  r4UX          REAL4     ?                             ;Texels per pixel
  r4UY          REAL4     ?
  r4VX          REAL4     ?
  r4VY          REAL4     ?
  r4Reach       REAL4     ?
  r4Inv         REAL4     ?                             ;1/z
  r4Cell        REAL4     ?                             ;Size of the picture in texels
  sdBase        SDWORD    ?                             ;Light everywhere
  dCover        DWORD     ?                             ;0..256
  dRow          DWORD     ?                             ;Texels per row
  dMix          DWORD     ?                             ;Part of the next height of the camera, 0..128
  dNext         DWORD     ?                             ;Next tree at the same distance
  pTexels       POINTER   ?
  dNextPic      DWORD     ?                             ;Bytes to the picture for the next height of the camera
if TARGET_BITNESS eq 32
  dUnused       DWORD     2 dup(?)
else
  dUnused       DWORD     1 dup(?)
endif
TREESPRITE ends

CabinRows proto pCabin:POINTER, sdFrom:SDWORD, sdTo:SDWORD
CloudBegin proto pCloud:POINTER, pCam:POINTER, pCtx:POINTER
CloudRows proto pCtx:POINTER, pCloud:POINTER, sdFrom:SDWORD, sdTo:SDWORD
CloudMixRow proto pCtx:POINTER, pCloud:POINTER, pFirst:POINTER, dRow:DWORD, dGroups:DWORD

Object FlightLight, FlightLightID, Primer
  VirtualMethod   AddTrees,         $ObjPtr(D3RasterCamera), POINTER, DWORD
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), REAL4
  VirtualMethod   FindTrees,        $ObjPtr(D3RasterCamera), POINTER
  RedefineMethod  Init,             POINTER
  VirtualMethod   Enlarge,          $ObjPtr(D3RasterCamera), $ObjPtr(D3RasterCamera)
  StaticMethod    RunStage,         DWORD
  StaticMethod    MakeDetail
  VirtualMethod   MakeShadow,       POINTER, DWORD, POINTER, DWORD, POINTER, REAL4
  StaticMethod    MakeSky
  StaticMethod    MakeTreePictures
  VirtualMethod   Prepare,          $ObjPtr(D3RasterCamera)

  DefineVariable  pSky,             POINTER,      NULL
  DefineVariable  pSkyTable,        POINTER,      NULL    ;SKY_SIZE + 1 DWORDs for the columns, then for the rows
  DefineVariable  pSmall,           POINTER,      NULL
  DefineVariable  pDetail,          POINTER,      NULL    ;3 tables
  DefineVariable  pWaves,           POINTER,      NULL
  DefineVariable  pShadow,          POINTER,      NULL    ;Shadow of the plane and work memory of the same size
  DefineVariable  r4Shadow,         REAL4,        0.0     ;Strength, 0 = none
  DefineVariable  ShadowPos,        D3Vector,     {}
  DefineVariable  pTreePics,        POINTER,      NULL    ;All sizes
  DefineVariable  pMips,            POINTER,      TREE_MIPS dup(NULL)
  DefineVariable  pSprites,         POINTER,      NULL
  DefineVariable  pCtx,             POINTER,      NULL    ;LIGHTCTX for each thread
  DefineVariable  dSprites,         DWORD,        0
  DefineVariable  dSlots,           DWORD,        SPRITE_SLOTS dup(0)
  DefineVariable  pSorted,          POINTER,      NULL    ;-> DWORDs, numbers of the trees, the farthest first
  DefineVariable  pPixels,          POINTER,      NULL
  DefineVariable  dRowPixels,       DWORD,        0
  DefineVariable  dSizeX,           DWORD,        0
  DefineVariable  dSizeY,           DWORD,        0
  DefineVariable  dReady,           DWORD,        FALSE
  DefineVariable  SpriteX,          REAL4,        0.0     ;Direction of "up" on the screen
  DefineVariable  SpriteY,          REAL4,        0.0
  DefineVariable  dThreads,         DWORD,        0
  DefineVariable  hStart,           HANDLE,       0
  DefineVariable  hReady,           HANDLE,       0
  DefineVariable  hThreads,         HANDLE,       LIGHT_THREADS dup(0)
  DefineVariable  dNextBand,        DWORD,        0
  DefineVariable  pCabin,           POINTER,      NULL    ;-> FlightCabin, set by its method Draw
  DefineVariable  pClouds,          POINTER,      NULL    ;-> FlightCloud or NULL, set by the owner
  DefineVariable  dCloudRows,       DWORD,        0       ;Rows of views, 0 = no clouds
  DefineVariable  CloudX,           REAL4,        0.0     ;Place in the table of the shadows - place on the ground [m]
  DefineVariable  CloudZ,           REAL4,        0.0
  DefineVariable  dBandRows,        DWORD,        0       ;Rows of the picture that the threads calculate
  DefineVariable  pGoal,            POINTER,      NULL    ;Larger picture, see Enlarge
  DefineVariable  dGoalX,           DWORD,        0
  DefineVariable  dGoalRow,         DWORD,        0       ;Pixels from row to row
  DefineVariable  dStepY,           DWORD,        0       ;Rows per row of the larger picture*65536
  DefineVariable  pColumns,         POINTER,      NULL    ;-> ENLARGECOL for each column
  DefineVariable  dColumns,         DWORD,        0       ;Width that the columns are made for
  DefineVariable  dColumnsFrom,     DWORD,        0
  DefineVariable  dStage,           DWORD,        0       ;STAGE_xxx
  DefineVariable  pSmooth,          POINTER,      NULL    ;Lists of the changed pixels
  DefineVariable  dSmoothBytes,     DWORD,        0
  DefineVariable  dBusy,            DWORD,        0
  DefineVariable  dStop,            DWORD,        FALSE
ObjectEnd

.const
align 16
LtEdge          REAL4     4 dup(0.10)                   ;Difference of the depth that is an edge
LtEdgeMin       REAL4     4 dup(4.0e-5)
LtNear          REAL4     4 dup(0.0667)                 ;1/15 m
LtContrast      BYTE      16 dup(10)
LtMatGround     DWORD     4 dup(32)                     ;Limits between the materials
LtMatModel      DWORD     4 dup(96)
LtMatWater      DWORD     4 dup(160)
LtHalo          REAL4     4 dup(52.0)                   ;Light around the sun
LtDisc          REAL4     4 dup(620.0)
LtFlat          REAL4     4 dup(0.02)                   ;Smallest slope
LtMirror        REAL4     4 dup(0.88)
LtCount         REAL4     0.0, 1.0, 2.0, 3.0
LtFour          REAL4     4 dup(4.0)
LtBias          WORD      128, 128, 0, 0, 0, 0, 0, 0
r4LtSkyRad      REAL4     922.5225                      ;1024/1.11: the border of Sky.jpg is 6 degrees below the horizon
r4LtSmallRad    REAL4     115.3153                      ;128/1.11
r4LtHazeCube    REAL4     1.6e-4                        ;1/6250 m
r4LtHazeLine    REAL4     2.2e-5                        ;1/45 km
r4LtFine        REAL4     0.0833333                     ;1/12 m: size of the repeated pictures
r4LtMid         REAL4     0.0061                        ;1/164 m
r4LtSpot        REAL4     0.00043                       ;1/2300 m
r4LtWave        REAL4     0.041                         ;1/24 m
r4LtSwell       REAL4     0.0071                        ;1/140 m
r4LtTable       REAL4     512.0                         ;DETAIL_SIZE
r4LtByte        REAL4     0.0039215686                  ;1/255
r4LtShadowK     REAL4     5.3333333                     ;SHADOW_SIZE/SHADOW_METERS
r4LtShadow      REAL4     0.42                          ;Strength of the shadows of the clouds
r4LtCloud       REAL4     9.765625e-5                   ;Clouds are repeated after 10240 m

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LoadPixels
; Purpose:    Load a picture from the resources.
; Arguments:  Arg1: -> Name.
;             Arg2: Width that it must have.
;             Arg3: Height.
; Return:     xax -> Pixels, 4 BYTEs each, first row on top, or NULL. Release it with VirtualFree.

LoadPixels proc uses xbx xdi, pName:POINTER, dWidth:DWORD, dHigh:DWORD
  local hBmp:HBITMAP, Bmp:BITMAP, Bmi:BITMAPINFOHEADER, hScreen:HDC

  xor ebx, ebx
  invoke LoadPngFromResource, pName                     ;GDI+ reads JPG too
  .if xax != 0
    mov hBmp, xax
    invoke GetObject, hBmp, sizeof Bmp, addr Bmp
    mov eax, Bmp.bmWidth
    mov ecx, Bmp.bmHeight
    .if eax == dWidth && ecx == dHigh
      imul eax, ecx
      shl eax, 2
      invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
      mov xbx, xax
      .if xax != NULL
        invoke MemZero, addr Bmi, sizeof Bmi
        mov Bmi.biSize, sizeof Bmi
        m2m Bmi.biWidth, dWidth, eax
        mov eax, dHigh
        neg eax
        mov Bmi.biHeight, eax
        mov Bmi.biPlanes, 1
        mov Bmi.biBitCount, 32
        mov hScreen, $invoke(GetDC, 0)
        invoke GetDIBits, hScreen, hBmp, 0, dHigh, xbx, addr Bmi, DIB_RGB_COLORS
        mov edi, eax
        invoke ReleaseDC, 0, hScreen
        .if edi != dHigh
          invoke VirtualFree, xbx, 0, MEM_RELEASE
          xor ebx, ebx
        .endif
      .endif
    .endif
    invoke DeleteObject, hBmp
  .endif
  mov xax, xbx
  ret
LoadPixels endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HalvePixels
; Purpose:    Reduce a picture to half of its size at the same place in memory.
; Arguments:  Arg1: -> Pixels.
;             Arg2: Width, power of 2.
;             Arg3: Height.
; Return:     Nothing.

HalvePixels proc uses xbx xdi xsi, pPix:POINTER, dSize:DWORD, dHigh:DWORD
  mov xsi, pPix
  mov xdi, xsi
  mov ecx, dSize
  lea xdx, [4*xcx]                                      ;Bytes per row
  pxor xmm5, xmm5
  mov eax, 2                                            ;Rounding
  movd xmm4, eax
  pshuflw xmm4, xmm4, 0
  mov ebx, dHigh
  shr ebx, 1
  .while ebx != 0
    mov ecx, dSize
    shr ecx, 1
    .while ecx != 0
      movq xmm0, QWORD ptr [xsi]
      movq xmm1, QWORD ptr [xsi + xdx]
      punpcklbw xmm0, xmm5
      punpcklbw xmm1, xmm5
      paddw xmm0, xmm1
      pshufd xmm1, xmm0, 01001110b
      paddw xmm0, xmm1
      paddw xmm0, xmm4
      psrlw xmm0, 2
      packuswb xmm0, xmm0
      movd DWORD ptr [xdi], xmm0
      add xsi, 8
      add xdi, 4
      dec ecx
    .endw
    add xsi, xdx
    dec ebx
  .endw
  ret
HalvePixels endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LightTexture
; Purpose:    Create a texture for D3RasterCamera. Compared to D3CreateTexture it can have 1024 x 1024
;             pixels and the upper byte of all pixels is 255. This is needed for the material.
; Arguments:  Arg1: -> Name of the resource.
; Return:     xax -> D3TEXTURE or NULL. Release it with VirtualFree.

LightTexture proc uses xbx xdi xsi, pName:POINTER
  local dSize:DWORD, pPix:POINTER, pTex:POINTER, pMem:POINTER, dLevel:DWORD

  mov dSize, 1024                                       ;Largest size
  .while TRUE
    invoke LoadPixels, pName, dSize, dSize
    .break .if xax != NULL
    shr dSize, 1
    .if dSize < 64                                      ;Smallest size
      xor eax, eax
      ret
    .endif
  .endw
  mov pPix, xax
  mov eax, dSize
  inc eax
  imul eax, eax
  shl eax, 3                                            ;The sum of all (Size + 1)^2 is smaller than 2*(Size + 1)^2
  add eax, sizeof(D3TEXTURE) + 4096
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov pTex, xax
  .if xax != NULL
    mov xbx, xax
    add xax, sizeof D3TEXTURE
    mov pMem, xax
    mov eax, dSize
    imul eax, eax
    cvtsi2ss xmm0, eax
    movss [xbx].D3TEXTURE.r4Area, xmm0
    mov dLevel, 0
    .while TRUE
      invoke D3InitMip, xbx, dSize, pMem
      mov xsi, pPix
      mov xdi, pMem
      mov edx, dSize
      .while edx != 0
        mov ecx, dSize
        .while ecx != 0
          mov eax, [xsi]
          or eax, 0FF000000h
          mov [xdi], eax
          add xsi, 4
          add xdi, 4
          dec ecx
        .endw
        add xdi, 4                                      ;Column for the filter
        dec edx
      .endw
      invoke D3WrapMip, pMem, dSize
      mov eax, dSize
      inc eax
      imul eax, eax
      shl eax, 2
      add pMem, xax
      .break .if dSize == 1 || dLevel == D3R_MAX_MIPS - 1
      invoke HalvePixels, pPix, dSize, dSize
      shr dSize, 1
      inc dLevel
      add xbx, sizeof D3MIP
    .endw
    mov xbx, pTex
    m2m [xbx].D3TEXTURE.dMaxMip, dLevel, eax
  .endif
  invoke VirtualFree, pPix, 0, MEM_RELEASE
  mov xax, pTex
  ret
LightTexture endp

; ==================================================================================================
;    Macros for 4 pixels. xbx -> LIGHTCTX, xdi -> pixels
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      SkySample
; Purpose:    Read 4 colors from a picture of the sky, mixed from 4 texels each.
; Arguments:  Arg1: Name of the pointer in LIGHTCTX.
;             Arg2: Texels per row.
; Note:       xmm0, xmm1 = column and row*128. Result: xmm5 = 4 pixels. Changes eax, ecx, xdx, xsi and all xmm.

SkyPixel macro Index:req, Size:req, Target:req
  if Size eq SKY_SIZE
    ;;The texels are stored in blocks, see MakeSky
    movzx eax, WORD ptr [xbx].LIGHTCTX.dIdx[4*Index]
    movzx ecx, WORD ptr [xbx].LIGHTCTX.dIdx[4*Index + 2]
    mov xsi, [xbx].LIGHTCTX.pSkyTable
    mov edx, [xsi + 4*xcx + 4*(SKY_SIZE + 1)]           ;;Row
    mov ecx, [xsi + 4*xcx + 4*(SKY_SIZE + 2)]           ;;Next row
    add xdx, [xbx].LIGHTCTX.pSky
    add xcx, [xbx].LIGHTCTX.pSky
    push xdi
    mov edi, [xsi + 4*xax]                              ;;Column
    mov eax, [xsi + 4*xax + 4]                          ;;Next column
    movd xmm0, DWORD ptr [xdx + xdi]
    movd xmm2, DWORD ptr [xdx + xax]
    movd xmm1, DWORD ptr [xcx + xdi]
    punpckldq xmm0, xmm2
    movd xmm2, DWORD ptr [xcx + xax]
    punpckldq xmm1, xmm2
    pop xdi
  else
    mov eax, [xbx].LIGHTCTX.dIdx[4*Index]
    movq xmm0, QWORD ptr [xsi + 4*xax]
    movq xmm1, QWORD ptr [xsi + 4*xax + 4*Size]
  endif
  punpcklbw xmm0, xmm7
  punpcklbw xmm1, xmm7
  movd xmm2, [xbx].LIGHTCTX.dV[4*Index]
  pshuflw xmm2, xmm2, 0
  punpcklqdq xmm2, xmm2
  psubw xmm1, xmm0
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1
  movdqa Target, xmm0
  psrldq Target, 8                                      ;;Right texel
  movd xmm2, [xbx].LIGHTCTX.dU[4*Index]
  pshuflw xmm2, xmm2, 0
  psubw Target, xmm0
  pmullw Target, xmm2
  psraw Target, 7
  paddw Target, xmm0
endm

SkySample macro Name:req, Size:req
  cvtps2dq xmm0, xmm0
  cvtps2dq xmm1, xmm1
  movdqa xmm2, xmm0
  movdqa xmm3, xmm1
  pand xmm2, OWORD ptr [xbx].LIGHTCTX.dMask7F
  pand xmm3, OWORD ptr [xbx].LIGHTCTX.dMask7F
  movdqa OWORD ptr [xbx].LIGHTCTX.dU, xmm2
  movdqa OWORD ptr [xbx].LIGHTCTX.dV, xmm3
  psrad xmm0, 7
  psrad xmm1, 7
  if Size eq SKY_SIZE
    pslld xmm1, 16                                      ;;Column and row as WORDs
  else
    pslld xmm1, 8                                       ;;256 = 2^8
  endif
  paddd xmm0, xmm1
  movdqa OWORD ptr [xbx].LIGHTCTX.dIdx, xmm0
  mov xsi, [xbx].LIGHTCTX.Name
  pxor xmm7, xmm7
  SkyPixel 0, Size, xmm5
  SkyPixel 1, Size, xmm3
  punpcklqdq xmm5, xmm3
  SkyPixel 2, Size, xmm6
  SkyPixel 3, Size, xmm3
  punpcklqdq xmm6, xmm3
  packuswb xmm5, xmm6
endm

; --------------------------------------------------------------------------------------------------
; Macro:      Structure
; Purpose:    Read 4 values from a table that is repeated, mixed from 4 elements each.
; Arguments:  Arg1: Name of the pointer in LIGHTCTX.
;             Arg2: Prefix of place and scale: r4xxxU, r4xxxV, r4xxxK.
; Note:       Result: xmm0 = 0..1. Changes eax, xsi and all xmm.

Structure macro Name:req, Prefix:req
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PX
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PZ
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4&Prefix&K
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4&Prefix&K
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4&Prefix&U
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4&Prefix&V
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Texel
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Texel
  cvtps2dq xmm0, xmm0
  cvtps2dq xmm1, xmm1
  movdqa xmm4, xmm0
  movdqa xmm6, xmm1
  pand xmm4, OWORD ptr [xbx].LIGHTCTX.dMask7F
  pand xmm6, OWORD ptr [xbx].LIGHTCTX.dMask7F
  psrad xmm0, 7
  psrad xmm1, 7
  pand xmm0, OWORD ptr [xbx].LIGHTCTX.dWrap
  pand xmm1, OWORD ptr [xbx].LIGHTCTX.dWrap
  pslld xmm1, 16
  por xmm0, xmm1
  pmaddwd xmm0, OWORD ptr [xbx].LIGHTCTX.wRowStep
  mov xsi, [xbx].LIGHTCTX.Name
  for Index, <0, 1, 2, 3>
    if Index ne 0
      psrldq xmm0, 4
    endif
    movd eax, xmm0
    pinsrw xmm2, WORD ptr [xsi + xax], 2*Index
    pinsrw xmm2, WORD ptr [xsi + xax + DETAIL_ROW], 2*Index + 1
  endm
  pxor xmm7, xmm7
  movdqa xmm3, xmm2
  punpcklbw xmm2, xmm7
  punpckhbw xmm3, xmm7
  ;Weights: 128 - f, f
  movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.wInvert
  psubd xmm1, xmm4
  pslld xmm4, 16
  por xmm4, xmm1
  movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.wInvert
  psubd xmm1, xmm6
  pslld xmm6, 16
  por xmm6, xmm1
  movdqa xmm1, xmm4
  punpckldq xmm4, xmm4
  punpckhdq xmm1, xmm1
  pmaddwd xmm2, xmm4
  pmaddwd xmm3, xmm1
  packssdw xmm2, xmm3
  pmaddwd xmm2, xmm6
  cvtdq2ps xmm0, xmm2
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Unit
endm

; --------------------------------------------------------------------------------------------------
; Macro:      HazePart
; Purpose:    Part of the haze: 1 - exp(-x), x = (distance*r4HazeCube)^3 + distance*r4HazeLine.
; Note:       exp(-x) is replaced by (1 - x/8)^8. Result: xmm0 = 0..1. Changes xmm1.

HazePart macro
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Dist
  movaps xmm1, xmm0
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4HazeCube
  movaps xmm2, xmm1
  mulps xmm1, xmm1
  mulps xmm1, xmm2
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4HazeLine
  addps xmm0, xmm1
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Eighth
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm1, xmm0
  maxps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
  mulps xmm1, xmm1
  mulps xmm1, xmm1
  mulps xmm1, xmm1
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm0, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      MixHaze
; Purpose:    Mix 4 colors with the haze and write the pixels of a mask.
; Arguments:  Arg1: Name of the mask in LIGHTCTX.
; Note:       xmm5 = 4 pixels. Changes xmm0-xmm4, xmm6 and xmm7.

MixHaze macro Mask:req
  HazePart
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Shade
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Half           ;;0..128
  cvtps2dq xmm0, xmm0
  packssdw xmm0, xmm0
  punpcklwd xmm0, xmm0
  pxor xmm7, xmm7
  movdqa xmm6, xmm5
  punpcklbw xmm5, xmm7
  punpckhbw xmm6, xmm7
  movdqa xmm2, OWORD ptr [xbx].LIGHTCTX.wHaze
  movdqa xmm3, xmm2
  psubw xmm2, xmm5
  psubw xmm3, xmm6
  pshufd xmm1, xmm0, 01010000b
  pshufd xmm4, xmm0, 11111010b
  pmullw xmm2, xmm1
  pmullw xmm3, xmm4
  psraw xmm2, 7
  psraw xmm3, 7
  paddw xmm5, xmm2
  paddw xmm6, xmm3
  packuswb xmm5, xmm6
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.Mask
  pand xmm5, xmm0
  pandn xmm0, OWORD ptr [xdi]
  por xmm5, xmm0
  movdqa OWORD ptr [xdi], xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      AddStructure
; Purpose:    Add the fine structure of the ground to r4Sum, less where it is smaller than the pixels.
; Arguments:  Arg1: Mid or Fine.

AddStructure macro Item:req
  local Skip
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Fade
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4&Item&Pix
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm0, xmm1
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movaps xmm1, xmm0
  cmpneqps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movmskps eax, xmm1
  test eax, eax
  jz Skip                                             ;Many pixels: too far
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4&Item&Amp
  movaps OWORD ptr [xbx].LIGHTCTX.r4RX, xmm0
  Structure pFine, Item
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Half
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4RX
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Sum
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
Skip:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      WideStructure
; Purpose:    Read a value from a table with wide structures. It is used for 4 pixels.
; Arguments:  Arg1: Name of the pointer in LIGHTCTX.
;             Arg2: Prefix of place and scale: r4xxxU, r4xxxV, r4xxxK.
; Note:       xmm6, xmm7 = x and z, seen from the camera. Result: xmm0 = 0..1, 4 times.
;             Changes ecx, edx, xsi and xmm1-xmm4.

WideStructure macro Name:req, Prefix:req
  movss xmm2, xmm6
  mulss xmm2, [xbx].LIGHTCTX.r4&Prefix&K
  addss xmm2, [xbx].LIGHTCTX.r4&Prefix&U
  mulss xmm2, r4LtTable
  movss xmm3, xmm7
  mulss xmm3, [xbx].LIGHTCTX.r4&Prefix&K
  addss xmm3, [xbx].LIGHTCTX.r4&Prefix&V
  mulss xmm3, r4LtTable
  cvtss2si ecx, xmm2                                    ;;The table is shifted by half an element, not visible
  cvtss2si edx, xmm3
  cvtsi2ss xmm0, ecx
  subss xmm2, xmm0
  addss xmm2, r4MtHalf                                  ;;0..1
  cvtsi2ss xmm0, edx
  subss xmm3, xmm0
  addss xmm3, r4MtHalf
  and ecx, DETAIL_SIZE - 1
  and edx, DETAIL_SIZE - 1
  imul edx, edx, DETAIL_ROW
  add edx, ecx
  mov xsi, [xbx].LIGHTCTX.Name
  add xsi, xdx
  movzx ecx, BYTE ptr [xsi]
  cvtsi2ss xmm0, ecx
  movzx ecx, BYTE ptr [xsi + 1]
  cvtsi2ss xmm1, ecx
  subss xmm1, xmm0
  mulss xmm1, xmm2
  addss xmm0, xmm1
  movzx ecx, BYTE ptr [xsi + DETAIL_ROW]
  cvtsi2ss xmm1, ecx
  movzx ecx, BYTE ptr [xsi + DETAIL_ROW + 1]
  cvtsi2ss xmm4, ecx
  subss xmm4, xmm1
  mulss xmm4, xmm2
  addss xmm1, xmm4
  subss xmm1, xmm0
  mulss xmm1, xmm3
  addss xmm0, xmm1
  mulss xmm0, r4LtByte
  shufps xmm0, xmm0, 0
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  LightRow
; Purpose:    Complete a row of the picture.
; Arguments:  Arg1: -> LIGHTCTX. The directions of the first pixels are set.
;             Arg2: -> First pixel.
; Return:     Nothing.
; Note:       Changes all xmm.

LightRow proc uses xbx xdi xsi, pCtx:POINTER, pFirst:POINTER
  mov xbx, pCtx
  mov xdi, pFirst
  align 16
@@Next:
  ;Kind of the pixels
  mov xdx, [xbx].LIGHTCTX.xDelta
  movaps xmm0, OWORD ptr [xdi + xdx]                    ;1/z
  movaps xmm1, xmm0
  cmpeqps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movaps OWORD ptr [xbx].LIGHTCTX.dSky, xmm1
  movdqa xmm2, OWORD ptr [xdi]
  psrld xmm2, 24
  movdqa xmm3, xmm2
  pcmpgtd xmm3, OWORD ptr LtMatWater
  movdqa OWORD ptr [xbx].LIGHTCTX.dWet, xmm3
  movdqa xmm4, xmm2
  pcmpgtd xmm4, OWORD ptr LtMatGround
  movdqa xmm5, xmm3
  pandn xmm5, xmm4
  movdqa OWORD ptr [xbx].LIGHTCTX.dLand, xmm5
  movdqa xmm6, xmm2
  pcmpgtd xmm6, OWORD ptr LtMatModel
  movdqa OWORD ptr [xbx].LIGHTCTX.dPlain, xmm6
  movmskps eax, xmm1
  movmskps ecx, xmm4
  or ecx, eax
  jz @@Done                                             ;Only cockpit

  ;Length of the directions
  movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4DX
  mulps xmm2, xmm2
  movaps xmm3, OWORD ptr [xbx].LIGHTCTX.r4DY
  mulps xmm3, xmm3
  addps xmm2, xmm3
  movaps xmm3, OWORD ptr [xbx].LIGHTCTX.r4DZ
  mulps xmm3, xmm3
  addps xmm2, xmm3
  sqrtps xmm2, xmm2
  movaps OWORD ptr [xbx].LIGHTCTX.r4Len, xmm2
  test eax, eax
  jz @@Solid

  ;---- Sky ----
  movaps xmm3, xmm2
  mulps xmm3, OWORD ptr [xbx].LIGHTCTX.r4SkyLow
  maxps xmm3, OWORD ptr [xbx].LIGHTCTX.r4DY
  addps xmm3, xmm2
  movaps xmm4, OWORD ptr [xbx].LIGHTCTX.r4SkyRad
  divps xmm4, xmm3
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4DX
  mulps xmm0, xmm4
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SkyMid
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4DZ
  mulps xmm1, xmm4
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SkyMid
  SkySample pSky, SKY_SIZE
  ;Sun: s = cosine of the angle to it
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4DX
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SunX
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4DY
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SunY
  addps xmm0, xmm1
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4DZ
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SunZ
  addps xmm0, xmm1
  divps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Len
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movmskps eax, xmm0
  repeat 5
    mulps xmm0, xmm0                                    ;;s^32
  endm
  movaps xmm1, xmm0
  repeat 6
    mulps xmm1, xmm1                                    ;;s^2048
  endm
  mulps xmm0, OWORD ptr LtHalo
  mulps xmm1, OWORD ptr LtDisc
  addps xmm0, xmm1
  minps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Byte
  cvtps2dq xmm0, xmm0
  movdqa xmm1, xmm0
  pslld xmm1, 8
  por xmm0, xmm1
  pslld xmm1, 8
  por xmm0, xmm1
  paddusb xmm5, xmm0
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dSky
  pand xmm5, xmm0
  pandn xmm0, OWORD ptr [xdi]
  por xmm5, xmm0
  movdqa OWORD ptr [xdi], xmm5

@@Solid:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  orps xmm0, OWORD ptr [xbx].LIGHTCTX.dLand
  movmskps eax, xmm0
  test eax, eax
  jz @@Done
  ;Place of the pixels, seen from the camera
  mov xdx, [xbx].LIGHTCTX.xDelta
  movaps xmm0, OWORD ptr [xdi + xdx]
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Tiny
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4One
  divps xmm1, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.r4Z4, xmm1
  movaps xmm0, xmm1
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Len
  movaps OWORD ptr [xbx].LIGHTCTX.r4Dist, xmm0
  movaps xmm0, xmm1
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4DX
  movaps OWORD ptr [xbx].LIGHTCTX.r4PX, xmm0
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4DZ
  movaps OWORD ptr [xbx].LIGHTCTX.r4PZ, xmm1
  ;Color of the haze: the sky at the horizon in this direction
  movss xmm0, [xbx].LIGHTCTX.r4DX[4]
  movss xmm1, [xbx].LIGHTCTX.r4DZ[4]
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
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
  mov xsi, [xbx].LIGHTCTX.pSmall
  movd xmm0, DWORD ptr [xsi + 4*xax]
  pxor xmm7, xmm7
  punpcklbw xmm0, xmm7
  punpcklqdq xmm0, xmm0
  movdqa OWORD ptr [xbx].LIGHTCTX.wHaze, xmm0
  ;Shadow of the clouds: r4Tmp = light, 0..1
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  orps xmm0, OWORD ptr [xbx].LIGHTCTX.dLand
  movmskps eax, xmm0
  bsf eax, eax                                          ;First pixel that is not sky
  movss xmm6, [xbx + 4*xax].LIGHTCTX.r4PX
  movss xmm7, [xbx + 4*xax].LIGHTCTX.r4PZ
  WideStructure pCloud, Cloud
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4CloudAmp
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm1, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.r4Tmp, xmm1

  ;Shadow of the plane
  cmp [xbx].LIGHTCTX.r4Shadow, 0
  je @@NoShadow
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PX
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4ShadowU
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4ShadowK
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PZ
  subps xmm1, OWORD ptr [xbx].LIGHTCTX.r4ShadowV
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4ShadowK
  movaps xmm2, xmm0
  minps xmm2, xmm1
  movaps xmm3, xmm0
  maxps xmm3, xmm1
  movaps xmm4, OWORD ptr [xbx].LIGHTCTX.dPlain
  andnps xmm4, OWORD ptr [xbx].LIGHTCTX.dLand
  movaps xmm5, OWORD ptr [xbx].LIGHTCTX.r4Zero
  cmpleps xmm5, xmm2
  andps xmm4, xmm5
  cmpltps xmm3, OWORD ptr [xbx].LIGHTCTX.r4ShadowEnd
  andps xmm4, xmm3
  movmskps eax, xmm4
  test eax, eax
  jz @@NoShadow
  movaps OWORD ptr [xbx].LIGHTCTX.r4RX, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.r4RZ, xmm1
  for Index, <0, 1, 2, 3>
    .if eax & (1 shl Index)
      cvttss2si ecx, [xbx].LIGHTCTX.r4RX[4*Index]
      cvttss2si edx, [xbx].LIGHTCTX.r4RZ[4*Index]
      cvtsi2ss xmm4, ecx
      cvtsi2ss xmm5, edx
      movss xmm2, [xbx].LIGHTCTX.r4RX[4*Index]
      subss xmm2, xmm4
      movss xmm3, [xbx].LIGHTCTX.r4RZ[4*Index]
      subss xmm3, xmm5
      imul edx, edx, SHADOW_SIZE
      add edx, ecx
      mov xsi, [xbx].LIGHTCTX.pShadow
      lea xsi, [xsi + 4*xdx]
      movss xmm0, REAL4 ptr [xsi + 4]
      subss xmm0, REAL4 ptr [xsi]
      mulss xmm0, xmm2
      addss xmm0, REAL4 ptr [xsi]
      movss xmm1, REAL4 ptr [xsi + 4*SHADOW_SIZE + 4]
      subss xmm1, REAL4 ptr [xsi + 4*SHADOW_SIZE]
      mulss xmm1, xmm2
      addss xmm1, REAL4 ptr [xsi + 4*SHADOW_SIZE]
      subss xmm1, xmm0
      mulss xmm1, xmm3
      addss xmm0, xmm1
      mulss xmm0, [xbx].LIGHTCTX.r4Shadow
      movss xmm1, r4MtOne
      subss xmm1, xmm0
      mulss xmm1, [xbx].LIGHTCTX.r4Tmp[4*Index]
      movss [xbx].LIGHTCTX.r4Tmp[4*Index], xmm1
    .endif
  endm
@@NoShadow:

  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dLand
  movmskps eax, xmm0
  test eax, eax
  jz @@Water

  ;---- Ground and shapes ----
  ;Mean size of a pixel on the ground = distance*(tangent per pixel)/sqrt(slope of the view)
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4DY
  andps xmm0, OWORD ptr [xbx].LIGHTCTX.dAbs
  divps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Len
  maxps xmm0, OWORD ptr LtFlat
  sqrtps xmm0, xmm0
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Dist
  divps xmm1, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.r4Fade, xmm1
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dLand
  movmskps eax, xmm0
  bsf eax, eax
  movss xmm6, [xbx + 4*xax].LIGHTCTX.r4PX
  movss xmm7, [xbx + 4*xax].LIGHTCTX.r4PZ
  WideStructure pSpot, Spot
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Half
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SpotAmp
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
  AddStructure Mid
  AddStructure Fine
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dPlain
  andnps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Sum
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Tmp
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Shade
  cvtps2dq xmm0, xmm0
  packssdw xmm0, xmm0
  punpcklwd xmm0, xmm0
  pshufd xmm1, xmm0, 01010000b
  pshufd xmm2, xmm0, 11111010b
  movdqa xmm5, OWORD ptr [xdi]
  pxor xmm3, xmm3
  pxor xmm4, xmm4
  movdqa xmm6, xmm5
  punpcklbw xmm3, xmm5                                  ;Color*256
  punpckhbw xmm4, xmm6
  pmulhuw xmm3, xmm1
  pmulhuw xmm4, xmm2
  packuswb xmm3, xmm4
  movdqa xmm5, xmm3
  MixHaze dLand

@@Water:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  movmskps eax, xmm0
  test eax, eax
  jz @@Done

  ;---- Water: slope of the waves from 2 sizes ----
  xorps xmm6, xmm6
  xorps xmm7, xmm7
  for Item, <Wave, Swell>
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PX
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PZ
    mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4&Item&K
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4&Item&K
    addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4&Item&U
    addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4&Item&V
    mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Shade        ;;WAVE_SIZE = 256
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Shade
    cvtps2dq xmm0, xmm0
    cvtps2dq xmm1, xmm1
    pand xmm0, OWORD ptr [xbx].LIGHTCTX.dWrapWave
    pand xmm1, OWORD ptr [xbx].LIGHTCTX.dWrapWave
    pslld xmm1, 8
    paddd xmm0, xmm1
    mov xsi, [xbx].LIGHTCTX.pWaves                      ;;8 BYTEs each: slopes as REAL4
    movd eax, xmm0
    movlps xmm2, QWORD ptr [xsi + 8*xax]
    psrldq xmm0, 4
    movd eax, xmm0
    movhps xmm2, QWORD ptr [xsi + 8*xax]
    psrldq xmm0, 4
    movd eax, xmm0
    movlps xmm3, QWORD ptr [xsi + 8*xax]
    psrldq xmm0, 4
    movd eax, xmm0
    movhps xmm3, QWORD ptr [xsi + 8*xax]
    movaps xmm4, xmm2
    shufps xmm2, xmm3, 10001000b
    shufps xmm4, xmm3, 11011101b
    addps xmm6, xmm2
    addps xmm7, xmm4
  endm
  ;Far away the waves are smaller than the pixels
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Dist
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4WaveFar
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4WaveAmp
  divps xmm1, xmm0
  mulps xmm6, xmm1
  mulps xmm7, xmm1
  movaps OWORD ptr [xbx].LIGHTCTX.r4NX, xmm6
  movaps OWORD ptr [xbx].LIGHTCTX.r4NZ, xmm7
  ;c = - direction * normal vector
  mulps xmm6, OWORD ptr [xbx].LIGHTCTX.r4DX
  mulps xmm7, OWORD ptr [xbx].LIGHTCTX.r4DZ
  addps xmm6, xmm7
  addps xmm6, OWORD ptr [xbx].LIGHTCTX.r4DY
  divps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Len
  xorps xmm0, xmm0
  subps xmm0, xmm6
  maxps xmm0, OWORD ptr LtFlat                          ;c
  movaps xmm6, xmm0
  addps xmm6, xmm6                                      ;2*c
  ;Reflected direction = direction + normal vector*2*c
  for Item, <X, Y, Z>
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4D&Item
    divps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Len
    ifidn <Item>, <Y>
      addps xmm1, xmm6
      maxps xmm1, OWORD ptr LtFlat
    else
      movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4N&Item
      mulps xmm2, xmm6
      addps xmm1, xmm2
    endif
    movaps OWORD ptr [xbx].LIGHTCTX.r4R&Item, xmm1
  endm
  ;Part of the reflection: 0.02 + 0.98*(1 - c)^5
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm1, xmm0
  maxps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movaps xmm2, xmm1
  mulps xmm1, xmm1
  mulps xmm1, xmm1
  mulps xmm1, xmm2
  mulps xmm1, OWORD ptr LtMirror
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Fres0
  movaps OWORD ptr [xbx].LIGHTCTX.r4Fade, xmm1
  ;Reflected sky
  movaps xmm4, OWORD ptr [xbx].LIGHTCTX.r4RY
  addps xmm4, OWORD ptr [xbx].LIGHTCTX.r4One
  movaps xmm3, OWORD ptr [xbx].LIGHTCTX.r4SmallRad
  divps xmm3, xmm4
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4RX
  mulps xmm0, xmm3
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SmallMid
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RZ
  mulps xmm1, xmm3
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SmallMid
  SkySample pSmall, SKY_SMALL
  movdqa OWORD ptr [xbx].LIGHTCTX.dPix, xmm5
  ;Sun in the waves
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4RX
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SunX
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RY
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SunY
  addps xmm0, xmm1
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RZ
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SunZ
  addps xmm0, xmm1
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One
  repeat 7
    mulps xmm0, xmm0                                    ;;^128
  endm
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Glint
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Tmp            ;Not in the shadow
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
  ;Color = water*(1 - f) + sky*f + sun
  pxor xmm6, xmm6
  for Item, <R, G, B>
    movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.dPix
    ifidn <Item>, <B>
      pslld xmm1, 24
    elseifidn <Item>, <G>
      pslld xmm1, 16
    else
      pslld xmm1, 8
    endif
    psrld xmm1, 24
    cvtdq2ps xmm1, xmm1
    movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Deep&Item
    mulps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Tmp
    subps xmm1, xmm2
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Fade
    addps xmm1, xmm2
    addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Sum
    minps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Byte
    cvtps2dq xmm1, xmm1
    pslld xmm6, 8
    por xmm6, xmm1
  endm
  movdqa xmm5, xmm6
  MixHaze dWet

@@Done:
  add xdi, 16                                           ;4 pixels
  for Item, <X, Y, Z>
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4D&Item
    addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Step&Item
    movaps OWORD ptr [xbx].LIGHTCTX.r4D&Item, xmm0
  endm
  dec [xbx].LIGHTCTX.dGroups
  jnz @@Next
  ret
LightRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LightTree
; Purpose:    Draw the part of a tree that lies in a band.
; Arguments:  Arg1: -> TREESPRITE.
;             Arg2: -> LIGHTCTX.
;             Arg3: -> FlightLight.
;             Arg4: First row of the band.
;             Arg5: First row below the band.
;             Arg6: FALSE = solid part of the tree, it covers the trees behind it. TRUE = soft border.
; Return:     Nothing.
; Note:       Changes all xmm.

TreeSpan macro Start:req, Step:req                      ;;Limit r4From and r4To: Low <= Start + Step*x <= High
  local Flat, Ready
  movss xmm2, Step
  movss xmm3, xmm2
  andps xmm3, OWORD ptr Mt16Abs
  comiss xmm3, $CReal4(1.0e-4)
  jb Flat
  movss xmm0, r4Low
  subss xmm0, Start
  divss xmm0, xmm2
  movss xmm1, r4High
  subss xmm1, Start
  divss xmm1, xmm2
  movss xmm3, xmm0
  minss xmm0, xmm1
  maxss xmm1, xmm3
  maxss xmm0, r4From
  movss r4From, xmm0
  minss xmm1, r4To
  movss r4To, xmm1
  jmp Ready
Flat:
  movss xmm0, Start
  comiss xmm0, r4Low
  jb @@NextRow
  comiss xmm0, r4High
  ja @@NextRow
Ready:
endm

TreeColor macro                                         ;;xmm0 = 4 WORDs: slope to the right, up, brightness, cover
  psubw xmm0, OWORD ptr LtBias
  movdqa xmm1, xmm0
  pmaddwd xmm0, OWORD ptr [xbx].TREESPRITE.wLit
  movd eax, xmm0
  sar eax, 8
  add eax, [xbx].TREESPRITE.sdBase
  mov ecx, 46                                           ;;Darkest light
  cmp eax, ecx
  cmovl eax, ecx
  pextrw ecx, xmm1, 2                                   ;;Brightness
  imul eax, ecx
  shr eax, 3                                            ;;/128*16
  pextrw ecx, xmm1, 3
  imul ecx, [xbx].TREESPRITE.dCover
  shr ecx, 9                                            ;;0..127
  movd xmm1, eax
  pshuflw xmm1, xmm1, 0
  pmulhuw xmm1, OWORD ptr [xbx].TREESPRITE.wTint
  paddw xmm1, OWORD ptr [xbx].TREESPRITE.wAdd
  movd xmm2, DWORD ptr [xdi]
  punpcklbw xmm2, xmm7
  psubw xmm1, xmm2
  movd xmm3, ecx
  pshuflw xmm3, xmm3, 0
  pmullw xmm1, xmm3
  psraw xmm1, 7
  paddw xmm1, xmm2
  packuswb xmm1, xmm1
  movd DWORD ptr [xdi], xmm1
endm

LightTree proc uses xbx xdi xsi, pSprite:POINTER, pCtx:POINTER, pLight:POINTER, sdFrom:SDWORD, sdTo:SDWORD, dSoft:DWORD
  local r4U:REAL4, r4V:REAL4, r4From:REAL4, r4To:REAL4, r4Low:REAL4, r4High:REAL4, r4Dy:REAL4, r4Dx:REAL4
  local dU:DWORD, dV:DWORD, dStepU:DWORD, dStepV:DWORD, dLeft:DWORD, sdX:SDWORD, xDelta:XWORD, dRowBytes:DWORD
  local dLowest:DWORD, dHighest:DWORD

  mov xbx, pSprite
  mov eax, [xbx].TREESPRITE.sdTop
  .if SDWORD ptr eax > sdFrom
    mov sdFrom, eax
  .endif
  mov eax, [xbx].TREESPRITE.sdBottom
  .if SDWORD ptr eax < sdTo
    mov sdTo, eax
  .endif
  mov xcx, pCtx
  m2m xDelta, [xcx].LIGHTCTX.xDelta, xax
  mov eax, [xbx].TREESPRITE.dRow
  shl eax, 2
  mov dRowBytes, eax
  ;Cover of the pixels in this pass. 224 of 255 and more is solid. Trees that fade out are only soft
  mov ecx, 2
  mov edx, 255
  .if dSoft == FALSE
    mov ecx, TREE_SOLID
  .elseif [xbx].TREESPRITE.dCover >= 250
    mov edx, TREE_SOLID - 1
  .endif
  mov dLowest, ecx
  mov dHighest, edx
  ;Limits in the picture of the tree
  m2m r4Low, $CReal4(0.54), eax                         ;The filter needs the next texel
  movss xmm0, [xbx].TREESPRITE.r4Cell
  subss xmm0, r4Low
  movss r4High, xmm0
  for Item, <U, V>
    movss xmm0, [xbx].TREESPRITE.r4&Item&X
    mulss xmm0, $CReal4(65536.0)
    cvtss2si eax, xmm0
    mov dStep&Item, eax
  endm
@@Row:
  mov eax, sdFrom
  cmp eax, sdTo
  jge @@Finished
  cvtsi2ss xmm0, eax
  addss xmm0, r4MtHalf
  subss xmm0, [xbx].TREESPRITE.r4Y
  movss r4Dy, xmm0
  movss xmm1, r4MtHalf
  subss xmm1, [xbx].TREESPRITE.r4X
  movss r4Dx, xmm1                                      ;From the middle of the tree to the middle of pixel 0
  for Item, <U, V>
    movss xmm2, [xbx].TREESPRITE.r4&Item&X
    mulss xmm2, r4Dx
    movss xmm3, [xbx].TREESPRITE.r4&Item&Y
    mulss xmm3, r4Dy
    addss xmm2, xmm3
    movss xmm3, [xbx].TREESPRITE.r4Cell
    mulss xmm3, r4MtHalf
    addss xmm2, xmm3
    movss r4&Item, xmm2
  endm
  ;Columns
  m2z r4From
  mov xsi, pLight
  mov eax, [xsi].$Obj(FlightLight).dSizeX
  dec eax
  cvtsi2ss xmm0, eax
  movss r4To, xmm0
  TreeSpan r4U, [xbx].TREESPRITE.r4UX
  TreeSpan r4V, [xbx].TREESPRITE.r4VX
  movss xmm0, r4From
  comiss xmm0, r4To
  ja @@NextRow
  addss xmm0, $CReal4(0.999)                            ;Rounded up
  cvttss2si eax, xmm0
  mov sdX, eax
  cvttss2si ecx, r4To
  sub ecx, eax
  js @@NextRow
  inc ecx
  mov dLeft, ecx
  cvtsi2ss xmm0, eax
  for Item, <U, V>
    movss xmm1, [xbx].TREESPRITE.r4&Item&X
    mulss xmm1, xmm0
    addss xmm1, r4&Item
    subss xmm1, r4MtHalf
    mulss xmm1, $CReal4(65536.0)
    cvtss2si eax, xmm1
    mov d&Item, eax
  endm
  ;The steps of small trees are large, so a rounding error can lead out of the picture of the tree
  cvttss2si edx, [xbx].TREESPRITE.r4Cell
  dec edx
  shl edx, 16                                           ;First place behind the texels
@@Check:
  cmp dU, edx                                           ;Unsigned: not below 0
  jae @@DropFirst
  cmp dV, edx
  jb @@FirstOk
@@DropFirst:
  mov eax, dStepU
  add dU, eax
  mov eax, dStepV
  add dV, eax
  inc sdX
  dec dLeft
  jnz @@Check
  jmp @@NextRow
@@FirstOk:
  mov eax, dLeft
  dec eax
  mov ecx, eax
  imul eax, dStepU
  add eax, dU
  cmp eax, edx
  jae @@DropLast
  imul ecx, dStepV
  add ecx, dV
  cmp ecx, edx
  jb @@LastOk
@@DropLast:
  dec dLeft
  jmp @@FirstOk                                         ;The first one is inside: this ends
@@LastOk:
  mov eax, [xsi].$Obj(FlightLight).dRowPixels
  imul eax, sdFrom
  add eax, sdX
  mov xdi, [xsi].$Obj(FlightLight).pPixels
  lea xdi, [xdi + 4*xax]
  movss xmm6, [xbx].TREESPRITE.r4Inv
  pxor xmm7, xmm7
  movd xmm5, [xbx].TREESPRITE.dMix
  pshuflw xmm5, xmm5, 0
  punpcklqdq xmm5, xmm5
  align 16
@@Pixel:
  mov xdx, xDelta
  comiss xmm6, REAL4 ptr [xdi + xdx]
  jb @@Skip
  mov eax, dV
  shr eax, 16
  imul eax, [xbx].TREESPRITE.dRow
  mov ecx, dU
  shr ecx, 16
  add eax, ecx
  mov xsi, [xbx].TREESPRITE.pTexels
  lea xsi, [xsi + 4*xax]
  mov ecx, dRowBytes
  movq xmm0, QWORD ptr [xsi]
  movq xmm1, QWORD ptr [xsi + xcx]
  mov eax, [xbx].TREESPRITE.dNextPic
  add xsi, xax
  movq xmm2, QWORD ptr [xsi]
  movq xmm3, QWORD ptr [xsi + xcx]
  punpcklbw xmm0, xmm7
  punpcklbw xmm1, xmm7
  punpcklbw xmm2, xmm7
  punpcklbw xmm3, xmm7
  psubw xmm2, xmm0                                      ;Between two heights of the camera
  psubw xmm3, xmm1
  pmullw xmm2, xmm5
  pmullw xmm3, xmm5
  psraw xmm2, 7
  psraw xmm3, 7
  paddw xmm0, xmm2
  paddw xmm1, xmm3
  movzx eax, WORD ptr dV
  shr eax, 9                                          ;7 bit fraction
  movd xmm2, eax
  pshuflw xmm2, xmm2, 0
  punpcklqdq xmm2, xmm2
  psubw xmm1, xmm0
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1
  pshufd xmm1, xmm0, 01001110b                        ;Right texel
  movzx eax, WORD ptr dU
  shr eax, 9
  movd xmm2, eax
  pshuflw xmm2, xmm2, 0
  psubw xmm1, xmm0
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1
  pextrw eax, xmm0, 3
  cmp eax, dLowest
  jb @@Skip
  cmp eax, dHighest
  ja @@Skip
  movq xmm0, xmm0
  TreeColor
  cmp dSoft, FALSE
  jne @@Skip
  mov xdx, xDelta
  movss REAL4 ptr [xdi + xdx], xmm6
@@Skip:
  add xdi, 4
  mov eax, dStepU
  add dU, eax
  mov eax, dStepV
  add dV, eax
  dec dLeft
  jnz @@Pixel
@@NextRow:
  inc sdFrom
  jmp @@Row
@@Finished:
  ret
LightTree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmoothPixel
; Purpose:    Mix a pixel at an edge with its neighbor behind the edge. The part of the neighbor depends
;             on the place in the step of the edge.
; Arguments:  Arg1: -> Pixel.
;             Arg2: Bytes from row to row.
;             Arg3: Pixels to the left border.
;             Arg4: Pixels to the right border.
;             Arg5: Rows to the upper border.
;             Arg6: Rows to the lower border.
; Return:     eax = New color.
; Note:       This is the known method "FXAA" with integer numbers.

PixelLuma macro Reg:req, Place:req                      ;;Reg = brightness*4. Changes edx
  movzx Reg, BYTE ptr [Place + 1]
  add Reg, Reg
  movzx edx, BYTE ptr [Place]
  add Reg, edx
  movzx edx, BYTE ptr [Place + 2]
  add Reg, edx
endm

AbsValue macro                                          ;;eax = |eax|
  cdq
  xor eax, edx
  sub eax, edx
endm

SmoothPixel proc uses xbx xdi xsi, pPix:POINTER, xRow:XWORD, dLeft:DWORD, dRight:DWORD, dUpper:DWORD, dLower:DWORD
  local dLumM:DWORD, dLumN:DWORD, dLumS:DWORD, dLumW:DWORD, dLumE:DWORD, dLumNW:DWORD, dLumNE:DWORD, dLumSW:DWORD, dLumSE:DWORD, dRange:DWORD, dHorz:DWORD
  local xAcross:XWORD, xAlong:XWORD, dMean:DWORD, dLimit:DWORD, dBack:DWORD, dAhead:DWORD, dDistA:DWORD, dDistB:DWORD, dEndA:DWORD, dEndB:DWORD, dPart:DWORD

  mov xsi, pPix
  mov xbx, xRow
  PixelLuma eax, xsi
  mov dLumM, eax
  mov xdi, xsi
  sub xdi, xbx
  PixelLuma eax, xdi
  mov dLumN, eax
  PixelLuma eax, xdi - 4
  mov dLumNW, eax
  PixelLuma eax, xdi + 4
  mov dLumNE, eax
  PixelLuma eax, xsi - 4
  mov dLumW, eax
  PixelLuma eax, xsi + 4
  mov dLumE, eax
  lea xdi, [xsi + xbx]
  PixelLuma eax, xdi
  mov dLumS, eax
  PixelLuma eax, xdi - 4
  mov dLumSW, eax
  PixelLuma eax, xdi + 4
  mov dLumSE, eax
  mov eax, dLumM
  mov ecx, eax
  for Item, <dLumN, dLumS, dLumW, dLumE>
    mov edx, Item
    cmp edx, eax
    cmovl eax, edx
    cmp edx, ecx
    cmovg ecx, edx
  endm
  sub ecx, eax
  mov dRange, ecx
  .if ecx < 40                                          ;10 of 255
    mov eax, [xsi]
    ret
  .endif
  ;Direction of the edge
  mov eax, dLumN
  add eax, dLumS
  sub eax, dLumM
  sub eax, dLumM
  AbsValue
  lea ecx, [xax + xax]
  mov eax, dLumNW
  add eax, dLumSW
  sub eax, dLumW
  sub eax, dLumW
  AbsValue
  add ecx, eax
  mov eax, dLumNE
  add eax, dLumSE
  sub eax, dLumE
  sub eax, dLumE
  AbsValue
  add ecx, eax
  mov dHorz, ecx
  mov eax, dLumW
  add eax, dLumE
  sub eax, dLumM
  sub eax, dLumM
  AbsValue
  lea ecx, [xax + xax]
  mov eax, dLumNW
  add eax, dLumNE
  sub eax, dLumN
  sub eax, dLumN
  AbsValue
  add ecx, eax
  mov eax, dLumSW
  add eax, dLumSE
  sub eax, dLumS
  sub eax, dLumS
  AbsValue
  add ecx, eax
  .if dHorz >= ecx
    mov xAcross, xbx
    mov xAlong, 4                                       ;Bytes of a pixel
    m2m dBack, dLeft, eax
    m2m dAhead, dRight, eax
    mov ebx, dLumN
    mov ecx, dLumS
  .else
    mov xAcross, 4
    mov xAlong, xbx
    m2m dBack, dUpper, eax
    m2m dAhead, dLower, eax
    mov ebx, dLumW
    mov ecx, dLumE
  .endif
  ;Neighbor behind the edge: the one with the larger difference
  mov eax, ebx
  sub eax, dLumM
  AbsValue
  mov edi, eax
  mov eax, ecx
  sub eax, dLumM
  AbsValue
  .if edi >= eax
    neg xAcross
    mov ecx, ebx
    mov eax, edi
  .endif
  shr eax, 1                                            ;The sum of two pixels is compared: 1/4 of the difference*2
  mov dLimit, eax
  add ecx, dLumM
  mov dMean, ecx                                        ;Sum of both sides

  ;Ends of the step
  for Side, <A, B>
    ifidn <Side>, <A>
      neg xAlong
      mov ecx, dBack
    else
      neg xAlong
      mov ecx, dAhead
    endif
    mov eax, EDGE_REACH
    cmp ecx, eax
    cmova ecx, eax
    mov dPart, ecx
    mov dDist&Side, 0
    mov dEnd&Side, 0
    mov xdi, xsi
    mov xbx, xAcross
    @@Next&Side:
    cmp dPart, 0
    je @@Found&Side
    dec dPart
    inc dDist&Side
    add xdi, xAlong
    PixelLuma eax, xdi
    PixelLuma ecx, xdi + xbx
    add eax, ecx
    sub eax, dMean
    mov dEnd&Side, eax
    AbsValue
    cmp eax, dLimit
    jb @@Next&Side
    @@Found&Side:
  endm

  ;Part of the neighbor: 1/2 - distance/length, if the pixel is on the wrong side
  mov eax, dDistA
  mov ecx, dEndA
  .if eax > dDistB
    mov eax, dDistB
    mov ecx, dEndB
  .endif
  mov edi, dDistA
  add edi, dDistB
  mov ebx, ecx
  .if edi == 0
    inc edi
  .endif
  shl eax, 7
  xor edx, edx
  div edi
  mov ecx, 64
  sub ecx, eax
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .endif
  mov eax, dLumM
  add eax, eax
  sub eax, dMean                                        ;< 0: this pixel is the darker side
  xor eax, ebx
  .if !SIGN?
    xor ecx, ecx
  .endif
  mov dPart, ecx

  ;Single pixels: difference to the mean value of the surroundings
  mov eax, dLumN
  add eax, dLumS
  add eax, dLumW
  add eax, dLumE
  add eax, eax
  add eax, dLumNW
  add eax, dLumNE
  add eax, dLumSW
  add eax, dLumSE
  xor edx, edx
  mov ecx, 12                                           ;Sum of the weights
  div ecx
  sub eax, dLumM
  AbsValue
  shl eax, 7
  xor edx, edx
  div dRange
  .if eax > 128
    mov eax, 128
  .endif
  imul eax, eax
  shr eax, 8                                            ;0..64
  .if eax < dPart
    mov eax, dPart
  .endif
  ;Mix, 128 = only the neighbor
  mov xbx, xAcross
  movd xmm1, eax
  pshuflw xmm1, xmm1, 0
  pxor xmm2, xmm2
  movd xmm0, DWORD ptr [xsi]
  movd xmm3, DWORD ptr [xsi + xbx]
  punpcklbw xmm0, xmm2
  punpcklbw xmm3, xmm2
  psubw xmm3, xmm0
  pmullw xmm3, xmm1
  psraw xmm3, 7
  paddw xmm0, xmm3
  packuswb xmm0, xmm0
  movd eax, xmm0
  ret
SmoothPixel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmoothRows
; Purpose:    Calculate smooth edges of the bodies. The list of the changed pixels is stored in pSmooth.
; Arguments:  Arg1: -> FlightLight.
;             Arg2: Bytes from the pixels to the depth values.
;             Arg3: First row.
;             Arg4: First row below.
; Return:     Nothing.
; Note:       1/z is linear in the picture for a flat surface. So the second difference is 0 there and
;             large at an edge. Near bodies are checked everywhere, their colors change too.

SmoothRows proc uses xbx xdi xsi, pLight:POINTER, xDelta:XWORD, sdFrom:SDWORD, sdTo:SDWORD
  local xRow:XWORD, pCount:POINTER, pList:POINTER, dCol:DWORD, dMask:DWORD, dUpper:DWORD, dLower:DWORD, dBit:DWORD, dLeft:DWORD, dRight:DWORD

  mov xbx, pLight
  mov eax, [xbx].$Obj(FlightLight).dRowPixels
  shl eax, 2                                            ;4 = bytes of a pixel
  mov xRow, xax
  mov eax, sdFrom                                       ;The list of the band: DWORD count, then offset and color
  imul eax, DWORD ptr xRow
  add xax, xax
  add xax, [xbx].$Obj(FlightLight).pSmooth
  mov pCount, xax
  mov DWORD ptr [xax], 0
  add xax, 8
  mov pList, xax
  .while TRUE
    mov eax, sdFrom
    .break .if SDWORD ptr eax >= sdTo
    mov dUpper, eax
    mov ecx, [xbx].$Obj(FlightLight).dSizeY
    dec ecx
    sub ecx, eax
    mov dLower, ecx
    mov ecx, DWORD ptr xRow
    imul eax, ecx
    mov xsi, [xbx].$Obj(FlightLight).pPixels
    add xsi, xax
    .if dUpper != 0 && dLower != 0
      mov dCol, 4                                       ;The first and the last 4 pixels stay
      add xsi, 16                                       ;4 pixels
      .while TRUE
        mov eax, dCol
        add eax, 5
        .break .if eax > [xbx].$Obj(FlightLight).dSizeX
        mov xax, xDelta
        add xax, xsi
        mov xcx, xRow
        movaps xmm0, OWORD ptr [xax]
        movups xmm1, OWORD ptr [xax - 4]
        movups xmm2, OWORD ptr [xax + 4]
        addps xmm1, xmm2
        movaps xmm3, OWORD ptr [xax + xcx]
        sub xax, xcx
        addps xmm3, OWORD ptr [xax]
        movaps xmm2, xmm0
        addps xmm2, xmm2
        subps xmm1, xmm2
        subps xmm3, xmm2
        andps xmm1, OWORD ptr Mt16Abs
        andps xmm3, OWORD ptr Mt16Abs
        addps xmm1, xmm3
        movaps xmm2, xmm0
        mulps xmm2, OWORD ptr LtEdge
        addps xmm2, OWORD ptr LtEdgeMin
        cmpltps xmm2, xmm1
        movaps xmm3, OWORD ptr LtNear
        cmpltps xmm3, xmm0
        orps xmm2, xmm3
        ;Difference of the colors
        mov xcx, xRow
        movdqa xmm0, OWORD ptr [xsi]
        movdqa xmm1, xmm0
        movdqa xmm3, OWORD ptr [xsi + xcx]
        pmaxub xmm0, xmm3
        pminub xmm1, xmm3
        mov xax, xsi
        sub xax, xcx
        movdqa xmm3, OWORD ptr [xax]
        pmaxub xmm0, xmm3
        pminub xmm1, xmm3
        movdqu xmm3, OWORD ptr [xsi - 4]
        pmaxub xmm0, xmm3
        pminub xmm1, xmm3
        movdqu xmm3, OWORD ptr [xsi + 4]
        pmaxub xmm0, xmm3
        pminub xmm1, xmm3
        psubusb xmm0, xmm1
        pslld xmm0, 8                                   ;Without the material
        psubusb xmm0, OWORD ptr LtContrast
        pxor xmm3, xmm3
        pcmpeqd xmm0, xmm3                              ;No difference
        andnps xmm0, xmm2
        movmskps eax, xmm0
        .if eax != 0
          mov dMask, eax
          mov dBit, 0
          .while dBit < 4
            shr dMask, 1
            .if CARRY?
              mov ecx, dCol
              add ecx, dBit
              mov eax, [xbx].$Obj(FlightLight).dSizeX
              dec eax
              sub eax, ecx
              mov dRight, eax
              mov eax, dBit
              lea xdi, [xsi + 4*xax]
              mov dLeft, ecx
              invoke SmoothPixel, xdi, xRow, dLeft, dRight, dUpper, dLower
              .if eax != [xdi]
                mov xcx, pList
                mov [xcx + 4], eax
                sub xdi, [xbx].$Obj(FlightLight).pPixels
                mov [xcx], edi
                add pList, 8                            ;Bytes of an item
                mov xcx, pCount
                inc DWORD ptr [xcx]
              .endif
            .endif
            inc dBit
          .endw
        .endif
        add xsi, 16                                     ;4 pixels
        add dCol, 4
      .endw
    .endif
    inc sdFrom
  .endw
  ret
SmoothRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EnlargeRows
; Purpose:    Calculate rows of the larger picture, mixed from 4 pixels each.
; Arguments:  Arg1: -> FlightLight.
;             Arg2: First row.
;             Arg3: First row below.
; Return:     Nothing.
; Note:       Changes xmm0-xmm3 and xmm7.

EnlargeRows proc uses xbx xdi xsi, pLight:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local pRow:POINTER, dRowBytes:DWORD, dGroups:DWORD

  mov xbx, pLight
  mov eax, [xbx].$Obj(FlightLight).dRowPixels
  shl eax, 2                                            ;4 = bytes of a pixel
  mov dRowBytes, eax
  mov ecx, sdFrom                                       ;Each band has its own work memory for a row
  shr ecx, 4                                            ;LIGHT_BAND = 16
  add eax, 16
  imul eax, ecx
  add xax, [xbx].$Obj(FlightLight).pSmooth
  mov pRow, xax
  pxor xmm7, xmm7
  .while TRUE
    mov eax, sdFrom
    .break .if SDWORD ptr eax >= sdTo
    ;Mix two rows. Middle of the row: (y + 0.5)*step - 0.5
    imul eax, [xbx].$Obj(FlightLight).dStepY
    mov ecx, [xbx].$Obj(FlightLight).dStepY
    shr ecx, 1
    lea eax, [xax + xcx - 32768]
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov ecx, eax
    shr ecx, 16                                         ;Row
    movzx eax, ax
    shr eax, 9                                          ;0..127
    movd xmm3, eax
    pshuflw xmm3, xmm3, 0
    punpcklqdq xmm3, xmm3
    mov edx, [xbx].$Obj(FlightLight).dSizeY
    dec edx
    mov eax, dRowBytes
    .if ecx >= edx
      mov ecx, edx
      xor eax, eax                                      ;Nothing below the last row
    .endif
    imul ecx, dRowBytes
    mov xsi, [xbx].$Obj(FlightLight).pPixels
    add xsi, xcx
    lea xdx, [xsi + xax]
    mov xdi, pRow
    mov ecx, dRowBytes
    shr ecx, 4                                          ;4 pixels
    .repeat
      movdqa xmm0, OWORD ptr [xsi]
      movdqa xmm1, xmm0
      punpcklbw xmm0, xmm7
      punpckhbw xmm1, xmm7
      movdqa xmm2, OWORD ptr [xdx]
      punpcklbw xmm2, xmm7
      psubw xmm2, xmm0
      pmullw xmm2, xmm3
      psraw xmm2, 7
      paddw xmm0, xmm2
      movdqa xmm2, OWORD ptr [xdx]
      punpckhbw xmm2, xmm7
      psubw xmm2, xmm1
      pmullw xmm2, xmm3
      psraw xmm2, 7
      paddw xmm1, xmm2
      packuswb xmm0, xmm1
      movdqa OWORD ptr [xdi], xmm0
      add xsi, 16
      add xdx, 16
      add xdi, 16
      dec ecx
    .until ZERO?
    ;Mix the columns
    mov xsi, pRow
    mov eax, sdFrom
    imul eax, [xbx].$Obj(FlightLight).dGoalRow
    mov xdi, [xbx].$Obj(FlightLight).pGoal
    lea xdi, [xdi + 4*xax]
    mov eax, [xbx].$Obj(FlightLight).dGoalRow
    shr eax, 1                                          ;2 pixels
    mov dGroups, eax
    mov xdx, [xbx].$Obj(FlightLight).pColumns
    .repeat
      mov eax, [xdx].ENLARGECOL.dPlace
      mov ecx, [xdx + sizeof ENLARGECOL].ENLARGECOL.dPlace
      movq xmm0, QWORD ptr [xsi + xax]
      movq xmm1, QWORD ptr [xsi + xcx]
      punpcklbw xmm0, xmm7
      punpcklbw xmm1, xmm7
      movdqa xmm2, xmm0
      punpcklqdq xmm0, xmm1                             ;Left pixels
      punpckhqdq xmm2, xmm1                             ;Right pixels
      movq xmm3, QWORD ptr [xdx].ENLARGECOL.wPart
      movhps xmm3, QWORD ptr [xdx + sizeof ENLARGECOL].ENLARGECOL.wPart
      psubw xmm2, xmm0
      pmullw xmm2, xmm3
      psraw xmm2, 7
      paddw xmm0, xmm2
      packuswb xmm0, xmm0
      movq QWORD ptr [xdi], xmm0
      add xdi, 8
      add xdx, 2*sizeof(ENLARGECOL)
      dec dGroups
    .until ZERO?
    inc sdFrom
  .endw
  ret
EnlargeRows endp

; --------------------------------------------------------------------------------------------------
; Macro:      BandTree
; Purpose:    Draw the part of the tree dIdx that lies in the band.
; Arguments:  Arg1: FALSE = solid part, TRUE = soft border.

BandTree macro Soft:req
  mov eax, dIdx
  mov xcx, [xsi].$Obj(FlightLight).pSorted
  mov eax, [xcx + 4*xax]
  shl xax, 7                                            ;;sizeof TREESPRITE = 128
  add xax, [xsi].$Obj(FlightLight).pSprites
  mov xdi, xax
  mov eax, sdTo
  mov ecx, sdFrom
  .if [xdi].TREESPRITE.sdTop < eax && [xdi].TREESPRITE.sdBottom > ecx
    ife Soft
      .if [xdi].TREESPRITE.dCover >= 250                ;;Not while it fades out
        invoke LightTree, xdi, xbx, xsi, sdFrom, sdTo, FALSE
      .endif
    else
      invoke LightTree, xdi, xbx, xsi, sdFrom, sdTo, TRUE
    endif
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  LightBands
; Purpose:    Complete bands of the picture until all of them are done.
; Arguments:  Arg1: -> LIGHTCTX of the thread.
; Return:     Nothing.

LightBands proc uses xbx xdi xsi, pCtx:POINTER
  local sdFrom:SDWORD, sdTo:SDWORD, sdRow:SDWORD, dIdx:DWORD, dOldMode:DWORD, dNewMode:DWORD
if TARGET_BITNESS eq 64
  local bSave6[16]:BYTE, bSave7[16]:BYTE
  movups OWORD ptr bSave6, xmm6                         ;Must be preserved in 64 bit
  movups OWORD ptr bSave7, xmm7
endif

  stmxcsr dOldMode                                      ;Powers of the sun light become tiny numbers. The
  mov eax, dOldMode                                     ;processor needs very long for them, use 0 instead
  or eax, 8040h                                         ;Flush to zero, denormals are zero
  mov dNewMode, eax
  ldmxcsr dNewMode
  mov xbx, pCtx
  mov xsi, [xbx].LIGHTCTX.pLight
  .while TRUE
    mov eax, 1
    lock xadd [xsi].$Obj(FlightLight).dNextBand, eax
    imul eax, eax, LIGHT_BAND
    .break .if eax >= [xsi].$Obj(FlightLight).dBandRows
    mov sdFrom, eax
    mov sdRow, eax
    add eax, LIGHT_BAND
    .if eax > [xsi].$Obj(FlightLight).dBandRows
      mov eax, [xsi].$Obj(FlightLight).dBandRows
    .endif
    mov sdTo, eax
    .if [xsi].$Obj(FlightLight).dStage != STAGE_LIGHT
      .if [xsi].$Obj(FlightLight).dStage == STAGE_EDGES
        invoke SmoothRows, xsi, [xbx].LIGHTCTX.xDelta, sdFrom, sdTo
      .elseif [xsi].$Obj(FlightLight).dStage == STAGE_ENLARGE
        invoke EnlargeRows, xsi, sdFrom, sdTo
      .elseif [xsi].$Obj(FlightLight).dStage == STAGE_CLOUDS
        invoke CloudRows, xbx, [xsi].$Obj(FlightLight).pClouds, sdFrom, sdTo
      .elseif [xsi].$Obj(FlightLight).dStage == STAGE_CABIN
        invoke CabinRows, [xsi].$Obj(FlightLight).pCabin, sdFrom, sdTo
      .else
        mov eax, [xsi].$Obj(FlightLight).dRowPixels
        shl eax, 3                                      ;8 = bytes of an item
        imul eax, sdFrom
        add xax, [xsi].$Obj(FlightLight).pSmooth
        mov ecx, [xax]
        mov xdi, [xsi].$Obj(FlightLight).pPixels
        .while ecx != 0
          add xax, 8
          mov edx, [xax]
          push xbx
          mov ebx, [xax + 4]
          mov [xdi + xdx], ebx
          pop xbx
          dec ecx
        .endw
        ;Trees: the solid parts, the nearest first. Then the soft borders, the farthest first
        m2m dIdx, [xsi].$Obj(FlightLight).dSprites, eax
        .while dIdx != 0
          dec dIdx
          BandTree FALSE
        .endw
        mov dIdx, 0
        .while TRUE
          mov eax, dIdx
          .break .if eax >= [xsi].$Obj(FlightLight).dSprites
          BandTree TRUE
          inc dIdx
        .endw
      .endif
      .continue
    .endif
    mov eax, sdRow
    .while eax < sdTo
      cvtsi2ss xmm2, eax
      shufps xmm2, xmm2, 0
      for Item, <X, Y, Z>
        movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Down&Item
        mulps xmm0, xmm2
        addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Row&Item
        movaps OWORD ptr [xbx].LIGHTCTX.r4D&Item, xmm0
      endm
      mov ecx, [xsi].$Obj(FlightLight).dRowPixels
      imul eax, ecx
      shr ecx, 2
      mov [xbx].LIGHTCTX.dGroups, ecx
      mov xdi, [xsi].$Obj(FlightLight).pPixels
      lea xdi, [xdi + 4*xax]
      invoke LightRow, xbx, xdi
      .if [xsi].$Obj(FlightLight).dCloudRows != 0
        mov ecx, [xsi].$Obj(FlightLight).dRowPixels
        shr ecx, 2
        mov dNewMode, ecx                               ;Groups of 4 pixels
        invoke CloudMixRow, xbx, [xsi].$Obj(FlightLight).pClouds, xdi, sdRow, dNewMode
      .endif
      inc sdRow
      mov eax, sdRow
    .endw
  .endw

  ldmxcsr dOldMode
if TARGET_BITNESS eq 64
  movups xmm6, OWORD ptr bSave6
  movups xmm7, OWORD ptr bSave7
endif
  ret
LightBands endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LightThread
; Purpose:    Wait for the next picture and help to complete it.
; Arguments:  Arg1: -> LIGHTCTX.
; Return:     Zero.

LightThread proc uses xbx xsi, pCtx:POINTER
  mov xsi, pCtx
  mov xbx, [xsi].LIGHTCTX.pLight
  .while TRUE
    invoke WaitForSingleObject, [xbx].$Obj(FlightLight).hStart, INFINITE
    .break .if eax != WAIT_OBJECT_0 || [xbx].$Obj(FlightLight).dStop != FALSE
    invoke LightBands, xsi
    lock dec [xbx].$Obj(FlightLight).dBusy
    .if ZERO?
      invoke SetEvent, [xbx].$Obj(FlightLight).hReady
    .endif
  .endw
  xor eax, eax
  ret
LightThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HazeOf
; Purpose:    Part of the haze at a distance, the same formula as HazePart.
; Arguments:  Arg1: Distance [m].
; Return:     xmm0 = 0..1.

HazeOf proc r4Far:REAL4
  movss xmm0, r4Far
  movss xmm1, xmm0
  mulss xmm1, r4LtHazeCube
  movss xmm2, xmm1
  mulss xmm1, xmm1
  mulss xmm1, xmm2
  mulss xmm0, r4LtHazeLine
  addss xmm0, xmm1
  mulss xmm0, $CReal4(0.125)
  movss xmm1, r4MtOne
  subss xmm1, xmm0
  xorps xmm2, xmm2
  maxss xmm1, xmm2
  mulss xmm1, xmm1
  mulss xmm1, xmm1
  mulss xmm1, xmm1
  movss xmm0, r4MtOne
  subss xmm0, xmm1
  ret
HazeOf endp

; ==================================================================================================
;    FlightLight implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.AddTrees
; Purpose:    Add trees to the picture. Prepare must be called before.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> LANDTREE array.
;             Arg3: Number of trees.
; Return:     Nothing.

Method FlightLight.AddTrees, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pTrees:POINTER, dCount:DWORD
  local Diff:D3Vector, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4Radius:REAL4, r4Reach:REAL4, r4Focal:REAL4, r4Far:REAL4, dRow:DWORD, dLevel:DWORD
  local r4SinE:REAL4, r4CosE:REAL4, r4ToX:REAL4, r4ToZ:REAL4, r4Toward:REAL4, r4Level:REAL4, r4Haze:REAL4, r4Light:REAL4, dHazeColor:DWORD, r4Scale:REAL4, r4Row:REAL4

  SetObject xsi
  mov xdi, pCam
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, r4MtHalf
  divss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Focal, xmm0
  mov xbx, pTrees
  .while dCount != 0
    .break .if [xsi].dSprites >= SPRITE_MAX
    VSub Diff, [xbx].LANDTREE.Pos, [xdi].$Obj(D3RasterCamera).Displacement
    movss xmm0, Diff.r4Y                                ;Middle of the picture
    addss xmm0, [xbx].LANDTREE.r4Size
    movss Diff.r4Y, xmm0
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    movss r4Z, xmm0
    comiss xmm0, $CReal4(3.0)                           ;[m]
    jbe @@NextTree
    movss xmm1, r4Focal
    divss xmm1, xmm0
    movss r4Scale, xmm1                                 ;Pixels per meter
    mulss xmm1, [xbx].LANDTREE.r4Size
    mulss xmm1, $CReal4(1.031)                          ;1/0.97, see Flight3D_Pictures.c
    movss r4Radius, xmm1
    mulss xmm1, $CReal4(1.42)                           ;Diagonal
    movss r4Reach, xmm1
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
    mulss xmm0, r4Scale
    cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
    movss xmm2, xmm1
    mulss xmm1, r4MtHalf
    addss xmm0, xmm1
    movss r4X, xmm0
    subss xmm0, r4Reach
    comiss xmm0, xmm2
    ja @@NextTree
    addss xmm0, r4Reach
    addss xmm0, r4Reach
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jb @@NextTree
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
    mulss xmm0, r4Scale
    cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeY
    movss xmm2, xmm1
    mulss xmm1, r4MtHalf
    subss xmm1, xmm0
    movss r4Y, xmm1
    movss xmm0, xmm1
    subss xmm0, r4Reach
    comiss xmm0, xmm2
    ja @@NextTree
    addss xmm0, r4Reach
    addss xmm0, r4Reach
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    jb @@NextTree

    ;Distance, fade out from 1050 m to 1270 m. The next trees may be missing from 1280 m
    VDot Diff, Diff
    sqrtss xmm0, xmm0
    movss r4Far, xmm0
    movss xmm1, $CReal4(1270.0)
    subss xmm1, xmm0
    mulss xmm1, $CReal4(1.16)                           ;256/220 m
    .if [xsi].dCloudRows != 0                           ;The clouds are mixed before the trees: no trees below them
      movss xmm0, $CReal4(890.0)                        ;Fade out between 740 and 890 m, shortly below the clouds
      subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Y
      mulss xmm0, $CReal4(1.7)                          ;256/150 m
      minss xmm1, xmm0
    .endif
    minss xmm1, r4LdFull
    cvttss2si eax, xmm1
    cmp eax, 2
    jl @@NextTree
    mov ecx, [xsi].dSprites
    shl xcx, 7                                          ;sizeof TREESPRITE = 128
    add xcx, [xsi].pSprites
    mov xdi, xcx                                        ;xdi -> TREESPRITE
    mov [xdi].TREESPRITE.dCover, eax
    m2m [xdi].TREESPRITE.r4X, r4X, eax
    m2m [xdi].TREESPRITE.r4Y, r4Y, eax
    m2m [xdi].TREESPRITE.r4Reach, r4Reach, eax
    movss xmm0, r4Y
    subss xmm0, r4Reach
    cvttss2si eax, xmm0
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov [xdi].TREESPRITE.sdTop, eax
    movss xmm0, r4Y
    addss xmm0, r4Reach
    cvttss2si eax, xmm0
    inc eax
    .if SDWORD ptr eax > [xsi].dSizeY
      mov eax, [xsi].dSizeY
    .endif
    mov [xdi].TREESPRITE.sdBottom, eax
    movss xmm0, [xbx].LANDTREE.r4Size
    mulss xmm0, r4MtHalf
    movss xmm1, r4Z
    subss xmm1, xmm0
    maxss xmm1, r4MtOne
    movss xmm0, r4MtOne
    divss xmm0, xmm1
    movss [xdi].TREESPRITE.r4Inv, xmm0

    ;Picture by the angle of the view
    movss xmm0, Diff.r4Y
    xorps xmm0, OWORD ptr Mt16Sign
    divss xmm0, r4Far
    movss r4SinE, xmm0                                  ;Positive: seen from above
    fld r4SinE                                          ;Angle = atan(sin/cos)
    fld1
    fld r4SinE
    fmul st(0), st(0)
    fsubp st(1), st(0)
    fabs                                                ;Not below 0 by rounding
    fsqrt
    fpatan
    fmul $CReal4(10.417415)                             ;180/pi/5.5
    fstp r4Row
    movss xmm0, r4Row
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    minss xmm0, $CReal4(14.999)                         ;TREE_ROWS - 1
    cvttss2si eax, xmm0
    mov dRow, eax
    cvtsi2ss xmm1, eax
    subss xmm0, xmm1
    mulss xmm0, $CReal4(128.0)
    cvttss2si eax, xmm0
    mov [xdi].TREESPRITE.dMix, eax
    ;Size: about one texel per pixel
    m2m r4Level, $CReal4(128.0), eax                    ;TREE_CELL
    mov dLevel, 0
    movss xmm0, r4Radius
    mulss xmm0, $CReal4(3.2)                            ;Diameter*1.6
    .while dLevel < TREE_MIPS - 1
      movss xmm1, r4Level
      comiss xmm0, xmm1
      .break .if !CARRY?
      mulss xmm1, r4MtHalf
      movss r4Level, xmm1
      inc dLevel
    .endw
    m2m [xdi].TREESPRITE.r4Cell, r4Level, eax
    mov ecx, dLevel
    mov eax, TREE_CELL*TREE_COLS
    shr eax, cl
    mov [xdi].TREESPRITE.dRow, eax
    mov edx, TREE_CELL
    shr edx, cl
    imul eax, edx
    lea edx, [4*xax]                                    ;4 = bytes of a texel
    mov [xdi].TREESPRITE.dNextPic, edx
    mov edx, TREE_CELL
    shr edx, cl
    imul eax, dRow                                      ;Texels above
    imul edx, [xbx].LANDTREE.dShape
    add eax, edx
    shl eax, 2
    add xax, [xsi + sizeof(POINTER)*xcx].$Obj(FlightLight).pMips
    mov [xdi].TREESPRITE.pTexels, xax
    ;Texels per pixel
    movss xmm3, r4Level
    mulss xmm3, r4MtHalf
    divss xmm3, r4Radius
    movss xmm0, [xsi].SpriteY
    mulss xmm0, xmm3
    movss xmm1, [xsi].SpriteX
    mulss xmm1, xmm3
    movss [xdi].TREESPRITE.r4UY, xmm1
    movaps xmm2, xmm0
    xorps xmm2, OWORD ptr Mt16Sign
    movss [xdi].TREESPRITE.r4UX, xmm2
    movss [xdi].TREESPRITE.r4VY, xmm2
    xorps xmm1, OWORD ptr Mt16Sign
    movss [xdi].TREESPRITE.r4VX, xmm1

    ;Direction of the sun in this picture: to the right, up and toward the camera
    movss xmm0, Diff.r4X
    mulss xmm0, xmm0
    movss xmm1, Diff.r4Z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    addss xmm0, r4MtTiny
    sqrtss xmm0, xmm0
    movss xmm1, xmm0
    divss xmm1, r4Far
    movss r4CosE, xmm1
    movss xmm1, Diff.r4X
    divss xmm1, xmm0
    movss r4ToX, xmm1                                   ;Horizontal direction to the tree
    movss xmm1, Diff.r4Z
    divss xmm1, xmm0
    movss r4ToZ, xmm1
    lea xdx, LandTheme
    mulss xmm1, [xdx].LANDTHEME.Sun.r4X                 ;Right = z, -x
    movss xmm0, r4ToX
    mulss xmm0, [xdx].LANDTHEME.Sun.r4Z
    subss xmm1, xmm0
    mulss xmm1, $CReal4(420.0)                          ;Strength 197 of 256: 197*256/120, see Flight3D_Pictures.c
    cvtss2si eax, xmm1
    mov [xdi].TREESPRITE.wLit[0], ax
    movss xmm0, r4ToX
    mulss xmm0, [xdx].LANDTHEME.Sun.r4X
    movss xmm1, r4ToZ
    mulss xmm1, [xdx].LANDTHEME.Sun.r4Z
    addss xmm0, xmm1
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Toward, xmm0                                ;Horizontal part toward the camera
    movss xmm1, r4CosE
    mulss xmm1, [xdx].LANDTHEME.Sun.r4Y
    mulss xmm0, r4SinE
    subss xmm1, xmm0
    mulss xmm1, $CReal4(420.0)
    cvtss2si eax, xmm1
    mov [xdi].TREESPRITE.wLit[2], ax
    m2z DWORD ptr [xdi].TREESPRITE.wLit[4]
    movss xmm0, r4Toward
    mulss xmm0, r4CosE
    movss xmm1, r4SinE
    mulss xmm1, [xdx].LANDTHEME.Sun.r4Y
    addss xmm0, xmm1
    mulss xmm0, $CReal4(95.0)                           ;Mean part of the normal vectors toward the camera: about 0.5
    addss xmm0, $CReal4(120.0)                          ;Light of the sky
    cvtss2si eax, xmm0
    mov [xdi].TREESPRITE.sdBase, eax

    ;Color: shadow of the clouds and haze
    mov xcx, pCam
    movss xmm0, [xbx].LANDTREE.Pos.r4X
    addss xmm0, [xsi].CloudX
    mulss xmm0, r4LtCloud
    mulss xmm0, $CReal4(512.0)                          ;DETAIL_SIZE
    LandFloor
    mov edx, eax
    and edx, DETAIL_SIZE - 1
    movss xmm0, [xbx].LANDTREE.Pos.r4Z
    addss xmm0, [xsi].CloudZ
    mulss xmm0, r4LtCloud
    mulss xmm0, $CReal4(512.0)
    LandFloor
    and eax, DETAIL_SIZE - 1
    imul eax, eax, DETAIL_ROW
    add eax, edx
    mov xcx, [xsi].pDetail
    movzx eax, BYTE ptr [xcx + xax + DETAIL_ROW*DETAIL_ROW]  ;Second table
    cvtsi2ss xmm0, eax
    mulss xmm0, r4LtShadow
    mulss xmm0, $CReal4(0.0039216)                      ;1/255
    movss xmm1, r4MtOne
    subss xmm1, xmm0
    movss r4Light, xmm1
    invoke HazeOf, r4Far
    movss r4Haze, xmm0
    movss xmm0, r4ToX
    mulss xmm0, $CReal4(121.0)                          ;SKY_SMALL/2/1.11*1.05: a little below the horizon
    cvtss2si eax, xmm0
    movss xmm0, r4ToZ
    mulss xmm0, $CReal4(121.0)
    cvtss2si ecx, xmm0
    add ecx, SKY_SMALL/2
    shl ecx, 8                                          ;SKY_SMALL
    lea eax, [xax + xcx + SKY_SMALL/2]
    mov xcx, [xsi].pSmall
    m2m dHazeColor, DWORD ptr [xcx + 4*xax], edx
    movss xmm3, r4MtOne
    subss xmm3, r4Haze
    mulss xmm3, r4Light
    mulss xmm3, $CReal4(16.0)                           ;See TreeColor
    for Item, <Blue, Green, Red>
      ItemPos = (@InStr(1, <Blue Green Red>, <Item>) + 1)/6
      movss xmm0, [xbx].LANDTREE.r4&Item
      mulss xmm0, xmm3
      cvtss2si eax, xmm0
      mov [xdi].TREESPRITE.wTint[2*ItemPos], ax
      movzx eax, BYTE ptr dHazeColor[ItemPos]
      cvtsi2ss xmm0, eax
      mulss xmm0, r4Haze
      cvtss2si eax, xmm0
      mov [xdi].TREESPRITE.wAdd[2*ItemPos], ax
    endm
    mov [xdi].TREESPRITE.wTint[6], 0
    mov [xdi].TREESPRITE.wAdd[6], 0

    ;Sorted by the distance
    cvttss2si ecx, r4Z
    .if ecx > SPRITE_SLOTS - 1
      mov ecx, SPRITE_SLOTS - 1
    .endif
    inc [xsi].dSprites
    mov eax, [xsi].dSprites                             ;Number + 1
    lea xdx, [xsi].dSlots
    lea xdx, [xdx + 4*xcx]
    mov ecx, [xdx]
    mov [xdi].TREESPRITE.dNext, ecx
    mov [xdx], eax
    mov xdi, pCam
@@NextTree:
    add xbx, sizeof LANDTREE
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method FlightLight.Done, uses xbx xdi xsi
  SetObject xsi
  mov [xsi].dStop, TRUE
  .if [xsi].dThreads > 1
    mov eax, [xsi].dThreads
    dec eax
    invoke ReleaseSemaphore, [xsi].hStart, eax, NULL
    mov ebx, 0
    .while TRUE
      mov eax, [xsi].dThreads
      dec eax
      .break .if ebx >= eax
      mov xdi, [xsi + sizeof(HANDLE)*xbx].$Obj(FlightLight).hThreads
      invoke WaitForSingleObject, xdi, INFINITE
      invoke CloseHandle, xdi
      inc ebx
    .endw
  .endif
  for Item, <hStart, hReady>
    .if [xsi].Item != 0
      invoke CloseHandle, [xsi].Item
      m2z [xsi].Item
    .endif
  endm
  for Item, <pSky, pSkyTable, pSmall, pDetail, pWaves, pShadow, pTreePics, pSprites, pCtx, pSorted, pSmooth, pColumns>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.Draw
; Purpose:    Complete the picture after D3RasterCamera.EndScene.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time for the waves [s].
; Return:     Nothing.

Splat macro Name:req, Source:req                        ;;4 times the same value
  movss xmm0, Source
  shufps xmm0, xmm0, 0
  movaps OWORD ptr [xbx].LIGHTCTX.Name, xmm0
endm

RepeatPlace macro Prefix:req, Rate:req, Moved:=<FALSE>  ;;Place of the camera in a repeated picture
  Splat r4&Prefix&K, Rate
  for Pair, <X, Z>
    fld [xdi].$Obj(D3RasterCamera).Displacement.r4&Pair
    if Moved
      fadd [xsi].Cloud&Pair
    endif
    fmul Rate
    fld st(0)
    frndint
    fsubp st(1), st(0)
    fstp r4Value
    ifidn <Pair>, <X>
      Splat r4&Prefix&U, r4Value
    else
      Splat r4&Prefix&V, r4Value
    endif
  endm
endm

Method FlightLight.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Clock:REAL4
  local r4Focal:REAL4, r4Value:REAL4, r4Pixel:REAL4, Corner:D3Vector, dLeft:DWORD

  SetObject xsi
  mov xdi, pCam
  .if [xdi].$Obj(D3RasterCamera).pPixels == NULL || [xsi].dReady == FALSE
    ExitMethod
  .endif
  m2m [xsi].pPixels, [xdi].$Obj(D3RasterCamera).pPixels, xax
  m2m [xsi].dRowPixels, [xdi].$Obj(D3RasterCamera).dRowPixels, eax
  m2m [xsi].dSizeX, [xdi].$Obj(D3RasterCamera).dSizeX, eax
  m2m [xsi].dSizeY, [xdi].$Obj(D3RasterCamera).dSizeY, eax
  mov xbx, [xsi].pCtx

  ;Directions of the pixels
  cvtsi2ss xmm0, [xsi].dSizeY
  mulss xmm0, r4MtHalf
  movss xmm1, [xdi].$Obj(D3RasterCamera).r4ViewTan
  divss xmm1, xmm0
  movss r4Pixel, xmm1                                   ;Tangent per pixel
  subss xmm0, r4MtHalf
  mulss xmm0, xmm1
  movss Corner.r4Y, xmm0
  cvtsi2ss xmm0, [xsi].dSizeX
  mulss xmm0, r4MtHalf
  subss xmm0, r4MtHalf
  mulss xmm0, xmm1
  xorps xmm0, OWORD ptr Mt16Sign
  movss Corner.r4X, xmm0
  for Item, <X, Y, Z>
    movss xmm3, [xdi].$Obj(D3RasterCamera).VectronX.Vt.r4&Item
    movss xmm4, xmm3
    mulss xmm4, Corner.r4X
    addss xmm4, [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4&Item
    movss xmm5, [xdi].$Obj(D3RasterCamera).VectronY.Vt.r4&Item
    movss xmm0, xmm5
    mulss xmm0, Corner.r4Y
    addss xmm4, xmm0                                    ;First pixel
    mulss xmm3, r4Pixel
    mulss xmm5, r4Pixel
    xorps xmm5, OWORD ptr Mt16Sign
    shufps xmm3, xmm3, 0
    shufps xmm4, xmm4, 0
    shufps xmm5, xmm5, 0
    movaps OWORD ptr [xbx].LIGHTCTX.r4Down&Item, xmm5
    movaps xmm0, xmm3
    mulps xmm0, OWORD ptr LtCount                       ;0, 1, 2, 3
    addps xmm4, xmm0
    movaps OWORD ptr [xbx].LIGHTCTX.r4Row&Item, xmm4
    mulps xmm3, OWORD ptr LtFour
    movaps OWORD ptr [xbx].LIGHTCTX.r4Step&Item, xmm3
  endm

  RepeatPlace Fine, r4LtFine
  RepeatPlace Mid, r4LtMid
  RepeatPlace Spot, r4LtSpot
  RepeatPlace Cloud, r4LtCloud, TRUE
  RepeatPlace Wave, r4LtWave
  RepeatPlace Swell, r4LtSwell
  ;The waves move
  movss xmm0, r4Clock
  mulss xmm0, $CReal4(0.055)
  shufps xmm0, xmm0, 0
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4WaveV
  movaps OWORD ptr [xbx].LIGHTCTX.r4WaveV, xmm0
  movss xmm0, r4Clock
  mulss xmm0, $CReal4(0.021)
  shufps xmm0, xmm0, 0
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SwellU
  movaps OWORD ptr [xbx].LIGHTCTX.r4SwellU, xmm0
  ;Structures disappear at this size of a pixel
  movss xmm0, r4Pixel
  mulss xmm0, $CReal4(9.0)                              ;1/0.11 m
  movss r4Value, xmm0
  Splat r4FinePix, r4Value
  ;Shadow of the plane
  m2m [xbx].LIGHTCTX.pShadow, [xsi].pShadow, xax
  m2m [xbx].LIGHTCTX.r4Shadow, [xsi].r4Shadow, eax
  movss xmm0, [xsi].ShadowPos.r4X
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
  subss xmm0, $CReal4(12.0)                             ;SHADOW_METERS/2
  movss r4Value, xmm0
  Splat r4ShadowU, r4Value
  movss xmm0, [xsi].ShadowPos.r4Z
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
  subss xmm0, $CReal4(12.0)
  movss r4Value, xmm0
  Splat r4ShadowV, r4Value
  Splat r4ShadowK, r4LtShadowK
  Splat r4ShadowEnd, $CReal4(126.0)                     ;SHADOW_SIZE - 2
  movss xmm0, r4Pixel
  mulss xmm0, $CReal4(0.8)                              ;1/1.25 m
  movss r4Value, xmm0
  Splat r4MidPix, r4Value
  mov xax, [xdi].$Obj(D3RasterCamera).pDepth
  sub xax, [xdi].$Obj(D3RasterCamera).pPixels
  mov [xbx].LIGHTCTX.xDelta, xax

  .if [xsi].pClouds != NULL
    invoke CloudBegin, [xsi].pClouds, pCam, xbx
    mov [xsi].dCloudRows, eax
  .endif

  ;Each thread has its own values
  mov dLeft, 1
  mov xdi, xbx
  .while TRUE
    mov eax, dLeft
    .break .if eax >= [xsi].dThreads
    add xdi, CTX_BYTES
    invoke MemClone, xdi, xbx, sizeof LIGHTCTX
    inc dLeft
  .endw

  ;Order of the trees
  mov xdi, [xsi].pSorted
  mov ebx, SPRITE_SLOTS
  .while ebx != 0
    dec ebx
    lea xdx, [xsi].dSlots
    mov eax, [xdx + 4*xbx]
    mov DWORD ptr [xdx + 4*xbx], 0
    .while eax != 0
      dec eax
      mov [xdi], eax
      add xdi, 4
      shl xax, 7                                        ;sizeof TREESPRITE = 128
      add xax, [xsi].pSprites
      mov eax, [xax].TREESPRITE.dNext
    .endw
  .endw

  .if [xsi].dCloudRows != 0
    m2m [xsi].dBandRows, [xsi].dCloudRows, eax
    OCall xsi.RunStage, STAGE_CLOUDS
  .endif
  m2m [xsi].dBandRows, [xsi].dSizeY, eax
  OCall xsi.RunStage, STAGE_LIGHT

  ;Smooth edges
  mov eax, [xsi].dRowPixels
  imul eax, [xsi].dSizeY
  shl eax, 3                                            ;8 = bytes of an item
  add eax, 64
  .if eax > [xsi].dSmoothBytes
    mov dLeft, eax
    .if [xsi].pSmooth != NULL
      invoke VirtualFree, [xsi].pSmooth, 0, MEM_RELEASE
    .endif
    mov [xsi].dSmoothBytes, 0
    invoke VirtualAlloc, NULL, dLeft, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov [xsi].pSmooth, xax
    .if xax != NULL
      m2m [xsi].dSmoothBytes, dLeft, eax
    .endif
  .endif
  .if [xsi].pSmooth != NULL
    OCall xsi.RunStage, STAGE_EDGES
    OCall xsi.RunStage, STAGE_TREES
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.Enlarge
; Purpose:    Store the picture of a camera in the larger picture of another camera. Draw must be called
;             before for the first one.
; Arguments:  Arg1: -> D3RasterCamera, source.
;             Arg2: -> D3RasterCamera, goal.
; Return:     Nothing.

Method FlightLight.Enlarge, uses xbx xdi xsi, pSource:$ObjPtr(D3RasterCamera), pCam:$ObjPtr(D3RasterCamera)
  local dBytes:DWORD, dStep:DWORD, sdPlace:SDWORD

  SetObject xsi
  .if [xsi].pSmooth == NULL
    ExitMethod
  .endif
  invoke GdiFlush                                       ;The sprites are drawn
  mov xbx, pSource
  mov xdi, pCam
  m2m [xsi].pGoal, [xdi].$Obj(D3RasterCamera).pPixels, xax
  m2m [xsi].dGoalRow, [xdi].$Obj(D3RasterCamera).dRowPixels, eax
  m2m [xsi].dGoalX, [xdi].$Obj(D3RasterCamera).dSizeX, eax
  mov eax, [xbx].$Obj(D3RasterCamera).dSizeY
  shl eax, 16
  xor edx, edx
  div [xdi].$Obj(D3RasterCamera).dSizeY
  mov [xsi].dStepY, eax

  ;Columns
  mov eax, [xsi].dGoalX
  mov ecx, [xbx].$Obj(D3RasterCamera).dSizeX
  .if eax != [xsi].dColumns || ecx != [xsi].dColumnsFrom
    .if [xsi].pColumns != NULL
      invoke VirtualFree, [xsi].pColumns, 0, MEM_RELEASE
    .endif
    mov [xsi].dColumns, 0
    mov eax, [xsi].dGoalRow
    imul eax, eax, sizeof ENLARGECOL
    mov dBytes, eax
    invoke VirtualAlloc, NULL, dBytes, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov [xsi].pColumns, xax
    .if xax == NULL
      ExitMethod
    .endif
    mov xdi, xax
    mov eax, [xbx].$Obj(D3RasterCamera).dSizeX
    mov [xsi].dColumnsFrom, eax
    shl eax, 16
    xor edx, edx
    div [xsi].dGoalX
    mov dStep, eax
    shr eax, 1
    sub eax, 32768                                      ;0.5
    mov sdPlace, eax
    mov ecx, [xsi].dGoalRow
    .while ecx != 0
      mov eax, sdPlace
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      movzx edx, ax
      shr edx, 9                                        ;0..127
      shr eax, 16
      push xcx
      mov ecx, [xsi].dColumnsFrom
      dec ecx
      .if eax >= ecx                                    ;Nothing beside the last column
        lea eax, [xcx - 1]
        mov edx, 128
      .endif
      pop xcx
      shl eax, 2                                        ;4 = bytes of a pixel
      mov [xdi].ENLARGECOL.dPlace, eax
      imul edx, edx, 10001h                             ;4 times the same value
      mov DWORD ptr [xdi].ENLARGECOL.wPart[0], edx
      mov DWORD ptr [xdi].ENLARGECOL.wPart[4], edx
      mov eax, dStep
      add sdPlace, eax
      add xdi, sizeof ENLARGECOL
      dec ecx
    .endw
    m2m [xsi].dColumns, [xsi].dGoalX, eax
    mov xdi, pCam
  .endif
  m2m [xsi].dBandRows, [xdi].$Obj(D3RasterCamera).dSizeY, eax
  OCall xsi.RunStage, STAGE_ENLARGE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.FindTrees
; Purpose:    Add the visible trees of the landscape to the picture. FlightLand.Draw must be called before.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> FlightLand.
; Return:     Nothing.

Method FlightLight.FindTrees, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pLand:POINTER
  local dLeft:DWORD

  SetObject xsi
  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    mov xdi, pLand
    .break .if eax >= [xdi].$Obj(FlightLand).dDrawn
    mov xbx, [xdi + sizeof(POINTER)*xax].$Obj(FlightLand).pVisible
    movss xmm0, [xbx].LANDCHUNK.r4Near
    comiss xmm0, $CReal4(1300.0)                        ;No trees farther away [m]
    .if CARRY? && [xbx].LANDCHUNK.dClass == LAND_NEAR && [xbx].LANDCHUNK.dTrees != 0
      OCall xsi.AddTrees, pCam, [xbx].LANDCHUNK.pTrees, [xbx].LANDCHUNK.dTrees
    .endif
    inc dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. dReady = FALSE if it failed.

Method FlightLight.Init, uses xbx xdi xsi, pOwner:POINTER
  local Info:SYSTEM_INFO, dThreadID:DWORD

  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].dReady, FALSE
  invoke VirtualAlloc, NULL, SPRITE_MAX*sizeof(TREESPRITE), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pSprites, xax
  invoke VirtualAlloc, NULL, SPRITE_MAX*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4 = sizeof DWORD
  mov [xsi].pSorted, xax
  invoke VirtualAlloc, NULL, LIGHT_THREADS*CTX_BYTES, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pCtx, xax
  invoke VirtualAlloc, NULL, 2*SHADOW_SIZE*SHADOW_SIZE*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4 = sizeof REAL4
  mov [xsi].pShadow, xax
  .if [xsi].pSprites == NULL || [xsi].pSorted == NULL || [xsi].pCtx == NULL || xax == NULL
    ExitMethod
  .endif
  OCall xsi.MakeSky
  OCall xsi.MakeDetail
  OCall xsi.MakeTreePictures
  .if [xsi].pSky == NULL || [xsi].pSkyTable == NULL || [xsi].pSmall == NULL || [xsi].pDetail == NULL || [xsi].pWaves == NULL || [xsi].pTreePics == NULL
    ExitMethod
  .endif

  ;Values that do not change
  mov xbx, [xsi].pCtx
  lea xdi, LandTheme
  Splat r4SunX, [xdi].LANDTHEME.Sun.r4X
  Splat r4SunY, [xdi].LANDTHEME.Sun.r4Y
  Splat r4SunZ, [xdi].LANDTHEME.Sun.r4Z
  Splat r4DeepB, [xdi].LANDTHEME.Deep.r4Blue
  Splat r4DeepG, [xdi].LANDTHEME.Deep.r4Green
  Splat r4DeepR, [xdi].LANDTHEME.Deep.r4Red
  Splat r4One, r4MtOne
  Splat r4Half, r4MtHalf
  Splat r4Tiny, $CReal4(1.0e-5)
  Splat r4SkyLow, $CReal4(-0.1)                         ;6 degrees
  Splat r4SkyMid, $CReal4(131072.0)                     ;SKY_SIZE/2*128
  movss xmm0, r4LtSkyRad
  mulss xmm0, $CReal4(128.0)
  movaps xmm1, xmm0
  shufps xmm1, xmm1, 0
  movaps OWORD ptr [xbx].LIGHTCTX.r4SkyRad, xmm1
  Splat r4SmallMid, $CReal4(16384.0)                    ;SKY_SMALL/2*128
  Splat r4SmallRad, $CReal4(14760.36)                   ;r4LtSmallRad*128
  Splat r4HazeCube, r4LtHazeCube
  Splat r4HazeLine, r4LtHazeLine
  Splat r4Eighth, $CReal4(0.125)
  Splat r4FineAmp, $CReal4(0.75)
  Splat r4MidAmp, $CReal4(0.60)
  Splat r4SpotAmp, $CReal4(0.42)
  Splat r4CloudAmp, r4LtShadow
  Splat r4Texel, $CReal4(65536.0)                       ;DETAIL_SIZE*128
  Splat r4Unit, $CReal4(2.3935599e-7)                   ;1/(255*128*128)
  Splat r4WaveAmp, $CReal4(0.095)
  Splat r4WaveFar, $CReal4(0.0035)
  Splat r4Byte, $CReal4(255.0)
  Splat r4Shade, r4LdFull
  Splat r4Glint, $CReal4(300.0)
  Splat r4Fres0, LtFlat
  xor ecx, ecx
  .while ecx < 4
    mov [xbx + 4*xcx].LIGHTCTX.dMask7F, 127             ;7 bit fraction
    mov [xbx + 4*xcx].LIGHTCTX.dWrap, DETAIL_SIZE - 1
    mov [xbx + 4*xcx].LIGHTCTX.dWrapWave, WAVE_SIZE - 1
    mov DWORD ptr [xbx + 4*xcx].LIGHTCTX.wRowStep, DETAIL_ROW*65536 + 1
    mov DWORD ptr [xbx + 4*xcx].LIGHTCTX.wInvert, 128
    mov [xbx + 4*xcx].LIGHTCTX.dAbs, 7FFFFFFFh
    inc ecx
  .endw
  m2m [xbx].LIGHTCTX.pSky, [xsi].pSky, xax
  m2m [xbx].LIGHTCTX.pSmall, [xsi].pSmall, xax
  m2m [xbx].LIGHTCTX.pSkyTable, [xsi].pSkyTable, xax
  mov xax, [xsi].pDetail
  mov [xbx].LIGHTCTX.pFine, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pCloud, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pSpot, xax
  m2m [xbx].LIGHTCTX.pWaves, [xsi].pWaves, xax
  mov [xbx].LIGHTCTX.pLight, xsi

  ;Threads
  mov [xsi].hStart, $invoke(CreateSemaphore, NULL, 0, LIGHT_THREADS, NULL)
  mov [xsi].hReady, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  invoke GetSystemInfo, addr Info
  mov ebx, Info.dwNumberOfProcessors
  .if ebx > LIGHT_THREADS
    mov ebx, LIGHT_THREADS
  .endif
  mov [xsi].dThreads, 1
  mov xdi, [xsi].pCtx
  .while ebx > 1
    add xdi, CTX_BYTES
    mov [xdi].LIGHTCTX.pLight, xsi
    invoke CreateThread, NULL, 0, offset LightThread, xdi, 0, addr dThreadID
    .break .if xax == 0
    mov ecx, [xsi].dThreads
    lea xdx, [xsi].hThreads
    mov [xdx + sizeof(HANDLE)*xcx - sizeof(HANDLE)], xax
    inc [xsi].dThreads
    dec ebx
  .endw
  mov [xsi].dReady, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.MakeDetail
; Purpose:    Load the repeated structures: 3 tables from Detail.png, slopes from Waves.png.
; Arguments:  None.
; Return:     Nothing.

Method FlightLight.MakeDetail, uses xbx xdi xsi
  local pPix:POINTER, dTable:DWORD, dRow:DWORD, dCol:DWORD

  SetObject xsi
  .if $invoke(LoadPixels, $OfsCStr("PIC_DETAIL"), DETAIL_SIZE, DETAIL_SIZE) != NULL
    mov pPix, xax
    invoke VirtualAlloc, NULL, 3*DETAIL_ROW*DETAIL_ROW + 16, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov [xsi].pDetail, xax
    .if xax != NULL
      mov xdi, xax
      mov dTable, 0
      .while dTable < 3                                 ;Blue, green, red
        mov dRow, 0
        .while dRow < DETAIL_ROW
          mov dCol, 0
          .while dCol < DETAIL_ROW
            mov eax, dRow
            and eax, DETAIL_SIZE - 1
            shl eax, 9                                  ;DETAIL_SIZE
            mov ecx, dCol
            and ecx, DETAIL_SIZE - 1
            add eax, ecx
            shl eax, 2
            add eax, dTable
            mov xcx, pPix
            mov al, [xcx + xax]
            mov [xdi], al
            inc xdi
            inc dCol
          .endw
          inc dRow
        .endw
        inc dTable
      .endw
    .endif
    invoke VirtualFree, pPix, 0, MEM_RELEASE
  .endif
  .if $invoke(LoadPixels, $OfsCStr("PIC_WAVES"), WAVE_SIZE, WAVE_SIZE) != NULL
    mov pPix, xax
    invoke VirtualAlloc, NULL, WAVE_SIZE*WAVE_SIZE*8, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;2 x REAL4
    mov [xsi].pWaves, xax
    .if xax != NULL
      mov xdi, xax
      mov xbx, pPix
      mov dCol, WAVE_SIZE*WAVE_SIZE
      .while dCol != 0
        for Item, <0, 1>
          movzx eax, BYTE ptr [xbx + Item]
          sub eax, 128
          cvtsi2ss xmm0, eax
          mulss xmm0, $CReal4(0.0078125)                ;1/128
          movss REAL4 ptr [xdi + 4*Item], xmm0
        endm
        add xbx, 4
        add xdi, 8
        dec dCol
      .endw
    .endif
    invoke VirtualFree, pPix, 0, MEM_RELEASE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      ShadowSide
; Purpose:    Extend r4Left and r4Right to the place where a side of the triangle crosses the row.
; Arguments:  Arg1: Number of the side.
; Note:       xmm2 = middle of the row. Changes xmm0, xmm1, xmm3 and xmm4.

ShadowSide macro Item:req
  local Outside
  ;;Does the side cross the row?
  movss xmm0, r4V[4*Item]
  subss xmm0, xmm2
  movss xmm1, r4V[4*Item + 4]
  subss xmm1, xmm2
  movss xmm3, xmm0
  mulss xmm3, xmm1
  xorps xmm4, xmm4
  comiss xmm3, xmm4
  ja Outside
  movss xmm3, xmm0
  subss xmm3, xmm1
  ucomiss xmm3, xmm4
  je Outside
  divss xmm0, xmm3
  movss xmm1, r4U[4*Item + 4]
  subss xmm1, r4U[4*Item]
  mulss xmm1, xmm0
  addss xmm1, r4U[4*Item]
  movss xmm0, xmm1
  minss xmm0, r4Left
  movss r4Left, xmm0
  maxss xmm1, r4Right
  movss r4Right, xmm1
Outside:
endm

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.MakeShadow
; Purpose:    Draw the shadow of a shape, seen from above. Prepare must be called before.
; Arguments:  Arg1: -> Corners, D3Vector at the beginning of each one.
;             Arg2: Bytes of a corner.
;             Arg3: -> Indices, 3 x WORD per triangle.
;             Arg4: Number of triangles.
;             Arg5: -> MODELPOSE, projected to the ground.
;             Arg6: Strength, 0..1.
; Return:     Nothing.

Method FlightLight.MakeShadow, uses xbx xdi xsi, pVerts:POINTER, dStride:DWORD, pIndices:POINTER, dTris:DWORD, pPose:POINTER, r4Strength:REAL4
  local r4XX:REAL4, r4XZ:REAL4, r4YX:REAL4, r4YZ:REAL4, r4ZX:REAL4, r4ZZ:REAL4, r4U[4]:REAL4, r4V[4]:REAL4, sdRow:SDWORD, sdLast:SDWORD, sdCol:SDWORD
  local pObj:POINTER, r4Left:REAL4, r4Right:REAL4, r4Line:REAL4, pRow:POINTER

  SetObject xsi
  mov pObj, xsi
  m2m [xsi].r4Shadow, r4Strength, eax
  mov xdi, pPose
  VCopy [xsi].ShadowPos, [xdi].D3Vector                 ;Pos is the first element
  for Item, <X, Y, Z>                                   ;Directions, elements per meter
    movss xmm0, [xdi + 12 + 12*(@InStr(1, <XYZ>, <Item>) - 1)].D3Vector.r4X
    mulss xmm0, r4LtShadowK
    movss r4&Item&X, xmm0
    movss xmm0, [xdi + 12 + 12*(@InStr(1, <XYZ>, <Item>) - 1)].D3Vector.r4Z
    mulss xmm0, r4LtShadowK
    movss r4&Item&Z, xmm0
  endm
  mov xdi, [xsi].pShadow
  add xdi, SHADOW_SIZE*SHADOW_SIZE*4                    ;Work memory
  invoke MemZero, xdi, SHADOW_SIZE*SHADOW_SIZE*4
  mov xbx, pIndices
  .while dTris != 0
    ;Corners as elements of the picture
    for Item, <0, 1, 2>
      movzx eax, WORD ptr [xbx + 2*Item]
      imul eax, dStride
      add xax, pVerts
      for Part, <X, Z>
        movss xmm0, [xax].D3Vector.r4X
        mulss xmm0, r4X&Part
        movss xmm1, [xax].D3Vector.r4Y
        mulss xmm1, r4Y&Part
        addss xmm0, xmm1
        movss xmm1, [xax].D3Vector.r4Z
        mulss xmm1, r4Z&Part
        addss xmm0, xmm1
        addss xmm0, $CReal4(64.0)                       ;;SHADOW_SIZE/2
        ifidn <Part>, <X>
          movss r4U[4*Item], xmm0
        else
          movss r4V[4*Item], xmm0
        endif
      endm
    endm
    m2m r4U[12], r4U[0], eax
    m2m r4V[12], r4V[0], eax
    movss xmm0, r4V[0]
    movss xmm1, xmm0
    minss xmm0, r4V[4]
    minss xmm0, r4V[8]
    maxss xmm1, r4V[4]
    maxss xmm1, r4V[8]
    cvtss2si eax, xmm0                                  ;First row + 0.5 >= top
    .if SDWORD ptr eax < 1
      mov eax, 1
    .endif
    mov sdRow, eax
    cvtss2si eax, xmm1
    .if SDWORD ptr eax > SHADOW_SIZE - 1
      mov eax, SHADOW_SIZE - 1
    .endif
    mov sdLast, eax                                     ;First row below
    .while TRUE
      mov eax, sdRow
      .break .if SDWORD ptr eax >= sdLast
      cvtsi2ss xmm2, eax
      addss xmm2, r4MtHalf                              ;Middle of the row
      m2m r4Left, $CReal4(1000.0), ecx
      m2m r4Right, $CReal4(-1000.0), ecx
      ShadowSide 0
      ShadowSide 1
      ShadowSide 2
      cvtss2si ecx, r4Left
      .if SDWORD ptr ecx < 1
        mov ecx, 1
      .endif
      cvtss2si edx, r4Right
      .if SDWORD ptr edx > SHADOW_SIZE - 1
        mov edx, SHADOW_SIZE - 1
      .endif
      mov eax, sdRow
      imul eax, eax, SHADOW_SIZE*4
      add xax, xdi
      .while SDWORD ptr ecx < edx
        mov DWORD ptr [xax + 4*xcx], 3DE38E39h          ;1/9
        inc ecx
      .endw
      inc sdRow
    .endw
    add xbx, 6                                          ;3 x WORD
    dec dTris
  .endw
  ;Soft border: sum of 3 x 3 elements
  mov xsi, pObj
  mov xdx, [xsi].pShadow
  mov ecx, SHADOW_SIZE
  .while ecx < SHADOW_SIZE*(SHADOW_SIZE - 1) - 4
    xorps xmm0, xmm0
    for Item, <-SHADOW_SIZE, 0, SHADOW_SIZE>
      for Part, <-1, 0, 1>
        movups xmm1, OWORD ptr [xdi + 4*xcx + 4*(Item) + 4*(Part)]
        addps xmm0, xmm1
      endm
    endm
    movups OWORD ptr [xdx + 4*xcx], xmm0
    add ecx, 4
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.MakeSky
; Purpose:    Load the sky and make a small, blurred copy.
;             The large picture is stored in blocks of 4 x 4 texels (a cache line) and 32 x 32 texels
;             (a memory page). Neighbors in all directions are near in the memory, which is faster.
; Arguments:  None.
; Return:     Nothing.

Method FlightLight.MakeSky, uses xbx xdi xsi
  local pPix:POINTER, dRow:DWORD

  SetObject xsi
  mov [xsi].pSky, $invoke(LoadPixels, $OfsCStr("PIC_SKY"), SKY_SIZE, SKY_SIZE)
  .if xax != NULL
    invoke VirtualAlloc, NULL, SKY_SIZE*SKY_SIZE*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov pPix, xax
    .if xax != NULL
      invoke MemClone, xax, [xsi].pSky, SKY_SIZE*SKY_SIZE*4
      mov ebx, SKY_SIZE
      .while ebx > SKY_SMALL
        invoke HalvePixels, pPix, ebx, ebx
        shr ebx, 1
      .endw
      invoke VirtualAlloc, NULL, SKY_SMALL*(SKY_SMALL + 2)*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
      mov [xsi].pSmall, xax
      .if xax != NULL
        invoke MemClone, xax, pPix, SKY_SMALL*SKY_SMALL*4
      .endif
      ;Tables of the offsets
      invoke VirtualAlloc, NULL, 2*(SKY_SIZE + 1)*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4 = sizeof DWORD
      mov [xsi].pSkyTable, xax
      .if xax != NULL
        mov xdi, xax
        xor ecx, ecx
        .while ecx <= SKY_SIZE
          mov edx, ecx
          and edx, SKY_SIZE - 1
          mov ebx, edx                                  ;Bits 0..1: texel in the cache line
          and ebx, 3
          mov eax, edx                                  ;Bits 2..4: cache line in the page
          and eax, 28
          shl eax, 2
          or ebx, eax
          mov eax, edx                                  ;Bits 5..10: page
          and eax, SKY_SIZE - 32
          shl eax, 5
          or ebx, eax
          shl ebx, 2                                    ;Bytes
          mov [xdi + 4*xcx], ebx
          mov ebx, edx                                  ;The same for the rows
          and ebx, 3
          shl ebx, 2
          mov eax, edx
          and eax, 28
          shl eax, 5
          or ebx, eax
          mov eax, edx
          and eax, SKY_SIZE - 32
          shl eax, 11
          or ebx, eax
          shl ebx, 2
          mov [xdi + 4*xcx + 4*(SKY_SIZE + 1)], ebx
          inc ecx
        .endw
        ;Blocks
        invoke MemClone, pPix, [xsi].pSky, SKY_SIZE*SKY_SIZE*4
        mov dRow, 0
        mov xbx, pPix
        .while dRow < SKY_SIZE
          mov ecx, dRow
          mov xdx, [xsi].pSkyTable
          mov edi, [xdx + 4*xcx + 4*(SKY_SIZE + 1)]
          add xdi, [xsi].pSky
          xor ecx, ecx
          .while ecx < SKY_SIZE
            mov eax, [xdx + 4*xcx]
            push xdx
            mov edx, [xbx]
            mov [xdi + xax], edx
            pop xdx
            add xbx, 4
            inc ecx
          .endw
          inc dRow
        .endw
      .endif
      invoke VirtualFree, pPix, 0, MEM_RELEASE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.MakeTreePictures
; Purpose:    Load the trees: shape and cover become one picture. Make the smaller sizes.
; Arguments:  None.
; Return:     Nothing.

TREE_PIXELS         equ   TREE_CELL*TREE_COLS*TREE_CELL*TREE_ROWS

Method FlightLight.MakeTreePictures, uses xbx xdi xsi
  local pForm:POINTER, pMask:POINTER, dWidth:DWORD, dHigh:DWORD, dBytes:DWORD

  SetObject xsi
  mov pForm, $invoke(LoadPixels, $OfsCStr("PIC_TREEFORM"), TREE_CELL*TREE_COLS, TREE_CELL*TREE_ROWS)
  mov pMask, $invoke(LoadPixels, $OfsCStr("PIC_TREEMASK"), TREE_CELL*TREE_COLS, TREE_CELL*TREE_ROWS)
  .if pForm != NULL && pMask != NULL
    invoke VirtualAlloc, NULL, 2*TREE_PIXELS*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;All sizes together need less than 2 pictures
    mov [xsi].pTreePics, xax
    .if xax != NULL
      mov xbx, pForm
      mov xdx, pMask
      mov ecx, TREE_PIXELS
      .while ecx != 0
        mov eax, [xdx]
        shl eax, 24
        and DWORD ptr [xbx], 00FFFFFFh
        or [xbx], eax
        add xbx, 4
        add xdx, 4
        dec ecx
      .endw
      mov dWidth, TREE_CELL*TREE_COLS
      mov dHigh, TREE_CELL*TREE_ROWS
      mov xdi, [xsi].pTreePics
      xor ebx, ebx
      .while ebx < TREE_MIPS
        mov [xsi + sizeof(POINTER)*xbx].$Obj(FlightLight).pMips, xdi
        mov eax, dWidth
        imul eax, dHigh
        shl eax, 2
        mov dBytes, eax
        invoke MemClone, xdi, pForm, dBytes
        mov eax, dBytes
        add xdi, xax
        invoke HalvePixels, pForm, dWidth, dHigh
        shr dWidth, 1
        shr dHigh, 1
        inc ebx
      .endw
    .endif
  .endif
  .if pForm != NULL
    invoke VirtualFree, pForm, 0, MEM_RELEASE
  .endif
  .if pMask != NULL
    invoke VirtualFree, pMask, 0, MEM_RELEASE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.Prepare
; Purpose:    Begin a picture: no trees yet.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightLight.Prepare, uses xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  SetObject xsi
  mov xdi, pCam
  mov [xsi].dSprites, 0
  m2z [xsi].r4Shadow
  m2m [xsi].dSizeX, [xdi].$Obj(D3RasterCamera).dSizeX, eax
  m2m [xsi].dSizeY, [xdi].$Obj(D3RasterCamera).dSizeY, eax
  invoke MemZero, addr [xsi].dSlots, SPRITE_SLOTS*4     ;4 = sizeof DWORD
  ;"Up" on the screen, y goes down
  movss xmm0, [xdi].$Obj(D3RasterCamera).VectronX.Vt.r4Y
  movss xmm1, [xdi].$Obj(D3RasterCamera).VectronY.Vt.r4Y
  xorps xmm1, OWORD ptr Mt16Sign
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
  sqrtss xmm2, xmm2
  comiss xmm2, $CReal4(0.01)
  .if CARRY?                                            ;Straight down: any direction
    xorps xmm0, xmm0
    movss xmm1, r4MtMinusOne
    movss xmm2, r4MtOne
  .endif
  divss xmm0, xmm2
  divss xmm1, xmm2
  movss [xsi].SpriteX, xmm0
  movss [xsi].SpriteY, xmm1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightLight.RunStage
; Purpose:    Let all threads do a part of the work and wait until it is done.
; Arguments:  Arg1: STAGE_xxx.
; Return:     Nothing.

Method FlightLight.RunStage, uses xsi, dWork:DWORD
  local dWorkers:DWORD

  SetObject xsi
  m2m [xsi].dStage, dWork, eax
  mov [xsi].dNextBand, 0
  mov eax, [xsi].dThreads
  dec eax
  mov dWorkers, eax
  .if eax != 0
    mov [xsi].dBusy, eax
    invoke ReleaseSemaphore, [xsi].hStart, eax, NULL
  .endif
  invoke LightBands, [xsi].pCtx
  .if dWorkers != 0
    invoke WaitForSingleObject, [xsi].hReady, INFINITE
  .endif
MethodEnd
