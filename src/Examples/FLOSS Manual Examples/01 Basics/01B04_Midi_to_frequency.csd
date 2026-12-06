<CsoundSynthesizer>
<CsOptions>
-o dac -m128
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1
A4 = 457

instr LetPlay

  midiKeys:i[] = fillarray(69, 69, 69, 68, 67, 66, 65, 64)
  durations:i[] = fillarray(2, 1, 1, 1, 1, 1, 1, 4)
  index:i = 0
  start:i = 0
  while index < lenarray(midiKeys) do
    schedule "Play", start, durations[index]*3/2, midiKeys[index]
    start += durations[index]
    index += 1
  od

endin

instr Play

  midiKey:i = p4
  freq:i    = mtof(midiKey)
  _name:S   = mton(midiKey)
 printf_i "Midi Note = %d, Frequency = %f, Note name = %s\n",
          1, iMidiKey, iFreq, S_name
  aPluck = pluck(.2, freq, freq, 0, 1)
  aOut   = linen(aPluck, 0, p3, p3/2)
  aL, aR pan2 aOut, (midiKey-61)/10
  out(aL, aR)

endin

</CsInstruments>
<CsScore>
i "LetPlay" 0 1
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
