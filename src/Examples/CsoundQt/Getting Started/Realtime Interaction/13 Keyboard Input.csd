<CsoundSynthesizer>
<CsInstruments>

instr Sense
  res:k, keydown:k = sensekey()
  
  ; When no key is pressed res is -1
  chnset(trighold(keydown, 0.1), "keydown")
  if keydown == 1 then
    chnset(res, "keyvalue")
  endif
endin

schedule(Sense, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
 













<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#2f536f</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>17</x>
  <y>21</y>
  <width>392</width>
  <height>237</height>
  <uuid>{48e54cb9-ee21-4ae8-a4c1-7cce9b13b5c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label># Keyboard Input
\
The **sensekey** opcode can receive keyboard input when the widget panel is focused</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>true</locked>
  <color>#f9f9f9</color>
  <bgcolor mode="background">#3d6d91</bgcolor>
  <bordercolor>#43779f</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>17</x>
  <y>266</y>
  <width>392</width>
  <height>322</height>
  <uuid>{4f0c3d67-7536-4fbc-9f36-784cb68eb635}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label># Button Shortcuts
\
Button and checkbox widgets can have assigned keyboard shortcuts. These have priority over the **sensekey** opcode, so *any keyboard shortcut set at the widget level will not be passed to csound*. They act as if the button/checkbox had been clicked by the user directly at the user interface. 
\
\
**They are not active in edit mode**</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>true</locked>
  <color>#f9f9f9</color>
  <bgcolor mode="background">#7286a3</bgcolor>
  <bordercolor>#43779f</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>keyvalue</objectName>
  <x>156</x>
  <y>166</y>
  <width>80</width>
  <height>32</height>
  <uuid>{866495c9-536f-460b-b7d9-ab6083980023}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>16</fontsize>
  <color>#2f536f</color>
  <bgcolor mode="background">#eaf5ff</bgcolor>
  <value>100.00000000</value>
  <step>1.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>-999999999999.00000000</minimum>
  <maximum>999999999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>71</x>
  <y>169</y>
  <width>80</width>
  <height>25</height>
  <uuid>{a32fea8a-2db5-4993-92d2-5bc5665651a1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Key Value</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName/>
  <x>115</x>
  <y>485</y>
  <width>60</width>
  <height>60</height>
  <uuid>{cdb62f76-f318-41b1-83e3-d7347f17a86d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Q</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>32</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>large</shadow>
  <color>#dde8f1</color>
  <pressedColor>#202020</pressedColor>
  <borderColor>#4b88b3</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor>#dde8f1</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>Q</keyboardShortcut>
  <pressTime>100</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName/>
  <x>185</x>
  <y>485</y>
  <width>60</width>
  <height>60</height>
  <uuid>{0b18d734-0d20-4f16-9d6d-132b5870e5da}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>W</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>32</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>large</shadow>
  <color>#dde8f1</color>
  <pressedColor>#202020</pressedColor>
  <borderColor>#4b88b3</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor>#dde8f1</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>W</keyboardShortcut>
  <pressTime>100</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName/>
  <x>255</x>
  <y>485</y>
  <width>60</width>
  <height>60</height>
  <uuid>{7cdbfaab-cf56-4343-a160-5f56041b8b6a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>E</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>32</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>large</shadow>
  <color>#dde8f1</color>
  <pressedColor>#202020</pressedColor>
  <borderColor>#4b88b3</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor>#dde8f1</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>E</keyboardShortcut>
  <pressTime>100</pressTime>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>keydown</objectName>
  <x>249</x>
  <y>167</y>
  <width>30</width>
  <height>30</height>
  <uuid>{2ed384f0-c511-4e1a-8be6-10a57bdb2b33}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <borderColor>#adadad</borderColor>
  <textColor>#303030</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <padding>3</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>265</x>
  <y>544</y>
  <width>42</width>
  <height>27</height>
  <uuid>{5c1f1303-9067-4b78-893d-ddc79c9c59cb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>toggle</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ececec</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
