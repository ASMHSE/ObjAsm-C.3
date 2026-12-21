; ==================================================================================================
; Title:      SimpleImageList.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of windows Imagelist objects.
; Notes:      Include CommCtrl.inc & Comctl32.lib
;             Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, November 2026
;               - Done: calls the ancestor Done method and resets hImageList.
;               - Init: calls the ancestor Init method first and returns the ImageList handle.
;               - RemoveAll: removes all images with a single API call.
;               - Documentation corrections.
; ==================================================================================================


IL_GrowFactor    equ    5

; --------------------------------------------------------------------------------------------------
; Object:     SimpleImageList
; Purpose:    Implement a thin wrapper around the ImageList GDI object.
;             An ImageList is a collection of same-sized images, each of which can be referred to by
;             its index. Image lists are used to efficiently manage large sets of icons or bitmaps.
;             All images in an image list are contained in a single, wide bitmap in screen device
;             format.

Object SimpleImageList, SimpleImageListID, Streamable
  VirtualMethod       Append,           HBITMAP
  RedefineMethod      Done
  VirtualMethod       Draw,             DWORD, HDC, DWORD, DWORD
  VirtualMethod       GetCount
  VirtualMethod       GetInfo,          DWORD, POINTER
  VirtualMethod       GetSize,          PPOINT
  RedefineMethod      Init,             POINTER, DWORD, DWORD, DWORD
  VirtualMethod       Remove,           DWORD
  VirtualMethod       RemoveAll
  VirtualMethod       Replace,          DWORD, HBITMAP

  DefineVariable      hImageList,       HIMAGELIST,   0
  RedefineMethod      Load,             $ObjPtr(Stream), PDESER_INFO
  RedefineMethod      Store,            $ObjPtr(Stream)
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
;Helpers for the stream persistence of the images (32 bpp, top-down pixel data)

;Read a complete ImageList bitmap. Return: xax -> pixels (MemFree) or NULL, [pStride] = line size

SilGetBits proc private uses xdi hBmp:HBITMAP, pStride:POINTER
  local Bmp:BITMAP, BmpHdr:BITMAPINFOHEADER, hDC:HDC

  xor edi, edi
  .if hBmp != 0
    invoke GetObject, hBmp, sizeof(Bmp), addr Bmp
    .if eax != 0
      invoke MemZero, addr BmpHdr, sizeof(BmpHdr)
      mov BmpHdr.biSize, sizeof(BITMAPINFOHEADER)
      mov eax, Bmp.bmWidth
      mov BmpHdr.biWidth, eax
      shl eax, 2                                        ;32 bpp
      mov xcx, pStride
      mov DWORD ptr [xcx], eax
      mul Bmp.bmHeight
      MemAlloc eax, MEM_INIT_ZERO
      .if xax != NULL
        mov xdi, xax
        mov eax, Bmp.bmHeight
        neg eax
        mov BmpHdr.biHeight, eax                        ;Top-down
        mov BmpHdr.biPlanes, 1
        mov BmpHdr.biBitCount, 32
        mov BmpHdr.biCompression, BI_RGB
        mov hDC, $invoke(GetDC, 0)
        invoke GetDIBits, hDC, hBmp, 0, Bmp.bmHeight, xdi, addr BmpHdr, DIB_RGB_COLORS
        invoke ReleaseDC, 0, hDC
      .endif
    .endif
  .endif
  mov xax, xdi
  ret
SilGetBits endp

;Write all pixels back into an ImageList bitmap (32 bpp, top-down)

SilSetBits proc private hBmp:HBITMAP, pBits:POINTER
  local Bmp:BITMAP, BmpHdr:BITMAPINFOHEADER, hDC:HDC

  invoke GetObject, hBmp, sizeof(Bmp), addr Bmp
  .if eax != 0
    invoke MemZero, addr BmpHdr, sizeof(BmpHdr)
    mov BmpHdr.biSize, sizeof(BITMAPINFOHEADER)
    m2m BmpHdr.biWidth, Bmp.bmWidth, eax
    mov eax, Bmp.bmHeight
    neg eax
    mov BmpHdr.biHeight, eax                            ;Top-down
    mov BmpHdr.biPlanes, 1
    mov BmpHdr.biBitCount, 32
    mov BmpHdr.biCompression, BI_RGB
    mov hDC, $invoke(GetDC, 0)
    invoke SetDIBits, hDC, hBmp, 0, Bmp.bmHeight, pBits, addr BmpHdr, DIB_RGB_COLORS
    invoke ReleaseDC, 0, hDC
  .endif
  ret
SilSetBits endp

;Write the pixels of one image. Zeros are written if the bitmap could not be read (pBits = NULL)

SilWriteBmp proc private uses xbx xdi xsi pStream:POINTER, pBits:POINTER, dStride:DWORD, \
                                          pRect:POINTER, dWidth:DWORD, dHeight:DWORD
  .if pBits != NULL
    mov xcx, pRect
    mov eax, [xcx].RECT.top
    mul dStride
    mov xdi, pBits
    add xdi, xax
    mov xcx, pRect
    mov eax, [xcx].RECT.left
    lea xdi, [xdi + sizeof(DWORD)*xax]                  ;xdi -> first pixel of the image
    mov esi, dWidth
    shl esi, 2
    mov ebx, dHeight
    .while ebx != 0
      OCall pStream::Stream.BinWrite, xdi, esi
      mov eax, dStride
      add xdi, xax
      dec ebx
    .endw
  .else
    mov eax, dWidth
    mul dHeight
    mov ebx, eax
    .while ebx != 0
      OCall pStream::Stream.BinWrite32, 0
      dec ebx
    .endw
  .endif
  ret
SilWriteBmp endp

;Create a bitmap from 32 bpp top-down pixels. Return: xax = HBITMAP

SilMakeBmp proc private uses xdi pBits:POINTER, dWidth:DWORD, dHeight:DWORD, dMono:DWORD
  local BmpHdr:BITMAPINFOHEADER, pDibBits:POINTER, hDC:HDC

  invoke MemZero, addr BmpHdr, sizeof(BmpHdr)
  mov BmpHdr.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmpHdr.biWidth, dWidth, eax
  mov eax, dHeight
  neg eax
  mov BmpHdr.biHeight, eax                              ;Top-down
  mov BmpHdr.biPlanes, 1
  mov BmpHdr.biBitCount, 32
  mov BmpHdr.biCompression, BI_RGB
  mov hDC, $invoke(GetDC, 0)
  .if dMono != FALSE
    invoke CreateBitmap, dWidth, dHeight, 1, 1, NULL
    mov xdi, xax
    .if xax != 0
      invoke SetDIBits, hDC, xdi, 0, dHeight, pBits, addr BmpHdr, DIB_RGB_COLORS
    .endif
  .else
    invoke CreateDIBSection, hDC, addr BmpHdr, DIB_RGB_COLORS, addr pDibBits, 0, 0
    mov xdi, xax
    .if xax != 0
      mov eax, dWidth
      mul dHeight
      shl eax, 2
      invoke MemClone, pDibBits, pBits, eax
    .endif
  .endif
  invoke ReleaseDC, 0, hDC
  mov xax, xdi
  ret
SilMakeBmp endp

;Copy the stored pixels of all images into the ImageList bitmap. ImageList_Add premultiplies the
;colors of images with alpha channel, but the stored pixels are already premultiplied.

SilRestoreBits proc private uses xbx xdi xsi hImageList:HANDLE, pColors:POINTER, \
                                             dCount:DWORD, dWidth:DWORD, dHeight:DWORD
  local ImgInfo:IMAGEINFO, pImage:POINTER, dStride:DWORD, dIndex:DWORD, dRowSize:DWORD

  invoke ImageList_GetImageInfo, hImageList, 0, addr ImgInfo
  .if eax != FALSE
    mov pImage, $invoke(SilGetBits, ImgInfo.hbmImage, addr dStride)
    .if xax != NULL
      mov eax, dWidth
      shl eax, 2
      mov dRowSize, eax
      mov xsi, pColors
      mov dIndex, 0
      .while TRUE
        mov eax, dIndex
        .break .if eax >= dCount
        invoke ImageList_GetImageInfo, hImageList, dIndex, addr ImgInfo
        .break .if eax == FALSE
        mov eax, ImgInfo.rcImage.top
        mul dStride
        mov xdi, pImage
        add xdi, xax
        mov eax, ImgInfo.rcImage.left
        lea xdi, [xdi + sizeof(DWORD)*xax]
        mov ebx, dHeight
        .while ebx != 0
          invoke MemClone, xdi, xsi, dRowSize
          mov eax, dRowSize
          add xsi, xax
          mov eax, dStride
          add xdi, xax
          dec ebx
        .endw
        inc dIndex
      .endw
      invoke SilSetBits, ImgInfo.hbmImage, pImage
      MemFree pImage
    .endif
  .endif
  ret
SilRestoreBits endp

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Append
; Purpose:    Append a new image to the ImageList. The ImageList copies the image, so the caller
;             remains responsible for deleting hImage (DeleteObject) after this call.
; Arguments:  Arg1: Image handle.
; Return:     eax = Image index into the ImageList. -1 if failed.

Method SimpleImageList.Append,, hImage:HBITMAP
  SetObject xcx
  invoke ImageList_Add, [xcx].hImageList, hImage, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Done
; Purpose:    Finalize the object and destroy the ImageList.
; Arguments:  None.
; Return:     Nothing.

Method SimpleImageList.Done, uses xsi
  SetObject xsi
  .if [xsi].hImageList != 0
    invoke ImageList_Destroy, [xsi].hImageList
    mov [xsi].hImageList, 0                             ;No dangling handle (2nd Done)
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Draw
; Purpose:    Draw an image on a DC at the specified coordinates.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
; Return:     Nothing.

Method SimpleImageList.Draw,, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD
  SetObject xcx
  invoke ImageList_Draw, [xcx].hImageList, dIndex, hDC, dPx, dPy, ILD_NORMAL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.GetCount
; Purpose:    Return the number of images in the ImageList.
; Arguments:  None.
; Return:     eax = Number of images.

Method SimpleImageList.GetCount
  SetObject xcx
  invoke ImageList_GetImageCount, [xcx].hImageList
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.GetInfo
; Purpose:    Return information about an image in the ImageList.
; Arguments:  Arg1: Image index.
;             Arg2: -> IMAGEINFO structure.
; Return:     eax = TRUE if succeeded. FALSE if failed.

Method SimpleImageList.GetInfo,, dIndex:DWORD, pInfo:POINTER
  SetObject xcx
  invoke ImageList_GetImageInfo, [xcx].hImageList, dIndex, pInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.GetSize
; Purpose:    Return the width and height of the images in the list.
; Arguments:  Arg1: -> POINT structure (x = width, y = height).
; Return:     eax = Zero if failed.

Method SimpleImageList.GetSize,, pPoint:PPOINT
  SetObject xcx
  mov xax, pPoint
  add xax, sizeof(SDWORD)
  invoke ImageList_GetIconSize, [xcx].hImageList, pPoint, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Init
; Purpose:    Initialize the object and create the ImageList.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Image X size in pixels.
;             Arg3: Image Y size in pixels.
;             Arg4: Number of images that the image list initially contains.
; Return:     xax = ImageList handle or zero if failed.

Method SimpleImageList.Init, uses xsi, pOwner:POINTER, dSX:DWORD, dSY:DWORD, dInitCount:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke ImageList_Create, dSX, dSY, ILC_COLOR32, dInitCount, IL_GrowFactor
  mov [xsi].hImageList, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Load
; Purpose:    Load the ImageList from a stream. The ImageList is created again with the stored
;             image size and flags.
; Arguments:  Arg1: -> Stream object.
;             Arg2: -> DESER_INFO.
; Return:     eax = Error code.

Method SimpleImageList.Load, uses xbx xdi xsi, pStream:$ObjPtr(Stream), pDeserInfo:PDESER_INFO
  local dCX:DWORD, dCY:DWORD, dCount:DWORD, dFlags:DWORD, hBmpColor:HBITMAP
  local pColors:POINTER, pColor:POINTER, pMask:POINTER, dSize:DWORD

  SetObject xsi
  ACall xsi.Load, pStream, pDeserInfo                   ;Load ancestor object
  .if [xsi].hImageList != 0
    invoke ImageList_Destroy, [xsi].hImageList
    mov [xsi].hImageList, 0
  .endif
  mov dCX, $32($OCall(pStream::Stream.BinRead32))
  mov dCY, $32($OCall(pStream::Stream.BinRead32))
  mov dCount, $32($OCall(pStream::Stream.BinRead32))
  mov dFlags, $32($OCall(pStream::Stream.BinRead32))
  .if dCX != 0 && dCY != 0
    invoke ImageList_Create, dCX, dCY, dFlags, dCount, IL_GrowFactor
    mov [xsi].hImageList, xax
    mov eax, dCX
    mul dCY
    shl eax, 2
    mov dSize, eax                                      ;32 bpp
    .if dCount != 0
      mul dCount                                        ;Colors of all images + 1 mask
      add eax, dSize
      MemAlloc eax
      .if xax == NULL
        OCall xsi.ErrorReport, NULL, STM_OUT_OF_MEMORY
        mov eax, STM_OUT_OF_MEMORY
        ExitMethod
      .endif
      mov pColors, xax
      mov pColor, xax
      mov eax, dSize
      mul dCount
      add xax, pColors
      mov pMask, xax
      xor ebx, ebx
      .while ebx < dCount
        OCall pStream::Stream.BinRead, pColor, dSize
        invoke SilMakeBmp, pColor, dCX, dCY, FALSE
        mov hBmpColor, xax
        xor edi, edi
        .ifBitSet dFlags, ILC_MASK
          OCall pStream::Stream.BinRead, pMask, dSize
          invoke SilMakeBmp, pMask, dCX, dCY, TRUE
          mov xdi, xax
        .endif
        .if [xsi].hImageList != 0
          invoke ImageList_Add, [xsi].hImageList, hBmpColor, xdi
        .endif
        invoke DeleteObject, hBmpColor
        .if xdi != 0
          invoke DeleteObject, xdi
        .endif
        mov eax, dSize
        add pColor, xax
        inc ebx
      .endw
      .if [xsi].hImageList != 0
        invoke SilRestoreBits, [xsi].hImageList, pColors, dCount, dCX, dCY
      .endif
      MemFree pColors
    .endif
  .endif
  xor eax, eax                                          ;OBJ_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Remove
; Purpose:    Remove an image from the ImageList.
; Arguments:  Arg1: Index of the image that will be removed.
; Return:     eax = TRUE if succeeded, FALSE if failed.

Method SimpleImageList.Remove,, dIndex:DWORD
  SetObject xcx
  invoke ImageList_Remove, [xcx].hImageList, dIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.RemoveAll
; Purpose:    Remove all images from the ImageList.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, FALSE if failed.

Method SimpleImageList.RemoveAll
  SetObject xcx
  invoke ImageList_Remove, [xcx].hImageList, -1         ;-1 => remove all images
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Replace
; Purpose:    Replace an image in the ImageList. The ImageList copies the image, so the caller
;             remains responsible for deleting hImage (DeleteObject) after this call.
; Arguments:  Arg1: Index of the image that will be replaced.
;             Arg2: New Image handle.
; Return:     eax = TRUE if succeeded. FALSE if failed.

Method SimpleImageList.Replace,, dIndex:DWORD, hImage:HBITMAP
  SetObject xcx
  invoke ImageList_Replace, [xcx].hImageList, dIndex, hImage, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleImageList.Store
; Purpose:    Store the ImageList in a stream: image size, flags and 32 bpp pixel data of each
;             image (and its mask if the ImageList has one).
; Arguments:  Arg1: -> Stream object.
; Return:     Nothing.

Method SimpleImageList.Store, uses xbx xdi xsi, pStream:$ObjPtr(Stream)
  local dCX:DWORD, dCY:DWORD, dCount:DWORD, dFlags:DWORD, ImgInfo:IMAGEINFO
  local pImage:POINTER, dImageStride:DWORD, pMask:POINTER, dMaskStride:DWORD

  SetObject xsi
  ACall xsi.Store, pStream                              ;Store ancestor object
  xor eax, eax
  mov dCX, eax
  mov dCY, eax
  mov dCount, eax
  mov pImage, xax
  mov pMask, xax
  mov dFlags, ILC_COLOR32
  .if [xsi].hImageList != 0
    invoke ImageList_GetIconSize, [xsi].hImageList, addr dCX, addr dCY
    mov dCount, $32($invoke(ImageList_GetImageCount, [xsi].hImageList))
    .if eax != 0
      invoke ImageList_GetImageInfo, [xsi].hImageList, 0, addr ImgInfo
      .if eax != FALSE
        ;All images are in one bitmap. ImageList_GetIcon is not used because it clears the pixels
        ;under the mask, which are visible in images with alpha channel.
        mov pImage, $invoke(SilGetBits, ImgInfo.hbmImage, addr dImageStride)
        .if ImgInfo.hbmMask != 0
          or dFlags, ILC_MASK
          mov pMask, $invoke(SilGetBits, ImgInfo.hbmMask, addr dMaskStride)
        .endif
      .endif
    .else
      invoke GetObjectID, xsi
      .if eax == MaskedImageListID
        or dFlags, ILC_MASK
      .endif
    .endif
  .endif
  OCall pStream::Stream.BinWrite32, dCX
  OCall pStream::Stream.BinWrite32, dCY
  OCall pStream::Stream.BinWrite32, dCount
  OCall pStream::Stream.BinWrite32, dFlags

  xor ebx, ebx
  .while ebx < dCount
    invoke ImageList_GetImageInfo, [xsi].hImageList, ebx, addr ImgInfo
    invoke SilWriteBmp, pStream, pImage, dImageStride, addr ImgInfo.rcImage, dCX, dCY
    .ifBitSet dFlags, ILC_MASK
      invoke SilWriteBmp, pStream, pMask, dMaskStride, addr ImgInfo.rcImage, dCX, dCY
    .endif
    inc ebx
  .endw
  .if pImage != NULL
    MemFree pImage
  .endif
  .if pMask != NULL
    MemFree pMask
  .endif
MethodEnd

endif
