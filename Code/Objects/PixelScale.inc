; ==================================================================================================
; Title:      PixelScale.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of pixel art scaling (Scale2x, Scale3x) and area averaging.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Scale2x and Scale3x (also known as AdvMAME2x/3x, based on EPX) enlarge pixel art by
;             2 or 3 without blurring: every source pixel becomes a 2x2 or 3x3 block, and the
;             corners of a block take the color of a neighbour where an edge continues
;             diagonally. Diagonal edges become smoother, straight edges stay sharp and no new
;             colors are created. This implementation is written from the published description
;             of the algorithm.
;             Downsample reduces an image by area averaging with premultiplied alpha. Together
;             they produce sharp intermediate sizes, e.g. 16 -> 48 (3x) -> 40.
;             ScaleIcon applies both to an HICON and returns a new HICON in the requested size,
;             e.g. to show 16 px icons at 150% (24 px) on a high DPI monitor.
;             Pixel format: 32 bit ARGB DWORDs (BGRA in memory, as a 32 bpp DIB), top-down rows
;             without padding (stride = width * 4).
;             Equal pixels are compared by their full DWORD. Fully transparent pixels should
;             therefore have RGB = 0 (ScaleIcon does this), otherwise they count as different.
;             Downsample sums use 32 bit integers: source width * height <= 16 M pixels.
;             Version C.1.1, December 2026
;               - ScaleBitmap: same as ScaleIcon for bitmaps (any color depth, any new width and
;                 height), returns a 32 bpp top-down DIB section.
; Example:
;   local PS:$Obj(PixelScale), hBigIcon:HICON
;
;   New PS::PixelScale
;   OCall PS::PixelScale.Init, NULL
;   OCall PS::PixelScale.ScaleIcon, hIcon16, 24       ;xax = new HICON (DestroyIcon) or 0
;   mov hBigIcon, xax
;   OCall PS::PixelScale.Done
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     PixelScale
; Purpose:    Scale 32 bit ARGB pixel art images and icons.

Object PixelScale, PixelScaleID, Primer
  VirtualMethod     Downsample,     POINTER, DWORD, DWORD, POINTER, DWORD, DWORD
  VirtualMethod     Scale2x,        POINTER, DWORD, DWORD, POINTER
  VirtualMethod     Scale3x,        POINTER, DWORD, DWORD, POINTER
  VirtualMethod     ScaleBitmap,    HBITMAP, DWORD, DWORD
  VirtualMethod     ScaleIcon,      HICON, DWORD
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Procedure:  PsRowPtr
; Purpose:    Return the address of an image row; the row index is clamped to the image.
; Arguments:  Arg1: -> Image (ARGB DWORDs, stride = width * 4).
;             Arg2: Image width.
;             Arg3: Image height.
;             Arg4: Row index.
;             Arg5: Offset added to the row index (-1, 0, 1).
; Return:     xax -> First pixel of the row.

PsRowPtr proc pImage:POINTER, dWidth:DWORD, dHeight:DWORD, dRow:DWORD, sdOffset:SDWORD
  mov eax, dRow
  add eax, sdOffset
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif eax >= dHeight
    mov eax, dHeight
    dec eax
  .endif
  imul eax, dWidth                                      ;Writing eax clears the upper half of rax
  shl xax, 2
  add xax, pImage
  ret
PsRowPtr endp

; --------------------------------------------------------------------------------------------------
; Method:     PixelScale.Downsample
; Purpose:    Reduce an image by area averaging (premultiplied alpha).
; Arguments:  Arg1: -> Source image.
;             Arg2: Source width.
;             Arg3: Source height.
;             Arg4: -> Destination image (dDstW * dDstH DWORDs).
;             Arg5: Destination width (<= source width).
;             Arg6: Destination height (<= source height).
; Return:     Nothing.
; Note:       Source pixel i covers [i * dDstW, (i + 1) * dDstW), destination pixel j covers
;             [j * dSrcW, (j + 1) * dSrcW) on the same axis. The weight of a source pixel is the
;             overlapping area, the weights of one destination pixel sum up to dSrcW * dSrcH.

Method PixelScale.Downsample, uses xbx xdi xsi, pSrc:POINTER, dSrcW:DWORD, dSrcH:DWORD, \
                                                pDst:POINTER, dDstW:DWORD, dDstH:DWORD
  local dCol:DWORD, dY:DWORD, dSX:DWORD, dSY:DWORD, dSX0:DWORD, dSX1:DWORD, dSY0:DWORD, dSY1:DWORD
  local dStartX:DWORD, dStartY:DWORD, dOvX:DWORD, dOvY:DWORD, dWeight:DWORD, dTotal:DWORD
  local dSumA:DWORD, dSumR:DWORD, dSumG:DWORD, dSumB:DWORD, dPixel:DWORD, dAlpha:DWORD

  ANNOTATION use:pSelf
  mov eax, dSrcW
  mul dSrcH
  mov dTotal, eax                                       ;Sum of the weights of one pixel
  mov xdi, pDst
  mov dY, 0
  .while TRUE
    mov eax, dY
    .break .if eax >= dDstH
    ;Vertical source range of this row
    mul dSrcH
    mov dStartY, eax                                    ;Start of the destination row
    xor edx, edx
    div dDstH
    mov dSY0, eax                                       ;First source row
    mov eax, dStartY
    add eax, dSrcH
    dec eax
    xor edx, edx
    div dDstH
    mov dSY1, eax                                       ;Last source row

    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= dDstW
      mul dSrcW
      mov dStartX, eax
      xor edx, edx
      div dDstW
      mov dSX0, eax
      mov eax, dStartX
      add eax, dSrcW
      dec eax
      xor edx, edx
      div dDstW
      mov dSX1, eax

      xor eax, eax
      mov dSumA, eax
      mov dSumR, eax
      mov dSumG, eax
      mov dSumB, eax
      m2m dSY, dSY0, eax
      .while TRUE
        mov eax, dSY
        .break .if eax > dSY1
        ;Vertical overlap = min(end, (sy + 1) * dDstH) - max(start, sy * dDstH)
        mul dDstH
        mov ecx, eax                                    ;Source row start
        add eax, dDstH                                  ;Source row end
        mov edx, dStartY
        add edx, dSrcH                                  ;Destination row end
        .if eax > edx
          mov eax, edx
        .endif
        .if ecx < dStartY
          mov ecx, dStartY
        .endif
        sub eax, ecx
        mov dOvY, eax

        invoke PsRowPtr, pSrc, dSrcW, dSrcH, dSY, 0
        mov xsi, xax
        m2m dSX, dSX0, eax
        .while TRUE
          mov eax, dSX
          .break .if eax > dSX1
          mul dDstW
          mov ecx, eax
          add eax, dDstW
          mov edx, dStartX
          add edx, dSrcW
          .if eax > edx
            mov eax, edx
          .endif
          .if ecx < dStartX
            mov ecx, dStartX
          .endif
          sub eax, ecx
          mul dOvY
          mov dWeight, eax

          mov edx, dSX
          mov eax, [xsi + 4*xdx]
          mov dPixel, eax
          shr eax, 24
          mov dAlpha, eax
          .if eax != 0
            mul dWeight
            add dSumA, eax
            ;Premultiplied channels: c * a / 255, weighted
            movzx eax, BYTE ptr dPixel + 2              ;Red
            mul dAlpha
            mov ecx, 255
            div ecx
            mul dWeight
            add dSumR, eax
            movzx eax, BYTE ptr dPixel + 1              ;Green
            mul dAlpha
            mov ecx, 255
            div ecx
            mul dWeight
            add dSumG, eax
            movzx eax, BYTE ptr dPixel                  ;Blue
            mul dAlpha
            mov ecx, 255
            div ecx
            mul dWeight
            add dSumB, eax
          .endif
          inc dSX
        .endw
        inc dSY
      .endw

      ;Average and back to straight alpha
      mov eax, dSumA
      xor edx, edx
      div dTotal
      mov dAlpha, eax                                   ;Average alpha
      xor ebx, ebx                                      ;Result pixel
      .if eax != 0
        mov ebx, eax
        shl ebx, 24
        ;c = (sum * 255 / total) / alpha
        mov eax, dSumR
        mov ecx, 255
        mul ecx                                         ;edx::eax = sum * 255
        div dTotal                                      ;Average * 255 (< 65536)
        xor edx, edx
        div dAlpha
        .if eax > 255
          mov eax, 255
        .endif
        shl eax, 16
        or ebx, eax
        mov eax, dSumG
        mov ecx, 255
        mul ecx                                         ;edx::eax = sum * 255
        div dTotal                                      ;Average * 255 (< 65536)
        xor edx, edx
        div dAlpha
        .if eax > 255
          mov eax, 255
        .endif
        shl eax, 8
        or ebx, eax
        mov eax, dSumB
        mov ecx, 255
        mul ecx                                         ;edx::eax = sum * 255
        div dTotal                                      ;Average * 255 (< 65536)
        xor edx, edx
        div dAlpha
        .if eax > 255
          mov eax, 255
        .endif
        or ebx, eax
      .endif
      mov [xdi], ebx
      add xdi, sizeof(DWORD)
      inc dCol
    .endw
    inc dY
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelScale.Scale2x
; Purpose:    Enlarge an image by 2 (Scale2x / AdvMAME2x).
; Arguments:  Arg1: -> Source image.
;             Arg2: Source width.
;             Arg3: Source height.
;             Arg4: -> Destination image (2 * width * 2 * height DWORDs).
; Return:     Nothing.
; Note:            A          E0 E1
;                C P B   =>   E2 E3
;                  D
;             E0 = A if C = A, C <> D and A <> B, otherwise P (the others accordingly).
;             Neighbours outside the image are the border pixels themselves.

Method PixelScale.Scale2x, uses xbx xdi xsi, pSrc:POINTER, dWidth:DWORD, dHeight:DWORD, pDst:POINTER
  local pRowU:POINTER, pRowM:POINTER, pRowD:POINTER, pOut:POINTER, xStride:XWORD
  local dCol:DWORD, dY:DWORD, dPA:DWORD, dPB:DWORD, dPC:DWORD, dPD:DWORD, dPP:DWORD

  ANNOTATION use:pSelf
  mov eax, dWidth
  shl eax, 3                                            ;Destination stride = 2 * width * 4
  mov xStride, xax
  mov dY, 0
  .while TRUE
    mov eax, dY
    .break .if eax >= dHeight
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, -1
    mov pRowU, xax
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, 0
    mov pRowM, xax
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, 1
    mov pRowD, xax
    mov eax, dY
    add eax, eax
    imul xax, xStride
    add xax, pDst
    mov pOut, xax

    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= dWidth
      mov edx, eax                                      ;xdx = x
      mov ebx, eax                                      ;xbx = x - 1 (clamped)
      .if ebx != 0
        dec ebx
      .endif
      lea esi, [eax + 1]                                ;xsi = x + 1 (clamped)
      .if esi >= dWidth
        mov esi, eax
      .endif
      mov xcx, pRowU
      mov eax, [xcx + 4*xdx]
      mov dPA, eax
      mov xcx, pRowD
      mov eax, [xcx + 4*xdx]
      mov dPD, eax
      mov xcx, pRowM
      mov eax, [xcx + 4*xdx]
      mov dPP, eax
      mov eax, [xcx + 4*xbx]
      mov dPC, eax
      mov eax, [xcx + 4*xsi]
      mov dPB, eax

      mov xdi, pOut
      mov xsi, xStride
      ;E0 = (C = A, C <> D, A <> B) ? A : P
      mov eax, dPP
      mov ecx, dPC
      mov edx, dPA
      .if ecx == edx && ecx != dPD && edx != dPB
        mov eax, edx
      .endif
      mov [xdi], eax
      ;E1 = (A = B, A <> C, B <> D) ? B : P
      mov eax, dPP
      mov ecx, dPA
      mov edx, dPB
      .if ecx == edx && ecx != dPC && edx != dPD
        mov eax, edx
      .endif
      mov [xdi + 4], eax
      ;E2 = (D = C, D <> B, C <> A) ? C : P
      mov eax, dPP
      mov ecx, dPD
      mov edx, dPC
      .if ecx == edx && ecx != dPB && edx != dPA
        mov eax, edx
      .endif
      mov [xdi + xsi], eax
      ;E3 = (B = D, B <> A, D <> C) ? D : P
      mov eax, dPP
      mov ecx, dPB
      mov edx, dPD
      .if ecx == edx && ecx != dPA && edx != dPC
        mov eax, edx
      .endif
      mov [xdi + xsi + 4], eax

      add pOut, 2*sizeof(DWORD)
      inc dCol
    .endw
    inc dY
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelScale.Scale3x
; Purpose:    Enlarge an image by 3 (Scale3x / AdvMAME3x).
; Arguments:  Arg1: -> Source image.
;             Arg2: Source width.
;             Arg3: Source height.
;             Arg4: -> Destination image (3 * width * 3 * height DWORDs).
; Return:     Nothing.
; Note:       A B C         E0 E1 E2
;             D E F   =>    E3 E4 E5
;             G H I         E6 E7 E8
;             If B <> H and D <> F:
;               E0 = D = B ? D : E
;               E1 = (D = B and E <> C) or (B = F and E <> A) ? B : E
;               E2 = B = F ? F : E
;               E3 = (D = B and E <> G) or (D = H and E <> A) ? D : E
;               E5 = (B = F and E <> I) or (H = F and E <> C) ? F : E
;               E6 = D = H ? D : E
;               E7 = (D = H and E <> I) or (H = F and E <> G) ? H : E
;               E8 = H = F ? F : E
;             otherwise and for E4: E.

Method PixelScale.Scale3x, uses xbx xdi xsi, pSrc:POINTER, dWidth:DWORD, dHeight:DWORD, pDst:POINTER
  local pRowU:POINTER, pRowM:POINTER, pRowD:POINTER, pOut:POINTER, xStride:XWORD
  local dCol:DWORD, dY:DWORD
  local dPA:DWORD, dPB:DWORD, dPC:DWORD, dPD:DWORD, dPE:DWORD, dPF:DWORD, dPG:DWORD, dPH:DWORD, dPI:DWORD

  ANNOTATION use:pSelf
  mov eax, dWidth
  lea eax, [eax + 2*eax]
  shl eax, 2                                            ;Destination stride = 3 * width * 4
  mov xStride, xax
  mov dY, 0
  .while TRUE
    mov eax, dY
    .break .if eax >= dHeight
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, -1
    mov pRowU, xax
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, 0
    mov pRowM, xax
    invoke PsRowPtr, pSrc, dWidth, dHeight, dY, 1
    mov pRowD, xax
    mov eax, dY
    lea eax, [eax + 2*eax]
    imul xax, xStride
    add xax, pDst
    mov pOut, xax

    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= dWidth
      mov edx, eax                                      ;xdx = x
      mov ebx, eax                                      ;xbx = x - 1 (clamped)
      .if ebx != 0
        dec ebx
      .endif
      lea esi, [eax + 1]                                ;xsi = x + 1 (clamped)
      .if esi >= dWidth
        mov esi, eax
      .endif
      mov xcx, pRowU
      mov eax, [xcx + 4*xbx]
      mov dPA, eax
      mov eax, [xcx + 4*xdx]
      mov dPB, eax
      mov eax, [xcx + 4*xsi]
      mov dPC, eax
      mov xcx, pRowM
      mov eax, [xcx + 4*xbx]
      mov dPD, eax
      mov eax, [xcx + 4*xdx]
      mov dPE, eax
      mov eax, [xcx + 4*xsi]
      mov dPF, eax
      mov xcx, pRowD
      mov eax, [xcx + 4*xbx]
      mov dPG, eax
      mov eax, [xcx + 4*xdx]
      mov dPH, eax
      mov eax, [xcx + 4*xsi]
      mov dPI, eax

      mov xdi, pOut                                     ;Row 0 of the block
      mov xsi, xStride
      mov eax, dPE                                      ;Default for all 9 pixels
      mov [xdi], eax
      mov [xdi + 4], eax
      mov [xdi + 8], eax
      mov [xdi + xsi], eax
      mov [xdi + xsi + 4], eax
      mov [xdi + xsi + 8], eax
      lea xbx, [xdi + 2*xsi]                            ;Row 2 of the block
      mov [xbx], eax
      mov [xbx + 4], eax
      mov [xbx + 8], eax

      mov ecx, dPB
      mov edx, dPD
      .if ecx != dPH && edx != dPF
        ;E0 = D = B ? D : E
        .if edx == ecx
          mov [xdi], edx
        .endif
        ;E1 = (D = B and E <> C) or (B = F and E <> A) ? B : E
        mov eax, dPE
        .if (edx == ecx && eax != dPC) || (ecx == dPF && eax != dPA)
          mov [xdi + 4], ecx
        .endif
        ;E2 = B = F ? F : E
        .if ecx == dPF
          mov [xdi + 8], ecx
        .endif
        ;E3 = (D = B and E <> G) or (D = H and E <> A) ? D : E
        .if (edx == ecx && eax != dPG) || (edx == dPH && eax != dPA)
          mov [xdi + xsi], edx
        .endif
        ;E5 = (B = F and E <> I) or (H = F and E <> C) ? F : E
        mov ecx, dPF
        .if (ecx == dPB && eax != dPI)
          mov [xdi + xsi + 8], ecx
        .else
          mov edx, dPH
          .if (edx == ecx && eax != dPC)
            mov [xdi + xsi + 8], ecx
          .endif
        .endif
        ;E6 = D = H ? D : E
        mov edx, dPD
        .if edx == dPH
          mov [xbx], edx
        .endif
        ;E7 = (D = H and E <> I) or (H = F and E <> G) ? H : E
        mov ecx, dPH
        .if (edx == ecx && eax != dPI)
          mov [xbx + 4], ecx
        .elseif (ecx == dPF && eax != dPG)
          mov [xbx + 4], ecx
        .endif
        ;E8 = H = F ? F : E
        .if ecx == dPF
          mov [xbx + 8], ecx
        .endif
      .endif

      add pOut, 3*sizeof(DWORD)
      inc dCol
    .endw
    inc dY
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelScale.ScaleIcon
; Purpose:    Create a scaled copy of an icon (Scale2x/Scale3x up, area averaging down).
; Arguments:  Arg1: Icon HANDLE (color icon, square).
;             Arg2: New size in pixels.
; Return:     xax = New HICON (destroy it with DestroyIcon) or 0 if failed.
; Note:       Icons without alpha channel get their transparency from the mask.
;             Steps: 16 -> 20: 2x and down, 16 -> 24: 2x and down, 16 -> 32: 2x,
;             16 -> 40: 3x and down, 16 -> 48: 3x, 16 -> 64: 2x and 2x.

Method PixelScale.ScaleIcon, uses xbx xdi xsi, hIcon:HICON, dSize:DWORD
  local II:ICONINFO, Bmp:BITMAP, BMI:BITMAPINFO, hDC:HDC
  local pPix:POINTER, pNew:POINTER, pBits:POINTER, pMaskBits:POINTER
  local dCur:DWORD, dCount:DWORD, dHasAlpha:DWORD, hResult:HICON

  SetObject xsi
  xor eax, eax
  mov hResult, xax
  mov pPix, xax
  invoke GetIconInfo, hIcon, addr II
  .if eax == FALSE
    xor eax, eax
    ExitMethod
  .endif
  .if II.hbmColor == 0 || dSize == 0                    ;Monochrome icons are not supported
    jmp @@Cleanup
  .endif
  invoke GetObject, II.hbmColor, sizeof(BITMAP), addr Bmp
  mov eax, Bmp.bmWidth
  .if eax == 0 || eax != Bmp.bmHeight                   ;Square icons only
    jmp @@Cleanup
  .endif
  mov dCur, eax
  mul eax
  mov dCount, eax

  ;Color bits as 32 bpp top-down DIB
  shl eax, 2
  MemAlloc xax, MEM_INIT_ZERO
  .if xax == NULL
    jmp @@Cleanup
  .endif
  mov pPix, xax
  invoke MemZero, addr BMI, sizeof(BITMAPINFO)
  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.bmiHeader.biWidth, dCur, eax
  mov eax, dCur
  neg eax
  mov BMI.bmiHeader.biHeight, eax                       ;Top-down
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  mov hDC, $invoke(GetDC, 0)
  invoke GetDIBits, hDC, II.hbmColor, 0, dCur, pPix, addr BMI, DIB_RGB_COLORS

  ;Alpha channel present?
  mov dHasAlpha, FALSE
  mov xdi, pPix
  mov ecx, dCount
  .while ecx != 0
    .if BYTE ptr [xdi + 3] != 0
      mov dHasAlpha, TRUE
      .break
    .endif
    add xdi, sizeof(DWORD)
    dec ecx
  .endw

  .if dHasAlpha == FALSE
    ;Transparency from the mask: black = opaque, white = transparent
    mov eax, dCount
    shl eax, 2
    MemAlloc xax, MEM_INIT_ZERO
    .if xax != NULL
      mov pMaskBits, xax
      mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
      m2m BMI.bmiHeader.biWidth, dCur, eax
      mov eax, dCur
      neg eax
      mov BMI.bmiHeader.biHeight, eax
      mov BMI.bmiHeader.biPlanes, 1
      mov BMI.bmiHeader.biBitCount, 32
      mov BMI.bmiHeader.biCompression, BI_RGB
      invoke GetDIBits, hDC, II.hbmMask, 0, dCur, pMaskBits, addr BMI, DIB_RGB_COLORS
      mov xdi, pPix
      mov xbx, pMaskBits
      mov ecx, dCount
      .while ecx != 0
        mov eax, [xbx]
        and eax, 00FFFFFFh
        .if eax == 0
          or BYTE ptr [xdi + 3], 0FFh                   ;Opaque
        .else
          mov DWORD ptr [xdi], 0                        ;Transparent
        .endif
        add xdi, sizeof(DWORD)
        add xbx, sizeof(DWORD)
        dec ecx
      .endw
      MemFree pMaskBits
    .endif
  .endif
  invoke ReleaseDC, 0, hDC

  ;Fully transparent pixels: RGB = 0, so that they compare equal
  mov xdi, pPix
  mov ecx, dCount
  .while ecx != 0
    .if BYTE ptr [xdi + 3] == 0
      mov DWORD ptr [xdi], 0
    .endif
    add xdi, sizeof(DWORD)
    dec ecx
  .endw

  ;Enlarge with 2x / 3x steps until the size is reached
  .while TRUE
    mov eax, dCur
    .break .if eax >= dSize
    mov ebx, 2
    add eax, eax
    .if eax < dSize
      mov eax, dCur
      lea eax, [eax + 2*eax]
      .if eax >= dSize
        mov ebx, 3                                      ;One 3x step reaches the size
      .endif
    .endif
    mov eax, dCur
    mul ebx
    mul eax
    shl eax, 2
    MemAlloc xax
    .if xax == NULL
      jmp @@Cleanup
    .endif
    mov pNew, xax
    .if ebx == 2
      OCall xsi.Scale2x, pPix, dCur, dCur, pNew
    .else
      OCall xsi.Scale3x, pPix, dCur, dCur, pNew
    .endif
    MemFree pPix
    m2m pPix, pNew, xax
    mov eax, dCur
    mul ebx
    mov dCur, eax
  .endw

  ;Reduce to the exact size
  mov eax, dCur
  .if eax != dSize
    mov eax, dSize
    mul eax
    shl eax, 2
    MemAlloc xax
    .if xax == NULL
      jmp @@Cleanup
    .endif
    mov pNew, xax
    OCall xsi.Downsample, pPix, dCur, dCur, pNew, dSize, dSize
    MemFree pPix
    m2m pPix, pNew, xax
    m2m dCur, dSize, eax
  .endif

  ;New icon: 32 bpp DIB section + empty mask (the alpha channel defines the shape)
  invoke DeleteObject, II.hbmColor
  invoke DeleteObject, II.hbmMask
  m2z II.hbmColor
  m2z II.hbmMask
  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.bmiHeader.biWidth, dSize, eax
  mov eax, dSize
  neg eax
  mov BMI.bmiHeader.biHeight, eax
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  mov BMI.bmiHeader.biSizeImage, 0
  invoke CreateDIBSection, 0, addr BMI, DIB_RGB_COLORS, addr pBits, 0, 0
  .if xax == 0
    jmp @@Cleanup
  .endif
  mov II.hbmColor, xax
  mov eax, dSize
  mul eax
  shl eax, 2
  invoke MemClone, pBits, pPix, eax
  ;Monochrome mask: rows are WORD aligned, all bits 0 (opaque, alpha decides)
  mov eax, dSize
  add eax, 15
  shr eax, 4
  shl eax, 1                                            ;Bytes per row
  mul dSize
  MemAlloc xax, MEM_INIT_ZERO
  .if xax != NULL
    mov pMaskBits, xax
    invoke CreateBitmap, dSize, dSize, 1, 1, pMaskBits
    mov II.hbmMask, xax
    MemFree pMaskBits
    .if II.hbmMask != 0
      mov II.fIcon, TRUE
      m2z II.xHotspot
      m2z II.yHotspot
      invoke CreateIconIndirect, addr II
      mov hResult, xax
    .endif
  .endif

@@Cleanup:
  .if pPix != NULL
    MemFree pPix
  .endif
  .if II.hbmColor != 0
    invoke DeleteObject, II.hbmColor
  .endif
  .if II.hbmMask != 0
    invoke DeleteObject, II.hbmMask
  .endif
  mov xax, hResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PixelScale.ScaleBitmap
; Purpose:    Create a scaled copy of a bitmap (Scale2x/Scale3x up, area averaging down).
; Arguments:  Arg1: Bitmap HANDLE (any color depth; must not be selected into a DC).
;             Arg2: New width in pixels.
;             Arg3: New height in pixels.
; Return:     xax = New 32 bpp top-down DIB section HBITMAP (DeleteObject) or 0 if failed.
; Note:       Both axes are enlarged by the same 2x / 3x steps until the new width and height are
;             reached, then Downsample reduces each axis to its exact size (different aspect
;             ratios are possible). A bitmap without alpha channel (all alpha bytes 0, e.g.
;             24 bpp) becomes fully opaque. The largest intermediate image must not exceed 16 M
;             pixels (Downsample).

Method PixelScale.ScaleBitmap, uses xbx xdi xsi, hBitmap:HBITMAP, dWidth:DWORD, dHeight:DWORD
  local Bmp:BITMAP, BMI:BITMAPINFO, hDC:HDC, pPix:POINTER, pNew:POINTER, pBits:POINTER
  local dCurW:DWORD, dCurH:DWORD, dCount:DWORD, dHasAlpha:DWORD, hResult:HBITMAP

  SetObject xsi
  xor eax, eax
  mov hResult, xax
  mov pPix, xax
  .if dWidth == 0 || dHeight == 0
    ExitMethod
  .endif
  invoke GetObject, hBitmap, sizeof(BITMAP), addr Bmp
  .if eax == 0
    xor eax, eax
    ExitMethod
  .endif
  m2m dCurW, Bmp.bmWidth, eax
  mov eax, Bmp.bmHeight
  .if SDWORD ptr eax < 0
    neg eax
  .endif
  mov dCurH, eax
  .if dCurW == 0 || eax == 0
    xor eax, eax
    ExitMethod
  .endif
  mul dCurW
  mov dCount, eax

  ;Pixels as 32 bpp top-down DIB
  shl eax, 2
  MemAlloc xax, MEM_INIT_ZERO
  .if xax == NULL
    jmp @@Cleanup
  .endif
  mov pPix, xax
  invoke MemZero, addr BMI, sizeof(BITMAPINFO)
  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.bmiHeader.biWidth, dCurW, eax
  mov eax, dCurH
  neg eax
  mov BMI.bmiHeader.biHeight, eax                       ;Top-down
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  mov hDC, $invoke(GetDC, 0)
  invoke GetDIBits, hDC, hBitmap, 0, dCurH, pPix, addr BMI, DIB_RGB_COLORS
  mov ebx, eax                                          ;Scan lines read
  invoke ReleaseDC, 0, hDC
  .if ebx == 0
    jmp @@Cleanup
  .endif

  ;No alpha channel => opaque, otherwise fully transparent pixels get RGB = 0
  mov dHasAlpha, FALSE
  mov xdi, pPix
  mov ecx, dCount
  .while ecx != 0
    .if BYTE ptr [xdi + 3] != 0
      mov dHasAlpha, TRUE
      .break
    .endif
    add xdi, sizeof(DWORD)
    dec ecx
  .endw
  mov xdi, pPix
  mov ecx, dCount
  .while ecx != 0
    .if dHasAlpha == FALSE
      or BYTE ptr [xdi + 3], 0FFh
    .elseif BYTE ptr [xdi + 3] == 0
      mov DWORD ptr [xdi], 0
    .endif
    add xdi, sizeof(DWORD)
    dec ecx
  .endw

  ;Enlarge with 2x / 3x steps until both sizes are reached
  .while TRUE
    mov eax, dCurW
    mov ecx, dCurH
    .break .if eax >= dWidth && ecx >= dHeight
    mov ebx, 2
    add eax, eax
    add ecx, ecx
    .if eax < dWidth || ecx < dHeight                   ;One 2x step is not enough
      mov eax, dCurW
      lea eax, [eax + 2*eax]
      mov ecx, dCurH
      lea ecx, [ecx + 2*ecx]
      .if eax >= dWidth && ecx >= dHeight
        mov ebx, 3                                      ;One 3x step reaches both sizes
      .endif
    .endif
    mov eax, dCurW
    mul ebx
    mov edi, eax                                        ;New width
    mov eax, dCurH
    mul ebx
    mul edi
    shl eax, 2
    MemAlloc xax
    .if xax == NULL
      jmp @@Cleanup
    .endif
    mov pNew, xax
    .if ebx == 2
      OCall xsi.Scale2x, pPix, dCurW, dCurH, pNew
    .else
      OCall xsi.Scale3x, pPix, dCurW, dCurH, pNew
    .endif
    MemFree pPix
    m2m pPix, pNew, xax
    mov eax, dCurW
    mul ebx
    mov dCurW, eax
    mov eax, dCurH
    mul ebx
    mov dCurH, eax
  .endw

  ;Reduce to the exact size
  mov eax, dCurW
  mov ecx, dCurH
  .if eax != dWidth || ecx != dHeight
    mov eax, dWidth
    mul dHeight
    shl eax, 2
    MemAlloc xax
    .if xax == NULL
      jmp @@Cleanup
    .endif
    mov pNew, xax
    OCall xsi.Downsample, pPix, dCurW, dCurH, pNew, dWidth, dHeight
    MemFree pPix
    m2m pPix, pNew, xax
  .endif

  ;New bitmap: 32 bpp top-down DIB section
  mov BMI.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BMI.bmiHeader.biWidth, dWidth, eax
  mov eax, dHeight
  neg eax
  mov BMI.bmiHeader.biHeight, eax
  mov BMI.bmiHeader.biPlanes, 1
  mov BMI.bmiHeader.biBitCount, 32
  mov BMI.bmiHeader.biCompression, BI_RGB
  mov BMI.bmiHeader.biSizeImage, 0
  invoke CreateDIBSection, 0, addr BMI, DIB_RGB_COLORS, addr pBits, 0, 0
  .if xax != 0
    mov hResult, xax
    mov eax, dWidth
    mul dHeight
    shl eax, 2
    invoke MemClone, pBits, pPix, eax
  .endif

@@Cleanup:
  .if pPix != NULL
    MemFree pPix
  .endif
  mov xax, hResult
MethodEnd

endif
