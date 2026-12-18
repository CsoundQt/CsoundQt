<CsoundSynthesizer>
<CsOptions>
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

sr     = 44100
ksmps  = 128
nchnls = 2
0dbfs  = 1

/*****pvstencil simple*****/
; example for CsoundQt
; written by joachim heintz
; mai 2009

FFTSIZE@global:i = 1024

gitab ftgen 0, 0, FFTSIZE, 7, 1, FFTSIZE, 1  ; ftable just filled with 1

instr 1
  Sfile invalue "_Browse1"
  asig = diskin2:a[](Sfile, 1, 0, 1)[0]
  fsig pvsanal asig, FFTSIZE, FFTSIZE/4, FFTSIZE, 0
  klevel invalue "leveldb"
  stencil:f = pvstencil(fsig, 0, ampdb(klevel), gitab)
  
  aout = pvsynth(stencil)
  
  aout = ntrpol(asig, aout, chnget:k("stencilwet"))
  chnset aout, "specout"
  
  chnset asig, "specin"
  aL, aR = reverbsc(aout, aout, 0.86, 10000, sr, 0.5)
  wet:k = chnget("wet")
  aL = ntrpol(aout, aL, wet)
  aR = ntrpol(aout, aR, wet)
  
  out(aL, aR)
endin


</CsInstruments>
<CsScore>
i 1 0 999
e
</CsScore>
</CsoundSynthesizer>





<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>608</x>
 <y>212</y>
 <width>442</width>
 <height>354</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#e4d9e5</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse1</objectName>
  <x>14</x>
  <y>82</y>
  <width>295</width>
  <height>24</height>
  <uuid>{3ef56546-3859-4d35-9a8e-e49afa43c980}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>ClassGuitMono.flac</label>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#f5fafe</bgcolor>
  <background>nobackground</background>
  <bordercolor>#8298af</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse1</objectName>
  <x>13</x>
  <y>49</y>
  <width>100</width>
  <height>30</height>
  <uuid>{f65a18f9-f166-4be0-abc7-869a050cafdc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>/home/em/dev/forks/CsoundQt/src/Examples/SourceMaterials/ClassGuitMono.flac</stringvalue>
  <text>Open File</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.3333</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>13</x>
  <y>7</y>
  <width>249</width>
  <height>38</height>
  <uuid>{4df7df4d-05c2-4648-988f-11f640ee4779}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>pvstencil simple example</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>leveldb</objectName>
  <x>17</x>
  <y>122</y>
  <width>293</width>
  <height>27</height>
  <uuid>{3ca11a62-cebd-437a-9ed2-7d12be82426e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 50</description>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>0.50000000</exponent>
  <step>0.00000000</step>
  <value>-15.45702387</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#dbeafe</bgcolor>
  <foreground>#132659</foreground>
  <fillcolor>#60a5fa</fillcolor>
  <bordercolor>#2563eb</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>db</rulerscale>
  <rulercolor>#2563eb</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBSpectrogram" version="2">
  <objectName>specin</objectName>
  <x>15</x>
  <y>177</y>
  <width>659</width>
  <height>306</height>
  <uuid>{b64feb3e-f516-4b9f-9f16-5e3b688def84}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <history>10</history>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <colormap>viridis</colormap>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
 </bsbObject>
 <bsbObject type="BSBSpectrogram" version="2">
  <objectName>specout</objectName>
  <x>15</x>
  <y>487</y>
  <width>659</width>
  <height>306</height>
  <uuid>{60e3c33c-dfc2-433b-8c5f-ac167ae69440}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <history>10</history>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <colormap>viridis</colormap>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>327</x>
  <y>12</y>
  <width>345</width>
  <height>161</height>
  <uuid>{a67b77aa-ebb5-4dcb-bc2f-982118aba2b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The opcode **pvstencil** offers many opportunities to mask the result of a fft-analysis before resynthesizing. 

In this simple case, you can select amplitudes of the fft-bins which are beyond a certain threshold.

For another application, see the Noise Reduction example.</label>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>wet</objectName>
  <x>117</x>
  <y>828</y>
  <width>293</width>
  <height>14</height>
  <uuid>{4f2cb91b-e523-4dc2-98cb-ae1a9b127a00}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 50</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.88737201</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#dbeafe</bgcolor>
  <foreground>#132659</foreground>
  <fillcolor>#60a5fa</fillcolor>
  <bordercolor>#2563eb</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#2563eb</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>35</x>
  <y>825</y>
  <width>80</width>
  <height>25</height>
  <uuid>{bdbc6df6-71b8-4d50-bbc2-e53d087f61d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reverb Wet</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>stencilwet</objectName>
  <x>117</x>
  <y>801</y>
  <width>293</width>
  <height>14</height>
  <uuid>{25d6e9ea-ab88-4831-b35a-96e68d1517b5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.99317406</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#dbeafe</bgcolor>
  <foreground>#132659</foreground>
  <fillcolor>#60a5fa</fillcolor>
  <bordercolor>#2563eb</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#2563eb</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>35</x>
  <y>798</y>
  <width>80</width>
  <height>25</height>
  <uuid>{ba0574ee-eefc-4f11-937c-ab1720a3e10f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Stencil</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
