<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 128
nchnls = 2
0dbfs = 1


instr 1
  freq:k = chnget:k("freq")
  lvl:k = chnget:k("lvl")
  family:k = chnget:k("family")
  type:k = chnget:k("type")
  vco2type:k = chnget:k("vco2type")
  table:k = chnget:k("table")
  trig:k = changed(table, vco2type)
  if trig == 1 then
    reinit(contin)
  endif
  table2:i = init(0)
  table    = init(0)
contin:
  if family == 0 then
    table2 = i(table) + 1
    if type == 0 then
      aout = oscil(lvl, freq, table2)
    elseif type == 1 then
      aout = oscili(lvl, freq, table2)
    elseif type == 2 then
      aout = oscil3(lvl, freq, table2)
    endif
  elseif family == 1 then
    vcomode:i = (i(vco2type) == 0 ? 0 : 10)
    aout = vco2(lvl, freq, vcomode)
  endif
  rireturn()

  chnset aout, "spec"
  out(aout, aout)
endin


</CsInstruments>
<CsScore>
f 1 0 128 10 1
f 2 0 256 10 1
f 3 0 512 10 1
f 4 0 1024 10 1
f 5 0 2048 10 1
f 6 0 128 7 1 64 1 0 -1 64 -1
f 7 0 2048 7 1 1024 1 0 -1 1024 -1
f 8 0 128 7 1 128 -1
f 9 0 2048 7 1 2048 -1
i 1 0 3600
e
</CsScore>
</CsoundSynthesizer>


<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>168</x>
 <y>24</y>
 <width>632</width>
 <height>686</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#506765</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBKnob" version="2">
  <objectName>freq</objectName>
  <x>29</x>
  <y>17</y>
  <width>64</width>
  <height>64</height>
  <uuid>{f3f063d0-e763-4241-b7dc-e47faa49b683}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>40.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>829.10400000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f3ca37</color>
  <textcolor>#f5cc37</textcolor>
  <backgroundColor>#3a300d</backgroundColor>
  <usebackground>true</usebackground>
  <border>0</border>
  <padding>4</padding>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>family</objectName>
  <x>216</x>
  <y>41</y>
  <width>124</width>
  <height>28</height>
  <uuid>{c1439ada-3f5f-47da-96f7-767c03edf27d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>oscil</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>vco2</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.33</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#404c4a</bgcolor>
  <foreground>#def3f7</foreground>
  <bordercolor>#799c98</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>350</x>
  <y>15</y>
  <width>143</width>
  <height>108</height>
  <uuid>{8ed58262-e6e8-4614-bb91-6a5ea9d98b5c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Oscil family</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f7f7f7</color>
  <bgcolor mode="background">#688683</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>type</objectName>
  <x>360</x>
  <y>45</y>
  <width>124</width>
  <height>28</height>
  <uuid>{d128cdf9-d072-4160-bbb6-3b5b58766976}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>no interp</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>linear</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>cubic</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.33</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#404c4a</bgcolor>
  <foreground>#def3f7</foreground>
  <bordercolor>#799c98</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>table</objectName>
  <x>360</x>
  <y>85</y>
  <width>124</width>
  <height>28</height>
  <uuid>{928fc1c8-3a38-48e2-98bf-9f6abf40e7ee}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>sine 128 pts</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>sine 256 pts</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>sine 512 pts</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>sine 1024 pts</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>sine 2048 pts</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>square 128</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>square 2048</name>
    <value>6</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>saw 128</name>
    <value>7</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>saw 2048</name>
    <value>8</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>6</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.33</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#404c4a</bgcolor>
  <foreground>#def3f7</foreground>
  <bordercolor>#799c98</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>501</x>
  <y>15</y>
  <width>143</width>
  <height>108</height>
  <uuid>{0cf41946-251a-4a14-aa8f-962365c6dd8a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Vco2 family</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f7f7f7</color>
  <bgcolor mode="background">#688683</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>vco2type</objectName>
  <x>509</x>
  <y>45</y>
  <width>124</width>
  <height>28</height>
  <uuid>{977db827-71cc-4eb3-965b-aad120d8bd01}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>saw</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name> square</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.33</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#404c4a</bgcolor>
  <foreground>#def3f7</foreground>
  <bordercolor>#799c98</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>215</x>
  <y>15</y>
  <width>124</width>
  <height>25</height>
  <uuid>{9f0b962d-d6cc-4317-993b-9b53bc3ac47c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Oscillator family</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ececec</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>216</x>
  <y>71</y>
  <width>126</width>
  <height>49</height>
  <uuid>{b2f5280d-d686-41c1-bb84-f76d0a6dadc1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Oscil are table oscillators. Vco2 are bandlimited oscillators</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ececec</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>21</x>
  <y>522</y>
  <width>620</width>
  <height>150</height>
  <uuid>{01df1763-b781-4b18-8a57-a93494946f55}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>-255.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
  <zoomy>3.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>TriggerUp</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>false</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>85</y>
  <width>80</width>
  <height>25</height>
  <uuid>{61ffec35-7a1d-40ef-bb36-8d3bf776528b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Freq</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ececec</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>lvl</objectName>
  <x>122</x>
  <y>18</y>
  <width>64</width>
  <height>64</height>
  <uuid>{172a87cd-e693-49c8-aed0-7a436b62a38e}</uuid>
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
  <value>0.04300000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f3ca37</color>
  <textcolor>#f5cc37</textcolor>
  <backgroundColor>#3a300d</backgroundColor>
  <usebackground>true</usebackground>
  <border>0</border>
  <padding>4</padding>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>113</x>
  <y>85</y>
  <width>80</width>
  <height>25</height>
  <uuid>{02671c0f-49e6-4501-b58d-47d62f46e581}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Level</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ececec</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>20</x>
  <y>135</y>
  <width>620</width>
  <height>383</height>
  <uuid>{2fcb76d4-73bb-47c3-bfcb-b801619a38d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
</bsbPanel>
