; ==================================================================================================
; Title:      D3RasterCamera.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Purpose:    ObjAsm D3Engine camera that draws textured triangles by software.
; Notes:      Version C.1.3, December 2026
;               - Light calculated for each pixel, no longer for groups of 4 pixels.
;             Version C.1.2, December 2026
;               - Haze added (r4HazeEnd, r4HazeStart, r4HazeLimit, dHazeColor).
;             Version C.1.1, December 2026
;               - dClosedObjects added.
;             Version C.1.0, December 2026
;               - Initial release.
;             - D3RasterCamera is a D3Camera. Move sets its orientation and position. Instead of a
;               list of sorted triangles for GDI, it fills a 32 bit DIB with its own rasterizer:
;               depth buffer, perspective correct bilinear textures with mipmaps, colored light per
;               vertex and near plane clipping. The picture is copied to the window with BitBlt.
;             - Coordinates: x to the right, y up, z forward. Front faces are clockwise on screen.
;             - A frame: Move, BeginScene, DrawMesh / DrawObject ..., EndScene. The draw methods
;               only collect triangles, EndScene draws them. The picture is divided into bands of
;               rows, that are drawn by several threads.
;             - Light values: 256 = texture color unchanged, 512 = double brightness.
;             - Textures: D3CreateTexture makes one from a HBITMAP. Release it with VirtualFree.
;             - Needs D3Engine, a CPU with SSE2 and a program with fMath.inc.
; ==================================================================================================


D3R_MAX_TRIS        equ   32768                         ;Triangles per frame
D3R_MAX_VERTS       equ   4096                          ;Vertices per mesh
D3R_MAX_THREADS     equ   16                            ;Including the calling thread
D3R_MAX_MIPS        equ   10                            ;Largest texture: 512 x 512
D3R_BAND_ROWS       equ   16                            ;Rows of a band

;Flags of a triangle
D3R_TWO_SIDED       equ   1

; ==================================================================================================
;    Structures
; ==================================================================================================

;Vertex of a mesh. Light1 is constant, Light2 is multiplied with r4Layer2 of the camera.
D3TEXVERTEX struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4U           REAL4     ?
  r4B1          REAL4     ?
  r4G1          REAL4     ?
  r4R1          REAL4     ?
  r4V           REAL4     ?
  r4B2          REAL4     ?
  r4G2          REAL4     ?
  r4R2          REAL4     ?
  r4Unused      REAL4     ?
D3TEXVERTEX ends
PD3TEXVERTEX typedef ptr D3TEXVERTEX

;Vertex after the transformation. All rows are aligned to 16 bytes.
D3VIEWVERTEX struc
  r4Xv          REAL4     ?                             ;Position in the camera system
  r4Yv          REAL4     ?
  r4Zv          REAL4     ?
  r4Wv          REAL4     ?
  r4Lit         REAL4     4 dup(?)                      ;Light: blue, green, red
  r4Tu          REAL4     ?                             ;Texture coordinates
  r4Tv          REAL4     ?
  dInside       DWORD     ?                             ;TRUE if in front of the near plane
  dUnused       DWORD     ?
  r4Sx          REAL4     ?                             ;Position on the screen
  r4Sy          REAL4     ?
  dUnused2      DWORD     2 dup(?)
  r4Iz          REAL4     ?                             ;1/z, u/z, v/z
  r4Uz          REAL4     ?
  r4Vz          REAL4     ?
  r4Zero        REAL4     ?
  r4LitZ        REAL4     4 dup(?)                      ;Light/z
D3VIEWVERTEX ends
PD3VIEWVERTEX typedef ptr D3VIEWVERTEX

;One size of a texture
D3MIP struc
  r4Scale       REAL4     4 dup(?)                      ;Size*128
  dWrap         DWORD     4 dup(?)                      ;Size - 1
  wStep         WORD      8 dup(?)                      ;1, Size + 1
  pTexels       POINTER   ?                             ;(Size + 1) x (Size + 1) pixels
  xRowBytes     XWORD     ?
if TARGET_BITNESS eq 32
  dUnused       DWORD     2 dup(?)
endif
D3MIP ends

D3TEXTURE struc
  Mips          D3MIP     D3R_MAX_MIPS dup({})
  dMaxMip       DWORD     ?                             ;Index of the smallest size
  r4Area        REAL4     ?                             ;Size*Size of the largest one
  dUnused       DWORD     2 dup(?)
D3TEXTURE ends
PD3TEXTURE typedef ptr D3TEXTURE

;Triangle ready to be drawn: value = C + A*x + B*y
D3SCREENTRI struc
  r4GeoC        REAL4     4 dup(?)                      ;1/z, u/z, v/z
  r4GeoA        REAL4     4 dup(?)
  r4GeoB        REAL4     4 dup(?)
  r4LitC        REAL4     4 dup(?)                      ;Light/z
  r4LitA        REAL4     4 dup(?)
  r4LitB        REAL4     4 dup(?)
  r4OffIz       REAL4     4 dup(?)                      ;A*(0.5, 1.5, 2.5, 3.5)
  r4OffUz       REAL4     4 dup(?)
  r4OffVz       REAL4     4 dup(?)
  r4StepIz      REAL4     4 dup(?)                      ;A*4
  r4StepUz      REAL4     4 dup(?)
  r4StepVz      REAL4     4 dup(?)
  r4StepLit     REAL4     4 dup(?)
  r4LongX       REAL4     ?                             ;Edge from the top to the bottom
  r4LongY       REAL4     ?
  r4LongD       REAL4     ?
  dLongLeft     DWORD     ?
  r4Edge1X      REAL4     ?                             ;Edge from the top to the middle
  r4Edge1Y      REAL4     ?
  r4Edge1D      REAL4     ?
  r4MipFactor   REAL4     ?
  r4Edge2X      REAL4     ?                             ;Edge from the middle to the bottom
  r4Edge2Y      REAL4     ?
  r4Edge2D      REAL4     ?
  sdTop         SDWORD    ?                             ;First row
  sdMiddle      SDWORD    ?                             ;First row of the lower part
  sdBottom      SDWORD    ?                             ;First row below the triangle
  pTexture      POINTER   ?
if TARGET_BITNESS eq 32
  dUnused       DWORD     ?
endif
D3SCREENTRI ends

;Values of the frame, one block for the camera
D3FRAMEDATA struc
  r4M0          REAL4     4 dup(?)                      ;View matrix, columns
  r4M1          REAL4     4 dup(?)
  r4M2          REAL4     4 dup(?)
  r4M3          REAL4     4 dup(?)
  r4Lay2        REAL4     4 dup(?)
  r4HeadLit     REAL4     4 dup(?)
  r4FocalPix    REAL4     ?
  r4CenterX     REAL4     ?
  r4CenterY     REAL4     ?
  r4NearZ       REAL4     ?
  ClipVerts     D3VIEWVERTEX  2 dup({})
  TriVerts      D3VIEWVERTEX  3 dup({})
  WhiteTex      D3TEXTURE {}
D3FRAMEDATA ends

;Work area of a thread
D3RASTERCTX struc
  r4Iz4         REAL4     4 dup(?)
  r4Uz4         REAL4     4 dup(?)
  r4Vz4         REAL4     4 dup(?)
  r4Lz          REAL4     4 dup(?)
  r4DIz         REAL4     4 dup(?)
  r4DUz         REAL4     4 dup(?)
  r4DVz         REAL4     4 dup(?)
  r4DLz         REAL4     4 dup(?)
  r4LitAdd      REAL4     4 dup(?)                      ;Change of light/z per pixel
  r4Z4          REAL4     4 dup(?)
  r4One4        REAL4     4 dup(?)
  r4Bias4       REAL4     4 dup(?)
  dFrac4        DWORD     4 dup(?)
  dFull         DWORD     4 dup(?)
  dLeftCov      DWORD     16 dup(?)                     ;Coverage of the first group: x and 3
  dRightCov     DWORD     16 dup(?)                     ;Coverage of the last group: x and 3
  dCover        DWORD     4 dup(?)
  dLastCov      DWORD     4 dup(?)
  dDrawn        DWORD     4 dup(?)
  dFracU        DWORD     4 dup(?)
  dTexel        DWORD     4 dup(?)
  wLight        WORD      16 dup(?)                     ;4 colors of 4 pixels
  xDepthDelta   XWORD     ?                             ;Depth buffer - pixels
  pCamera       POINTER   ?
  dGroups       DWORD     ?
  dMaxLevel     DWORD     ?
  r4MipK        REAL4     ?
  r4Right       REAL4     ?                             ;Width of the picture
if TARGET_BITNESS eq 32
  dUnused       DWORD     2 dup(?)
endif
D3RASTERCTX ends

; ==================================================================================================
;    Object D3RasterCamera
; ==================================================================================================

Object D3RasterCamera, D3RasterCameraID, D3Camera
  VirtualMethod   BeginScene
  RedefineMethod  Done
  VirtualMethod   DrawMesh,         POINTER, DWORD, POINTER, DWORD, POINTER
  VirtualMethod   DrawObject,       $ObjPtr(D3Object), DWORD
  VirtualMethod   EndScene
  VirtualMethod   FillBox,          SDWORD, SDWORD, SDWORD, SDWORD, DWORD
  RedefineMethod  Init,             POINTER
  VirtualMethod   SetSize,          DWORD, DWORD
  VirtualMethod   Tint,             DWORD, DWORD

  DefineVariable  hDC,              HDC,        0       ;Contains the picture
  DefineVariable  hBmp,             HBITMAP,    0
  DefineVariable  hOldBmp,          HBITMAP,    0
  DefineVariable  pPixels,          POINTER,    NULL    ;Top row first, blue green red 0
  DefineVariable  pDepth,           POINTER,    NULL    ;1/z of each pixel (REAL4)
  DefineVariable  dSizeX,           DWORD,      0       ;Size of the picture
  DefineVariable  dSizeY,           DWORD,      0
  DefineVariable  dRowPixels,       DWORD,      0       ;Pixels per row in memory, multiple of 4
  DefineVariable  r4ViewTan,        REAL4,      0.57735 ;Tangent of the half vertical view angle
  DefineVariable  r4Layer2,         REAL4,      1.0     ;Factor of Light2
  DefineVariable  r4HeadB,          REAL4,      58.0    ;Light of the camera, color
  DefineVariable  r4HeadG,          REAL4,      72.0
  DefineVariable  r4HeadR,          REAL4,      82.0
  DefineVariable  r4HeadK,          REAL4,      0.4     ;Light of the camera, decrease with distance^2
  DefineVariable  dBackColor,       DWORD,      0
  DefineVariable  dClosedObjects,   DWORD,      FALSE   ;TRUE: DrawObject leaves out the back faces
  DefineVariable  dHazeColor,       DWORD,      00C0C0C0h ;The picture fades to this color in the distance
  DefineVariable  r4HazeStart,      REAL4,      0.0     ;Distance (z) without haze
  DefineVariable  r4HazeEnd,        REAL4,      0.0     ;Only haze from here, 0 = no haze at all
  DefineVariable  r4HazeLimit,      REAL4,      1.0e6   ;No haze from here: sky
  DefineVariable  dThreads,         DWORD,      0       ;Including the calling thread
  DefineVariable  dTriCount,        DWORD,      0       ;Triangles of the current frame

  Private
    DefineVariable  pFrameMem,      POINTER,    NULL    ;-> D3FRAMEDATA
    DefineVariable  pTriMem,        POINTER,    NULL    ;-> D3SCREENTRI[D3R_MAX_TRIS]
    DefineVariable  pVertMem,       POINTER,    NULL    ;-> D3VIEWVERTEX[D3R_MAX_VERTS]
    DefineVariable  pCtxMem,        POINTER,    NULL    ;-> D3RASTERCTX[D3R_MAX_THREADS]
    DefineVariable  hStart,         HANDLE,     0       ;Semaphore: a new picture has to be drawn
    DefineVariable  hReady,         HANDLE,     0       ;Event: the last thread has finished
    DefineVariable  hThreads,       HANDLE,     D3R_MAX_THREADS dup(0)
    DefineVariable  dNextBand,      DWORD,      0
    DefineVariable  dBusy,          DWORD,      0
    DefineVariable  dStop,          DWORD,      FALSE
  PrivateEnd
ObjectEnd

D3CreateTexture     proto :HBITMAP


; ==================================================================================================

if IMPLEMENT


.const
r4D3Eps         REAL4     1.0e-4                        ;Smallest area of a triangle [pixel^2 * 2]
r4D3One         REAL4     1.0
r4D3Half        REAL4     0.5
r4D3Haze        REAL4     128.0
r4D3Near        REAL4     0.05
r4D3Lum0        REAL4     0.35                          ;D3Objects: light of a face seen from the side
r4D3Lum1        REAL4     0.80
r4D3Scale       REAL4     0.00392157                    ;1/255
r4D3SunX        REAL4     0.36                          ;D3Objects: direction of the light
r4D3SunY        REAL4     0.80
r4D3SunZ        REAL4     -0.48

.code

; ==================================================================================================
;    Rasterizer
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      D3Texel2
; Purpose:    Bilinear filter and light of 2 pixels.
; Arguments:  Arg1: Index of the first pixel in the group (0 or 2).
;             Arg2-4: pshufd selectors: v fraction of the first and second pixel, u fractions.
; Note:       xsi -> Texels, xcx = bytes per row, xmm6 = v fractions, xmm7 = 0. Result: xmm0.

D3Texel2 macro First:req, SelV0:req, SelV1:req, SelU:req
  mov eax, [xbx].D3RASTERCTX.dTexel[4*First]
  lea xdx, [xsi + 4*xax]
  movq xmm0, QWORD ptr [xdx]                            ;Upper row, left and right texel
  movq xmm1, QWORD ptr [xdx + xcx]                      ;Lower row
  punpcklbw xmm0, xmm7
  punpcklbw xmm1, xmm7
  psubw xmm1, xmm0
  pshufd xmm2, xmm6, SelV0
  pmullw xmm1, xmm2
  psraw xmm1, 7
  paddw xmm0, xmm1

  mov eax, [xbx].D3RASTERCTX.dTexel[4*First + 4]
  lea xdx, [xsi + 4*xax]
  movq xmm1, QWORD ptr [xdx]
  movq xmm2, QWORD ptr [xdx + xcx]
  punpcklbw xmm1, xmm7
  punpcklbw xmm2, xmm7
  psubw xmm2, xmm1
  pshufd xmm3, xmm6, SelV1
  pmullw xmm2, xmm3
  psraw xmm2, 7
  paddw xmm1, xmm2

  movdqa xmm2, xmm0
  punpcklqdq xmm0, xmm1                                 ;Left texels of both pixels
  punpckhqdq xmm2, xmm1                                 ;Right texels
  psubw xmm2, xmm0
  pshufd xmm3, OWORD ptr [xbx].D3RASTERCTX.dFracU, SelU
  pmullw xmm2, xmm3
  psraw xmm2, 7
  paddw xmm0, xmm2
  psllw xmm0, 8
  pmulhuw xmm0, OWORD ptr [xbx + 8*First].D3RASTERCTX.wLight
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  D3RasterTri
; Purpose:    Draw the part of a triangle that lies in a band.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3RASTERCTX of the thread.
;             Arg3: -> D3SCREENTRI.
;             Arg4: First row of the band.
;             Arg5: First row below the band.
; Return:     Nothing.
; Note:       Changes xmm0-xmm7. A pixel is drawn if its center is inside. The edges are always
;             calculated from the upper vertex, so neighbours leave no gaps between them.

D3RasterTri proc uses xbx xdi xsi, pCam:POINTER, pCtx:POINTER, pTri:POINTER, sdFrom:SDWORD, sdTo:SDWORD
  local sdRow:SDWORD, r4Yc:REAL4

  mov xbx, pCtx
  mov xsi, pTri
  movaps xmm0, OWORD ptr [xsi].D3SCREENTRI.r4StepIz
  movaps xmm1, OWORD ptr [xsi].D3SCREENTRI.r4StepUz
  movaps xmm2, OWORD ptr [xsi].D3SCREENTRI.r4StepVz
  movaps xmm3, OWORD ptr [xsi].D3SCREENTRI.r4StepLit
  movaps OWORD ptr [xbx].D3RASTERCTX.r4DIz, xmm0
  movaps OWORD ptr [xbx].D3RASTERCTX.r4DUz, xmm1
  movaps OWORD ptr [xbx].D3RASTERCTX.r4DVz, xmm2
  movaps OWORD ptr [xbx].D3RASTERCTX.r4DLz, xmm3
  movaps xmm0, OWORD ptr [xsi].D3SCREENTRI.r4LitA
  movaps OWORD ptr [xbx].D3RASTERCTX.r4LitAdd, xmm0
  mov eax, [xsi].D3SCREENTRI.r4MipFactor
  mov [xbx].D3RASTERCTX.r4MipK, eax
  mov xcx, [xsi].D3SCREENTRI.pTexture
  mov eax, [xcx].D3TEXTURE.dMaxMip
  mov [xbx].D3RASTERCTX.dMaxLevel, eax

  mov eax, sdFrom
  .if eax < [xsi].D3SCREENTRI.sdTop
    mov eax, [xsi].D3SCREENTRI.sdTop
  .endif
  mov sdRow, eax
  mov eax, [xsi].D3SCREENTRI.sdBottom
  .if sdTo > eax
    mov sdTo, eax
  .endif

@@RowLoop:
  mov eax, sdRow
  cmp eax, sdTo
  jge @@Finished

  ;Left and right end of the row
  xorps xmm5, xmm5
  cvtsi2ss xmm0, eax
  addss xmm0, r4D3Half
  movss r4Yc, xmm0
  movss xmm1, xmm0
  subss xmm1, [xsi].D3SCREENTRI.r4LongY
  mulss xmm1, [xsi].D3SCREENTRI.r4LongD
  addss xmm1, [xsi].D3SCREENTRI.r4LongX
  .if eax < [xsi].D3SCREENTRI.sdMiddle
    subss xmm0, [xsi].D3SCREENTRI.r4Edge1Y
    mulss xmm0, [xsi].D3SCREENTRI.r4Edge1D
    addss xmm0, [xsi].D3SCREENTRI.r4Edge1X
  .else
    subss xmm0, [xsi].D3SCREENTRI.r4Edge2Y
    mulss xmm0, [xsi].D3SCREENTRI.r4Edge2D
    addss xmm0, [xsi].D3SCREENTRI.r4Edge2X
  .endif
  maxss xmm0, xmm5
  maxss xmm1, xmm5
  minss xmm0, [xbx].D3RASTERCTX.r4Right
  minss xmm1, [xbx].D3RASTERCTX.r4Right
  addss xmm0, r4D3Half
  addss xmm1, r4D3Half
  cvttss2si ecx, xmm1
  cvttss2si edi, xmm0
  .if [xsi].D3SCREENTRI.dLongLeft == FALSE
    xchg ecx, edi
  .endif
  cmp ecx, edi                                          ;ecx = first pixel, edi = pixel after the last
  jge @@NextRow

  ;Groups of 4 pixels
  mov edx, ecx
  and edx, 3
  shl edx, 4
  movaps xmm0, OWORD ptr [xbx + xdx].D3RASTERCTX.dLeftCov
  mov edx, edi
  and edx, 3
  shl edx, 4
  movaps xmm1, OWORD ptr [xbx + xdx].D3RASTERCTX.dRightCov
  and ecx, not 3
  lea eax, [xdi + 3]
  sub eax, ecx
  shr eax, 2
  mov [xbx].D3RASTERCTX.dGroups, eax
  .if eax == 1
    andps xmm0, xmm1
  .endif
  movaps OWORD ptr [xbx].D3RASTERCTX.dCover, xmm0
  movaps OWORD ptr [xbx].D3RASTERCTX.dLastCov, xmm1

  ;Values at the start of the row
  cvtsi2ss xmm4, ecx
  shufps xmm4, xmm4, 0
  movss xmm5, r4Yc
  shufps xmm5, xmm5, 0
  movaps xmm0, OWORD ptr [xsi].D3SCREENTRI.r4GeoA
  movaps xmm1, OWORD ptr [xsi].D3SCREENTRI.r4GeoB
  mulps xmm0, xmm4
  mulps xmm1, xmm5
  addps xmm1, OWORD ptr [xsi].D3SCREENTRI.r4GeoC
  addps xmm0, xmm1
  movaps xmm1, xmm0
  movaps xmm2, xmm0
  shufps xmm0, xmm0, 00000000b
  shufps xmm1, xmm1, 01010101b
  shufps xmm2, xmm2, 10101010b
  addps xmm0, OWORD ptr [xsi].D3SCREENTRI.r4OffIz
  addps xmm1, OWORD ptr [xsi].D3SCREENTRI.r4OffUz
  addps xmm2, OWORD ptr [xsi].D3SCREENTRI.r4OffVz
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Iz4, xmm0
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Uz4, xmm1
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Vz4, xmm2
  mulps xmm4, OWORD ptr [xsi].D3SCREENTRI.r4LitA
  mulps xmm5, OWORD ptr [xsi].D3SCREENTRI.r4LitB
  addps xmm4, xmm5
  addps xmm4, OWORD ptr [xsi].D3SCREENTRI.r4LitC
  movss xmm5, r4D3Half                                  ;Center of the pixel
  shufps xmm5, xmm5, 0
  mulps xmm5, OWORD ptr [xsi].D3SCREENTRI.r4LitA
  addps xmm4, xmm5
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Lz, xmm4

  mov xdx, pCam
  mov eax, sdRow
  imul eax, [xdx].$Obj(D3RasterCamera).dRowPixels
  add eax, ecx
  mov xdi, [xdx].$Obj(D3RasterCamera).pPixels
  lea xdi, [xdi + 4*xax]

  align ALIGN_CODE
@@GroupLoop:
  ;Depth test
  mov xdx, [xbx].D3RASTERCTX.xDepthDelta
  movaps xmm0, OWORD ptr [xbx].D3RASTERCTX.r4Iz4
  movaps xmm1, OWORD ptr [xdi + xdx]
  movaps xmm2, xmm1
  cmpltps xmm2, xmm0
  andps xmm2, OWORD ptr [xbx].D3RASTERCTX.dCover
  movmskps eax, xmm2
  test eax, eax
  jz @@NextGroup
  movaps OWORD ptr [xbx].D3RASTERCTX.dDrawn, xmm2
  bsf ecx, eax                                          ;First pixel to draw
  movaps xmm3, xmm0
  andps xmm3, xmm2
  andnps xmm2, xmm1
  orps xmm2, xmm3
  movaps OWORD ptr [xdi + xdx], xmm2

  ;z of each pixel
  movaps xmm1, OWORD ptr [xbx].D3RASTERCTX.r4One4
  divps xmm1, xmm0

  ;Light of each pixel = z*(light/z). Pixels that are not drawn may have useless values
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Z4, xmm1
  movaps xmm2, OWORD ptr [xbx].D3RASTERCTX.r4Lz
  movaps xmm3, OWORD ptr [xbx].D3RASTERCTX.r4LitAdd
  movaps xmm4, xmm1
  shufps xmm4, xmm4, 00000000b
  mulps xmm4, xmm2
  addps xmm2, xmm3
  movaps xmm5, xmm1
  shufps xmm5, xmm5, 01010101b
  mulps xmm5, xmm2
  addps xmm2, xmm3
  movaps xmm6, xmm1
  shufps xmm6, xmm6, 10101010b
  mulps xmm6, xmm2
  addps xmm2, xmm3
  movaps xmm7, xmm1
  shufps xmm7, xmm7, 11111111b
  mulps xmm7, xmm2
  cvtps2dq xmm4, xmm4
  cvtps2dq xmm5, xmm5
  cvtps2dq xmm6, xmm6
  cvtps2dq xmm7, xmm7
  packssdw xmm4, xmm5
  packssdw xmm6, xmm7
  pxor xmm0, xmm0
  pmaxsw xmm4, xmm0                                     ;Never negative
  pmaxsw xmm6, xmm0
  movdqa OWORD ptr [xbx].D3RASTERCTX.wLight[0], xmm4    ;Pixels 0 and 1
  movdqa OWORD ptr [xbx].D3RASTERCTX.wLight[16], xmm6   ;Pixels 2 and 3

  ;Size of the texture: half the binary logarithm of the texels per pixel
  movss xmm4, [xbx + 4*xcx].D3RASTERCTX.r4Z4
  movss xmm3, xmm4
  mulss xmm3, xmm3
  mulss xmm3, xmm4
  mulss xmm3, [xbx].D3RASTERCTX.r4MipK
  movd eax, xmm3
  sar eax, 23
  sub eax, 127
  sar eax, 1
  xor ecx, ecx
  cmp eax, ecx
  cmovl eax, ecx
  mov ecx, [xbx].D3RASTERCTX.dMaxLevel
  cmp eax, ecx
  cmovg eax, ecx
  shl eax, 6                                            ;sizeof D3MIP = 64
  mov xsi, pTri
  mov xsi, [xsi].D3SCREENTRI.pTexture
  add xsi, xax

  ;Texture coordinates: integer part and 7 bit fraction
  movaps xmm2, OWORD ptr [xbx].D3RASTERCTX.r4Uz4
  movaps xmm3, OWORD ptr [xbx].D3RASTERCTX.r4Vz4
  mulps xmm2, xmm1
  mulps xmm3, xmm1
  mulps xmm2, OWORD ptr [xsi].D3MIP.r4Scale
  mulps xmm3, OWORD ptr [xsi].D3MIP.r4Scale
  subps xmm2, OWORD ptr [xbx].D3RASTERCTX.r4Bias4
  subps xmm3, OWORD ptr [xbx].D3RASTERCTX.r4Bias4
  cvtps2dq xmm2, xmm2
  cvtps2dq xmm3, xmm3
  movdqa xmm4, xmm2
  movdqa xmm6, xmm3
  pand xmm4, OWORD ptr [xbx].D3RASTERCTX.dFrac4
  pand xmm6, OWORD ptr [xbx].D3RASTERCTX.dFrac4
  packssdw xmm4, xmm4
  packssdw xmm6, xmm6
  punpcklwd xmm4, xmm4
  punpcklwd xmm6, xmm6
  movdqa OWORD ptr [xbx].D3RASTERCTX.dFracU, xmm4
  psrad xmm2, 7
  psrad xmm3, 7
  pand xmm2, OWORD ptr [xsi].D3MIP.dWrap
  pand xmm3, OWORD ptr [xsi].D3MIP.dWrap
  pslld xmm3, 16
  por xmm2, xmm3
  pmaddwd xmm2, OWORD ptr [xsi].D3MIP.wStep
  movdqa OWORD ptr [xbx].D3RASTERCTX.dTexel, xmm2
  mov xcx, [xsi].D3MIP.xRowBytes
  mov xsi, [xsi].D3MIP.pTexels

  ;Colors
  pxor xmm7, xmm7
  D3Texel2 0, 00000000b, 01010101b, 01010000b
  movdqa xmm5, xmm0
  D3Texel2 2, 10101010b, 11111111b, 11111010b
  packuswb xmm5, xmm0
  movdqa xmm1, OWORD ptr [xbx].D3RASTERCTX.dDrawn
  pand xmm5, xmm1
  pandn xmm1, OWORD ptr [xdi]
  por xmm5, xmm1
  movdqa OWORD ptr [xdi], xmm5

@@NextGroup:
  dec [xbx].D3RASTERCTX.dGroups
  jz @@RowDone
  movaps xmm4, OWORD ptr [xbx].D3RASTERCTX.dFull
  .if [xbx].D3RASTERCTX.dGroups == 1
    movaps xmm4, OWORD ptr [xbx].D3RASTERCTX.dLastCov
  .endif
  movaps OWORD ptr [xbx].D3RASTERCTX.dCover, xmm4
  movaps xmm0, OWORD ptr [xbx].D3RASTERCTX.r4Iz4
  movaps xmm1, OWORD ptr [xbx].D3RASTERCTX.r4Uz4
  movaps xmm2, OWORD ptr [xbx].D3RASTERCTX.r4Vz4
  movaps xmm3, OWORD ptr [xbx].D3RASTERCTX.r4Lz
  addps xmm0, OWORD ptr [xbx].D3RASTERCTX.r4DIz
  addps xmm1, OWORD ptr [xbx].D3RASTERCTX.r4DUz
  addps xmm2, OWORD ptr [xbx].D3RASTERCTX.r4DVz
  addps xmm3, OWORD ptr [xbx].D3RASTERCTX.r4DLz
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Iz4, xmm0
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Uz4, xmm1
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Vz4, xmm2
  movaps OWORD ptr [xbx].D3RASTERCTX.r4Lz, xmm3
  add xdi, 16
  jmp @@GroupLoop

@@RowDone:
  mov xsi, pTri
@@NextRow:
  inc sdRow
  jmp @@RowLoop

@@Finished:
  ret
D3RasterTri endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3RasterHaze
; Purpose:    Mix the pixels of a band with the color of the haze: t = (z - Start)/(End - Start) from
;             0 to 1, part of the haze = t*(2 - t).
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: First pixel of the band.
;             Arg3: Number of pixels, multiple of 4.
; Return:     Nothing.
; Note:       Changes xmm0-xmm7.

D3RasterHaze proc uses xbx xdi xsi, pCam:POINTER, dFirst:DWORD, dCount:DWORD
  local r4Scale:REAL4, r4Limit:REAL4, r4First:REAL4

  mov xsi, pCam
  movss xmm0, [xsi].$Obj(D3RasterCamera).r4HazeEnd
  subss xmm0, [xsi].$Obj(D3RasterCamera).r4HazeStart
  movss xmm1, r4D3One
  divss xmm1, xmm0
  movss r4Scale, xmm1
  movss xmm1, r4D3One
  divss xmm1, [xsi].$Obj(D3RasterCamera).r4HazeLimit
  movss r4Limit, xmm1
  movss xmm0, [xsi].$Obj(D3RasterCamera).r4HazeStart
  maxss xmm0, r4D3Near
  movss xmm1, r4D3One
  divss xmm1, xmm0
  movss r4First, xmm1
  mov eax, dFirst
  mov xdi, [xsi].$Obj(D3RasterCamera).pPixels
  lea xdi, [xdi + 4*xax]
  mov xdx, [xsi].$Obj(D3RasterCamera).pDepth
  lea xdx, [xdx + 4*xax]
  sub xdx, xdi
  mov ecx, dCount
  shr ecx, 2
  movss xmm5, r4D3One
  shufps xmm5, xmm5, 0
  movss xmm6, [xsi].$Obj(D3RasterCamera).r4HazeStart
  shufps xmm6, xmm6, 0
  movss xmm7, r4Limit
  shufps xmm7, xmm7, 0
  .while ecx != 0
    movaps xmm0, OWORD ptr [xdi + xdx]                  ;1/z
    movaps xmm4, xmm7
    cmpltps xmm4, xmm0                                  ;Nearer than the limit
    movss xmm1, r4First
    shufps xmm1, xmm1, 0
    cmpnleps xmm1, xmm0                                 ;Behind the start of the haze
    andps xmm4, xmm1
    movmskps eax, xmm4
    .if eax == 0                                        ;Many pixels: no division
      add xdi, 16
      dec ecx
      .continue
    .endif
    movaps xmm1, xmm5
    divps xmm1, xmm0
    subps xmm1, xmm6
    movss xmm2, r4Scale
    shufps xmm2, xmm2, 0
    mulps xmm1, xmm2
    minps xmm1, xmm5
    xorps xmm3, xmm3
    maxps xmm1, xmm3                                    ;t
    andps xmm1, xmm4
    movaps xmm2, xmm5
    addps xmm2, xmm5
    subps xmm2, xmm1
    mulps xmm1, xmm2                                    ;t*(2 - t)
    movss xmm2, r4D3Haze
    shufps xmm2, xmm2, 0
    mulps xmm1, xmm2
    cvtps2dq xmm1, xmm1                                 ;0..128
    pcmpeqd xmm3, xmm1
    pmovmskb eax, xmm3
    .if eax != 0FFFFh
      packssdw xmm1, xmm1
      punpcklwd xmm1, xmm1                              ;2 WORDs per pixel
      movdqa xmm0, OWORD ptr [xdi]
      pxor xmm4, xmm4
      movd xmm3, [xsi].$Obj(D3RasterCamera).dHazeColor
      punpcklbw xmm3, xmm4
      punpcklqdq xmm3, xmm3
      movdqa xmm2, xmm0
      punpcklbw xmm0, xmm4                              ;Pixels 0 and 1
      punpckhbw xmm2, xmm4                              ;Pixels 2 and 3
      movdqa xmm4, xmm3
      psubw xmm3, xmm0
      psubw xmm4, xmm2
      movdqa OWORD ptr [xdi], xmm2                      ;Free a register
      pshufd xmm2, xmm1, 01010000b
      pmullw xmm3, xmm2
      psraw xmm3, 7
      paddw xmm0, xmm3
      pshufd xmm2, xmm1, 11111010b
      pmullw xmm4, xmm2
      psraw xmm4, 7
      paddw xmm4, OWORD ptr [xdi]
      packuswb xmm0, xmm4
      movdqa OWORD ptr [xdi], xmm0
    .endif
    add xdi, 16
    dec ecx
  .endw
  ret
D3RasterHaze endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3RasterBands
; Purpose:    Draw bands of the picture until all of them are done.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3RASTERCTX of the thread.
; Return:     Nothing.

D3RasterBands proc uses xbx xdi xsi, pCam:POINTER, pCtx:POINTER
  local sdFrom:SDWORD, sdTo:SDWORD, dCount:DWORD
if TARGET_BITNESS eq 64
  local bSave6[16]:BYTE, bSave7[16]:BYTE
  movups OWORD ptr bSave6, xmm6                         ;Must be preserved in 64 bit
  movups OWORD ptr bSave7, xmm7
endif

  mov xsi, pCam
  .while TRUE
    mov eax, 1
    lock xadd [xsi].$Obj(D3RasterCamera).dNextBand, eax
    imul eax, eax, D3R_BAND_ROWS
    .break .if eax >= [xsi].$Obj(D3RasterCamera).dSizeY
    mov sdFrom, eax
    add eax, D3R_BAND_ROWS
    .if eax > [xsi].$Obj(D3RasterCamera).dSizeY
      mov eax, [xsi].$Obj(D3RasterCamera).dSizeY
    .endif
    mov sdTo, eax

    ;Clear pixels and depth
    sub eax, sdFrom
    imul eax, [xsi].$Obj(D3RasterCamera).dRowPixels
    mov dCount, eax
    mov ebx, sdFrom
    imul ebx, [xsi].$Obj(D3RasterCamera).dRowPixels
    mov xdi, [xsi].$Obj(D3RasterCamera).pPixels
    lea xdi, [xdi + 4*xbx]
    mov ecx, dCount
    mov eax, [xsi].$Obj(D3RasterCamera).dBackColor
    rep stosd
    mov xdi, [xsi].$Obj(D3RasterCamera).pDepth
    lea xdi, [xdi + 4*xbx]
    mov ecx, dCount
    xor eax, eax
    rep stosd

    ;Triangles
    mov ebx, [xsi].$Obj(D3RasterCamera).dTriCount
    mov xdi, [xsi].$Obj(D3RasterCamera).pTriMem
    .while ebx != 0
      mov eax, sdTo
      mov ecx, sdFrom
      .if [xdi].D3SCREENTRI.sdTop < eax && [xdi].D3SCREENTRI.sdBottom > ecx
        invoke D3RasterTri, xsi, pCtx, xdi, sdFrom, sdTo
      .endif
      add xdi, sizeof D3SCREENTRI
      dec ebx
    .endw
    .if [xsi].$Obj(D3RasterCamera).r4HazeEnd != 0
      mov ebx, sdFrom
      imul ebx, [xsi].$Obj(D3RasterCamera).dRowPixels
      invoke D3RasterHaze, xsi, ebx, dCount
    .endif
  .endw

if TARGET_BITNESS eq 64
  movups xmm6, OWORD ptr bSave6
  movups xmm7, OWORD ptr bSave7
endif
  ret
D3RasterBands endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3RasterThread
; Purpose:    Thread that helps to draw the pictures.
; Arguments:  Arg1: -> D3RASTERCTX.
; Return:     eax = 0.

D3RasterThread proc uses xbx xsi, pCtx:POINTER
  mov xsi, pCtx
  mov xbx, [xsi].D3RASTERCTX.pCamera
  .while TRUE
    invoke WaitForSingleObject, [xbx].$Obj(D3RasterCamera).hStart, INFINITE
    .break .if eax != WAIT_OBJECT_0 || [xbx].$Obj(D3RasterCamera).dStop != FALSE
    invoke D3RasterBands, xbx, xsi
    lock dec [xbx].$Obj(D3RasterCamera).dBusy
    .if ZERO?
      invoke SetEvent, [xbx].$Obj(D3RasterCamera).hReady
    .endif
  .endw
  xor eax, eax
  ret
D3RasterThread endp

; ==================================================================================================
;    Geometry
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  D3ProjectVertex
; Purpose:    Calculate the screen values of a vertex from View, Lit, Tu and Tv.
; Arguments:  Arg1: -> D3VIEWVERTEX, xcx.
;             Arg2: -> D3FRAMEDATA, xdx.
; Return:     Nothing.
; Note:       Changes xmm0-xmm3 only.

D3ProjectVertex proc pVertex:POINTER, pFrameData:POINTER
  ?mov ecx, pVertex
  ?mov edx, pFrameData
  movss xmm0, [xcx].D3VIEWVERTEX.r4Zv
  xor eax, eax
  comiss xmm0, [xdx].D3FRAMEDATA.r4NearZ
  .if !CARRY?
    movss xmm1, r4D3One
    divss xmm1, xmm0                                    ;xmm1 = 1/z
    movss xmm2, [xcx].D3VIEWVERTEX.r4Xv
    movss xmm3, [xcx].D3VIEWVERTEX.r4Yv
    mulss xmm2, [xdx].D3FRAMEDATA.r4FocalPix
    mulss xmm3, [xdx].D3FRAMEDATA.r4FocalPix
    mulss xmm2, xmm1
    mulss xmm3, xmm1
    addss xmm2, [xdx].D3FRAMEDATA.r4CenterX
    movss xmm0, [xdx].D3FRAMEDATA.r4CenterY
    subss xmm0, xmm3
    movss [xcx].D3VIEWVERTEX.r4Sx, xmm2
    movss [xcx].D3VIEWVERTEX.r4Sy, xmm0
    movss xmm2, [xcx].D3VIEWVERTEX.r4Tu
    movss xmm3, [xcx].D3VIEWVERTEX.r4Tv
    mulss xmm2, xmm1
    mulss xmm3, xmm1
    movss [xcx].D3VIEWVERTEX.r4Iz, xmm1
    movss [xcx].D3VIEWVERTEX.r4Uz, xmm2
    movss [xcx].D3VIEWVERTEX.r4Vz, xmm3
    mov [xcx].D3VIEWVERTEX.r4Zero, eax
    shufps xmm1, xmm1, 0
    mulps xmm1, OWORD ptr [xcx].D3VIEWVERTEX.r4Lit
    movaps OWORD ptr [xcx].D3VIEWVERTEX.r4LitZ, xmm1
    inc eax
  .endif
  mov [xcx].D3VIEWVERTEX.dInside, eax
  ret
D3ProjectVertex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3TransformVertices
; Purpose:    Transform and light the vertices of a mesh.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3TEXVERTEX array.
;             Arg3: -> D3VIEWVERTEX array, result.
;             Arg4: Number of vertices.
; Return:     Nothing.

D3TransformVertices proc uses xbx xdi xsi, pCam:POINTER, pVerts:POINTER, pResult:POINTER, dCount:DWORD
  mov xsi, pVerts
  mov xax, pCam
  mov xdi, pResult
  mov xbx, [xax].$Obj(D3RasterCamera).pFrameMem
  .while dCount != 0
    movss xmm0, [xsi].D3TEXVERTEX.r4X
    movss xmm1, [xsi].D3TEXVERTEX.r4Y
    movss xmm2, [xsi].D3TEXVERTEX.r4Z
    shufps xmm0, xmm0, 0
    shufps xmm1, xmm1, 0
    shufps xmm2, xmm2, 0
    mulps xmm0, OWORD ptr [xbx].D3FRAMEDATA.r4M0
    mulps xmm1, OWORD ptr [xbx].D3FRAMEDATA.r4M1
    mulps xmm2, OWORD ptr [xbx].D3FRAMEDATA.r4M2
    addps xmm0, xmm1
    addps xmm0, xmm2
    addps xmm0, OWORD ptr [xbx].D3FRAMEDATA.r4M3
    movaps OWORD ptr [xdi].D3VIEWVERTEX.r4Xv, xmm0

    ;Light = Light1 + Light2*Layer2 + HeadLight/(1 + K*Distance^2). r4HeadLit[12] = K
    mulps xmm0, xmm0
    movhlps xmm1, xmm0
    addss xmm1, xmm0
    shufps xmm0, xmm0, 01010101b
    addss xmm1, xmm0
    mulss xmm1, [xbx].D3FRAMEDATA.r4HeadLit[12]
    addss xmm1, r4D3One
    movss xmm2, r4D3One
    divss xmm2, xmm1
    shufps xmm2, xmm2, 0
    mulps xmm2, OWORD ptr [xbx].D3FRAMEDATA.r4HeadLit
    movups xmm3, OWORD ptr [xsi].D3TEXVERTEX.r4B1
    movups xmm1, OWORD ptr [xsi].D3TEXVERTEX.r4B2
    mulps xmm1, OWORD ptr [xbx].D3FRAMEDATA.r4Lay2
    addps xmm2, xmm3
    addps xmm2, xmm1
    movaps OWORD ptr [xdi].D3VIEWVERTEX.r4Lit, xmm2

    mov eax, [xsi].D3TEXVERTEX.r4U
    mov [xdi].D3VIEWVERTEX.r4Tu, eax
    mov eax, [xsi].D3TEXVERTEX.r4V
    mov [xdi].D3VIEWVERTEX.r4Tv, eax
    invoke D3ProjectVertex, xdi, xbx
    add xsi, sizeof D3TEXVERTEX
    add xdi, sizeof D3VIEWVERTEX
    dec dCount
  .endw
  ret
D3TransformVertices endp

; --------------------------------------------------------------------------------------------------
; Macros for D3SetupTri

;Gradients of 4 values. xdx = offset of the values in D3VIEWVERTEX. D3SCREENTRI.r4OffIz, r4OffUz,
;r4OffVz and r4StepIz contain acy/area, aby/area, abx/area and acx/area.
D3Gradient macro Value:req, DstC:req, DstA:req, DstB:req
  movaps xmm4, OWORD ptr [xbx].D3VIEWVERTEX.Value
  movaps xmm0, OWORD ptr [xsi].D3VIEWVERTEX.Value
  movaps xmm1, OWORD ptr [xdi].D3VIEWVERTEX.Value
  subps xmm0, xmm4                                      ;;b - a
  subps xmm1, xmm4                                      ;;c - a
  movaps xmm2, xmm0
  movaps xmm3, xmm1
  mulps xmm0, OWORD ptr [xcx].D3SCREENTRI.r4OffIz
  mulps xmm1, OWORD ptr [xcx].D3SCREENTRI.r4OffUz
  subps xmm0, xmm1                                      ;;A
  mulps xmm3, OWORD ptr [xcx].D3SCREENTRI.r4OffVz
  mulps xmm2, OWORD ptr [xcx].D3SCREENTRI.r4StepIz
  subps xmm3, xmm2                                      ;;B
  movaps OWORD ptr [xcx].D3SCREENTRI.DstA, xmm0
  movaps OWORD ptr [xcx].D3SCREENTRI.DstB, xmm3
  movss xmm1, [xbx].D3VIEWVERTEX.r4Sx
  movss xmm2, [xbx].D3VIEWVERTEX.r4Sy
  shufps xmm1, xmm1, 0
  shufps xmm2, xmm2, 0
  mulps xmm0, xmm1
  mulps xmm3, xmm2
  subps xmm4, xmm0
  subps xmm4, xmm3
  movaps OWORD ptr [xcx].D3SCREENTRI.DstC, xmm4         ;;C
endm

;Offsets and step of one value
D3Offsets macro Shuffle:req, DstOff:req, DstStep:req
  movaps xmm0, OWORD ptr [xcx].D3SCREENTRI.r4GeoA
  shufps xmm0, xmm0, Shuffle
  movaps xmm1, xmm0
  mulps xmm0, xmm4
  mulps xmm1, xmm5
  movaps OWORD ptr [xcx].D3SCREENTRI.DstOff, xmm0
  movaps OWORD ptr [xcx].D3SCREENTRI.DstStep, xmm1
endm

;Row number of a height: eax = trunc(clamp(y, 0, dSizeY) + 0.5)
D3RowOf macro pVert:req
  movss xmm0, [pVert].D3VIEWVERTEX.r4Sy
  maxss xmm0, xmm2
  minss xmm0, xmm3
  addss xmm0, r4D3Half
  cvttss2si eax, xmm0
endm

;Start point and slope of an edge
D3EdgeOf macro pUpper:req, pLower:req, Edge:req
  movss xmm0, [pUpper].D3VIEWVERTEX.r4Sx
  movss xmm1, [pUpper].D3VIEWVERTEX.r4Sy
  movss [xcx].D3SCREENTRI.Edge&X, xmm0
  movss [xcx].D3SCREENTRI.Edge&Y, xmm1
  movss xmm2, [pLower].D3VIEWVERTEX.r4Sx
  movss xmm3, [pLower].D3VIEWVERTEX.r4Sy
  subss xmm2, xmm0
  subss xmm3, xmm1
  divss xmm2, xmm3
  movss [xcx].D3SCREENTRI.Edge&D, xmm2
endm

.const
align 4
r4D3OffTab      REAL4     0.5, 1.5, 2.5, 3.5
r4D3StepTab     REAL4     4.0, 4.0, 4.0, 4.0
r4D3LitTab      REAL4     0.5, 0.5, 0.5, 0.5
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  D3SetupTri
; Purpose:    Add a triangle to the list of the frame. All vertices are in front of the near plane.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2-4: -> D3VIEWVERTEX.
;             Arg5: -> D3TEXTURE.
;             Arg6: Flags, D3R_xxx.
; Return:     Nothing.

D3SetupTri proc uses xbx xdi xsi, pCam:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pTex:POINTER, dFlags:DWORD
  local r4Abx:REAL4, r4Aby:REAL4, r4Acx:REAL4, r4Acy:REAL4, r4Area2:REAL4

  mov xbx, pA
  mov xsi, pB
  mov xdi, pC
@@Again:
  movss xmm0, [xsi].D3VIEWVERTEX.r4Sx
  movss xmm1, [xsi].D3VIEWVERTEX.r4Sy
  movss xmm2, [xdi].D3VIEWVERTEX.r4Sx
  movss xmm3, [xdi].D3VIEWVERTEX.r4Sy
  subss xmm0, [xbx].D3VIEWVERTEX.r4Sx
  subss xmm1, [xbx].D3VIEWVERTEX.r4Sy
  subss xmm2, [xbx].D3VIEWVERTEX.r4Sx
  subss xmm3, [xbx].D3VIEWVERTEX.r4Sy
  movss r4Abx, xmm0
  movss r4Aby, xmm1
  movss r4Acx, xmm2
  movss r4Acy, xmm3
  mulss xmm0, xmm3
  mulss xmm1, xmm2
  subss xmm0, xmm1                                      ;Double area, positive if clockwise
  movss r4Area2, xmm0
  comiss xmm0, r4D3Eps
  .if CARRY?
    test dFlags, D3R_TWO_SIDED
    jz @@Exit
    and dFlags, not D3R_TWO_SIDED                       ;Only once
    xchg xsi, xdi
    jmp @@Again
  .endif

  ;Outside of the screen?
  mov xax, pCam
  cvtsi2ss xmm4, [xax].$Obj(D3RasterCamera).dSizeX
  xorps xmm5, xmm5
  movss xmm0, [xbx].D3VIEWVERTEX.r4Sx
  movss xmm1, xmm0
  minss xmm0, [xsi].D3VIEWVERTEX.r4Sx
  maxss xmm1, [xsi].D3VIEWVERTEX.r4Sx
  minss xmm0, [xdi].D3VIEWVERTEX.r4Sx
  maxss xmm1, [xdi].D3VIEWVERTEX.r4Sx
  comiss xmm0, xmm4
  jae @@Exit
  comiss xmm5, xmm1
  jae @@Exit

  mov ecx, [xax].$Obj(D3RasterCamera).dTriCount
  cmp ecx, D3R_MAX_TRIS
  jae @@Exit
  imul ecx, ecx, sizeof D3SCREENTRI
  add xcx, [xax].$Obj(D3RasterCamera).pTriMem

  ;Sort the vertices by height: pA, pB, pC = top, middle, bottom
  cvtsi2ss xmm3, [xax].$Obj(D3RasterCamera).dSizeY
  xorps xmm2, xmm2
  mov pA, xbx
  mov pB, xsi
  mov pC, xdi
  mov xax, xbx
  mov xdx, xsi
  movss xmm0, [xdx].D3VIEWVERTEX.r4Sy
  comiss xmm0, [xax].D3VIEWVERTEX.r4Sy
  .if CARRY?                                            ;b above a
    xchg xax, xdx
  .endif
  movss xmm0, [xdi].D3VIEWVERTEX.r4Sy
  comiss xmm0, [xdx].D3VIEWVERTEX.r4Sy
  .if CARRY?                                            ;c above the lower one
    mov pC, xdx
    mov xdx, xdi
    comiss xmm0, [xax].D3VIEWVERTEX.r4Sy
    .if CARRY?                                          ;c above the upper one
      xchg xax, xdx
    .endif
  .endif
  mov pA, xax
  mov pB, xdx

  ;Rows
  D3RowOf xdx
  mov [xcx].D3SCREENTRI.sdMiddle, eax
  mov xdx, pA
  D3RowOf xdx
  mov [xcx].D3SCREENTRI.sdTop, eax
  mov xdx, pC
  D3RowOf xdx
  mov [xcx].D3SCREENTRI.sdBottom, eax
  cmp eax, [xcx].D3SCREENTRI.sdTop
  je @@Exit

  ;Edges
  mov xax, pA
  D3EdgeOf xax, xdx, r4Long
  mov xdx, pB
  mov eax, [xcx].D3SCREENTRI.sdMiddle
  .if eax != [xcx].D3SCREENTRI.sdTop
    mov xax, pA
    D3EdgeOf xax, xdx, r4Edge1
  .endif
  mov eax, [xcx].D3SCREENTRI.sdMiddle
  .if eax != [xcx].D3SCREENTRI.sdBottom
    mov xax, pC
    D3EdgeOf xdx, xax, r4Edge2
  .endif
  movss xmm0, [xdx].D3VIEWVERTEX.r4Sy                   ;Long edge at the height of the middle vertex
  subss xmm0, [xcx].D3SCREENTRI.r4LongY
  mulss xmm0, [xcx].D3SCREENTRI.r4LongD
  addss xmm0, [xcx].D3SCREENTRI.r4LongX
  xor eax, eax
  comiss xmm0, [xdx].D3VIEWVERTEX.r4Sx
  setb al
  mov [xcx].D3SCREENTRI.dLongLeft, eax

  ;Texels per pixel = MipFactor*z^3
  movss xmm5, r4D3One
  divss xmm5, r4Area2                                   ;xmm5 = 1/area
  movss xmm0, [xsi].D3VIEWVERTEX.r4Tu
  movss xmm1, [xsi].D3VIEWVERTEX.r4Tv
  movss xmm2, [xdi].D3VIEWVERTEX.r4Tu
  movss xmm3, [xdi].D3VIEWVERTEX.r4Tv
  subss xmm0, [xbx].D3VIEWVERTEX.r4Tu
  subss xmm1, [xbx].D3VIEWVERTEX.r4Tv
  subss xmm2, [xbx].D3VIEWVERTEX.r4Tu
  subss xmm3, [xbx].D3VIEWVERTEX.r4Tv
  mulss xmm0, xmm3
  mulss xmm1, xmm2
  subss xmm0, xmm1
  mulss xmm0, xmm5
  mulss xmm0, [xbx].D3VIEWVERTEX.r4Iz
  mulss xmm0, [xsi].D3VIEWVERTEX.r4Iz
  mulss xmm0, [xdi].D3VIEWVERTEX.r4Iz
  mov xax, pTex
  mov [xcx].D3SCREENTRI.pTexture, xax
  mulss xmm0, [xax].D3TEXTURE.r4Area
  movd eax, xmm0
  and eax, 7FFFFFFFh
  mov [xcx].D3SCREENTRI.r4MipFactor, eax

  ;Gradients
  movss xmm0, r4Acy
  movss xmm1, r4Aby
  movss xmm2, r4Abx
  movss xmm3, r4Acx
  mulss xmm0, xmm5
  mulss xmm1, xmm5
  mulss xmm2, xmm5
  mulss xmm3, xmm5
  shufps xmm0, xmm0, 0
  shufps xmm1, xmm1, 0
  shufps xmm2, xmm2, 0
  shufps xmm3, xmm3, 0
  movaps OWORD ptr [xcx].D3SCREENTRI.r4OffIz, xmm0
  movaps OWORD ptr [xcx].D3SCREENTRI.r4OffUz, xmm1
  movaps OWORD ptr [xcx].D3SCREENTRI.r4OffVz, xmm2
  movaps OWORD ptr [xcx].D3SCREENTRI.r4StepIz, xmm3
  D3Gradient r4Iz, r4GeoC, r4GeoA, r4GeoB
  D3Gradient r4LitZ, r4LitC, r4LitA, r4LitB
  movups xmm4, OWORD ptr r4D3OffTab
  movups xmm5, OWORD ptr r4D3StepTab
  D3Offsets 00000000b, r4OffIz, r4StepIz
  D3Offsets 01010101b, r4OffUz, r4StepUz
  D3Offsets 10101010b, r4OffVz, r4StepVz
  movups xmm1, OWORD ptr r4D3LitTab                     ;Light: center of the pixel
  movaps xmm0, OWORD ptr [xcx].D3SCREENTRI.r4LitA
  mulps xmm1, xmm0
  mulps xmm0, xmm5
  addps xmm1, OWORD ptr [xcx].D3SCREENTRI.r4LitC
  movaps OWORD ptr [xcx].D3SCREENTRI.r4StepLit, xmm0
  movaps OWORD ptr [xcx].D3SCREENTRI.r4LitC, xmm1

  mov xax, pCam
  inc [xax].$Obj(D3RasterCamera).dTriCount
@@Exit:
  ret
D3SetupTri endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3ClipEdge
; Purpose:    Calculate the point where an edge crosses the near plane.
; Arguments:  Arg1: -> D3VIEWVERTEX, result.
;             Arg2: -> D3VIEWVERTEX in front of the near plane.
;             Arg3: -> D3VIEWVERTEX behind it.
;             Arg4: -> D3FRAMEDATA.
; Return:     Nothing.
; Note:       Always from the inner to the outer vertex: both triangles of an edge get the same point.

D3ClipEdge proc uses xdi xsi, pResult:POINTER, pInner:POINTER, pOuter:POINTER, pFrameData:POINTER
  mov xdi, pResult
  mov xsi, pInner
  mov xax, pOuter
  mov xdx, pFrameData
  movss xmm3, [xdx].D3FRAMEDATA.r4NearZ
  movss xmm1, [xax].D3VIEWVERTEX.r4Zv
  subss xmm3, [xsi].D3VIEWVERTEX.r4Zv
  subss xmm1, [xsi].D3VIEWVERTEX.r4Zv
  divss xmm3, xmm1
  shufps xmm3, xmm3, 0
  xor ecx, ecx
  .while ecx < 48                                       ;View, Lit, Tu and Tv
    movaps xmm0, OWORD ptr [xsi + xcx]
    movaps xmm1, OWORD ptr [xax + xcx]
    subps xmm1, xmm0
    mulps xmm1, xmm3
    addps xmm0, xmm1
    movaps OWORD ptr [xdi + xcx], xmm0
    add ecx, 16
  .endw
  mov eax, [xdx].D3FRAMEDATA.r4NearZ
  mov [xdi].D3VIEWVERTEX.r4Zv, eax
  invoke D3ProjectVertex, xdi, xdx
  ret
D3ClipEdge endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3EmitTri
; Purpose:    Clip a triangle at the near plane and add the result to the list of the frame.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2-4: -> D3VIEWVERTEX.
;             Arg5: -> D3TEXTURE.
;             Arg6: Flags, D3R_xxx.
; Return:     Nothing.

D3EmitTri proc uses xbx xdi xsi, pCam:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pTex:POINTER, dFlags:DWORD
  local pIn[4]:POINTER, pOut[5]:POINTER, pFrameData:POINTER, pClip:POINTER, dOut:DWORD

  mov xax, pA
  mov xcx, pB
  mov xdx, pC
  mov ebx, [xax].D3VIEWVERTEX.dInside
  add ebx, [xcx].D3VIEWVERTEX.dInside
  add ebx, [xdx].D3VIEWVERTEX.dInside
  .if ebx == 3
    invoke D3SetupTri, pCam, pA, pB, pC, pTex, dFlags
  .elseif ebx != 0
    mov pIn[0*sizeof(POINTER)], xax
    mov pIn[1*sizeof(POINTER)], xcx
    mov pIn[2*sizeof(POINTER)], xdx
    mov pIn[3*sizeof(POINTER)], xax
    mov xcx, pCam
    mov xcx, [xcx].$Obj(D3RasterCamera).pFrameMem
    mov pFrameData, xcx
    lea xcx, [xcx].D3FRAMEDATA.ClipVerts
    mov pClip, xcx
    mov dOut, 0
    xor ebx, ebx
    .while ebx < 3
      lea xax, pIn
      mov xsi, [xax + sizeof(POINTER)*xbx]
      mov xdi, [xax + sizeof(POINTER)*xbx + sizeof(POINTER)]
      .if [xsi].D3VIEWVERTEX.dInside != FALSE
        lea xax, pOut
        mov ecx, dOut
        mov [xax + sizeof(POINTER)*xcx], xsi
        inc dOut
      .endif
      mov eax, [xsi].D3VIEWVERTEX.dInside
      .if eax != [xdi].D3VIEWVERTEX.dInside
        .if eax == FALSE
          xchg xsi, xdi
        .endif
        invoke D3ClipEdge, pClip, xsi, xdi, pFrameData
        lea xax, pOut
        mov ecx, dOut
        mov xdx, pClip
        mov [xax + sizeof(POINTER)*xcx], xdx
        inc dOut
        add pClip, sizeof D3VIEWVERTEX
      .endif
      inc ebx
    .endw
    invoke D3SetupTri, pCam, pOut[0*sizeof(POINTER)], pOut[1*sizeof(POINTER)], pOut[2*sizeof(POINTER)], pTex, dFlags
    .if dOut == 4
      invoke D3SetupTri, pCam, pOut[0*sizeof(POINTER)], pOut[2*sizeof(POINTER)], pOut[3*sizeof(POINTER)], pTex, dFlags
    .endif
  .endif
  ret
D3EmitTri endp

; ==================================================================================================
;    Textures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  D3InitMip
; Purpose:    Fill a D3MIP structure.
; Arguments:  Arg1: -> D3MIP.
;             Arg2: Size of the picture, power of 2.
;             Arg3: -> Memory for (Size + 1)*(Size + 1) pixels.
; Return:     Nothing.

D3InitMip proc uses xdi, pMip:POINTER, dSize:DWORD, pMemory:POINTER
  mov xdi, pMip
  mov ecx, dSize
  mov eax, ecx
  shl eax, 7
  cvtsi2ss xmm0, eax
  shufps xmm0, xmm0, 0
  movups OWORD ptr [xdi].D3MIP.r4Scale, xmm0
  lea eax, [xcx - 1]
  movd xmm0, eax
  pshufd xmm0, xmm0, 0
  movdqu OWORD ptr [xdi].D3MIP.dWrap, xmm0
  lea eax, [xcx + 1]
  mov edx, eax
  shl eax, 16
  or eax, 1
  movd xmm0, eax
  pshufd xmm0, xmm0, 0
  movdqu OWORD ptr [xdi].D3MIP.wStep, xmm0
  shl edx, 2
  mov [xdi].D3MIP.xRowBytes, xdx
  m2m [xdi].D3MIP.pTexels, pMemory, xax
  ret
D3InitMip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3WrapMip
; Purpose:    Copy the first column and row behind the last ones. The filter reads them.
; Arguments:  Arg1: -> Pixels, (Size + 1) x (Size + 1).
;             Arg2: Size.
; Return:     Nothing.

D3WrapMip proc uses xdi xsi, pPixels:POINTER, dSize:DWORD
  mov xdx, pPixels
  mov ecx, dSize
  .while ecx != 0
    mov eax, [xdx]
    mov edi, dSize
    mov [xdx + 4*xdi], eax
    lea xdx, [xdx + 4*xdi + 4]
    dec ecx
  .endw
  mov xsi, pPixels
  mov xdi, xdx
  mov ecx, dSize
  inc ecx
  rep movsd
  ret
D3WrapMip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  D3CreateTexture
; Purpose:    Create a texture with all its smaller sizes from a bitmap.
; Arguments:  Arg1: Bitmap HANDLE. Width = height = 2, 4, 8 ... 512.
; Return:     xax -> D3TEXTURE or NULL if failed. Release it with VirtualFree.

D3CreateTexture proc uses xbx xdi xsi, hBitmap:HBITMAP
  local Bmp:BITMAP, Bmi:BITMAPINFOHEADER, hScreen:HDC, pTex:POINTER, pMem:POINTER
  local dSize:DWORD, dCols:DWORD, dRows:DWORD, xSrcRow:XWORD, dLevel:DWORD

  invoke GetObject, hBitmap, sizeof Bmp, addr Bmp
  mov eax, Bmp.bmWidth
  lea ecx, [xax - 1]
  test ecx, eax
  jnz @@Failed
  cmp eax, Bmp.bmHeight
  jne @@Failed
  cmp eax, 512
  ja @@Failed
  mov dSize, eax

  ;Structure and pixels: the sum of all (Size + 1)^2 is smaller than 2*(Size + 1)^2
  inc eax
  imul eax, eax
  shl eax, 3
  add eax, sizeof(D3TEXTURE) + 4096
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov pTex, xax
  test xax, xax
  jz @@Failed
  mov xbx, xax
  add xax, sizeof D3TEXTURE
  mov pMem, xax
  mov eax, dSize
  imul eax, eax
  cvtsi2ss xmm0, eax
  movss [xbx].D3TEXTURE.r4Area, xmm0

  ;Read the pixels, then insert the additional column from the last row to the first one
  invoke D3InitMip, xbx, dSize, pMem
  invoke MemZero, addr Bmi, sizeof Bmi
  mov Bmi.biSize, sizeof Bmi
  mov eax, dSize
  mov Bmi.biWidth, eax
  neg eax
  mov Bmi.biHeight, eax
  mov Bmi.biPlanes, 1
  mov Bmi.biBitCount, 32
  mov hScreen, $invoke(GetDC, 0)
  invoke GetDIBits, hScreen, hBitmap, 0, dSize, pMem, addr Bmi, DIB_RGB_COLORS
  mov ebx, eax
  invoke ReleaseDC, 0, hScreen
  .if ebx != dSize
    invoke VirtualFree, pTex, 0, MEM_RELEASE
    jmp @@Failed
  .endif
  std
  mov ebx, dSize
  .while ebx > 1
    dec ebx
    mov eax, dSize                                      ;Source: last pixel of row ebx
    mov ecx, ebx
    inc ecx
    imul eax, ecx
    dec eax
    mov xsi, pMem
    lea xsi, [xsi + 4*xax]
    add eax, ebx                                        ;Destination: 1 pixel more for each row
    mov xdi, pMem
    lea xdi, [xdi + 4*xax]
    mov ecx, dSize
    rep movsd
  .endw
  cld
  invoke D3WrapMip, pMem, dSize

  ;Each smaller size is the average of 2 x 2 pixels
  mov xbx, pTex
  mov dLevel, 0
  .while dSize > 1
    mov xsi, pMem
    mov eax, dSize
    inc eax
    lea xcx, [4*xax]
    mov xSrcRow, xcx
    imul eax, eax
    lea xdi, [xsi + 4*xax]
    mov pMem, xdi
    shr dSize, 1
    inc dLevel
    add xbx, sizeof D3MIP
    invoke D3InitMip, xbx, dSize, pMem
    pxor xmm5, xmm5
    mov eax, dSize
    mov dRows, eax
    .while dRows != 0
      mov eax, dSize
      mov dCols, eax
      mov xcx, xSrcRow
      .while dCols != 0
        movq xmm0, QWORD ptr [xsi]
        movq xmm1, QWORD ptr [xsi + xcx]
        punpcklbw xmm0, xmm5
        punpcklbw xmm1, xmm5
        paddw xmm0, xmm1
        pshufd xmm1, xmm0, 01001110b
        paddw xmm0, xmm1
        psrlw xmm0, 2
        packuswb xmm0, xmm0
        movd DWORD ptr [xdi], xmm0
        add xsi, 8
        add xdi, 4
        dec dCols
      .endw
      add xsi, 4                                        ;Additional column
      add xsi, xSrcRow                                  ;Second row
      add xdi, 4
      dec dRows
    .endw
    invoke D3WrapMip, pMem, dSize
  .endw
  mov xax, pTex
  mov ecx, dLevel
  mov [xax].D3TEXTURE.dMaxMip, ecx
  ret

@@Failed:
  xor eax, eax
  ret
D3CreateTexture endp

; ==================================================================================================
;    D3RasterCamera implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.BeginScene
; Purpose:    Start a new picture with the current position and orientation.
; Arguments:  None.
; Return:     Nothing.

D3FrameColumn macro Axis:req, Ofs:req
  mov eax, [xsi].VectronX.Vt.r4&Axis
  mov [xbx + Ofs].D3FRAMEDATA.r4M0[0], eax
  mov eax, [xsi].VectronY.Vt.r4&Axis
  mov [xbx + Ofs].D3FRAMEDATA.r4M0[4], eax
  mov eax, [xsi].VectronZ.Vt.r4&Axis
  mov [xbx + Ofs].D3FRAMEDATA.r4M0[8], eax
  mov DWORD ptr [xbx + Ofs].D3FRAMEDATA.r4M0[12], 0
endm

Method D3RasterCamera.BeginScene, uses xbx xsi
  SetObject xsi
  mov [xsi].dTriCount, 0
  mov xbx, [xsi].pFrameMem

  D3FrameColumn X, 0
  D3FrameColumn Y, 16
  D3FrameColumn Z, 32

  ;Translation
  movss xmm0, [xsi].Displacement.r4X
  movss xmm1, [xsi].Displacement.r4Y
  movss xmm2, [xsi].Displacement.r4Z
  shufps xmm0, xmm0, 0
  shufps xmm1, xmm1, 0
  shufps xmm2, xmm2, 0
  mulps xmm0, OWORD ptr [xbx].D3FRAMEDATA.r4M0
  mulps xmm1, OWORD ptr [xbx].D3FRAMEDATA.r4M1
  mulps xmm2, OWORD ptr [xbx].D3FRAMEDATA.r4M2
  addps xmm0, xmm1
  addps xmm0, xmm2
  xorps xmm1, xmm1
  subps xmm1, xmm0
  movaps OWORD ptr [xbx].D3FRAMEDATA.r4M3, xmm1

  ;Light
  movss xmm0, [xsi].r4Layer2
  shufps xmm0, xmm0, 0
  movaps OWORD ptr [xbx].D3FRAMEDATA.r4Lay2, xmm0
  m2m [xbx].D3FRAMEDATA.r4HeadLit[0], [xsi].r4HeadB, eax
  m2m [xbx].D3FRAMEDATA.r4HeadLit[4], [xsi].r4HeadG, eax
  m2m [xbx].D3FRAMEDATA.r4HeadLit[8], [xsi].r4HeadR, eax
  m2m [xbx].D3FRAMEDATA.r4HeadLit[12], [xsi].r4HeadK, eax

  ;Projection
  cvtsi2ss xmm0, [xsi].dSizeX
  cvtsi2ss xmm1, [xsi].dSizeY
  mulss xmm0, r4D3Half
  mulss xmm1, r4D3Half
  movss [xbx].D3FRAMEDATA.r4CenterX, xmm0
  movss [xbx].D3FRAMEDATA.r4CenterY, xmm1
  divss xmm1, [xsi].r4ViewTan
  movss [xbx].D3FRAMEDATA.r4FocalPix, xmm1
  m2m [xbx].D3FRAMEDATA.r4NearZ, r4D3Near, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method D3RasterCamera.Done, uses xbx xdi xsi
  SetObject xsi
  ;Threads
  mov [xsi].dStop, TRUE
  mov ebx, [xsi].dThreads
  .if ebx > 1
    dec ebx
    invoke ReleaseSemaphore, [xsi].hStart, ebx, NULL
    invoke WaitForMultipleObjects, ebx, addr [xsi].hThreads, TRUE, INFINITE
    lea xdi, [xsi].hThreads
    .while ebx != 0
      invoke CloseHandle, HANDLE ptr [xdi]
      add xdi, sizeof HANDLE
      dec ebx
    .endw
    mov [xsi].dThreads, 1
  .endif
  .if [xsi].hStart != 0
    invoke CloseHandle, [xsi].hStart
    m2z [xsi].hStart
  .endif
  .if [xsi].hReady != 0
    invoke CloseHandle, [xsi].hReady
    m2z [xsi].hReady
  .endif

  ;Picture and memory
  mov xbx, [xsi].pFrameMem
  .if xbx != NULL && [xbx].D3FRAMEDATA.WhiteTex.Mips.pTexels != NULL
    invoke VirtualFree, [xbx].D3FRAMEDATA.WhiteTex.Mips.pTexels, 0, MEM_RELEASE
  .endif
  OCall xsi.SetSize, 0, 0
  .if [xsi].hDC != 0
    invoke DeleteDC, [xsi].hDC
    m2z [xsi].hDC
  .endif
  for Member, <pFrameMem, pTriMem, pVertMem, pCtxMem>
    .if [xsi].Member != NULL
      invoke VirtualFree, [xsi].Member, 0, MEM_RELEASE
      m2z [xsi].Member
    .endif
  endm
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.DrawMesh
; Purpose:    Add the triangles of a mesh to the picture.
; Arguments:  Arg1: -> D3TEXVERTEX array.
;             Arg2: Number of vertices.
;             Arg3: -> WORD array, 3 vertex numbers per triangle.
;             Arg4: Number of triangles.
;             Arg5: -> D3TEXTURE.
; Return:     Nothing.

Method D3RasterCamera.DrawMesh, uses xbx xdi xsi, pVerts:POINTER, dVertCount:DWORD, pIndices:POINTER, \
                                                  dCount:DWORD, pTexture:POINTER
  local pA:POINTER, pB:POINTER, pC:POINTER

  SetObject xsi
  .if dVertCount <= D3R_MAX_VERTS
    invoke D3TransformVertices, xsi, pVerts, [xsi].pVertMem, dVertCount
    mov xdi, [xsi].pVertMem
    mov xbx, pIndices
    .while dCount != 0
      for Item, <A, B, C>
        movzx eax, WORD ptr [xbx + 2*(@InStr(1, <ABC>, <Item>) - 1)]
        imul eax, eax, sizeof D3VIEWVERTEX
        add xax, xdi
        mov p&Item, xax
      endm
      invoke D3EmitTri, xsi, pA, pB, pC, pTexture, 0
      add xbx, 6
      dec dCount
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.DrawObject
; Purpose:    Add the triangles of a D3Object to the picture, with their source colors.
; Note:       If dClosedObjects is TRUE, the corners of the triangles must be ordered so, that the
;             cross product (P2 - P1) x (P3 - P1) points to the outside of a closed body. Only the
;             front faces are drawn then, that takes half of the time.
; Arguments:  Arg1: -> D3Object.
;             Arg2: Brightness, 256 = normal.
; Return:     Nothing.

D3ObjectColor macro Color:req, Member:req
  movzx eax, dColor.RGBQUAD.rgb&Color
  mov dIndex, eax
  fild dIndex
  fmul r4Lum
  fstp Vert.Member
endm

Method D3RasterCamera.DrawObject, uses xbx xdi xsi, pObject:$ObjPtr(D3Object), dBright:DWORD
  local Vert:D3TEXVERTEX, dIndex:DWORD, dTris:DWORD, r4Lum:REAL4
  local dColor:DWORD
  local pVectrons:POINTER, pTris:POINTER, pFrameData:POINTER
  local Vec1:D3Vector, Vec2:D3Vector, VecN:D3Vector, pV1:POINTER, pV2:POINTER, pV3:POINTER

  SetObject xsi
  m2m pFrameData, [xsi].pFrameMem, xax
  mov xax, pObject
  mov xcx, [xax].$Obj(D3Object).pVectrons
  m2m pVectrons, [xcx].$Obj(Collection).pItems, xdx
  mov xcx, [xax].$Obj(D3Object).pTriangles
  m2m pTris, [xcx].$Obj(Collection).pItems, xdx
  m2m dTris, [xcx].$Obj(Collection).dCount, edx
  invoke MemZero, addr Vert, sizeof Vert

  .while dTris != 0
    mov xax, pTris
    mov xbx, [xax]
    add pTris, sizeof(POINTER)

    ;Corners in world coordinates
    for Item, <1, 2, 3>
      mov eax, [xbx].$Obj(D3Triangle).dIndex&Item
      mov xcx, pVectrons
      mov xax, [xcx + sizeof(POINTER)*xax]
      add xax, D3Vectron.Vt
      mov pV&Item, xax
    endm

    ;Normal vector of the face
    invoke VectorSubVector, addr Vec1, pV2, pV1
    invoke VectorSubVector, addr Vec2, pV3, pV1
    invoke VectorCrossVector, addr VecN, addr Vec1, addr Vec2
    .if [xsi].dClosedObjects != FALSE                   ;Seen from behind?
      mov xcx, pV1
      movss xmm0, [xcx].D3Vector.r4X
      movss xmm1, [xcx].D3Vector.r4Y
      movss xmm2, [xcx].D3Vector.r4Z
      subss xmm0, [xsi].Displacement.r4X
      subss xmm1, [xsi].Displacement.r4Y
      subss xmm2, [xsi].Displacement.r4Z
      mulss xmm0, VecN.r4X
      mulss xmm1, VecN.r4Y
      mulss xmm2, VecN.r4Z
      addss xmm0, xmm1
      addss xmm0, xmm2
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      jae @@Next
    .endif
    invoke VectorModulus, addr VecN
    fstp r4Lum
    .if r4Lum != 0
      fld VecN.r4X
      fmul r4D3SunX
      fld VecN.r4Y
      fmul r4D3SunY
      faddp st(1), st(0)
      fld VecN.r4Z
      fmul r4D3SunZ
      faddp st(1), st(0)
      fdiv r4Lum
      fabs                                              ;The direction of the normal is not defined
      fmul r4D3Lum1
      fadd r4D3Lum0
      fimul dBright
      fmul r4D3Scale                                    ;Color 255 = 1.0
      fstp r4Lum
      mov eax, [xbx].$Obj(D3Triangle).SrcColor
      mov dColor, eax
      D3ObjectColor Red, r4B1                           ;COLORREF: red is the lowest BYTE
      D3ObjectColor Green, r4G1
      D3ObjectColor Blue, r4R1

      mov xdi, pFrameData
      lea xdi, [xdi].D3FRAMEDATA.TriVerts
      for Item, <1, 2, 3>
        mov xcx, pV&Item
        m2m Vert.r4X, [xcx].D3Vector.r4X, eax
        m2m Vert.r4Y, [xcx].D3Vector.r4Y, eax
        m2m Vert.r4Z, [xcx].D3Vector.r4Z, eax
        invoke D3TransformVertices, xsi, addr Vert, xdi, 1
        add xdi, sizeof D3VIEWVERTEX
      endm
      mov xdi, pFrameData
      invoke D3EmitTri, xsi, addr [xdi].D3FRAMEDATA.TriVerts, \
                             addr [xdi + sizeof D3VIEWVERTEX].D3FRAMEDATA.TriVerts, \
                             addr [xdi + 2*sizeof D3VIEWVERTEX].D3FRAMEDATA.TriVerts, \
                             addr [xdi].D3FRAMEDATA.WhiteTex, D3R_TWO_SIDED
    .endif
@@Next:
    dec dTris
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.EndScene
; Purpose:    Draw the collected triangles. The picture is complete when the method returns.
; Arguments:  None.
; Return:     Nothing.

Method D3RasterCamera.EndScene, uses xbx xsi
  SetObject xsi
  .if [xsi].pPixels != NULL
    mov [xsi].dNextBand, 0
    mov ebx, [xsi].dThreads
    dec ebx
    .if ebx != 0
      mov [xsi].dBusy, ebx
      invoke ReleaseSemaphore, [xsi].hStart, ebx, NULL
    .endif
    invoke D3RasterBands, xsi, [xsi].pCtxMem
    .if ebx != 0
      invoke WaitForSingleObject, [xsi].hReady, INFINITE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.FillBox
; Purpose:    Fill a rectangle of the finished picture.
; Arguments:  Arg1-4: Left, top, width and height.
;             Arg5: Color, 00RRGGBBh.
; Return:     Nothing.

Method D3RasterCamera.FillBox, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, sdCX:SDWORD, sdCY:SDWORD, dColor:DWORD
  SetObject xsi
  .if [xsi].pPixels != NULL
    mov eax, sdX                                        ;Clip
    .if SDWORD ptr eax < 0
      add sdCX, eax
      mov sdX, 0
      xor eax, eax
    .endif
    mov ecx, [xsi].dSizeX
    sub ecx, eax
    .if sdCX > ecx
      mov sdCX, ecx
    .endif
    mov eax, sdY
    .if SDWORD ptr eax < 0
      add sdCY, eax
      mov sdY, 0
      xor eax, eax
    .endif
    mov ecx, [xsi].dSizeY
    sub ecx, eax
    .if sdCY > ecx
      mov sdCY, ecx
    .endif
    .if sdCX > 0 && sdCY > 0
      mov eax, sdY
      imul eax, [xsi].dRowPixels
      add eax, sdX
      mov xbx, [xsi].pPixels
      lea xbx, [xbx + 4*xax]
      mov edx, [xsi].dRowPixels
      shl edx, 2
      mov eax, dColor
      .repeat
        mov xdi, xbx
        mov ecx, sdCX
        rep stosd
        add xbx, xdx
        dec sdCY
      .until ZERO?
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.Init
; Purpose:    Initialize the object. SetSize must be called before a picture can be drawn.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method D3RasterCamera.Init, uses xbx xdi xsi, pOwner:POINTER
  local Info:SYSTEM_INFO, dThreadID:DWORD, hNew:HANDLE

  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].dThreads, 0
  mov [xsi].hDC, $invoke(CreateCompatibleDC, 0)
  invoke VirtualAlloc, NULL, sizeof D3FRAMEDATA, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pFrameMem, xax
  invoke VirtualAlloc, NULL, D3R_MAX_TRIS*sizeof D3SCREENTRI, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pTriMem, xax
  invoke VirtualAlloc, NULL, D3R_MAX_VERTS*sizeof D3VIEWVERTEX, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pVertMem, xax
  invoke VirtualAlloc, NULL, D3R_MAX_THREADS*sizeof D3RASTERCTX, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pCtxMem, xax
  .if [xsi].pFrameMem == NULL || [xsi].pTriMem == NULL || [xsi].pVertMem == NULL || xax == NULL
    OCall xsi.ErrorReport, NULL, OBJ_OUT_OF_MEMORY
    ExitMethod
  .endif

  ;White texture of 1 pixel for the D3Objects
  mov xbx, [xsi].pFrameMem
  invoke VirtualAlloc, NULL, 4096, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  .if xax == NULL
    OCall xsi.ErrorReport, NULL, OBJ_OUT_OF_MEMORY
    ExitMethod
  .endif
  mov xdi, xax
  mov ecx, 0FFFFFFh
  mov DWORD ptr [xdi], ecx
  mov DWORD ptr [xdi + 4], ecx
  mov DWORD ptr [xdi + 8], ecx
  mov DWORD ptr [xdi + 12], ecx
  invoke D3InitMip, addr [xbx].D3FRAMEDATA.WhiteTex, 1, xdi

  ;Constants of the threads
  mov xdi, [xsi].pCtxMem
  mov ebx, D3R_MAX_THREADS
  .while ebx != 0
    mov [xdi].D3RASTERCTX.pCamera, xsi
    xor ecx, ecx
    .while ecx < 4
      mov [xdi + 4*xcx].D3RASTERCTX.r4One4, 3F800000h   ;1.0
      mov [xdi + 4*xcx].D3RASTERCTX.r4Bias4, 42800000h  ;64.0, half a texel
      mov [xdi + 4*xcx].D3RASTERCTX.dFrac4, 127
      mov [xdi + 4*xcx].D3RASTERCTX.dFull, -1
      inc ecx
    .endw
    xor ecx, ecx
    .while ecx < 16
      mov eax, ecx                                      ;eax = pixel, edx = row of the table
      mov edx, ecx
      and eax, 3
      shr edx, 2
      cmp eax, edx
      setl al
      movzx eax, al
      mov [xdi + 4*xcx].D3RASTERCTX.dRightCov, eax
      neg [xdi + 4*xcx].D3RASTERCTX.dRightCov           ;Pixels before x
      dec eax
      mov [xdi + 4*xcx].D3RASTERCTX.dLeftCov, eax       ;Pixels from x on
      .if edx == 0
        mov [xdi + 4*xcx].D3RASTERCTX.dRightCov, -1     ;Last group is full
      .endif
      inc ecx
    .endw
    add xdi, sizeof D3RASTERCTX
    dec ebx
  .endw

  ;Threads
  mov [xsi].hStart, $invoke(CreateSemaphore, NULL, 0, D3R_MAX_THREADS, NULL)
  mov [xsi].hReady, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  invoke GetSystemInfo, addr Info
  mov ebx, Info.dwNumberOfProcessors
  .if ebx > D3R_MAX_THREADS
    mov ebx, D3R_MAX_THREADS
  .endif
  mov [xsi].dThreads, 1
  mov xdi, [xsi].pCtxMem
  .while ebx > 1
    add xdi, sizeof D3RASTERCTX
    invoke CreateThread, NULL, 0, offset D3RasterThread, xdi, 0, addr dThreadID
    .break .if xax == 0
    mov hNew, xax
    mov ecx, [xsi].dThreads
    lea xdx, [xsi].hThreads
    mov [xdx + sizeof(HANDLE)*xcx - sizeof(HANDLE)], xax
    inc [xsi].dThreads
    dec ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.SetSize
; Purpose:    Set the size of the picture.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels. The picture is only released if one of them is 0.
; Return:     eax = TRUE if a picture exists.

Method D3RasterCamera.SetSize, uses xbx xdi xsi, dNewX:DWORD, dNewY:DWORD
  local Bmi:BITMAPINFOHEADER, pBits:POINTER

  SetObject xsi
  .if [xsi].hBmp != 0
    invoke SelectObject, [xsi].hDC, [xsi].hOldBmp
    invoke DeleteObject, [xsi].hBmp
    m2z [xsi].hBmp
  .endif
  m2z [xsi].pPixels
  .if [xsi].pDepth != NULL
    invoke VirtualFree, [xsi].pDepth, 0, MEM_RELEASE
    m2z [xsi].pDepth
  .endif
  m2z [xsi].dSizeX
  m2z [xsi].dSizeY

  .if dNewX != 0 && dNewY != 0
    mov eax, dNewX
    add eax, 3
    and eax, not 3
    mov [xsi].dRowPixels, eax
    imul eax, dNewY
    shl eax, 2
    invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    mov [xsi].pDepth, xax
    .if xax != NULL
      invoke MemZero, addr Bmi, sizeof Bmi
      mov Bmi.biSize, sizeof Bmi
      m2m Bmi.biWidth, [xsi].dRowPixels, eax
      mov eax, dNewY
      neg eax
      mov Bmi.biHeight, eax
      mov Bmi.biPlanes, 1
      mov Bmi.biBitCount, 32
      mov pBits, NULL
      invoke CreateDIBSection, 0, addr Bmi, DIB_RGB_COLORS, addr pBits, 0, 0
      .if xax != 0
        mov [xsi].hBmp, xax
        mov [xsi].hOldBmp, $invoke(SelectObject, [xsi].hDC, [xsi].hBmp)
        m2m [xsi].pPixels, pBits, xax
        m2m [xsi].dSizeX, dNewX, eax
        m2m [xsi].dSizeY, dNewY, eax
        mov xdi, [xsi].pCtxMem
        mov ebx, D3R_MAX_THREADS
        mov xcx, [xsi].pDepth
        sub xcx, pBits
        cvtsi2ss xmm0, dNewX
        .while ebx != 0
          mov [xdi].D3RASTERCTX.xDepthDelta, xcx
          movss [xdi].D3RASTERCTX.r4Right, xmm0
          add xdi, sizeof D3RASTERCTX
          dec ebx
        .endw
      .endif
    .endif
  .endif
  xor eax, eax
  .if [xsi].pPixels != NULL
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     D3RasterCamera.Tint
; Purpose:    Change the colors of the finished picture.
; Arguments:  Arg1: TRUE: halve the brightness first.
;             Arg2: Color that is added, 00RRGGBBh.
; Return:     Nothing.

Method D3RasterCamera.Tint, uses xsi, dDark:DWORD, dAddColor:DWORD
  SetObject xsi
  mov xdx, [xsi].pPixels
  .if xdx != NULL
    mov ecx, [xsi].dRowPixels                           ;Multiple of 4
    imul ecx, [xsi].dSizeY
    shr ecx, 2
    movd xmm1, dAddColor
    pshufd xmm1, xmm1, 0
    mov eax, 007F7F7Fh
    movd xmm2, eax
    pshufd xmm2, xmm2, 0
    mov eax, dDark
    .while ecx != 0
      movdqu xmm0, OWORD ptr [xdx]
      .if eax != FALSE
        psrld xmm0, 1
        pand xmm0, xmm2
      .endif
      paddusb xmm0, xmm1
      movdqu OWORD ptr [xdx], xmm0
      add xdx, 16
      dec ecx
    .endw
  .endif
MethodEnd

endif
