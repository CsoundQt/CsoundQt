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

  ; Detect frequency using pyin
  freq:k, confidence:k, voiced:k = pyin(aInput, "framesize", 2048)

  amp:k = lag(rms(aInput) * voiced, 0.1)
  chnset(freq, "pitch")           ; send pitch-values to Widget
  chnset(amp, "amp")             ; send amplitude-values to Widget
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
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>pitch</objectName>
  <x>22</x>
  <y>81</y>
  <width>80</width>
  <height>25</height>
  <uuid>{2ed22600-54f1-40bd-84c6-8a0812cbfa4f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <value>0.00000000</value>
  <resolution>1.00000000</resolution>
  <minimum>-999999999999.00000000</minimum>
  <maximum>999999999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
  <padding>4</padding>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>22</x>
  <y>53</y>
  <width>163</width>
  <height>28</height>
  <uuid>{6fda8591-4b9d-4494-8336-304c3e3f492b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Pitch Detection in Hz</label>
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
  <y>268</y>
  <width>138</width>
  <height>65</height>
  <uuid>{4d130bbd-90c2-4a9c-9c3c-038cbfd4a569}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>false</flatStyle>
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
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>amp</objectName>
  <x>190</x>
  <y>81</y>
  <width>80</width>
  <height>25</height>
  <uuid>{fbe6c4b8-1663-496e-bc07-a60795aa5223}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <value>0.00000000</value>
  <resolution>0.00010000</resolution>
  <minimum>-999999999999.00000000</minimum>
  <maximum>999999999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
  <padding>4</padding>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>190</x>
  <y>51</y>
  <width>177</width>
  <height>30</height>
  <uuid>{f49d0afd-2282-4d02-aff1-fbc7140454f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <y>150</y>
  <width>170</width>
  <height>37</height>
  <uuid>{db5447c5-b354-4549-962f-ce336996a6a3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Instrument 2</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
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
  <width>165</width>
  <height>41</height>
  <uuid>{86023008-0f06-43e0-b9e9-54af7eb61e2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Instrument 1</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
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
  <y>196</y>
  <width>236</width>
  <height>61</height>
  <uuid>{8fc51e65-a83f-47b5-9b87-02f6a84812b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
</bsbPanel>
