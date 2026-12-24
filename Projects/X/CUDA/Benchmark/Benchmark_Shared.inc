; ==================================================================================================
; Title:      Benchmark_Shared.inc
; Author:     G. Friedrich
; Version:    See Benchmark.asm
; Purpose:    ObjAsm CUDA benchmark demo.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <CUDA Benchmark>
ABOUT_TEXT                    textequ   <CUDA CPU versus GPU Benchmark>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       10
BUILD_DATE_STR                textequ   <2026-12-23>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Dialog
IDD_DLG_MAIN                  equ       1000
IDC_EDT_INFO                  equ       1001
IDC_BTN_RUN                   equ       1002

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
