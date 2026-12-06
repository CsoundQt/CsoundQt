<CsoundSynthesizer>
<CsOptions>
-o dac
</CsOptions>
<CsInstruments>

sr = 44100
nchnls = 2
0dbfs = 1
ksmps = 32

instr SineToNoise
  minFreq:k = expseg:k(1000, p3*1/5, 1000, p3*3/5, 20, p3*1/5, 20)
  maxFreq:k = expseg:k(1000, p3*1/5, 1000, p3*3/5, 20000, p3*1/5, 20000)
  rndFreq:k = expseg:k(1, p3*1/5, 1, p3*3/5, 10000, p3*1/5, 10000)
  freq:a = randomi:a(minFreq, maxFreq, rndFreq)
  sine:a = poscil:a(.1, freq)
  aOut = linen:a(sine, .5, p3, 1)
  out(aOut, aOut)
endin

instr NoiseToSine
  noise:a = rand:a(.1, 2, 1)
  bw:k    = expseg:k(10000, p3*1/5, 10000, p3*3/5, .1, p3*1/5, .1)
  filt:a  = reson:a(noise, 1000, bw, 2)
  aOut    = linen:a(filt, .5, p3, 1)
  out(aOut, aOut)
endin

</CsInstruments>
<CsScore>
i "SineToNoise" 0 10
i "NoiseToSine" 11 10
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
