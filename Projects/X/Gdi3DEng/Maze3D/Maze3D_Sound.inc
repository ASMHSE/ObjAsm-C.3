; ==================================================================================================
; Title:      Maze3D_Sound.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    Sound effects of the maze. They are synthesized at the start (SoundMixer.inc).
; ==================================================================================================


SND_PISTOL          equ   0
SND_EMPTY           equ   1
SND_METAL           equ   2
SND_WALL            equ   3
SND_ROBOT_SHOT      equ   4
SND_ALERT           equ   5
SND_EXPLOSION       equ   6
SND_DOOR            equ   7
SND_LOCKED          equ   8
SND_ITEM            equ   9
SND_KEY             equ   10
SND_HURT            equ   11
SND_STEP            equ   12
SND_ROBOT_STEP      equ   13
SND_END             equ   14
SND_EXIT            equ   15
SND_SHOTGUN         equ   16
SND_RAPID           equ   17
SND_ZAP             equ   18
SND_HEAVY_SHOT      equ   19
SND_SECRET          equ   20
SND_SWITCH          equ   21
SND_WEAPON          equ   22
SND_BALL            equ   23
SND_COUNT           equ   24

.const
;                 Dur   Wave           F0      F1      Tone  Noise Cut0   Cut1   Att    Decay Vol
SoundTable  SYNTH {0.42, WAVE_SINE,     170.0,  45.0,   0.70, 1.00, 0.75,  0.05,  0.001, 13.0, 1.00}  ;Pistol
            SYNTH {0.05, WAVE_SQUARE,   900.0,  500.0,  0.30, 0.40, 0.50,  0.30,  0.001, 60.0, 0.50}  ;No ammunition
            SYNTH {0.22, WAVE_TRIANGLE, 1500.0, 700.0,  0.60, 0.50, 0.70,  0.30,  0.001, 20.0, 0.70}  ;Hit on metal
            SYNTH {0.12, WAVE_SINE,     300.0,  90.0,   0.20, 1.00, 0.45,  0.10,  0.001, 34.0, 0.60}  ;Hit on a wall
            SYNTH {0.30, WAVE_SAW,      900.0,  140.0,  0.60, 0.25, 0.40,  0.10,  0.002, 12.0, 0.80}  ;Shot of a robot
            SYNTH {0.45, WAVE_SQUARE,   420.0,  760.0,  0.45, 0.02, 0.22,  0.22,  0.010, 5.0,  0.60}  ;Robot has seen you
            SYNTH {1.30, WAVE_SINE,     85.0,   30.0,   0.60, 1.00, 0.35,  0.02,  0.002, 3.4,  1.00}  ;Explosion
            SYNTH {0.65, WAVE_SAW,      70.0,   115.0,  0.35, 0.50, 0.06,  0.12,  0.060, 3.0,  0.80}  ;Door
            SYNTH {0.25, WAVE_SQUARE,   150.0,  110.0,  0.50, 0.10, 0.20,  0.15,  0.003, 9.0,  0.60}  ;Locked
            SYNTH {0.22, WAVE_TRIANGLE, 660.0,  1320.0, 0.70, 0.00, 1.00,  1.00,  0.004, 10.0, 0.50}  ;Item
            SYNTH {0.60, WAVE_TRIANGLE, 990.0,  1480.0, 0.70, 0.00, 1.00,  1.00,  0.004, 5.0,  0.60}  ;Key
            SYNTH {0.28, WAVE_SAW,      210.0,  95.0,   0.60, 0.35, 0.18,  0.06,  0.004, 10.0, 0.90}  ;You are hit
            SYNTH {0.10, WAVE_SINE,     95.0,   55.0,   0.50, 0.50, 0.12,  0.05,  0.003, 38.0, 0.60}  ;Step
            SYNTH {0.14, WAVE_SQUARE,   130.0,  70.0,   0.35, 0.50, 0.20,  0.08,  0.002, 26.0, 0.70}  ;Step of a robot
            SYNTH {1.60, WAVE_SAW,      220.0,  40.0,   0.60, 0.20, 0.15,  0.03,  0.010, 1.8,  0.90}  ;You are destroyed
            SYNTH {1.40, WAVE_TRIANGLE, 440.0,  1760.0, 0.70, 0.00, 1.00,  1.00,  0.010, 2.0,  0.60}  ;Exit
            SYNTH {0.75, WAVE_SINE,     120.0,  35.0,   0.80, 1.00, 0.60,  0.03,  0.001, 7.0,  1.00}  ;Shotgun
            SYNTH {0.16, WAVE_SINE,     210.0,  70.0,   0.60, 1.00, 0.80,  0.10,  0.001, 28.0, 0.80}  ;Rapid gun
            SYNTH {0.32, WAVE_SAW,      1900.0, 300.0,  0.50, 0.50, 0.80,  0.30,  0.002, 10.0, 0.80}  ;Attack of a runner
            SYNTH {0.32, WAVE_SQUARE,   260.0,  60.0,   0.60, 0.60, 0.30,  0.06,  0.001, 11.0, 0.90}  ;Shot of a heavy robot
            SYNTH {1.10, WAVE_TRIANGLE, 520.0,  1040.0, 0.70, 0.00, 1.00,  1.00,  0.020, 2.6,  0.60}  ;Secret
            SYNTH {0.12, WAVE_SQUARE,   240.0,  420.0,  0.30, 0.40, 0.35,  0.20,  0.002, 24.0, 0.50}  ;Change of the weapon
            SYNTH {0.40, WAVE_SQUARE,   330.0,  660.0,  0.40, 0.15, 0.40,  0.30,  0.003, 6.0,  0.60}  ;New weapon
            SYNTH {0.70, WAVE_SAW,      420.0,  70.0,   0.40, 1.00, 0.30,  0.05,  0.030, 4.5,  1.00}  ;Fire ball
