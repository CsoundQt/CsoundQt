/* Getting started 1.7 - Realtime instrument control

Two sliders send amplitude and frequency to a running instrument. lag()
smooths the values to avoid jumps. Press Run and move the sliders.
*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  freq:k = chnget("freq")
  amp:k = chnget("amp")
  ; lag smooths control values 
  freq = lag(freq, 0.1)
  ; a function can be placed inside of another function
  sig:a = poscil3(lag(amp, 0.1), freq)
  out(sig, sig)
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>500</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#20282e</foreground>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>11</x>
  <y>12</y>
  <width>600</width>
  <height>200</height>
  <uuid>{facf658d-f92b-408a-815a-681e356dfb41}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Widgets controlling a live instrument</description>
  <label># Realtime control

Press **Run**, then move the two sliders.

```csound
kFreq = chnget("freq")
kAmp = chnget("amp")
kFreq = port(kFreq, 0.02)
```

`chnget()` reads values sent by the widgets; `port()` smooths them.</label>
  <font>JetBrains Mono</font>
  <fontsize>11</fontsize>
  <padding>10</padding>
  <color>#20282e</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <bordercolor>#b8c6d1</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>freq</objectName>
  <x>11</x>
  <y>261</y>
  <width>600</width>
  <height>25</height>
  <uuid>{91ad71fc-9a96-4ef2-9128-f4ede7d9ff0a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Sine frequency in Hz</description>
  <minimum>200.00000000</minimum>
  <maximum>1000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>604.00000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#dce6ed</bgcolor>
  <foreground>#648aa3</foreground>
  <fillcolor>#7aa7c7</fillcolor>
  <bordercolor>#7aa7c7</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <thumbWidth>2</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcc2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>11</x>
  <y>231</y>
  <width>600</width>
  <height>26</height>
  <uuid>{27fce7f3-758d-4d6d-bbbe-d1db9c12535e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency: 200 - 1000 Hz</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#20282e</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>amp</objectName>
  <x>11</x>
  <y>346</y>
  <width>600</width>
  <height>25</height>
  <uuid>{6c4a1c65-d3ed-431c-8ef6-8739e1a68601}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Sine frequency in Hz</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>0.37210000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#dce6ed</bgcolor>
  <foreground>#648aa3</foreground>
  <fillcolor>#7aa7c7</fillcolor>
  <bordercolor>#7aa7c7</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <thumbWidth>2</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcc2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>11</x>
  <y>316</y>
  <width>600</width>
  <height>26</height>
  <uuid>{a0e562b0-b075-4ce5-be8c-ecc1e98302fa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amplitude: 0 - 1</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#20282e</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>11</x>
  <y>411</y>
  <width>600</width>
  <height>150</height>
  <uuid>{ad2c1ec1-0e37-4db9-aa25-d44f084e4d9d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Output waveform, including overlapping notes</description>
  <objectName2/>
  <value>-255.00000000</value>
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
  <foreground>#a3ff65</foreground>
  <gridcolor>#7caf4f</gridcolor>
  <showoverlay>false</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freq</objectName>
  <x>281</x>
  <y>261</y>
  <width>60</width>
  <height>25</height>
  <uuid>{037148ad-cf90-4694-b5ac-08deb307a0fb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>604.000</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>amp</objectName>
  <x>279</x>
  <y>346</y>
  <width>60</width>
  <height>25</height>
  <uuid>{27499911-bc34-4daf-8b79-e4e1c7876bc3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.372</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
