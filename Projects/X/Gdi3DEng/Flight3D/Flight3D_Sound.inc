; ==================================================================================================
; Title:      Flight3D_Sound.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    Sound effects. They are synthesized at the start (SoundMixer.inc).
; Notes:      Loops have no decay. Their duration is a whole number of waves.
; ==================================================================================================


SND_ENGINE          equ   0
SND_WIND            equ   1
SND_HORN            equ   2
SND_ROLL            equ   3
SND_TOUCH           equ   4
SND_CRASH           equ   5
SND_FLAPS           equ   6
SND_SELECT          equ   7
SND_WELL            equ   8
SND_COUNT           equ   9

.const
;                 Dur   Wave           F0      F1      Tone  Noise Cut0   Cut1   Att    Decay Vol
SoundTable  SYNTH {2.00, WAVE_SAW,      76.0,   76.0,   0.62, 0.30, 0.110, 0.110, 0.000, 0.0, 0.90}  ;Loop, 4 cylinders with 38 turns per second
            SYNTH {3.00, WAVE_SINE,     50.0,   50.0,   0.00, 1.00, 0.080, 0.080, 0.000, 0.0, 0.90}  ;Loop
            SYNTH {1.00, WAVE_SQUARE,   430.0,  430.0,  0.45, 0.00, 0.300, 0.300, 0.000, 0.0, 0.60}  ;Loop, stall warning
            SYNTH {2.00, WAVE_SINE,     31.0,   31.0,   0.35, 1.00, 0.050, 0.050, 0.000, 0.0, 0.90}  ;Loop, wheels on the ground
            SYNTH {0.40, WAVE_SAW,      180.0,  60.0,   0.25, 1.00, 0.500, 0.060, 0.002, 9.0, 0.85}
            SYNTH {2.20, WAVE_SINE,     70.0,   22.0,   0.60, 1.00, 0.380, 0.020, 0.002, 2.4, 1.00}
            SYNTH {0.90, WAVE_SAW,      150.0,  165.0,  0.25, 0.10, 0.200, 0.200, 0.060, 1.5, 0.50}  ;Electric motor
            SYNTH {0.09, WAVE_SQUARE,   640.0,  760.0,  0.35, 0.00, 0.400, 0.400, 0.002, 30.0,0.50}
            SYNTH {1.20, WAVE_TRIANGLE, 523.0,  1046.0, 0.70, 0.00, 1.000, 1.000, 0.010, 2.2, 0.65}
