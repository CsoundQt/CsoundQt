<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 128
nchnls = 2
0dbfs = 1


instr 1
	ioffx = 100
	ioffy = 0
	iscalex = 3
	iscaley = 200
	
	krelx  chnget  "_MouseRelX"
	krely  chnget  "_MouseRelY"
	
	kcps = (krelx /iscalex) + ioffx
	kcps portk kcps, 0.04 ;smooth signal
	
	kamp = (krely/iscaley) + ioffy
	kamp portk kamp, 0.04 ;smooth signal
	
	aout oscil3 kamp, kcps, 1
	outs aout, aout
endin

</CsInstruments>
<CsScore>
f 1 0 1024 10 1
i 1 0 200
e
</CsScore>
</CsoundSynthesizer>



<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>166</x>
 <y>212</y>
 <width>661</width>
 <height>315</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#bbffa6</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseX</objectName>
  <x>107</x>
  <y>19</y>
  <width>60</width>
  <height>30</height>
  <uuid>{7772e70f-3b40-4ccb-bad8-890272f5eca1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>1549</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseY</objectName>
  <x>107</x>
  <y>55</y>
  <width>60</width>
  <height>30</height>
  <uuid>{1b005161-106a-4dee-b690-394f2ca0d542}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>152</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseRelX</objectName>
  <x>107</x>
  <y>91</y>
  <width>60</width>
  <height>30</height>
  <uuid>{c0b4e6d9-ae0f-43ff-bd6c-5d5cc1f4069a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>660</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseRelY</objectName>
  <x>107</x>
  <y>128</y>
  <width>60</width>
  <height>30</height>
  <uuid>{42b32b09-6dd2-4fb1-8937-f9a98dcd0fd3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>151</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>20</y>
  <width>80</width>
  <height>30</height>
  <uuid>{661a920f-1940-42c5-a3a9-805e987cdaa5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseX</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>56</y>
  <width>80</width>
  <height>30</height>
  <uuid>{22a18513-ee55-4776-9d7a-810f17c896df}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseY</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>92</y>
  <width>80</width>
  <height>30</height>
  <uuid>{eadf5acb-93f6-48e7-963d-1d89e9eae369}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseRelX</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>129</y>
  <width>80</width>
  <height>30</height>
  <uuid>{f3e65bf7-2675-4ac6-ba8c-13161b753ad3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseRelY</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseBut1</objectName>
  <x>107</x>
  <y>165</y>
  <width>60</width>
  <height>30</height>
  <uuid>{1b8b98ee-a972-4b2d-aaa8-afbfaa9c61e4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_MouseBut2</objectName>
  <x>107</x>
  <y>202</y>
  <width>60</width>
  <height>30</height>
  <uuid>{7a5f18f6-fe30-4506-8946-b4f37bacec28}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#323232</color>
  <bgcolor mode="background">#f2ffed</bgcolor>
  <bordercolor>#b0cea7</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>166</y>
  <width>80</width>
  <height>30</height>
  <uuid>{aa9a39f0-0d4d-4633-b603-35fa9519ba95}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseBut1</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>203</y>
  <width>80</width>
  <height>30</height>
  <uuid>{e74bf658-19b7-463f-9a1c-dd4f5fb507e9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_MouseBut2</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>184</x>
  <y>19</y>
  <width>258</width>
  <height>101</height>
  <uuid>{74a96012-3452-49c8-9647-03aee70f32ec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>The reserved mouse channels receive the mouse position and button state within the widget panel, even while Csound is not running.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#232323</color>
  <bgcolor mode="background">#d9eccf</bgcolor>
  <bordercolor>#aacb9e</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>10</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
</bsbPanel>
