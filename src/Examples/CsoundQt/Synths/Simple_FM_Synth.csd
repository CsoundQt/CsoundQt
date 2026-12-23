<CsoundSynthesizer>
<CsOptions>
--midi-key-cps=4 --midi-velocity=5
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 64
nchnls = 2
0dbfs = 1

; Make sure CsOptions are not ignored in the preferences,
; Otherwise Realtime MIDI input will not work.

massign 0, 1

instr 1  ; Simple two operator FM synth
  
  ifreq = p4  ; From p4 in the score or cps from MIDI note
  kfreq = ifreq > 0 ? ifreq : chnget:k("freq")
  
  kmodfactor = chnget("modfactor")
  kmodindex  = chnget("modindex")
  ; Mod envelope
  kmodatt = chnget("modatt")
  kmoddec = chnget("moddec")
  kmodsus = chnget("modsus")
  kmodrel = chnget("modrel")
  amodenv = madsr(i(kmodatt), i(kmoddec), i(kmodsus), i(kmodrel))

  kmodfreq = kmodfactor*kfreq
  ; Index = Am * fc/fm
  kmodamp = kmodindex*kmodfactor*kfreq
  ; Modulator 2
  amod = poscil(amodenv*kmodamp, kmodfreq)

  ; Carrier amp envelope
  kaatt = chnget("aatt")
  kadec = chnget("adec")
  kasus = chnget("asus")
  karel = chnget("arel")
  aenv  = madsr(i(kaatt), i(kadec), i(kasus), i(karel))

  ; Carrier
  aout = poscil(aenv, kfreq+amod)

  ; Output
  klevel = chnget("level")
  ; chnset(kmodindex, "index")

  out(aout*klevel, aout*klevel)
endin

instr 99  ; Always on instrument
  ; This instrument updates the modulator's frequencies
  ; which depend on the base frequency and the freq.
  ; factors.
  kfreq = chnget("freq")
  kmodfactor = chnget("modfactor")
  chnset(kfreq*kmodfactor, "mod1freq")

  ; Display spectrum
  aoutl, aoutr monitor
  chnset aoutl, "spec"

endin

schedule(99, 0, -1)

</CsInstruments>
</CsoundSynthesizer>













<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>707</width>
 <height>667</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>303</x>
  <y>57</y>
  <width>124</width>
  <height>216</height>
  <uuid>{d24a6567-245e-4b96-a96c-265154ea2763}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Carrier Amp Env</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>true</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#b9b9b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>aatt</objectName>
  <x>315</x>
  <y>85</y>
  <width>20</width>
  <height>100</height>
  <uuid>{52285914-cd8e-4320-83ed-740bb6e00cc5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.05000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>adec</objectName>
  <x>343</x>
  <y>85</y>
  <width>20</width>
  <height>100</height>
  <uuid>{ae9a1fd4-3a2d-455e-8cf9-0bee3b33cf35}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.11000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>asus</objectName>
  <x>367</x>
  <y>85</y>
  <width>20</width>
  <height>100</height>
  <uuid>{3f6778f4-f803-452b-8ad0-0c9d5c4cbd5d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.57999998</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>arel</objectName>
  <x>394</x>
  <y>85</y>
  <width>20</width>
  <height>100</height>
  <uuid>{ca4f7523-9201-4206-b2b6-a072148c3a2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.46000099</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>316</x>
  <y>184</y>
  <width>18</width>
  <height>24</height>
  <uuid>{bcf32e26-2bf7-4ad4-8a7b-69ef032ace4a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>A</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>345</x>
  <y>184</y>
  <width>18</width>
  <height>24</height>
  <uuid>{d5344ca1-d562-4dd8-a4fe-8dd5733a623e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>D</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>370</x>
  <y>184</y>
  <width>18</width>
  <height>24</height>
  <uuid>{73d35ddb-baba-41e2-bf82-d6b91c90cf99}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>S</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>395</x>
  <y>183</y>
  <width>18</width>
  <height>24</height>
  <uuid>{a656444c-2c8f-4ec7-ba9d-28908c0c930b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>R</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>level</objectName>
  <x>360</x>
  <y>205</y>
  <width>60</width>
  <height>60</height>
  <uuid>{72278ecf-6354-4450-ac8e-0dd2e1ae75a8}</uuid>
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
  <value>0.43200000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>371</x>
  <y>254</y>
  <width>45</width>
  <height>26</height>
  <uuid>{28be316d-00c7-4ce9-aa38-795d5e410491}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Level</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>b3682</objectName>
  <x>325</x>
  <y>285</y>
  <width>93</width>
  <height>28</height>
  <uuid>{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Note</text>
  <eventLine>i 1 0 -1 0</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#cbceff</color>
  <pressedColor>#9a9cc1</pressedColor>
  <borderColor>#9a9cc1</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>freq</objectName>
  <x>326</x>
  <y>322</y>
  <width>60</width>
  <height>60</height>
  <uuid>{b570746e-7bce-4da8-8d2c-484962ef3051}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>false</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>110.00000000</minimum>
  <maximum>880.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>312.20001221</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>345</x>
  <y>367</y>
  <width>35</width>
  <height>25</height>
  <uuid>{440ae8a0-c22e-4bc6-90b6-b38735055e8a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Hz</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>7</x>
  <y>3</y>
  <width>421</width>
  <height>46</height>
  <uuid>{7d867dcb-f254-41e1-9688-ac4493acaffa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Simple FM Synth</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>22</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffe88c</color>
  <bgcolor mode="background">#a68e19</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>7</x>
  <y>57</y>
  <width>291</width>
  <height>217</height>
  <uuid>{997d3d17-6315-467b-87e9-f90019528715}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Modulator</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>true</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#b9b9b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>modatt</objectName>
  <x>20</x>
  <y>115</y>
  <width>20</width>
  <height>100</height>
  <uuid>{92b90402-b30e-4fe4-89cf-1d190c50ac1f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.12000088</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>moddec</objectName>
  <x>46</x>
  <y>115</y>
  <width>20</width>
  <height>100</height>
  <uuid>{154d0574-233c-4e7e-99d0-40f38e808105}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.87000012</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>modsus</objectName>
  <x>73</x>
  <y>115</y>
  <width>20</width>
  <height>100</height>
  <uuid>{43b9c7cb-bb3e-4ac4-bf07-f36f2f672969}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.41999999</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>modrel</objectName>
  <x>98</x>
  <y>115</y>
  <width>20</width>
  <height>100</height>
  <uuid>{bf98c730-c083-47f3-81b9-1f6c760589ab}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 32</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.46000054</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f5f5f4</bgcolor>
  <foreground>#292524</foreground>
  <fillcolor>#78716c</fillcolor>
  <bordercolor>#57534e</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>1</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#57534e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>21</x>
  <y>215</y>
  <width>18</width>
  <height>24</height>
  <uuid>{226aa66a-4728-443b-943b-11fd61f3d619}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>A</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>49</x>
  <y>215</y>
  <width>18</width>
  <height>24</height>
  <uuid>{0705b2ef-d2e0-4e2f-9849-12a2e972b3a7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>D</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>74</x>
  <y>215</y>
  <width>18</width>
  <height>24</height>
  <uuid>{dac7bfb6-8958-4e09-9e92-a120e30d88f0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>S</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>99</x>
  <y>214</y>
  <width>18</width>
  <height>24</height>
  <uuid>{75f53fde-54c5-44de-a089-5b1a603e64ff}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>R</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>modfactor</objectName>
  <x>210</x>
  <y>95</y>
  <width>78</width>
  <height>25</height>
  <uuid>{02d4392c-1838-481c-b42d-3fc69183fff6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#c9ddf0</bgcolor>
  <resolution>0.01000000</resolution>
  <minimum>-1e+12</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <value>2.71</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>128</x>
  <y>96</y>
  <width>82</width>
  <height>24</height>
  <uuid>{85f65a4a-d052-4eb3-bb50-5e8c38687862}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Freq factor</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>128</x>
  <y>125</y>
  <width>82</width>
  <height>25</height>
  <uuid>{3fde78a2-f109-4353-a6cf-7cb11b6785d4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>mod1freq</objectName>
  <x>208</x>
  <y>125</y>
  <width>81</width>
  <height>26</height>
  <uuid>{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>846.062</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>modindex</objectName>
  <x>137</x>
  <y>175</y>
  <width>80</width>
  <height>80</height>
  <uuid>{fec82d6b-f6d2-4998-b80a-aa8767afe151}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>5.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.12350000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>135</x>
  <y>236</y>
  <width>80</width>
  <height>25</height>
  <uuid>{5abc7fa0-6696-4ce5-a5ba-a57ab880c052}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Index</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>5</x>
  <y>285</y>
  <width>312</width>
  <height>107</height>
  <uuid>{ac1cafe0-a2b2-40e3-9eb7-ba9181805e25}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>1.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>1.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>TriggerUp</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>5</x>
  <y>396</y>
  <width>500</width>
  <height>220</height>
  <uuid>{a0a0ae34-ca02-41b1-aa49-fbe37790671e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>12000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <source>audio</source>
  <userealfreqs>true</userealfreqs>
  <decimate>true</decimate>
  <pointsize>3</pointsize>
  <pointopacity>0.95</pointopacity>
  <gausswidth>25</gausswidth>
  <gausspower>false</gausspower>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#888844</gridcolor>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="P1" id="0" sortOrder="0" created="2026-12-23T10:51:26Z" recalled="2026-12-23T11:07:43Z" >
<value id="{52285914-cd8e-4320-83ed-740bb6e00cc5}" mode="1" >0.05000100</value>
<value id="{ae9a1fd4-3a2d-455e-8cf9-0bee3b33cf35}" mode="1" >0.11000100</value>
<value id="{3f6778f4-f803-452b-8ad0-0c9d5c4cbd5d}" mode="1" >0.57999998</value>
<value id="{ca4f7523-9201-4206-b2b6-a072148c3a2c}" mode="1" >0.46000099</value>
<value id="{72278ecf-6354-4450-ac8e-0dd2e1ae75a8}" mode="1" >0.36539999</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="4" >0</value>
<value id="{b570746e-7bce-4da8-8d2c-484962ef3051}" mode="1" >312.20001221</value>
<value id="{92b90402-b30e-4fe4-89cf-1d190c50ac1f}" mode="1" >0.12000088</value>
<value id="{154d0574-233c-4e7e-99d0-40f38e808105}" mode="1" >0.87000012</value>
<value id="{43b9c7cb-bb3e-4ac4-bf07-f36f2f672969}" mode="1" >0.41999999</value>
<value id="{bf98c730-c083-47f3-81b9-1f6c760589ab}" mode="1" >0.46000054</value>
<value id="{02d4392c-1838-481c-b42d-3fc69183fff6}" mode="1" >1.67999995</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="1" >524.49597168</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="4" >524.496</value>
<value id="{fec82d6b-f6d2-4998-b80a-aa8767afe151}" mode="1" >2.87350011</value>
<value id="{ac1cafe0-a2b2-40e3-9eb7-ba9181805e25}" mode="1" >1.00000000</value>
<value id="{909054a4-9e57-47ef-a7bd-b8206dacc4ac}" mode="1" >0.00000000</value>
<value id="{a0a0ae34-ca02-41b1-aa49-fbe37790671e}" mode="1" >0.00000000</value>
</preset>
<preset name="P2" id="1" sortOrder="1" created="2026-12-23T10:53:38Z" recalled="2026-12-23T11:10:23Z" >
<value id="{52285914-cd8e-4320-83ed-740bb6e00cc5}" mode="1" >0.29000071</value>
<value id="{ae9a1fd4-3a2d-455e-8cf9-0bee3b33cf35}" mode="1" >0.88000011</value>
<value id="{3f6778f4-f803-452b-8ad0-0c9d5c4cbd5d}" mode="1" >0.57999998</value>
<value id="{ca4f7523-9201-4206-b2b6-a072148c3a2c}" mode="1" >0.46000099</value>
<value id="{72278ecf-6354-4450-ac8e-0dd2e1ae75a8}" mode="1" >0.36539999</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="4" >0</value>
<value id="{b570746e-7bce-4da8-8d2c-484962ef3051}" mode="1" >312.20001221</value>
<value id="{92b90402-b30e-4fe4-89cf-1d190c50ac1f}" mode="1" >0.82999998</value>
<value id="{154d0574-233c-4e7e-99d0-40f38e808105}" mode="1" >0.87000012</value>
<value id="{43b9c7cb-bb3e-4ac4-bf07-f36f2f672969}" mode="1" >0.41999999</value>
<value id="{bf98c730-c083-47f3-81b9-1f6c760589ab}" mode="1" >0.46000054</value>
<value id="{02d4392c-1838-481c-b42d-3fc69183fff6}" mode="1" >1.32000005</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="1" >412.10400391</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="4" >412.104</value>
<value id="{fec82d6b-f6d2-4998-b80a-aa8767afe151}" mode="1" >4.18599987</value>
<value id="{ac1cafe0-a2b2-40e3-9eb7-ba9181805e25}" mode="1" >1.00000000</value>
<value id="{909054a4-9e57-47ef-a7bd-b8206dacc4ac}" mode="1" >0.00000000</value>
<value id="{a0a0ae34-ca02-41b1-aa49-fbe37790671e}" mode="1" >0.00000000</value>
</preset>
<preset name="P3" id="2" sortOrder="2" created="2026-12-23T11:07:40Z" recalled="2026-12-23T11:10:18Z" >
<value id="{52285914-cd8e-4320-83ed-740bb6e00cc5}" mode="1" >0.05000100</value>
<value id="{ae9a1fd4-3a2d-455e-8cf9-0bee3b33cf35}" mode="1" >0.11000100</value>
<value id="{3f6778f4-f803-452b-8ad0-0c9d5c4cbd5d}" mode="1" >0.57999998</value>
<value id="{ca4f7523-9201-4206-b2b6-a072148c3a2c}" mode="1" >0.46000099</value>
<value id="{72278ecf-6354-4450-ac8e-0dd2e1ae75a8}" mode="1" >0.36539999</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="1" >0.00000000</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="4" >0</value>
<value id="{92b90402-b30e-4fe4-89cf-1d190c50ac1f}" mode="1" >0.12000088</value>
<value id="{154d0574-233c-4e7e-99d0-40f38e808105}" mode="1" >0.87000012</value>
<value id="{43b9c7cb-bb3e-4ac4-bf07-f36f2f672969}" mode="1" >0.41999999</value>
<value id="{bf98c730-c083-47f3-81b9-1f6c760589ab}" mode="1" >0.46000054</value>
<value id="{02d4392c-1838-481c-b42d-3fc69183fff6}" mode="1" >0.38000000</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="1" >118.63600159</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="4" >118.636</value>
<value id="{fec82d6b-f6d2-4998-b80a-aa8767afe151}" mode="1" >4.68599987</value>
<value id="{ac1cafe0-a2b2-40e3-9eb7-ba9181805e25}" mode="1" >1.00000000</value>
<value id="{a0a0ae34-ca02-41b1-aa49-fbe37790671e}" mode="1" >0.00000000</value>
</preset>
<preset name="P4" id="3" sortOrder="3" created="2026-12-23T11:08:07Z" recalled="2026-12-23T11:10:28Z" >
<value id="{52285914-cd8e-4320-83ed-740bb6e00cc5}" mode="1" >0.05000100</value>
<value id="{ae9a1fd4-3a2d-455e-8cf9-0bee3b33cf35}" mode="1" >0.11000100</value>
<value id="{3f6778f4-f803-452b-8ad0-0c9d5c4cbd5d}" mode="1" >0.57999998</value>
<value id="{ca4f7523-9201-4206-b2b6-a072148c3a2c}" mode="1" >0.46000099</value>
<value id="{72278ecf-6354-4450-ac8e-0dd2e1ae75a8}" mode="1" >0.88200003</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="1" >0.00000000</value>
<value id="{8fd7940b-e8ae-4dcc-ad46-a1122c8304dc}" mode="4" >0</value>
<value id="{92b90402-b30e-4fe4-89cf-1d190c50ac1f}" mode="1" >0.12000088</value>
<value id="{154d0574-233c-4e7e-99d0-40f38e808105}" mode="1" >0.87000012</value>
<value id="{43b9c7cb-bb3e-4ac4-bf07-f36f2f672969}" mode="1" >0.41999999</value>
<value id="{bf98c730-c083-47f3-81b9-1f6c760589ab}" mode="1" >0.46000054</value>
<value id="{02d4392c-1838-481c-b42d-3fc69183fff6}" mode="1" >2.71000004</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="1" >846.06201172</value>
<value id="{96ac1dfc-84fa-4ea8-a8c2-c9a0cf1cae9a}" mode="4" >846.062</value>
<value id="{fec82d6b-f6d2-4998-b80a-aa8767afe151}" mode="1" >1.87349999</value>
<value id="{ac1cafe0-a2b2-40e3-9eb7-ba9181805e25}" mode="1" >1.00000000</value>
<value id="{a0a0ae34-ca02-41b1-aa49-fbe37790671e}" mode="1" >0.00000000</value>
</preset>
</bsbPresets>
