<CsoundSynthesizer>
<CsInstruments>

instr 1
  pitch:k = chnget("pitch")
  sig1:a = oscili(interp(lag(chnget:k("amp1"), 0.1)), mtof(pitch))
  sig2:a = oscili(interp(lag(chnget:k("amp2"), 0.1)), mtof(pitch+0.2))
  sig3:a = oscili(interp(lag(chnget:k("amp3"), 0.1)), mtof(pitch+0.5))
  out(pan2:a[](sig1, 0.25))
  out(pan2:a[](sig2, 0.5))
  out(pan2:a[](sig3, 0.75))
endin

schedule(1, 0, -1)


</CsInstruments>
</CsoundSynthesizer>








































<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>608</x>
 <y>211</y>
 <width>660</width>
 <height>470</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eff0f1</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBTabContainer" version="2">
  <objectName/>
  <x>8</x>
  <y>81</y>
  <width>621</width>
  <height>434</height>
  <uuid>{67eac2d2-9524-4293-9316-e525efc47c42}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <tabs>
   <tab>Tab 1</tab>
   <tab>Tab 2</tab>
   <tab>Info</tab>
  </tabs>
  <assign tab="0" uuid="{fdf1ba57-6c9c-4e39-b63d-dc20098b05d3}"/>
  <assign tab="0" uuid="{cb727911-a2c3-4998-9e4f-c2dc5536baea}"/>
  <assign tab="0" uuid="{9158627b-5d2f-466b-a4d0-136f649758c9}"/>
  <assign tab="1" uuid="{f3dd77e6-8f12-4f01-8261-28ef80133f66}"/>
  <assign tab="2" uuid="{723fd25d-21ca-4260-9055-bb7925204b67}"/>
  <assign tab="1" uuid="{bea14a94-675b-4b32-a039-4a5460bad36d}"/>
  <assign tab="0" uuid="{8ee695c2-d302-4902-ac52-dc5878597f35}"/>
  <assign tab="0" uuid="{52300a96-005d-4b2e-af09-8e5360fce2be}"/>
  <assign tab="1" uuid="{ad5d6326-648a-4330-98c1-01c2951381e1}"/>
  <assign tab="0" uuid="{33a6a2c2-5237-4552-afab-01635a5717ab}"/>
  <assign tab="0" uuid="{e51d2063-65a4-4208-bb57-201b5bc07951}"/>
  <assign tab="0" uuid="{beeb3173-732c-45f5-9edc-3cb81044f02c}"/>
  <assign tab="1" uuid="{2597726f-0ca8-48a5-bda3-d04968abfc12}"/>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <tabHPadding>6</tabHPadding>
  <tabVPadding>8</tabVPadding>
  <tabSelectedBold>true</tabSelectedBold>
  <tabUnselectedBold>false</tabUnselectedBold>
  <tabStyle>join</tabStyle>
  <tabBorderWidth>2</tabBorderWidth>
  <borderWidth>2</borderWidth>
  <color>#fff7f3</color>
  <tabUnselectedBackground>#d3d3d3</tabUnselectedBackground>
  <tabSelectedBackground>#fff7f3</tabSelectedBackground>
  <tabUnselectedTextColor>#686969</tabUnselectedTextColor>
  <tabSelectedTextColor>#202020</tabSelectedTextColor>
  <borderColor>#adbdc2</borderColor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>9</y>
  <width>320</width>
  <height>45</height>
  <uuid>{c5f4063e-4a46-4f9d-96db-839bea9a983f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>TabContainer Widget</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#bfccea</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>pitch</objectName>
  <x>34</x>
  <y>148</y>
  <width>80</width>
  <height>80</height>
  <uuid>{fdf1ba57-6c9c-4e39-b63d-dc20098b05d3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>48.00000000</minimum>
  <maximum>72.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>53.40000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#a85400</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#a85400</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>amp1</objectName>
  <x>124</x>
  <y>148</y>
  <width>80</width>
  <height>80</height>
  <uuid>{52300a96-005d-4b2e-af09-8e5360fce2be}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>0.39062500</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#a85400</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#a85400</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>amp2</objectName>
  <x>214</x>
  <y>148</y>
  <width>80</width>
  <height>80</height>
  <uuid>{9158627b-5d2f-466b-a4d0-136f649758c9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>0.56250000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#a85400</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#a85400</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>amp3</objectName>
  <x>304</x>
  <y>148</y>
  <width>80</width>
  <height>80</height>
  <uuid>{33a6a2c2-5237-4552-afab-01635a5717ab}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.87500000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#a85400</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#a85400</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>menu1</objectName>
  <x>25</x>
  <y>140</y>
  <width>80</width>
  <height>30</height>
  <uuid>{2597726f-0ca8-48a5-bda3-d04968abfc12}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>item1</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>item2</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>item3</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13.3333</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>menu2</objectName>
  <x>115</x>
  <y>140</y>
  <width>80</width>
  <height>30</height>
  <uuid>{f3dd77e6-8f12-4f01-8261-28ef80133f66}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>item1</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>item2</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>item3</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13.3333</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>25</x>
  <y>136</y>
  <width>577</width>
  <height>360</height>
  <uuid>{723fd25d-21ca-4260-9055-bb7925204b67}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Tab Container


This is a simple tab widget which can be used to multiplex space in the widget's panel/window. 

1. Any widget placed on top of a tab becomes a member of that tab and is hidden away when a different tab is selected. 
2. Moving the tab container moves the widgets inside
3. A widget is removed from the container by simply dragging it away 
4. Take care when resizing a tab container: if a widget "falls" out of the container, it is not longer included. If a widget "falls in" the container, it is hidden away after a tab switch

-------------------

The tab can be set via chnset using the widget's channel, so `chnset(1, "tabcontainer")` will select the second tab (index 1).</label>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <color>#202020</color>
  <bgcolor mode="background">#dcdbff</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>12</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>22</x>
  <y>193</y>
  <width>581</width>
  <height>98</height>
  <uuid>{bea14a94-675b-4b32-a039-4a5460bad36d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>1.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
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
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>22</x>
  <y>301</y>
  <width>581</width>
  <height>98</height>
  <uuid>{ad5d6326-648a-4330-98c1-01c2951381e1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>2.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>34</x>
  <y>227</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8ee695c2-d302-4902-ac52-dc5878597f35}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>124</x>
  <y>227</y>
  <width>80</width>
  <height>25</height>
  <uuid>{cb727911-a2c3-4998-9e4f-c2dc5536baea}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amp 1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>214</x>
  <y>226</y>
  <width>80</width>
  <height>25</height>
  <uuid>{beeb3173-732c-45f5-9edc-3cb81044f02c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amp 2</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>304</x>
  <y>226</y>
  <width>80</width>
  <height>25</height>
  <uuid>{e51d2063-65a4-4208-bb57-201b5bc07951}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amp 3</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
