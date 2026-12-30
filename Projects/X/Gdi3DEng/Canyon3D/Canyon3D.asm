; ==================================================================================================
; Title:      Canyon3D.asm
; Author:     G. Friedrich
; Version:    1.4.5
; Purpose:    ObjAsm Canyon3D: flight through canyons and mountains, drawn by software.
; Notes:      Version 1.4.5, December 2026
;               - The controller takes over from the mouse: the resting pointer no longer steers.
;               - A click stores the name for the high scores.
;             Version 1.4.4, December 2026
;               - The walls get their details gradually: shape, color and texture no longer jump when
;                 a chunk comes closer.
;             Version 1.4.3, December 2026
;               - No more small bright gaps in the walls where two levels of detail meet.
;             Version 1.4.2, December 2026
;               - The structure of the rock no longer glides along the walls while they change their
;                 detail with the distance.
;             Version 1.4.1, December 2026
;               - The caption follows the light or dark mode and the accent color of Windows.
;             Version 1.4.0, December 2026
;               - The menu is in the caption, made with the Neo objects.
;             Version 1.3.4, December 2026
;               - Light calculated for each pixel: no more steps on round parts.
;             Version 1.3.3, December 2026
;               - The texts name the keys of the device that was used last, keyboard or controller.
;             Version 1.3.2, December 2026
;               - Gates, bridges and stones stop the shots of both sides, see CanyonGame.StoneAhead.
;               - The crystals are lighter, without dark sides and lines.
;             Version 1.3.1, December 2026
;               - The jet can no longer fly through gates, bridges and stones. The test uses the
;                 triangles that are drawn, see CanyonGame.HitStones.
;             Version 1.3.0, December 2026
;               - Natural picture: skies with real clouds, haze, layered rock, water that mirrors
;                 the landscape, glowing lava, fir woods, rounder models with reflections, smooth
;                 edges, shadow of the jet, see Common\SceneLight.inc.
;               - The size of the calculated picture follows the speed of the processor.
;             Version 1.2.0, December 2026
;               - The window follows the scaling of the monitor, see Common\DpiWindow.inc.
;             Version 1.1.0, December 2026
;               - Steering with the mouse, mouse in the menu, page "How to fly" (F1).
;             Version 1.0.1, December 2026
;               - First release: 3 landscapes with their own weather, 3 missions, 3 final opponents,
;                 cannon and missiles, sound, menu, high scores, game controller.
;             - Built on the D3Engine objects of the Gdi3DEng project. No DirectX or OpenGL: the
;               D3RasterCamera object (Code\Objects) calculates all pixels with SSE2 on all
;               processor cores, GDI copies the picture to the window.
;             - Keys: arrows or W A S D fly, Space cannon, Ctrl or E missile, Shift faster, X slower,
;               Q and R barrel roll to the left and to the right, Esc pause, F2 new game, F4 sound,
;               F6 the computer flies, F3 speed information, F11 full screen, F1 how to fly.
;             - Mouse: move fly, left button cannon, right button missile, wheel barrel roll. The mouse
;               steers as soon as it is moved, a steering key takes over again.
;             - Game controller: left stick or cross fly, RT cannon, A or X missile, LT faster,
;               B slower, LB and RB barrel roll, Start pause, Back how to fly.
;             - The landscape is calculated while the jet flies, see Canyon3D_Land.inc.
;             - The high scores are stored in Canyon3D_Scores.dat in the folder of the EXE.
;             - Canyon3D_Textures.py and Canyon3D_Models.py in the folder Res made the metal texture,
;               the masks and the shapes, Common\Res\Scene_Pictures.c all other pictures.
;             - To build the 32 bit version change WIN64 to WIN32 in the SysSetup line.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU)

% include &COMPath&COM.inc
% include &COMPath&COM_Dispatch.inc
% include &MacPath&fMath.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\olectl.inc
% include &IncPath&Windows\dwmapi.inc
% include &IncPath&Windows\shlwapi.inc

;Required by NeoMenu
% include &MacPath&DlgTmpl.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\CommDlg.inc
% include &IncPath&Windows\shlobj_core.inc

% includelib &LibPath&Windows\dwmapi.lib
% includelib &LibPath&Windows\shell32.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\shlwapi.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\UUID.lib
% includelib &LibPath&Windows\GdiPlus.lib
% includelib &LibPath&Windows\Msimg32.lib

;Build the following objects
MakeObjects Primer, Stream, DiskStream
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection
MakeObjects WinPrimer, Window, Dialog, DialogModal, DialogModalIndirect, MsgInterceptor
MakeObjects Vector, DWordVector, SortedDwordVector
MakeObjects Pixelmap, PixelCanvas, SimpleImageList, MaskedImageList
MakeObjects COM_Primers, NeoAccess, NeoTheme, NeoPopupMenu, NeoWindow, NeoApp, NeoControl, NeoButton
MakeObjects NeoMenu, NeoDialog, NeoAbout
MakeObjects D3Engine, D3RasterCamera

include Canyon3D_Globals.inc                            ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\NeoCaption.inc ;Caption in the colors of Windows
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneLight.inc ;Second pass over the picture
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
include SoundMixer.inc                                  ;Sound effects
include Canyon3D_Sound.inc
include Canyon3D_Math.inc                               ;Vectors and noise
include Canyon3D_Land.inc                               ;Landscape
include Canyon3D_Models.inc                             ;Shapes
include Canyon3D_Effects.inc                            ;Smoke, fire, weather
include Canyon3D_Game.inc                               ;Jet, enemies and missions
include Canyon3D_Main.inc                               ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
