<CsoundSynthesizer>
<CsInstruments>
0dbfs = 1

; The knobs write to these channels. The values are already mapped by the
; knob's minimum, maximum and exponent, so the orchestra can use them directly.
instr 1
  kamp  = chnget:k("amp")
  kfreq = chnget:k("freq")
  kcut  = chnget:k("cut")
  kq    = chnget:k("q")
  kmidi = chnget:k("midi")
  kpan  = chnget:k("pan")

  asig  = oscil(1, kfreq, -1)
  asig  = tone(asig, kcut)
  asig  = atone(asig, kq * 1000)
  asig *= kamp * (kmidi / 127)
  out(asig * (1 - kpan), asig * kpan)
endin

schedule(1, 0, -1)
create
</CsInstruments>
</CsoundSynthesizer>























<bsbPanel units="pt">
 <label>Knobs</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>560</width>
 <height>470</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eff0f1</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>23</y>
  <width>475</width>
  <height>280</height>
  <uuid>{28f54e7a-fdba-4413-bd8a-a9ce250d6236}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Knob Widget

----------------------


Knobs send values to Csound through channels. Drag a knob up or down to change it; hold **Alt** while dragging for fine control. A **double click** opens a dialog where you can type an exact value, and the arrow keys, PageUp/PageDown and Home/End work when the knob has focus. Knobs also accept MIDI CC (MIDI Learn in the context menu).

----------------
**Interaction**:

* **Alt+drag**: fine adjustment
* **double click**:  type a value
* **arrows / PageUp / PageDown / Home / End**: keyboard control
* **MIDI Learn**: context menu</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>10</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#cbd2ea</bgcolor>
  <bordercolor>#a0a6b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>amp</objectName>
  <x>65</x>
  <y>320</y>
  <width>80</width>
  <height>80</height>
  <uuid>{17f47c02-d812-411e-af91-53f6b08ef93a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.27500000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f57c00</color>
  <textcolor>#202020</textcolor>
  <backgroundColor>#efe4d6</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>false</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>freq</objectName>
  <x>202</x>
  <y>320</y>
  <width>80</width>
  <height>80</height>
  <uuid>{85dc780b-72ea-4075-9396-4ecf774c6e75}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>40.00000000</minimum>
  <maximum>4000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>287.50000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f57c00</color>
  <textcolor>#783c00</textcolor>
  <backgroundColor>#783c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.5</border>
  <padding>6</padding>
  <borderColor>#783c00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>cut</objectName>
  <x>339</x>
  <y>320</y>
  <width>80</width>
  <height>80</height>
  <uuid>{59bf5202-2238-40d5-9742-975aeb22616f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>100.00000000</minimum>
  <maximum>12000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>100.00000000</step>
  <value>300.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#00838f</color>
  <textcolor>#263238</textcolor>
  <backgroundColor>#263238</backgroundColor>
  <usebackground>true</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#004d40</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>4digits</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>q</objectName>
  <x>65</x>
  <y>480</y>
  <width>80</width>
  <height>80</height>
  <uuid>{cd008bb8-5ea4-42a2-a5be-5dead2aec046}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.10000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>7.52500000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#1c5376</color>
  <textcolor>#01293f</textcolor>
  <backgroundColor>#3191d1</backgroundColor>
  <usebackground>true</usebackground>
  <border>2.5</border>
  <padding>0</padding>
  <borderColor>#3191d1</borderColor>
  <showvalue>false</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>midi</objectName>
  <x>202</x>
  <y>481</y>
  <width>80</width>
  <height>80</height>
  <uuid>{bb62d053-f12a-4fb8-a6dd-0acbbe9f8f78}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>1</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>127.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>1.00000000</step>
  <value>54.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#a14bc3</color>
  <textcolor>#4a148c</textcolor>
  <backgroundColor>#4a148c</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>2</padding>
  <borderColor>#311b92</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>pan</objectName>
  <x>339</x>
  <y>481</y>
  <width>80</width>
  <height>80</height>
  <uuid>{163b3c79-d246-45b1-9b36-e69006234d0c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-1.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-0.05000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#43a047</color>
  <textcolor>#43a047</textcolor>
  <backgroundColor>#1b5e20</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.5</border>
  <padding>0</padding>
  <borderColor>#1b5e20</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>50</x>
  <y>402</y>
  <width>108</width>
  <height>43</height>
  <uuid>{e922f228-7905-4646-8ce3-88c2baa4c2d1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Native style, 0 – 1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>188</x>
  <y>402</y>
  <width>108</width>
  <height>43</height>
  <uuid>{5923e3b5-e028-4bb1-9bdf-92a269f42a53}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Flat, padded value,
exponent 2</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>324</x>
  <y>402</y>
  <width>114</width>
  <height>43</height>
  <uuid>{9325119e-06e7-4161-8c2f-c826ab3ff0aa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Flat, 4 digits, step 100,
exponent 4</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>50</x>
  <y>562</y>
  <width>108</width>
  <height>43</height>
  <uuid>{fdbf778c-500f-4054-938d-bb38d57bee4d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>No value text,
thick border</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>187</x>
  <y>563</y>
  <width>108</width>
  <height>43</height>
  <uuid>{8eb841cb-9bc1-4d30-baa1-7b1e5ae244e1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Integer format, step 1,
MIDI CC 1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>325</x>
  <y>563</y>
  <width>108</width>
  <height>43</height>
  <uuid>{1080ac96-cdb4-4a50-8303-a9f0062703ed}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Bipolar range,
flat dark style</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e3e5ea</bgcolor>
  <bordercolor>#cbd2ea</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
</bsbPanel>
