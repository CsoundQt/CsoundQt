<CsoundSynthesizer>
<CsOptions>
-odac
--env:SSDIR=../../SourceMaterials
</CsOptions>

<CsInstruments>
nchnls = 2
0dbfs = 1

instr 1
  Sfile = "ClassicalGuitar.wav"
  ifilchnls = filenchnls(Sfile)
  if ifilchnls == 1 goto mono
  goto stereo
mono:
  aL soundin Sfile
  aR = aL
  goto skip
stereo:
  aL, aR soundin Sfile
skip:
  out(aL, aR)
endin

</CsInstruments>
<CsScore>
i 1 0 5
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
