<CsoundSynthesizer>
<CsOptions>
-m0
</CsOptions>
<CsInstruments>
  
seed 0

instr 1
  iLine[] = [.2, .5, .3]
  iVal    = random(0, 1)
  iAccum  = iLine[0]
  iIndex  = 0
  while iAccum < iVal do
    iIndex += 1
    iAccum += iLine[iIndex]
  od 
  prints "Random number = %.3f, next element = %f!\n", 1, iVal, iIndex+97
endin
</CsInstruments>
<CsScore>
r 10
i 1 0 0
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
<bsbPanel>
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
