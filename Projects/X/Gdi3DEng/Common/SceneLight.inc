; ==================================================================================================
; Title:      SceneLight.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Second pass over the picture of a 3D game: sky, haze, fine structure of ground and rock,
;             shadows of the clouds, water, lava, reflections, trees and smooth edges.
; Notes:      Version C.1.0, December 2026
;               - First release, based on Flight3D_Light.inc. Used by Canyon3D, Hover3D and Maze3D.
;             - D3RasterCamera draws colors and depths. This object then calculates the direction and
;               the place of each pixel from its depth and completes the picture with SSE2 on all
;               processor cores.
;             - The upper byte of a pixel contains its material (MAT_xxx). The camera interpolates it
;               like a color, see SetMaterial. The camera needs r4Layer2 = 1.0e-6, no haze, a black
;               headlight and textures made by LightTexture.
;             - The game describes the place in a SCENELOOK structure, see SetLook.
;             - The sky pictures show the half sphere of the sky, seen from below: the direction x y z
;               is at the place x/(1 + y), z/(1 + y). So no angles are needed.
;             - Reflections: each pixel of the water follows the reflected ray through the finished
;               picture, until the ray is behind something. Otherwise the sky is seen.
;             - The trees are pictures with normal vectors, not with colors. So the sun always shines
;               from the right side. They are turned with the picture, but always face the camera.
;             - Rooms: a SCENELOOK without a sky. The game calculates all light itself, this object only
;               adds the reflections of the floor and the smooth edges.
;             - Resources: PIC_RELIEF, PIC_ROCK, PIC_WAVES, a sky and, if there are trees, PIC_TREEFORM
;               and PIC_TREEMASK. Rooms need none of them. Common\Res\Scene_Pictures.c made them.
; ==================================================================================================


SceneLightID        equ   900060                        ;Used only by the games of Gdi3DEng

TREE_SOLID          equ   224                           ;Cover of the solid part of a tree

MAT_NONE            equ   0                             ;The pixel is ready
MAT_GROUND          equ   36                            ;Flat ground. Up to MAT_ROCK: steeper
MAT_ROCK            equ   92                            ;Steep wall
MAT_MODEL           equ   128                           ;Without the structure of the ground
MAT_GLOSS           equ   180                           ;Reflecting floor with its own color. Down to 154: weaker
MAT_WATER           equ   240

SHADOW_SIZE         equ   128                           ;Shadow of the plane, elements

STAGE_LIGHT         equ   0                             ;Work of the threads
STAGE_EDGES         equ   1
STAGE_TREES         equ   2                             ;Store the smooth edges, draw the trees
STAGE_ENLARGE       equ   3
STAGE_MIRROR        equ   4                             ;Water and reflections
STAGE_ROWS          equ   5                             ;Procedure of the game, see RunRows
LIGHTROWSPROC       typedef proto :POINTER, :SDWORD, :SDWORD ;pWork, first row, row behind the last one

EDGE_REACH          equ   10                            ;Length of the steps that are made smooth, to each side [pixel]

SKY_SIZE            equ   2048                          ;Large pictures of the sky
SKY_SMALL           equ   256                           ;Blurred, for haze and reflections
DETAIL_SIZE         equ   512
DETAIL_ROW          equ   DETAIL_SIZE + 1               ;The first column and row are repeated
WAVE_SIZE           equ   256
TREE_CELL           equ   128                           ;Size of a tree in the picture
TREE_COLS           equ   5                             ;Shapes
TREE_ROWS           equ   16                            ;Heights of the camera, steps of 5.5 degrees
TREE_MIPS           equ   5
SPRITE_MAX          equ   16000                         ;Trees per picture
SPRITE_SLOTS        equ   2048                          ;Distances for sorting [m]
LIGHT_BAND          equ   16                            ;Rows per step of a thread
LIGHT_THREADS       equ   32
KEEP_PIXELS         equ   4096                          ;Widest picture with reflections kept for the next row
KEEP_BYTES          equ   8*KEEP_PIXELS                 ;32 bytes for 4 pixels: colors and mask
KEEP_NONE           equ   0                             ;LIGHTCTX.dKeep: calculate only
KEEP_STORE          equ   1                             ;Even row
KEEP_USE            equ   2                             ;Odd row: takes the reflections of the row above

MIRROR_STEPS        equ   13                            ;Points of a reflected ray
MIRROR_FINE         equ   4                             ;Then the interval is halved so many times

SCENECOLOR struc
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
SCENECOLOR ends

;Description of a place
SCENELOOK struc
  pSkyName      POINTER   ?                             ;Resource of the sky, 2048 x 2048 pixels
                                                        ;NULL: rooms, only reflections and smooth edges
  Sun           D3Vector  {}                            ;Direction to the sun, length 1
  r4Halo        REAL4     ?                             ;Light around the sun, 0..255
  r4Disc        REAL4     ?                             ;Sun, 0 = not visible
  r4HazeCube    REAL4     ?                             ;Haze = 1 - exp(-((distance*r4HazeCube)^3 + distance*r4HazeLine)) [1/m]
  r4HazeLine    REAL4     ?
  r4Fine        REAL4     ?                             ;Size of the repeated structures of the ground [1/m]
  r4Mid         REAL4     ?
  r4Spot        REAL4     ?
  r4Cliff       REAL4     ?                             ;The same for steep walls
  r4Stone       REAL4     ?
  r4FineAmp     REAL4     ?                             ;Strength of these structures, 0 = none
  r4MidAmp      REAL4     ?
  r4SpotAmp     REAL4     ?
  r4CliffAmp    REAL4     ?
  r4StoneAmp    REAL4     ?
  r4CloudAmp    REAL4     ?                             ;Shadows of the clouds
  Deep          SCENECOLOR {}                           ;Color of the water, seen from above
  r4WaveAmp     REAL4     ?                             ;Slope of the waves
  r4Glint       REAL4     ?                             ;Sun in the water
  dLava         DWORD     ?                             ;TRUE: MAT_WATER is lava
  r4Gloss0      REAL4     ?                             ;Reflection of MAT_GLOSS, seen from above
  r4Gloss1      REAL4     ?                             ;and additionally at a flat angle
  dGlossSky     DWORD     ?                             ;TRUE: MAT_GLOSS reflects the sky too
SCENELOOK ends

SCENETREE struc
  Pos           D3Vector  {}                            ;Foot
  r4Size        REAL4     ?                             ;Half of the height and of the largest width [m]
  dShape        DWORD     ?                             ;Column in TreeForm.png
  Tint          SCENECOLOR {}                           ;Color, 256 = unchanged
SCENETREE ends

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
  r4CliffU      REAL4     4 dup(?)                      ;Steep walls: along x and down
  r4CliffV      REAL4     4 dup(?)
  r4CliffK      REAL4     4 dup(?)
  r4CliffZU     REAL4     4 dup(?)                      ;Along z and down
  r4CliffZV     REAL4     4 dup(?)
  r4CliffZK     REAL4     4 dup(?)
  r4StoneU      REAL4     4 dup(?)
  r4StoneV      REAL4     4 dup(?)
  r4StoneK      REAL4     4 dup(?)
  r4StoneZU     REAL4     4 dup(?)
  r4StoneZV     REAL4     4 dup(?)
  r4StoneZK     REAL4     4 dup(?)
  r4Lava1U      REAL4     4 dup(?)
  r4Lava1V      REAL4     4 dup(?)
  r4Lava1K      REAL4     4 dup(?)
  r4Lava2U      REAL4     4 dup(?)
  r4Lava2V      REAL4     4 dup(?)
  r4Lava2K      REAL4     4 dup(?)
  r4Lava3U      REAL4     4 dup(?)
  r4Lava3V      REAL4     4 dup(?)
  r4Lava3K      REAL4     4 dup(?)
  r4Halo        REAL4     4 dup(?)
  r4Disc        REAL4     4 dup(?)
  r4Gloss0      REAL4     4 dup(?)
  r4Gloss1      REAL4     4 dup(?)
  r4CamRX       REAL4     4 dup(?)                      ;Vectors of the camera: right, up, forward
  r4CamRY       REAL4     4 dup(?)
  r4CamRZ       REAL4     4 dup(?)
  r4CamUX       REAL4     4 dup(?)
  r4CamUY       REAL4     4 dup(?)
  r4CamUZ       REAL4     4 dup(?)
  r4CamFX       REAL4     4 dup(?)
  r4CamFY       REAL4     4 dup(?)
  r4CamFZ       REAL4     4 dup(?)
  r4Focal       REAL4     4 dup(?)                      ;Pixels per tangent
  r4MidX        REAL4     4 dup(?)                      ;Middle of the picture
  r4MidY        REAL4     4 dup(?)
  r4LastX       REAL4     4 dup(?)                      ;Last column and row
  r4LastY       REAL4     4 dup(?)
  r4CliffPix    REAL4     4 dup(?)
  r4CliffZPix   REAL4     4 dup(?)
  r4StonePix    REAL4     4 dup(?)
  r4StoneZPix   REAL4     4 dup(?)
  r4CliffAmp    REAL4     4 dup(?)
  r4CliffZAmp   REAL4     4 dup(?)
  r4StoneAmp    REAL4     4 dup(?)
  r4StoneZAmp   REAL4     4 dup(?)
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
  r4PY          REAL4     4 dup(?)
  r4PD          REAL4     4 dup(?)                      ;Down = - r4PY
  r4Steep       REAL4     4 dup(?)                      ;0 = flat, 1 = wall
  r4Even        REAL4     4 dup(?)                      ;1 - r4Steep
  r4CX          REAL4     4 dup(?)                      ;Place and reflected direction in the system of the camera
  r4CY          REAL4     4 dup(?)
  r4QX          REAL4     4 dup(?)
  r4QY          REAL4     4 dup(?)
  r4QZ          REAL4     4 dup(?)
  r4From        REAL4     4 dup(?)                      ;Interval of the ray
  r4Until       REAL4     4 dup(?)
  dHit          DWORD     4 dup(?)                      ;Masks
  dGloss        DWORD     4 dup(?)
  dPlace        DWORD     4 dup(?)                      ;Pixel of the reflection
  dColor        DWORD     4 dup(?)
  r4RayMax      REAL4     4 dup(?)
  r4Tmp2        REAL4     4 dup(?)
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
  r4ShadowH     REAL4     4 dup(?)                      ;Height of the plane
  r4SlantX      REAL4     4 dup(?)                      ;The light goes to the side: Sun.x/Sun.y
  r4SlantZ      REAL4     4 dup(?)
  wHaze         WORD      8 dup(?)                      ;Color of the haze, 2 times
  dPix          DWORD     4 dup(?)
  dMatter       DWORD     4 dup(?)                      ;Material of the reflecting pixels, upper byte
  r4Weight      REAL4     4 dup(?)                      ;Strength of the reflection, 0..1
  xDelta        XWORD     ?                             ;Depth buffer - pixels
  pSky          POINTER   ?
  pSkyTable     POINTER   ?                             ;Offsets of the columns and the rows of the sky
  pSmall        POINTER   ?
  pFine         POINTER   ?                             ;DETAIL_ROW x DETAIL_ROW BYTEs each
  pCloud        POINTER   ?
  pSpot         POINTER   ?
  pWaves        POINTER   ?
  pCliff        POINTER   ?
  pStone        POINTER   ?
  pCrust        POINTER   ?
  pShadow       POINTER   ?                             ;SHADOW_SIZE x SHADOW_SIZE REAL4
  r4Shadow      REAL4     ?                             ;Strength, 0 = no shadow of the plane
  pLight        POINTER   ?
  pKeep         POINTER   ?                             ;Reflections of the row above, own memory of the thread
  pKeepNow      POINTER   ?
  dKeep         DWORD     ?                             ;KEEP_...
  dGroups       DWORD     ?
  dRowBytes     DWORD     ?                             ;Of the picture
  dRowPixels    DWORD     ?
  dRow          DWORD     ?
  r4Pixel       REAL4     ?                             ;Tangent per pixel
  dLava         DWORD     ?
  dGlossSky     DWORD     ?
  dRoom         DWORD     ?                             ;TRUE: no sky
  dAlongX       DWORD     ?
  dLeft         DWORD     ?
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

Object SceneLight, SceneLightID, Primer
  VirtualMethod   AddTrees,         $ObjPtr(D3RasterCamera), POINTER, DWORD
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), REAL4
  RedefineMethod  Init,             POINTER
  VirtualMethod   SetLook,          POINTER
  VirtualMethod   Enlarge,          $ObjPtr(D3RasterCamera), $ObjPtr(D3RasterCamera)
  StaticMethod    RunRows,          POINTER, POINTER, DWORD
  StaticMethod    RunStage,         DWORD
  StaticMethod    MakeDetail
  StaticMethod    MakeTable,        POINTER, POINTER
  VirtualMethod   MakeShadow,       POINTER, DWORD, POINTER, DWORD, POINTER, REAL4, REAL4
  StaticMethod    MakeSky,          POINTER
  StaticMethod    MakeTreePictures
  VirtualMethod   Prepare,          $ObjPtr(D3RasterCamera)

  DefineVariable  pSky,             POINTER,      NULL
  DefineVariable  pSkyTable,        POINTER,      NULL    ;SKY_SIZE + 1 DWORDs for the columns, then for the rows
  DefineVariable  pSmall,           POINTER,      NULL
  DefineVariable  Look,             SCENELOOK,    {}
  DefineVariable  r4ShadowK,        REAL4,        5.0     ;Elements per meter of the shadow
  DefineVariable  pDetail,          POINTER,      NULL    ;3 tables of PIC_RELIEF, then 3 of PIC_ROCK
  DefineVariable  pWaves,           POINTER,      NULL
  DefineVariable  pShadow,          POINTER,      NULL    ;Shadow of the plane and work memory of the same size
  DefineVariable  r4Shadow,         REAL4,        0.0     ;Strength, 0 = none
  DefineVariable  ShadowPos,        D3Vector,     {}
  DefineVariable  pTreePics,        POINTER,      NULL    ;All sizes
  DefineVariable  pMips,            POINTER,      TREE_MIPS dup(NULL)
  DefineVariable  pSprites,         POINTER,      NULL
  DefineVariable  pCtx,             POINTER,      NULL    ;LIGHTCTX for each thread
  DefineVariable  pKeep,            POINTER,      NULL    ;KEEP_BYTES for each thread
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
  DefineVariable  dBandRows,        DWORD,        0       ;Rows of the picture that the threads calculate
  DefineVariable  pRowsProc,        POINTER,      NULL    ;See RunRows
  DefineVariable  pRowsWork,        POINTER,      NULL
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
  DefineVariable  bMirror,          DWORD,        FALSE   ;The picture contains water or reflections
  DefineVariable  dStop,            DWORD,        FALSE
ObjectEnd

.const
align 16
LtEdge          REAL4     4 dup(0.10)                   ;Difference of the depth that is an edge
LtEdgeMin       REAL4     4 dup(4.0e-5)
LtNear          REAL4     4 dup(0.0667)                 ;1/15 m
LtNearRoom      REAL4     4 dup(2.5)                    ;The same for rooms, their unit is larger: 1/0.4
LtRoomWeak      REAL4     4 dup(0.04)                   ;Weakest reflection in a room
LtContrast      BYTE      16 dup(10)
LtMatGround     DWORD     4 dup(16)                     ;Limits between the materials
LtMatModel      DWORD     4 dup(110)
LtMatGloss      DWORD     4 dup(154)
LtMatWater      DWORD     4 dup(210)
LtMatFlat       REAL4     4 dup(36.0)                   ;MAT_GROUND
LtMatRange      REAL4     4 dup(0.017857143)            ;1/(MAT_ROCK - MAT_GROUND)
LtColorMask     DWORD     4 dup(00FFFFFFh)
LtRayFirst      REAL4     4 dup(0.03)                   ;First point of a reflected ray: part of the distance
LtRayMin        REAL4     4 dup(0.12)                   ;[m]
LtRayGrow       REAL4     4 dup(1.42)                   ;Then each point is farther away
LtRayEnd        REAL4     4 dup(60.0)                   ;The last one is almost at the horizon
LtNearer        REAL4     4 dup(1.0015)                 ;Tolerance of the depth
LtRayFront      REAL4     4 dup(1.35)                   ;Things nearer than 1/1.35 of the distance are in front
LtLavaWide      REAL4     4 dup(0.62)                   ;Parts of the 2 sizes of the plates
LtLavaFine      REAL4     4 dup(0.38)
LtLavaHot       REAL4     4 dup(0.42)                   ;Additional heat
LtLavaTop       REAL4     4 dup(0.62)                   ;Plates above this height are cold
LtLavaGain      REAL4     4 dup(1.55)
LtLavaR         REAL4     4 dup(231.0)                  ;Color of the hottest place
LtLavaG         REAL4     4 dup(168.0)
LtLavaB         REAL4     4 dup(62.0)
LtLavaDark      REAL4     4 dup(18.0)                   ;Color of the plates
LtFlat          REAL4     4 dup(0.02)                   ;Smallest slope
LtSlopeMax      REAL4     4 dup(0.4)                    ;Steepest road with reflections
LtGlossLow      REAL4     4 dup(150.0)                  ;Material without reflection
LtGlossRange    REAL4     4 dup(0.0344)                 ;1/(MAT_GLOSS - 150 - 1), 1 for rounding
LtGlossFar      REAL4     4 dup(0.006)                  ;Half of the reflection of a floor after 167 m
LtMirror        REAL4     4 dup(0.88)
LtCount         REAL4     0.0, 1.0, 2.0, 3.0
LtFour          REAL4     4 dup(4.0)
Sl16Sign        DWORD     4 dup(80000000h)
Sl16Abs         DWORD     4 dup(7FFFFFFFh)
LtBias          WORD      128, 128, 0, 0, 0, 0, 0, 0
r4LtSkyRad      REAL4     922.5225                      ;1024/1.11: the border of Sky.jpg is 6 degrees below the horizon
r4LtSmallRad    REAL4     115.3153                      ;128/1.11
r4LtWave        REAL4     0.041                         ;1/24 m
r4LtSwell       REAL4     0.0071                        ;1/140 m
r4LtTable       REAL4     512.0                         ;DETAIL_SIZE
r4LtLava1       REAL4     0.0110                        ;1/91 m: size of the crust
r4LtLava2       REAL4     0.0370                        ;1/27 m
r4LtLava3       REAL4     0.0016                        ;1/625 m
r4LtPerPixel    REAL4     120.0                         ;A structure disappears if a pixel is larger than 1/120 of its size
r4LtFull        REAL4     256.0                         ;Brightness 1.0
r4LtMaterial    REAL4     1.0e6                         ;The camera multiplies the light layer 2 by 1.0e-6
r4SlHalf        REAL4     0.5
r4SlOne         REAL4     1.0
r4SlMinusOne    REAL4     -1.0
r4SlTiny        REAL4     1.0e-6                        ;Protects from a division by zero
r4LtByte        REAL4     0.0039215686                  ;1/255
r4LtCloud       REAL4     1.0e-4                        ;Clouds are repeated after 10 km

.code
; --------------------------------------------------------------------------------------------------
; Macros:     SlSub, SlCopy, SlDot
; Purpose:    Calculate with D3Vectors in memory. SlDot returns the result in xmm0.
; Note:       They change xmm0 and xmm1 only.

SlSub macro Dst:req, VecA:req, VecB:req                 ;;Dst = A - B
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, VecA.Axis
    subss xmm0, VecB.Axis
    movss Dst.Axis, xmm0
  endm
endm

SlCopy macro Dst:req, Src:req
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Src.Axis
    movss Dst.Axis, xmm0
  endm
endm

SlDot macro VecA:req, VecB:req
  movss xmm0, VecA.r4X
  mulss xmm0, VecB.r4X
  movss xmm1, VecA.r4Y
  mulss xmm1, VecB.r4Y
  addss xmm0, xmm1
  movss xmm1, VecA.r4Z
  mulss xmm1, VecB.r4Z
  addss xmm0, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SetMaterial
; Purpose:    Store the material of a corner. The camera calculates v + Unused*r4Layer2 as the fourth
;             color. It becomes the upper byte of the pixels.
; Arguments:  Arg1: Register -> D3TEXVERTEX. r4V must be set before.
;             Arg2: Material as REAL4 in memory.
; Note:       Changes xmm0.

SetMaterial macro Corner:req, Material:req
  movss xmm0, Material
  subss xmm0, [Corner].D3TEXVERTEX.r4V
  mulss xmm0, r4LtMaterial
  movss [Corner].D3TEXVERTEX.r4Unused, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SlFloor
; Purpose:    eax = largest integer that is not larger than xmm0.
; Note:       Changes xmm1.

SlFloor macro
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  comiss xmm0, xmm1
  .if CARRY?
    dec eax
  .endif
endm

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
    .if dSize < 16                                      ;Smallest size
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
;             Arg3-4: Coordinates, names in LIGHTCTX.
; Note:       Result: xmm0 = 0..1. Changes eax, xsi and all xmm.

Structure macro Name:req, Prefix:req, PlaceU:=<r4PX>, PlaceV:=<r4PZ>
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.PlaceU
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.PlaceV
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
  pand xmm5, OWORD ptr LtColorMask
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.Mask
  pand xmm5, xmm0
  pandn xmm0, OWORD ptr [xdi]
  por xmm5, xmm0
  movdqa OWORD ptr [xdi], xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      AddStructure
; Purpose:    Add the fine structure of the ground to r4Sum, less where it is smaller than the pixels.
; Arguments:  Arg1: Mid, Fine, Cliff or Stone.
;             Arg2: Name of the pointer in LIGHTCTX.
;             Arg3: Name of the factor in LIGHTCTX: r4Even or r4Steep.
;             Arg4-5: Coordinates, names in LIGHTCTX.

AddStructure macro Item:req, Table:req, Factor:req, PlaceU:req, PlaceV:req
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
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.Factor
  movaps OWORD ptr [xbx].LIGHTCTX.r4RX, xmm0
  Structure Table, Item, PlaceU, PlaceV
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
  addss xmm2, r4SlHalf                                  ;;0..1
  cvtsi2ss xmm0, edx
  subss xmm3, xmm0
  addss xmm3, r4SlHalf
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
; Macros:     PixelPlace, CloudLight
; Purpose:    PixelPlace: places of 4 pixels and the color of the haze behind them.
;             CloudLight: light between the clouds, r4Tmp = 0..1. Argument: name of the mask in LIGHTCTX.
; Note:       They change all xmm, eax, ecx, xdx and xsi.

PixelPlace macro
  local NoHaze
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
  movaps xmm0, xmm1
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4DY
  movaps OWORD ptr [xbx].LIGHTCTX.r4PY, xmm0
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4DZ
  movaps OWORD ptr [xbx].LIGHTCTX.r4PZ, xmm1
  ;Color of the haze: the sky at the horizon in this direction
  cmp [xbx].LIGHTCTX.dRoom, FALSE                       ;;A room has none
  jne NoHaze
  movss xmm0, [xbx].LIGHTCTX.r4DX[4]
  movss xmm1, [xbx].LIGHTCTX.r4DZ[4]
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
  addss xmm2, r4SlTiny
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
NoHaze:
endm

CloudLight macro Mask:req
  ;Shadow of the clouds: r4Tmp = light, 0..1
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.Mask
  movmskps eax, xmm0
  bsf eax, eax                                          ;First pixel that is not sky
  movss xmm6, [xbx + 4*xax].LIGHTCTX.r4PX
  movss xmm7, [xbx + 4*xax].LIGHTCTX.r4PZ
  WideStructure pCloud, Cloud
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4CloudAmp
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm1, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.r4Tmp, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  LightRow
; Purpose:    Complete a row of the picture, except water and reflections.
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
  movdqa OWORD ptr [xbx].LIGHTCTX.dWet, xmm3            ;It is drawn later, see MirrorRow
  movdqa xmm4, xmm2
  pcmpgtd xmm4, OWORD ptr LtMatGround
  movdqa xmm5, xmm3
  pandn xmm5, xmm4
  movdqa OWORD ptr [xbx].LIGHTCTX.dLand, xmm5
  movdqa xmm6, xmm2
  pcmpgtd xmm6, OWORD ptr LtMatModel
  movdqa OWORD ptr [xbx].LIGHTCTX.dPlain, xmm6
  movdqa xmm7, xmm2
  pcmpgtd xmm7, OWORD ptr LtMatGloss
  pandn xmm3, xmm7
  movdqa OWORD ptr [xbx].LIGHTCTX.dGloss, xmm3
  cvtdq2ps xmm2, xmm2
  subps xmm2, OWORD ptr LtMatFlat
  mulps xmm2, OWORD ptr LtMatRange
  maxps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm2, OWORD ptr [xbx].LIGHTCTX.r4One
  andnps xmm6, xmm2
  movaps OWORD ptr [xbx].LIGHTCTX.r4Steep, xmm6
  movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4One
  subps xmm2, xmm6
  movaps OWORD ptr [xbx].LIGHTCTX.r4Even, xmm2
  movmskps eax, xmm5
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  movmskps ecx, xmm0
  .if ecx != 0
    mov xsi, [xbx].LIGHTCTX.pLight
    mov [xsi].$Obj(SceneLight).bMirror, TRUE
  .endif
  movmskps ecx, xmm1
  or eax, ecx
  jz @@Done                                             ;Only finished pixels and water
  mov eax, ecx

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
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Halo
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Disc
  addps xmm0, xmm1
  minps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Byte
  cvtps2dq xmm0, xmm0
  movdqa xmm1, xmm0
  pslld xmm1, 8
  por xmm0, xmm1
  pslld xmm1, 8
  por xmm0, xmm1
  paddusb xmm5, xmm0
  pand xmm5, OWORD ptr LtColorMask
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dSky
  pand xmm5, xmm0
  pandn xmm0, OWORD ptr [xdi]
  por xmm5, xmm0
  movdqa OWORD ptr [xdi], xmm5

@@Solid:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dLand
  movmskps eax, xmm0
  test eax, eax
  jz @@Done
  PixelPlace
  CloudLight dLand

  ;Shadow of the plane
  cmp [xbx].LIGHTCTX.r4Shadow, 0
  je @@NoShadow
  movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4ShadowH       ;Follow the light up to the height of the plane
  subps xmm2, OWORD ptr [xbx].LIGHTCTX.r4PY
  movaps xmm0, xmm2
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4SlantX
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PX
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4ShadowU
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4ShadowK
  movaps xmm1, xmm2
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4SlantZ
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PZ
  movaps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Zero
  cmpltps xmm6, xmm2                                    ;Only below the plane
  subps xmm1, OWORD ptr [xbx].LIGHTCTX.r4ShadowV
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4ShadowK
  movaps xmm2, xmm0
  minps xmm2, xmm1
  movaps xmm3, xmm0
  maxps xmm3, xmm1
  movaps xmm4, OWORD ptr [xbx].LIGHTCTX.dPlain
  andnps xmm4, OWORD ptr [xbx].LIGHTCTX.dLand
  andps xmm4, xmm6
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
      movss xmm1, r4SlOne
      subss xmm1, xmm0
      mulss xmm1, [xbx].LIGHTCTX.r4Tmp[4*Index]
      movss [xbx].LIGHTCTX.r4Tmp[4*Index], xmm1
    .endif
  endm
@@NoShadow:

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
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  cmpltps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Even
  movmskps eax, xmm0
  test eax, eax
  jz @@NoGround
  AddStructure Mid, pFine, r4Even, r4PX, r4PZ
  AddStructure Fine, pFine, r4Even, r4PX, r4PZ
@@NoGround:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  cmpltps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Steep
  movmskps eax, xmm0
  test eax, eax
  jz @@NoWall
  ;Direction of the wall. 1/z is linear in the picture, its changes are the normal vector m:
  ;m*right = change to the right/r4Pixel, m*up = - change down/r4Pixel, m*direction = 1/z
  mov xdx, [xbx].LIGHTCTX.xDelta
  add xdx, xdi
  mov eax, [xbx].LIGHTCTX.dRowBytes                     ;Compare with the row above, the first row with the next one
  .if [xbx].LIGHTCTX.dRow != 0
    neg eax
  .endif
  if TARGET_BITNESS eq 64
    movsxd rax, eax
  endif
  movss xmm2, REAL4 ptr [xdx + 12]
  subss xmm2, REAL4 ptr [xdx]
  mulss xmm2, $CReal4(0.33333333)                       ;3 pixels
  movss xmm3, REAL4 ptr [xdx]
  subss xmm3, REAL4 ptr [xdx + xax]
  .if [xbx].LIGHTCTX.dRow != 0
    xorps xmm3, OWORD ptr Sl16Sign
  .endif
  divss xmm2, [xbx].LIGHTCTX.r4Pixel                    ;m*right
  divss xmm3, [xbx].LIGHTCTX.r4Pixel                    ;m*up
  ;m*forward = 1/z - (m*right)*a - (m*up)*b with direction = forward + right*a + up*b
  movss xmm4, REAL4 ptr [xdx]
  for Pair, <R, U>
    movss xmm0, [xbx].LIGHTCTX.r4DX
    mulss xmm0, [xbx].LIGHTCTX.r4Cam&Pair&X
    movss xmm1, [xbx].LIGHTCTX.r4DY
    mulss xmm1, [xbx].LIGHTCTX.r4Cam&Pair&Y
    addss xmm0, xmm1
    movss xmm1, [xbx].LIGHTCTX.r4DZ
    mulss xmm1, [xbx].LIGHTCTX.r4Cam&Pair&Z
    addss xmm0, xmm1
    ifidn <Pair>, <R>
      mulss xmm0, xmm2
    else
      mulss xmm0, xmm3
    endif
    subss xmm4, xmm0
  endm
  for Item, <X, Z>
    movss xmm0, xmm2
    mulss xmm0, [xbx].LIGHTCTX.r4CamR&Item
    movss xmm1, xmm3
    mulss xmm1, [xbx].LIGHTCTX.r4CamU&Item
    addss xmm0, xmm1
    movss xmm1, xmm4
    mulss xmm1, [xbx].LIGHTCTX.r4CamF&Item
    addss xmm0, xmm1
    mulss xmm0, xmm0
    ifidn <Item>, <X>
      movss xmm5, xmm0
    endif
  endm
  comiss xmm5, xmm0
  setc al                                               ;1 = it faces z, so it runs along x
  movzx eax, al
  mov [xbx].LIGHTCTX.dAlongX, eax
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PY
  movaps OWORD ptr [xbx].LIGHTCTX.r4PD, xmm0
  cmp eax, 0
  je @@AlongZ
  AddStructure Cliff, pCliff, r4Steep, r4PX, r4PD
  AddStructure Stone, pStone, r4Steep, r4PX, r4PD
  jmp @@NoWall
@@AlongZ:
  AddStructure CliffZ, pCliff, r4Steep, r4PZ, r4PD
  AddStructure StoneZ, pStone, r4Steep, r4PZ, r4PD
@@NoWall:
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
  movdqa xmm1, OWORD ptr [xdi]
  psrld xmm1, 24
  pslld xmm1, 24
  pand xmm1, OWORD ptr [xbx].LIGHTCTX.dGloss
  movdqa OWORD ptr [xbx].LIGHTCTX.dMatter, xmm1
  MixHaze dLand
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dMatter         ;Reflections follow, see MirrorRow
  por xmm0, OWORD ptr [xdi]
  movdqa OWORD ptr [xdi], xmm0
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss
  movmskps eax, xmm0
  .if eax != 0
    mov xsi, [xbx].LIGHTCTX.pLight
    mov [xsi].$Obj(SceneLight).bMirror, TRUE
  .endif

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
; Procedure:  RoomRow
; Purpose:    The same as LightRow for rooms. The colors are ready, only the materials are removed.
; Arguments:  Arg1: -> LIGHTCTX.
;             Arg2: -> First pixel.
; Return:     Nothing.
; Note:       Changes xmm0-xmm4.

RoomRow proc uses xbx xdi, pCtx:POINTER, pFirst:POINTER
  mov xbx, pCtx
  mov xdi, pFirst
  mov ecx, [xbx].LIGHTCTX.dGroups
  pxor xmm4, xmm4
  align 16
@@Next:
  movdqa xmm0, OWORD ptr [xdi]
  movdqa xmm1, xmm0
  psrld xmm1, 24
  pcmpgtd xmm1, OWORD ptr LtMatGloss                    ;Reflections follow, see MirrorRow
  por xmm4, xmm1
  por xmm1, OWORD ptr LtColorMask
  pand xmm0, xmm1
  movdqa OWORD ptr [xdi], xmm0
  add xdi, 16                                           ;4 pixels
  dec ecx
  jnz @@Next
  movmskps eax, xmm4
  .if eax != 0
    mov xbx, [xbx].LIGHTCTX.pLight
    mov [xbx].$Obj(SceneLight).bMirror, TRUE
  .endif
  ret
RoomRow endp

; --------------------------------------------------------------------------------------------------
; Macro:      RayPoint
; Purpose:    Compare a point of 4 reflected rays with the picture.
; Arguments:  None.
; Note:       xmm0 = lengths of the rays. Result: xmm0 = mask, the point is behind something.
;             dPlace = numbers of the pixels. Changes eax, ecx, xsi and xmm1-xmm6.

RayPoint macro
  movaps xmm3, xmm0
  mulps xmm3, OWORD ptr [xbx].LIGHTCTX.r4QZ
  addps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Z4             ;;z
  movaps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Z4
  mulps xmm6, OWORD ptr LtFlat
  movaps xmm5, xmm6
  cmpltps xmm5, xmm3                                    ;;Mask: in front of the camera
  maxps xmm3, xmm6
  movaps xmm4, OWORD ptr [xbx].LIGHTCTX.r4One
  divps xmm4, xmm3                                      ;;1/z
  movaps xmm3, xmm4
  mulps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Focal
  movaps xmm1, xmm0
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4QX
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4CX
  mulps xmm1, xmm3
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4MidX
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4QY
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4CY
  mulps xmm0, xmm3
  movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4MidY
  subps xmm2, xmm0
  ;;Beside the picture the border continues
  maxps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm1, OWORD ptr [xbx].LIGHTCTX.r4LastX
  maxps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm2, OWORD ptr [xbx].LIGHTCTX.r4LastY
  cvtps2dq xmm1, xmm1
  cvtps2dq xmm2, xmm2
  pslld xmm2, 16
  por xmm1, xmm2
  movdqa OWORD ptr [xbx].LIGHTCTX.dPlace, xmm1
  mov xsi, [xbx].LIGHTCTX.pLight
  mov xsi, [xsi].$Obj(SceneLight).pPixels
  add xsi, [xbx].LIGHTCTX.xDelta
  for Index, <0, 1, 2, 3>
    movzx eax, WORD ptr [xbx].LIGHTCTX.dPlace[4*Index + 2]
    movzx ecx, WORD ptr [xbx].LIGHTCTX.dPlace[4*Index]
    imul eax, [xbx].LIGHTCTX.dRowPixels
    add eax, ecx
    mov [xbx].LIGHTCTX.dPlace[4*Index], eax
    mov eax, [xsi + 4*xax]
    mov [xbx].LIGHTCTX.dIdx[4*Index], eax
  endm
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dIdx            ;;1/z of the picture
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RayMax        ;;Things in front of the water are no goals
  cmpltps xmm1, xmm0
  andnps xmm1, xmm5
  mulps xmm4, OWORD ptr LtNearer
  cmpltps xmm4, xmm0
  movaps xmm0, xmm4
  andps xmm0, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      FollowRay
; Purpose:    Find what 4 reflected rays meet.
; Arguments:  None.
; Note:       r4RX, r4RY, r4RZ = directions, length 1. Result: dHit = mask, dColor = colors.
;             Changes eax, ecx, xsi and all xmm.

FollowRay macro
  local NextStep, Refine, Found, Last
  ;;Place and direction in the system of the camera
  for Item, <R, U, F>
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4RX
    mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&X
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RY
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Y
    addps xmm0, xmm1
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4RZ
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Z
    addps xmm0, xmm1
    ifidn <Item>, <R>
      movaps OWORD ptr [xbx].LIGHTCTX.r4QX, xmm0
    elseifidn <Item>, <U>
      movaps OWORD ptr [xbx].LIGHTCTX.r4QY, xmm0
    else
      movaps OWORD ptr [xbx].LIGHTCTX.r4QZ, xmm0
    endif
  endm
  for Item, <R, U>
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4PX
    mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&X
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PY
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Y
    addps xmm0, xmm1
    movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4PZ
    mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Z
    addps xmm0, xmm1
    ifidn <Item>, <R>
      movaps OWORD ptr [xbx].LIGHTCTX.r4CX, xmm0
    else
      movaps OWORD ptr [xbx].LIGHTCTX.r4CY, xmm0
    endif
  endm
  movaps xmm0, OWORD ptr LtRayFront
  divps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Z4
  movaps OWORD ptr [xbx].LIGHTCTX.r4RayMax, xmm0
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  movaps OWORD ptr [xbx].LIGHTCTX.r4From, xmm0
  ;;Pixels without water need no ray
  movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.dWet
  por xmm1, OWORD ptr [xbx].LIGHTCTX.dGloss
  pcmpeqd xmm1, xmm0
  movdqa OWORD ptr [xbx].LIGHTCTX.dHit, xmm1
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Dist
  mulps xmm0, OWORD ptr LtRayFirst
  addps xmm0, OWORD ptr LtRayMin
  movaps OWORD ptr [xbx].LIGHTCTX.r4Until, xmm0
  mov [xbx].LIGHTCTX.dLeft, MIRROR_STEPS
NextStep:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Until
  RayPoint
  orps xmm0, OWORD ptr [xbx].LIGHTCTX.dHit
  movaps OWORD ptr [xbx].LIGHTCTX.dHit, xmm0
  movmskps eax, xmm0
  cmp eax, 15
  je Found
  dec [xbx].LIGHTCTX.dLeft
  jz Last
  ;;The interval stays where something was found
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Until
  movaps xmm2, xmm1
  mulps xmm2, OWORD ptr LtRayGrow
  movaps xmm3, xmm0
  movaps xmm4, xmm0
  andps xmm3, xmm1
  andnps xmm4, xmm2
  orps xmm3, xmm4
  movaps OWORD ptr [xbx].LIGHTCTX.r4Until, xmm3
  movaps xmm3, xmm0
  andps xmm3, OWORD ptr [xbx].LIGHTCTX.r4From
  andnps xmm0, xmm1
  orps xmm0, xmm3
  movaps OWORD ptr [xbx].LIGHTCTX.r4From, xmm0
  jmp NextStep
Last:
  ;;Far away: what is seen in the direction of the ray?
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Dist
  mulps xmm1, OWORD ptr LtRayEnd
  movaps xmm2, xmm0
  andps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Until
  andnps xmm0, xmm1
  orps xmm0, xmm2
  movaps OWORD ptr [xbx].LIGHTCTX.r4Until, xmm0
  RayPoint
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.dHit
  movaps xmm2, xmm1
  orps xmm2, xmm0
  movaps OWORD ptr [xbx].LIGHTCTX.dHit, xmm2
  ;;Its place is known already, no search
  andnps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Until
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4From
  maxps xmm0, xmm1
  movaps OWORD ptr [xbx].LIGHTCTX.r4From, xmm0
Found:
  mov [xbx].LIGHTCTX.dLeft, MIRROR_FINE
Refine:
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4From
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Until
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Half
  movaps OWORD ptr [xbx].LIGHTCTX.r4Tmp2, xmm0
  RayPoint
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Tmp2
  movaps xmm2, xmm0
  movaps xmm3, xmm0
  andps xmm2, xmm1
  andnps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Until
  orps xmm2, xmm3
  movaps OWORD ptr [xbx].LIGHTCTX.r4Until, xmm2
  movaps xmm3, xmm0
  andps xmm3, OWORD ptr [xbx].LIGHTCTX.r4From
  andnps xmm0, xmm1
  orps xmm0, xmm3
  movaps OWORD ptr [xbx].LIGHTCTX.r4From, xmm0
  dec [xbx].LIGHTCTX.dLeft
  jnz Refine
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Until
  RayPoint
  mov xsi, [xbx].LIGHTCTX.pLight
  mov xsi, [xsi].$Obj(SceneLight).pPixels
  for Index, <0, 1, 2, 3>
    mov eax, [xbx].LIGHTCTX.dPlace[4*Index]
    mov eax, [xsi + 4*xax]
    mov [xbx].LIGHTCTX.dColor[4*Index], eax
  endm
  ;;Other water has no color yet: use the sky
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dColor
  psrad xmm0, 31
  pandn xmm0, OWORD ptr [xbx].LIGHTCTX.dHit
  movdqa OWORD ptr [xbx].LIGHTCTX.dHit, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SmallerOf
; Purpose:    Keep the value that is nearer to 0.0 of 4 pairs.
; Arguments:  Arg1: Register with the first values, receives the result.
;             Arg2: Register with the second values.
; Note:       Changes Arg2, xmm5 and xmm6.

SmallerOf macro First:req, Second:req
  movaps xmm5, First
  andps xmm5, OWORD ptr Sl16Abs
  movaps xmm6, Second
  andps xmm6, OWORD ptr Sl16Abs
  cmpltps xmm5, xmm6
  andps First, xmm5
  andnps xmm5, Second
  orps First, xmm5
endm

; --------------------------------------------------------------------------------------------------
; Macro:      FloorSlope
; Purpose:    Slope of a road that goes up and down, from the depths of the neighbors.
; Arguments:  None.
; Note:       1/z of a plane changes evenly from pixel to pixel. This gives its normal vector:
;             right = -change to the right, up = change downwards, forward follows from the pixel itself.
;             Result: r4NX and r4NZ of the floor pixels. Changes eax, ecx, xdx, xsi and all xmm.

FloorSlope macro
  local Done
  mov xsi, [xbx].LIGHTCTX.pLight
  mov eax, [xbx].LIGHTCTX.dRow
  test eax, eax
  jz Done                                               ;;No row above
  inc eax
  cmp eax, [xsi].$Obj(SceneLight).dSizeY
  jae Done                                              ;;No row below
  mov ecx, [xbx].LIGHTCTX.dRowBytes
  mov xdx, xdi
  sub xdx, xcx                                          ;;Row above
  ;;All neighbors must belong to the floor
  movdqa xmm7, OWORD ptr [xbx].LIGHTCTX.dGloss
  for Item, <[xdi - 4], [xdi + 4], [xdx], [xdi + xcx]>
    movdqu xmm0, OWORD ptr Item
    psrld xmm0, 24
    pcmpgtd xmm0, OWORD ptr LtMatGround
    pand xmm7, xmm0
  endm
  movmskps eax, xmm7
  test eax, eax
  jz Done
  mov xax, [xbx].LIGHTCTX.xDelta
  add xdx, xax
  add xax, xdi                                          ;;-> 1/z
  ;;Two neighbors for each direction: the smaller change is right, the other one can cross an edge
  movaps xmm2, OWORD ptr [xax]
  movups xmm0, OWORD ptr [xax - 4]                      ;;Right
  subps xmm0, xmm2
  movups xmm3, OWORD ptr [xax + 4]
  movaps xmm4, xmm2
  subps xmm4, xmm3
  SmallerOf xmm0, xmm4
  movups xmm1, OWORD ptr [xax + xcx]                    ;;Up
  subps xmm1, xmm2
  movups xmm3, OWORD ptr [xdx]
  movaps xmm4, xmm2
  subps xmm4, xmm3
  SmallerOf xmm1, xmm4
  mulps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Focal
  mulps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Focal
  movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Zero
  subps xmm2, OWORD ptr [xax]                           ;;Forward = -1/z - right*x - up*y
  for Item, <R, U>
    movaps xmm3, OWORD ptr [xbx].LIGHTCTX.r4DX
    mulps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&X
    movaps xmm4, OWORD ptr [xbx].LIGHTCTX.r4DY
    mulps xmm4, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Y
    addps xmm3, xmm4
    movaps xmm4, OWORD ptr [xbx].LIGHTCTX.r4DZ
    mulps xmm4, OWORD ptr [xbx].LIGHTCTX.r4Cam&Item&Z
    addps xmm3, xmm4
    ifidn <Item>, <R>
      mulps xmm3, xmm0
    else
      mulps xmm3, xmm1
    endif
    subps xmm2, xmm3
  endm
  for Item, <X, Y, Z>                                   ;;To the system of the world
    movaps xmm3, xmm0
    mulps xmm3, OWORD ptr [xbx].LIGHTCTX.r4CamR&Item
    movaps xmm4, xmm1
    mulps xmm4, OWORD ptr [xbx].LIGHTCTX.r4CamU&Item
    addps xmm3, xmm4
    movaps xmm4, xmm2
    mulps xmm4, OWORD ptr [xbx].LIGHTCTX.r4CamF&Item
    addps xmm3, xmm4
    ifidn <Item>, <X>
      movaps xmm5, xmm3
    elseifidn <Item>, <Y>
      movaps xmm6, xmm3
    endif
  endm
  maxps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Tiny
  divps xmm5, xmm6
  divps xmm3, xmm6
  movaps xmm4, OWORD ptr LtSlopeMax
  movaps xmm6, OWORD ptr [xbx].LIGHTCTX.r4Zero
  subps xmm6, xmm4
  for Item, <xmm5, xmm3>
    minps Item, xmm4
    maxps Item, xmm6
    andps Item, xmm7
  endm
  orps xmm5, OWORD ptr [xbx].LIGHTCTX.r4NX              ;;0.0 for the floor until now
  orps xmm3, OWORD ptr [xbx].LIGHTCTX.r4NZ
  movaps OWORD ptr [xbx].LIGHTCTX.r4NX, xmm5
  movaps OWORD ptr [xbx].LIGHTCTX.r4NZ, xmm3
Done:
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MirrorRow
; Purpose:    Draw water, lava and the reflections of the floor in a row of the picture. All other pixels
;             of the picture are finished.
; Arguments:  Arg1: -> LIGHTCTX. The directions of the first pixels are set.
;             Arg2: -> First pixel.
; Return:     Nothing.
; Note:       Changes all xmm.

MirrorRow proc uses xbx xdi xsi, pCtx:POINTER, pFirst:POINTER
  mov xbx, pCtx
  mov xdi, pFirst
  align 16
@@Next:
  movdqa xmm2, OWORD ptr [xdi]
  psrld xmm2, 24
  movdqa xmm3, xmm2
  pcmpgtd xmm3, OWORD ptr LtMatWater
  movdqa OWORD ptr [xbx].LIGHTCTX.dWet, xmm3
  pcmpgtd xmm2, OWORD ptr LtMatGround
  pandn xmm3, xmm2
  movdqa OWORD ptr [xbx].LIGHTCTX.dGloss, xmm3
  .if [xbx].LIGHTCTX.dKeep == KEEP_STORE
    mov xax, [xbx].LIGHTCTX.pKeepNow
    movdqa OWORD ptr [xax + 16], xmm3
  .endif
  movmskps eax, xmm2
  test eax, eax
  jz @@Done
  movdqa xmm2, OWORD ptr [xdi]
  psrld xmm2, 24
  cvtdq2ps xmm2, xmm2
  subps xmm2, OWORD ptr LtGlossLow
  mulps xmm2, OWORD ptr LtGlossRange
  maxps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Zero
  minps xmm2, OWORD ptr [xbx].LIGHTCTX.r4One
  movaps OWORD ptr [xbx].LIGHTCTX.r4Weight, xmm2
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
  PixelPlace
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  movmskps eax, xmm0
  test eax, eax
  jz @@NoWater
  cmp [xbx].LIGHTCTX.dLava, FALSE
  jne @@Lava
  CloudLight dWet
@@NoWater:

  ;---- Water: slope of the waves from 2 sizes ----
  xorps xmm6, xmm6
  xorps xmm7, xmm7
  movaps OWORD ptr [xbx].LIGHTCTX.r4NX, xmm6
  movaps OWORD ptr [xbx].LIGHTCTX.r4NZ, xmm7
  cmp [xbx].LIGHTCTX.dRoom, FALSE
  jne @@Level                                           ;The floor of a room is flat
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
  andps xmm6, OWORD ptr [xbx].LIGHTCTX.dWet             ;The floor is flat
  andps xmm7, OWORD ptr [xbx].LIGHTCTX.dWet
  movaps OWORD ptr [xbx].LIGHTCTX.r4NX, xmm6
  movaps OWORD ptr [xbx].LIGHTCTX.r4NZ, xmm7
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss
  movmskps eax, xmm0
  .if eax != 0 && [xbx].LIGHTCTX.dGlossSky != FALSE
    FloorSlope
    movaps xmm6, OWORD ptr [xbx].LIGHTCTX.r4NX
    movaps xmm7, OWORD ptr [xbx].LIGHTCTX.r4NZ
  .endif
@@Level:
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
  movaps xmm2, xmm1
  mulps xmm1, OWORD ptr LtMirror
  addps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Fres0
  mulps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Gloss1
  addps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Gloss0
  movaps xmm3, OWORD ptr [xbx].LIGHTCTX.r4Dist          ;Far away a pixel shows many windows: calmer
  mulps xmm3, OWORD ptr LtGlossFar
  addps xmm3, OWORD ptr [xbx].LIGHTCTX.r4One
  divps xmm2, xmm3
  mulps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Weight
  movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  andps xmm1, xmm0
  andnps xmm0, xmm2
  orps xmm1, xmm0
  .if [xbx].LIGHTCTX.dRoom != FALSE                     ;Weak reflections are not worth their time
    subps xmm1, OWORD ptr LtRoomWeak
    maxps xmm1, OWORD ptr [xbx].LIGHTCTX.r4Zero
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
    cmpltps xmm0, xmm1
    andps xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss
    movmskps ecx, xmm0
    .if ecx == 0
      .if [xbx].LIGHTCTX.dKeep == KEEP_STORE            ;Nothing is stored for the next row
        mov xax, [xbx].LIGHTCTX.pKeepNow
        movdqa OWORD ptr [xax + 16], xmm0
      .endif
      jmp @@Mark
    .endif
  .endif
  movaps OWORD ptr [xbx].LIGHTCTX.r4Fade, xmm1
  ;Flat floor in an odd row: the reflections of the row above are good enough and save half of the time
  .if [xbx].LIGHTCTX.dKeep == KEEP_USE
    mov xax, [xbx].LIGHTCTX.pKeepNow
    movdqa xmm0, OWORD ptr [xax + 16]
    pandn xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss         ;Floor here, but not above
    por xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
    movmskps ecx, xmm0
    .if ecx == 0
      movdqa xmm0, OWORD ptr [xax]
      movdqa OWORD ptr [xbx].LIGHTCTX.dPix, xmm0
      pxor xmm0, xmm0
      movdqa OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0       ;No sun in waves
      jmp @@Mix
    .endif
  .endif
  FollowRay
  ;At the shore the first step can be too long: use the pixel above, if it is not water
  mov eax, [xbx].LIGHTCTX.dRowBytes
  mov xcx, xdi
  sub xcx, xax
  mov xax, [xbx].LIGHTCTX.pLight
  .if xcx >= [xax].$Obj(SceneLight).pPixels
    movdqu xmm0, OWORD ptr [xcx]
    movdqa xmm1, xmm0
    psrad xmm1, 31                                      ;Water
    por xmm1, OWORD ptr [xbx].LIGHTCTX.dHit             ;Nothing to do
    movdqa xmm2, xmm1
    pand xmm2, OWORD ptr [xbx].LIGHTCTX.dColor
    movdqa xmm3, xmm1
    pandn xmm3, xmm0
    por xmm2, xmm3
    movdqa OWORD ptr [xbx].LIGHTCTX.dColor, xmm2
    pcmpeqd xmm3, xmm3
    pxor xmm1, xmm3
    por xmm1, OWORD ptr [xbx].LIGHTCTX.dHit
    movdqa OWORD ptr [xbx].LIGHTCTX.dHit, xmm1
  .endif
  .if [xbx].LIGHTCTX.dRoom != FALSE                     ;Where the ray does not meet anything: no reflection
    movdqa xmm5, OWORD ptr [xdi]
    pxor xmm0, xmm0
    movdqa OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
    jmp @@Sky
  .endif
  ;Reflected sky, where the ray does not meet anything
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
  cmp [xbx].LIGHTCTX.dGlossSky, FALSE
  jne @@Sky
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss          ;In a room: no reflection
  movdqa xmm1, OWORD ptr [xdi]
  pand xmm1, xmm0
  pandn xmm0, xmm5
  por xmm0, xmm1
  movdqa xmm5, xmm0
@@Sky:
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dHit
  movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.dColor
  pand xmm1, xmm0
  pandn xmm0, xmm5
  por xmm0, xmm1
  movdqa OWORD ptr [xbx].LIGHTCTX.dPix, xmm0
  .if [xbx].LIGHTCTX.dKeep == KEEP_STORE
    mov xax, [xbx].LIGHTCTX.pKeepNow
    movdqa OWORD ptr [xax], xmm0
  .endif
  cmp [xbx].LIGHTCTX.dRoom, FALSE
  jne @@Mix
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
  movaps xmm1, OWORD ptr [xbx].LIGHTCTX.dHit            ;Not behind a mountain
  andnps xmm1, xmm0
  andps xmm1, OWORD ptr [xbx].LIGHTCTX.dWet
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm1
@@Mix:
  ;Color = water*(1 - f) + sky*f + sun
  pxor xmm6, xmm6
  for Item, <R, G, B>
    movdqa xmm1, OWORD ptr [xbx].LIGHTCTX.dPix
    movdqa xmm3, OWORD ptr [xdi]                        ;;Color of the floor
    ifidn <Item>, <B>
      pslld xmm1, 24
      pslld xmm3, 24
    elseifidn <Item>, <G>
      pslld xmm1, 16
      pslld xmm3, 16
    else
      pslld xmm1, 8
      pslld xmm3, 8
    endif
    psrld xmm1, 24
    psrld xmm3, 24
    cvtdq2ps xmm1, xmm1
    cvtdq2ps xmm3, xmm3
    movaps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Deep&Item
    mulps xmm2, OWORD ptr [xbx].LIGHTCTX.r4Tmp
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
    andps xmm2, xmm0
    andnps xmm0, xmm3
    orps xmm2, xmm0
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
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss          ;Its color contains the haze already
  movdqa xmm1, xmm0
  pand xmm1, xmm5
  pandn xmm0, OWORD ptr [xdi]
  por xmm0, xmm1
  movdqa OWORD ptr [xdi], xmm0
  cmp [xbx].LIGHTCTX.dRoom, FALSE
  jne @@Mark
@@Haze:
  MixHaze dWet
@@Mark:
  ;The upper byte shows the other rays that this pixel is no goal
  movdqa xmm0, OWORD ptr [xbx].LIGHTCTX.dWet
  por xmm0, OWORD ptr [xbx].LIGHTCTX.dGloss
  pslld xmm0, 31
  por xmm0, OWORD ptr [xdi]
  movdqa OWORD ptr [xdi], xmm0

@@Done:
  add xdi, 16                                           ;4 pixels
  add [xbx].LIGHTCTX.pKeepNow, 32
  for Item, <X, Y, Z>
    movaps xmm0, OWORD ptr [xbx].LIGHTCTX.r4D&Item
    addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Step&Item
    movaps OWORD ptr [xbx].LIGHTCTX.r4D&Item, xmm0
  endm
  dec [xbx].LIGHTCTX.dGroups
  jnz @@Next
  ret

  ;---- Lava: plates of 2 sizes, bright between them ----
@@Lava:
  Structure pCrust, Lava1, r4PX, r4PZ
  mulps xmm0, OWORD ptr LtLavaWide
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
  Structure pCrust, Lava2, r4PX, r4PZ
  mulps xmm0, OWORD ptr LtLavaFine
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Sum
  movaps OWORD ptr [xbx].LIGHTCTX.r4Sum, xmm0
  Structure pSpot, Lava3, r4PX, r4PZ                    ;Hot and cold places
  movaps xmm1, xmm0
  mulps xmm1, OWORD ptr LtLavaHot
  movaps xmm0, OWORD ptr LtLavaTop
  subps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Sum
  addps xmm0, xmm1
  maxps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Zero
  mulps xmm0, OWORD ptr LtLavaGain
  minps xmm0, OWORD ptr [xbx].LIGHTCTX.r4One            ;Heat, 0..1
  movaps xmm1, xmm0
  mulps xmm1, xmm1
  movaps xmm2, xmm1
  mulps xmm2, xmm2
  mulps xmm0, OWORD ptr LtLavaR
  mulps xmm1, OWORD ptr LtLavaG
  mulps xmm2, OWORD ptr LtLavaB
  addps xmm0, OWORD ptr LtLavaDark
  addps xmm1, OWORD ptr LtLavaDark
  addps xmm2, OWORD ptr LtLavaDark
  cvtps2dq xmm0, xmm0
  cvtps2dq xmm1, xmm1
  cvtps2dq xmm5, xmm2
  pslld xmm0, 16
  pslld xmm1, 8
  por xmm5, xmm0
  por xmm5, xmm1
  jmp @@Haze
MirrorRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LightTree
; Purpose:    Draw the part of a tree that lies in a band.
; Arguments:  Arg1: -> TREESPRITE.
;             Arg2: -> LIGHTCTX.
;             Arg3: -> SceneLight.
;             Arg4: First row of the band.
;             Arg5: First row below the band.
;             Arg6: FALSE = solid part of the tree, it covers the trees behind it. TRUE = soft border.
; Return:     Nothing.
; Note:       Changes all xmm.

TreeSpan macro Start:req, Step:req                      ;;Limit r4From and r4To: Low <= Start + Step*x <= High
  local Flat, Ready
  movss xmm2, Step
  movss xmm3, xmm2
  andps xmm3, OWORD ptr Sl16Abs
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
  addss xmm0, r4SlHalf
  subss xmm0, [xbx].TREESPRITE.r4Y
  movss r4Dy, xmm0
  movss xmm1, r4SlHalf
  subss xmm1, [xbx].TREESPRITE.r4X
  movss r4Dx, xmm1                                      ;From the middle of the tree to the middle of pixel 0
  for Item, <U, V>
    movss xmm2, [xbx].TREESPRITE.r4&Item&X
    mulss xmm2, r4Dx
    movss xmm3, [xbx].TREESPRITE.r4&Item&Y
    mulss xmm3, r4Dy
    addss xmm2, xmm3
    movss xmm3, [xbx].TREESPRITE.r4Cell
    mulss xmm3, r4SlHalf
    addss xmm2, xmm3
    movss r4&Item, xmm2
  endm
  ;Columns
  m2z r4From
  mov xsi, pLight
  mov eax, [xsi].$Obj(SceneLight).dSizeX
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
    subss xmm1, r4SlHalf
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
  mov eax, [xsi].$Obj(SceneLight).dRowPixels
  imul eax, sdFrom
  add eax, sdX
  mov xdi, [xsi].$Obj(SceneLight).pPixels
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
; Arguments:  Arg1: -> SceneLight.
;             Arg2: Bytes from the pixels to the depth values.
;             Arg3: First row.
;             Arg4: First row below.
; Return:     Nothing.
; Note:       1/z is linear in the picture for a flat surface. So the second difference is 0 there and
;             large at an edge. Near bodies are checked everywhere, their colors change too.

SmoothRows proc uses xbx xdi xsi, pLight:POINTER, xDelta:XWORD, sdFrom:SDWORD, sdTo:SDWORD
  local xRow:XWORD, pCount:POINTER, pList:POINTER, dCol:DWORD, dMask:DWORD, dUpper:DWORD, dLower:DWORD, dBit:DWORD, dLeft:DWORD, dRight:DWORD

  mov xbx, pLight
  mov eax, [xbx].$Obj(SceneLight).dRowPixels
  shl eax, 2                                            ;4 = bytes of a pixel
  mov xRow, xax
  mov eax, sdFrom                                       ;The list of the band: DWORD count, then offset and color
  imul eax, DWORD ptr xRow
  add xax, xax
  add xax, [xbx].$Obj(SceneLight).pSmooth
  mov pCount, xax
  mov DWORD ptr [xax], 0
  add xax, 8
  mov pList, xax
  .while TRUE
    mov eax, sdFrom
    .break .if SDWORD ptr eax >= sdTo
    mov dUpper, eax
    mov ecx, [xbx].$Obj(SceneLight).dSizeY
    dec ecx
    sub ecx, eax
    mov dLower, ecx
    mov ecx, DWORD ptr xRow
    imul eax, ecx
    mov xsi, [xbx].$Obj(SceneLight).pPixels
    add xsi, xax
    .if dUpper != 0 && dLower != 0
      mov dCol, 4                                       ;The first and the last 4 pixels stay
      add xsi, 16                                       ;4 pixels
      .while TRUE
        mov eax, dCol
        add eax, 5
        .break .if eax > [xbx].$Obj(SceneLight).dSizeX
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
        andps xmm1, OWORD ptr Sl16Abs
        andps xmm3, OWORD ptr Sl16Abs
        addps xmm1, xmm3
        movaps xmm2, xmm0
        mulps xmm2, OWORD ptr LtEdge
        addps xmm2, OWORD ptr LtEdgeMin
        cmpltps xmm2, xmm1
        movaps xmm3, OWORD ptr LtNear
        .if [xbx].$Obj(SceneLight).Look.pSkyName == NULL
          movaps xmm3, OWORD ptr LtNearRoom
        .endif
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
              mov eax, [xbx].$Obj(SceneLight).dSizeX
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
                sub xdi, [xbx].$Obj(SceneLight).pPixels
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
; Arguments:  Arg1: -> SceneLight.
;             Arg2: First row.
;             Arg3: First row below.
; Return:     Nothing.
; Note:       Changes xmm0-xmm3 and xmm7.

EnlargeRows proc uses xbx xdi xsi, pLight:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local pRow:POINTER, dRowBytes:DWORD, dGroups:DWORD

  mov xbx, pLight
  mov eax, [xbx].$Obj(SceneLight).dRowPixels
  shl eax, 2                                            ;4 = bytes of a pixel
  mov dRowBytes, eax
  mov ecx, sdFrom                                       ;Each band has its own work memory for a row
  shr ecx, 4                                            ;LIGHT_BAND = 16
  add eax, 16
  imul eax, ecx
  add xax, [xbx].$Obj(SceneLight).pSmooth
  mov pRow, xax
  pxor xmm7, xmm7
  .while TRUE
    mov eax, sdFrom
    .break .if SDWORD ptr eax >= sdTo
    ;Mix two rows. Middle of the row: (y + 0.5)*step - 0.5
    imul eax, [xbx].$Obj(SceneLight).dStepY
    mov ecx, [xbx].$Obj(SceneLight).dStepY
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
    mov edx, [xbx].$Obj(SceneLight).dSizeY
    dec edx
    mov eax, dRowBytes
    .if ecx >= edx
      mov ecx, edx
      xor eax, eax                                      ;Nothing below the last row
    .endif
    imul ecx, dRowBytes
    mov xsi, [xbx].$Obj(SceneLight).pPixels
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
    imul eax, [xbx].$Obj(SceneLight).dGoalRow
    mov xdi, [xbx].$Obj(SceneLight).pGoal
    lea xdi, [xdi + 4*xax]
    mov eax, [xbx].$Obj(SceneLight).dGoalRow
    shr eax, 1                                          ;2 pixels
    mov dGroups, eax
    mov xdx, [xbx].$Obj(SceneLight).pColumns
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
  mov xcx, [xsi].$Obj(SceneLight).pSorted
  mov eax, [xcx + 4*xax]
  shl xax, 7                                            ;;sizeof TREESPRITE = 128
  add xax, [xsi].$Obj(SceneLight).pSprites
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
    lock xadd [xsi].$Obj(SceneLight).dNextBand, eax
    imul eax, eax, LIGHT_BAND
    .break .if eax >= [xsi].$Obj(SceneLight).dBandRows
    mov sdFrom, eax
    mov sdRow, eax
    add eax, LIGHT_BAND
    .if eax > [xsi].$Obj(SceneLight).dBandRows
      mov eax, [xsi].$Obj(SceneLight).dBandRows
    .endif
    mov sdTo, eax
    .if [xsi].$Obj(SceneLight).dStage != STAGE_LIGHT && [xsi].$Obj(SceneLight).dStage != STAGE_MIRROR
      .if [xsi].$Obj(SceneLight).dStage == STAGE_EDGES
        invoke SmoothRows, xsi, [xbx].LIGHTCTX.xDelta, sdFrom, sdTo
      .elseif [xsi].$Obj(SceneLight).dStage == STAGE_ENLARGE
        invoke EnlargeRows, xsi, sdFrom, sdTo
      .elseif [xsi].$Obj(SceneLight).dStage == STAGE_ROWS
        mov xax, [xsi].$Obj(SceneLight).pRowsProc
        invoke LIGHTROWSPROC ptr xax, [xsi].$Obj(SceneLight).pRowsWork, sdFrom, sdTo
      .else
        mov eax, [xsi].$Obj(SceneLight).dRowPixels
        shl eax, 3                                      ;8 = bytes of an item
        imul eax, sdFrom
        add xax, [xsi].$Obj(SceneLight).pSmooth
        mov ecx, [xax]
        mov xdi, [xsi].$Obj(SceneLight).pPixels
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
        m2m dIdx, [xsi].$Obj(SceneLight).dSprites, eax
        .while dIdx != 0
          dec dIdx
          BandTree FALSE
        .endw
        mov dIdx, 0
        .while TRUE
          mov eax, dIdx
          .break .if eax >= [xsi].$Obj(SceneLight).dSprites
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
      mov ecx, [xsi].$Obj(SceneLight).dRowPixels
      imul eax, ecx
      shr ecx, 2
      mov [xbx].LIGHTCTX.dGroups, ecx
      mov xdi, [xsi].$Obj(SceneLight).pPixels
      lea xdi, [xdi + 4*xax]
      m2m [xbx].LIGHTCTX.dRow, sdRow, eax
      .if [xsi].$Obj(SceneLight).dStage == STAGE_LIGHT
        .if [xbx].LIGHTCTX.dRoom != FALSE
          invoke RoomRow, xbx, xdi
        .else
          invoke LightRow, xbx, xdi
        .endif
      .else
        m2m [xbx].LIGHTCTX.pKeepNow, [xbx].LIGHTCTX.pKeep, xax
        mov eax, sdRow                                  ;Each band starts with an even row
        and eax, 1
        inc eax                                         ;KEEP_STORE or KEEP_USE
        .if [xsi].$Obj(SceneLight).dRowPixels > KEEP_PIXELS
          xor eax, eax                                  ;KEEP_NONE
        .endif
        mov [xbx].LIGHTCTX.dKeep, eax
        invoke MirrorRow, xbx, xdi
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
    invoke WaitForSingleObject, [xbx].$Obj(SceneLight).hStart, INFINITE
    .break .if eax != WAIT_OBJECT_0 || [xbx].$Obj(SceneLight).dStop != FALSE
    invoke LightBands, xsi
    lock dec [xbx].$Obj(SceneLight).dBusy
    .if ZERO?
      invoke SetEvent, [xbx].$Obj(SceneLight).hReady
    .endif
  .endw
  xor eax, eax
  ret
LightThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HazeOf
; Purpose:    Part of the haze at a distance, the same formula as HazePart.
; Arguments:  Arg1: -> SceneLight.
;             Arg2: Distance [m].
; Return:     xmm0 = 0..1.

HazeOf proc pLight:POINTER, r4Far:REAL4
  ?mov ecx, pLight
  movss xmm0, r4Far
  movss xmm1, xmm0
  mulss xmm1, [xcx].$Obj(SceneLight).Look.r4HazeCube
  movss xmm2, xmm1
  mulss xmm1, xmm1
  mulss xmm1, xmm2
  mulss xmm0, [xcx].$Obj(SceneLight).Look.r4HazeLine
  addss xmm0, xmm1
  mulss xmm0, $CReal4(0.125)
  movss xmm1, r4SlOne
  subss xmm1, xmm0
  xorps xmm2, xmm2
  maxss xmm1, xmm2
  mulss xmm1, xmm1
  mulss xmm1, xmm1
  mulss xmm1, xmm1
  movss xmm0, r4SlOne
  subss xmm0, xmm1
  ret
HazeOf endp

; ==================================================================================================
;    SceneLight implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.AddTrees
; Purpose:    Add trees to the picture. Prepare must be called before.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SCENETREE array.
;             Arg3: Number of trees.
; Return:     Nothing.

Method SceneLight.AddTrees, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pTrees:POINTER, dCount:DWORD
  local Diff:D3Vector, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4Radius:REAL4, r4Reach:REAL4, r4Focal:REAL4, r4Far:REAL4, dRow:DWORD, dLevel:DWORD
  local r4SinE:REAL4, r4CosE:REAL4, r4ToX:REAL4, r4ToZ:REAL4, r4Toward:REAL4, r4Level:REAL4, r4Haze:REAL4, r4Light:REAL4, dHazeColor:DWORD, r4Scale:REAL4, r4Row:REAL4

  SetObject xsi
  mov xdi, pCam
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, r4SlHalf
  divss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Focal, xmm0
  mov xbx, pTrees
  .while dCount != 0
    .break .if [xsi].dSprites >= SPRITE_MAX
    SlSub Diff, [xbx].SCENETREE.Pos, [xdi].$Obj(D3RasterCamera).Displacement
    movss xmm0, Diff.r4Y                                ;Middle of the picture
    addss xmm0, [xbx].SCENETREE.r4Size
    movss Diff.r4Y, xmm0
    SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    movss r4Z, xmm0
    comiss xmm0, $CReal4(3.0)                           ;[m]
    jbe @@NextTree
    movss xmm1, r4Focal
    divss xmm1, xmm0
    movss r4Scale, xmm1                                 ;Pixels per meter
    mulss xmm1, [xbx].SCENETREE.r4Size
    mulss xmm1, $CReal4(1.031)                          ;1/0.97, see Scene_Pictures.c
    movss r4Radius, xmm1
    mulss xmm1, $CReal4(1.42)                           ;Diagonal
    movss r4Reach, xmm1
    SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
    mulss xmm0, r4Scale
    cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
    movss xmm2, xmm1
    mulss xmm1, r4SlHalf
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
    SlDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
    mulss xmm0, r4Scale
    cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeY
    movss xmm2, xmm1
    mulss xmm1, r4SlHalf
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
    SlDot Diff, Diff
    sqrtss xmm0, xmm0
    movss r4Far, xmm0
    movss xmm1, $CReal4(1270.0)
    subss xmm1, xmm0
    mulss xmm1, $CReal4(1.16)                           ;256/220 m
    minss xmm1, r4LtFull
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
    movss xmm0, [xbx].SCENETREE.r4Size
    mulss xmm0, r4SlHalf
    movss xmm1, r4Z
    subss xmm1, xmm0
    maxss xmm1, r4SlOne
    movss xmm0, r4SlOne
    divss xmm0, xmm1
    movss [xdi].TREESPRITE.r4Inv, xmm0

    ;Picture by the angle of the view
    movss xmm0, Diff.r4Y
    xorps xmm0, OWORD ptr Sl16Sign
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
      mulss xmm1, r4SlHalf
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
    imul edx, [xbx].SCENETREE.dShape
    add eax, edx
    shl eax, 2
    add xax, [xsi + sizeof(POINTER)*xcx].$Obj(SceneLight).pMips
    mov [xdi].TREESPRITE.pTexels, xax
    ;Texels per pixel
    movss xmm3, r4Level
    mulss xmm3, r4SlHalf
    divss xmm3, r4Radius
    movss xmm0, [xsi].SpriteY
    mulss xmm0, xmm3
    movss xmm1, [xsi].SpriteX
    mulss xmm1, xmm3
    movss [xdi].TREESPRITE.r4UY, xmm1
    movaps xmm2, xmm0
    xorps xmm2, OWORD ptr Sl16Sign
    movss [xdi].TREESPRITE.r4UX, xmm2
    movss [xdi].TREESPRITE.r4VY, xmm2
    xorps xmm1, OWORD ptr Sl16Sign
    movss [xdi].TREESPRITE.r4VX, xmm1

    ;Direction of the sun in this picture: to the right, up and toward the camera
    movss xmm0, Diff.r4X
    mulss xmm0, xmm0
    movss xmm1, Diff.r4Z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    addss xmm0, r4SlTiny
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
    mulss xmm1, [xsi].Look.Sun.r4X                 ;Right = z, -x
    movss xmm0, r4ToX
    mulss xmm0, [xsi].Look.Sun.r4Z
    subss xmm1, xmm0
    mulss xmm1, $CReal4(420.0)                          ;Strength 197 of 256: 197*256/120, see Scene_Pictures.c
    cvtss2si eax, xmm1
    mov [xdi].TREESPRITE.wLit[0], ax
    movss xmm0, r4ToX
    mulss xmm0, [xsi].Look.Sun.r4X
    movss xmm1, r4ToZ
    mulss xmm1, [xsi].Look.Sun.r4Z
    addss xmm0, xmm1
    xorps xmm0, OWORD ptr Sl16Sign
    movss r4Toward, xmm0                                ;Horizontal part toward the camera
    movss xmm1, r4CosE
    mulss xmm1, [xsi].Look.Sun.r4Y
    mulss xmm0, r4SinE
    subss xmm1, xmm0
    mulss xmm1, $CReal4(420.0)
    cvtss2si eax, xmm1
    mov [xdi].TREESPRITE.wLit[2], ax
    m2z DWORD ptr [xdi].TREESPRITE.wLit[4]
    movss xmm0, r4Toward
    mulss xmm0, r4CosE
    movss xmm1, r4SinE
    mulss xmm1, [xsi].Look.Sun.r4Y
    addss xmm0, xmm1
    mulss xmm0, $CReal4(95.0)                           ;Mean part of the normal vectors toward the camera: about 0.5
    addss xmm0, $CReal4(120.0)                          ;Light of the sky
    cvtss2si eax, xmm0
    mov [xdi].TREESPRITE.sdBase, eax

    ;Color: shadow of the clouds and haze
    mov xcx, pCam
    movss xmm0, [xbx].SCENETREE.Pos.r4X
    mulss xmm0, r4LtCloud
    mulss xmm0, $CReal4(512.0)                          ;DETAIL_SIZE
    SlFloor
    mov edx, eax
    and edx, DETAIL_SIZE - 1
    movss xmm0, [xbx].SCENETREE.Pos.r4Z
    mulss xmm0, r4LtCloud
    mulss xmm0, $CReal4(512.0)
    SlFloor
    and eax, DETAIL_SIZE - 1
    imul eax, eax, DETAIL_ROW
    add eax, edx
    mov xcx, [xsi].pDetail
    movzx eax, BYTE ptr [xcx + xax + DETAIL_ROW*DETAIL_ROW]  ;Second table
    cvtsi2ss xmm0, eax
    mulss xmm0, [xsi].Look.r4CloudAmp
    mulss xmm0, $CReal4(0.0039216)                      ;1/255
    movss xmm1, r4SlOne
    subss xmm1, xmm0
    movss r4Light, xmm1
    invoke HazeOf, xsi, r4Far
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
    movss xmm3, r4SlOne
    subss xmm3, r4Haze
    mulss xmm3, r4Light
    mulss xmm3, $CReal4(16.0)                           ;See TreeColor
    for Item, <Blue, Green, Red>
      ItemPos = (@InStr(1, <Blue Green Red>, <Item>) + 1)/6
      movss xmm0, [xbx].SCENETREE.Tint.r4&Item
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
    add xbx, sizeof SCENETREE
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method SceneLight.Done, uses xbx xdi xsi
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
      mov xdi, [xsi + sizeof(HANDLE)*xbx].$Obj(SceneLight).hThreads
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
  for Item, <pSky, pSkyTable, pSmall, pDetail, pWaves, pShadow, pTreePics, pSprites, pCtx, pKeep, pSorted, pSmooth, pColumns>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.Draw
; Purpose:    Complete the picture after D3RasterCamera.EndScene.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time for the waves [s].
; Return:     Nothing.

Splat macro Name:req, Source:req                        ;;4 times the same value
  movss xmm0, Source
  shufps xmm0, xmm0, 0
  movaps OWORD ptr [xbx].LIGHTCTX.Name, xmm0
endm

RepeatPlace macro Prefix:req, Rate:req                  ;;Place of the camera in a repeated picture
  Splat r4&Prefix&K, Rate
  for Pair, <X, Z>
    fld [xdi].$Obj(D3RasterCamera).Displacement.r4&Pair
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

PixLimit macro Name:req, Rate:req
  movss xmm0, r4Pixel
  mulss xmm0, [xsi].Look.r4&Rate
  mulss xmm0, r4LtPerPixel
  movss r4Value, xmm0
  Splat r4&Name&Pix, r4Value
endm

RepeatWall macro Prefix:req, Rate:req, Along:req       ;;The same for a wall along x or z
  Splat r4&Prefix&K, Rate
  for Pair, <Along, Y>
    fld [xdi].$Obj(D3RasterCamera).Displacement.r4&Pair
    fmul Rate
    ifidn <Pair>, <Y>
      fchs                                              ;;Rows go down
    endif
    fld st(0)
    frndint
    fsubp st(1), st(0)
    fstp r4Value
    ifidn <Pair>, <Y>
      Splat r4&Prefix&V, r4Value
    else
      Splat r4&Prefix&U, r4Value
    endif
  endm
endm

Method SceneLight.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Clock:REAL4
  local r4Focal:REAL4, r4Value:REAL4, r4Pixel:REAL4, Corner:D3Vector, dLeft:DWORD

  SetObject xsi
  mov xdi, pCam
  .if [xdi].$Obj(D3RasterCamera).pPixels == NULL || [xsi].dReady == FALSE
    ExitMethod
  .endif
  .if [xsi].Look.pSkyName != NULL
    .if [xsi].pSky == NULL || [xsi].pWaves == NULL      ;A picture is missing. Rooms do not need them
      ExitMethod
    .endif
  .endif
  m2m [xsi].pPixels, [xdi].$Obj(D3RasterCamera).pPixels, xax
  m2m [xsi].dRowPixels, [xdi].$Obj(D3RasterCamera).dRowPixels, eax
  m2m [xsi].dSizeX, [xdi].$Obj(D3RasterCamera).dSizeX, eax
  m2m [xsi].dSizeY, [xdi].$Obj(D3RasterCamera).dSizeY, eax
  mov xbx, [xsi].pCtx

  ;Directions of the pixels
  cvtsi2ss xmm0, [xsi].dSizeY
  mulss xmm0, r4SlHalf
  movss xmm1, [xdi].$Obj(D3RasterCamera).r4ViewTan
  divss xmm1, xmm0
  movss r4Pixel, xmm1                                   ;Tangent per pixel
  subss xmm0, r4SlHalf
  mulss xmm0, xmm1
  movss Corner.r4Y, xmm0
  cvtsi2ss xmm0, [xsi].dSizeX
  mulss xmm0, r4SlHalf
  subss xmm0, r4SlHalf
  mulss xmm0, xmm1
  xorps xmm0, OWORD ptr Sl16Sign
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
    xorps xmm5, OWORD ptr Sl16Sign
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

  ;Vectors of the camera
  for Item, <X, Y, Z>
    Splat r4CamR&Item, [xdi].$Obj(D3RasterCamera).VectronX.Vt.r4&Item
    Splat r4CamU&Item, [xdi].$Obj(D3RasterCamera).VectronY.Vt.r4&Item
    Splat r4CamF&Item, [xdi].$Obj(D3RasterCamera).VectronZ.Vt.r4&Item
  endm
  movss xmm0, r4SlOne
  divss xmm0, r4Pixel
  movss r4Value, xmm0
  Splat r4Focal, r4Value
  m2m [xbx].LIGHTCTX.r4Pixel, r4Pixel, eax
  for Item, <X, Y>
    mov eax, [xsi].dSize&Item
    dec eax
    cvtsi2ss xmm0, eax
    movss r4Value, xmm0
    Splat r4Last&Item, r4Value
    mulss xmm0, r4SlHalf
    movss r4Value, xmm0
    Splat r4Mid&Item, r4Value
  endm
  mov eax, [xsi].dRowPixels
  mov [xbx].LIGHTCTX.dRowPixels, eax
  shl eax, 2                                            ;4 = bytes of a pixel
  mov [xbx].LIGHTCTX.dRowBytes, eax
  m2m [xbx].LIGHTCTX.pSky, [xsi].pSky, xax
  m2m [xbx].LIGHTCTX.pSmall, [xsi].pSmall, xax
  m2m [xbx].LIGHTCTX.pSkyTable, [xsi].pSkyTable, xax

  RepeatPlace Fine, [xsi].Look.r4Fine
  RepeatPlace Mid, [xsi].Look.r4Mid
  RepeatPlace Spot, [xsi].Look.r4Spot
  RepeatPlace Lava1, r4LtLava1
  RepeatPlace Lava2, r4LtLava2
  RepeatPlace Lava3, r4LtLava3
  RepeatWall Cliff, [xsi].Look.r4Cliff, X
  RepeatWall CliffZ, [xsi].Look.r4Cliff, Z
  RepeatWall Stone, [xsi].Look.r4Stone, X
  RepeatWall StoneZ, [xsi].Look.r4Stone, Z
  RepeatPlace Cloud, r4LtCloud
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
  movss xmm0, r4Clock                                   ;The lava flows
  mulss xmm0, $CReal4(0.011)
  shufps xmm0, xmm0, 0
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Lava1V
  movaps OWORD ptr [xbx].LIGHTCTX.r4Lava1V, xmm0
  movss xmm0, r4Clock
  mulss xmm0, $CReal4(0.027)
  shufps xmm0, xmm0, 0
  addps xmm0, OWORD ptr [xbx].LIGHTCTX.r4Lava2V
  movaps OWORD ptr [xbx].LIGHTCTX.r4Lava2V, xmm0
  ;Structures disappear at this size of a pixel
  for Pair, <<Fine, Fine>, <Mid, Mid>, <Cliff, Cliff>, <CliffZ, Cliff>, <Stone, Stone>, <StoneZ, Stone>>
    PixLimit Pair
  endm
  ;Shadow of the plane
  m2m [xbx].LIGHTCTX.pShadow, [xsi].pShadow, xax
  m2m [xbx].LIGHTCTX.r4Shadow, [xsi].r4Shadow, eax
  movss xmm2, $CReal4(64.0)                             ;SHADOW_SIZE/2
  divss xmm2, [xsi].r4ShadowK                           ;Half of the size [m]
  movss xmm0, [xsi].ShadowPos.r4X
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
  subss xmm0, xmm2
  movss r4Value, xmm0
  Splat r4ShadowU, r4Value
  movss xmm0, [xsi].ShadowPos.r4Z
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
  subss xmm0, xmm2
  movss r4Value, xmm0
  Splat r4ShadowV, r4Value
  movss xmm0, [xsi].ShadowPos.r4Y
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Y
  movss r4Value, xmm0
  Splat r4ShadowH, r4Value
  Splat r4ShadowK, [xsi].r4ShadowK
  Splat r4ShadowEnd, $CReal4(126.0)                     ;SHADOW_SIZE - 2
  mov xax, [xdi].$Obj(D3RasterCamera).pDepth
  sub xax, [xdi].$Obj(D3RasterCamera).pPixels
  mov [xbx].LIGHTCTX.xDelta, xax

  ;Each thread has its own values
  m2m [xbx].LIGHTCTX.pKeep, [xsi].pKeep, xax
  mov dLeft, 1
  mov xdi, xbx
  .while TRUE
    mov eax, dLeft
    .break .if eax >= [xsi].dThreads
    add xdi, CTX_BYTES
    invoke MemClone, xdi, xbx, sizeof LIGHTCTX
    mov eax, dLeft
    imul eax, eax, KEEP_BYTES
    add [xdi].LIGHTCTX.pKeep, xax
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

  m2m [xsi].dBandRows, [xsi].dSizeY, eax
  mov [xsi].bMirror, FALSE
  OCall xsi.RunStage, STAGE_LIGHT
  .if [xsi].bMirror != FALSE
    OCall xsi.RunStage, STAGE_MIRROR
  .endif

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
; Method:     SceneLight.Enlarge
; Purpose:    Store the picture of a camera in the larger picture of another camera. Draw must be called
;             before for the first one.
; Arguments:  Arg1: -> D3RasterCamera, source.
;             Arg2: -> D3RasterCamera, goal.
; Return:     Nothing.

Method SceneLight.Enlarge, uses xbx xdi xsi, pSource:$ObjPtr(D3RasterCamera), pCam:$ObjPtr(D3RasterCamera)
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
; Method:     SceneLight.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing. dReady = FALSE if it failed.

Method SceneLight.Init, uses xbx xdi xsi, pOwner:POINTER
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
  invoke VirtualAlloc, NULL, LIGHT_THREADS*KEEP_BYTES, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pKeep, xax
  invoke VirtualAlloc, NULL, 2*SHADOW_SIZE*SHADOW_SIZE*4, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;4 = sizeof REAL4
  mov [xsi].pShadow, xax
  .if [xsi].pSprites == NULL || [xsi].pSorted == NULL || [xsi].pCtx == NULL || [xsi].pKeep == NULL || xax == NULL
    ExitMethod
  .endif
  OCall xsi.MakeDetail
  OCall xsi.MakeTreePictures
  .if [xsi].pDetail == NULL                             ;A game without trees has no pictures of them
    ExitMethod
  .endif

  ;Values that do not change
  mov xbx, [xsi].pCtx
  Splat r4One, r4SlOne
  Splat r4Half, r4SlHalf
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
  Splat r4Eighth, $CReal4(0.125)
  Splat r4Texel, $CReal4(65536.0)                       ;DETAIL_SIZE*128
  Splat r4Unit, $CReal4(2.3935599e-7)                   ;1/(255*128*128)
  Splat r4WaveFar, $CReal4(0.0035)
  Splat r4Byte, $CReal4(255.0)
  Splat r4Shade, r4LtFull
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
  mov xax, [xsi].pDetail
  mov [xbx].LIGHTCTX.pFine, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pCloud, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pSpot, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pCliff, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pStone, xax
  add xax, DETAIL_ROW*DETAIL_ROW
  mov [xbx].LIGHTCTX.pCrust, xax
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
; Method:     SceneLight.MakeTable
; Purpose:    Load a repeated picture as 3 tables: blue, green, red.
; Arguments:  Arg1: -> Name of the resource.
;             Arg2: -> 3 x DETAIL_ROW x DETAIL_ROW BYTEs.
; Return:     Nothing.

Method SceneLight.MakeTable, uses xbx xdi xsi, pName:POINTER, pTarget:POINTER
  local pPix:POINTER, dTable:DWORD, dRow:DWORD, dCol:DWORD

  SetObject xsi
  mov xdi, pTarget
  .if $invoke(LoadPixels, pName, DETAIL_SIZE, DETAIL_SIZE) != NULL
    mov pPix, xax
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
    invoke VirtualFree, pPix, 0, MEM_RELEASE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.MakeDetail
; Purpose:    Load the repeated structures: 6 tables from Relief.png and Rock.png, slopes from Waves.png.
; Arguments:  None.
; Return:     Nothing.

Method SceneLight.MakeDetail, uses xbx xdi xsi
  local pPix:POINTER, dCol:DWORD

  SetObject xsi
  invoke VirtualAlloc, NULL, 6*DETAIL_ROW*DETAIL_ROW + 16, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pDetail, xax
  .if xax != NULL
    OCall xsi.MakeTable, $OfsCStr("PIC_RELIEF"), [xsi].pDetail
    mov xbx, [xsi].pDetail
    add xbx, 3*DETAIL_ROW*DETAIL_ROW
    OCall xsi.MakeTable, $OfsCStr("PIC_ROCK"), xbx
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
; Method:     SceneLight.MakeShadow
; Purpose:    Draw the shadow of a shape: its picture in the direction of the sun, at its own
;             height. The pixels below follow the light up to this height. Prepare must be called before.
; Arguments:  Arg1: -> Corners, D3Vector at the beginning of each one.
;             Arg2: Bytes of a corner.
;             Arg3: -> Indices, 3 x WORD per triangle.
;             Arg4: Number of triangles.
;             Arg5: -> D3Vectors: position and the axes of the shape.
;             Arg6: Strength, 0..1.
;             Arg7: Size of the shadow [m], larger than the shape.
; Return:     Nothing.

Method SceneLight.MakeShadow, uses xbx xdi xsi, pVerts:POINTER, dStride:DWORD, pIndices:POINTER, dTris:DWORD, pPose:POINTER, r4Strength:REAL4, r4Meters:REAL4
  local r4XX:REAL4, r4XZ:REAL4, r4YX:REAL4, r4YZ:REAL4, r4ZX:REAL4, r4ZZ:REAL4, r4U[4]:REAL4, r4V[4]:REAL4, sdRow:SDWORD, sdLast:SDWORD, sdCol:SDWORD
  local pObj:POINTER, r4Left:REAL4, r4Right:REAL4, r4Line:REAL4, pRow:POINTER

  SetObject xsi
  mov pObj, xsi
  m2m [xsi].r4Shadow, r4Strength, eax
  mov xdi, pPose
  SlCopy [xsi].ShadowPos, [xdi].D3Vector                 ;Pos is the first element
  movss xmm0, $CReal4(128.0)                            ;SHADOW_SIZE
  divss xmm0, r4Meters
  movss [xsi].r4ShadowK, xmm0
  for Item, <X, Y, Z>                                   ;Directions, elements per meter
    for Part, <X, Z>
      movss xmm0, [xdi + 12 + 12*(@InStr(1, <XYZ>, <Item>) - 1)].D3Vector.r4Y
      mulss xmm0, [xsi].Look.Sun.r4&Part
      divss xmm0, [xsi].Look.Sun.r4Y
      movss xmm1, [xdi + 12 + 12*(@InStr(1, <XYZ>, <Item>) - 1)].D3Vector.r4&Part
      subss xmm1, xmm0
      mulss xmm1, [xsi].r4ShadowK
      movss r4&Item&&Part, xmm1
    endm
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
      addss xmm2, r4SlHalf                              ;Middle of the row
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
; Method:     SceneLight.MakeSky
; Purpose:    Load a sky and make a small, blurred copy.
;             The large picture is stored in blocks of 4 x 4 texels (a cache line) and 32 x 32 texels
;             (a memory page). Neighbors in all directions are near in the memory, which is faster.
; Arguments:  Arg1: -> Name of the resource.
; Return:     Nothing.

Method SceneLight.MakeSky, uses xbx xdi xsi, pName:POINTER
  local pPix:POINTER, dRow:DWORD

  SetObject xsi
  for Item, <pSky, pSkyTable, pSmall>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  mov [xsi].pSky, $invoke(LoadPixels, pName, SKY_SIZE, SKY_SIZE)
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
; Method:     SceneLight.MakeTreePictures
; Purpose:    Load the trees: shape and cover become one picture. Make the smaller sizes.
; Arguments:  None.
; Return:     Nothing.

TREE_PIXELS         equ   TREE_CELL*TREE_COLS*TREE_CELL*TREE_ROWS

Method SceneLight.MakeTreePictures, uses xbx xdi xsi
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
        mov [xsi + sizeof(POINTER)*xbx].$Obj(SceneLight).pMips, xdi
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
; Method:     SceneLight.Prepare
; Purpose:    Begin a picture: no trees and no shadow yet.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method SceneLight.Prepare, uses xdi xsi, pCam:$ObjPtr(D3RasterCamera)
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
  xorps xmm1, OWORD ptr Sl16Sign
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
  sqrtss xmm2, xmm2
  comiss xmm2, $CReal4(0.01)
  .if CARRY?                                            ;Straight down: any direction
    xorps xmm0, xmm0
    movss xmm1, r4SlMinusOne
    movss xmm2, r4SlOne
  .endif
  divss xmm0, xmm2
  divss xmm1, xmm2
  movss [xsi].SpriteX, xmm0
  movss [xsi].SpriteY, xmm1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.RunRows
; Purpose:    Let all threads call a procedure for some rows each and wait until it is done.
; Arguments:  Arg1: -> LIGHTROWSPROC(pWork, sdFrom, sdTo), rows sdFrom..sdTo-1.
;             Arg2: Value for the procedure.
;             Arg3: Number of rows.
; Return:     Nothing.

Method SceneLight.RunRows, uses xsi, pProc:POINTER, pWork:POINTER, dRows:DWORD
  SetObject xsi
  .if [xsi].dReady != FALSE
    m2m [xsi].pRowsProc, pProc, xax
    m2m [xsi].pRowsWork, pWork, xax
    m2m [xsi].dBandRows, dRows, eax
    OCall xsi.RunStage, STAGE_ROWS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.RunStage
; Purpose:    Let all threads do a part of the work and wait until it is done.
; Arguments:  Arg1: STAGE_xxx.
; Return:     Nothing.

Method SceneLight.RunStage, uses xsi, dWork:DWORD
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

; --------------------------------------------------------------------------------------------------
; Method:     SceneLight.SetLook
; Purpose:    Set the description of the place. The sky is loaded if it is another one.
; Arguments:  Arg1: -> SCENELOOK.
; Return:     Nothing.

Method SceneLight.SetLook, uses xbx xdi xsi, pLook:POINTER
  local pOld:POINTER

  SetObject xsi
  .if [xsi].dReady == FALSE
    ExitMethod
  .endif
  m2m pOld, [xsi].Look.pSkyName, xax
  mov xdi, pLook
  invoke MemClone, addr [xsi].Look, xdi, sizeof SCENELOOK
  mov xax, [xdi].SCENELOOK.pSkyName
  .if xax != pOld && xax != NULL
    mov xdi, xax
    OCall xsi.MakeSky, xdi
  .endif
  mov xbx, [xsi].pCtx                                   ;Draw copies it for all threads
  Splat r4SunX, [xsi].Look.Sun.r4X
  Splat r4SunY, [xsi].Look.Sun.r4Y
  Splat r4SunZ, [xsi].Look.Sun.r4Z
  for Item, <Halo, Disc, HazeCube, HazeLine, FineAmp, MidAmp, SpotAmp, CliffAmp, StoneAmp, CloudAmp, WaveAmp, Glint, Gloss0, Gloss1>
    Splat r4&Item, [xsi].Look.r4&Item
  endm
  Splat r4CliffZAmp, [xsi].Look.r4CliffAmp
  Splat r4StoneZAmp, [xsi].Look.r4StoneAmp
  Splat r4DeepB, [xsi].Look.Deep.r4Blue
  Splat r4DeepG, [xsi].Look.Deep.r4Green
  Splat r4DeepR, [xsi].Look.Deep.r4Red
  m2m [xbx].LIGHTCTX.dLava, [xsi].Look.dLava, eax
  m2m [xbx].LIGHTCTX.dGlossSky, [xsi].Look.dGlossSky, eax
  xor eax, eax
  .if [xsi].Look.pSkyName == NULL
    inc eax
  .endif
  mov [xbx].LIGHTCTX.dRoom, eax
  for Item, <X, Z>
    movss xmm0, [xsi].Look.Sun.r4&Item
    divss xmm0, [xsi].Look.Sun.r4Y
    shufps xmm0, xmm0, 0
    movaps OWORD ptr [xbx].LIGHTCTX.r4Slant&Item, xmm0
  endm
MethodEnd
