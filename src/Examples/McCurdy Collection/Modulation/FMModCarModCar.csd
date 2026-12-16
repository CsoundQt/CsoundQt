; Written by Iain McCurdy, 2008


; Modified for QuteCsound by René, November 2010
; Tested on Ubuntu 10.04 with csound-double cvs August 2010 and QuteCsound svn rev 733

; Notes on modifications from original csd:
; Add table(s) for exp slider
; Instrument 1 is activated by MIDI and by the GUI
; Removed presets (included in QuteCsound)
; Cannot display more than one space in Label, so can't display the schematic shown below:

  ; FM Synthesis: Modulator->Carrier / Modulator->Carrier
  ; -----------------------------------------------------------
  ; +-----+      +-----+
  ; |Mod.1|      |mod.2|
  ; +--+--+      +--+--+
  ; |            |
  ; +--+--+      +--+--+
  ; |Car.1|      |car.2|
  ; +--+--+      +--+--+
  ; |            |
  ; +------+-----+
  ; |
  ; V
  ; Out


; my flags on Ubuntu: -odac -b1024 -B2048 -+rtaudio=alsa -+rtmidi=alsa -Ma -m0
; --midi-key-oct=4 --midi-velocity-amp=5
<CsoundSynthesizer>
<CsOptions>

</CsOptions>
<CsInstruments>
sr = 44100  ; Sample rate
ksmps = 1   ; Number of audio samples in each control cycle
nchnls = 2  ; Number of channels (2=stereo)
0dbfs = 1   ; Maximum amplitude regardless of bit depth


; Function table that stores a single cycle of a sine wave
sine@global:i = ftgen(0, 0, 4096, 10, 1)
exp20000@global:i = ftgen(0, 0, 129, -25, 0, 20.0, 128, 20000.0)  ; Tables for exp slider


instr 10  ; GUI
  trig:k = metro(10)
  if (trig == 1) then
    basefreq2:k = chnget:k("Base_Frequency")
    basefreq@global:k = tablei(basefreq2, exp20000, 1)
    chnset(basefreq, "Base_Frequency_Value")
    fTune1@global:k = chnget:k("Fine_Tune_1")
    fTune2@global:k = chnget:k("Fine_Tune_2")
    index1@global:k = chnget:k("Modulation_Index_1")
    index2@global:k = chnget:k("Modulation_Index_2")
    car1Amp@global:k = chnget:k("Carrier_Amplitude_1")
    car2Amp@global:k = chnget:k("Carrier_Amplitude_2")
    gain@global:k = chnget:k("Master_Gain")
    car1Ratio@global:k = chnget:k("Carrier1_Frequency")
    mod1Ratio@global:k = chnget:k("Modulator1_Frequency")
    car2Ratio@global:k = chnget:k("Carrier2_Frequency")
    mod2Ratio@global:k = chnget:k("Modulator2_Frequency")
  endif
endin

instr 1            ; Fm instrument
  if p4 != 0 then  ; MIDI
    oct:i = p4     ; Read oct value from MIDI input
    amp:i = p5     ; READ midi-velocity-amp FROM MIDI INPUT
    ; Set amplitude to received p5 received from instr 1 (i.e. MIDI velocity) multiplied
    ; by slider gkcar1amp.
    car1Amp2:k = amp * car1Amp
    ; Set amplitude to received p5 received from instr 1 (i.e. MIDI velocity) multiplied
    ; by slider gkcar2amp.
    car2Amp2:k = amp * car2Amp
    index12:k  = amp * index1
    index22:k  = amp * index2
    ; Pitch
    ; bend===========================================================================================================================================================
    semitoneBendRange:i = 4  ; Pitch bend range in semitones
    min:i = 0                ; Equilibrium position
    ; Max pitch displacement (in oct format)
    max:i = semitoneBendRange * .0833333
    ; Pitch bend variable (in oct format)
    bend:k = pchbend(min, max)
    basefreq2:k = cpsoct(oct + bend)  ; Set fundemental from MIDI
    ; =====================================================================================================================================================================
  else  ; GUI
    basefreq2 = basefreq
    car1Amp2  = car1Amp  ; Set kcar1amp to slider value gkcar1amp
    car2Amp2  = car2Amp  ; Set kcar2amp to slider value gkcar2amp
    index12   = index1
    index22   = index2
  endif

  ; Portamento time (to be applied to k-rate variables in order to implement damping)
  porttime:i  = .02
  porttime2:k = linseg(0, .001, porttime, 1, porttime)  ; Final variable will ramp up

  basefreq2 = portk(basefreq2, porttime2)  ; Portamento applied
  index12   = portk(index12, porttime2)    ; Portamento applied
  index22   = portk(index22, porttime2)    ; Portamento applied
  car1Amp2  = portk(car1Amp2, porttime2)   ; Portamento applied
  car2Amp2  = portk(car2Amp2, porttime2)   ; Portamento applied
  fTune12:k = portk(fTune1, porttime2)     ; Portamento applied
  fTune22:k = portk(fTune2, porttime2)     ; Portamento applied
  gain2:k   = portk(gain, porttime2)       ; Portamento applied

  mltplier1:k = cpsoct(8+(fTune12*.001*(5/6)))/cpsoct(8)
  mltplier2:k = cpsoct(8+(fTune22*.001*(5/6)))/cpsoct(8)

  ; Calcualate the peak deviation of the modulator from the values given for base
  ; frequency and the index of modulation
  peakdeviation1:k = basefreq2 * index12
  ; Calcualate the peak deviation of the modulator from the values given for base
  ; frequency and the index of modulation
  peakdeviation2:k = basefreq2 * index22

  antiClick:a = linsegr(0, 0.001, 1, 0.01, 0)  ; Anti click envelope

  ; Output opcode amplitude | frequency | function_table
  ; Define the modulator waveform
  modulator1:a = oscili(peakdeviation1, basefreq2 * mod1Ratio * mltplier1, sine)
  ; Define the carrier waveform (note how its frequency is modulated (through addition) by
  ; the audio output of the modulator waveform)
  carrier1:a = oscili(car1Amp2*antiClick, ((basefreq2 * car1Ratio) + modulator1) * mltplier1, sine)
  ; Define the modulator waveform
  modulator2:a = oscili(peakdeviation2, (basefreq2 * mod2Ratio) * mltplier2, sine)
  ; Define the carrier waveform (note how its frequency is modulated (through addition) by
  ; the audio output of the modulator waveform)
  carrier2:a = oscili(car2Amp2*antiClick, ((basefreq2 * car2Ratio) + modulator2) * mltplier2, sine)
  mix:a = sum(carrier1, carrier2)
  ; Send the audio output of the carriers to the outputs
  out(mix*.5*gain2, mix*.5*gain2)

  trig:k = metro(10)  ; Create a repeating trigger signal
  if trig == 1 then
    chnset(peakdeviation1, "Peak_Dev_1")
    chnset(peakdeviation2, "Peak_Dev_2")
  endif
endin

instr 2  ; Init
  chnset(0, "_SetPresetIndex")
endin
</CsInstruments>
<CsScore>
; Instr | start | duration
i 10 0 3600  ; GUI
i 2 0.1 0    ; Init
</CsScore>
</CsoundSynthesizer>

<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>344</x>
 <y>245</y>
 <width>833</width>
 <height>484</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>2</x>
  <y>2</y>
  <width>536</width>
  <height>480</height>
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
  <objectName>b1255</objectName>
  <x>8</x>
  <y>6</y>
  <width>124</width>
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
  <text>ON / OFF (MIDI)</text>
  <eventLine>i 1 0 -1</eventLine>
  <latch>true</latch>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Master_Gain</objectName>
  <x>460</x>
  <y>411</y>
  <width>60</width>
  <height>30</height>
  <uuid>{745d6bee-b951-4a03-9fe8-9e10d5ae4556}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.800</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Master_Gain</objectName>
  <x>20</x>
  <y>393.5</y>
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
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.80000001</value>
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
  <x>20</x>
  <y>411</y>
  <width>180</width>
  <height>30</height>
  <uuid>{c6d7165c-6730-426f-b293-52b411bc73cf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Master Gain</label>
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
  <x>19</x>
  <y>90</y>
  <width>180</width>
  <height>30</height>
  <uuid>{541ace1b-b1de-4c04-8d84-1de90288dded}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Base Frequency</label>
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
  <objectName>Base_Frequency</objectName>
  <x>19</x>
  <y>72.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{eac88081-deaa-45c0-b896-32a3ffedc74a}</uuid>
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
  <value>0.23295900</value>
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
  <objectName>Base_Frequency_Value</objectName>
  <x>459</x>
  <y>90</y>
  <width>60</width>
  <height>30</height>
  <uuid>{3be43919-ad18-4aef-b554-03c4b4d991c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>100.000</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>132</x>
  <y>436</y>
  <width>294</width>
  <height>38</height>
  <uuid>{024ca7a4-84dd-4d37-bbb5-1963bc37de79}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Presets</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#a3a760</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>_SetPresetIndex</objectName>
  <x>189</x>
  <y>441</y>
  <width>44</width>
  <height>28</height>
  <uuid>{dace86e6-2bd1-4e11-8230-036973772d8f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>0</minimum>
  <maximum>10</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0</value>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_GetPresetName</objectName>
  <x>241</x>
  <y>440</y>
  <width>180</width>
  <height>30</height>
  <uuid>{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Init</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>119</y>
  <width>262</width>
  <height>260</height>
  <uuid>{492a6416-ef71-4571-9aad-d354d427a342}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#a3a760</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>271</x>
  <y>119</y>
  <width>262</width>
  <height>260</height>
  <uuid>{b2074a69-e364-44d9-965c-8611a942d0c6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#a3a760</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Fine_Tune_1</objectName>
  <x>202</x>
  <y>148</y>
  <width>60</width>
  <height>30</height>
  <uuid>{19817529-3f8b-44d0-9a9a-67d17b4b37e7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.000</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Fine_Tune_1</objectName>
  <x>12</x>
  <y>130.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{22c04b50-69c8-4d1e-bd32-2681a17bf37c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-100.00000000</minimum>
  <maximum>100.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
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
  <x>12</x>
  <y>148</y>
  <width>180</width>
  <height>30</height>
  <uuid>{0568f562-1c69-4e8e-b2c5-d587f753e160}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Fine Tune (Cents) 1</label>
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
  <x>88</x>
  <y>219</y>
  <width>80</width>
  <height>38</height>
  <uuid>{6cdfbd9c-bcd2-42fe-86dc-d1c1f273d105}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>P Dev 1</label>
  <alignment>center</alignment>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Peak_Dev_1</objectName>
  <x>156</x>
  <y>215</y>
  <width>60</width>
  <height>28</height>
  <uuid>{6043e5fb-a628-4042-86fd-70a7c77c775a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>300.000</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>34</x>
  <y>290</y>
  <width>70</width>
  <height>50</height>
  <uuid>{431fb03d-454f-484f-bea4-f4cc6a19ba49}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier 1
Frequency</label>
  <alignment>center</alignment>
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
  <x>157</x>
  <y>290</y>
  <width>70</width>
  <height>50</height>
  <uuid>{548865dd-f4ee-48cc-bd60-a96291ee52ba}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulator 1
Frequency</label>
  <alignment>center</alignment>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Modulator1_Frequency</objectName>
  <x>156</x>
  <y>261</y>
  <width>80</width>
  <height>28</height>
  <uuid>{300e441a-2169-4b87-8eac-e6b4b1963e0f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <resolution>0.00010000</resolution>
  <minimum>0.125</minimum>
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0.125</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Carrier1_Frequency</objectName>
  <x>34</x>
  <y>261</y>
  <width>80</width>
  <height>28</height>
  <uuid>{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <resolution>0.00010000</resolution>
  <minimum>0.125</minimum>
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0.125</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>118</x>
  <y>251</y>
  <width>32</width>
  <height>46</height>
  <uuid>{7e299a1b-7b46-4b1d-9d11-304c6e06c0dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>:</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>27</fontsize>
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
  <x>12</x>
  <y>354</y>
  <width>180</width>
  <height>30</height>
  <uuid>{f366971a-6a33-479f-b52e-f235b6132e07}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier Amplitude 1</label>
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
  <objectName>Carrier_Amplitude_1</objectName>
  <x>12</x>
  <y>336.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{b7efd329-6510-45a9-94f0-78a54b87fff8}</uuid>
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
  <value>0.50000000</value>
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
  <objectName>Carrier_Amplitude_1</objectName>
  <x>202</x>
  <y>354</y>
  <width>60</width>
  <height>30</height>
  <uuid>{b2fc8a45-cd01-4b05-86d9-02f362081001}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.500</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>12</x>
  <y>191</y>
  <width>180</width>
  <height>30</height>
  <uuid>{705344d8-23fc-4323-ae65-f795a4fed44a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulation Index 1</label>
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
  <objectName>Modulation_Index_1</objectName>
  <x>12</x>
  <y>173.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>50.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.00000000</value>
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
  <objectName>Modulation_Index_1</objectName>
  <x>202</x>
  <y>191</y>
  <width>60</width>
  <height>30</height>
  <uuid>{bca63915-625a-402d-bd80-8f18abc114ad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>3.000</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Modulation_Index_2</objectName>
  <x>468</x>
  <y>191</y>
  <width>60</width>
  <height>30</height>
  <uuid>{97a069e0-3849-4942-ac00-0ac762893744}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>3.000</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Modulation_Index_2</objectName>
  <x>278</x>
  <y>173.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>50.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.00000000</value>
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
  <x>278</x>
  <y>191</y>
  <width>180</width>
  <height>30</height>
  <uuid>{b4108041-4ee2-45b5-976d-faafc1186380}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulation Index 2</label>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Carrier_Amplitude_2</objectName>
  <x>468</x>
  <y>354</y>
  <width>60</width>
  <height>30</height>
  <uuid>{0811f410-5216-48ad-ae60-0a1f122f28e7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.500</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Carrier_Amplitude_2</objectName>
  <x>278</x>
  <y>336.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{85ae5c05-d87f-428f-8137-43dcd6a3b478}</uuid>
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
  <value>0.50000000</value>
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
  <x>278</x>
  <y>354</y>
  <width>180</width>
  <height>30</height>
  <uuid>{9c26fc9e-47c4-4121-9f67-fd47c21afecb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier Amplitude 2</label>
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
  <x>384</x>
  <y>251</y>
  <width>32</width>
  <height>46</height>
  <uuid>{16e81a17-fb48-4e48-937a-6cde4a39adf3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>:</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>27</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Carrier2_Frequency</objectName>
  <x>300</x>
  <y>261</y>
  <width>80</width>
  <height>28</height>
  <uuid>{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <resolution>0.00010000</resolution>
  <minimum>0.125</minimum>
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0.125</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Modulator2_Frequency</objectName>
  <x>422</x>
  <y>261</y>
  <width>80</width>
  <height>28</height>
  <uuid>{b26bd75c-d565-4767-b55d-fe88c5039ef7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <resolution>0.00010000</resolution>
  <minimum>0.125</minimum>
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0.125</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>423</x>
  <y>290</y>
  <width>70</width>
  <height>50</height>
  <uuid>{b5bdfe63-bf87-430c-bc37-afa162f78f65}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Modulator 2
Frequency</label>
  <alignment>center</alignment>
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
  <x>300</x>
  <y>290</y>
  <width>70</width>
  <height>50</height>
  <uuid>{6287b0be-80fd-4c73-8efd-606eef1d28cb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier 2
Frequency</label>
  <alignment>center</alignment>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Peak_Dev_2</objectName>
  <x>422</x>
  <y>215</y>
  <width>60</width>
  <height>28</height>
  <uuid>{d02c396b-85ed-4972-b83f-7ef7a2255ea7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>300.000</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>354</x>
  <y>219</y>
  <width>80</width>
  <height>38</height>
  <uuid>{f1d9d325-283a-4be3-867b-2ce170aedcf4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>P Dev 2</label>
  <alignment>center</alignment>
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
  <x>278</x>
  <y>148</y>
  <width>180</width>
  <height>30</height>
  <uuid>{16f9c06a-d78a-4191-8737-dc6b0e5e71aa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Fine Tune (Cents) 2</label>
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
  <objectName>Fine_Tune_2</objectName>
  <x>278</x>
  <y>130.5</y>
  <width>250</width>
  <height>16</height>
  <uuid>{6ad05378-e543-444d-86f0-d8f3f0d31cbb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-100.00000000</minimum>
  <maximum>100.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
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
  <objectName>Fine_Tune_2</objectName>
  <x>468</x>
  <y>148</y>
  <width>60</width>
  <height>30</height>
  <uuid>{f4ccbe4b-c888-49c9-9139-69f14cb57215}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.000</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>538</x>
  <y>2</y>
  <width>289</width>
  <height>245</height>
  <uuid>{d4bdb5ce-87d8-4c8c-9c64-40ec2eed6f5a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label># FM Synthesis
--------------------

### Modulator-&gt;Modulator-&gt;Carrier

------------------

This example demonstrates a four oscillator algorithm that combines the audio outputs of two modulator-carrier pairs.
Each carrier-modulator pair has a fine tune control which facilitates detuning of both the modulator and the carrier of that pair.
This function facilitates the introduction of beating effects between the two oscillator pairs.</label>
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
</bsbPanel>
<bsbPresets>
<preset name="Init" number="0" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.23295900</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >99.99994659</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >100.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Init</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >0.00000000</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >0.000</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >0.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >299.99984741</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >1.00000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >3.000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >3.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >3.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >3.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >1.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >299.99984741</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.00000000</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.00000000</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.000</value>
</preset>
<preset name="Preset 1" number="1" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.23148599</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >98.99987793</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >99.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >1.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 1</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-4.00000000</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-4.000</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-4.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >128.78280640</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >128.783</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >1.29999995</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >3.000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >3.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >3.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >3.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >1.30200005</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >128.78280640</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >128.783</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >1.33000004</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >1.33000004</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >1.330</value>
</preset>
<preset name="Preset 2" number="2" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.33474699</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >202.00012207</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >202.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >2.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 2</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-17.33300018</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-17.333</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-17.33300018</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >1.97599995</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >5.30000019</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >5.30000019</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >5.300</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >3.29999995</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >3.300</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >3.29999995</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >1.30200005</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.44440001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.44400001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.444</value>
</preset>
<preset name="Preset 3" number="3" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.23295900</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >99.99994659</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >100.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >3.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 3</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >0.00000000</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >0.000</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >0.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >78.51667023</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >78.517</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >1.00000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >3.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >3.000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >3.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >3.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >3.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >1.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >78.51667023</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >78.517</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.00000000</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.00000000</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.000</value>
</preset>
<preset name="Preset 4" number="4" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.17496499</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >67.00029755</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >67.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >4.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 4</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-0.44400001</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-0.444</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-0.44440001</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >4.00000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >5.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >7.33300018</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >7.33300018</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >7.333</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >4.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >4.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >4.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >3.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >2.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >17.33300018</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >17.33300018</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >17.333</value>
</preset>
<preset name="Preset 5" number="5" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.22398700</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >94.00043488</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >94.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >5.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 5</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-4.00000000</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-4.000</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-4.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >4.00000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >7.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >26.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >26.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >26.000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >16.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >16.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >16.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >9.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >5.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >-1.33299994</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >-1.33299994</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >-1.333</value>
</preset>
<preset name="Preset 6" number="6" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.24541400</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >108.99982452</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >109.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >6.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 6</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-9.33300018</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-9.333</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-9.33300018</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >2.00000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >26.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >26.00000000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >26.000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >16.00000000</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >16.000</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >16.00000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >4.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.44440001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.44400001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.444</value>
</preset>
<preset name="Preset 7" number="7" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.52976501</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >777.00048828</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >777.001</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >7.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 7</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-2.22199988</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-2.222</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-2.22199988</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >0.75000000</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >1.00000000</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >2.66669989</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >2.66700006</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >2.667</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >3.77800012</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >3.778</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >3.77780008</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.00000000</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >0.50000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.44440001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.44400001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.444</value>
</preset>
<preset name="Preset 8" number="8" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.42057419</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >365.45953369</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >365.460</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >8.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 8</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="1" >-0.44400001</value>
<value id="{19817529-3f8b-44d0-9a9a-67d17b4b37e7}" mode="4" >-0.444</value>
<value id="{22c04b50-69c8-4d1e-bd32-2681a17bf37c}" mode="1" >-0.44400001</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="1" >300.00000000</value>
<value id="{6043e5fb-a628-4042-86fd-70a7c77c775a}" mode="4" >300.000</value>
<value id="{300e441a-2169-4b87-8eac-e6b4b1963e0f}" mode="1" >2.29999995</value>
<value id="{4ccc97ef-2ce5-465c-bf12-0f2cfebd1ca7}" mode="1" >3.17000008</value>
<value id="{b7efd329-6510-45a9-94f0-78a54b87fff8}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="1" >0.50000000</value>
<value id="{b2fc8a45-cd01-4b05-86d9-02f362081001}" mode="4" >0.500</value>
<value id="{e5ffeffc-7a8c-4ebf-98d2-f9ce13cb903d}" mode="1" >1.77779996</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="1" >1.77800000</value>
<value id="{bca63915-625a-402d-bd80-8f18abc114ad}" mode="4" >1.778</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="1" >2.22199988</value>
<value id="{97a069e0-3849-4942-ac00-0ac762893744}" mode="4" >2.222</value>
<value id="{f663bfda-6700-47d6-b0cf-b54aedc6b2a9}" mode="1" >2.22219992</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="1" >0.50000000</value>
<value id="{0811f410-5216-48ad-ae60-0a1f122f28e7}" mode="4" >0.500</value>
<value id="{85ae5c05-d87f-428f-8137-43dcd6a3b478}" mode="1" >0.50000000</value>
<value id="{9d38f46c-5c31-4fc1-acf7-fe37a4a69dfe}" mode="1" >1.17499995</value>
<value id="{b26bd75c-d565-4767-b55d-fe88c5039ef7}" mode="1" >4.36999989</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="1" >300.00000000</value>
<value id="{d02c396b-85ed-4972-b83f-7ef7a2255ea7}" mode="4" >300.000</value>
<value id="{6ad05378-e543-444d-86f0-d8f3f0d31cbb}" mode="1" >0.44440001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="1" >0.44400001</value>
<value id="{f4ccbe4b-c888-49c9-9139-69f14cb57215}" mode="4" >0.444</value>
</preset>
</bsbPresets>
