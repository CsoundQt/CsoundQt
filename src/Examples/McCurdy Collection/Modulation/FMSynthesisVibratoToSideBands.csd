; Written by Iain McCurdy, 2006


; Modified for QuteCsound by René, November 2010
; Tested on Ubuntu 10.04 with csound-double cvs August 2010 and QuteCsound svn rev 733

; Notes on modifications from original csd:


; my flags on Ubuntu: -iadc -odac -b1024 -B2048 -+rtaudio=alsa -+rtmidi=null -m0
<CsoundSynthesizer>
<CsOptions>

</CsOptions>
<CsInstruments>
sr = 44100  ; Sample rate
ksmps = 1   ; Number of audio samples in each control cycle
nchnls = 2  ; Number of channels (2=stereo)
0dbfs = 1   ; Maximum amplitude regardless of bit depth


; A sine wave (interpolating oscillator opcodes are used therefore a small table size (+1)
; can be used)
sine@global:i = ftgen(0, 0, 129, 10, 1)


instr 1
  freq:i = 300  ; Frequency of the carrier

  ; Vibrato depth - gradually increases - when vibrato frequency is high 
  ; (more than about 15 hz), increases in vibrato depth are perceived as 
  ; increases in the strength and numbers of the side bands, i.e. Spectral 
  ; richness/brightness of the timbre
  vibratoDepth:k = expseg(.001, (4), 30, (8), 1000, (25), 1000, (8), 3000)

  ; Vibrato frequency - gradually builds, eventually we are no longer able to perceive the
  ; pitch fluctuations but instead hear 'side bands'
  vibratoFreq:k = expseg(2, (9), 7, (8), 350, (20), 1000, (8), 1000)

  ; The modulator waveform is created
  vibrato:a = oscili(vibratoDepth, vibratoFreq, sine)

  ; The audio output of the modulator waveform (amodulator) is added to the 
  ; frequency of the carrier waveform
  signal:a = oscili(0.2, freq + vibrato, sine)
  out(signal, signal)

  chnset(signal, "spec")
  
  chnset(vibratoDepth, "Vibrato_Depth")
  chnset(vibratoFreq, "Vibrato_Rate")
endin

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>310</x>
 <y>303</y>
 <width>1036</width>
 <height>321</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>2</x>
  <y>2</y>
  <width>515</width>
  <height>349</height>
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
  <objectName>b3558</objectName>
  <x>6</x>
  <y>6</y>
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
  <text>Play</text>
  <eventLine>i 1 0 45</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.3333</fontsize>
  <font/>
  <flatStyle>true</flatStyle>
  <color>#cbceff</color>
  <pressedColor>#9a9cc1</pressedColor>
  <borderColor>#9a9cc1</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>11</x>
  <y>52</y>
  <width>180</width>
  <height>30</height>
  <uuid>{c6d7165c-6730-426f-b293-52b411bc73cf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>**Vibrato Depth**</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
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
  <x>11</x>
  <y>92</y>
  <width>180</width>
  <height>30</height>
  <uuid>{027163fb-bbfe-488e-9351-1c1cd9a9d626}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>**Vibrato Rate (Hz)**</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Vibrato_Depth</objectName>
  <x>212</x>
  <y>52</y>
  <width>80</width>
  <height>30</height>
  <uuid>{d0676861-6836-4fab-8f47-512660445182}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>1000.0</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>1</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="background">#23273b</bgcolor>
  <bordercolor>#9396b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Vibrato_Rate</objectName>
  <x>212</x>
  <y>92</y>
  <width>80</width>
  <height>30</height>
  <uuid>{a905d977-20bf-462e-8265-d6badf285cbb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>832.2</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>1</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="background">#23273b</bgcolor>
  <bordercolor>#9396b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>11</x>
  <y>131</y>
  <width>496</width>
  <height>47</height>
  <uuid>{57aca026-ed5a-45dd-9e5c-65bad8e2f077}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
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
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>false</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>519.09</x>
  <y>1.82</y>
  <width>480.91</width>
  <height>349.09</height>
  <uuid>{d4bdb5ce-87d8-4c8c-9c64-40ec2eed6f5a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label># FM Synthesis
--------------------

### Vibrato to Side Bands

------------------

This example demonstrates the phenomenon of side bands upon which FM (frequency modulation) synthesis relies. A vibrato function is applied to the frequency control of an oscillator. Gradually the amplitude (depth) and the frequency (speed/rate) of the vibrato are increased. The amplitude (depth) of the vibrato moves from a value of .001 to a final value of 3000. These amplitude values will be added to the frequency of the oscillator. The frequency (speed/rate) of the value rises from a value of 2 Hz to a final value of 3000 Hz. At the beginning of the transformation vibrato is heard but as the frequency (speed/rate) of the vibrato increases we lose the ability to perceive individual pitch fluctuations and instead side bands (additional spectral artefacts) emerge. As the frequency of the vibrato function continues to increase the nature of the spectrum of the new sound continually evolves. As the amplitude of the vibrato function increases beyond the stage where we were still able to perceive vibrato the intensity of the sidebands and therefore the brightness of the new timbre increases.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <textformat>markdown</textformat>
  <locked>true</locked>
  <color>#fafafa</color>
  <bgcolor mode="background">#2f3f86</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>11</x>
  <y>183</y>
  <width>498</width>
  <height>152</height>
  <uuid>{aa0b6691-1449-4dc3-9d6e-1926b5360239}</uuid>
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
  <maxfreq>12000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#878743</gridcolor>
 </bsbObject>
</bsbPanel>
