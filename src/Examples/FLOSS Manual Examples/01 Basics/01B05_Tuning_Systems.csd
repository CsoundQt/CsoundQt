<CsoundSynthesizer>
<CsOptions>
-o dac -m128
</CsOptions>
<CsInstruments>

sr = 44100
nchnls = 2
0dbfs = 1
ksmps = 32

instr Pythagorean
  scale@global:i[] = [1, 9/8, 81/64, 4/3, 3/2]
  schedule("LetPlay", 0, 0)
  prints("Pythagorean scale\n")
endin

instr Meantone
  scale[] = [1, 10/9, 5/4, 4/3, 3/2]
  schedule("LetPlay", 0, 0)
  prints("Meantone scale\n")
endin

instr Quatertone
  scale[] = [1, 2^(1/24), 2^(2/24), 2^(3/24), 2^(4/24)]
  schedule("LetPlay", 0, 0)
  prints("Quatertone scale\n")
endin

instr Partials
  scale[] = [1, 2, 3, 4, 5]
  schedule("LetPlay", 0, 0)
  prints("Partials scale\n")
endin

instr LetPlay
  ndx:i = 0
  while ndx < 5 do
    schedule("Play", ndx, 2, scale[ndx])
    ndx += 1
  od
endin

instr Play
  freq:i = mtof:i(60) * p4
  print(freq)
  snd:a = vco2(.2, freq, 8)
  aOut  = linen(snd, .1, p3, p3/2)
  out(aOut, aOut)
endin

</CsInstruments>
<CsScore>
i "Pythagorean" 0 10
i "Meantone" 10 10
i "Quatertone" 20 10
i "Partials" 30 10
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
