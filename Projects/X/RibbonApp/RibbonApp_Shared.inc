; ==================================================================================================
; Title:      RibbonApp_Shared.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Ribbon Application>
ABOUT_TEXT                    textequ   <Ribbon Demo Application>
COPYRIGHT                     textequ   <G. Friedrich   October 2017> 
VER_FILEVERSION               equ       1,3,0,0
VER_FILEVERSION_STR           textequ   <1.3>
VER_PRODUCTVERSION            equ       1,3,0,0
VER_PRODUCTVERSION_STR        textequ   <1.3>

;Build information - updated automatically -
BUILD_NUMBER                  equ       67
BUILD_DATE_STR                textequ   <2026-12-31>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Command IDs, same values as in Ribbon.xml
IDM_NEW                       equ       1000
IDM_OPEN                      equ       1001
IDM_SAVE                      equ       1002
IDM_SAVEAS                    equ       1003
IDM_SAVEALL                   equ       1004
IDM_SAVEASMORE                equ       1005
IDM_SAVEASRTF                 equ       1006
IDM_SAVEASTXT                 equ       1007
IDM_RECENT                    equ       1010
IDM_EXIT                      equ       1100
IDM_PRINTMENU                 equ       1200
IDM_PRINT                     equ       1201
IDM_PRINTNOW                  equ       1202
IDM_PAGESETUP                 equ       1203
IDM_CUT                       equ       2000
IDM_COPY                      equ       2001
IDM_PASTE                     equ       2002
IDM_SELECTALL                 equ       2003
IDM_DELETE                    equ       3000
IDM_UNDO                      equ       3001
IDM_REDO                      equ       3002
IDM_FONT                      equ       4000
IDM_BULLETS                   equ       4100
IDM_NUMBERS                   equ       4101
IDM_LEFT                      equ       4102
IDM_CENTER                    equ       4103
IDM_RIGHT                     equ       4104
IDM_OUTDENT                   equ       4105
IDM_INDENT                    equ       4106
IDM_ZOOMIN                    equ       5000
IDM_ZOOMOUT                   equ       5001
IDM_DRAWING                   equ       5002
IDM_ZOOM                      equ       5003
IDM_THEME                     equ       5010
IDM_THEMELIGHT                equ       5011
IDM_THEMEDARK                 equ       5012
IDM_THEMESYSTEM               equ       5013
IDM_HELP                      equ       6000
IDM_ABOUT                     equ       6001
IDM_HOME                      equ       6002
IDM_HELPBUTTON                equ       6003
IDM_SHAPES                    equ       7000
IDM_SIZECOLOR                 equ       7001
IDM_SMALL                     equ       7010
IDM_MEDIUM                    equ       7011
IDM_LARGE                     equ       7012
IDM_RED                       equ       7013
IDM_GREEN                     equ       7014
IDM_BLUE                      equ       7015
IDM_BORDERSTYLE               equ       7020
IDM_BORDERSIZE                equ       7021
IDM_GRID                      equ       7022
IDM_FILLCOLOR                 equ       7030
IDM_LINECOLOR                 equ       7031
IDM_BACKCOLOR                 equ       7032
IDM_UPDATECOLORS              equ       7033
IDM_CLEARCOLORS               equ       7034
IDM_CONTEXTMAP                equ       8000

;Control IDs
IDC_TEXT                      equ       100

;Gallery bitmaps, 4 consecutive IDs for 96, 120, 144 and 192 DPI
BMP_RECTANGLE                 equ       50000
BMP_ELLIPSE                   equ       50004
BMP_ROUNDED                   equ       50008
BMP_DIAMOND                   equ       50012
BMP_BORDERNONE                equ       50016
BMP_BORDERSOLID               equ       50020
BMP_BORDERDASH                equ       50024

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
