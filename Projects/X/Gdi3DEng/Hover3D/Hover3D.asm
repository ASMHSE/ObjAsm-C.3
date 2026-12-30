; ==================================================================================================
; Title:      Hover3D.asm
; Author:     G. Friedrich
; Version:    1.7.0
; Purpose:    ObjAsm Hover3D: race with a hovering glider, drawn by software.
; Notes:      Version 1.7.0, December 2026
;               - The whole race can be driven with the mouse.
;             Version 1.6.2, December 2026
;               - The mouse chooses the lines of the menu and a click goes on after a pause or a race.
;             Version 1.6.1, December 2026
;               - The caption follows the light or dark mode and the accent color of Windows.
;             Version 1.6.0, December 2026
;               - The menu is in the caption, made with the Neo objects.
;             Version 1.5.2, December 2026
;               - Light calculated for each pixel: no more steps on round parts.
;             Version 1.5.1, December 2026
;               - The texts name the keys of the device that was used last, keyboard or controller.
;             Version 1.5.0, December 2026
;               - Natural picture: skies with real clouds, haze, structured ground, wet streets that
;                 mirror the lamps, frozen roads, fir woods, water below the jumps, rounder gliders
;                 with reflections and soft shadows, smooth edges, see Common\SceneLight.inc.
;               - The size of the calculated picture follows the speed of the processor.
;             Version 1.4.0, December 2026
;               - The window follows the scaling of the monitor, see Common\DpiWindow.inc.
;             Version 1.3.0, December 2026
;               - Game controller (Xbox compatible), read with the XInputPad object of the DirectX
;                 demos. XInput is loaded at runtime, the game works without it.
;             Version 1.2.0, December 2026
;               - City at night and ice world with jumps, menu, cup, ghost of the best lap.
;             Version 1.1.0, December 2026
;               - Five computer pilots, extras (turbo, shield, pulse), sound.
;             Version 1.0.0, December 2026
;               - First release: one track, one glider, lap times.
;             - Built on the D3Engine objects of the Gdi3DEng project. No DirectX or OpenGL: the
;               D3RasterCamera object (Code\Objects) calculates all pixels with SSE2 on all
;               processor cores, GDI copies the picture to the window.
;             - Keys: up/down or W/S accelerate and brake, left/right or A/D steer, Space slide,
;               Ctrl or E use the extra, Esc pause, F2 restart, F4 sound, F6 the computer drives,
;               M map, F3 speed information, F11 full screen.
;             - Mouse: move steer, left button accelerate, right button brake, turn the wheel use the
;               extra, press the wheel slide. The mouse steers as soon as it is moved, a steering key or
;               the controller takes over again. A click goes on after a pause or a race.
;             - Game controller: left stick or cross steer, RT accelerate, LT brake, LB or RB slide,
;               A or X use the extra, Start pause.
;             - The tracks are Track1.txt to Track3.txt. They are read from the folder of the EXE or,
;               if they are missing, from the resources.
;             - The best lap of each track is stored in Hover3D_Times.dat in the folder of the EXE, the
;               ghost that drives it in Hover3D_Ghost_xxxxxxxx.dat (checksum of the track).
;             - Points of the cup: 10, 6, 4, 3, 2, 1.
;             - Hover3D_Textures.py and Hover3D_Models.py in the folder Res made the textures and the
;               gliders, Common\Res\Scene_Pictures.c all other pictures.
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

include Hover3D_Globals.inc                             ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\NeoCaption.inc ;Caption in the colors of Windows
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneLight.inc  ;Second pass over the picture
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneModels.inc ;Gliders
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneGlow.inc   ;Light of lamps and flames
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
include SoundMixer.inc                                  ;Sound effects
include Hover3D_Sound.inc
include Hover3D_Track.inc                               ;Track and landscape
include Hover3D_Shapes.inc                              ;Shape of the glider
include Hover3D_Race.inc                                ;Gliders and lap times
include Hover3D_Main.inc                                ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
