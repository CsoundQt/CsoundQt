<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
  freq:k = expseg(p4, p3, p5)
  printk(1, freq)  ; prints the frequencies once a second
  sin:a = poscil(.2, freq)
  aout  = linen(sin, .01, p3, .01)
  out(aout, aout)
endin
</CsInstruments>
<CsScore>
i 1 0 5 1000 1000
i 1 6 20 20  20000
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
