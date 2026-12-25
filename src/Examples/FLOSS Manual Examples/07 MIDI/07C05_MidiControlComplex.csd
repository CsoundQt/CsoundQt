<CsoundSynthesizer>
<CsOptions>
-Ma -odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

cos@global:i = ftgen(0, 0, 2^12, 11, 1)  ; a cosine wave
initc7(1, 1, 1)                          ; initialize controller to its maximum level

instr 1
  num:i = notnum()                      ; read in midi note number
  amp:i = ampmidi(0.1)                  ; read in note velocity - range 0 to 0.2
  vol:k = ctrl7(1, 1, 0, 1)             ; read in CC 1, chn 1. Re-range from 0 to 1
  portTime:k = linseg(0, 0.001, 0.01)   ; create a value that quickly ramps up to 0.01
  vol = portk(vol, portTime)            ; create filtered version of kVol
  vol2:a = interp(vol)                  ; create an a-rate version of kVol.
  range:i = 2                           ; pitch bend range in semitones
  min:i = 0                             ; equilibrium position
  pchBnd:k = pchbend(min, 2*range)      ; pitch bend in semitones (range -2 to 2)
  pchBnd = portk(pchBnd, portTime)      ; create a filtered version of kPchBnd
  env:a = linsegr(0, 0.005, 1, 0.1, 0)  ; amplitude envelope with release stage
  mul:k = aftouch(0.4, 0.85)            ; read in aftertouch
  mul = portk(mul, portTime)            ; create a filtered version of kMul
  ; create an audio signal using the 'gbuzz' additive synthesis opcode
  sig:a = gbuzz(amp*vol2*env, cpsmidinn(num+pchBnd), 70, 0, mul, cos)
  out(sig)  ; audio to output
endin

</CsInstruments>

<CsScore>
</CsScore>
<CsoundSynthesizer>
;example by Iain McCurdy
