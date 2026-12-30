; ==================================================================================================
; Title:      Flight3D.asm
; Author:     G. Friedrich
; Version:    1.6.1
; Purpose:    ObjAsm Flight3D: flight simulator with a small propeller plane, drawn by software.
; Notes:      Version 1.6.1, December 2026
;               - The controller takes over from the mouse: the resting pointer no longer steers.
;               - A click starts again after a crash.
;             Version 1.6.0, December 2026
;               - The caption and the menus follow Windows: light or dark mode and the accent color.
;             Version 1.5.0, December 2026
;               - The runway is easy to find: name and distance of the airfield in the picture, an arrow
;                 at the edge that shows where to turn, a map, see Flight3D_Finder.inc.
;               - A line of white lights leads to each end of a runway. The four lamps for the height can
;                 be seen from 3 km.
;             Version 1.4.0, December 2026
;               - The menu is in the caption, made with the Neo objects.
;             Version 1.3.1, December 2026
;               - The red band, the red ends of the wings and the gaps of the flaps do not flicker any
;                 more: they are part of the surface of the plane now.
;             Version 1.3.0, December 2026
;               - Clouds with volume, see Flight3D_Cloud.inc: the plane can fly around, through and above
;                 them. None, a few, many or overcast. Their shadows on the ground belong to them.
;               - Four airfields with different directions and heights, one is short and has only grass.
;                 Each one can be used from both ends.
;               - Wind with gusts. It moves the plane, the clouds, the smoke and the windsocks. Easy:
;                 help against side wind during approach, take-off and landing.
;               - Up to 100 points for each landing on a runway. The best ones are stored.
;             Version 1.2.2, December 2026
;               - The texts name the buttons of the game controller only while it is in use. When a text
;                 names the button A, the key A does the same.
;             Version 1.2.1, December 2026
;               - Trees change smoothly when the plane flies over them: 16 heights instead of 4.
;             Version 1.2.0, December 2026
;               - New cockpit, see Flight3D_Cabin.inc: pictures around the eye of the pilot, calculated
;                 with the real way of the light. The light of the sun moves when the plane turns.
;               - Crash in the drawing of very small trees corrected.
;             Version 1.1.0, December 2026
;               - More realistic picture. The object FlightLight completes each picture in a second
;                 pass: sky with calculated clouds, sun, haze, shadows of the clouds, fine structure of
;                 the ground, water that reflects the sky, trees with light and shadow, smooth edges.
;               - New shapes of the plane and the cockpit, paint and glass reflect the surroundings.
;             Version 1.0.0, December 2026
;               - First release: one airfield, endless landscape with hills, fields, woods and lakes,
;                 cockpit with eight instruments, easy and realistic flying, hints for take-off and
;                 landing, keyboard, mouse and game controller.
;             - Built on the D3Engine objects of the Gdi3DEng project. No DirectX or OpenGL: the
;               D3RasterCamera object (Code\Objects) calculates all pixels with SSE2 on all
;               processor cores, GDI and GDI+ draw the instruments.
;             - Keys: arrows or W A S D fly, Page Up and Page Down (or + and -) throttle, Space or B
;               brakes, F and V flaps, Q and E rudder, Home and End trim, J L I K look around, C view,
;               Esc pause, F1 how to fly, F2 new flight, F3 speed information, F4 sound, F7 easy or
;               realistic, F11 full screen, M marker and map.
;             - Mouse: move fly, wheel throttle, left button brakes, hold the right button and move to
;               look around. The mouse steers as soon as it is moved, a steering key takes over again.
;             - Game controller: left stick fly, RT and LT throttle, LB and RB rudder, A brakes,
;               X and Y flaps, B view, right stick look around, cross up and down trim, cross
;               left or right marker and map, Start pause, Back help.
;             - The forces on the plane are calculated in Flight3D_Plane.inc, the landscape in
;               Flight3D_Land.inc.
;             - The options and the best landings are stored in Flight3D.ini in the folder of the EXE.
;             - The files in the folder Res come from these programs in the same folder:
;               Flight3D_Pictures.c: sky, clouds, fields, trees and structures.
;               Flight3D_Textures.py: other textures and masks. Flight3D_Models.py: shapes.
;               Flight3D_Cockpit.c: cockpit.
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

include Flight3D_Globals.inc                            ;Include application globals
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\DpiWindow.inc  ;Scaling of the monitor
% include @Environ(OBJASM_PATH)\Projects\X\Gdi3DEng\Common\NeoCaption.inc ;Caption in the colors of Windows
% include @Environ(OBJASM_PATH)\Projects\X\DirectX\Common\XInputPad.inc  ;Game controller
include SoundMixer.inc                                  ;Sound effects
include Flight3D_Sound.inc
include Flight3D_Math.inc                               ;Vectors and noise
include Flight3D_Land.inc                               ;Landscape
include Flight3D_Light.inc                              ;Second pass over the picture
include Flight3D_Cloud.inc                              ;Clouds
include Flight3D_Models.inc                             ;Shapes
include Flight3D_Cabin.inc                              ;Cockpit
include Flight3D_Sprites.inc                            ;Smoke, propeller
include Flight3D_Plane.inc                              ;Flight model
include Flight3D_Panel.inc                              ;Instruments
include Flight3D_Game.inc                               ;Airfield, views, hints
include Flight3D_Finder.inc                             ;Markers of the airfields, map
include Flight3D_Main.inc                               ;Include Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  OCall $ObjTmpl(Application)::Application.Init         ;Initialize the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Execute the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalize it

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
