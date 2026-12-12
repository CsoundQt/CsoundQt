/*Getting started.. Realtime Interaction: MIDI Notes / MIDI Synth

Generating the frequency for one voice, has to become computed 
individually for each midi note. So a new instance of instr 1 is 
started for every key pressed on the keyboard.  

Instruments 101 (Feedback Delay) and 102 (Reverb) are global effects, 
which are not necessary to compute for each individual voice independently. 
So started once from the score, one instance each runs constantly whether 
a note is played or not. The Widget Panel, gives access to some of their 
parameters. You can add more..

*/

<CsoundSynthesizer>
<CsOptions>
--midi-key-cps=4 
--midi-velocity=5
</CsOptions>
<CsInstruments>

; a global audio variable is initialised, this can be seen as an "global audio Bus", 
; where audiodata can be send and read from, but first it is NULL

func1@global:i = ftgen(0, 0, 1024, 7, 0, 512, 1, 0, -1, 512, 0)

masterBus@global:a = init(0.0)

instr 1  ; Sawthooth Oscillator triggered with notes on MIDI CH: 1
  cps:i = p4
  amp:i = p5/127
  ffreq:k = chnget:k("filter_freq")
  ffreq   = port(ffreq, 0.05)

  src:a = oscili(amp, cps, func1)
  filtered:a = moogvcf(src, ffreq, 0.1)  ; the source signal becomes low pass filtered
  env:a = madsr(0.01, 0.1, 0.9, 0.01)    ; defining the envelope
  masterBus += filtered * env
endin

instr 2  ; Sine Oscillator triggered with notes on MIDI CH: 2
  cps:i = p4
  amp:i = p5/127
  src:a = oscili(amp, cps)
  env:a = madsr(0.01, 0.1, 0.9, 0.01)  ; defining the envelope
  masterBus += src * env
endin


instr 101                             ; Global Feedback Delay
  dryWet:k   = chnget:k("d_w_delay")  ; receive values from the Widget Panel
  delTime:k  = chnget:k("time_delay")
  feedback:k = chnget:k("feedb_delay")
  
  ; a delayline, with 1 second maximum delay-time is initialised
  delay:a = delayr(1)
  ; data at a flexible position is read from the delayline
  wet:a   = deltapi(delTime)    
  
  delayw(masterBus + wet*feedback)
  
  ; the amount of pure-signal and delayed-signal is mixed to the master bus
  masterBus = (1-dryWet) * masterBus + (dryWet * wet)
endin

instr 102  ; Global Reverb
  ; fixed values for reverb-roomsize and damp, but you can add knobs or 
  ; faders on the Widget Panel and get the data here...
  roomsize:k = init(0.4)
  hfdamp:k   = init(0.8)
  dryWet:k   = chnget:k("d_w_reverb")
  
  ; the freeverb opcode works with stereo input
  wetL:a, wetR:a = freeverb(masterBus, masterBus, roomsize, hfdamp)
  
  ; the amount of pure-signal (g.a.Bus) and reverbed-signal for the left side is mixed,
  ; and written to a local variable
  outL:a = (1-dryWet) * masterBus + (dryWet * wetL)
  outR:a = (1-dryWet) * masterBus + (dryWet * wetR)
  
  out(outL, outR)  ; main output of the final signal
  masterBus = 0    ; clear the global audio channel for the next k-loop
endin

schedule(101, 0, -1)
schedule(102, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026

<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#d5c5ac</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>7</x>
  <y>400</y>
  <width>370</width>
  <height>155</height>
  <uuid>{2c94e6b7-a8b7-4a2c-a420-a95fc5a7fd7a}</uuid>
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
  <x>7</x>
  <y>121</y>
  <width>370</width>
  <height>275</height>
  <uuid>{bff2f5ef-9393-4a63-be7d-f9ba7f9e6ed9}</uuid>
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
  <x>7</x>
  <y>5</y>
  <width>370</width>
  <height>111</height>
  <uuid>{f8582472-2877-4113-8834-13da608069b8}</uuid>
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
  <x>26</x>
  <y>479</y>
  <width>311</width>
  <height>30</height>
  <uuid>{965ddedd-20e0-4abd-859a-dfd4ff860060}</uuid>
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
  <value>0.60128617</value>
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
  <x>26</x>
  <y>440</y>
  <width>131</width>
  <height>35</height>
  <uuid>{26d8fbb2-0a09-4332-9b18-5cc0250b8cf2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reverb Mix</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>d_w_delay</objectName>
  <x>25</x>
  <y>318</y>
  <width>311</width>
  <height>30</height>
  <uuid>{b8bc48f2-c2b1-4687-85e7-1066b06a33c7}</uuid>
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
  <value>0.48874598</value>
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
  <x>25</x>
  <y>281</y>
  <width>131</width>
  <height>35</height>
  <uuid>{1c5ee867-4ad1-434f-a5e0-6ea3dafd89b3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Delay Mix</label>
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
 <bsbObject type="BSBVSlider" version="2">
  <objectName>time_delay</objectName>
  <x>244</x>
  <y>173</y>
  <width>20</width>
  <height>100</height>
  <uuid>{8dbbbd5a-8e3f-48ad-9b17-4d4ec077d56f}</uuid>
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
  <value>0.43950000</value>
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
  <thumbWidth>0</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>feedb_delay</objectName>
  <x>313</x>
  <y>174</y>
  <width>20</width>
  <height>100</height>
  <uuid>{60c2bf77-6001-4508-98c7-9b589819aee1}</uuid>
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
  <value>0.64850000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#eeeeee</bgcolor>
  <foreground>#a8a8a8</foreground>
  <fillcolor>#e8af60</fillcolor>
  <bordercolor>#7a7a7a</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>0</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>233</x>
  <y>149</y>
  <width>45</width>
  <height>23</height>
  <uuid>{db1823ae-b35e-452a-9d18-71821c7feb40}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Time</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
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
  <x>293</x>
  <y>148</y>
  <width>57</width>
  <height>23</height>
  <uuid>{d7b1bce9-3493-4b44-81cb-6fe3917d3e79}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Feedback</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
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
  <x>24</x>
  <y>354</y>
  <width>80</width>
  <height>25</height>
  <uuid>{f1ea1508-3b35-40d8-8a18-b3866212a5cd}</uuid>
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
  <x>297</x>
  <y>356</y>
  <width>37</width>
  <height>27</height>
  <uuid>{8e7b41c0-8c87-4bea-ad04-4b8cf886cd69}</uuid>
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
  <x>26</x>
  <y>510</y>
  <width>80</width>
  <height>25</height>
  <uuid>{0e2fb652-9ae9-43f4-b61e-b22ab50a5607}</uuid>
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
  <x>313</x>
  <y>510</y>
  <width>37</width>
  <height>25</height>
  <uuid>{6dbb3852-766d-478f-a270-db1249eca234}</uuid>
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
  <x>223</x>
  <y>276</y>
  <width>69</width>
  <height>24</height>
  <uuid>{71d02974-0a9e-46d9-9bf5-13f597e24907}</uuid>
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
  <x>300</x>
  <y>277</y>
  <width>69</width>
  <height>24</height>
  <uuid>{9805b83f-cbfb-4f90-bc8a-4fb9d0cf4bc4}</uuid>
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
  <x>18</x>
  <y>43</y>
  <width>273</width>
  <height>25</height>
  <uuid>{93d0d968-20d9-4e1a-b1c0-224bf6a4f360}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Filterfrequency Control for Instr 1</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>filter_freq</objectName>
  <x>18</x>
  <y>68</y>
  <width>311</width>
  <height>30</height>
  <uuid>{b868baaf-46dd-40eb-8b7b-f7afa7925c6a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>10.00000000</minimum>
  <maximum>5000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>668.77430961</value>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>filter_freq</objectName>
  <x>162</x>
  <y>71</y>
  <width>48</width>
  <height>25</height>
  <uuid>{c809efa5-8f6d-4e46-99fa-9402dcac1a8c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>669</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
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
  <objectName>time_delay</objectName>
  <x>245</x>
  <y>205</y>
  <width>20</width>
  <height>42</height>
  <uuid>{dbbb958e-b6de-42b2-8431-57fad39abc2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.439</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <textorientation>vertical-up</textorientation>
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
  <objectName>feedb_delay</objectName>
  <x>313</x>
  <y>205</y>
  <width>20</width>
  <height>42</height>
  <uuid>{658a0fdf-605c-4a89-ad5c-b28491ed76d2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.648</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <textorientation>vertical-up</textorientation>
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
  <objectName>d_w_delay</objectName>
  <x>166</x>
  <y>320</y>
  <width>48</width>
  <height>25</height>
  <uuid>{efdcb94b-8fad-4222-8bdc-b00f310929b3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.49</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>2</precision>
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
