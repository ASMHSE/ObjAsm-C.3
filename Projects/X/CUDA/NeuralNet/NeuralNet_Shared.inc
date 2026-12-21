; ==================================================================================================
; Title:      NeuralNet_Shared.inc
; Author:     G. Friedrich
; Version:    See NeuralNet.asm
; Purpose:    ObjAsm CUDA NeuralNet demo.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <CUDA Neural Network>
ABOUT_TEXT                    textequ   <CUDA Neural Network Demo>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       14
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
