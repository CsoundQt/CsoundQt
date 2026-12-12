<CsoundSynthesizer>
<CsOptions>
-odac -m128
</CsOptions>
<CsInstruments>

instr SimpleTest

  iFac = p4  ; multiplier for each audio sample

  aSinus = poscil(0.1, 500)

  kIndx = 0
  while kIndx < ksmps do
    aSinus[kIndx] = aSinus[kIndx] * iFac + aSinus[kIndx]
    kIndx += 1
  od

  out(aSinus, aSinus)

endin

instr PrintSampleIf

  aRnd    = rnd31(1, 0, 1)
  kBlkCnt = init(0)
  kSmpCnt = init(0)
  kIndx   = 0
  for kIndx in [0 ... ksmps - 1] do
    if aRnd[kIndx] > 0.99 then
      println("Block = %2d, Sample = %4d, Value = %f", kBlkCnt, kSmpCnt+kIndx, aRnd[kIndx])
    endif
  od
  kSmpCnt += ksmps
  kBlkCnt += 1
endin

instr PlaySampleIf

  aRnd = rnd31(1, 0, 1)
  aOut = init(0)

  kBlkCnt = init(0)
  kSmpCnt = init(0)

  for kIndx in [0 ... ksmps - 1] do
    if aRnd[kIndx] > 0 && aRnd[kIndx] < 1/10000 then
      aOut[kIndx] = aRnd[kIndx] * 10000
    else
      aOut[kIndx] = 0
    endif
  od

  out(aOut, aOut)

endin


</CsInstruments>
<CsScore>
i "SimpleTest" 0 1 1
i "SimpleTest" 2 1 3
i "SimpleTest" 4 1 -1
i "PrintSampleIf" 6 .033
i "PlaySampleIf" 8 10
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
<bsbPanel units="pt">
 <label/>
 <objectName/>
 <x>100</x>
 <y>100</y>
 <width>320</width>
 <height>240</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#353535</bgcolor>
 <foreground>#f0f0f0</foreground>
</bsbPanel>
