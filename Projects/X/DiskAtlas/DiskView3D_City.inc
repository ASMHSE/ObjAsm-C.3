; ==================================================================================================
; Title:      DiskView3D_City.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    The city: layout of the districts and buildings, drawing and picking.
; Notes:      - The ground is divided with the "squarified treemap" method: every folder gets a district
;               and every file a place, as square as possible. The ground grows with the square root of
;               the size, otherwise small files would disappear beside large ones.
;             - The height of a building grows with the power 0.42 of the size of the file.
;             - The largest districts are divided first until CITY_BLOCKS are used. Folders that are
;               not divided are one building. Many small files become one low block.
;             - After a new layout everything moves smoothly from the old to the new place.
; ==================================================================================================


DiskCityID          equ   900032                        ;Used only in this application

CITY_BLOCKS         equ   4000                          ;Districts and buildings of a picture
CITY_QUADS          equ   1000                          ;Per call of DrawMesh

KIND_DISTRICT       equ   0                             ;Folder, its content stands on it
KIND_FILE           equ   1
KIND_FOLDER         equ   2                             ;Folder that is not divided
KIND_REST           equ   3                             ;Small files together

TEX_PLAIN           equ   0
TEX_COUNT           equ   1

COLOR_TYPE          equ   0
COLOR_AGE           equ   1

CITYPLACE struc
  r4X0          REAL4     ?
  r4Z0          REAL4     ?
  r4X1          REAL4     ?
  r4Z1          REAL4     ?
  r4Y0          REAL4     ?
  r4Y1          REAL4     ?
CITYPLACE ends

CITYBLOCK struc
  Now_          CITYPLACE {}                            ;Place in this picture
  Goal          CITYPLACE {}                            ;Place after the movement
  dNode         DWORD     ?                             ;Rest: folder that contains the files
  dKind         DWORD     ?
  dLevel        DWORD     ?                             ;Depth below the folder that is shown
  dRest         DWORD     ?                             ;Rest: number of things
  qRest         QWORD     ?                             ;Rest: their size
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
  bLit          DWORD     ?                             ;Found by the search
CITYBLOCK ends

CITYITEM struc                                          ;For sorting
  r4Weight      REAL4     ?
  dIndex        DWORD     ?                             ;-1 = rest
CITYITEM ends

CITYCOLOR struc
  r4Blue        REAL4     ?
  r4Green       REAL4     ?
  r4Red         REAL4     ?
CITYCOLOR ends

CITYCORNER struc                                        ;Corner of a surface
  Pos           D3Vector  {}
  r4U           REAL4     ?
  r4V           REAL4     ?
  r4Light       REAL4     ?
CITYCORNER ends

CITYBATCH struc                                         ;Quads that are collected for a call of DrawMesh
  pCorners      POINTER   ?
  dQuads        DWORD     ?
  dTexture      DWORD     ?
CITYBATCH ends

Object DiskCity, DiskCityID, Primer
  StaticMethod    AddCorners,       $ObjPtr(D3RasterCamera), DWORD, POINTER, POINTER, POINTER, POINTER
  StaticMethod    AddQuad,          $ObjPtr(D3RasterCamera), DWORD, REAL4, REAL4
  StaticMethod    Build,            DWORD, DWORD
  StaticMethod    ColorBlock,       POINTER
  StaticMethod    ColorAll
  StaticMethod    Divide,           DWORD
  RedefineMethod  Done
  StaticMethod    Draw,             $ObjPtr(D3RasterCamera)
  StaticMethod    DrawBox,          $ObjPtr(D3RasterCamera), POINTER, POINTER
  StaticMethod    DrawMark,         $ObjPtr(D3RasterCamera)
  StaticMethod    DrawSky,          $ObjPtr(D3RasterCamera)
  StaticMethod    FindBlock,        DWORD
  StaticMethod    FindPlace,        DWORD
  StaticMethod    GroundAt,         REAL4, REAL4
  StaticMethod    Flush,            $ObjPtr(D3RasterCamera), DWORD
  RedefineMethod  Init,             POINTER, $ObjPtr(DiskTree)
  StaticMethod    Move,             REAL4
  StaticMethod    NewBlock,         DWORD, DWORD, DWORD
  StaticMethod    NodeColor,        DWORD
  StaticMethod    Pick,             $ObjPtr(D3RasterCamera), SDWORD, SDWORD

  DefineVariable  pTree,            $ObjPtr(DiskTree),  NULL
  DefineVariable  pBlocks,          POINTER,      NULL    ;CITY_BLOCKS CITYBLOCKs
  DefineVariable  pOldBlocks,       POINTER,      NULL
  DefineVariable  dBlocks,          DWORD,        0
  DefineVariable  dOldBlocks,       DWORD,        0
  DefineVariable  pItems,           POINTER,      NULL
  DefineVariable  dMaxItems,        DWORD,        0
  DefineVariable  dRoot,            DWORD,        0       ;Folder that is shown
  DefineVariable  r4Width,          REAL4,        1200.0
  DefineVariable  r4Depth,          REAL4,        840.0
  DefineVariable  r4Largest,        REAL4,        1.0     ;Size of the largest file
  DefineVariable  r4Moving,         REAL4,        0.0     ;Rest of the movement [s]
  DefineVariable  bMoved,           DWORD,        FALSE   ;Build has used other coordinates:
  DefineVariable  r4MoveScale,      REAL4,        1.0     ;  new = old*MoveScale + MoveX, Y, Z
  DefineVariable  r4MoveX,          REAL4,        0.0
  DefineVariable  r4MoveY,          REAL4,        0.0
  DefineVariable  r4MoveZ,          REAL4,        0.0
  DefineVariable  dColorMode,       DWORD,        COLOR_TYPE
  DefineVariable  bContrast,        DWORD,        FALSE   ;High contrast: strong colors on black, no sky
  DefineVariable  bSearch,          DWORD,        FALSE   ;Show the results of a search
  DefineVariable  r4Today,          REAL4,        0.0     ;[days]
  DefineVariable  dHover,           DWORD,        -1      ;Block below the mouse
  DefineVariable  dMarked,          DWORD,        -1      ;Node with the mark above it
  DefineVariable  r4Clock,          REAL4,        0.0
  DefineVariable  dDrawn,           DWORD,        0
  DefineVariable  pTextures,        POINTER,      TEX_COUNT dup(NULL)
  DefineVariable  Batches,          CITYBATCH,    TEX_COUNT dup({})
  DefineVariable  pIndices,         POINTER,      NULL
  DefineVariable  Hit,              D3Vector,     {}      ;Result of Pick
  DefineVariable  r4HitWay,         REAL4,        0.0     ;Distance to it
  DefineVariable  Quad,             D3TEXVERTEX,  4 dup({})
ObjectEnd

.const
r4CtMove        REAL4     0.55                          ;Duration of a movement [s]
r4CtBig         REAL4     1.0e9                         ;Larger than everything that is compared with it
r4CtCut         REAL4     1.0                           ;Surfaces are cut there [m]
r4CtDay         REAL4     1.15740741e-12                ;1/(24*60*60*10^7)

;blue, green, red
TypeColors      CITYCOLOR {0.80, 0.78, 0.76}            ;Other
                CITYCOLOR {0.46, 0.80, 0.32}            ;Pictures
                CITYCOLOR {0.34, 0.30, 0.95}            ;Videos
                CITYCOLOR {0.18, 0.62, 1.00}            ;Music
                CITYCOLOR {0.42, 0.92, 1.00}            ;Documents
                CITYCOLOR {1.00, 0.62, 0.30}            ;Programs
                CITYCOLOR {0.96, 0.44, 0.72}            ;Source code
                CITYCOLOR {0.30, 0.46, 0.68}            ;Archives
                CITYCOLOR {0.50, 0.38, 0.30}            ;Folders, only for the legend
AgeColors       CITYCOLOR {0.35, 1.00, 0.55}            ;A week
                CITYCOLOR {0.35, 0.95, 0.95}            ;A month
                CITYCOLOR {0.25, 0.68, 1.00}            ;A year
                CITYCOLOR {0.42, 0.42, 0.78}            ;5 years
                CITYCOLOR {0.44, 0.40, 0.38}            ;Older
AgeDays         REAL4     7.0, 31.0, 365.0, 1826.0      ;A week, a month, a year, 5 years
FolderColor     CITYCOLOR {0.50, 0.38, 0.30}            ;Folders that are not divided
RestColor       CITYCOLOR {0.50, 0.44, 0.40}
LockedColor     CITYCOLOR {0.16, 0.14, 0.52}
TypeContrast    CITYCOLOR {0.80, 0.80, 0.80}            ;The same for high contrast
                CITYCOLOR {0.15, 0.90, 0.10}
                CITYCOLOR {0.25, 0.25, 1.00}
                CITYCOLOR {0.00, 0.60, 1.00}
                CITYCOLOR {0.00, 1.00, 1.00}
                CITYCOLOR {1.00, 1.00, 0.00}
                CITYCOLOR {1.00, 0.35, 1.00}
                CITYCOLOR {1.00, 0.55, 0.45}
                CITYCOLOR {0.55, 0.55, 0.55}
AgeContrast     CITYCOLOR {0.80, 0.80, 0.80}            ;From new to old: brighter to darker
                CITYCOLOR {0.00, 1.00, 1.00}
                CITYCOLOR {0.15, 0.80, 0.10}
                CITYCOLOR {1.00, 0.50, 0.35}
                CITYCOLOR {0.45, 0.45, 0.45}
FolderContrast  CITYCOLOR {0.55, 0.55, 0.55}
LockedContrast  CITYCOLOR {0.15, 0.15, 0.65}
GroundContrast  CITYCOLOR {0.06, 0.06, 0.06}
                CITYCOLOR {0.20, 0.20, 0.20}
                CITYCOLOR {0.10, 0.10, 0.10}
                CITYCOLOR {0.28, 0.28, 0.28}
GroundColors    CITYCOLOR {0.30, 0.22, 0.17}            ;Districts, by depth
                CITYCOLOR {0.42, 0.33, 0.26}
                CITYCOLOR {0.34, 0.27, 0.24}
                CITYCOLOR {0.50, 0.40, 0.33}

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CitySize
; Purpose:    Convert a size to REAL4.
; Arguments:  Arg1: -> QWORD.
; Return:     xmm0 = size.

CitySize proc pSize:POINTER
  local r4Value:REAL4

  ?mov ecx, pSize
  fild QWORD ptr [xcx]
  fstp r4Value
  movss xmm0, r4Value
  ret
CitySize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CityPower
; Purpose:    Calculate x^y.
; Arguments:  Arg1: x > 0.
;             Arg2: y.
; Return:     xmm0 = result.

CityPower proc r4X:REAL4, r4Y:REAL4
  local r4Value:REAL4

  fld r4Y
  fld r4X
  fyl2x
  fld st(0)
  frndint
  fsub st(1), st(0)
  fxch st(1)
  f2xm1
  fld1
  faddp st(1), st(0)
  fscale
  fstp st(1)
  fstp r4Value
  movss xmm0, r4Value
  ret
CityPower endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CitySort
; Purpose:    Sort the items, largest first (heap sort).
; Arguments:  Arg1: -> CITYITEM array.
;             Arg2: Number of items.
; Return:     Nothing.
; Note:       The weights are positive, so they can be compared like integers.

CitySift proc uses xbx xdi xsi, pItems:POINTER, dStart:DWORD, dCount:DWORD
  local dWeight:DWORD, dIndex:DWORD

  mov xsi, pItems
  mov ebx, dStart
  m2m dWeight, [xsi + 8*xbx].CITYITEM.r4Weight, eax
  m2m dIndex, [xsi + 8*xbx].CITYITEM.dIndex, eax
  .while TRUE
    lea edi, [xbx + xbx + 1]
    .break .if edi >= dCount
    mov eax, [xsi + 8*xdi].CITYITEM.r4Weight
    lea ecx, [xdi + 1]
    .if ecx < dCount
      .if eax > [xsi + 8*xcx].CITYITEM.r4Weight         ;Smallest item on top
        mov eax, [xsi + 8*xcx].CITYITEM.r4Weight
        mov edi, ecx
      .endif
    .endif
    .break .if eax >= dWeight
    mov [xsi + 8*xbx].CITYITEM.r4Weight, eax
    m2m [xsi + 8*xbx].CITYITEM.dIndex, [xsi + 8*xdi].CITYITEM.dIndex, eax
    mov ebx, edi
  .endw
  m2m [xsi + 8*xbx].CITYITEM.r4Weight, dWeight, eax
  m2m [xsi + 8*xbx].CITYITEM.dIndex, dIndex, eax
  ret
CitySift endp

CitySort proc uses xbx xdi, pItems:POINTER, dCount:DWORD
  local dLast:DWORD

  mov ebx, dCount
  shr ebx, 1
  .while ebx != 0
    dec ebx
    invoke CitySift, pItems, ebx, dCount
  .endw
  m2m dLast, dCount, eax
  .while dLast > 1
    dec dLast
    mov xdi, pItems
    mov ebx, dLast
    mov eax, [xdi].CITYITEM.r4Weight
    mov ecx, [xdi].CITYITEM.dIndex
    m2m [xdi].CITYITEM.r4Weight, [xdi + 8*xbx].CITYITEM.r4Weight, edx
    m2m [xdi].CITYITEM.dIndex, [xdi + 8*xbx].CITYITEM.dIndex, edx
    mov [xdi + 8*xbx].CITYITEM.r4Weight, eax
    mov [xdi + 8*xbx].CITYITEM.dIndex, ecx
    invoke CitySift, pItems, 0, dLast
  .endw
  ret
CitySort endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CameraSees
; Purpose:    Check if a sphere is in the view of the camera.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector, middle.
;             Arg3: Radius.
; Return:     eax = TRUE if visible, xmm0 = distance (z).

SeesOutside macro                                       ;;|x| - z*tan > radius*sqrt(1 + tan^2): above
  movss xmm2, xmm1
  mulss xmm2, r4Far
  subss xmm0, xmm2
  mulss xmm1, xmm1
  addss xmm1, r4MtOne
  sqrtss xmm1, xmm1
  mulss xmm1, r4Radius
  comiss xmm0, xmm1
endm

CameraSees proc uses xbx xdi, pCam:POINTER, pPoint:POINTER, r4Radius:REAL4
  local Diff:D3Vector, r4Far:REAL4, r4Tan:REAL4

  mov xdi, pCam
  mov xbx, pPoint
  VSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  movss r4Far, xmm0
  addss xmm0, r4Radius
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  jbe @@Hidden
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronY.Vt
  andps xmm0, OWORD ptr Mt16Abs
  movss xmm1, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Tan, xmm1
  SeesOutside
  ja @@Hidden
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronX.Vt
  andps xmm0, OWORD ptr Mt16Abs
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
  cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm1, xmm2
  mulss xmm1, r4Tan
  SeesOutside
  ja @@Hidden
  movss xmm0, r4Far
  mov eax, TRUE
  ret
@@Hidden:
  xor eax, eax
  ret
CameraSees endp

; ==================================================================================================
;    DiskCity implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.AddCorners
; Purpose:    Add four corners to the list of a texture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
;             Arg3-6: -> CITYCORNER.
; Return:     Nothing.

Method DiskCity.AddCorners, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD, pC0:POINTER, pC1:POINTER, pC2:POINTER, pC3:POINTER
  SetObject xsi
  imul eax, dTex, sizeof CITYBATCH
  lea xbx, [xsi].Batches
  add xbx, xax
  .if [xbx].CITYBATCH.dQuads == CITY_QUADS
    OCall xsi.Flush, pCam, dTex
  .endif
  imul eax, [xbx].CITYBATCH.dQuads, 4*sizeof(D3TEXVERTEX)
  mov xdi, [xbx].CITYBATCH.pCorners
  add xdi, xax
  inc [xbx].CITYBATCH.dQuads
  movups xmm3, OWORD ptr [xsi].Quad.r4B1                ;Blue, green, red of the first corner
  for Corner, <0, 1, 2, 3>
    mov xcx, pC&Corner
    movups xmm0, OWORD ptr [xcx].CITYCORNER.Pos
    movups OWORD ptr [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4X, xmm0
    movss xmm1, [xcx].CITYCORNER.r4Light
    shufps xmm1, xmm1, 0
    mulps xmm1, xmm3
    movups OWORD ptr [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4B1, xmm1
    m2m [xdi + Corner*sizeof(D3TEXVERTEX)].D3TEXVERTEX.r4V, [xcx].CITYCORNER.r4V, eax
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.AddQuad
; Purpose:    Add the four corners in Quad to the picture, clockwise.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
;             Arg3-4: Brightness of the corners 0, 3 and 1, 2. The color is in r4B1 .. r4R1 of Quad[0].
; Return:     Nothing.
; Note:       D3RasterCamera cuts 5 cm in front of the camera. Large surfaces become so big there that
;             the accuracy of REAL4 is not enough. So they are cut here at r4CtCut.

Method DiskCity.AddQuad, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD, r4Lower:REAL4, r4Upper:REAL4
  local Corners[5]:CITYCORNER, Cut[8]:CITYCORNER, r4Zv[5]:REAL4, Diff:D3Vector, dInside:DWORD, dCut:DWORD, dNext:DWORD

  SetObject xsi
  mov xdi, pCam
  mov dInside, 0
  xor ebx, ebx
  .while ebx < 4
    imul eax, ebx, sizeof D3TEXVERTEX
    lea xcx, [xsi].Quad
    add xcx, xax
    imul eax, ebx, sizeof CITYCORNER
    lea xdx, Corners
    add xdx, xax
    movups xmm0, OWORD ptr [xcx].D3TEXVERTEX.r4X        ;Position and u
    movups OWORD ptr [xdx].CITYCORNER.Pos, xmm0
    m2m [xdx].CITYCORNER.r4V, [xcx].D3TEXVERTEX.r4V, eax
    m2m [xdx].CITYCORNER.r4Light, r4Lower, eax
    .if ebx == 1 || ebx == 2
      m2m [xdx].CITYCORNER.r4Light, r4Upper, eax
    .endif
    VSub Diff, [xdx].CITYCORNER.Pos, [xdi].$Obj(D3RasterCamera).Displacement
    VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
    subss xmm0, r4CtCut
    movss r4Zv[4*xbx], xmm0
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY?
      inc dInside
    .endif
    inc ebx
  .endw
  .if dInside == 4
    OCall xsi.AddCorners, xdi, dTex, addr Corners[0], addr Corners[sizeof CITYCORNER], \
                          addr Corners[2*sizeof CITYCORNER], addr Corners[3*sizeof CITYCORNER]
  .elseif dInside != 0
    mov dCut, 0
    xor ebx, ebx
    .while ebx < 4
      lea eax, [xbx + 1]
      and eax, 3
      mov dNext, eax
      imul eax, dCut, sizeof CITYCORNER
      lea xdx, Cut
      add xdx, xax
      imul eax, ebx, sizeof CITYCORNER
      lea xcx, Corners
      add xcx, xax
      .if !(DWORD ptr r4Zv[4*xbx] & 80000000h)          ;In front of the camera
        movups xmm0, OWORD ptr [xcx].CITYCORNER.Pos
        movups OWORD ptr [xdx].CITYCORNER.Pos, xmm0
        m2m [xdx].CITYCORNER.r4V, [xcx].CITYCORNER.r4V, eax
        m2m [xdx].CITYCORNER.r4Light, [xcx].CITYCORNER.r4Light, eax
        inc dCut
        add xdx, sizeof CITYCORNER
      .endif
      mov eax, dNext
      movss xmm3, r4Zv[4*xbx]
      movss xmm4, r4Zv[4*xax]
      mov eax, DWORD ptr r4Zv[4*xax]
      xor eax, DWORD ptr r4Zv[4*xbx]
      .if eax & 80000000h                               ;The edge crosses the plane
        movss xmm0, xmm3
        subss xmm0, xmm4
        divss xmm3, xmm0                                ;Part of the edge
        shufps xmm3, xmm3, 0
        movups xmm0, OWORD ptr [xcx].CITYCORNER.Pos
        movss xmm1, [xcx].CITYCORNER.r4V
        movss xmm2, [xcx].CITYCORNER.r4Light
        imul eax, dNext, sizeof CITYCORNER
        lea xcx, Corners
        add xcx, xax
        movups xmm4, OWORD ptr [xcx].CITYCORNER.Pos
        subps xmm4, xmm0
        mulps xmm4, xmm3
        addps xmm0, xmm4
        movups OWORD ptr [xdx].CITYCORNER.Pos, xmm0
        movss xmm4, [xcx].CITYCORNER.r4V
        subss xmm4, xmm1
        mulss xmm4, xmm3
        addss xmm1, xmm4
        movss [xdx].CITYCORNER.r4V, xmm1
        movss xmm4, [xcx].CITYCORNER.r4Light
        subss xmm4, xmm2
        mulss xmm4, xmm3
        addss xmm2, xmm4
        movss [xdx].CITYCORNER.r4Light, xmm2
        inc dCut
      .endif
      inc ebx
    .endw
    .if dCut >= 3
      lea xax, Cut[2*sizeof CITYCORNER]
      .if dCut > 3
        lea xax, Cut[3*sizeof CITYCORNER]
      .endif
      mov xbx, xax
      OCall xsi.AddCorners, xdi, dTex, addr Cut[0], addr Cut[sizeof CITYCORNER], addr Cut[2*sizeof CITYCORNER], xbx
      .if dCut > 4
        OCall xsi.AddCorners, xdi, dTex, addr Cut[0], addr Cut[3*sizeof CITYCORNER], \
                              addr Cut[4*sizeof CITYCORNER], addr Cut[4*sizeof CITYCORNER]
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Build
; Purpose:    Make the layout of a folder.
; Arguments:  Arg1: Number of the node.
;             Arg2: TRUE: the city moves from the old to the new layout.
; Return:     Nothing.

SetMove macro Target:req, Item:req                      ;;xmm0 = scale, xmm3 = 0
  movss xmm1, xmm3
  subss xmm1, [xbx].CITYBLOCK.Now_.Item
  mulss xmm1, xmm0
  movss [xsi].r4&Target, xmm1
endm

UseMove macro Axis:req, Item:req
  movss xmm0, [xbx].CITYBLOCK.Now_.Item
  mulss xmm0, [xsi].r4MoveScale
  addss xmm0, [xsi].r4Move&Axis
  movss [xbx].CITYBLOCK.Now_.Item, xmm0
endm

Method DiskCity.Build, uses xbx xdi xsi, dFolder:DWORD, bSmooth:DWORD
  local dBest:DWORD, r4Best:REAL4, ftNow:FILETIME, dOldRoot:DWORD, r4OldWidth:REAL4

  SetObject xsi
  invoke GetSystemTimeAsFileTime, addr ftNow
  invoke CitySize, addr ftNow
  mulss xmm0, r4CtDay
  movss [xsi].r4Today, xmm0
  mov xdi, [xsi].pTree

  ;Another folder: its district becomes the new ground, so that the view can go on without a jump
  m2m dOldRoot, [xsi].dRoot, eax
  m2m r4OldWidth, [xsi].r4Width, eax
  mov [xsi].bMoved, FALSE
  mov eax, dFolder
  .if bSmooth == FALSE || eax != dOldRoot
    m2m [xsi].r4Width, $CReal4(1200.0), ecx             ;Size of the whole city [m]
    m2m [xsi].r4Depth, $CReal4(840.0), ecx
    .if bSmooth != FALSE
      OCall xsi.FindBlock, dFolder
      .if eax != -1
        imul eax, eax, sizeof CITYBLOCK
        mov xbx, [xsi].pBlocks
        add xbx, xax
        movss xmm2, [xbx].CITYBLOCK.Now_.r4X1
        subss xmm2, [xbx].CITYBLOCK.Now_.r4X0
        maxss xmm2, $CReal4(0.1)                        ;No division by zero
        movss xmm1, [xbx].CITYBLOCK.Now_.r4Z1
        subss xmm1, [xbx].CITYBLOCK.Now_.r4Z0
        maxss xmm1, $CReal4(0.1)
        movss xmm0, xmm2
        divss xmm0, xmm1
        Clamp $CReal4(0.7), $CReal4(1.7)                ;Neither too narrow nor too wide
        movss xmm1, $CReal4(1.0e6)                      ;Same ground as before, about 1000 m x 1000 m
        mulss xmm0, xmm1
        sqrtss xmm0, xmm0
        movss [xsi].r4Width, xmm0
        divss xmm1, xmm0
        movss [xsi].r4Depth, xmm1
        divss xmm0, xmm2
        movss [xsi].r4MoveScale, xmm0
        xorps xmm3, xmm3
        for Pair, <<MoveX, r4X0>, <MoveY, r4Y1>, <MoveZ, r4Z0>>
          SetMove Pair
        endm
        mov [xsi].bMoved, TRUE
      .endif
    .endif
  .endif
  invoke CitySize, addr [xdi].$Obj(DiskTree).qLargest   ;Scale of the heights
  maxss xmm0, r4MtOne
  movss [xsi].r4Largest, xmm0

  ;Old layout
  mov xax, [xsi].pBlocks
  mov xcx, [xsi].pOldBlocks
  mov [xsi].pBlocks, xcx
  mov [xsi].pOldBlocks, xax
  mov eax, [xsi].dBlocks
  .if bSmooth == FALSE
    xor eax, eax
  .endif
  mov [xsi].dOldBlocks, eax
  mov [xsi].dBlocks, 0
  mov [xsi].dHover, -1
  m2m [xsi].dRoot, dFolder, eax

  ;The ground of the whole city
  OCall xdi::DiskTree.Enter
  OCall xsi.NewBlock, dFolder, KIND_DISTRICT, 0
  mov xbx, xax
  m2z [xbx].CITYBLOCK.Goal.r4X0
  m2z [xbx].CITYBLOCK.Goal.r4Z0
  m2m [xbx].CITYBLOCK.Goal.r4X1, [xsi].r4Width, eax
  m2m [xbx].CITYBLOCK.Goal.r4Z1, [xsi].r4Depth, eax
  m2m [xbx].CITYBLOCK.Goal.r4Y0, $CReal4(-6.0), eax     ;Thickness of the city [m]
  m2z [xbx].CITYBLOCK.Goal.r4Y1
  s2s [xbx].CITYBLOCK.Now_, [xbx].CITYBLOCK.Goal, xmm0, xmm1, xax, xcx
  OCall xsi.Divide, 0

  ;Then always the largest district
  .while [xsi].dBlocks < CITY_BLOCKS - 8
    mov dBest, 0
    m2m r4Best, $CReal4(36.0), eax                      ;Smallest district that is divided [m^2]
    mov edi, 1
    mov xbx, [xsi].pBlocks
    add xbx, sizeof CITYBLOCK
    .while edi < [xsi].dBlocks
      .if [xbx].CITYBLOCK.dKind == KIND_FOLDER && [xbx].CITYBLOCK.bLit == FALSE
        movss xmm0, [xbx].CITYBLOCK.Goal.r4X1
        subss xmm0, [xbx].CITYBLOCK.Goal.r4X0
        movss xmm1, [xbx].CITYBLOCK.Goal.r4Z1
        subss xmm1, [xbx].CITYBLOCK.Goal.r4Z0
        mulss xmm0, xmm1
        comiss xmm0, r4Best
        .if !CARRY?
          movss r4Best, xmm0
          mov dBest, edi
        .endif
      .endif
      add xbx, sizeof CITYBLOCK
      inc edi
    .endw
    .break .if dBest == 0
    OCall xsi.Divide, dBest
  .endw
  mov xdi, [xsi].pTree
  OCall xdi::DiskTree.Leave_

  ;Back to a higher folder: the old city is one of the new districts
  mov eax, dFolder
  .if bSmooth != FALSE && eax != dOldRoot && [xsi].bMoved == FALSE
    mov xbx, [xsi].pBlocks
    xor edi, edi
    .while edi < [xsi].dBlocks
      mov eax, [xbx].CITYBLOCK.dNode
      .if eax == dOldRoot && [xbx].CITYBLOCK.dKind != KIND_REST
        movss xmm0, [xbx].CITYBLOCK.Goal.r4X1
        subss xmm0, [xbx].CITYBLOCK.Goal.r4X0
        divss xmm0, r4OldWidth
        movss [xsi].r4MoveScale, xmm0
        m2m [xsi].r4MoveX, [xbx].CITYBLOCK.Goal.r4X0, eax
        m2m [xsi].r4MoveY, [xbx].CITYBLOCK.Goal.r4Y1, eax
        m2m [xsi].r4MoveZ, [xbx].CITYBLOCK.Goal.r4Z0, eax
        mov [xsi].bMoved, TRUE
        .break
      .endif
      add xbx, sizeof CITYBLOCK
      inc edi
    .endw
  .endif
  .if [xsi].bMoved != FALSE
    mov xbx, [xsi].pOldBlocks
    mov edi, [xsi].dOldBlocks
    .while edi != 0
      for Pair, <<X, r4X0>, <X, r4X1>, <Y, r4Y0>, <Y, r4Y1>, <Z, r4Z0>, <Z, r4Z1>>
        UseMove Pair
      endm
      add xbx, sizeof CITYBLOCK
      dec edi
    .endw
  .endif

  ;Places at the beginning of the movement
  xor edi, edi
  mov xbx, [xsi].pBlocks
  .while edi < [xsi].dBlocks
    .if edi == 0
      mov xax, [xsi].pTree
      OCall xax::DiskTree.GetNode, dFolder
      mov [xax].DISKNODE.dBlock, 0
    .else
      ;What was not in the old layout grows out of the ground
      s2s [xbx].CITYBLOCK.Now_, [xbx].CITYBLOCK.Goal, xmm0, xmm1, xax, xcx
      m2m [xbx].CITYBLOCK.Now_.r4Y1, [xbx].CITYBLOCK.Now_.r4Y0, eax
      .if [xbx].CITYBLOCK.dKind != KIND_REST
        mov xax, [xsi].pTree
        OCall xax::DiskTree.GetNode, [xbx].CITYBLOCK.dNode
        mov ecx, [xax].DISKNODE.dBlock
        mov [xax].DISKNODE.dBlock, edi
        .if ecx < [xsi].dOldBlocks
          imul eax, ecx, sizeof CITYBLOCK
          add xax, [xsi].pOldBlocks
          mov ecx, [xax].CITYBLOCK.dNode
          .if ecx == [xbx].CITYBLOCK.dNode && [xax].CITYBLOCK.dKind != KIND_REST
            s2s [xbx].CITYBLOCK.Now_, [xax].CITYBLOCK.Now_, xmm0, xmm1, xcx, xdx
          .endif
        .endif
      .endif
    .endif
    add xbx, sizeof CITYBLOCK
    inc edi
  .endw
  m2m [xsi].r4Moving, r4CtMove, eax
  OCall xsi.ColorAll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.ColorAll
; Purpose:    Set the colors of all blocks.
; Arguments:  None.
; Return:     Nothing.

Method DiskCity.ColorAll, uses xbx xdi xsi
  SetObject xsi
  xor edi, edi
  mov xbx, [xsi].pBlocks
  .while edi < [xsi].dBlocks
    OCall xsi.ColorBlock, xbx
    add xbx, sizeof CITYBLOCK
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.ColorBlock
; Purpose:    Set the color of a block.
; Arguments:  Arg1: -> CITYBLOCK.
; Return:     Nothing.

Method DiskCity.ColorBlock, uses xbx xdi xsi, pBlock:POINTER

  SetObject xsi
  mov xbx, pBlock
  mov xax, [xsi].pTree
  OCall xax::DiskTree.GetNode, [xbx].CITYBLOCK.dNode
  mov xdi, xax
  .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
    mov eax, [xbx].CITYBLOCK.dLevel
    and eax, 3
    imul eax, eax, sizeof CITYCOLOR
    lea xcx, GroundColors
    .if [xsi].bContrast != FALSE
      lea xcx, GroundContrast
    .endif
    add xcx, xax
  .elseif [xbx].CITYBLOCK.dKind == KIND_REST
    lea xcx, RestColor
    .if [xsi].bContrast != FALSE
      lea xcx, FolderContrast
    .endif
  .else
    OCall xsi.NodeColor, [xbx].CITYBLOCK.dNode
    mov xcx, xax
  .endif
  for Item, <r4Blue, r4Green, r4Red>
    m2m [xbx].CITYBLOCK.Item, [xcx].CITYCOLOR.Item, eax
  endm

  ;Result of the search
  mov [xbx].CITYBLOCK.bLit, TRUE
  .if [xsi].bSearch != FALSE
    mov eax, [xdi].DISKNODE.dFlags
    .if [xbx].CITYBLOCK.dKind == KIND_FOLDER
      and eax, NODE_MATCH or NODE_HAS_MATCH
    .elseif [xbx].CITYBLOCK.dKind == KIND_REST
      xor eax, eax
      mov ecx, DWORD ptr [xbx].CITYBLOCK.dRest
      .if ecx & 80000000h                               ;Set by Divide
        inc eax
      .endif
    .else
      and eax, NODE_MATCH
    .endif
    .if eax == 0
      mov [xbx].CITYBLOCK.bLit, FALSE
      movss xmm1, $CReal4(0.22)                         ;Not found: dark
      .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
        movss xmm1, $CReal4(0.55)                       ;The ground stays a little brighter
      .endif
      for Item, <r4Blue, r4Green, r4Red>
        movss xmm0, [xbx].CITYBLOCK.Item
        mulss xmm0, xmm1
        movss [xbx].CITYBLOCK.Item, xmm0
      endm
    .else
      m2m [xbx].CITYBLOCK.r4Blue, $CReal4(0.35), eax    ;Shining yellow
      m2m [xbx].CITYBLOCK.r4Green, $CReal4(1.02), eax
      m2m [xbx].CITYBLOCK.r4Red, $CReal4(1.25), eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Divide
; Purpose:    Put the content of a folder on its district.
; Arguments:  Arg1: Number of the block.
; Return:     Nothing.

Method DiskCity.Divide, uses xbx xdi xsi, dBlock:DWORD
  local pNode:POINTER, dChild:DWORD, dChildren:DWORD, dShow:DWORD, dIndex:DWORD, dLevel:DWORD, dRest:DWORD, qRest:QWORD
  local r4X0:REAL4, r4Z0:REAL4, r4X1:REAL4, r4Z1:REAL4, r4Base:REAL4, r4Total:REAL4, r4Factor:REAL4, r4Border:REAL4
  local r4Short:REAL4, r4Sum:REAL4, r4Worst:REAL4, r4Thick:REAL4, r4At:REAL4, r4First:REAL4, r4End:REAL4, dRow:DWORD, dEnd:DWORD
  local bWide:DWORD, r4Side:REAL4, r4High:REAL4, r4Gap:REAL4, r4Cell[4]:REAL4, r4Size:REAL4, xBytes:XWORD, bRestLit:DWORD, dKind:DWORD

  SetObject xsi
  imul eax, dBlock, sizeof CITYBLOCK
  mov xbx, [xsi].pBlocks
  add xbx, xax
  mov xax, [xsi].pTree
  OCall xax::DiskTree.GetNode, [xbx].CITYBLOCK.dNode
  mov pNode, xax
  mov [xbx].CITYBLOCK.bLit, TRUE                        ;Do not try it again
  m2m dChild, [xax].DISKNODE.dChild, ecx
  m2m dChildren, [xax].DISKNODE.dChildren, ecx
  .if ecx == 0
    ExitMethod
  .endif
  mov eax, [xbx].CITYBLOCK.dLevel
  inc eax
  mov dLevel, eax

  ;Ground without the border
  for Item, <X0, Z0, X1, Z1>
    m2m r4&Item, [xbx].CITYBLOCK.Goal.r4&Item, eax
  endm
  movss xmm0, r4X1
  subss xmm0, r4X0
  movss xmm1, r4Z1
  subss xmm1, r4Z0
  minss xmm0, xmm1
  movss r4Side, xmm0
  mulss xmm0, $CReal4(0.03)                             ;Street at the edge: 3 % of the shorter side
  maxss xmm0, $CReal4(0.35)                             ;At least and at most [m]
  minss xmm0, $CReal4(7.0)
  movss r4Border, xmm0
  for Item, <X0, Z0>
    movss xmm1, r4&Item
    addss xmm1, xmm0
    movss r4&Item, xmm1
  endm
  for Item, <X1, Z1>
    movss xmm1, r4&Item
    subss xmm1, xmm0
    movss r4&Item, xmm1
  endm

  ;Memory for the list
  mov eax, dChildren
  add eax, 2
  .if eax > [xsi].dMaxItems
    add eax, 4096                                       ;Reserve, so that this does not happen often
    mov [xsi].dMaxItems, eax
    shl xax, 3                                          ;8 = sizeof CITYITEM
    mov xBytes, xax
    .if [xsi].pItems != NULL
      invoke VirtualFree, [xsi].pItems, 0, MEM_RELEASE
    .endif
    mov [xsi].pItems, $invoke(VirtualAlloc, NULL, xBytes, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
    .if xax == NULL
      mov [xsi].dMaxItems, 0
      ExitMethod
    .endif
  .endif

  ;The folder becomes a district. Its ground is a little higher than the one around it
  mov [xbx].CITYBLOCK.dKind, KIND_DISTRICT
  .if dBlock != 0
    movss xmm0, r4Side
    mulss xmm0, $CReal4(0.02)                           ;Step to the higher ground: 2 % of the shorter side
    maxss xmm0, $CReal4(0.35)                           ;At least and at most [m]
    minss xmm0, $CReal4(3.0)
    addss xmm0, [xbx].CITYBLOCK.Goal.r4Y0
    movss [xbx].CITYBLOCK.Goal.r4Y1, xmm0
  .endif
  m2m r4Base, [xbx].CITYBLOCK.Goal.r4Y1, eax

  ;Weight = square root of the size
  mov xdi, [xsi].pItems
  xor ebx, ebx
  .while ebx < dChildren
    mov eax, dChild
    add eax, ebx
    mov [xdi + 8*xbx].CITYITEM.dIndex, eax
    mov xcx, [xsi].pTree
    OCall xcx::DiskTree.GetNode, eax
    invoke CitySize, addr [xax].DISKNODE.qSize
    addss xmm0, $CReal4(2048.0)                         ;Empty and tiny files get a little ground too
    sqrtss xmm0, xmm0
    movss [xdi + 8*xbx].CITYITEM.r4Weight, xmm0
    inc ebx
  .endw
  invoke CitySort, xdi, dChildren

  ;How many get an own building?
  mov eax, CITY_BLOCKS - 8
  sub eax, [xsi].dBlocks
  xor edx, edx
  mov ecx, 3                                            ;A third of the free blocks, the subfolders need some
  div ecx
  .if eax < 24                                          ;But so many always, if there are enough
    mov eax, 24
    mov ecx, CITY_BLOCKS - 2
    sub ecx, [xsi].dBlocks
    .if eax > ecx
      mov eax, ecx
    .endif
  .endif
  .if eax > dChildren
    mov eax, dChildren
  .endif
  mov dShow, eax
  ;Sum of the weights and the ground of the smallest one
  xorps xmm0, xmm0
  xor ecx, ecx
  .while ecx < dShow
    addss xmm0, [xdi + 8*xcx].CITYITEM.r4Weight
    inc ecx
  .endw
  movss r4Total, xmm0
  movss xmm1, r4X1
  subss xmm1, r4X0
  movss xmm2, r4Z1
  subss xmm2, r4Z0
  mulss xmm1, xmm2                                      ;Ground
  movss r4Factor, xmm1
  .while dShow > 1
    mov ecx, dShow
    movss xmm0, [xdi + 8*xcx - 8].CITYITEM.r4Weight
    mulss xmm0, r4Factor
    divss xmm0, r4Total
    comiss xmm0, $CReal4(2.2)                           ;[m^2]
    .break .if !CARRY?
    movss xmm0, r4Total
    subss xmm0, [xdi + 8*xcx - 8].CITYITEM.r4Weight
    movss r4Total, xmm0
    dec dShow
  .endw

  ;Everything else together
  mov dRest, 0
  mov bRestLit, 0
  m2z DWORD ptr qRest[0]
  m2z DWORD ptr qRest[4]
  mov eax, dShow
  .if eax < dChildren
    mov ebx, eax
    .while ebx < dChildren
      mov xcx, [xsi].pTree
      OCall xcx::DiskTree.GetNode, [xdi + 8*xbx].CITYITEM.dIndex
      .if [xax].DISKNODE.dFlags & (NODE_MATCH or NODE_HAS_MATCH)
        mov bRestLit, 80000000h                         ;Mark for ColorBlock
      .endif
      mov xcx, xax
      QAdd qRest, [xcx].DISKNODE.qSize
      inc dRest
      inc ebx
    .endw
    invoke CitySize, addr qRest
    addss xmm0, $CReal4(2048.0)                         ;The same as for a single file
    sqrtss xmm0, xmm0
    ;At least 4 % of the ground, so that it can be seen
    movss xmm1, r4Total
    mulss xmm1, $CReal4(0.04)
    maxss xmm0, xmm1
    mov ecx, dShow
    movss [xdi + 8*xcx].CITYITEM.r4Weight, xmm0
    mov [xdi + 8*xcx].CITYITEM.dIndex, -1
    addss xmm0, r4Total
    movss r4Total, xmm0
    inc dShow
    invoke CitySort, xdi, dShow
  .endif

  ;Ground per weight
  movss xmm0, r4Factor
  divss xmm0, r4Total
  movss r4Factor, xmm0
  xor ecx, ecx
  .while ecx < dShow
    movss xmm1, [xdi + 8*xcx].CITYITEM.r4Weight
    mulss xmm1, xmm0
    movss [xdi + 8*xcx].CITYITEM.r4Weight, xmm1
    inc ecx
  .endw

  ;Rows: each one along the shorter side of the free ground
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= dShow
    movss xmm0, r4X1
    subss xmm0, r4X0
    movss xmm1, r4Z1
    subss xmm1, r4Z0
    mov bWide, FALSE
    comiss xmm0, xmm1
    .if !CARRY?
      mov bWide, TRUE                                   ;The row runs along z
      movss xmm0, xmm1
    .endif
    maxss xmm0, $CReal4(0.01)                           ;No division by zero
    movss r4Short, xmm0
    m2z r4Sum
    m2m r4Worst, r4CtBig, ecx
    m2m r4First, [xdi + 8*xax].CITYITEM.r4Weight, ecx
    mov ebx, eax
    .while ebx < dShow
      movss xmm2, [xdi + 8*xbx].CITYITEM.r4Weight
      movss xmm3, r4Sum
      addss xmm3, xmm2                                  ;New sum
      movss xmm0, r4Short
      mulss xmm0, xmm0                                  ;s^2
      movss xmm1, xmm3
      mulss xmm1, xmm1                                  ;sum^2
      movss xmm4, xmm1
      mulss xmm2, xmm0
      divss xmm4, xmm2                                  ;sum^2/(s^2*smallest)
      mulss xmm0, r4First
      divss xmm0, xmm1                                  ;s^2*largest/sum^2
      maxss xmm0, xmm4
      .if ebx != dRow
        comiss xmm0, r4Worst
        ja @F
      .endif
      movss r4Worst, xmm0
      movss r4Sum, xmm3
      inc ebx
    .endw
  @@:
    mov dEnd, ebx
    movss xmm0, r4Sum
    divss xmm0, r4Short
    movss r4Thick, xmm0
    .if bWide != FALSE
      m2m r4At, r4Z0, eax
    .else
      m2m r4At, r4X0, eax
    .endif

    m2m dIndex, dRow, eax
    .while TRUE
      mov eax, dIndex
      .break .if eax >= dEnd
      movss xmm0, [xdi + 8*xax].CITYITEM.r4Weight
      divss xmm0, r4Thick
      addss xmm0, r4At
      movss r4End, xmm0
      .if bWide != FALSE
        m2m r4Cell[0], r4X0, eax
        m2m r4Cell[4], r4At, eax
        movss xmm1, r4X0
        addss xmm1, r4Thick
        movss r4Cell[8], xmm1
        m2m r4Cell[12], r4End, eax
      .else
        m2m r4Cell[0], r4At, eax
        m2m r4Cell[4], r4Z0, eax
        m2m r4Cell[8], r4End, eax
        movss xmm1, r4Z0
        addss xmm1, r4Thick
        movss r4Cell[12], xmm1
      .endif
      m2m r4At, r4End, eax

      ;Block
      mov eax, dIndex
      mov ecx, [xdi + 8*xax].CITYITEM.dIndex
      .if ecx == -1
        mov xax, pNode
        mov xcx, [xsi].pTree
        sub xax, [xcx].$Obj(DiskTree).pNodes
        xor edx, edx
        mov ecx, sizeof DISKNODE
        div xcx
        OCall xsi.NewBlock, eax, KIND_REST, dLevel
        mov xbx, xax
        mov eax, dRest
        or eax, bRestLit
        mov [xbx].CITYBLOCK.dRest, eax
        QCopy [xbx].CITYBLOCK.qRest, qRest
        invoke CitySize, addr qRest
      .else
        mov ebx, ecx
        mov xax, [xsi].pTree
        OCall xax::DiskTree.GetNode, ebx
        mov ecx, [xax].DISKNODE.dFlags
        mov dKind, KIND_FILE
        .if ecx & NODE_FOLDER
          mov dKind, KIND_FOLDER
        .endif
        OCall xsi.NewBlock, ebx, dKind, dLevel
        mov eax, ebx
        mov xcx, [xsi].pTree
        OCall xcx::DiskTree.GetNode, eax
        invoke CitySize, addr [xax].DISKNODE.qSize
        mov ebx, [xsi].dBlocks
        dec ebx
        imul ebx, ebx, sizeof CITYBLOCK
        add xbx, [xsi].pBlocks                          ;-> new block
      .endif
      movss r4Size, xmm0

      ;Height
      divss xmm0, [xsi].r4Largest
      maxss xmm0, $CReal4(1.0e-9)                       ;0 has no logarithm
      minss xmm0, $CReal4(3.0)
      movss r4High, xmm0
      invoke CityPower, r4High, $CReal4(0.42)           ;A file of the double size is 1.34 times as high
      mulss xmm0, $CReal4(170.0)                        ;Height of the largest file [m]
      .if [xbx].CITYBLOCK.dKind == KIND_REST
        mulss xmm0, $CReal4(0.3)                        ;Small files together: a flat block
        minss xmm0, $CReal4(4.0)                        ;[m]
      .elseif [xbx].CITYBLOCK.dKind == KIND_FOLDER
        mulss xmm0, $CReal4(0.5)                        ;A folder is lower than a file of this size
      .endif
      maxss xmm0, $CReal4(0.5)                          ;An empty file can be seen too [m]
      movss r4High, xmm0
      m2m [xbx].CITYBLOCK.Goal.r4Y0, r4Base, eax
      addss xmm0, r4Base
      movss [xbx].CITYBLOCK.Goal.r4Y1, xmm0

      ;Street around it. High buildings of a small ground look better than flat ones
      for Pair, <0, 4>
        movss xmm0, r4Cell[Pair + 8]
        subss xmm0, r4Cell[Pair]                        ;Length
        movss xmm1, xmm0
        mulss xmm1, $CReal4(0.07)                       ;Street: 7 % on each side
        minss xmm1, $CReal4(2.5)                        ;[m]
        movss xmm2, xmm0
        subss xmm2, xmm1
        subss xmm2, xmm1
        .if [xbx].CITYBLOCK.dKind == KIND_FILE
          movss xmm3, r4High
          mulss xmm3, $CReal4(0.6)                      ;Width of a building: at most 60 % of its height + 5 m
          addss xmm3, $CReal4(5.0)
          minss xmm2, xmm3
        .endif
        subss xmm0, xmm2
        mulss xmm0, r4MtHalf
        addss xmm0, r4Cell[Pair]
        movss REAL4 ptr [xbx].CITYBLOCK.Goal[Pair], xmm0
        addss xmm0, xmm2
        movss REAL4 ptr [xbx].CITYBLOCK.Goal[Pair + 8], xmm0
      endm
      inc dIndex
    .endw

    ;Rest of the ground
    .if bWide != FALSE
      movss xmm0, r4X0
      addss xmm0, r4Thick
      movss r4X0, xmm0
    .else
      movss xmm0, r4Z0
      addss xmm0, r4Thick
      movss r4Z0, xmm0
    .endif
    m2m dRow, dEnd, eax
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method DiskCity.Done, uses xsi
  SetObject xsi
  for Item, <pBlocks, pOldBlocks, pItems, pIndices, pTextures[0], pTextures[sizeof(POINTER)]>
    .if [xsi].Item != NULL
      invoke VirtualFree, [xsi].Item, 0, MEM_RELEASE
      m2z [xsi].Item
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Draw
; Purpose:    Add the city to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method DiskCity.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dIndex:DWORD, Middle:D3Vector, r4Radius:REAL4, Color:CITYCOLOR

  SetObject xsi
  mov [xsi].dDrawn, 0
  .if [xsi].bContrast == FALSE
    OCall xsi.DrawSky, pCam
  .endif
  mov xbx, [xsi].pBlocks
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBlocks
    ;Sphere around the block
    movss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4X1
    mulss xmm0, r4MtHalf
    movss Middle.r4X, xmm0
    subss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    mulss xmm0, xmm0
    movss xmm2, xmm0
    movss xmm0, [xbx].CITYBLOCK.Now_.r4Y0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4Y1
    mulss xmm0, r4MtHalf
    movss Middle.r4Y, xmm0
    subss xmm0, [xbx].CITYBLOCK.Now_.r4Y0
    mulss xmm0, xmm0
    addss xmm2, xmm0
    movss xmm0, [xbx].CITYBLOCK.Now_.r4Z0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4Z1
    mulss xmm0, r4MtHalf
    movss Middle.r4Z, xmm0
    subss xmm0, [xbx].CITYBLOCK.Now_.r4Z0
    mulss xmm0, xmm0
    addss xmm2, xmm0
    sqrtss xmm2, xmm2
    movss r4Radius, xmm2
    invoke CameraSees, pCam, addr Middle, r4Radius
    .if eax != FALSE
      inc [xsi].dDrawn
      for Item, <r4Blue, r4Green, r4Red>
        m2m Color.Item, [xbx].CITYBLOCK.Item, eax
      endm
      mov eax, dIndex
      .if eax == [xsi].dHover
        for Item, <r4Blue, r4Green, r4Red>
          movss xmm0, Color.Item
          .if [xsi].bContrast != FALSE && [xbx].CITYBLOCK.dKind != KIND_DISTRICT
            mulss xmm0, $CReal4(0.45)                   ;These colors can only become darker
          .else
            mulss xmm0, $CReal4(1.25)                   ;Below the pointer: brighter
            addss xmm0, $CReal4(0.22)
          .endif
          movss Color.Item, xmm0
        endm
      .endif
      OCall xsi.DrawBox, pCam, addr [xbx].CITYBLOCK.Now_, addr Color
    .endif
    add xbx, sizeof CITYBLOCK
    inc dIndex
  .endw
  OCall xsi.DrawMark, pCam
  OCall xsi.Flush, pCam, TEX_PLAIN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.DrawBox
; Purpose:    Add the sides of a box that the camera can see.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> CITYPLACE.
;             Arg3: -> CITYCOLOR.
; Return:     Nothing.

SetCorner macro Number:req, PosX:req, PosY:req, PosZ:req
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4X, [xbx].CITYPLACE.PosX, eax
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4Y, [xbx].CITYPLACE.PosY, eax
  m2m [xsi + Number*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4Z, [xbx].CITYPLACE.PosZ, eax
endm

Method DiskCity.DrawBox, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pPlace:POINTER, pColor:POINTER

  SetObject xsi
  mov xbx, pPlace
  mov xdi, pCam
  mov xcx, pColor
  m2m [xsi].Quad.r4B1, [xcx].CITYCOLOR.r4Blue, eax
  m2m [xsi].Quad.r4G1, [xcx].CITYCOLOR.r4Green, eax
  m2m [xsi].Quad.r4R1, [xcx].CITYCOLOR.r4Red, eax

  ;Walls. The light comes from the left side. The two numbers are the brightness at the bottom and at
  ;  the top, 256 = color of the texture
  movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
  comiss xmm0, [xbx].CITYPLACE.r4X0
  .if CARRY?
    SetCorner 0, r4X0, r4Y0, r4Z1
    SetCorner 1, r4X0, r4Y1, r4Z1
    SetCorner 2, r4X0, r4Y1, r4Z0
    SetCorner 3, r4X0, r4Y0, r4Z0
    OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(150.0), $CReal4(270.0)
  .else
    comiss xmm0, [xbx].CITYPLACE.r4X1
    .if !CARRY?
      SetCorner 0, r4X1, r4Y0, r4Z0
      SetCorner 1, r4X1, r4Y1, r4Z0
      SetCorner 2, r4X1, r4Y1, r4Z1
      SetCorner 3, r4X1, r4Y0, r4Z1
      OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(80.0), $CReal4(140.0) ;Right side: in the shadow
    .endif
  .endif
  movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
  comiss xmm0, [xbx].CITYPLACE.r4Z0
  .if CARRY?
    SetCorner 0, r4X0, r4Y0, r4Z0
    SetCorner 1, r4X0, r4Y1, r4Z0
    SetCorner 2, r4X1, r4Y1, r4Z0
    SetCorner 3, r4X1, r4Y0, r4Z0
    OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(115.0), $CReal4(205.0) ;Front
  .else
    comiss xmm0, [xbx].CITYPLACE.r4Z1
    .if !CARRY?
      SetCorner 0, r4X1, r4Y0, r4Z1
      SetCorner 1, r4X1, r4Y1, r4Z1
      SetCorner 2, r4X0, r4Y1, r4Z1
      SetCorner 3, r4X0, r4Y0, r4Z1
      OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(90.0), $CReal4(165.0) ;Back
    .endif
  .endif

  ;Roof
  movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Y
  comiss xmm0, [xbx].CITYPLACE.r4Y1
  .if !CARRY?
    SetCorner 0, r4X0, r4Y1, r4Z0
    SetCorner 1, r4X0, r4Y1, r4Z1
    SetCorner 2, r4X1, r4Y1, r4Z1
    SetCorner 3, r4X1, r4Y1, r4Z0
    OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(290.0), $CReal4(320.0) ;Roof: the brightest surface
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.DrawMark
; Purpose:    Draw the arrow above the marked building.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method DiskCity.DrawMark, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local r4Half:REAL4, r4X:REAL4, r4Z:REAL4, r4Y:REAL4, r4Swing:REAL4, r4Angle:REAL4, r4Sin:REAL4, r4Cos:REAL4, dSide:DWORD
  local r4Bright:REAL4

  SetObject xsi
  .if [xsi].dMarked == -1
    ExitMethod
  .endif
  OCall xsi.FindPlace, [xsi].dMarked
  .if eax == 0
    ExitMethod
  .endif
  imul eax, eax, sizeof CITYBLOCK
  mov xbx, [xsi].pBlocks
  add xbx, xax
  ;Middle of the roof and size of the arrow
  movss xmm0, [xbx].CITYBLOCK.Now_.r4X0
  addss xmm0, [xbx].CITYBLOCK.Now_.r4X1
  mulss xmm0, r4MtHalf
  movss r4X, xmm0
  movss xmm0, [xbx].CITYBLOCK.Now_.r4Z0
  addss xmm0, [xbx].CITYBLOCK.Now_.r4Z1
  mulss xmm0, r4MtHalf
  movss r4Z, xmm0
  mov xdi, pCam
  movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
  subss xmm0, r4Z
  mulss xmm0, xmm0
  movss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4X
  subss xmm1, r4X
  mulss xmm1, xmm1
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  mulss xmm0, $CReal4(0.022)                            ;Can be seen from far away
  maxss xmm0, $CReal4(1.2)                              ;Half of the width, at least [m]
  movss r4Half, xmm0
  fld [xsi].r4Clock
  fmul $CReal4(3.4)                                     ;Speed of the up and down movement
  fsin
  fabs
  fstp r4Swing
  movss xmm0, r4Swing
  addss xmm0, r4MtHalf
  mulss xmm0, r4Half
  addss xmm0, [xbx].CITYBLOCK.Now_.r4Y1
  movss r4Y, xmm0                                       ;Point of the arrow
  m2m [xsi].Quad.r4B1, $CReal4(0.35), eax               ;Yellow
  m2m [xsi].Quad.r4G1, $CReal4(0.95), eax
  m2m [xsi].Quad.r4R1, $CReal4(1.25), eax

  ;Pyramid with the point down: 4 sides and the top. The sides are drawn as quads with 2 equal corners
  mov dSide, 0
  .while dSide < 4
    lea xbx, [xsi].Quad
    for Corner, <0, 3, 1, 2>
      lea xdi, [xbx + Corner*sizeof(D3TEXVERTEX)]
      if (Corner eq 0) or (Corner eq 3)
        m2m [xdi].D3TEXVERTEX.r4X, r4X, eax
        m2m [xdi].D3TEXVERTEX.r4Y, r4Y, eax
        m2m [xdi].D3TEXVERTEX.r4Z, r4Z, eax
      else
        mov eax, dSide
        if Corner eq 1
          inc eax
        endif
        cvtsi2ss xmm0, eax
        mulss xmm0, $CReal4(1.57079633)                 ;A quarter of a turn
        addss xmm0, [xsi].r4Clock
        movss r4Angle, xmm0
        SinCos r4Angle, r4Sin, r4Cos
        movss xmm0, r4Sin
        mulss xmm0, r4Half
        addss xmm0, r4X
        movss [xdi].D3TEXVERTEX.r4X, xmm0
        movss xmm0, r4Cos
        mulss xmm0, r4Half
        addss xmm0, r4Z
        movss [xdi].D3TEXVERTEX.r4Z, xmm0
        movss xmm0, r4Half
        mulss xmm0, $CReal4(1.7)                        ;Height of the pyramid
        addss xmm0, r4Y
        movss [xdi].D3TEXVERTEX.r4Y, xmm0
      endif
    endm
    m2m r4Bright, $CReal4(230.0), eax                   ;The sides differ, so that the turning can be seen
    .if dSide & 1
      m2m r4Bright, $CReal4(300.0), eax
    .endif
    OCall xsi.AddQuad, pCam, TEX_PLAIN, r4Bright, r4Bright
    inc dSide
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.DrawSky
; Purpose:    Draw the evening sky, a ring around the city.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

SKY_SIDES           equ   20
LAND_SIDES          equ   30

SkyColor macro Red:req, Green:req, Blue:req             ;;0..255
  m2m [xsi].Quad.r4B1, $CReal4(Blue), eax
  m2m [xsi].Quad.r4G1, $CReal4(Green), eax
  m2m [xsi].Quad.r4R1, $CReal4(Red), eax
endm

Method DiskCity.DrawSky, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dSide:DWORD, dRing:DWORD, r4Angle:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Y0:REAL4, r4Y1:REAL4, r4Lower:REAL4, r4Upper:REAL4

  SetObject xsi
  mov xdi, pCam
  mov dRing, 0
  .while dRing < 2
    .if dRing == 0
      m2m r4Y0, $CReal4(-3000.0), eax                   ;Horizon
      m2m r4Y1, $CReal4(3400.0), eax                    ;Ring at the horizon: up to this height [m]
      m2m r4Lower, $CReal4(1.0), eax
      m2m r4Upper, $CReal4(0.40), eax
    .else
      m2m r4Y0, $CReal4(3400.0), eax                    ;Second ring, above it
      m2m r4Y1, $CReal4(14000.0), eax
      m2m r4Lower, $CReal4(0.40), eax
      m2m r4Upper, $CReal4(0.16), eax
    .endif
    SkyColor 92.0, 112.0, 164.0                         ;92, 112, 164 = horizon, see dHazeColor
    mov dSide, 0
    .while dSide < SKY_SIDES
      xor ebx, ebx
      .while ebx < 4
        mov eax, dSide
        .if ebx >= 2
          inc eax
        .endif
        cvtsi2ss xmm0, eax
        mulss xmm0, $CReal4(0.314159265)                ;2*pi/SKY_SIDES
        movss r4Angle, xmm0
        SinCos r4Angle, r4Sin, r4Cos
        imul eax, ebx, sizeof D3TEXVERTEX
        lea xcx, [xsi].Quad
        add xcx, xax
        movss xmm0, r4Sin
        mulss xmm0, $CReal4(14000.0)                    ;Distance of the sky [m]
        addss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
        movss [xcx].D3TEXVERTEX.r4X, xmm0
        movss xmm0, r4Cos
        mulss xmm0, $CReal4(14000.0)                    ;The same
        addss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
        movss [xcx].D3TEXVERTEX.r4Z, xmm0
        m2m [xcx].D3TEXVERTEX.r4Y, r4Y0, eax
        .if ebx == 1 || ebx == 2
          m2m [xcx].D3TEXVERTEX.r4Y, r4Y1, eax
        .endif
        inc ebx
      .endw
      OCall xsi.AddQuad, xdi, TEX_PLAIN, r4Lower, r4Upper
      inc dSide
    .endw
    inc dRing
  .endw

  ;Dark land around the city
  SkyColor 0.10, 0.12, 0.16
  xor ebx, ebx
  .while ebx < LAND_SIDES*LAND_SIDES
    mov eax, ebx
    xor edx, edx
    mov ecx, LAND_SIDES
    div ecx
    mov dSide, eax
    mov dRing, edx
    for Corner, <0, 1, 2, 3>
      mov eax, dRing
      mov ecx, dSide
      if Corner ge 2
        inc eax
      endif
      if (Corner eq 1) or (Corner eq 2)
        inc ecx
      endif
      sub eax, LAND_SIDES/2
      sub ecx, LAND_SIDES/2
      cvtsi2ss xmm0, eax
      mulss xmm0, $CReal4(500.0)                        ;Size of a piece of the land [m]
      addss xmm0, $CReal4(600.0)                        ;600, 420 = middle of the city
      movss [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4X, xmm0
      cvtsi2ss xmm0, ecx
      mulss xmm0, $CReal4(500.0)
      addss xmm0, $CReal4(420.0)
      movss [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4Z, xmm0
      m2m [xsi + Corner*sizeof(D3TEXVERTEX)].$Obj(DiskCity).Quad.r4Y, $CReal4(-6.0), eax ;Below the city
    endm
    OCall xsi.AddQuad, xdi, TEX_PLAIN, $CReal4(256.0), $CReal4(256.0)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.FindBlock
; Purpose:    Find the block of a node.
; Arguments:  Arg1: Number of the node.
; Return:     eax = number of the block, -1 if it has none.

Method DiskCity.FindBlock, uses xsi, dNode:DWORD
  SetObject xsi
  mov xcx, [xsi].pTree
  mov eax, dNode
  .if eax >= [xcx].$Obj(DiskTree).dNodes || [xsi].dBlocks == 0
    mov eax, -1
    ExitMethod
  .endif
  .if eax == [xsi].dRoot
    xor eax, eax
    ExitMethod
  .endif
  OCall xcx::DiskTree.GetNode, eax
  mov eax, [xax].DISKNODE.dBlock
  .if eax != 0 && eax < [xsi].dBlocks
    imul ecx, eax, sizeof CITYBLOCK
    add xcx, [xsi].pBlocks
    mov edx, [xcx].CITYBLOCK.dNode
    .if edx == dNode && [xcx].CITYBLOCK.dKind != KIND_REST
      ExitMethod
    .endif
  .endif
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.FindPlace
; Purpose:    Find the block that contains a node: its own one, the small files or a folder above.
; Arguments:  Arg1: Number of the node.
; Return:     eax = number of the block.

Method DiskCity.FindPlace, uses xbx xdi xsi, dNode:DWORD
  local dParent:DWORD, dBlock:DWORD

  SetObject xsi
  .while TRUE
    OCall xsi.FindBlock, dNode
    .break .if eax != -1
    mov xcx, [xsi].pTree
    mov eax, dNode
    .if eax == 0 || eax >= [xcx].$Obj(DiskTree).dNodes
      xor eax, eax
      .break
    .endif
    OCall xcx::DiskTree.GetNode, eax
    m2m dParent, [xax].DISKNODE.dParent, ecx
    OCall xsi.FindBlock, dParent
    .if eax != -1
      mov dBlock, eax
      xor ebx, ebx
      mov xdi, [xsi].pBlocks
      .while ebx < [xsi].dBlocks
        mov eax, [xdi].CITYBLOCK.dNode
        .if [xdi].CITYBLOCK.dKind == KIND_REST && eax == dParent
          mov dBlock, ebx
          .break
        .endif
        add xdi, sizeof CITYBLOCK
        inc ebx
      .endw
      mov eax, dBlock
      .break
    .endif
    m2m dNode, dParent, eax
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Flush
; Purpose:    Give the collected quads to the camera.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: TEX_xxx.
; Return:     Nothing.

Method DiskCity.Flush, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), dTex:DWORD
  local dVerts:DWORD, dTris:DWORD, pTexture:POINTER

  SetObject xsi
  mov eax, dTex
  m2m pTexture, [xsi + sizeof(POINTER)*xax].$Obj(DiskCity).pTextures, xcx
  imul eax, dTex, sizeof CITYBATCH
  lea xbx, [xsi].Batches
  add xbx, xax
  mov eax, [xbx].CITYBATCH.dQuads
  .if eax != 0
    add eax, eax
    mov dTris, eax
    add eax, eax
    mov dVerts, eax
    mov xdi, pCam
    OCall xdi::D3RasterCamera.DrawMesh, [xbx].CITYBATCH.pCorners, dVerts, [xsi].pIndices, dTris, pTexture
    mov [xbx].CITYBATCH.dQuads, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.GroundAt
; Purpose:    Get the height of the highest district at a place.
; Arguments:  Arg1: x.
;             Arg2: z.
; Return:     xmm0 = height.

Method DiskCity.GroundAt, uses xsi, r4X:REAL4, r4Z:REAL4
  SetObject xsi
  xorps xmm0, xmm0
  movss xmm1, r4X
  movss xmm2, r4Z
  mov xcx, [xsi].pBlocks
  mov eax, [xsi].dBlocks
  .while eax != 0
    .if [xcx].CITYBLOCK.dKind == KIND_DISTRICT
      comiss xmm1, [xcx].CITYBLOCK.Now_.r4X0
      jb @F
      comiss xmm2, [xcx].CITYBLOCK.Now_.r4Z0
      jb @F
      comiss xmm1, [xcx].CITYBLOCK.Now_.r4X1
      ja @F
      comiss xmm2, [xcx].CITYBLOCK.Now_.r4Z1
      ja @F
      maxss xmm0, [xcx].CITYBLOCK.Now_.r4Y1
    @@:
    .endif
    add xcx, sizeof CITYBLOCK
    dec eax
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> DiskTree.
; Return:     Nothing. pBlocks = NULL if it failed.

Method DiskCity.Init, uses xbx xdi xsi, pOwner:POINTER, pDiskTree:$ObjPtr(DiskTree)
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pTree, pDiskTree, xax
  mov [xsi].pOldBlocks, $invoke(VirtualAlloc, NULL, CITY_BLOCKS*sizeof(CITYBLOCK), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  mov [xsi].pIndices, $invoke(VirtualAlloc, NULL, CITY_QUADS*(6*2 + TEX_COUNT*4*sizeof(D3TEXVERTEX)) + 64, \
                                            MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
  .if xax == NULL || [xsi].pOldBlocks == NULL
    ExitMethod
  .endif
  mov xdi, xax
  lea xcx, [xax + CITY_QUADS*6*2]                       ;Divisible by 16
  lea xbx, [xsi].Batches
  mov [xbx].CITYBATCH.pCorners, xcx
  xor ecx, ecx
  .while ecx < 4*CITY_QUADS
    for Item, <0, 1, 2, 0, 2, 3>
      lea eax, [xcx + Item]
      mov WORD ptr [xdi], ax
      add xdi, 2
    endm
    add ecx, 4
  .endw
  mov [xsi].pBlocks, $invoke(VirtualAlloc, NULL, CITY_BLOCKS*sizeof(CITYBLOCK), MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Move
; Purpose:    Move the blocks to their places.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method DiskCity.Move, uses xbx xsi, r4Time:REAL4
  local r4Part:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4Clock
  addss xmm0, r4Time
  movss [xsi].r4Clock, xmm0
  .if [xsi].r4Moving != 0
    ;Part of the rest of the way
    movss xmm0, r4Time
    addss xmm0, xmm0
    addss xmm0, r4Time
    divss xmm0, [xsi].r4Moving
    minss xmm0, r4MtOne
    movss r4Part, xmm0
    CountDown [xsi].r4Moving, r4Time
    .if [xsi].r4Moving == 0
      m2m r4Part, r4MtOne, eax
    .endif
    mov xcx, [xsi].pBlocks
    mov eax, [xsi].dBlocks
    .while eax != 0
      movss xmm3, r4Part
      shufps xmm3, xmm3, 0
      movups xmm0, OWORD ptr [xcx].CITYBLOCK.Now_.r4X0
      movups xmm1, OWORD ptr [xcx].CITYBLOCK.Goal.r4X0
      subps xmm1, xmm0
      mulps xmm1, xmm3
      addps xmm0, xmm1
      movups OWORD ptr [xcx].CITYBLOCK.Now_.r4X0, xmm0
      for Item, <r4Y0, r4Y1>
        movss xmm0, [xcx].CITYBLOCK.Now_.Item
        movss xmm1, [xcx].CITYBLOCK.Goal.Item
        subss xmm1, xmm0
        mulss xmm1, xmm3
        addss xmm0, xmm1
        movss [xcx].CITYBLOCK.Now_.Item, xmm0
      endm
      add xcx, sizeof CITYBLOCK
      dec eax
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.NewBlock
; Purpose:    Add a block to the list.
; Arguments:  Arg1: Number of the node.
;             Arg2: KIND_xxx.
;             Arg3: Depth.
; Return:     xax -> CITYBLOCK. The list always has a free place, see CITY_BLOCKS.

Method DiskCity.NewBlock, uses xsi, dNode:DWORD, dKind:DWORD, dDepth:DWORD
  SetObject xsi
  imul eax, [xsi].dBlocks, sizeof CITYBLOCK
  add xax, [xsi].pBlocks
  inc [xsi].dBlocks
  m2m [xax].CITYBLOCK.dNode, dNode, ecx
  m2m [xax].CITYBLOCK.dKind, dKind, ecx
  m2m [xax].CITYBLOCK.dLevel, dDepth, ecx
  m2z [xax].CITYBLOCK.dRest
  m2z DWORD ptr [xax].CITYBLOCK.qRest[0]
  m2z DWORD ptr [xax].CITYBLOCK.qRest[4]
  m2z [xax].CITYBLOCK.bLit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.NodeColor
; Purpose:    Get the color of a file or folder: type or age.
; Arguments:  Arg1: Number of the node.
; Return:     xax -> CITYCOLOR.

Method DiskCity.NodeColor, uses xdi xsi, dNode:DWORD
  SetObject xsi
  mov xax, [xsi].pTree
  OCall xax::DiskTree.GetNode, dNode
  mov xdi, xax
  .if [xdi].DISKNODE.dFlags & (NODE_LOCKED or NODE_LINK)
    lea xcx, LockedColor
    .if [xsi].bContrast != FALSE
      lea xcx, LockedContrast
    .endif
  .elseif [xsi].dColorMode == COLOR_AGE
    mov eax, DWORD ptr [xdi].DISKNODE.qTime[4]
    .if eax == 0
      lea xcx, FolderColor                              ;Empty folder
      .if [xsi].bContrast != FALSE
        lea xcx, FolderContrast
      .endif
    .else
      invoke CitySize, addr [xdi].DISKNODE.qTime
      mulss xmm0, r4CtDay
      movss xmm1, [xsi].r4Today
      subss xmm1, xmm0
      xor eax, eax
      lea xdx, AgeDays
      .while eax < 4
        comiss xmm1, REAL4 ptr [xdx + 4*xax]
        .break .if CARRY?
        inc eax
      .endw
      imul eax, eax, sizeof CITYCOLOR
      lea xcx, AgeColors
      .if [xsi].bContrast != FALSE
        lea xcx, AgeContrast
      .endif
      add xcx, xax
    .endif
  .elseif [xdi].DISKNODE.dFlags & NODE_FOLDER
    lea xcx, FolderColor
    .if [xsi].bContrast != FALSE
      lea xcx, FolderContrast
    .endif
  .else
    mov eax, [xdi].DISKNODE.dFlags
    shr eax, 8
    and eax, 0FFh
    imul eax, eax, sizeof CITYCOLOR
    lea xcx, TypeColors
    .if [xsi].bContrast != FALSE
      lea xcx, TypeContrast
    .endif
    add xcx, xax
  .endif
  mov xax, xcx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DiskCity.Pick
; Purpose:    Find the block below a point of the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: x.
;             Arg3: y.
; Return:     eax = number of the block, -1 = none. Hit = point, without a block a point far away.

PickAxis macro AxisName:req, From_:req, To_:req         ;;xmm4 = entry, xmm5 = exit
  movss xmm0, [xbx].CITYBLOCK.Now_.From_
  subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.AxisName
  mulss xmm0, Inverse.AxisName
  movss xmm1, [xbx].CITYBLOCK.Now_.To_
  subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.AxisName
  mulss xmm1, Inverse.AxisName
  movss xmm2, xmm0
  minss xmm2, xmm1
  maxss xmm0, xmm1
  maxss xmm4, xmm2
  minss xmm5, xmm0
endm

Method DiskCity.Pick, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), sdX:SDWORD, sdY:SDWORD
  local Ray:D3Vector, Inverse:D3Vector, r4Across:REAL4, r4Up:REAL4, r4Nearest:REAL4, dBest:DWORD, dIndex:DWORD

  SetObject xsi
  mov xdi, pCam
  cvtsi2ss xmm0, sdX
  addss xmm0, xmm0
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeX
  subss xmm0, xmm1
  cvtsi2ss xmm2, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm0, xmm2
  mulss xmm0, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Across, xmm0
  cvtsi2ss xmm0, sdY
  addss xmm0, xmm0
  subss xmm2, xmm0
  cvtsi2ss xmm1, [xdi].$Obj(D3RasterCamera).dSizeY
  divss xmm2, xmm1
  mulss xmm2, [xdi].$Obj(D3RasterCamera).r4ViewTan
  movss r4Up, xmm2
  VMad Ray, [xdi].$Obj(D3RasterCamera).VectronZ.Vt, [xdi].$Obj(D3RasterCamera).VectronX.Vt, r4Across
  VMad Ray, Ray, [xdi].$Obj(D3RasterCamera).VectronY.Vt, r4Up
  VNormal Ray
  for Item, <r4X, r4Y, r4Z>
    movss xmm0, Ray.Item
    movss xmm1, xmm0
    andps xmm1, OWORD ptr Mt16Abs
    comiss xmm1, r4MtTiny
    .if CARRY?
      movss xmm0, r4MtTiny
    .endif
    movss xmm1, r4MtOne
    divss xmm1, xmm0
    movss Inverse.Item, xmm1
  endm

  m2m r4Nearest, $CReal4(5000.0), eax                   ;Longest way [m], more than the farthest view
  mov dBest, -1
  mov dIndex, 0
  mov xbx, [xsi].pBlocks
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBlocks
    xorps xmm4, xmm4
    movss xmm5, r4CtBig
    PickAxis r4X, r4X0, r4X1
    PickAxis r4Y, r4Y0, r4Y1
    PickAxis r4Z, r4Z0, r4Z1
    comiss xmm5, xmm4
    .if !CARRY?
      .if dBest == -1
        jmp @F
      .endif
      comiss xmm4, r4Nearest
      .if CARRY?
      @@:
        movss r4Nearest, xmm4
        m2m dBest, dIndex, eax
      .endif
    .endif
    add xbx, sizeof CITYBLOCK
    inc dIndex
  .endw
  m2m [xsi].r4HitWay, r4Nearest, eax
  VMad [xsi].Hit, [xdi].$Obj(D3RasterCamera).Displacement, Ray, r4Nearest
  mov eax, dBest
MethodEnd
