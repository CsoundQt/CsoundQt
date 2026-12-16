<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>
sr = 44100
nchnls = 2
0dbfs = 1
ksmps = 32

instr 1
  ; read in controller data from Pd via the API using 'invalue'
  ctrl1:k = chnget:k("ctrl1")
  ctrl2:k = chnget:k("ctrl2")
  ; re-range controller values from 0 - 1 to 7 - 11
  oct:k = (ctrl2*4)+7
  ; create an oscillator
  a1 = vco2(ctrl1, cpsoct(oct), 4, 0.1)
  out(a1, a1)
endin
</CsInstruments>
<CsScore>
i 1 0 10000
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
