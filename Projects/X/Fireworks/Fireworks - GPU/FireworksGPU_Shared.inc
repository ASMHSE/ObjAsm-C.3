; ==================================================================================================
; Title:      FireworksGPU_Shared.inc
; Author:     G. Friedrich
; Version:    See FireworksGPU.asm
; Purpose:    ObjAsm Fireworks demo, rendered on the GPU.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Fireworks - GPU>
ABOUT_TEXT                    textequ   <Fireworks rendered with Direct3D 9 pixel shaders>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       8
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
