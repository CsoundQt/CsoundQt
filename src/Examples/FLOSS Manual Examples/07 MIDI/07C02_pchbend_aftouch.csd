<CsoundSynthesizer>
<CsOptions>
-odac -Ma
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

sine@global:i = ftgen(0, 0, 2^10, 10, 1)  ; a sine wave

instr 1
  ; -- pitch bend --
  pchBnd:k = pchbend(0, 4)    ; read in pitch bend (range -2 to 2)
  trig1:k  = changed(pchBnd)  ; if 'kPchBnd' changes generate a trigger
  if trig1 = 1 then
    printks("Pitch Bend:%f%n", 0, pchBnd)  ; print kPchBnd to console when it changes
  endif

  ; -- aftertouch --
  afttch:k = aftouch(0, 0.9)  ; read in aftertouch (range 0 to 0.9)
  trig2:k  = changed(afttch)  ; if 'kAfttch' changes generate a trigger
  if trig2 = 1 then
    printks("Aftertouch:%d%n", 0, afttch)  ; print kAfttch to console when it changes
  endif

  ; -- create a sound --
  num:i = notnum()  ; read in MIDI note number
  ; MIDI note number + pitch bend are converted to cycles per seconds
  sig:a = poscil(0.1, cpsmidinn(num+pchBnd), sine)
  out(sig)  ; audio to output
endin

</CsInstruments>
<CsScore>
</CsScore>
<CsoundSynthesizer>
;example by Iain McCurdy
