<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
// toot04-modern.csd - Chorusing
// from An Instrument Design TOOTorial by Dr. Richard Boulanger
// MODERN STYLE (Csound 7)

instr Chorus
  amp:i     = db(p4) / 3       // dBFS to linear, shared by 3 oscillators
  freq:i    = cpspch(p5)            // octave.pitch-class to Hz
  attack:i  = p6
  release:i = p7

  env:a   = linen(amp, attack, p3, release)
  mid:a   = poscil(env, freq)
  above:a = poscil(env, freq * 1.004)
  below:a = poscil(env, freq * 0.996)
  outall(mid + above + below)
endin

</CsInstruments>
<CsScore>
//  instrument  start  dur  dBFS  pitch  attack  release
i   "Chorus"    0      1    -15   8.04   0.1     0.7
i   "Chorus"    1      1    -20   8.02   0.07    0.6
i   "Chorus"    2      1    -15   8.00   0.05    0.5
i   "Chorus"    3      1    -20   8.02   0.05    0.4
i   "Chorus"    4      1    -5    8.04   0.1     0.5
i   "Chorus"    5      1    -10   8.04   0.05    0.5
i   "Chorus"    6      2    -0.5  8.04   0.03    1

</CsScore>
</CsoundSynthesizer>
<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>514</x>
 <y>322</y>
 <width>413</width>
 <height>431</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#075fa2</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>12</y>
  <width>100</width>
  <height>29</height>
  <uuid>{a6fa6d02-14cc-4f0c-b2c3-5e3da73375d3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Toot 4</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>43</y>
  <width>365</width>
  <height>114</height>
  <uuid>{80a23d3c-a09d-4c5a-a02f-838a51099125}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Next we'll animate the basic sound by mixing it with two slightly de-tuned copies of itself. We'll employ Csound's cpspch value converter which will allow us to specify the pitches by octave and pitch-class rather than by frequency, and we'll use the ampdbfs converter to specify loudness in dB FS rather than linearly.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>50</x>
  <y>276</y>
  <width>292</width>
  <height>96</height>
  <uuid>{2075a23a-bf65-471c-a1c4-f675ed4b806c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>-255.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>NoTrigger</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>162</y>
  <width>365</width>
  <height>102</height>
  <uuid>{94118d9a-d6aa-485c-81ac-b5148a74545b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Since we are adding the outputs of three oscillators, each with the same amplitude envelope, we'll scale the amplitude before we mix them. Both iscale and inote are arbitrary names to make the design a bit easier to read. Each is an i-rate variable, evaluated when the instrument is initialized.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
