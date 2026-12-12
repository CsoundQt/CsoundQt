<CsoundSynthesizer>
<CsOptions>
-m0
</CsOptions>
<CsInstruments>

seed(0)

instr 1
  line:i[] = [.2, .5, .3]
  val:i    = random(0, 1)
  accum:i  = line[0]
  index:i  = 0
  while accum < val do
    index += 1
    accum += line[index]
  od
  prints("Random number = %.3f, next element = %f!\n", 1, val, index+97)
endin
</CsInstruments>
<CsScore>
r 10
i 1 0 0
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
