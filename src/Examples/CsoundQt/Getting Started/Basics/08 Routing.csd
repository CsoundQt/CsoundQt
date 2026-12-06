/* Getting started 1.8 - Signal routing

Four variants of a sawtooth tone: plain, filtered, pitch-modulated and
filter-modulated. The common frequency is a global variable, so changing one
line updates every instrument.
*/

<CsoundSynthesizer>
<CsInstruments>

; A global variable
sawfreq@global:i = 150

instr 1
  ; Sawtooth directly to the output.
  saw:a = vco2(0.2, sawfreq)
  out(saw, saw)
endin

instr 2
  ; Sawtooth through a resonant low-pass filter.
  saw:a = vco2(0.2, sawfreq)
  filtered:a = lowpass2(saw, 200, 5)
  out(filtered, filtered)
endin

instr 3
  ; A slow LFO modulates the oscillator pitch.
  lfo:k = oscili(50, 3)
  saw:a = vco2(0.2, sawfreq + lfo)
  filtered:a = lowpass2(saw, 200, 5)
  out(filtered, filtered)
endin

instr 4
  ; The same LFO now modulates the filter cutoff.
  lfo:k = oscili(50, 3)
  saw:a = vco2(0.2, sawfreq)
  filtered:a = lowpass2(saw, 200 + lfo, 5)
  out(filtered, filtered)
endin

</CsInstruments>
<CsScore>
i 1 0 2
i 2 3 2
i 3 6 2
i 4 9 2
</CsScore>
</CsoundSynthesizer>



<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>460</height>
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
  <uuid>{5cdef427-7239-44c2-88c5-f635847c1383}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Four ways of routing oscillators and filters</description>
  <label># Signal routing

| Instrument | Signal path |
|------------|-------------|
| 1 | Saw → Output |
| 2 | Saw → Low-pass → Output |
| 3 | LFO → Saw pitch → Low-pass → Output |
| 4 | Saw → LFO-controlled low-pass → Output |

The four instruments play one after another. Watch the scope: the
waveform changes character in each section.</label>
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
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>10</x>
  <y>263</y>
  <width>600</width>
  <height>200</height>
  <uuid>{b621a623-9ba0-468c-a675-f0c33a7a7e8d}</uuid>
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
