<CsoundSynthesizer>
<CsInstruments>
0dbfs = 1

instr 1
  aSine = poscil(1, 2205)
  for idx:k in [0 ... ksmps - 1] do
    println("Index: %d, Value: %f", idx, aSine[idx])
  od
endin
</CsInstruments>

<CsScore>
i 1 0 [1/2205]
</CsScore>
</CsoundSynthesizer>

;example by joachim heintz
