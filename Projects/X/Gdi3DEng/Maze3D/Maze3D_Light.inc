; ==================================================================================================
; Title:      Maze3D_Light.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    Light of the maze: indirect light, moving lights, soft shadows and the light of the
;             robots and items.
; Notes:      Version 1.0.0, December 2026
;               - First release.
;             - The lamps are calculated once, when a level is loaded, see Maze3D_Level.inc. MazeBounce
;               adds the light that comes back from walls and floors.
;             - The light of the player, of shots and of explosions changes with each picture:
;               MazeDrawFace adds it to the corners of the visible faces.
;             - A floor below a robot or an item is drawn with more points. So its shadow is soft and
;               is a part of the light: nothing is drawn twice.
; ==================================================================================================


FINE_POINTS         equ   17                            ;Points per side of a floor with shadows

.const
align 16
MazeHeadColor   REAL4     66.0, 81.0, 92.0, 0.0         ;Light of the player: blue, green, red
MazeMatter      REAL4     128.0, 128.0, 128.0, 128.0    ;Materials of TEX_xxx, see SceneLight.inc
                REAL4     178.0, 162.0, 128.0, 128.0    ;Tiles are polished, slabs a little
                REAL4     128.0, 128.0, 168.0
MazeAlbedo      REAL4     0.45                          ;Light that comes back from the walls
r4MlFall        REAL4     0.4                           ;Light of the player: 1/(1 + 0.4*distance^2)
r4MlByte        REAL4     0.00390625                    ;1/256

.data?
align 16
MazeFine        D3TEXVERTEX FINE_POINTS*FINE_POINTS dup({})
MazeFineIndices WORD      6*(FINE_POINTS - 1)*(FINE_POINTS - 1) dup(?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  MazeGrain
; Purpose:    Slow changes of the brightness, so that long walls do not look the same everywhere.
; Arguments:  Arg1: -> Position, 3 x REAL4.
; Return:     xmm0 = Factor, 0.87..1.13.

MazeGrain proc pPosition:POINTER
  local r4Value:REAL4

  mov xax, pPosition
  fld REAL4 ptr [xax]
  fmul $CReal4(1.9)                                     ;Waves of about 3 cells
  fadd REAL4 ptr [xax + 4]
  fsin
  fld REAL4 ptr [xax + 8]
  fmul $CReal4(2.3)
  fadd REAL4 ptr [xax + 4]
  fsin
  fmulp st(1), st(0)
  fmul $CReal4(0.07)
  fld REAL4 ptr [xax]
  fadd REAL4 ptr [xax + 8]
  fmul $CReal4(4.7)                                     ;Smaller ones
  fsin
  fld REAL4 ptr [xax + 4]
  fmul $CReal4(5.3)
  fadd REAL4 ptr [xax + 8]
  fsin
  fmulp st(1), st(0)
  fmul $CReal4(0.06)
  faddp st(1), st(0)
  fld1
  faddp st(1), st(0)
  fstp r4Value
  movss xmm0, r4Value
  ret
MazeGrain endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeCellGlow
; Purpose:    Get the indirect light at a point. It changes softly from cell to cell.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZECELL that contains the point.
;             Arg3: X.
;             Arg4: Z.
;             Arg5: -> Result, 8 x REAL4: steady and flickering light.
; Return:     Nothing.

MazeCellGlow proc uses xbx xdi xsi, pLevel:POINTER, pCell:POINTER, r4X:REAL4, r4Z:REAL4, pResult:POINTER
  local r4Weight[4]:REAL4, pNear[4]:POINTER, dOpen:DWORD, r4Sum:REAL4, dPart:DWORD

  mov xsi, pLevel
  movss xmm0, r4X
  subss xmm0, r4MzHalf                                  ;Middle of the cells
  cvttss2si ebx, xmm0
  cvtsi2ss xmm1, ebx
  subss xmm0, xmm1                                      ;Part of the right cell
  movss xmm2, r4Z
  subss xmm2, r4MzHalf
  cvttss2si edi, xmm2
  cvtsi2ss xmm1, edi
  subss xmm2, xmm1
  movss xmm1, r4MzOne
  subss xmm1, xmm0
  movss xmm3, r4MzOne
  subss xmm3, xmm2
  movss xmm4, xmm1
  mulss xmm4, xmm3
  movss r4Weight[0], xmm4
  mulss xmm3, xmm0
  movss r4Weight[4], xmm3
  mulss xmm1, xmm2
  movss r4Weight[8], xmm1
  mulss xmm0, xmm2
  movss r4Weight[12], xmm0
  MazeCellOf xax, ebx, edi, xsi
  mov pNear[0], xax
  add xax, sizeof MAZECELL
  mov pNear[sizeof POINTER], xax
  add xax, (MAZE_MAX_SIZE - 1)*sizeof MAZECELL
  mov pNear[2*sizeof POINTER], xax
  add xax, sizeof MAZECELL
  mov pNear[3*sizeof POINTER], xax
  mov dOpen, 0
  xor ecx, ecx
  .while ecx < 4
    mov xax, pNear[sizeof(POINTER)*xcx]
    .if [xax].MAZECELL.bSolid == 0
      mov eax, 1
      shl eax, cl
      or dOpen, eax
    .else
      mov r4Weight[4*xcx], 0
    .endif
    inc ecx
  .endw
  .if dOpen == 9 || dOpen == 6                          ;Only 2 opposite corners are open: no light goes through
    mov xdx, pCell
    xor ecx, ecx
    .while ecx < 4
      .if xdx != pNear[sizeof(POINTER)*xcx]
        mov r4Weight[4*xcx], 0
      .endif
      inc ecx
    .endw
  .endif
  movss xmm0, r4Weight[0]
  addss xmm0, r4Weight[4]
  addss xmm0, r4Weight[8]
  addss xmm0, r4Weight[12]
  addss xmm0, r4MzTiny
  movss r4Sum, xmm0
  xorps xmm4, xmm4
  xorps xmm5, xmm5
  xor ecx, ecx
  .while ecx < 4
    mov xax, pNear[sizeof(POINTER)*xcx]
    sub xax, [xsi].$Obj(MazeLevel).pCells
    add xax, xax                                        ;MAZECELL = 16 bytes, light = 32 bytes
    add xax, [xsi].$Obj(MazeLevel).pCellLight
    movss xmm2, r4Weight[4*xcx]
    divss xmm2, r4Sum
    shufps xmm2, xmm2, 0
    movups xmm0, OWORD ptr [xax]
    movups xmm1, OWORD ptr [xax + 16]
    mulps xmm0, xmm2
    mulps xmm1, xmm2
    addps xmm4, xmm0
    addps xmm5, xmm1
    inc ecx
  .endw
  mov xax, pResult
  movups OWORD ptr [xax], xmm4
  movups OWORD ptr [xax + 16], xmm5
  ret
MazeCellGlow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeBounce
; Purpose:    Add the light that comes back from walls, floors and ceilings to all faces.
; Arguments:  Arg1: -> MazeLevel. The faces contain the light of the lamps.
; Return:     Nothing.

MazeBounce proc uses xbx xdi xsi, pLevel:POINTER
  local dCell:DWORD, dLeft:DWORD, dPoints:DWORD, dRound:DWORD, r4Count:REAL4, pOther:POINTER

  mov xsi, pLevel
  mov eax, MAZE_MAX_SIZE*MAZE_MAX_SIZE*32               ;Second table
  add xax, [xsi].$Obj(MazeLevel).pCellLight
  mov pOther, xax
  invoke MemZero, [xsi].$Obj(MazeLevel).pCellLight, 2*MAZE_MAX_SIZE*MAZE_MAX_SIZE*32

  ;Mean light in each cell
  mov dCell, 0
  .while dCell < MAZE_MAX_SIZE*MAZE_MAX_SIZE
    mov ebx, dCell
    shl ebx, 4                                          ;sizeof MAZECELL
    add xbx, [xsi].$Obj(MazeLevel).pCells
    .if [xbx].MAZECELL.bSolid == 0 && [xbx].MAZECELL.bFaces != 0
      movzx eax, [xbx].MAZECELL.bFaces
      mov dLeft, eax
      mov edi, [xbx].MAZECELL.dFirstFace
      imul edi, edi, sizeof MAZEFACE
      add xdi, [xsi].$Obj(MazeLevel).pFaces
      xorps xmm4, xmm4
      xorps xmm5, xmm5
      m2z r4Count
      .while dLeft != 0
        .if [xdi].MAZEFACE.dTex != TEX_LAMP && [xdi].MAZEFACE.dTex != TEX_EXIT
          lea xax, [xdi].MAZEFACE.Verts
          mov ecx, MAZE_FACE_VERTS
          .while ecx != 0
            movups xmm0, OWORD ptr [xax].D3TEXVERTEX.r4B1
            movups xmm1, OWORD ptr [xax].D3TEXVERTEX.r4B2
            addps xmm4, xmm0
            addps xmm5, xmm1
            add xax, sizeof D3TEXVERTEX
            dec ecx
          .endw
          movss xmm0, r4Count
          addss xmm0, $CReal4(25.0)                     ;MAZE_FACE_VERTS
          movss r4Count, xmm0
        .endif
        add xdi, sizeof MAZEFACE
        dec dLeft
      .endw
      movss xmm0, r4Count
      maxss xmm0, r4MzOne
      shufps xmm0, xmm0, 0
      divps xmm4, xmm0
      divps xmm5, xmm0
      mov eax, dCell
      shl eax, 5                                        ;32 bytes per cell
      add xax, [xsi].$Obj(MazeLevel).pCellLight
      movups OWORD ptr [xax], xmm4
      movups OWORD ptr [xax + 16], xmm5
    .endif
    inc dCell
  .endw

  ;It spreads to the open neighbours. The outer cells are walls
  mov dRound, 4
  .while dRound != 0
    mov ebx, MAZE_MAX_SIZE
    .while ebx < MAZE_MAX_SIZE*(MAZE_MAX_SIZE - 1)
      mov edi, ebx
      shl edi, 4                                        ;sizeof MAZECELL
      add xdi, [xsi].$Obj(MazeLevel).pCells
      .if [xdi].MAZECELL.bSolid == 0
        mov ecx, ebx
        shl ecx, 5                                      ;32 bytes per cell
        add xcx, [xsi].$Obj(MazeLevel).pCellLight
        movups xmm4, OWORD ptr [xcx]
        movups xmm5, OWORD ptr [xcx + 16]
        addps xmm4, xmm4                                ;The own light counts twice
        addps xmm5, xmm5
        mov eax, 2
        for Step, <-1, 1, -MAZE_MAX_SIZE, MAZE_MAX_SIZE>
          .if [xdi + (Step)*sizeof MAZECELL].MAZECELL.bSolid == 0
            movups xmm0, OWORD ptr [xcx + (Step)*32]
            movups xmm1, OWORD ptr [xcx + (Step)*32 + 16]
            addps xmm4, xmm0
            addps xmm5, xmm1
            inc eax
          .endif
        endm
        cvtsi2ss xmm0, eax
        shufps xmm0, xmm0, 0
        divps xmm4, xmm0
        divps xmm5, xmm0
        movups OWORD ptr [xcx + MAZE_MAX_SIZE*MAZE_MAX_SIZE*32], xmm4
        movups OWORD ptr [xcx + MAZE_MAX_SIZE*MAZE_MAX_SIZE*32 + 16], xmm5
      .endif
      inc ebx
    .endw
    invoke MemClone, [xsi].$Obj(MazeLevel).pCellLight, pOther, MAZE_MAX_SIZE*MAZE_MAX_SIZE*32
    dec dRound
  .endw

  ;Faces of the cells, then of the doors
  mov dCell, 0
  .while dCell < MAZE_MAX_SIZE*MAZE_MAX_SIZE
    mov ebx, dCell
    shl ebx, 4                                          ;sizeof MAZECELL
    add xbx, [xsi].$Obj(MazeLevel).pCells
    .if [xbx].MAZECELL.bSolid == 0
      movzx eax, [xbx].MAZECELL.bFaces
      mov dLeft, eax
      mov edi, [xbx].MAZECELL.dFirstFace
      imul edi, edi, sizeof MAZEFACE
      add xdi, [xsi].$Obj(MazeLevel).pFaces
      .while dLeft != 0
        invoke MazeBounceFace, xsi, xbx, xdi
        add xdi, sizeof MAZEFACE
        dec dLeft
      .endw
    .endif
    inc dCell
  .endw
  mov edi, [xsi].$Obj(MazeLevel).dDoorFaces
  imul edi, edi, sizeof MAZEFACE
  add xdi, [xsi].$Obj(MazeLevel).pFaces
  mov dCell, 0
  .while TRUE
    mov eax, dCell
    .break .if eax >= [xsi].$Obj(MazeLevel).dDoorCount
    imul eax, eax, sizeof MAZEDOOR
    lea xcx, [xsi + xax].$Obj(MazeLevel).Doors
    MazeCellOf xbx, [xcx].MAZEDOOR.sdX, [xcx].MAZEDOOR.sdZ, xsi
    mov dLeft, 3                                        ;Sides of a door
    .while dLeft != 0
      invoke MazeBounceFace, xsi, xbx, xdi
      add xdi, sizeof MAZEFACE
      dec dLeft
    .endw
    inc dCell
  .endw
  ret
MazeBounce endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeBounceFace
; Purpose:    Add the indirect light to a face.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZECELL of the face.
;             Arg3: -> MAZEFACE. r4Unused contains the darkness of the corners.
; Return:     Nothing.

MazeBounceFace proc uses xbx xdi xsi, pLevel:POINTER, pCell:POINTER, pFace:POINTER
  local r4More[8]:REAL4, r4X:REAL4, r4Z:REAL4, dPoint:DWORD, bShines:DWORD

  mov xsi, pFace
  lea xdi, [xsi].MAZEFACE.Verts
  mov dPoint, 0
  .while dPoint < MAZE_FACE_VERTS
    movss xmm0, [xsi].MAZEFACE.r4Nx
    movss xmm1, [xsi].MAZEFACE.r4Nz
    mulss xmm0, r4MzQuarter                             ;A little in front of the face
    mulss xmm1, r4MzQuarter
    addss xmm0, [xdi].D3TEXVERTEX.r4X
    addss xmm1, [xdi].D3TEXVERTEX.r4Z
    movss r4X, xmm0
    movss r4Z, xmm1
    invoke MazeCellGlow, pLevel, pCell, r4X, r4Z, addr r4More
    ;Lamps and the exit shine by themselves
    mov bShines, FALSE
    .if [xsi].MAZEFACE.dTex == TEX_EXIT
      mov bShines, TRUE
    .elseif [xsi].MAZEFACE.dTex == TEX_LAMP
      mov eax, dPoint
      xor edx, edx
      mov ecx, 5                                        ;5 x 5 points. The glass covers the inner ones
      div ecx
      .if eax > 0 && eax < 4 && edx > 0 && edx < 4
        mov bShines, TRUE
      .endif
    .endif
    .if bShines == FALSE
      invoke MazeGrain, xdi
      movss xmm2, xmm0
      movss xmm3, [xdi].D3TEXVERTEX.r4Unused            ;Darkness, for the indirect light too
      mulss xmm3, MazeAlbedo
      for Item, <0, 4, 8>
        movss xmm0, r4More[Item]
        mulss xmm0, xmm3
        addss xmm0, REAL4 ptr [xdi + Item].D3TEXVERTEX.r4B1
        mulss xmm0, xmm2
        movss REAL4 ptr [xdi + Item].D3TEXVERTEX.r4B1, xmm0
        movss xmm0, r4More[Item + 16]
        mulss xmm0, xmm3
        addss xmm0, REAL4 ptr [xdi + Item].D3TEXVERTEX.r4B2
        mulss xmm0, xmm2
        movss REAL4 ptr [xdi + Item].D3TEXVERTEX.r4B2, xmm0
      endm
    .endif
    m2z [xdi].D3TEXVERTEX.r4Unused
    add xdi, sizeof D3TEXVERTEX
    inc dPoint
  .endw
  ret
MazeBounceFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeMakeFine
; Purpose:    Prepare the vertex numbers of MazeFineFace.
; Arguments:  None.
; Return:     Nothing.

MazeMakeFine proc uses xbx xdi
  ;Squares: a b    Triangles, clockwise: a b c, b d c
  ;         c d
  lea xdi, MazeFineIndices
  xor ebx, ebx                                          ;Vertex a
  .while ebx < FINE_POINTS*(FINE_POINTS - 1)            ;The last row begins no squares
    mov eax, ebx
    mov ecx, FINE_POINTS
    xor edx, edx
    div ecx
    .if edx != FINE_POINTS - 1                          ;Last column
      mov WORD ptr [xdi], bx
      lea eax, [xbx + 1]
      mov WORD ptr [xdi + 2], ax
      mov WORD ptr [xdi + 6], ax
      lea eax, [xbx + FINE_POINTS]
      mov WORD ptr [xdi + 4], ax
      mov WORD ptr [xdi + 10], ax
      inc eax
      mov WORD ptr [xdi + 8], ax
      add xdi, 12                                       ;6 indices
    .endif
    inc ebx
  .endw
  ret
MazeMakeFine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeFineFace
; Purpose:    Draw a floor with the shadows of robots and items.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3RasterCamera.
;             Arg3: -> D3TEXVERTEX, 5 x 5 points with light.
;             Arg4: Bits of the MAZECASTERs.
;             Arg5: -> Texture.
; Return:     Nothing.

MazeFineFace proc uses xbx xdi xsi, pLevel:POINTER, pCam:POINTER, pVerts:POINTER, dCasters:DWORD, pTexture:POINTER
  local dCol:DWORD, dRow:DWORD, r4Fu:REAL4, r4Fv:REAL4, dBits:DWORD, r4Shade:REAL4, r4Along:REAL4

  lea xdi, MazeFine
  mov dRow, 0
  .while dRow < FINE_POINTS
    mov dCol, 0
    .while dCol < FINE_POINTS
      ;Square of the 4 x 4 and place in it
      mov eax, dCol
      mov ecx, eax
      shr ecx, 2
      .if ecx == 4                                      ;Last point
        dec ecx
      .endif
      lea edx, [4*xcx]
      sub eax, edx
      cvtsi2ss xmm0, eax
      mulss xmm0, r4MzQuarter
      movss r4Fu, xmm0
      mov eax, dRow
      mov edx, eax
      shr edx, 2
      .if edx == 4
        dec edx
      .endif
      mov ebx, edx
      shl ebx, 2
      sub eax, ebx
      cvtsi2ss xmm1, eax
      mulss xmm1, r4MzQuarter
      movss r4Fv, xmm1
      lea ebx, [xbx + xdx]                              ;5 points per row
      add ebx, ecx
      imul ebx, ebx, sizeof D3TEXVERTEX
      add xbx, pVerts                                   ;a b
                                                        ;c d
      ;The same triangles as in MazeIndices: a b c, b d c
      movss xmm2, xmm0
      addss xmm2, xmm1
      comiss xmm2, r4MzOne
      .if CARRY? || ZERO?                               ;a + (b - a)*u + (c - a)*v
        lea xax, [xbx]
        lea xcx, [xbx + sizeof D3TEXVERTEX]
        lea xdx, [xbx + 5*sizeof D3TEXVERTEX]
      .else                                             ;d + (c - d)*(1 - u) + (b - d)*(1 - v)
        lea xax, [xbx + 6*sizeof D3TEXVERTEX]
        lea xcx, [xbx + 5*sizeof D3TEXVERTEX]
        lea xdx, [xbx + sizeof D3TEXVERTEX]
        movss xmm2, r4MzOne
        subss xmm2, xmm0
        movss xmm0, xmm2
        movss xmm2, r4MzOne
        subss xmm2, xmm1
        movss xmm1, xmm2
      .endif
      shufps xmm0, xmm0, 0
      shufps xmm1, xmm1, 0
      for Item, <0, 16, 32>                             ;;D3TEXVERTEX = 3 x 16 bytes
        movups xmm4, OWORD ptr [xax + Item]
        movups xmm2, OWORD ptr [xcx + Item]
        movups xmm3, OWORD ptr [xdx + Item]
        subps xmm2, xmm4
        subps xmm3, xmm4
        mulps xmm2, xmm0
        mulps xmm3, xmm1
        addps xmm4, xmm2
        addps xmm4, xmm3
        movups OWORD ptr [xdi + Item], xmm4
      endm

      ;Shadows
      m2m r4Shade, r4MzOne, eax
      mov xax, pLevel
      lea xsi, [xax].$Obj(MazeLevel).Casters
      m2m dBits, dCasters, eax
      .while dBits != 0
        shr dBits, 1
        .if CARRY?
          movss xmm0, [xdi].D3TEXVERTEX.r4X
          movss xmm1, [xdi].D3TEXVERTEX.r4Z
          subss xmm0, [xsi].MAZECASTER.r4X
          subss xmm1, [xsi].MAZECASTER.r4Z
          movss xmm2, xmm0                              ;Along the light and across
          movss xmm3, xmm1
          mulss xmm2, [xsi].MAZECASTER.r4DirX
          mulss xmm3, [xsi].MAZECASTER.r4DirZ
          addss xmm2, xmm3
          mulss xmm0, [xsi].MAZECASTER.r4DirZ
          mulss xmm1, [xsi].MAZECASTER.r4DirX
          subss xmm0, xmm1
          xorps xmm3, xmm3
          comiss xmm2, xmm3
          .if !CARRY?
            divss xmm2, [xsi].MAZECASTER.r4Long
          .endif
          mulss xmm0, xmm0
          mulss xmm2, xmm2
          addss xmm0, xmm2
          movss xmm1, [xsi].MAZECASTER.r4Radius
          mulss xmm1, xmm1
          divss xmm0, xmm1
          movss xmm1, r4MzOne
          subss xmm1, xmm0
          comiss xmm1, xmm3
          .if !CARRY?
            mulss xmm1, xmm1                            ;(1 - distance^2)^2
            mulss xmm1, [xsi].MAZECASTER.r4Strength
            movss xmm0, r4MzOne
            subss xmm0, xmm1
            mulss xmm0, r4Shade
            movss r4Shade, xmm0
          .endif
        .endif
        add xsi, sizeof MAZECASTER
      .endw
      for Item, <r4B1, r4G1, r4R1>
        movss xmm0, [xdi].D3TEXVERTEX.Item
        mulss xmm0, r4Shade
        movss [xdi].D3TEXVERTEX.Item, xmm0
      endm
      add xdi, sizeof D3TEXVERTEX
      inc dCol
    .endw
    inc dRow
  .endw
  mov xdi, pCam
  mov xsi, pTexture
  OCall xdi::D3RasterCamera.DrawMesh, offset MazeFine, FINE_POINTS*FINE_POINTS, \
                                      offset MazeFineIndices, 2*(FINE_POINTS - 1)*(FINE_POINTS - 1), xsi
  ret
MazeFineFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeDrawFace
; Purpose:    Draw a face with the light of the lamps, of the player and of shots.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3RasterCamera.
;             Arg3: -> MAZEFACE.
;             Arg4: Movement to the east, for doors.
;             Arg5: Movement to the north.
; Return:     Nothing.

MazeDrawFace proc uses xbx xdi xsi, pLevel:POINTER, pCam:POINTER, pFace:POINTER, r4MoveX:REAL4, r4MoveZ:REAL4
  local Verts[MAZE_FACE_VERTS]:D3TEXVERTEX, r4Kind:REAL4, dLeft:DWORD, dGlows:DWORD, dBits:DWORD, dCasters:DWORD
  local r4Amount:REAL4, Diff:D3Vector, Goal:D3Vector, pTexture:POINTER, pVertex:POINTER

  mov xbx, pLevel
  mov xsi, pFace
  mov eax, [xsi].MAZEFACE.dTex
  lea xcx, MazeMatter
  m2m r4Kind, REAL4 ptr [xcx + 4*xax], edx
  m2m pTexture, [xbx + sizeof(POINTER)*xax].$Obj(MazeLevel).pTextures, xcx

  ;Lights that reach the face
  mov dGlows, 0
  lea xdx, [xbx].$Obj(MazeLevel).Glows
  xor ecx, ecx
  .while ecx < [xbx].$Obj(MazeLevel).dGlowCount
    movss xmm0, [xdx].MAZEGLOW.Pos.r4X
    mulss xmm0, [xsi].MAZEFACE.r4Nx
    movss xmm1, [xdx].MAZEGLOW.Pos.r4Y
    mulss xmm1, [xsi].MAZEFACE.r4Ny
    addss xmm0, xmm1
    movss xmm1, [xdx].MAZEGLOW.Pos.r4Z
    mulss xmm1, [xsi].MAZEFACE.r4Nz
    addss xmm0, xmm1
    comiss xmm0, [xsi].MAZEFACE.r4Dist                  ;In front of it ?
    .if !CARRY?
      SlSub Diff, [xdx].MAZEGLOW.Pos, [xsi + 12*sizeof D3TEXVERTEX].MAZEFACE.Verts ;12 = point in the middle
      SlDot Diff, Diff
      movss xmm1, [xdx].MAZEGLOW.r4Range
      addss xmm1, $CReal4(0.75)                         ;Half of the diagonal of a face
      mulss xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        mov eax, 1
        shl eax, cl
        or dGlows, eax
      .endif
    .endif
    add xdx, sizeof MAZEGLOW
    inc ecx
  .endw

  lea xdi, Verts
  add xsi, offset MAZEFACE.Verts
  mov dLeft, MAZE_FACE_VERTS
  .while dLeft != 0
    movups xmm0, OWORD ptr [xsi].D3TEXVERTEX.r4X
    movups OWORD ptr [xdi].D3TEXVERTEX.r4X, xmm0
    movss xmm0, [xdi].D3TEXVERTEX.r4X
    addss xmm0, r4MoveX
    movss [xdi].D3TEXVERTEX.r4X, xmm0
    movss xmm0, [xdi].D3TEXVERTEX.r4Z
    addss xmm0, r4MoveZ
    movss [xdi].D3TEXVERTEX.r4Z, xmm0

    ;Light of the player
    SlSub Diff, [xbx].$Obj(MazeLevel).Eye, [xdi].D3TEXVERTEX
    mov xax, pFace
    movss xmm3, Diff.r4X
    mulss xmm3, [xax].MAZEFACE.r4Nx
    movss xmm1, Diff.r4Y
    mulss xmm1, [xax].MAZEFACE.r4Ny
    addss xmm3, xmm1
    movss xmm1, Diff.r4Z
    mulss xmm1, [xax].MAZEFACE.r4Nz
    addss xmm3, xmm1
    SlDot Diff, Diff
    movss xmm2, xmm0                                    ;Distance^2
    addss xmm2, r4MzTiny
    rsqrtss xmm1, xmm2
    mulss xmm3, xmm1
    xorps xmm1, xmm1
    maxss xmm3, xmm1
    mulss xmm3, $CReal4(0.65)
    addss xmm3, $CReal4(0.35)                           ;Not dark at a flat angle
    mulss xmm3, [xbx].$Obj(MazeLevel).r4Head
    mulss xmm2, r4MlFall
    addss xmm2, r4MzOne
    divss xmm3, xmm2
    shufps xmm3, xmm3, 0
    mulps xmm3, OWORD ptr MazeHeadColor
    movups xmm1, OWORD ptr [xsi].D3TEXVERTEX.r4B2
    movss xmm2, [xbx].$Obj(MazeLevel).r4Flicker
    shufps xmm2, xmm2, 0
    mulps xmm1, xmm2
    movups xmm0, OWORD ptr [xsi].D3TEXVERTEX.r4B1       ;The fourth value is r4V, the others are 0 there
    addps xmm0, xmm1
    addps xmm0, xmm3
    movups OWORD ptr [xdi].D3TEXVERTEX.r4B1, xmm0
    xorps xmm0, xmm0
    movups OWORD ptr [xdi].D3TEXVERTEX.r4B2, xmm0
    SetMaterial xdi, r4Kind

    ;Shots, fire and explosions
    .if dGlows != 0
      mov pVertex, xsi
      lea xsi, [xbx].$Obj(MazeLevel).Glows
      m2m dBits, dGlows, eax
      .while dBits != 0
        shr dBits, 1
        .if CARRY?
          SlSub Diff, [xsi].MAZEGLOW.Pos, [xdi].D3TEXVERTEX
          SlDot Diff, Diff
          movss xmm2, xmm0                              ;Distance^2
          movss xmm3, [xsi].MAZEGLOW.r4Range
          mulss xmm3, xmm3
          divss xmm0, xmm3
          movss xmm3, r4MzOne
          subss xmm3, xmm0                              ;1 - d^2/Range^2
          xorps xmm0, xmm0
          comiss xmm3, xmm0
          .if !CARRY?
            mulss xmm3, xmm3
            mov xax, pFace
            movss xmm4, Diff.r4X
            mulss xmm4, [xax].MAZEFACE.r4Nx
            movss xmm1, Diff.r4Y
            mulss xmm1, [xax].MAZEFACE.r4Ny
            addss xmm4, xmm1
            movss xmm1, Diff.r4Z
            mulss xmm1, [xax].MAZEFACE.r4Nz
            addss xmm4, xmm1
            movss xmm1, xmm2
            addss xmm1, r4MzTiny
            rsqrtss xmm1, xmm1
            mulss xmm4, xmm1
            maxss xmm4, xmm0
            mulss xmm4, $CReal4(0.75)
            addss xmm4, $CReal4(0.25)
            mulss xmm3, xmm4
            mulss xmm2, $CReal4(0.7)
            addss xmm2, r4MzHalf
            divss xmm3, xmm2
            movss r4Amount, xmm3
            for Item, <X, Y, Z>
              movss xmm0, Diff.r4&Item
              mulss xmm0, $CReal4(0.03)                 ;;The point itself lies in the wall
              addss xmm0, [xdi].D3TEXVERTEX.r4&Item
              movss Goal.r4&Item, xmm0
            endm
            invoke MazeRayOpen, xbx, addr [xsi].MAZEGLOW.Pos, addr Goal
            .if eax != FALSE
              movss xmm0, r4Amount
              shufps xmm0, xmm0, 0
              movups xmm1, OWORD ptr [xsi].MAZEGLOW.r4Blue ;The fourth value is 0
              mulps xmm0, xmm1
              movups xmm1, OWORD ptr [xdi].D3TEXVERTEX.r4B1
              addps xmm0, xmm1
              movups OWORD ptr [xdi].D3TEXVERTEX.r4B1, xmm0
            .endif
          .endif
        .endif
        add xsi, sizeof MAZEGLOW
      .endw
      mov xsi, pVertex
    .endif
    add xsi, sizeof D3TEXVERTEX
    add xdi, sizeof D3TEXVERTEX
    dec dLeft
  .endw

  ;Shadows on the floor
  mov dCasters, 0
  mov xsi, pFace
  movss xmm0, [xsi].MAZEFACE.r4Ny
  comiss xmm0, r4MzHalf
  .if !CARRY?
    lea xdx, [xbx].$Obj(MazeLevel).Casters
    xor ecx, ecx
    .while ecx < [xbx].$Obj(MazeLevel).dCasterCount
      SlSub Diff, [xdx].MAZECASTER, [xsi + 12*sizeof D3TEXVERTEX].MAZEFACE.Verts ;12 = point in the middle
      movss xmm0, Diff.r4X
      mulss xmm0, xmm0
      movss xmm1, Diff.r4Z
      mulss xmm1, xmm1
      addss xmm0, xmm1
      movss xmm1, [xdx].MAZECASTER.r4Radius
      mulss xmm1, [xdx].MAZECASTER.r4Long
      addss xmm1, $CReal4(0.71)                         ;Half of the diagonal of a floor
      mulss xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        movss xmm0, Diff.r4Y
        mulss xmm0, xmm0
        comiss xmm0, $CReal4(0.09)                      ;Another height: more than 0.3
        .if CARRY?
          mov eax, 1
          shl eax, cl
          or dCasters, eax
        .endif
      .endif
      add xdx, sizeof MAZECASTER
      inc ecx
    .endw
  .endif
  .if dCasters != 0
    invoke MazeFineFace, xbx, pCam, addr Verts, dCasters, pTexture
  .else
    mov xdi, pCam
    mov xsi, pTexture
    OCall xdi::D3RasterCamera.DrawMesh, addr Verts, MAZE_FACE_VERTS, offset MazeIndices, MAZE_FACE_TRIS, xsi
  .endif
  ret
MazeDrawFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeShineAt
; Purpose:    Calculate the light at a place, for a robot or an item.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3Vector, in an open cell.
;             Arg3: -> SCENESHINE.
; Return:     Nothing.

MazeShineAt proc uses xbx xdi xsi, pLevel:POINTER, pPoint:POINTER, pShine:POINTER
  local Sum:D3Vector, Diff:D3Vector, Start:D3Vector, r4Amount:REAL4, r4Inv:REAL4, dLeft:DWORD, dSpot:DWORD, dOpen:DWORD
  local r4Light[4]:REAL4, r4More[8]:REAL4, r4Head:REAL4

  mov xbx, pLevel
  mov xdi, pPoint
  xorps xmm0, xmm0
  movups OWORD ptr r4Light, xmm0
  movss Sum.r4X, xmm0
  movss Sum.r4Z, xmm0
  m2m Sum.r4Y, $CReal4(4.0), eax                        ;A little light from above, so that there is a direction

  lea xsi, [xbx].$Obj(MazeLevel).Lamps
  m2m dLeft, [xbx].$Obj(MazeLevel).dLampCount, eax
  .while dLeft != 0
    SlSub Diff, [xsi].MAZELAMP, [xdi].D3Vector
    SlDot Diff, Diff
    comiss xmm0, r4MzRange2
    .if CARRY?
      movss xmm2, xmm0
      addss xmm2, r4MzTiny
      rsqrtss xmm2, xmm2
      movss r4Inv, xmm2
      movss xmm1, xmm0                                  ;The same as in MazeLightVertex
      mulss xmm1, r4MzRangeInv
      movss xmm2, r4MzOne
      subss xmm2, xmm1
      mulss xmm2, xmm2
      mulss xmm2, r4MzPower
      mulss xmm0, r4MzFade2
      addss xmm0, r4MzFade0
      divss xmm2, xmm0
      mulss xmm2, r4MzQuarter                           ;4 points of the lamp
      movss r4Amount, xmm2
      mov dOpen, 0
      mov dSpot, 0
      m2m Start.r4Y, [xsi].MAZELAMP.r4Y, eax
      .while dSpot < 4
        mov eax, dSpot
        lea xcx, r4MzSpots
        movss xmm0, REAL4 ptr [xcx + 8*xax]
        movss xmm1, REAL4 ptr [xcx + 8*xax + 4]
        addss xmm0, [xsi].MAZELAMP.r4X
        addss xmm1, [xsi].MAZELAMP.r4Z
        movss Start.r4X, xmm0
        movss Start.r4Z, xmm1
        invoke MazeRayOpen, xbx, addr Start, xdi
        add dOpen, eax
        inc dSpot
      .endw
      cvtsi2ss xmm0, dOpen
      mulss xmm0, r4Amount
      lea xax, r4MzColor1
      .if [xsi].MAZELAMP.dType == 2                     ;Flickering lamp
        lea xax, r4MzColor2
        mulss xmm0, [xbx].$Obj(MazeLevel).r4Flicker
      .endif
      movss r4Amount, xmm0
      for Item, <0, 4, 8>                               ;;Blue, green, red
        movss xmm1, REAL4 ptr [xax + Item]
        mulss xmm1, xmm0
        addss xmm1, r4Light[Item]
        movss r4Light[Item], xmm1
      endm
      mulss xmm0, r4Inv
      for Item, <X, Y, Z>
        movss xmm1, Diff.r4&Item
        mulss xmm1, xmm0
        addss xmm1, Sum.r4&Item
        movss Sum.r4&Item, xmm1
      endm
    .endif
    add xsi, sizeof MAZELAMP
    dec dLeft
  .endw

  ;Shots, fire and explosions
  lea xsi, [xbx].$Obj(MazeLevel).Glows
  m2m dLeft, [xbx].$Obj(MazeLevel).dGlowCount, eax
  .while dLeft != 0
    SlSub Diff, [xsi].MAZEGLOW.Pos, [xdi].D3Vector
    SlDot Diff, Diff
    movss xmm2, [xsi].MAZEGLOW.r4Range
    mulss xmm2, xmm2
    comiss xmm0, xmm2
    .if CARRY?
      movss xmm3, r4MzOne
      movss xmm1, xmm0
      divss xmm1, xmm2
      subss xmm3, xmm1
      mulss xmm3, xmm3
      movss xmm1, xmm0
      addss xmm1, r4MzTiny
      rsqrtss xmm1, xmm1
      movss r4Inv, xmm1
      mulss xmm0, $CReal4(0.7)                          ;The same as in MazeDrawFace
      addss xmm0, r4MzHalf
      divss xmm3, xmm0
      movss r4Amount, xmm3
      invoke MazeRayOpen, xbx, addr [xsi].MAZEGLOW.Pos, xdi
      .if eax != FALSE
        for Item, <0, 4, 8>                             ;;Blue, green, red
          movss xmm1, REAL4 ptr [xsi + Item].MAZEGLOW.r4Blue
          mulss xmm1, r4Amount
          addss xmm1, r4Light[Item]
          movss r4Light[Item], xmm1
        endm
        movss xmm0, r4Amount
        mulss xmm0, r4Inv
        mulss xmm0, [xsi].MAZEGLOW.r4Red
        for Item, <X, Y, Z>
          movss xmm1, Diff.r4&Item
          mulss xmm1, xmm0
          addss xmm1, Sum.r4&Item
          movss Sum.r4&Item, xmm1
        endm
      .endif
    .endif
    add xsi, sizeof MAZEGLOW
    dec dLeft
  .endw

  ;Indirect light
  cvttss2si ecx, [xdi].D3Vector.r4X
  cvttss2si edx, [xdi].D3Vector.r4Z
  MazeCellOf xax, ecx, edx, xbx
  mov xsi, xax
  invoke MazeCellGlow, xbx, xsi, [xdi].D3Vector.r4X, [xdi].D3Vector.r4Z, addr r4More
  ;Light of the player
  SlSub Diff, [xbx].$Obj(MazeLevel).Eye, [xdi].D3Vector
  SlDot Diff, Diff
  mulss xmm0, r4MlFall
  addss xmm0, r4MzOne
  movss xmm1, [xbx].$Obj(MazeLevel).r4Head
  divss xmm1, xmm0
  mulss xmm1, $CReal4(0.75)
  movss r4Head, xmm1

  mov xsi, pShine
  SlDot Sum, Sum
  rsqrtss xmm2, xmm0
  for Item, <X, Y, Z>
    movss xmm0, Sum.r4&Item
    mulss xmm0, xmm2
    movss [xsi].SCENESHINE.Sun.r4&Item, xmm0
  endm
  ;Below a lamp the colors do not become white: factor = 0.85/256, or less so that red stays below 1.05
  movss xmm0, r4Light[8]
  addss xmm0, r4MzTiny
  movss xmm4, $CReal4(1.05)
  divss xmm4, xmm0
  minss xmm4, $CReal4(0.0033203)
  for Item, <Blue, Green, Red>
    ItemPos = (@InStr(1, <Blue Green Red>, <Item>) + 1)/6*4
    movss xmm3, r4Light[ItemPos]
    movss xmm0, xmm3
    mulss xmm0, xmm4
    movss [xsi].SCENESHINE.SunLight.r4&Item, xmm0
    movss xmm1, r4More[ItemPos + 16]
    mulss xmm1, [xbx].$Obj(MazeLevel).r4Flicker
    addss xmm1, r4More[ItemPos]
    mulss xmm1, MazeAlbedo
    addss xmm1, r4MzAmbient[ItemPos]
    movss xmm2, REAL4 ptr MazeHeadColor[ItemPos]
    mulss xmm2, r4Head
    addss xmm1, xmm2
    movss xmm2, xmm3
    mulss xmm2, $CReal4(0.17)                           ;;Light around the corner
    addss xmm1, xmm2
    movss xmm2, xmm1
    mulss xmm1, r4MlByte
    minss xmm1, $CReal4(0.55)
    movss [xsi].SCENESHINE.Ambient.r4&Item, xmm1
    addss xmm3, xmm2                                    ;;Reflected ceiling with its lamps and floor
    movss xmm0, xmm3
    mulss xmm0, $CReal4(0.62)
    addss xmm0, $CReal4(12.0)
    minss xmm0, $CReal4(235.0)                          ;;Not brighter than a lamp
    movss [xsi].SCENESHINE.SkyColor.r4&Item, xmm0
    mulss xmm3, $CReal4(0.16)
    minss xmm3, $CReal4(90.0)
    movss [xsi].SCENESHINE.LandColor.r4&Item, xmm3
  endm
  ret
MazeShineAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddGlow
; Purpose:    Add a moving light to the next picture.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3Vector.
;             Arg3: Range [cells].
;             Arg4: Color 00RRGGBBh.
;             Arg5: Strength.
; Return:     Nothing.

MazeAddGlow proc uses xbx, pLevel:POINTER, pPoint:POINTER, r4Range:REAL4, dColor:DWORD, r4Strength:REAL4
  mov xbx, pLevel
  mov eax, [xbx].$Obj(MazeLevel).dGlowCount
  .if eax < MAZE_MAX_GLOWS
    inc [xbx].$Obj(MazeLevel).dGlowCount
    imul eax, eax, sizeof MAZEGLOW
    lea xcx, [xbx + xax].$Obj(MazeLevel).Glows
    mov xdx, pPoint
    SlCopy [xcx].MAZEGLOW.Pos, [xdx].D3Vector
    m2m [xcx].MAZEGLOW.r4Range, r4Range, eax
    movzx eax, BYTE ptr dColor[0]
    cvtsi2ss xmm0, eax
    movzx eax, BYTE ptr dColor[1]
    cvtsi2ss xmm1, eax
    movzx eax, BYTE ptr dColor[2]
    cvtsi2ss xmm2, eax
    mulss xmm0, r4Strength
    mulss xmm1, r4Strength
    mulss xmm2, r4Strength
    movss [xcx].MAZEGLOW.r4Blue, xmm0
    movss [xcx].MAZEGLOW.r4Green, xmm1
    movss [xcx].MAZEGLOW.r4Red, xmm2
    m2z [xcx].MAZEGLOW.r4Zero
  .endif
  ret
MazeAddGlow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddCaster
; Purpose:    Add a shadow on the floor to the next picture.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3Vector, place on the floor.
;             Arg3: Radius [cells].
;             Arg4: Height, for the length of the shadow.
;             Arg5: Strength, 0..1.
; Return:     Nothing.

MazeAddCaster proc uses xbx xdi xsi, pLevel:POINTER, pPoint:POINTER, r4Radius:REAL4, r4Tall:REAL4, r4Strength:REAL4
  local dLeft:DWORD, r4Best:REAL4, pBest:POINTER, Goal:D3Vector, Diff:D3Vector, r4Amount:REAL4, SumX:REAL4, SumZ:REAL4, SumY:REAL4

  mov xbx, pLevel
  .if [xbx].$Obj(MazeLevel).dCasterCount < MAZE_MAX_CASTERS
    mov eax, [xbx].$Obj(MazeLevel).dCasterCount
    inc [xbx].$Obj(MazeLevel).dCasterCount
    imul eax, eax, sizeof MAZECASTER
    lea xdi, [xbx + xax].$Obj(MazeLevel).Casters
    mov xsi, pPoint
    SlCopy [xdi].MAZECASTER, [xsi].D3Vector
    SlCopy Goal, [xsi].D3Vector
    movss xmm0, Goal.r4Y
    addss xmm0, r4MzQuarter
    movss Goal.r4Y, xmm0
    m2m [xdi].MAZECASTER.r4Radius, r4Radius, eax
    m2m [xdi].MAZECASTER.r4Strength, r4Strength, eax

    ;Mean direction of the lamps, the near ones count more. So the shadow turns slowly
    xorps xmm0, xmm0
    movss SumX, xmm0
    movss SumZ, xmm0
    m2m SumY, $CReal4(-0.05), eax
    lea xsi, [xbx].$Obj(MazeLevel).Lamps
    m2m dLeft, [xbx].$Obj(MazeLevel).dLampCount, eax
    .while dLeft != 0
      SlSub Diff, Goal, [xsi].MAZELAMP
      SlDot Diff, Diff
      comiss xmm0, $CReal4(25.0)                        ;5 cells
      .if CARRY?
        addss xmm0, r4MzHalf
        movss xmm1, r4MzOne
        divss xmm1, xmm0
        mulss xmm1, xmm1
        movss r4Amount, xmm1
        invoke MazeRayOpen, xbx, addr [xsi].MAZELAMP, addr Goal
        .if eax != FALSE
          for Item, <X, Y, Z>
            movss xmm0, Diff.r4&Item
            mulss xmm0, r4Amount
            addss xmm0, Sum&Item
            movss Sum&Item, xmm0
          endm
        .endif
      .endif
      add xsi, sizeof MAZELAMP
      dec dLeft
    .endw
    movss xmm0, SumX
    mulss xmm0, xmm0
    movss xmm1, SumZ
    mulss xmm1, xmm1
    addss xmm0, xmm1
    addss xmm0, r4MzTiny
    sqrtss xmm0, xmm0
    movss xmm2, SumX
    divss xmm2, xmm0
    movss [xdi].MAZECASTER.r4DirX, xmm2
    movss xmm2, SumZ
    divss xmm2, xmm0
    movss [xdi].MAZECASTER.r4DirZ, xmm2
    ;Length: height*distance/height of the lamp
    movss xmm1, SumY
    movss xmm3, r4MzAbsMask
    andps xmm1, xmm3
    addss xmm1, r4MzTiny
    divss xmm0, xmm1
    mulss xmm0, r4Tall
    divss xmm0, r4Radius
    addss xmm0, r4MzOne
    minss xmm0, $CReal4(2.6)                            ;Not longer than about one cell
    movss [xdi].MAZECASTER.r4Long, xmm0
  .endif
  ret
MazeAddCaster endp
