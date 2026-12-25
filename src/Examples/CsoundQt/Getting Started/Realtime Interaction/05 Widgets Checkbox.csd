/* Getting Started .. Realtime Interaction: Widgets-Checkbox

The controller window is a two dimensional fader, so it sends values 
on two different channels.

Checkboxes work similar to buttons, but keep their last state. 
They work very well, to turn on/off parts of an instrument. 
The checkbox condition can be verified while the instrument runs. 
This is made with the "if .. then .. endif" construct.

To find out more about the possibilities and usage of widgets, 
have a look into the widgets reference. (Examples->Widgets) 
*/

<CsoundSynthesizer>
<CsInstruments>


instr 1
  ; read checkboxes
  read:k  = chnget:k("read")
  sound:k = chnget:k("sound")
  dance:k = chnget:k("dance")
  point_x:k = chnget:k("point_x")
  point_y:k = chnget:k("point_y")
    
  if read == 1 && metro(10) == 1 then
    ; Read Point values
    printsk("(x: %f, y: %f)\n", point_x, point_y)
  endif

  if sound == 1 then
    ; Sound Point
    amp:a = interp(lag:k(point_y, 0.1))
    sig:a = oscili:a(1, lag(point_x, 0.1) * 1000) * amp
    out(sig)
  endif

  if dance == 1 then
    ; Dance Point
    new_x:k = randomh(0, 1, 15)  ; change here for the
    new_y:k = randomh(0, 1, 15)  ; speed of the changes
    chnset(lag(new_x, 1), "point_x")
    chnset(lag(new_y, 1), "point_y")
  endif
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026





<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>637</width>
 <height>568</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#f7f2e8</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBController" version="2">
  <objectName>point_y</objectName>
  <x>26</x>
  <y>227</y>
  <width>450</width>
  <height>250</height>
  <uuid>{7b88d65c-1539-4552-8c37-0c566fb3c631}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>point_x</objectName2>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.35230035</xValue>
  <yValue>0.43120313</yValue>
  <type>point</type>
  <pointsize>7</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#00ff00</borderColor>
  <borderWidth>0</borderWidth>
  <color>#00ea00</color>
  <bgcolor>#383838</bgcolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>28</x>
  <y>27</y>
  <width>134</width>
  <height>30</height>
  <uuid>{5d76e7c2-5c54-4aa6-b637-344e10818acd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>1. Run Csound</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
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
  <x>25</x>
  <y>157</y>
  <width>135</width>
  <height>73</height>
  <uuid>{a61ce639-4796-4143-9d31-67e36f6ce9d5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Print the position</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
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
  <x>356</x>
  <y>156</y>
  <width>120</width>
  <height>70</height>
  <uuid>{85a10aea-c364-4c4e-a872-505d4d0c0776}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Send random position data to the point.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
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
  <x>177</x>
  <y>157</y>
  <width>161</width>
  <height>64</height>
  <uuid>{224f540f-525e-43d3-98b1-f5367dd76d89}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Use point position data to control an oscils amplitude and frequency.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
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
  <x>28</x>
  <y>84</y>
  <width>401</width>
  <height>39</height>
  <uuid>{5e3f1106-b2bd-4a74-98a1-2023743bda81}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>2. Press one of these three buttons and move the point.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Play</objectName>
  <x>175</x>
  <y>20</y>
  <width>100</width>
  <height>50</height>
  <uuid>{b8851d94-4074-488b-95f4-9cfb9d01a4aa}</uuid>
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
  <text>Start</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>15</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#bce30c</color>
  <pressedColor>#00aa00</pressedColor>
  <borderColor>#00a100</borderColor>
  <textColor>#2d2d2d</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>read</objectName>
  <x>30</x>
  <y>131</y>
  <width>20</width>
  <height>20</height>
  <uuid>{15e01f48-48f0-4107-8a0d-ca8e9a9c2b5f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <selected>true</selected>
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
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>sound</objectName>
  <x>182</x>
  <y>131</y>
  <width>20</width>
  <height>20</height>
  <uuid>{cfba4b21-f2fd-4235-bd00-2d1078632488}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <selected>true</selected>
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
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>dance</objectName>
  <x>359</x>
  <y>131</y>
  <width>20</width>
  <height>20</height>
  <uuid>{281f87bc-d138-4dbf-b70e-fc8ca1ed78ab}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <selected>true</selected>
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
 <bsbObject type="BSBButton" version="2">
  <objectName>_Stop</objectName>
  <x>281</x>
  <y>20</y>
  <width>100</width>
  <height>50</height>
  <uuid>{1c1d134d-8d23-4f33-8eed-8205e3cabcda}</uuid>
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
  <text>Stop</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>15</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#bce30c</color>
  <pressedColor>#00aa00</pressedColor>
  <borderColor>#00a100</borderColor>
  <textColor>#2d2d2d</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
</bsbPanel>
