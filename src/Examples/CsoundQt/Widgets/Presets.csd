<CsoundSynthesizer>
<CsInstruments>

; Nothing here.... Just look at the widget panel!

</CsInstruments>
<CsScore>

</CsScore>
</CsoundSynthesizer>
















<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>613</x>
 <y>178</y>
 <width>408</width>
 <height>432</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#444444</bgcolor>
 <foreground>#f5f5f5</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>slider1</objectName>
  <x>77</x>
  <y>124</y>
  <width>19</width>
  <height>204</height>
  <uuid>{bda239fc-c898-4189-b11b-7da70632f971}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 55</description>
  <minimum>0.00000000</minimum>
  <maximum>1000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#7e5b5b</bgcolor>
  <foreground>#f5b0ae</foreground>
  <fillcolor>#c58b8b</fillcolor>
  <bordercolor>#f5b0ae</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#f5b0ae</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>knob1</objectName>
  <x>150</x>
  <y>128</y>
  <width>80</width>
  <height>80</height>
  <uuid>{088e0989-51c6-459f-9367-5de9207fb81f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#feec22</color>
  <textcolor>#feec22</textcolor>
  <backgroundColor>#706b61</backgroundColor>
  <usebackground>true</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#8f7a66</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>spinbox1</objectName>
  <x>152</x>
  <y>257</y>
  <width>80</width>
  <height>30</height>
  <uuid>{7f11964b-c55f-4334-a22b-d12eb00d2c20}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <color>#1e1e1e</color>
  <bgcolor mode="background">#e6e6e6</bgcolor>
  <resolution>0.00100000</resolution>
  <minimum>-1e+12</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <value>0</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>13</x>
  <y>14</y>
  <width>388</width>
  <height>73</height>
  <uuid>{8ec38602-3ddb-443b-8379-6de49d6b4f4a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Widget Presets</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>32</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#0f0f0f</color>
  <bgcolor mode="background">#a2a2a2</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>358</y>
  <width>364</width>
  <height>99</height>
  <uuid>{9d092417-ec1d-4655-939a-1419fd72d7eb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Widget presets can be saved and recalled by right clicking on the widget panel, from the **Widgets → Preset Manager** menu, or by a button using the reserved channel `_PresetManager`.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>10</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#3a0f0f</color>
  <bgcolor mode="background">#bababa</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>465</y>
  <width>364</width>
  <height>196</height>
  <uuid>{79dede65-da1b-4c14-8e61-f8d0017ed158}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Widget presets can also be used through some reserved channels as the widgets here:</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>10</padding>
  <locked>false</locked>
  <color>#3a0f0f</color>
  <bgcolor mode="background">#bababa</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>_PresetIndex</objectName>
  <x>60</x>
  <y>525</y>
  <width>47</width>
  <height>30</height>
  <uuid>{b00b7ada-e33c-40f3-985c-02844e9bb94f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#0f0f0f</color>
  <bgcolor mode="background">#f0f0f0</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>0</minimum>
  <maximum>3</maximum>
  <showArrows>true</showArrows>
  <value>0</value>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_PresetName</objectName>
  <x>119.04</x>
  <y>525.32</y>
  <width>83</width>
  <height>30</height>
  <uuid>{63ef1797-ed71-4fea-b7f3-0faf78a0e28a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Default</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>10</padding>
  <color>#ffffff</color>
  <bgcolor mode="background">#6c7880</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_PresetManager</objectName>
  <x>380</x>
  <y>379</y>
  <width>124</width>
  <height>43</height>
  <uuid>{33eca69c-0871-4dad-9133-d8e029a3bd28}</uuid>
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
  <text>Preset Manager</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>15</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#e6f2fe</color>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>_PresetIndex</objectName>
  <x>60</x>
  <y>565</y>
  <width>143</width>
  <height>36</height>
  <uuid>{46e9a066-8f9e-478a-b5ed-ebb7d881eafb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Default</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Low</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Mid</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Max</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Default" id="0" sortOrder="0" recalled="2026-12-23T10:44:32Z" >
<value id="{bda239fc-c898-4189-b11b-7da70632f971}" mode="1" >0.00000000</value>
<value id="{088e0989-51c6-459f-9367-5de9207fb81f}" mode="1" >0.00000000</value>
<value id="{7f11964b-c55f-4334-a22b-d12eb00d2c20}" mode="1" >0.00000000</value>
<value id="{f02f7cbd-9ce5-4cd4-8ce2-9a40b978e778}" mode="4" >Type here</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="1" >0.00000000</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="4" >Display</value>
<value id="{b00b7ada-e33c-40f3-985c-02844e9bb94f}" mode="1" >1.00000000</value>
<value id="{63ef1797-ed71-4fea-b7f3-0faf78a0e28a}" mode="1" >0.00000000</value>
<value id="{63ef1797-ed71-4fea-b7f3-0faf78a0e28a}" mode="4" >Default</value>
<value id="{33eca69c-0871-4dad-9133-d8e029a3bd28}" mode="4" >0</value>
<value id="{46e9a066-8f9e-478a-b5ed-ebb7d881eafb}" mode="1" >0.00000000</value>
</preset>
<preset name="Low" id="1" sortOrder="1" recalled="2026-12-23T10:44:32Z" >
<value id="{bda239fc-c898-4189-b11b-7da70632f971}" mode="1" >300.00000000</value>
<value id="{088e0989-51c6-459f-9367-5de9207fb81f}" mode="1" >220.00000000</value>
<value id="{7f11964b-c55f-4334-a22b-d12eb00d2c20}" mode="1" >0.02100000</value>
<value id="{f02f7cbd-9ce5-4cd4-8ce2-9a40b978e778}" mode="4" >low</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="1" >300.00000000</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="4" >300.000</value>
</preset>
<preset name="Mid" id="2" sortOrder="2" recalled="2026-12-23T10:44:32Z" >
<value id="{bda239fc-c898-4189-b11b-7da70632f971}" mode="1" >550.00000000</value>
<value id="{088e0989-51c6-459f-9367-5de9207fb81f}" mode="1" >480.00000000</value>
<value id="{7f11964b-c55f-4334-a22b-d12eb00d2c20}" mode="1" >2.00000000</value>
<value id="{f02f7cbd-9ce5-4cd4-8ce2-9a40b978e778}" mode="4" >mid</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="1" >550.00000000</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="4" >550.000</value>
</preset>
<preset name="Max" id="3" sortOrder="3" recalled="2026-12-23T10:44:32Z" >
<value id="{bda239fc-c898-4189-b11b-7da70632f971}" mode="1" >1000.00000000</value>
<value id="{088e0989-51c6-459f-9367-5de9207fb81f}" mode="1" >1000.00000000</value>
<value id="{7f11964b-c55f-4334-a22b-d12eb00d2c20}" mode="1" >100.00000000</value>
<value id="{f02f7cbd-9ce5-4cd4-8ce2-9a40b978e778}" mode="4" >MAX</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="1" >1000.00000000</value>
<value id="{63f00456-87b4-4cb8-bac0-418dda9f54f3}" mode="4" >1000.000</value>
</preset>
</bsbPresets>
