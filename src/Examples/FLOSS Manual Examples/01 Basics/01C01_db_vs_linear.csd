<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1                    ; linear amplitude rise
  amp:k = line(0, p3, 1)   ; amp rise 0->1
  sig:a = poscil(1, 1000)  ; 1000 Hz sine
  aout  = sig * amp
  out(aout, aout)
endin

instr 2                     ; linear rise of dB
  db:k  = line(-80, p3, 0)  ; dB rise -80 -> 0
  sig:a = poscil(1, 1000)   ; 1000 Hz sine
  amp:k = ampdb(db)         ; transformation db -> amp
  aout  = sig * amp
  out(aout, aout)
endin

</CsInstruments>
<CsScore>
i 1 0 10
i 2 11 10
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
