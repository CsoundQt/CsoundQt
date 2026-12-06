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












<bsbPanel>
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
  <label>2. Run Csound with the button below!</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>movefader</objectName>
  <x>37</x>
  <y>78</y>
  <width>25</width>
  <height>136</height>
  <uuid>{954093bc-bde7-4825-b1c7-9fe9a9b9b774}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>false</flatStyle>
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
  <x>33</x>
  <y>235</y>
  <width>80</width>
  <height>25</height>
  <uuid>{c9c2fb70-e2e0-44bb-a5a7-bc0779c99317}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.000</label>
  <alignment>left</alignment>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>32</x>
  <y>215</y>
  <width>112</width>
  <height>21</height>
  <uuid>{ed434eea-f1c1-45b5-a365-6fb7ecd397c8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Display Values:</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Play</objectName>
  <x>35</x>
  <y>37</y>
  <width>100</width>
  <height>30</height>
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
  <fontsize>10</fontsize>
  <font/>
  <flatStyle>false</flatStyle>
  <color>#0c0c0c</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#dfdfdf</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName/>
  <x>135</x>
  <y>37</y>
  <width>201</width>
  <height>184</height>
  <uuid>{54d6d435-1afb-48c6-809f-8f2063919f77}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Look into the buttons properties: "Channel name: _Play"</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>b1485</objectName>
  <x>33</x>
  <y>282</y>
  <width>100</width>
  <height>30</height>
  <uuid>{5b60623f-edba-48f3-b0bd-1d309d4cb022}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Move Fader!</text>
  <eventLine>i1 0 5</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
  <font/>
  <flatStyle>false</flatStyle>
  <color>#0c0c0c</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#dfdfdf</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName/>
  <x>138</x>
  <y>282</y>
  <width>198</width>
  <height>113</height>
  <uuid>{d4071760-571f-4e86-8f1f-d565ec6a674f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>This button is in event mode. When pressed, it sends a score line. Here it starts instrument 1."i1 0 5"</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Stop</objectName>
  <x>33</x>
  <y>410</y>
  <width>100</width>
  <height>30</height>
  <uuid>{c5a28bd5-80cf-4ee9-9150-50a5ac207c6d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Stop Csound</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
  <font/>
  <flatStyle>false</flatStyle>
  <color>#0c0c0c</color>
  <pressedColor>#3c3c3c</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#dfdfdf</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName/>
  <x>144</x>
  <y>409</y>
  <width>182</width>
  <height>31</height>
  <uuid>{0927aac1-4f96-4c85-a917-6164e7caad6a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reserved Channel: _Stop</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>136</x>
  <y>115</y>
  <width>203</width>
  <height>117</height>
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
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
