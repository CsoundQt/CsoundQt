<CsoundSynthesizer>
<CsOptions>
-Ma -odac
; activate all midi inputs and real-time audio output
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

sine@global:i = ftgen(0, 0, 2^12, 10, 1)  ; a sine wave
initc7(1, 1, 1)                           ; initialize CC 1 on chan. 1 to its max level

instr 1
  cps:i = cpsmidi()                   ; read in midi pitch in cycles-per-second
  amp:i = ampmidi(1)                  ; read in key velocity. Rescale to be from 0 to 1
  vol:k = ctrl7(1, 1, 0, 1)           ; read in CC 1, chan 1. Rescale to be from 0 to 1
  sig:a = poscil(amp*vol, cps, sine)  ; an audio oscillator
  out(sig)                            ; send audio to output
endin

</CsInstruments>
<CsScore>
</CsScore>
<CsoundSynthesizer>
;example by Iain McCurdy
