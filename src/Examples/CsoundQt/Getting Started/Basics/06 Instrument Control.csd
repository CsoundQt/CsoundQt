/* Getting started 1.6 - Instrument control from the score

Score events pass p-fields to an instrument. p1 is the instrument number,
p2 the start time and p3 the duration; p4 and p5 here set amplitude and
frequency. The panel displays those values while the notes play.
*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  amplitude:i  = p4
  frequency:i  = p5
  sine:a = poscil3(amplitude, frequency)
  chnset(amplitude, "amplitude")
  chnset(frequency, "pitch")
  out(sine, sine)
endin

</CsInstruments>
<CsScore>
; ins  start  dur  amp   freq
i 1    0      2    0.8   440
i 1    3      2    0.1   554.365
i 1    6      2    0.4   659.255
i 1    9      3    0.1   440
i 1    9.5    3.5  0.2   554.365
i 1    10     3    0.1   659.255
i 1    10.2   2.5  0.15  783.991
i 1    10.8   2    0.3   932.328
e
</CsScore>
</CsoundSynthesizer>


<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>470</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#20282e</foreground>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>600</width>
  <height>250</height>
  <uuid>{89e0ad15-b8be-445c-9f7c-9dbbe2063349}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Score p-fields</description>
  <label># Controlling an instrument from the score

A score line supplies **p-fields** to the instrument:

```csound
i 1  0  2  0.8  440
```

- `p1` instrument number, `p2` start, `p3` duration
- `p4` amplitude, `p5` frequency

Several notes can overlap: each instrument instance is independent.</label>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>amplitude</objectName>
  <x>10</x>
  <y>270</y>
  <width>190</width>
  <height>60</height>
  <uuid>{4c4d54e7-f7bc-4a3b-860b-efe54338699f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>p4: amplitude</description>
  <label>0.300</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <precision>3</precision>
  <format/>
  <padding>4</padding>
  <color>#ffffff</color>
  <bgcolor mode="background">#1a5f8b</bgcolor>
  <bordercolor>#1a5f8b</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>pitch</objectName>
  <x>215</x>
  <y>270</y>
  <width>190</width>
  <height>60</height>
  <uuid>{fbdb680d-8d4f-4e6c-bbf6-533ed864125f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>p5: pitch in Hz</description>
  <label>932.3</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <precision>1</precision>
  <format/>
  <padding>4</padding>
  <color>#ffffff</color>
  <bgcolor mode="background">#1a5f8b</bgcolor>
  <bordercolor>#1a5f8b</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>420</x>
  <y>278</y>
  <width>190</width>
  <height>50</height>
  <uuid>{387fd44e-adf3-4fa8-9b71-665119ee28b2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Two displays show the current p-fields.</label>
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
  <x>10</x>
  <y>350</y>
  <width>600</width>
  <height>175</height>
  <uuid>{b1e2bd0b-3031-455f-bcfd-c080dd371e84}</uuid>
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
</bsbPanel>
