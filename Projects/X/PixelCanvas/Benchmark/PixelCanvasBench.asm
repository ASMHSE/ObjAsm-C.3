; ==================================================================================================
; Title:      PixelCanvasBench.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Compare the speed of PixelCanvas_SCL, PixelCanvas_SSE2 and PixelCanvas_AVX2.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Build:  Make.cmd [32|64]. RunBenchmark.cmd builds and runs both programs.
;             Run:    The results are written to PixelCanvasBench_XX.txt. Each value is the best time of
;                     ROUNDS measurements in microseconds per call. The 3 objects are measured
;                     alternately, so that changes of the CPU clock affect all of them.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
BENCH_SYSTEM  textequ <WIN64>                           ;See BUILD_PRE.cmd
ifidn @Environ(PXC_BENCH_CFG), <32>
  BENCH_SYSTEM  textequ <WIN32>
endif

if 0                                                    ;Not assembled: default targets for OA_TARGET.cmd
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)
endif
% SysSetup OOP, BENCH_SYSTEM, WIDE_STRING, CPU(SSE2, FPU)

% include &COMPath&COM.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\OleCtl.inc
% include &IncPath&Windows\sGUID.inc
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\Ole32.lib

MakeObjects Primer, Stream, Pixelmap
MakeObjects PixelCanvas

CANVAS_SIZE       equ   1024
ROUNDS            equ   7
MIN_TICKS_DIV     equ   1000                            ;Shortest measurement: 1/1000 s

.const
align 4
dSizes        DWORD     8, 15, 32, 128, 1000, 0

.data
align ALIGN_DATA
CanvasSCL     $ObjInst(PixelCanvas_SCL)
CanvasSSE2    $ObjInst(PixelCanvas_SSE2)
CanvasAVX2    $ObjInst(PixelCanvas_AVX2)
Source        $ObjInst(PixelCanvas_SSE2)
Tile          $ObjInst(PixelCanvas_SSE2)
dVariants     DWORD     3
dSeed         DWORD     12345
dKey          DWORD     $RGB(1, 2, 3)

.data?
align ALIGN_DATA
qFreq         QWORD     ?
qStart        QWORD     ?
qEnd          QWORD     ?
qBest         QWORD     3 dup(?)                        ;Ticks
dBestCalls    DWORD     3 dup(?)
hFile         HANDLE    ?
dSize         DWORD     ?
AreaRct       RECT      {}
AreaPnt       POINT     {}
Curve         REAL4     8 dup(?)
cText         CHRA      1024 dup(?)

.code
; --------------------------------------------------------------------------------------------------
; Macro:      BenchOp
; Purpose:    Create a procedure that calls a method with each of the 3 objects.
; Arguments:  Arg1: Procedure name.
;             Arg2: Method name and arguments.
; Uses:       Arguments of the procedure: variant (0..2), number of calls.

BenchOp macro ProcName:req, Mtd:req, Args:vararg
  ProcName proc uses xbx dVariant:DWORD, dCalls:DWORD
    mov ebx, dCalls
    .if dVariant == 0
      .repeat
        OCall CanvasSCL::PixelCanvas_SCL.Mtd, Args
        dec ebx
      .until ZERO?
    .elseif dVariant == 1
      .repeat
        OCall CanvasSSE2::PixelCanvas_SSE2.Mtd, Args
        dec ebx
      .until ZERO?
    .else
      .repeat
        OCall CanvasAVX2::PixelCanvas_AVX2.Mtd, Args
        dec ebx
      .until ZERO?
    .endif
    ret
  ProcName endp
endm

BenchProc     typedef proto :DWORD, :DWORD
PBenchProc    typedef ptr BenchProc

BenchOp Bench0, Blit, addr Source, addr AreaRct, AreaPnt, 255, PXC_BLT_COPY, 0
BenchOp Bench1, Blit, addr Source, addr AreaRct, AreaPnt, 128, PXC_BLT_COPY, 0
BenchOp Bench2, Blit, addr Source, addr AreaRct, AreaPnt, 255, PXC_BLT_SRCALPHA, 0
BenchOp Bench3, Blit, addr Source, addr AreaRct, AreaPnt, 255, PXC_BLT_PREMUL, 0
BenchOp Bench4, Blit, addr Source, addr AreaRct, AreaPnt, 255, PXC_BLT_COLORKEY, dKey
BenchOp Bench5, Blit, addr Source, addr AreaRct, AreaPnt, 255, PXC_BLT_ADD, 0
BenchOp Bench6, Blit, addr Source, addr AreaRct, AreaPnt, 200, PXC_BLT_SUB, 0
BenchOp Bench7, BlitTint, addr Source, addr AreaRct, AreaPnt, $RGB(200, 100, 50, 128)
BenchOp Bench8, BlitTile, addr Tile, NULL, addr AreaRct, AreaPnt, 255, PXC_BLT_COPY, 0
BenchOp Bench9, BlitTile, addr Tile, NULL, addr AreaRct, AreaPnt, 255, PXC_BLT_SRCALPHA, 0
BenchOp Bench10, FillArea, addr AreaRct, $RGB(200, 100, 50, 128), PXC_OP_COPY
BenchOp Bench11, FillArea, addr AreaRct, $RGB(200, 100, 50, 128), PXC_OP_BLEND
BenchOp Bench12, FillArea, addr AreaRct, $RGB(200, 100, 50, 128), PXC_OP_ADD
BenchOp Bench13, FillArea, addr AreaRct, $RGB(200, 100, 50, 128), PXC_OP_XOR
BenchOp Bench14, DrawSmoothPolyline, addr Curve, 2, $CReal4(3.0), $RGB(200, 100, 50, 128)
BenchOp Bench15, DrawSmoothPolyline, addr Curve, 2, $CReal4(30.0), $RGB(200, 100, 50, 128)
BenchOp Bench16, DrawSmoothBezier, addr Curve, $CReal4(3.0), $RGB(200, 100, 50, 128), 0

; --------------------------------------------------------------------------------------------------
; Procedure:  HasAVX2
; Purpose:    Return: eax = TRUE if the CPU and the operating system support AVX2, otherwise FALSE.

HasAVX2 proc uses xbx xdi
  xor edi, edi
  xor eax, eax
  cpuid
  .if eax >= 7
    mov eax, 1
    cpuid
    and ecx, 18000000h                                  ;OSXSAVE and AVX
    .if ecx == 18000000h
      xor ecx, ecx
      xgetbv
      and eax, 6                                        ;The OS saves the xmm and ymm registers
      .if eax == 6
        mov eax, 7
        xor ecx, ecx
        cpuid
        .if ebx & 20h
          inc edi
        .endif
      .endif
    .endif
  .endif
  mov eax, edi
  ret
HasAVX2 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteText
; Purpose:    Append an ANSI string to the result file.

WriteText proc pText:PSTRINGA
  local dWritten:DWORD, dLen:DWORD

  invoke StrLengthA, pText
  mov dLen, eax
  invoke WriteFile, hFile, pText, dLen, addr dWritten, NULL
  ret
WriteText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RandomPixels
; Purpose:    Fill a bitmap with random pixels.

RandomPixels proc uses xdi pPixels:POINTER, dCount:DWORD
  mov xdi, pPixels
  .while dCount != 0
    mov eax, dSeed
    imul eax, 1664525
    add eax, 1013904223
    mov dSeed, eax
    mov edx, eax
    shr edx, 16
    xor eax, edx
    mov [xdi], eax
    add xdi, 4
    dec dCount
  .endw
  ret
RandomPixels endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Measure
; Purpose:    Measure an operation with all objects and write a line of the table.
; Arguments:  Arg1: -> Procedure.
;             Arg2: -> Name.

Measure proc uses xbx xdi xsi pProc:POINTER, pName:PSTRINGA
  local pBench:PBenchProc, dRound:DWORD, dNano[3]:DWORD, dGain[2]:DWORD, qMin:QWORD, qTime:QWORD
  local qTemp:QWORD, d1000:DWORD, d100:DWORD, dMillion:DWORD, dDiv:DWORD

  m2m pBench, pProc, xax
  mov d1000, 1000
  mov d100, 100
  mov dMillion, 1000000
  mov dDiv, MIN_TICKS_DIV
  fild qFreq
  fidiv dDiv
  fistp qMin

  ;Number of calls: long enough for the timer
  xor ebx, ebx
  .while ebx < dVariants
    lea xdi, dBestCalls
    mov DWORD ptr [xdi + 4*xbx], 1
    .while TRUE
      invoke QueryPerformanceCounter, addr qStart
      lea xdi, dBestCalls
      mov esi, [xdi + 4*xbx]
      invoke pBench, ebx, esi
      invoke QueryPerformanceCounter, addr qEnd
      fild qEnd
      fild qStart
      fsubp st(1), st(0)
      fild qMin
      fcomip st(0), st(1)
      fstp st(0)
      .break .if CARRY? || esi > 10000000
      lea xdi, dBestCalls
      shl DWORD ptr [xdi + 4*xbx], 1
    .endw
    lea xdi, qBest
    mov DWORD ptr [xdi + 8*xbx], -1
    mov DWORD ptr [xdi + 8*xbx + 4], 7FFFFFFFh
    inc ebx
  .endw

  mov dRound, 0
  .while dRound < ROUNDS
    xor ebx, ebx
    .while ebx < dVariants
      lea xdi, dBestCalls
      mov esi, [xdi + 4*xbx]
      invoke QueryPerformanceCounter, addr qStart
      invoke pBench, ebx, esi
      invoke QueryPerformanceCounter, addr qEnd
      lea xdi, qBest
      fild qEnd
      fild qStart
      fsubp st(1), st(0)
      fild QWORD ptr [xdi + 8*xbx]
      fcomip st(0), st(1)
      .if !CARRY?
        fistp QWORD ptr [xdi + 8*xbx]
      .else
        fstp st(0)
      .endif
      inc ebx
    .endw
    inc dRound
  .endw

  m2z dNano[8]
  m2z dGain[4]
  xor ebx, ebx
  .while ebx < dVariants                                ;Nanoseconds per call
    lea xdi, qBest
    lea xsi, dBestCalls
    fild QWORD ptr [xdi + 8*xbx]
    fimul dMillion
    fimul d1000
    fild qFreq
    fdivp st(1), st(0)
    fidiv DWORD ptr [xsi + 4*xbx]
    lea xdi, dNano
    fistp DWORD ptr [xdi + 4*xbx]
    inc ebx
  .endw
  fild dNano[0]
  fimul d100
  fidiv dNano[4]
  fistp dGain[0]
  .if dNano[8] != 0
    fild dNano[4]
    fimul d100
    fidiv dNano[8]
    fistp dGain[4]
  .endif
  invoke wsprintfA, addr cText, $OfsCStrA("%-24s;%5u;%10u;%10u;%10u;%6u;%6u", 13, 10), pName, dSize, \
                    dNano[0], dNano[4], dNano[8], dGain[0], dGain[4]
  invoke WriteText, addr cText
  ret
Measure endp

start proc uses xbx xdi xsi
  local cName[MAX_PATH]:CHRA, sdTemp:SDWORD

  SysInit
  invoke GetModuleFileNameA, 0, addr cName, sizeof cName
  invoke StrLengthA, addr cName
  lea xcx, cName
  mov DWORD ptr [xcx + xax - 3], "txt"
  mov hFile, $invoke(CreateFileA, addr cName, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0)
  invoke SetPriorityClass, $invoke(GetCurrentProcess), HIGH_PRIORITY_CLASS
  invoke QueryPerformanceFrequency, addr qFreq
  invoke HasAVX2
  .if eax == FALSE
    dec dVariants
    invoke WriteText, $OfsCStrA("AVX2 not supported by this PC, not measured", 13, 10)
  .endif
  invoke WriteText, $OfsCStrA("Nanoseconds per call, areas of Size x Size pixels, gains in %", 13, 10)
  invoke WriteText, $OfsCStrA("Operation               ; Size;       SCL;      SSE2;      AVX2;SCL/SSE2;SSE2/AVX2", 13, 10)

  New CanvasSCL::PixelCanvas_SCL
  New CanvasSSE2::PixelCanvas_SSE2
  New CanvasAVX2::PixelCanvas_AVX2
  New Source::PixelCanvas_SSE2
  New Tile::PixelCanvas_SSE2
  OCall CanvasSCL::PixelCanvas_SCL.Init, NULL, CANVAS_SIZE + 40, CANVAS_SIZE + 40
  OCall CanvasSSE2::PixelCanvas_SSE2.Init, NULL, CANVAS_SIZE + 40, CANVAS_SIZE + 40
  OCall CanvasAVX2::PixelCanvas_AVX2.Init, NULL, CANVAS_SIZE + 40, CANVAS_SIZE + 40
  OCall Source::PixelCanvas_SSE2.Init, NULL, CANVAS_SIZE + 40, CANVAS_SIZE + 40
  OCall Tile::PixelCanvas_SSE2.Init, NULL, 16, 16
  invoke RandomPixels, CanvasSCL.pPixels, (CANVAS_SIZE + 40)*(CANVAS_SIZE + 40)
  invoke MemClone, CanvasSSE2.pPixels, CanvasSCL.pPixels, 4*(CANVAS_SIZE + 40)*(CANVAS_SIZE + 40)
  invoke MemClone, CanvasAVX2.pPixels, CanvasSCL.pPixels, 4*(CANVAS_SIZE + 40)*(CANVAS_SIZE + 40)
  invoke RandomPixels, Source.pPixels, (CANVAS_SIZE + 40)*(CANVAS_SIZE + 40)
  invoke RandomPixels, Tile.pPixels, 16*16

  lea xsi, dSizes
  .while DWORD ptr [xsi] != 0
    mov eax, [xsi]
    mov dSize, eax
    mov AreaPnt.x, 3                                    ;Unaligned, the usual case
    mov AreaPnt.y, 5
    add eax, 1
    mov AreaRct.left, 1
    mov AreaRct.top, 1
    mov AreaRct.right, eax
    mov AreaRct.bottom, eax
    ;Curve inside of the area
    lea xdi, Curve
    fild dSize
    fst REAL4 ptr [xdi + 4]
    fst REAL4 ptr [xdi + 8]
    fst REAL4 ptr [xdi + 24]
    fstp REAL4 ptr [xdi + 28]
    m2z DWORD ptr [xdi]
    m2z DWORD ptr [xdi + 12]
    m2z DWORD ptr [xdi + 16]
    m2z DWORD ptr [xdi + 20]
    invoke Measure, offset Bench0, $OfsCStrA("Blit, copy")
    invoke Measure, offset Bench1, $OfsCStrA("Blit, constant alpha")
    invoke Measure, offset Bench2, $OfsCStrA("Blit, source alpha")
    invoke Measure, offset Bench3, $OfsCStrA("Blit, premultiplied")
    invoke Measure, offset Bench4, $OfsCStrA("Blit, color key")
    invoke Measure, offset Bench5, $OfsCStrA("Blit, add")
    invoke Measure, offset Bench6, $OfsCStrA("Blit, subtract")
    invoke Measure, offset Bench7, $OfsCStrA("BlitTint")
    invoke Measure, offset Bench8, $OfsCStrA("BlitTile, 16x16, copy")
    invoke Measure, offset Bench9, $OfsCStrA("BlitTile, 16x16, alpha")
    invoke Measure, offset Bench10, $OfsCStrA("FillArea, copy")
    invoke Measure, offset Bench11, $OfsCStrA("FillArea, blend")
    invoke Measure, offset Bench12, $OfsCStrA("FillArea, add")
    invoke Measure, offset Bench13, $OfsCStrA("FillArea, xor")
    invoke Measure, offset Bench14, $OfsCStrA("Smooth line, width 3")
    invoke Measure, offset Bench15, $OfsCStrA("Smooth line, width 30")
    invoke Measure, offset Bench16, $OfsCStrA("Smooth Bezier, width 3")
    add xsi, sizeof(DWORD)
  .endw
  invoke CloseHandle, hFile
  OCall CanvasSCL::PixelCanvas_SCL.Done
  OCall CanvasSSE2::PixelCanvas_SSE2.Done
  OCall CanvasAVX2::PixelCanvas_AVX2.Done
  OCall Source::PixelCanvas_SSE2.Done
  OCall Tile::PixelCanvas_SSE2.Done
  SysDone
  invoke ExitProcess, 0
start endp

end
