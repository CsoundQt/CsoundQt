/*Getting started.. Realtime Interaction: Live Audio Input

Two very common live-electronic uscases are modifying an incoming signal in realtime, or analysing it. 
To avoid acoustic feedbacks, this example, does not output the input-signal!

Here, the input's frequency and amplitude are analysed in realtime and displayed on the Widget-Panel. 
The second instrument can be started, which uses these information to control an oscillator.

(If this is using too much CPU power and does crackle, increase the buffersize in the Configure Panel (->Run->Buffer Size). 
A good startingpoint is  Buffersize (-b)=128; HW Buffersize(-B)=512.)

More information concerning realtime-audio can be found in the Csound-Manual: Using Csound-> Optimizing Audio I/O Latency
*/

<CsoundSynthesizer>
<CsMeta>
plugins = ["pitchtrack"]
</CsMeta>
<CsInstruments>

instr 1
  ; Read input from microphone
  aInput inch 1
  chnset(vudb(aInput, 0, 0.4), "vu")

  ; Detect frequency using pyin
  freq:k, confidence:k, voiced:k = pyin(aInput, "framesize", 2048)

  amp:k = lag(rms(aInput) * voiced, 0.1)
  chnset(freq > 0 ? lag(freq, 1) : 0, "pitch")           ; send pitch-values to Widget
  chnset(freq > 0 ? dbamp(lag(amp, 1)) : -200, "amp")             ; send amplitude-values to Widget
  if freq > 0 then
    chnset(mton(max(lag(ftom(freq), 0.5), 10)), "note")
  endif
endin

instr 2
  src:a = oscili(chnget:k("amp"), chnget:k("pitch"))

  feedback:k = 0.6  ; feedback-amount for the delay
  delay:a = delayr(1)
  wet:a = deltapi(0.2)
  delayw(src+(wet*feedback))

  ; mix the oscillator with the delay
  out(src+(wet*0.3))
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026, E. Moguillansky








<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#d7de8f</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>22</x>
  <y>89</y>
  <width>163</width>
  <height>28</height>
  <uuid>{6fda8591-4b9d-4494-8336-304c3e3f492b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Pitch Detection</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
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
  <objectName>button1</objectName>
  <x>38</x>
  <y>292</y>
  <width>138</width>
  <height>65</height>
  <uuid>{4d130bbd-90c2-4a9c-9c3c-038cbfd4a569}</uuid>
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
  <text>Play Synth</text>
  <eventLine>i 2 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>16</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>medium</shadow>
  <color>#eaebbf</color>
  <pressedColor>#b4b594</pressedColor>
  <borderColor>#a2a76b</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>1</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>190</x>
  <y>88</y>
  <width>177</width>
  <height>30</height>
  <uuid>{f49d0afd-2282-4d02-aff1-fbc7140454f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amplitude Detection (0-1)</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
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
  <x>20</x>
  <y>174</y>
  <width>170</width>
  <height>37</height>
  <uuid>{db5447c5-b354-4549-962f-ce336996a6a3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Instrument 2</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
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
  <x>23</x>
  <y>7</y>
  <width>426</width>
  <height>37</height>
  <uuid>{86023008-0f06-43e0-b9e9-54af7eb61e2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Instrument 1: pitch detection from live input</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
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
  <x>21</x>
  <y>220</y>
  <width>236</width>
  <height>61</height>
  <uuid>{8fc51e65-a83f-47b5-9b87-02f6a84812b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>This button plays a synth for 20 seconds, which gets the frequency, from the input-analysis.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu</objectName>
  <x>23</x>
  <y>61</y>
  <width>160</width>
  <height>20</height>
  <uuid>{e85f97d3-3e0e-405e-849d-39acd62bc9d1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>led</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#3f412a</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#3f412a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>amp</objectName>
  <x>190</x>
  <y>117</y>
  <width>65</width>
  <height>29</height>
  <uuid>{5e9ec067-e0af-4165-bc88-bf06d752c04c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>-200.0</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <precision>1</precision>
  <format/>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>pitch</objectName>
  <x>23</x>
  <y>115</y>
  <width>65</width>
  <height>29</height>
  <uuid>{b4ded61f-26cb-411b-8beb-1e22d3fec21a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0 Hz</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <precision>0</precision>
  <format>%d Hz</format>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>note</objectName>
  <x>96</x>
  <y>116</y>
  <width>65</width>
  <height>29</height>
  <uuid>{d5e20208-1025-4c35-b9b6-b690c488b89f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>5A+10</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <precision>0</precision>
  <format/>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
</bsbPanel>
