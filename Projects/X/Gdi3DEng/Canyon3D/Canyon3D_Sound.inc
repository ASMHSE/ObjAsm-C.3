; ==================================================================================================
; Title:      Canyon3D_Sound.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    Sound effects. They are synthesized at the start (SoundMixer.inc).
; Notes:      Loops have no decay. Their duration is a whole number of waves.
; ==================================================================================================


SND_ENGINE          equ   0
SND_WIND            equ   1
SND_ROTOR           equ   2
SND_RAIN            equ   3
SND_CANNON          equ   4
SND_ROCKET          equ   5
SND_BLAST           equ   6
SND_BIG             equ   7
SND_TICK            equ   8
SND_HURT            equ   9
SND_SCRAPE          equ   10
SND_LOCK            equ   11
SND_WARN            equ   12
SND_SUPPLY            equ   13
SND_THUNDER         equ   14
SND_RADIO           equ   15
SND_SELECT          equ   16
SND_WIN             equ   17
SND_LOSE            equ   18
SND_ROLL            equ   19
SND_PLASMA          equ   20
SND_COUNT           equ   21

.const
;                 Dur   Wave           F0      F1      Tone  Noise Cut0   Cut1   Att    Decay Vol
SoundTable  SYNTH {2.00, WAVE_SAW,      58.0,   58.0,   0.30, 0.75, 0.120, 0.120, 0.000, 0.0, 0.90}  ;Loop, jet
            SYNTH {3.00, WAVE_SINE,     50.0,   50.0,   0.00, 1.00, 0.080, 0.080, 0.000, 0.0, 0.90}  ;Loop
            SYNTH {1.00, WAVE_SQUARE,   13.0,   13.0,   0.55, 0.55, 0.060, 0.060, 0.000, 0.0, 0.90}  ;Loop, helicopter
            SYNTH {3.00, WAVE_SINE,     50.0,   50.0,   0.00, 1.00, 0.420, 0.420, 0.000, 0.0, 0.70}  ;Loop
            SYNTH {0.13, WAVE_SQUARE,   210.0,  70.0,   0.40, 0.90, 0.520, 0.120, 0.001, 26.0,0.75}  ;Cannon
            SYNTH {1.20, WAVE_SAW,      240.0,  90.0,   0.18, 1.00, 0.420, 0.100, 0.020, 2.8, 0.90}  ;Missile
            SYNTH {1.40, WAVE_SINE,     95.0,   26.0,   0.60, 1.00, 0.340, 0.020, 0.002, 3.2, 1.00}
            SYNTH {3.20, WAVE_SINE,     62.0,   18.0,   0.75, 1.00, 0.260, 0.010, 0.004, 1.3, 1.00}
            SYNTH {0.07, WAVE_SQUARE,   1300.0, 700.0,  0.35, 0.60, 0.700, 0.300, 0.001, 45.0,0.55}  ;Tracer hits
            SYNTH {0.45, WAVE_SQUARE,   170.0,  42.0,   0.55, 0.90, 0.420, 0.050, 0.001, 8.0, 0.95}  ;Jet is hit
            SYNTH {0.60, WAVE_SAW,      120.0,  50.0,   0.30, 1.00, 0.600, 0.120, 0.002, 6.0, 0.95}  ;Ground
            SYNTH {0.16, WAVE_SQUARE,   1500.0, 1500.0, 0.40, 0.00, 0.500, 0.500, 0.002, 12.0,0.50}
            SYNTH {0.20, WAVE_SQUARE,   880.0,  660.0,  0.45, 0.00, 0.400, 0.400, 0.002, 8.0, 0.55}  ;Missile comes
            SYNTH {0.80, WAVE_TRIANGLE, 520.0,  1560.0, 0.70, 0.00, 1.000, 1.000, 0.010, 3.4, 0.65}
            SYNTH {4.00, WAVE_SINE,     44.0,   20.0,   0.50, 1.00, 0.110, 0.006, 0.050, 1.0, 1.00}
            SYNTH {0.12, WAVE_SQUARE,   1050.0, 1250.0, 0.25, 0.25, 0.450, 0.450, 0.002, 16.0,0.45}
            SYNTH {0.09, WAVE_SQUARE,   640.0,  760.0,  0.35, 0.00, 0.400, 0.400, 0.002, 30.0,0.50}
            SYNTH {1.60, WAVE_TRIANGLE, 523.0,  1568.0, 0.70, 0.00, 1.000, 1.000, 0.010, 1.8, 0.65}
            SYNTH {1.80, WAVE_TRIANGLE, 440.0,  110.0,  0.70, 0.00, 1.000, 1.000, 0.010, 1.6, 0.65}
            SYNTH {0.60, WAVE_SINE,     50.0,   50.0,   0.00, 1.00, 0.060, 0.300, 0.150, 5.0, 0.90}  ;Barrel roll
            SYNTH {0.24, WAVE_SAW,      900.0,  260.0,  0.45, 0.30, 0.350, 0.100, 0.002, 12.0,0.60}  ;Enemy shot
