/* Getting Started .. Realtime Interaction: Widgets-Buttontypes

This example concentrates on the different button-types. 

Buttons send momentary values (0 or 1) to a channel. There are some reserved 
Channel names in CsoundQt, which enable to control functionality of CsoundQt 
from the Widgets Panel. In this example we use Channel "_Play", to run Csound
(notice that the button is in "value" mode, see the properties). 

Read more about reserved channels in: (Examples-> Widgets->Reserved Channels)

The "Move Fader!" button is in "event" mode, so it sends a score event when pressed

*/

<CsoundSynthesizer>
<CsInstruments>


instr 1  ; Move Fader
  moveUp:k = linseg(0, 3, 1, 1, 1, 0.5, 0)
  chnset(moveUp, "movefader")
endin

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 













<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#043e67</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>34</x>
  <y>3</y>
  <width>312</width>
  <height>32</height>
  <uuid>{e394b4c5-4b96-4375-8fff-e22d8b415d8c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Run Csound with the button below</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>movefader</objectName>
  <x>107</x>
  <y>141</y>
  <width>25</width>
  <height>136</height>
  <uuid>{954093bc-bde7-4825-b1c7-9fe9a9b9b774}</uuid>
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
  <value>0.62000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#434343</bgcolor>
  <foreground>#daeff3</foreground>
  <fillcolor>#828282</fillcolor>
  <bordercolor>#a1a1a1</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>movefader</objectName>
  <x>80</x>
  <y>290</y>
  <width>80</width>
  <height>25</height>
  <uuid>{c9c2fb70-e2e0-44bb-a5a7-bc0779c99317}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.620</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#ffffff</color>
  <bgcolor mode="background">#032b46</bgcolor>
  <bordercolor>#076aac</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Play</objectName>
  <x>45</x>
  <y>45</y>
  <width>155</width>
  <height>64</height>
  <uuid>{07e6521d-fa43-4400-b438-b27145bfcf06}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Run Csound</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>20</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#065e98</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#2f83c3</borderColor>
  <textColor>#eeeeee</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>b1485</objectName>
  <x>70</x>
  <y>365</y>
  <width>100</width>
  <height>54</height>
  <uuid>{5b60623f-edba-48f3-b0bd-1d309d4cb022}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Move Fader!</text>
  <eventLine>i1 0 5</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>15</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>false</flatStyle>
  <color>#0c0c0c</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#dfdfdf</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Stop</objectName>
  <x>70</x>
  <y>480</y>
  <width>100</width>
  <height>54</height>
  <uuid>{c5a28bd5-80cf-4ee9-9150-50a5ac207c6d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Stop Csound</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>15</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>false</flatStyle>
  <color>#0c0c0c</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#dfdfdf</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>225</x>
  <y>145</y>
  <width>236</width>
  <height>122</height>
  <uuid>{8cc654c8-64f8-4d08-a799-ca91dedc29ab}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_Play is a reserved channel to control CsoundQt functionality. (Run Csound) The button has to be in value mode, to send this message. </label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#065990</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>225</x>
  <y>45</y>
  <width>236</width>
  <height>63</height>
  <uuid>{e847dccd-3bf8-47f5-8265-a6b2bd9bd2ae}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Look into the button's properties. The channel name is "_Play"</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#065990</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>225</x>
  <y>350</y>
  <width>236</width>
  <height>89</height>
  <uuid>{6eaa82fa-4009-4969-ae6f-70edf2e8c415}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>This button is in "event" mode. When pressed, it sends a score event.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#065990</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>225</x>
  <y>485</y>
  <width>236</width>
  <height>46</height>
  <uuid>{07f2c500-a00a-4e7e-920c-a1b40981b972}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reserved Channel: **_Stop**</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#065990</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
