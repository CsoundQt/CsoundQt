/* Getting started 1.3 - Opcodes

An opcode is a small building block with inputs and outputs
This example compares a linear and an exponential frequency sweep
and shows the result in a Display and a Scope.
*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  ; line() moves linearly from 100 to 1000 Hz over five seconds.
  freq:k = line(100, 5, 1000)
  sig:a = oscili(0.2, freq)
  chnset(freq, "freqsweep")
  out(sig, sig)
endin

instr 2
  ; expon() is more musical for frequencies: equal ratios per octave.
  ; aside: you will often find older code which uses the legacy typing
  ; rules, where the type of a variable is determined by the first
  ; character. k=control, a=audio
  kfreq = expon(100, 5, 1000)
  asig  = oscili(0.2, kfreq)
  chnset(kfreq, "freqsweep")
  out(asig, asig)
endin

</CsInstruments>
<CsScore>
i 1 0 5
i 2 5 5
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
  <height>240</height>
  <uuid>{301eeea5-1d83-41a7-b20b-9140cf6e27e3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Linear and exponential sweeps</description>
  <label># Opcodes

Modern Csound writes an opcode call as an assignment:

```csound
kfreq = line(100, 5, 1000)
asig = oscili(0.2, kfreq, 1)
out(asig, asig)
```

The first five seconds use `line()`, the next five use `expon()`.
Watch the frequency display and the waveform while both play.</label>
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
  <objectName>freqsweep</objectName>
  <x>10</x>
  <y>258</y>
  <width>140</width>
  <height>50</height>
  <uuid>{f99898b7-f1f1-46b5-b669-851b07b28aea}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Current frequency in Hz</description>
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
  <bordermode>false</bordermode>
  <borderradius>13</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>153</x>
  <y>260</y>
  <width>380</width>
  <height>45</height>
  <uuid>{8353e1aa-5d5d-4961-87b5-9b690f499933}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The Display shows the k-rate frequency value sent with chnset().</label>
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
  <y>333</y>
  <width>600</width>
  <height>185</height>
  <uuid>{d1152208-63e0-4cea-b9bd-d8d1bddcfc48}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>The current audio waveform</description>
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
  <gridcolor>#8aac6a</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
</bsbPanel>
