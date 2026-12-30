; ==================================================================================================
; Title:      Pinball3D.asm
; Author:     G. Friedrich
; Version:    1.4.0
; Purpose:    ObjAsm Pinball3D: Comet Harbour, a pinball table, drawn by software.
; Notes:      Version 1.4.0, December 2026
;               - Flippers, launch and push with the mouse. A click goes on after a game.
;             Version 1.3.1, December 2026
;               - Caption and menus follow Windows: light or dark mode and the accent color.
;             Version 1.3.0, December 2026
;               - Fewer losses at the sides: narrower outer lanes and an airlock on each side. A ball that
;                 rolls down the inner lane loads the airlock beside it again.
;               - The menu is in the caption, made with the Neo objects.
;               - Smaller EXE, less memory: only the parts of the pictures that contain something.
;             Version 1.2.0, December 2026
;               - Three balls at once, magnet of the comet, mission Comet catch, bonus round.
;               - Three views, title menu, best scores, vibration of the game controller.
;             Version 1.1.0, December 2026
;               - Both ramps, radar, containers and dock. Five missions, six ranks, all lamps.
;             Version 1.0.0, December 2026
;               - First release: table, ball, flippers, launcher, bumpers, side kickers, lanes, score.
;             - No DirectX or OpenGL. The table was calculated once with the real way of the light, the
;               processor draws the balls with their reflections and shadows in each picture.
;             - Keys: Left arrow or A left flipper, Right arrow or L right flipper, hold Space and let
;               go to launch the ball, Q, Up arrow and P push the table, C changes the view, Esc pause,
;               F2 new game, F3 speed information, F4 sound, F11 full screen.
;             - Mouse: left and right button flippers, hold the wheel down and let go to launch the
;               ball, turn the wheel push the table.
;             - Game controller: LB and RB flippers, A launch, left stick push, Y view, Start pause.
;             - The movement of the ball is calculated in Pinball3D_Physics.inc. There are also the
;               numbers that decide how the ball feels. The rules are in Pinball3D_Game.inc,
;               missions and ranks in Pinball3D_Mission.inc, menus in Pinball3D_Menu.inc.
;             - The options are stored in Pinball3D.ini and the best scores in Pinball3D_Scores.ini, both
;               in the folder of the EXE.
;             - The files in the folder Res come from these programs in the same folder:
;               Pinball3D_Layout.py: places of all things on the table, also for the physics.
;               Pinball3D_Art.py: painting of the table. Pinball3D_Render.py: Blender, light.
;               Pinball3D_Pack.py: pictures for the game.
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

include Pinball3D_Globals.inc                           ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\NeoCaption.inc ;Caption in the colors of Windows
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
include SoundMixer.inc                                  ;Sound effects
include Pinball3D_Sound.inc
include Pinball3D_Math.inc                              ;Constants and random values
include Pinball3D_Table.inc                             ;Places of the walls and pictures
include Pinball3D_Physics.inc                           ;Ball, flippers, plunger
include Pinball3D_View.inc                              ;Picture
include Pinball3D_Game.inc                              ;Rules
include Pinball3D_Mission.inc                           ;Missions, ranks, radar, containers, dock
include Pinball3D_Scores.inc                            ;List of the best scores
include Pinball3D_Main.inc                              ;Include Application object
include Pinball3D_Menu.inc                              ;Menus and pages of the Application

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
