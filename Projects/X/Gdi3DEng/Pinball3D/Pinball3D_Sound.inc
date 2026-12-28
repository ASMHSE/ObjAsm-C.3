; ==================================================================================================
; Title:      Pinball3D_Sound.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    Sound effects. They are synthesized at the start (SoundMixer.inc).
; Notes:      Loops have no decay. Their duration is a whole number of waves.
; ==================================================================================================


SND_ROLL            equ   0
SND_FLIPUP          equ   1
SND_FLIPBACK        equ   2
SND_BUMPER          equ   3
SND_SLING           equ   4
SND_METAL           equ   5
SND_RUBBER          equ   6
SND_BELL            equ   7
SND_LAUNCH          equ   8
SND_LOST            equ   9
SND_SAVED           equ   10
SND_BONUS           equ   11
SND_START           equ   12
SND_TILT            equ   13
SND_WIRE            equ   14
SND_RAMP            equ   15
SND_RADAR           equ   16
SND_CARGO           equ   17
SND_DOCK            equ   18
SND_RADIO           equ   19
SND_NOTE            equ   20
SND_MAGNET          equ   21
SND_COUNT           equ   22

.const
;                 Dur   Wave           F0      F1      Tone  Noise Cut0   Cut1   Att    Decay Vol
SoundTable  SYNTH {2.00, WAVE_SINE,     55.0,   55.0,   0.10, 1.00, 0.060, 0.060, 0.000, 0.0, 0.90}  ;Loop, ball on wood
            SYNTH {0.12, WAVE_TRIANGLE, 190.0,  70.0,   0.80, 0.70, 0.500, 0.120, 0.001, 42.0,0.95}  ;Coil and stop
            SYNTH {0.08, WAVE_TRIANGLE, 120.0,  60.0,   0.50, 0.60, 0.300, 0.080, 0.001, 60.0,0.60}
            SYNTH {0.35, WAVE_SINE,     620.0,  180.0,  0.75, 0.45, 0.600, 0.100, 0.001, 15.0,0.95}
            SYNTH {0.18, WAVE_TRIANGLE, 300.0,  90.0,   0.80, 0.75, 0.600, 0.150, 0.001, 28.0,0.90}
            SYNTH {0.16, WAVE_SINE,     2650.0, 2600.0, 0.35, 0.25, 0.700, 0.400, 0.001, 38.0,0.60}
            SYNTH {0.10, WAVE_SINE,     160.0,  90.0,   0.80, 0.30, 0.200, 0.060, 0.001, 45.0,0.80}
            SYNTH {0.90, WAVE_SINE,     1318.0, 1318.0, 0.80, 0.00, 1.000, 1.000, 0.002, 6.0, 0.60}
            SYNTH {0.45, WAVE_TRIANGLE, 110.0,  45.0,   0.60, 1.00, 0.400, 0.060, 0.001, 12.0,0.95}
            SYNTH {1.10, WAVE_TRIANGLE, 330.0,  82.0,   0.80, 0.10, 0.300, 0.100, 0.005, 3.0, 0.80}
            SYNTH {0.60, WAVE_TRIANGLE, 440.0,  1320.0, 0.80, 0.00, 1.000, 1.000, 0.005, 3.5, 0.65}
            SYNTH {1.20, WAVE_TRIANGLE, 660.0,  1980.0, 0.75, 0.00, 1.000, 1.000, 0.005, 2.4, 0.70}
            SYNTH {0.80, WAVE_TRIANGLE, 220.0,  880.0,  0.75, 0.05, 0.800, 1.000, 0.010, 3.0, 0.70}
            SYNTH {0.90, WAVE_SAW,      140.0,  60.0,   0.60, 0.20, 0.200, 0.080, 0.005, 3.0, 0.90}
            SYNTH {2.00, WAVE_SAW,      96.0,   96.0,   0.16, 1.00, 0.300, 0.300, 0.000, 0.0, 0.75}  ;Loop, ball on wire
            SYNTH {0.30, WAVE_TRIANGLE, 180.0,  320.0,  0.45, 0.70, 0.120, 0.300, 0.020, 9.0, 0.80}
            SYNTH {0.05, WAVE_TRIANGLE, 1150.0, 900.0,  0.60, 0.50, 0.700, 0.300, 0.001, 70.0,0.70}  ;One click of the spinner
            SYNTH {0.40, WAVE_TRIANGLE, 150.0,  60.0,   0.70, 0.90, 0.350, 0.050, 0.001, 13.0,0.95}
            SYNTH {0.55, WAVE_SINE,     210.0,  70.0,   0.80, 0.40, 0.250, 0.050, 0.002, 9.0, 0.95}
            SYNTH {0.12, WAVE_SQUARE,   1800.0, 1500.0, 0.10, 1.00, 0.600, 0.500, 0.004, 14.0,0.60}  ;Noise of the radio
            SYNTH {0.55, WAVE_TRIANGLE, 523.25, 523.25, 0.80, 0.00, 1.000, 1.000, 0.004, 6.5, 0.70}  ;C5
            SYNTH {0.85, WAVE_SAW,      62.0,   98.0,   0.75, 0.08, 0.120, 0.300, 0.030, 1.2, 0.80}  ;Hum of the magnet
