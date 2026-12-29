; ==================================================================================================
; Title:      Bmp2Rgn_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - All scan lines are read with a single GetDIBits call and short loops search the
;                 beginning and the end of each rectangle.
;               - Buffer size corrected for odd bitmap widths (a line can hold width/2 + 1/2
;                 rectangles).
;               - The function fails if GetDIBits fails.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  Bmp2Rgn
; Purpose:    Create a GDI region based on a device dependant or independent bitmap (DDB or DIB).
;             This region is defined by the non transparent area delimited by the transparent color.
; Arguments:  Arg1: Bitmap HANDLE.
;             Arg2: RGB transparent color.
; Return:     eax = Region HANDLE or zero if failed.

.code
align ALIGN_CODE
Bmp2Rgn proc uses xbx xdi xsi hBmp:HANDLE, dTransparentColor:DWORD
  local Bmp:BITMAP, BmpInfoHdr:BITMAPINFOHEADER, hDC:HDC
  local pBuffer:POINTER, pRectBuffer:POINTER, dLine:DWORD, xLineSize:XWORD

  invoke GetObject, hBmp, sizeof(Bmp), addr Bmp
  .if xax != 0
    mov ecx, dTransparentColor                          ;RGB => BGR color as found in memory
    rol ecx, 8                                          ;  RR GG BB AA
    ror cx, 8                                           ;  RR GG AA BB
    rol ecx, 16                                         ;  AA BB RR GG
    ror cx, 8                                           ;  AA BB GG RR
    mov dTransparentColor, ecx

    mov eax, Bmp.bmHeight
    cdq                                                 ;Absolute value
    xor eax, edx
    sub eax, edx
    mov Bmp.bmHeight, eax
    neg eax                                             ;Top-down
    mov BmpInfoHdr.biHeight, eax
    mov eax, Bmp.bmWidth
    mov BmpInfoHdr.biWidth, eax
    shl eax, $Log2(sizeof(DWORD))
    mov xLineSize, xax
    mul Bmp.bmHeight
    mov BmpInfoHdr.biSizeImage, eax
    mov ebx, eax                                        ;ebx = size of all pixels
    m2z BmpInfoHdr.biXPelsPerMeter
    m2z BmpInfoHdr.biYPelsPerMeter
    m2z BmpInfoHdr.biClrUsed
    m2z BmpInfoHdr.biClrImportant
    mov BmpInfoHdr.biSize, sizeof(BmpInfoHdr)
    mov BmpInfoHdr.biPlanes, 1
    mov BmpInfoHdr.biBitCount, 32
    mov BmpInfoHdr.biCompression, BI_RGB

    mov eax, Bmp.bmWidth                                ;Maximal number of rectangles in a line:
    inc eax                                             ;  (width + 1)/2
    shr eax, 1
    mul Bmp.bmHeight
    shl eax, $Log2(sizeof(RECT))
    lea eax, [eax + ebx + sizeof(RGNDATAHEADER)]
    invoke VirtualAlloc, NULL, eax, MEM_RESERVE or MEM_COMMIT, PAGE_READWRITE
    .if xax != NULL
      mov pBuffer, xax
      add xax, xbx
      mov pRectBuffer, xax
      mov hDC, $invoke(GetDC, 0)
      invoke GetDIBits, hDC, hBmp, 0, Bmp.bmHeight, pBuffer, addr BmpInfoHdr, DIB_RGB_COLORS
      mov ebx, eax                                      ;ebx = number of scan lines or 0
      invoke ReleaseDC, 0, hDC
      .if ebx != 0
        mov xdi, pRectBuffer
        add xdi, sizeof(RGNDATAHEADER)                  ;xdi -> next RECT
        mov xsi, pBuffer                                ;xsi -> next pixel
        mov edx, dTransparentColor
        m2z dLine
        .repeat
          mov xbx, xsi                                  ;xbx -> scan line
          mov xcx, xsi
          add xcx, xLineSize                            ;xcx -> end of the scan line
@@Transparent:
          cmp xsi, xcx
          jae @@EndOfLine
          mov eax, [xsi]
          add xsi, sizeof(DWORD)
          and eax, 00FFFFFFh                            ;Ignore alpha value
          cmp eax, edx
          je @@Transparent

          lea xax, [xsi - sizeof(DWORD)]                ;Start a new RECT
          sub xax, xbx
          shr eax, $Log2(sizeof(DWORD))
          mov [xdi].RECT.left, eax
          mov eax, dLine
          mov [xdi].RECT.top, eax
          inc eax
          mov [xdi].RECT.bottom, eax
@@Visible:
          cmp xsi, xcx
          jae @@CloseRect                               ;xsi -> behind the last pixel
          mov eax, [xsi]
          and eax, 00FFFFFFh                            ;Ignore alpha value
          add xsi, sizeof(DWORD)
          cmp eax, edx
          jne @@Visible
          sub xsi, sizeof(DWORD)                        ;xsi -> first transparent pixel
@@CloseRect:
          mov xax, xsi
          sub xax, xbx
          shr eax, $Log2(sizeof(DWORD))
          mov [xdi].RECT.right, eax
          add xdi, sizeof(RECT)
          jmp @@Transparent

@@EndOfLine:
          inc dLine
          mov eax, dLine
        .until eax >= Bmp.bmHeight

        mov xcx, pRectBuffer
        sub xdi, xcx                                    ;edi = used size
        lea eax, [edi - sizeof(RGNDATAHEADER)]
        mov [xcx].RGNDATAHEADER.nRgnSize, eax
        shr eax, $Log2(sizeof(RECT))
        mov [xcx].RGNDATAHEADER.nCount, eax
        mov [xcx].RGNDATAHEADER.dwSize, sizeof(RGNDATAHEADER)
        mov [xcx].RGNDATAHEADER.iType, RDH_RECTANGLES
        invoke ExtCreateRegion, NULL, edi, pRectBuffer
        mov xbx, xax
      .endif
      invoke VirtualFree, pBuffer, 0, MEM_RELEASE
      mov xax, xbx
    .endif
  .endif
  ret
Bmp2Rgn endp
