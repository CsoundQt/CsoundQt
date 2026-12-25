<CsoundSynthesizer>
<CsOptions>
-Ma -odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

sine@global:i = ftgen(0, 0, 2^12, 10, 1)
initc7(1, 1, 1)  ; initialize CC 1 to its max. level

instr 1
  cps:i = cpsmidi()                    ; read in midi pitch in cycles-per-second
  amp:i = ampmidi(1)                   ; read in note velocity - re-range 0 to 1
  vol:k = ctrl7(1, 1, 0, 1)            ; read in CC 1, chan. 1. Re-range from 0 to 1
  portTime:k = linseg(0, 0.001, 0.01)  ; create a value that quickly ramps up to .01
  vol = portk(vol, portTime)           ; create a filtered version of kVol
  vol2:a = interp(vol*amp) * linsegr:a(0, 0.01, 1, 0.01, 0) ; declick 
  sig:a = poscil(vol2, cps, sine)
  out(sig)
endin

</CsInstruments>
<CsoundSynthesizer>
;example by Iain McCurdy
