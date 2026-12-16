; Written by Iain McCurdy, 2006


; Modified for QuteCsound by René, November 2010
; Tested on Ubuntu 10.04 with csound-double cvs August 2010 and QuteCsound svn rev 733

; Notes on modifications from original csd:
; Cannot display more than one space in Label, so can't display the schematic shown below:

  ; Simplified schematic for a modulator and carrier fm pair
  ; ----------------------------------------------------------

  ; +-----------+
  ; |   oscil   |
  ; |(modulator)|
  ; +-----+-----+
  ; |
  ; |
  ; |
  ; |
  ; |
  ; +-----------+
  ; |   oscil   |
  ; | (carrier) |
  ; +-----+-----+
  ; |
  ; |
  ; Out


; my flags on Ubuntu: -iadc -odac -b1024 -B2048 -+rtaudio=alsa -+rtmidi=null -m0
<CsoundSynthesizer>
<CsOptions>

</CsOptions>
<CsInstruments>

; A sine wave (interpolating oscillator opcodes are used therefore a small table size (+1)
; can be used)
sine@global:i = ftgen(0, 0, 129, 10, 1)


instr 1  ; GUI
  if eventcycles() == 1 then
    chnset 0, "onoff"
  endif
  freqFactor:k = chnget:k("freqfactor")
  modAmp@global:k  = chnget:k("Modulator_Amplitude")
  carrAmp@global:k = chnget:k("Carrier_Amplitude")
  modFreq@global:k  = chnget:k("modfreq") * freqFactor
  carrFreq@global:k = chnget:k("carrierfreq") * freqFactor
  
endin

instr 2
  modulator:a = oscili(interp(lag(modAmp, 0.1)), lag:k(modFreq, 0.5))  
  ; Define the carrier waveform (note how its frequency is modulated (through addition) by
  ; the audio output of the modulator waveform)
  
  carrier:a = oscili(interp(lag(carrAmp, 0.1)), lag:k(carrFreq, 0.5)+modulator)
  ; Send the audio output of the carrier waveform *only* to the outputs
  out(carrier, carrier)
  chnset(carrier, "spec")
endin
</CsInstruments>
<CsScore>
; Instr | start | duration
i 1 0 3600  ; GUI
</CsScore>
</CsoundSynthesizer>



<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>463</x>
 <y>221</y>
 <width>1032</width>
 <height>570</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>2</x>
  <y>2</y>
  <width>514</width>
  <height>570</height>
  <uuid>{aa607456-d368-4d59-8497-d16d608404c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label/>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>true</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="background">#1d2d86</bgcolor>
  <bordercolor>#9e9e9e</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>onoff</objectName>
  <x>8</x>
  <y>9</y>
  <width>100</width>
  <height>30</height>
  <uuid>{24979132-c53f-4414-ac6b-6b4f503ecfe8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>START</text>
  <pressedText>STOP</pressedText>
  <eventLine>i 2 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#d8daff</color>
  <pressedColor>#797b98</pressedColor>
  <borderColor>#d8daff</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor>#d8daff</pressedTextColor>
  <borderWidth>1.2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Modulator_Amplitude</objectName>
  <x>448</x>
  <y>63</y>
  <width>60</width>
  <height>30</height>
  <uuid>{745d6bee-b951-4a03-9fe8-9e10d5ae4556}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>1229.31</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>2</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Modulator_Amplitude</objectName>
  <x>8</x>
  <y>52</y>
  <width>500</width>
  <height>16</height>
  <uuid>{06814721-6151-4baa-84e2-8f39843b07a4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>8000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>1229.31200000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#6c6c00</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#ffff00</fillcolor>
  <bordercolor>#ffff00</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>0</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>63</y>
  <width>180</width>
  <height>30</height>
  <uuid>{c6d7165c-6730-426f-b293-52b411bc73cf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulator Amplitude</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>101</y>
  <width>160</width>
  <height>30</height>
  <uuid>{f9f4369b-a39e-45aa-ba99-7457a534535f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier Amplitude</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Carrier_Amplitude</objectName>
  <x>8</x>
  <y>90</y>
  <width>500</width>
  <height>16</height>
  <uuid>{42fe25e5-e98f-4f00-872c-f791822a1b3e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>0.09000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#6c6c00</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#ffff00</fillcolor>
  <bordercolor>#ffff00</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>0</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Carrier_Amplitude</objectName>
  <x>448</x>
  <y>103</y>
  <width>60</width>
  <height>30</height>
  <uuid>{a8f35453-f236-447d-88d9-1a0b135383b6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.09</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>2</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>216</x>
  <y>195</y>
  <width>100</width>
  <height>30</height>
  <uuid>{03adbcba-e8ca-4c98-9109-2ac9886e0a8e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier Frequency</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>110</x>
  <y>195</y>
  <width>100</width>
  <height>30</height>
  <uuid>{f8a79186-e423-4ebd-a512-4913282530b6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulator Frequency</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>9</x>
  <y>227</y>
  <width>501</width>
  <height>164</height>
  <uuid>{221c0462-6fc0-482d-ba46-cf43d3b19d9c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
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
  <bgcolor>#222436</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>false</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>9</x>
  <y>394</y>
  <width>501</width>
  <height>167</height>
  <uuid>{6f27852c-f951-441f-86d0-205f172815d2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>16000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#66ff5e</foreground>
  <gridcolor>#828241</gridcolor>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>modfreq</objectName>
  <x>123</x>
  <y>120</y>
  <width>80</width>
  <height>80</height>
  <uuid>{6665df9e-4b85-4686-b087-15aae89eb717}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>8000.00000000</maximum>
  <exponent>3.00000000</exponent>
  <step>0.00000000</step>
  <value>200.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ceceff</color>
  <textcolor>#ceceff</textcolor>
  <backgroundColor>#545468</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.2</border>
  <padding>0</padding>
  <borderColor>#ceceff</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>carrierfreq</objectName>
  <x>226</x>
  <y>120</y>
  <width>80</width>
  <height>80</height>
  <uuid>{65f8c8d2-ff76-40a5-b5fc-4305cd29639d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>10000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <step>0.00000000</step>
  <value>300.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ceceff</color>
  <textcolor>#ceceff</textcolor>
  <backgroundColor>#545468</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.2</border>
  <padding>0</padding>
  <borderColor>#ceceff</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>freqfactor</objectName>
  <x>331</x>
  <y>120</y>
  <width>80</width>
  <height>80</height>
  <uuid>{ea6af455-9ef1-4718-a264-705497451b91}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.25000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>1.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ceceff</color>
  <textcolor>#ceceff</textcolor>
  <backgroundColor>#545468</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.2</border>
  <padding>0</padding>
  <borderColor>#ceceff</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>321</x>
  <y>195</y>
  <width>100</width>
  <height>30</height>
  <uuid>{65396dd5-b102-46a8-b843-e81135fb9c03}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Frequency Factor</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>522</x>
  <y>2</y>
  <width>422</width>
  <height>570</height>
  <uuid>{33effdc2-4839-4c1e-82ad-2338d3f58b73}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># FM Synthesis
--------------------

### Simple Modulator → Carrier

------------------

This example demonstrates FM (frequency modulation) synthesis in its simplest form. Two oscillators are used (one will be referred to as the 'carrier' and the other as the 'modulator'). Both oscillators employ a sine wave shape (as is most often the case in FM synthesis). The frequency (pitch) of the carrier is modulated (through addition) by the audio output of the modulator. Only the audio output of the carrier will be present at the final audio outputs of the FM synthesis algorithm. (The modulator is heard indirectly through its influence upon the frequency of the carrier.) In this example the user is given direct control over the amplitudes and frequencies of the modulator and carrier oscillators, and can control a factor which multiplies both frequencies. This is probably not the most useful design for FM synthesis but should provide a clearer idea of how the modulator and carrier interact. First of all adjust the carrier amplitude. Notice how this functions as a simple volume control. It has no effect on timbre. Next adjust the modulator amplitude. Notice how this varies the brightness or spectral intensity of the sound. When this is set at zero we are left with a pure sine tone (not silence!). When we vary the modulator and carrier frequencies this changes the nature of the timbre. 

**Notice how when the modulator and carrier frequencies are in simple ratio with one another harmonic spectra are produced.**
 
For example when M.F. (modulator frequency) is 300 Hz and when C.F. (carrier frequency) is 200. Notice how when M.F. and C.F. are not in simple ratio with one another inharmonic spectra are produced. For example when M.F. is 277 and C.F. is 200. 

**Notice how when one frequency is slowly detuned away from a simple ratio with respect to the other a kind of timbral 'beating' is heard**. As the amount of detuning increases the rate of beating increases until it is no longer perceivable. In general the modulator amplitude should be quite low in order to produce more interesting timbres that are not excessively shrill. As M.F. and C.F. are lowered the modulator amplitude should be also be lowered to maintain a constant spectral intensity. This is why in conventionally implemented FM synthesis a new parameter called 'the index of modulation' is derived that is directly proportional to the peak deviation (amplitude) of the modulator and inversely proportional to carrier modulator frequency. The next example makes use of the 'index of modulation' formula.</label>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>10</padding>
  <locked>false</locked>
  <color>#f5f5f5</color>
  <bgcolor mode="background">#2f3f86</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
