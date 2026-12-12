<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>

instr 1
  for icount in [1 ... 9] do
    print(icount)
  od
  prints("Instr 1 terminated!\n")
endin

instr 2
  for icount in [1 ... 10] do
    print(icount)
  od
  prints("Instr 2 terminated!\n")
endin

instr 3  ; counts from 10 downwards and checks if > 0
  icount = 10
  while icount > 0 do
    print(icount)
    icount -= 1
  od
  prints("Instr 3 terminated!\n")
endin

instr 4
  for icount in [10 ... 0, -1] do
    print(icount)
  od
  prints("Instr 4 terminated!\n")
endin

</CsInstruments>
<CsScore>
i 1 0 0
i 2 0 0
i 3 0 0
i 4 0 0
e 0.1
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
 <bgcolor mode="background">#f0f0f0</bgcolor>
 <foreground>#202020</foreground>
</bsbPanel>
