<CsoundSynthesizer>
<CsInstruments>

/* Getting started 1.4 - Variables and rates

Csound variables are typed by a suffix at declaration
In earlier versions of csound, variables were typed by 
their first letter: i (init), k (control) and a
(audio). This is still supported for compatibility reasons,
*/

instr NewSyntax
  ; i-rate: calculated once, when the note starts.
  start:i = 100
  end:i   = 1000 
  
  ; k-rate: updated once per control block.
  freq:k = expon(start, 5, end)
  
  ; a-rate: one new value for every audio sample.
  signal:a  = oscili(0.2, freq)
  
  ; Update the user-interface
  chnset(freq, "freqsweep")
  
  ; Send audio to the outputs
  out(signal, signal)
  
endin

instr OldSyntax
  ; i-rate: calculated once, when the note starts.
  iStart = 100
  iEnd = 1000
  ; k-rate: updated once per control block.
  kFreq = expon(iStart, 5, iEnd)
  ; a-rate: one new value for every audio sample.
  aSignal = oscili(0.2, kFreq)
  chnset(kFreq, "freqsweep")
  out(aSignal, aSignal)
endin

instr ui
  info:k = chnget("info")
  if changed(info) == 1 then
    outvalue "doc/visible", info
  endif
endin

schedule(ui, 0, -1)

</CsInstruments>

<CsScore>
i "NewSyntax" 0 5
i "OldSyntax" 5 5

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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freqsweep</objectName>
  <x>14</x>
  <y>58</y>
  <width>200</width>
  <height>60</height>
  <uuid>{c278006b-314b-4f5a-bcf9-f1506e47abb6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>The k-rate frequency</description>
  <label>999.4</label>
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
  <x>229</x>
  <y>64</y>
  <width>380</width>
  <height>50</height>
  <uuid>{b91ad3c7-35ba-44e6-baa3-a8a34f033500}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>k-rate value, displayed while the note plays.</label>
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
  <x>14</x>
  <y>133</y>
  <width>600</width>
  <height>165</height>
  <uuid>{3c673e2a-c05d-448d-97e6-2bca6ef057a1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>The a-rate audio signal</description>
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
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>info</objectName>
  <x>14</x>
  <y>19</y>
  <width>60</width>
  <height>30</height>
  <uuid>{5339fa37-7514-4f52-81e8-7e79cb96c137}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Info   ⏷</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>13</x>
  <y>302</y>
  <width>483</width>
  <height>298</height>
  <uuid>{9058ad02-b399-456c-b983-5ba440e4b26c}</uuid>
  <widgetName>doc</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>The three Csound variable rates</description>
  <label># Variables and rates

| Prefix | Rate | Updated |
|--------|------|---------|
| `i` | initialisation | once per note |
| `k` | control | once per control block |
| `a` | audio | every sample |

Here `iStart`/`iEnd` set the sweep range, `kFreq` follows the exponential
curve, and `aSignal` is the audio generated from it.</label>
  <font>JetBrains Mono</font>
  <fontsize>11</fontsize>
  <padding>10</padding>
  <color>#20282e</color>
  <bgcolor mode="nobackground">#e6eeeeee</bgcolor>
  <bordercolor>#b8c6d1</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
