<CsoundSynthesizer>
<CsOptions>
-odac
-m128
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

// wave form with harmonics 1, 11 and 22
harmonics@global:i = ftgen(0, 0, 8192, 9, 1, .1, 0, 11, .1, 0, 22, 1, 0)

instr 1
  freq:i = p4
  prints("Frequency: %d Hz\n", freq)
  sig:a = poscil(.1, freq)
  out(sig, sig)
endin

instr 2
  freq:i = p4
  prints("F0 Frequency: %d Hz\n", freq)
  sig:a = poscil(.2, p4, harmonics)
  out(sig, sig)
endin

instr spec
  sig:a = inch(1)
  chnset(sig, "spec")
endin

schedule(spec, 0, -1)
schedule(1, 0, 2, 1000)
schedule(2, 3, 2, sr - 1000)
schedule(2, 6, 4, 1990)

</CsInstruments>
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
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>11</x>
  <y>15</y>
  <width>857</width>
  <height>432</height>
  <uuid>{cb44b70f-402d-4767-9063-bd7977d448b7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>11</x>
  <y>451</y>
  <width>857</width>
  <height>432</height>
  <uuid>{4f183ad4-f9c8-45bc-a1ac-40f9ac1253f1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>4096</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>4000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
</bsbPanel>
