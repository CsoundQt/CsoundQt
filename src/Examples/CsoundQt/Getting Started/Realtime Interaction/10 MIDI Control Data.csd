/*Getting started.. Realtime Interaction: MIDI Controller 01 (Modulation)

The quickest way to control instruments with MIDI control-data (Modulation, Aftertouch, etc.) can be set up, by using 'ctrl7' opcode. It can be used  directly in an instrument definition, and outputs the desired k-rate data. 
..
kMidiCC ctrl7 1, 1, 10, 5000   	; read 7-bit MIDI CC data from Ch.1, CC 01, and map to a range between 10-5000 
aSrc oscili 0.8, kMidiCC, 1	; now CC 01 controlls the frequency of this oscillator
..
The disadvantage of that method would be, that you have no communication with the Widget-GUI.

In the example below, a separate instrument (instr 100) is built to receive the MIDI CC 01 (Modulation) constantly and send its values on channel "filter_freq". 
In Instrument 101 the data from this channel is read and mapped to the filters frequency input. 

By sending MIDI-Control-Data 01 on Channel 1 (CC 01 - with your keyboards modualtion wheel, or any other MIDI faderbox) you see the Widget-fader moving and can hear the filter adjustments in realtime, when playing a note. Adjusting the fader with the mouse is also still possible.
*/

<CsoundSynthesizer>
<CsOptions>
--midi-key-cps=4 --midi-velocity=5
</CsOptions>
<CsInstruments>

massign(1, 101)  ; send notes on MIDI Ch.1 to instr 101
gaOut = init(0.0)

instr 100  ; MIDI Controller Receive Instrument
  ; read 7-bit MIDI CC data from Ch.1, CC1, and map to a range between 10-5000
  filterCC1:k = ctrl7(1, 1, 10, 5000)
  printk2(filterCC1)                  ; print the value to the console
  kChanged = changed(filterCC1)       ; check if new values are incoming
  if kChanged == 1 then               ; so if, update the chanel..
    chnset(filterCC1, "filter_freq")  ; send the value to the widgetpanel
  endif
endin


instr 101  ; Sawthooth Oscillator triggered by notes on MIDI CH: 1
  cps:i = p4
  amp:i = p5/127
  ffreq:k = chnget:k("filter_freq")
  ffreq:k = port(ffreq, 0.05)
  src:a = oscili(amp, cps, 1)
  filtered:a = moogvcf(src, ffreq, 0.1)
  env:a = madsr(0.01, 0.1, 0.9, 0.01)
  gaOut = gaOut + filtered*env
endin

instr 102  ; Global Feedback Delay
  dryWet:k = chnget:k("d_w_delay")
  delTime:k = chnget:k("time_delay")
  feedback:k = chnget:k("feedb_delay")
  delTime:k = port(delTime, 0.05)
  delay:a = delayr(1)
  wet:a = deltapi(interp(delTime))
  delayw(gaOut+(wet*feedback))
  gaOut = (1-dryWet) * gaOut + (dryWet * wet)
endin

instr 103  ; Global Reverb
  roomsize:k = init(0.4)
  hfdamp:k   = init(0.8)
  dryWet:k   = chnget:k("d_w_reverb")
  aWetL, aWetR freeverb gaOut, gaOut, roomsize, hfdamp
  outL:a = (1-dryWet) * gaOut + (dryWet * aWetL)
  outR:a = (1-dryWet) * gaOut + (dryWet * aWetR)
  out(outL, outR)
  gaOut = 0.0
endin



</CsInstruments>
<CsScore>
f 1 0 256 7 0 128 1 0 -1 128 0
i 100 0 3600					; the MIDI CC 01will become received  for one hour
i 102 0 3600					; the delay runs for one hour
i 103 0 3600					; the reverb runs for one hour				
e
</CsScore>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 


<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>599</width>
 <height>453</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#d5b57e</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>385</y>
  <width>370</width>
  <height>161</height>
  <uuid>{6a214d2b-c15f-4749-81a6-00a359668d41}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>REVERB SECTION</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>16</fontsize>
  <padding>8</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#e8caad</bgcolor>
  <bordercolor>#c2b8ad</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>121</y>
  <width>370</width>
  <height>257</height>
  <uuid>{00c81148-ef01-44bb-af39-743e7597a9a3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>DELAY SECTION</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>16</fontsize>
  <padding>8</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#e8caad</bgcolor>
  <bordercolor>#c2b8ad</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>8</y>
  <width>370</width>
  <height>108</height>
  <uuid>{2f8d8395-c26a-4531-a1a5-d94df807fac9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>SYNTH SECTION</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>16</fontsize>
  <padding>8</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#e8caad</bgcolor>
  <bordercolor>#c2b8ad</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>d_w_reverb</objectName>
  <x>19</x>
  <y>472</y>
  <width>311</width>
  <height>30</height>
  <uuid>{a933ecca-4f6f-4c37-8612-e80ccaeab1ff}</uuid>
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
  <value>0.24437300</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#7a7a7a</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>435</y>
  <width>131</width>
  <height>35</height>
  <uuid>{8c2bf2d5-2f2a-4aa8-95f5-fd459644d3b3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reverb Mix</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>d_w_delay</objectName>
  <x>19</x>
  <y>291</y>
  <width>311</width>
  <height>30</height>
  <uuid>{252c3435-b659-4c63-a7eb-6d8ba725081a}</uuid>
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
  <value>0.25723500</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#7a7a7a</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>242</y>
  <width>148</width>
  <height>44</height>
  <uuid>{b2a47e2f-a70f-4ac8-afd0-89ebec44cf27}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Delay Mix</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#e8caad</bgcolor>
  <bordercolor>#c2b8ad</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>time_delay</objectName>
  <x>241</x>
  <y>161</y>
  <width>20</width>
  <height>100</height>
  <uuid>{9eda359f-2e35-416a-9486-75e2b8609bac}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.05000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.40150000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#7a7a7a</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>feedb_delay</objectName>
  <x>310</x>
  <y>162</y>
  <width>20</width>
  <height>100</height>
  <uuid>{9b9faa01-b3b1-42b6-b3ea-942190c61015}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.05000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.31600000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#7a7a7a</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>232</x>
  <y>135</y>
  <width>45</width>
  <height>23</height>
  <uuid>{a34714d9-8caa-4e71-993d-adc95b6d4ef6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Time</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>291</x>
  <y>135</y>
  <width>57</width>
  <height>23</height>
  <uuid>{38d17cf1-8311-44a5-bbcd-e89f2a0a341e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Feedback</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>327</y>
  <width>80</width>
  <height>25</height>
  <uuid>{ff2f6506-d383-4b73-8cc8-325a13c76301}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Dry</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>291</x>
  <y>329</y>
  <width>37</width>
  <height>27</height>
  <uuid>{deb507a6-bbc9-4875-ab32-b98d0fd9ca21}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Wet</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>508</y>
  <width>80</width>
  <height>25</height>
  <uuid>{1a2bb9cb-d541-4c5f-8c71-07b4c279ed43}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Dry</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>293</x>
  <y>508</y>
  <width>37</width>
  <height>25</height>
  <uuid>{c0a097a0-f5e0-4041-a760-cb8edbe42625}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Wet</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>220</x>
  <y>264</y>
  <width>69</width>
  <height>24</height>
  <uuid>{c6be046b-6565-487b-82aa-7153da5ce460}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>50-1000 ms</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>297</x>
  <y>265</y>
  <width>69</width>
  <height>24</height>
  <uuid>{9dcc5341-ac6e-4568-b661-9a08ffa7bafd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0-100 %</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>44</y>
  <width>316</width>
  <height>25</height>
  <uuid>{5f7f6f96-32f1-47ba-a896-ca4f6e4eaf11}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Filterfrequency Control with CC 01 (Modulation)</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>filter_freq</objectName>
  <x>18</x>
  <y>68</y>
  <width>311</width>
  <height>30</height>
  <uuid>{e0262b2c-5f78-4d11-9b16-1fd70b8bbefd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>10.00000000</minimum>
  <maximum>5000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>1110.15748031</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#7a7a7a</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
</bsbPanel>
