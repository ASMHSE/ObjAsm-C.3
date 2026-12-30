; ==================================================================================================
; Title:      Maze3D.asm
; Author:     G. Friedrich
; Version:    1.9.2
; Purpose:    ObjAsm Maze3D: first person shooter in a textured maze, drawn by software.
; Notes:      Version 1.9.2, December 2026
;               - The right mouse button opens doors.
;               - The controller can write the name for the high scores, a click stores it.
;             Version 1.9.1, December 2026
;               - The caption follows the light or dark mode and the accent color of Windows.
;             Version 1.9.0, December 2026
;               - The menu is in the caption, made with the Neo objects.
;             Version 1.8.0, December 2026
;               - Small improvements of the map.
;             Version 1.7.7, December 2026
;               - Light calculated for each pixel: no more steps on round parts.
;             Version 1.7.6, December 2026
;               - The dogs have pointed teeth, round ears and a round head.
;             Version 1.7.5, December 2026
;               - The dogs have round, curved claws.
;             Version 1.7.4, December 2026
;               - Smooth metal on robots, weapons and things, without the lines of the plates.
;             Version 1.7.3, December 2026
;               - Robots no longer stutter at corners: they walk around the corner while they look at
;                 the player, and wait when another robot is in the way.
;               - The texts name the keys of the device that was used last, keyboard or controller.
;             Version 1.7.2, December 2026
;               - The crystals are transparent and bend the light. Their edges are barely seen.
;             Version 1.7.1, December 2026
;               - Weapons, robots and things were drawn inside out, now they are solid.
;               - New hands with fingers and nails (see Res\Maze3D_Hands.py), more light on them.
;             Version 1.7.0, December 2026
;               - Realistic picture: polished floors reflect, smooth edges, new textures.
;               - Lamps light the walls around them, shots and flames light the rooms, soft shadows.
;                 See Maze3D_Light.inc and Common\SceneLight.inc.
;               - Round and shiny robots, weapons and things, see Common\SceneModels.inc.
;               - A slow processor calculates a smaller picture and enlarges it.
;             Version 1.6.0, December 2026
;               - The window follows the scaling of the monitor, see Common\DpiWindow.inc.
;               - Texts, map and menus grow with the picture.
;             Version 1.5.0, December 2026
;               - Game controller (Xbox compatible), read with the XInputPad object of the DirectX
;                 demos. XInput is loaded at runtime, the game works without it.
;             Version 1.4.0, December 2026
;               - Finer robots, weapons and items (see Maze3D_Models.inc). The fast robot is a dog.
;             Version 1.3.0, December 2026
;               - Floors and ceilings with different heights, stairs, a fourth level with the last robot.
;               - Title and pause menu, saved games, high scores (see Maze3D_Menu.inc).
;               - The weapon stops when the mouse button is released.
;             Version 1.2.0, December 2026
;               - Three levels, shotgun, rapid gun, fast and heavy robots, secret walls.
;               - The camera moved to Code\Objects\D3RasterCamera.inc.
;             Version 1.1.0, December 2026
;               - Robots, pistol, doors, key, health, items, exit and sound.
;             Version 1.0.0, December 2026
;               - First release: engine and one level.
;             - Built on the D3Engine objects of the Gdi3DEng project. No DirectX or OpenGL: the
;               D3RasterCamera object (Code\Objects) calculates all pixels with SSE2 on all
;               processor cores, GDI copies the picture to the window.
;             - Keys: W A S D or up/down walk, left/right or Q/E turn, Shift run, PgUp/PgDn look up
;               and down, Ctrl shoot, Space open a door or a secret wall, 1-3 or mouse wheel select
;               the weapon, left click use the mouse to look around and to shoot, right click open,
;               Esc menu, M map,
;               F2 restart the level, F3 speed information, F4 sound, F5 save, F9 load, F11 full
;               screen. Menus: up, down, Enter, Esc or the mouse.
;             - Game controller: left stick walk, right stick look, RT shoot, LT run, A open, LB and RB
;               select the weapon, Back map, Start menu. Menus: stick or cross, A, B.
;             - The levels are Level1.txt to Level4.txt (see Maze3D_Level.inc). They are read from the
;               folder of the EXE. If a file is not there, the copy in the resources is used.
;             - The textures in the folder Res are made by Maze3D_Pictures.c in the same folder.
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

include Maze3D_Globals.inc                              ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\NeoCaption.inc ;Caption in the colors of Windows
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneLight.inc  ;Reflections and smooth edges
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneModels.inc ;Robots, weapons and items
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\SceneGlow.inc   ;Light of lamps and flames
include Maze3D_Level.inc                                ;Level of the maze
include Maze3D_Light.inc                                ;Moving light and shadows
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
include SoundMixer.inc                                  ;Sound effects with waveOut
include Maze3D_Sound.inc                                ;Recipes of the sound effects
include Maze3D_Game.inc                                 ;Robots, weapons, items
include Maze3D_Main.inc                                 ;Include Application object
include Maze3D_Menu.inc                                 ;Menus, saved games and high scores

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
