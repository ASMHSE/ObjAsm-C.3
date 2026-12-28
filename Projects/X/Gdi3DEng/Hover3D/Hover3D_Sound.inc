; ==================================================================================================
; Title:      Hover3D_Sound.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    Sound effects of the race. They are synthesized at the start (SoundMixer.inc).
; Notes:      Loops have no decay. Their duration is a whole number of waves.
; ==================================================================================================


SND_ENGINE          equ   0
SND_WIND            equ   1
SND_BOOST           equ   2
SND_SHIELD          equ   3
SND_HIT             equ   4
SND_CRASH           equ   5
SND_BEEP            equ   6
SND_GO              equ   7
SND_EXTRA           equ   8
SND_PULSE           equ   9
SND_ARMOR           equ   10
SND_LAP             equ   11
SND_RECORD          equ   12
SND_FINISH          equ   13
SND_SELECT          equ   14
SND_COUNT           equ   15

.const
;                 Dur   Wave           F0      F1      Tone  Noise Cut0   Cut1   Att    Decay Vol
SoundTable  SYNTH {2.00, WAVE_SAW,      66.0,   66.0,   0.55, 0.12, 0.100, 0.100, 0.000, 0.0, 0.90}  ;Loop
            SYNTH {3.00, WAVE_SINE,     50.0,   50.0,   0.00, 1.00, 0.100, 0.100, 0.000, 0.0, 0.90}  ;Loop
            SYNTH {1.10, WAVE_SAW,      120.0,  460.0,  0.30, 0.90, 0.080, 0.350, 0.050, 2.6, 0.90}  ;Boost field, turbo
            SYNTH {0.70, WAVE_TRIANGLE, 440.0,  1180.0, 0.70, 0.00, 1.000, 1.000, 0.020, 4.0, 0.60}  ;Shield field
            SYNTH {0.32, WAVE_SQUARE,   150.0,  48.0,   0.50, 0.90, 0.450, 0.060, 0.001, 12.0,0.90}  ;Wall or glider
            SYNTH {1.50, WAVE_SINE,     90.0,   28.0,   0.60, 1.00, 0.320, 0.020, 0.002, 2.8, 1.00}  ;Shield empty
            SYNTH {0.22, WAVE_SINE,     523.0,  523.0,  0.70, 0.00, 1.000, 1.000, 0.004, 9.0, 0.70}  ;Countdown
            SYNTH {0.65, WAVE_SINE,     1046.0, 1046.0, 0.70, 0.00, 1.000, 1.000, 0.004, 4.0, 0.70}  ;Start
            SYNTH {0.30, WAVE_TRIANGLE, 780.0,  1560.0, 0.70, 0.00, 1.000, 1.000, 0.004, 7.0, 0.60}  ;Crystal collected
            SYNTH {1.00, WAVE_SAW,      900.0,  50.0,   0.60, 0.50, 0.450, 0.050, 0.004, 3.2, 1.00}  ;Pulse
            SYNTH {0.80, WAVE_TRIANGLE, 300.0,  900.0,  0.70, 0.05, 0.500, 0.500, 0.040, 3.0, 0.70}  ;Protection
            SYNTH {0.45, WAVE_TRIANGLE, 880.0,  880.0,  0.70, 0.00, 1.000, 1.000, 0.004, 6.0, 0.60}  ;Lap
            SYNTH {1.30, WAVE_TRIANGLE, 660.0,  1760.0, 0.70, 0.00, 1.000, 1.000, 0.010, 2.0, 0.60}  ;Best lap, victory
            SYNTH {1.10, WAVE_TRIANGLE, 880.0,  440.0,  0.70, 0.00, 1.000, 1.000, 0.010, 2.4, 0.60}  ;End of the race
            SYNTH {0.09, WAVE_SQUARE,   640.0,  760.0,  0.35, 0.00, 0.400, 0.400, 0.002, 30.0,0.50}  ;Menu
