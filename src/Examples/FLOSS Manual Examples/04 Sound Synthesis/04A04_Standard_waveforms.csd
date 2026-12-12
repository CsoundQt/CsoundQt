<CsoundSynthesizer>
<CsOptions>
-o dac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

giImp = ftgen(1, 0, 4096, 10, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1)
giSaw = ftgen(2, 0, 4096, 10, 1, -1/2, 1/3, -1/4, 1/5, -1/6, 1/7, -1/8, 1/9, -1/10)
giSqu = ftgen(3, 0, 4096, 10, 1, 0, 1/3, 0, 1/5, 0, 1/7, 0, 1/9, 0)
giTri = ftgen(4, 0, 4096, 10, 1, 0, -1/9, 0, 1/25, 0, -1/49, 0, 1/81, 0)

instr 1
  asig = poscil(.2, 457, p4)
  chnset asig, "scope"
  chnset asig, "spec"
  out(asig, asig)
endin

</CsInstruments>
<CsScore>
i 1 0 3 1
i 1 4 3 2
i 1 8 3 3
i 1 12 3 4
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
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>17</x>
  <y>29</y>
  <width>347</width>
  <height>198</height>
  <uuid>{7a9b7b1a-c9a9-4907-8953-0c2a79952fe6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2>scope</objectName2>
  <value>1.00000000</value>
  <type>scope</type>
  <source>named</source>
  <zoomx>1.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>TriggerUp</triggermode>
  <antialias>true</antialias>
  <bgcolor>#102f00</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#2e8300</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>17</x>
  <y>234</y>
  <width>500</width>
  <height>220</height>
  <uuid>{c3622fa4-b7c5-4dc3-b482-75158a24e5d5}</uuid>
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
  <maxfreq>8000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
</bsbPanel>
