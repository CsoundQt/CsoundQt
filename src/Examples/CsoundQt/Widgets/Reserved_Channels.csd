<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 64
nchnls = 2
0dbfs = 1

instr 1  ; random frequencies
  kcount = init(0)
  kfreq  = randomh(80, 1000, 4)
  aout   = oscil(0.2, kfreq, 1)
  out(aout, aout)

  ktrig = metro(1, 0.99999)
  Stime = sprintfk("%i", kcount)
  chnset(Stime, "counter")
  if ktrig = 1 then
    kcount = kcount + 1
  endif
endin

</CsInstruments>
<CsScore>
f 1 0 1024 10 1
i 1 0 3600  ;turn on instr 1 for 3600 seconds
</CsScore>
</CsoundSynthesizer>
















<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>692</x>
 <y>38</y>
 <width>451</width>
 <height>719</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#618867</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>11</y>
  <width>418</width>
  <height>122</height>
  <uuid>{fc076c62-215e-488d-bcf5-138b70a1746f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Some channel names are reserved for special operations inside **CsoundQt**. These channel names **send information to CsoundQt instead of to csound** allowing to control CsoundQt from the Widget Panel.  
\
**NOTE**: Buttons must be of `value` type for this to work</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>10</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#1e4d09</color>
  <bgcolor mode="background">#f4f8c8</bgcolor>
  <bordercolor>#74a37b</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>5</x>
  <y>345</y>
  <width>420</width>
  <height>234</height>
  <uuid>{399dce6a-681a-4961-8ae8-7b8fb6d03fdf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>File browsing</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>6</padding>
  <locked>false</locked>
  <color>#4d4d4d</color>
  <bgcolor mode="background">#74a37b</bgcolor>
  <bordercolor>#212121</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse1</objectName>
  <x>325</x>
  <y>355</y>
  <width>80</width>
  <height>25</height>
  <uuid>{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}</uuid>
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
  <text>Browse A</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>203</x>
  <y>356</y>
  <width>118</width>
  <height>28</height>
  <uuid>{4f643090-f06a-4ea7-8f4d-771e6a7b3a36}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Browse1** channel </label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse2</objectName>
  <x>325</x>
  <y>389</y>
  <width>80</width>
  <height>25</height>
  <uuid>{43808bcd-4a67-4a87-89e1-3001c45a33c3}</uuid>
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
  <text>Browse B</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>203</x>
  <y>389</y>
  <width>118</width>
  <height>28</height>
  <uuid>{09e70074-0e92-426b-ba43-bbf301d6ae94}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Browse2** channel </label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse1</objectName>
  <x>20</x>
  <y>420</y>
  <width>387</width>
  <height>25</height>
  <uuid>{42da76ac-45e4-4f72-98be-6362be9ea398}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#e6ddd5</bgcolor>
  <background>nobackground</background>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse2</objectName>
  <x>20</x>
  <y>475</y>
  <width>387</width>
  <height>25</height>
  <uuid>{04667b55-26f5-4e76-9849-7fdbf28a49dd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#e6ddd5</bgcolor>
  <background>nobackground</background>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>392</y>
  <width>118</width>
  <height>24</height>
  <uuid>{c251528e-0c77-480c-a88f-dcf672ab3bb8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>File A:</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>449</y>
  <width>118</width>
  <height>24</height>
  <uuid>{b63de630-9bb9-4897-b5e6-153e703aea6e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>File B:</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>140</y>
  <width>418</width>
  <height>200</height>
  <uuid>{474ddc50-8726-482c-a758-b314f7a5acde}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Transport</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>6</padding>
  <locked>true</locked>
  <color>#4d4d4d</color>
  <bgcolor mode="background">#74a37b</bgcolor>
  <bordercolor>#212121</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Play</objectName>
  <x>335</x>
  <y>160</y>
  <width>78</width>
  <height>26</height>
  <uuid>{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>1</stringvalue>
  <text>Play</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Stop</objectName>
  <x>335</x>
  <y>225</y>
  <width>80</width>
  <height>26</height>
  <uuid>{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>1</stringvalue>
  <text>Stop</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>224</x>
  <y>160</y>
  <width>102</width>
  <height>28</height>
  <uuid>{e8e89a83-2bb8-4a66-a4f9-2b21a9229b54}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Play** channel</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>224</x>
  <y>224</y>
  <width>101</width>
  <height>28</height>
  <uuid>{c2b21ba5-15a9-4a20-a2eb-415285fdac1f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Stop** channel</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Render</objectName>
  <x>335</x>
  <y>270</y>
  <width>80</width>
  <height>25</height>
  <uuid>{24796cb7-0ffe-49bf-8f77-277e8ea029d2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>1</stringvalue>
  <text>Render</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>200</x>
  <y>259</y>
  <width>126</width>
  <height>77</height>
  <uuid>{8fe255b4-f448-4fa1-babb-902a789dcd1f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Render** channel

---------------------

Run offline
(non-realtime)</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>counter</objectName>
  <x>21</x>
  <y>193</y>
  <width>161</width>
  <height>115</height>
  <uuid>{0c8d4057-e2b8-4655-ae97-4d8f55af0aec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>7</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>JetBrains Mono</font>
  <fontsize>64</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#444444</color>
  <bgcolor mode="background">#a6e8ab</bgcolor>
  <bordercolor>#474747</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>10</borderradius>
  <borderwidth>5</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>43</x>
  <y>167</y>
  <width>115</width>
  <height>23</height>
  <uuid>{8fb95296-1497-43e8-b493-9bfd10bd1972}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Playback counter</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Pause</objectName>
  <x>335</x>
  <y>191</y>
  <width>78</width>
  <height>26</height>
  <uuid>{e4765922-06cc-4238-8ee7-c748f3ebfcec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>1</stringvalue>
  <text>Pause</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>224</x>
  <y>191</y>
  <width>101</width>
  <height>28</height>
  <uuid>{1396d5e8-585a-46c9-bd76-b12d218261bf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_Pause** channel
</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_MBrowse</objectName>
  <x>282</x>
  <y>513</y>
  <width>124</width>
  <height>25</height>
  <uuid>{77158a8c-3e82-49c6-93b4-0b6609df4451}</uuid>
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
  <text>Browse Multiple</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#6f6f6f</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>156</x>
  <y>511</y>
  <width>123</width>
  <height>28</height>
  <uuid>{91b7ceb5-d03d-460b-ac07-dc07d712410b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**_MBrowse** channel </label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_MBrowse</objectName>
  <x>20</x>
  <y>542</y>
  <width>387</width>
  <height>25</height>
  <uuid>{b8e0ccf4-85f9-4796-9daf-ed969397268f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#e6ddd5</bgcolor>
  <background>nobackground</background>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>5</x>
  <y>586</y>
  <width>895</width>
  <height>184</height>
  <uuid>{b2673d42-3f27-4ff2-87c6-2aad0e0cb943}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Presets</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>6</padding>
  <locked>true</locked>
  <color>#4d4d4d</color>
  <bgcolor mode="background">#74a37b</bgcolor>
  <bordercolor>#212121</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>665</y>
  <width>155</width>
  <height>28</height>
  <uuid>{7801bc93-343b-4de3-82cd-3ae912a1855d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_PresetIndex</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>620</y>
  <width>155</width>
  <height>28</height>
  <uuid>{04543569-031c-4aba-bff8-10a0fe3cebbd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>_PresetName</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <bold>true</bold>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>_PresetIndex</objectName>
  <x>165</x>
  <y>705</y>
  <width>70</width>
  <height>30</height>
  <uuid>{68a4de7a-92b1-4778-b644-a9f9e516abe4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>0</minimum>
  <maximum>5</maximum>
  <showArrows>true</showArrows>
  <value>0</value>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>_PresetIndex</objectName>
  <x>165</x>
  <y>665</y>
  <width>110</width>
  <height>30</height>
  <uuid>{45dfd95c-441a-4feb-9f87-4bb41c90e896}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Clear</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Preset 1</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Preset 2</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Preset 3</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>foo</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>bar</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.33</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_PresetName</objectName>
  <x>164</x>
  <y>620</y>
  <width>110</width>
  <height>30</height>
  <uuid>{95339516-1766-4c98-b283-af952eb58970}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Clear</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>2</padding>
  <color>#e9f0ff</color>
  <bgcolor mode="background">#5f7aa2</bgcolor>
  <bordercolor>#567093</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_PresetManager</objectName>
  <x>295</x>
  <y>620</y>
  <width>192</width>
  <height>67</height>
  <uuid>{e080e4e0-2c5c-439e-8388-4863ea167cc4}</uuid>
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
  <text>Open Preset Manager</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#b4c32e</color>
  <pressedColor>#79831f</pressedColor>
  <borderColor>#929e25</borderColor>
  <textColor>#ffffff</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>7</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>430</x>
  <y>9</y>
  <width>469</width>
  <height>331</height>
  <uuid>{a8cc453e-978d-47a4-9f9a-8bd4638607f9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>| Channel | Syntax | Description |
| --------|--------|-------------|
| **_Locate** | `outvalue "_Locate", Sfile` | Locates the given filename in an external file browse |
| **_PresetManager** | Button channel `_PresetManager` | Opens the Widget Preset Manager |
</label>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#50314433</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>431</x>
  <y>345</y>
  <width>420</width>
  <height>234</height>
  <uuid>{90f22bf1-87da-4b6d-8054-534fa2491b16}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Widgets</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>6</padding>
  <locked>true</locked>
  <color>#4d4d4d</color>
  <bgcolor mode="background">#74a37b</bgcolor>
  <bordercolor>#212121</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>knob1</objectName>
  <x>450</x>
  <y>380</y>
  <width>80</width>
  <height>80</height>
  <uuid>{3a600c0f-2808-493e-a1cc-9a15ae7b1303}</uuid>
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
  <value>0.60000002</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#b2e681</color>
  <textcolor>#b2e681</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#f57c00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>checkbox34</objectName>
  <x>548</x>
  <y>410</y>
  <width>20</width>
  <height>20</height>
  <uuid>{4427b388-fe78-4362-8eea-36d041e748fc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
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
 <bsbObject type="BSBVSlider" version="2">
  <objectName>slider1</objectName>
  <x>577</x>
  <y>370</y>
  <width>20</width>
  <height>100</height>
  <uuid>{9a5e3cf7-84d4-414e-9f8b-5d9fe3310455}</uuid>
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
  <value>0.38000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#364627</bgcolor>
  <foreground>#a4d144</foreground>
  <fillcolor>#85ab60</fillcolor>
  <bordercolor>#364627</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>0</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>button36</objectName>
  <x>622</x>
  <y>405</y>
  <width>100</width>
  <height>30</height>
  <uuid>{b949a9db-9fdc-49a0-8c78-a53f4dcb3e80}</uuid>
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
  <text>Button1</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.33</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Clear" id="0" sortOrder="0" recalled="2026-12-22T17:17:33Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" ></value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" ></value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >1</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >1</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >1</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >1</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" ></value>
</preset>
<preset name="Preset 1" id="1" sortOrder="1" recalled="2026-12-22T17:17:33Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" >File A From Preset 1</value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" >File B From Preset 1</value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >1</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >1</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >1</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >1</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" >Files From Preset 1</value>
</preset>
<preset name="Preset 2" id="2" sortOrder="2" recalled="2026-12-22T17:17:32Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" >File A From Preset 2</value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" >File B From Preset 2</value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >1</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >1</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >1</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >1</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" >Files From Preset 2</value>
</preset>
<preset name="Preset 3" id="99" sortOrder="3" recalled="2026-12-22T17:17:32Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" >File A From Preset 99</value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" >File B From Preset 99-Called &quot;Last Preset&quot;</value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >1</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >1</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >1</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >1</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" >Files From Preset 9</value>
</preset>
<preset name="foo" id="100" sortOrder="4" created="2026-12-22T17:07:14Z" recalled="2026-12-22T17:17:32Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" ></value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" ></value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >0</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >0</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >0</value>
<value id="{0c8d4057-e2b8-4655-ae97-4d8f55af0aec}" mode="1" >7.00000000</value>
<value id="{0c8d4057-e2b8-4655-ae97-4d8f55af0aec}" mode="4" >7</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >0</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" ></value>
<value id="{e080e4e0-2c5c-439e-8388-4863ea167cc4}" mode="4" >0</value>
<value id="{3a600c0f-2808-493e-a1cc-9a15ae7b1303}" mode="1" >0.60000002</value>
<value id="{4427b388-fe78-4362-8eea-36d041e748fc}" mode="1" >0.00000000</value>
<value id="{9a5e3cf7-84d4-414e-9f8b-5d9fe3310455}" mode="1" >0.38000000</value>
<value id="{b949a9db-9fdc-49a0-8c78-a53f4dcb3e80}" mode="1" >0.00000000</value>
<value id="{b949a9db-9fdc-49a0-8c78-a53f4dcb3e80}" mode="4" >0</value>
</preset>
<preset name="bar" id="101" sortOrder="5" created="2026-12-22T17:08:13Z" recalled="2026-12-22T17:17:31Z" >
<value id="{1b05c8d3-36bc-4176-8ff6-d61831b81cf7}" mode="4" ></value>
<value id="{43808bcd-4a67-4a87-89e1-3001c45a33c3}" mode="4" ></value>
<value id="{42da76ac-45e4-4f72-98be-6362be9ea398}" mode="4" >File A From Preset 99</value>
<value id="{04667b55-26f5-4e76-9849-7fdbf28a49dd}" mode="4" >File B From Preset 99-Called &quot;Last Preset&quot;</value>
<value id="{f29385c0-ccc3-42a0-a0a0-ec9f708e63a4}" mode="4" >0</value>
<value id="{32f3dc8e-90b5-4f9e-8022-7bae21b5ea44}" mode="4" >0</value>
<value id="{24796cb7-0ffe-49bf-8f77-277e8ea029d2}" mode="4" >0</value>
<value id="{0c8d4057-e2b8-4655-ae97-4d8f55af0aec}" mode="1" >7.00000000</value>
<value id="{0c8d4057-e2b8-4655-ae97-4d8f55af0aec}" mode="4" >7</value>
<value id="{e4765922-06cc-4238-8ee7-c748f3ebfcec}" mode="4" >0</value>
<value id="{77158a8c-3e82-49c6-93b4-0b6609df4451}" mode="4" ></value>
<value id="{b8e0ccf4-85f9-4796-9daf-ed969397268f}" mode="4" >Files From Preset 9</value>
<value id="{e080e4e0-2c5c-439e-8388-4863ea167cc4}" mode="4" >0</value>
<value id="{3a600c0f-2808-493e-a1cc-9a15ae7b1303}" mode="1" >0.08750000</value>
<value id="{4427b388-fe78-4362-8eea-36d041e748fc}" mode="1" >1.00000000</value>
<value id="{9a5e3cf7-84d4-414e-9f8b-5d9fe3310455}" mode="1" >0.75999999</value>
<value id="{b949a9db-9fdc-49a0-8c78-a53f4dcb3e80}" mode="1" >1.00000000</value>
<value id="{b949a9db-9fdc-49a0-8c78-a53f4dcb3e80}" mode="4" >1</value>
</preset>
</bsbPresets>
