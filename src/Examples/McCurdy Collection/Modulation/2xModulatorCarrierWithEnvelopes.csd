; Written by Iain McCurdy, 2006

; Notes on modifications from original csd:
; Add table(s) for exp slider
; Instrument 1 is activated by MIDI and by the GUI
; Removed presets (included in QuteCsound)
; Cannot display more than one space in Label, so can't display the schematic shown below:

; 2 Modulators and a carrier fm synthesis algorithm
; -------------------------------------------------

; +-------------+   +-------------+
; |    oscil    |   |    oscil    |
; |(modulator 1)|   |(modulator 2)|
; +-----+-------+   +-----+-------+
; |                 |
; |                 |
; +---------+-------+
; |
; |
; +-----+-----+
; |   oscil   |
; | (carrier) |
; +-----+-----+
; |
; |
; Out


<CsoundSynthesizer>

<CsOptions>
--midi-key-oct=4 --midi-velocity-amp=5

</CsOptions>
<CsInstruments>
sr = 44100  ; Sample rate
ksmps = 10  ; Number of audio samples in each control cycle
nchnls = 2  ; Number of channels (2=stereo)
0dbfs = 1   ; Maximum amplitude regardless of bit depth


; Function table that stores a single cycle of a sine wave
sine@global:i = ftgen(0, 0, 4096, 10, 1)
exp20000@global:i = ftgen(0, 0, 129, -25, 0, 20.0, 128, 20000.0)  ; Tables for exp slider


instr 10  ; GUI
  if metro(10) == 1 then
    basefreq2:k = chnget:k("Base_Frequency")
    basefreq@global:k = tablei(basefreq2, exp20000, 1)
    chnset(basefreq, "Base_Frequency_Value")

    index@global:k  = chnget:k("Modulation_Index_1")
    index2@global:k = chnget:k("Modulation_Index_2")

    carRatio@global:k  = chnget:k("Carrier_Frequency")
    modRatio@global:k  = chnget:k("Modulator1_Frequency")
    modRatio2@global:k = chnget:k("Modulator2_Frequency")

    carAmp@global:k = chnget:k("Carrier_Amplitude")

    ndxatt@global:k  = chnget:k("Index1_Attack")
    ndxdec@global:k  = chnget:k("Index1_Decay")
    ndxslev@global:k = chnget:k("Index1_Sustain")
    ndxrel@global:k  = chnget:k("Index1_Release")
    ndxdel@global:k  = chnget:k("Index1_Delay")

    ndxatt2@global:k  = chnget:k("Index2_Attack")
    ndxdec2@global:k  = chnget:k("Index2_Decay")
    ndxslev2@global:k = chnget:k("Index2_Sustain")
    ndxrel2@global:k  = chnget:k("Index2_Release")
    ndxdel2@global:k  = chnget:k("Index2_Delay")

    ampatt@global:k  = chnget:k("Amp_Attack")
    ampdec@global:k  = chnget:k("Amp_Decay")
    ampslev@global:k = chnget:k("Amp_Sustain")
    amprel@global:k  = chnget:k("Amp_Release")
    ampdel@global:k  = chnget:k("Amp_Delay")
  endif
endin

instr 1            ; Fm instrument
  if p4 != 0 then  ; MIDI
    oct:i = p4     ; Read oct value from MIDI input
    amp:i = p5     ; READ midi-velocity-amp FROM MIDI INPUT
    ; Set amplitude to received p5 (i.e. MIDI velocity) multiplied by slider
    ; "carrier_amplitude"
    carAmp2:k = amp * carAmp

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
  else                    ; GUI
    basefreq2 = basefreq  ; Set fundemental from GUI slider "base_frequency"
    carAmp2   = carAmp    ; SET kamp TO SLIDER VALUE "Carrier_Amplitude"
  endif

  ; Create a variable function that rapidly ramps up to a set value
  porttime:k = linseg(0, 0.001, 0.02)
  basefreq2  = portk(basefreq2, porttime)

  ; Line segment envelope with MIDI release mechanism
  ndxenv:k = madsr(i(ndxatt), i(ndxdec), i(ndxslev) + .0000001, i(ndxrel), i(ndxdel))
  ; Line segment envelope with MIDI release mechanism
  ndxenv2:k = madsr(i(ndxatt2), i(ndxdec2), i(ndxslev2) + .0000001, i(ndxrel2), i(ndxdel2))
  peakdeviation:k = basefreq2 * index * ndxenv  ; Derive peak deviation for modulator 1
  ; Derive peak deviation for modulator 1
  peakdeviation2:k = basefreq2 * index2 * ndxenv2
  modulator:a = oscili(peakdeviation, basefreq2 * modRatio, sine)  ; Create modulator 1
  ; Create modulator 2
  modulator2:a = oscili(peakdeviation2, basefreq2 * modRatio2, sine)
  ; Exponential segment envelope with MIDI release mechanism
  ampenv:a = mxadsr(i(ampatt), i(ampdec), i(ampslev) + .0000001, i(amprel), i(ampdel))
  ; Create carrier (add modulator outputs to frequency input)
  carrier:a = oscili(carAmp2 * ampenv, (basefreq2 * carRatio) + modulator + modulator2, sine)
  out(carrier, carrier)  ; Send audio to outputs
endin

instr 2  ; Init
  ; Opcode  destination  |   value
  chnset(0.4035705, "Base_Frequency")  ; 325 Hz

  chnset(5.0,   "Modulation_Index_1")
  chnset(0.702, "Modulation_Index_2")

  chnset(1.0,    "Carrier_Frequency")
  chnset(1.377,  "Modulator1_Frequency")
  chnset(1.3853, "Modulator2_Frequency")

  chnset(0.8, "Carrier_Amplitude")

  chnset(0.002, "Index1_Attack")
  chnset(3.0,   "Index1_Decay")
  chnset(0.0,   "Index1_Sustain")
  chnset(0.5,   "Index1_Release")
  chnset(0.0,   "Index1_Delay")

  chnset(0.002, "Index2_Attack")
  chnset(3.0,   "Index2_Decay")
  chnset(0.0,   "Index2_Sustain")
  chnset(0.5,   "Index2_Release")
  chnset(0.0,   "Index2_Delay")

  chnset(0.002, "Amp_Attack")
  chnset(7.0,   "Amp_Decay")
  chnset(0.0,   "Amp_Sustain")
  chnset(0.5,   "Amp_Release")
  chnset(0.0,   "Amp_Delay")
endin
</CsInstruments>
<CsScore>
; Instr | start | duration
i 10 0 3600  ; GUI
; Init
i 2 0.1 0  ; Init
</CsScore>
</CsoundSynthesizer>







<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>460</x>
 <y>196</y>
 <width>774</width>
 <height>620</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>1.8327</x>
  <y>1.8327</y>
  <width>512.2496</width>
  <height>617.6319</height>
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
  <objectName>b1214</objectName>
  <x>8.2473</x>
  <y>9.1637</y>
  <width>123.7097</width>
  <height>30.2401</height>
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
  <objectName>Carrier_Amplitude</objectName>
  <x>448.1039</x>
  <y>291.405</y>
  <width>59.5639</width>
  <height>30.2401</height>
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
  <objectName>Carrier_Amplitude</objectName>
  <x>8.2473</x>
  <y>271.2449</y>
  <width>500.3369</width>
  <height>15.5783</height>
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
  <value>0.80000000</value>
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
  <x>8.2473</x>
  <y>291.405</y>
  <width>179.6081</width>
  <height>30.2401</height>
  <uuid>{c6d7165c-6730-426f-b293-52b411bc73cf}</uuid>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>75.1422</x>
  <y>182.3572</y>
  <width>358.2998</width>
  <height>83.3895</height>
  <uuid>{53a95371-23f7-4d54-a6c6-63bbabdb388d}</uuid>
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
  <x>174.1099</x>
  <y>184.1899</y>
  <width>32.0729</width>
  <height>45.8184</height>
  <uuid>{81ded06c-d53f-4a6d-a597-5f1b68b18042}</uuid>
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
  <objectName>Carrier_Frequency</objectName>
  <x>95.3023</x>
  <y>194.27</y>
  <width>69.644</width>
  <height>28.4074</height>
  <uuid>{6f8fc775-201d-40f9-931b-687c9b3ef417}</uuid>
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
  <maximum>8</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Modulator1_Frequency</objectName>
  <x>218.0956</x>
  <y>194.27</y>
  <width>69.644</width>
  <height>28.4074</height>
  <uuid>{fd4b783c-f008-4a1c-b2e6-50340aad9093}</uuid>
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
  <maximum>8</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1.377</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>218.0956</x>
  <y>222.6774</y>
  <width>69.644</width>
  <height>50.4002</height>
  <uuid>{d7a84933-3d3a-4adf-8289-84a4413362a7}</uuid>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>95.3023</x>
  <y>222.6774</y>
  <width>69.644</width>
  <height>50.4002</height>
  <uuid>{7723878b-fcac-4444-84a2-a4ba87008431}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Carrier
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
  <x>8.2473</x>
  <y>103.5496</y>
  <width>179.6081</width>
  <height>30.2401</height>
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
  <x>8.2473</x>
  <y>84.3058</y>
  <width>500.3369</width>
  <height>15.5783</height>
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
  <value>0.40357050</value>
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
  <x>448.1039</x>
  <y>103.5496</y>
  <width>59.5639</width>
  <height>30.2401</height>
  <uuid>{3be43919-ad18-4aef-b554-03c4b4d991c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>325.000</label>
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
  <x>8.2473</x>
  <y>146.6189</y>
  <width>179.6081</width>
  <height>30.2401</height>
  <uuid>{0c691576-66a5-4aa6-a82c-48f930da9708}</uuid>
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
  <x>8.2473</x>
  <y>127.3751</y>
  <width>243.7539</width>
  <height>15.5783</height>
  <uuid>{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>20.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>5.00000000</value>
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
  <x>8.2473</x>
  <y>318.896</y>
  <width>500.3369</width>
  <height>96.2186</height>
  <uuid>{edbaff47-a52a-4733-801b-10e207571428}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Index 1 Envelope</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index1_Attack</objectName>
  <x>188.7718</x>
  <y>329.8924</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{7020c475-84e1-497d-abcc-1651846cd081}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00500000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00200000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>176.859</x>
  <y>373.8781</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{2bc5a26f-6ed1-497f-9cc9-372067fc74a0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Attack</label>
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
  <x>227.2592</x>
  <y>373.8781</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{738e097b-25dd-4f34-8279-6c7e03e83210}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Decay</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index1_Decay</objectName>
  <x>239.172</x>
  <y>329.8924</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{a92eed39-9f56-4cb4-bb3d-20f8c9ab692e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>277.6595</x>
  <y>372.9617</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{7fb72d6d-f804-4eed-8eec-03489eef4f54}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Sustain</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index1_Sustain</objectName>
  <x>289.5722</x>
  <y>328.9761</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{1256d78b-64b4-4a33-b1a2-c6e147788a64}</uuid>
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
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>328.9761</x>
  <y>372.9617</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{84305d1c-9695-47f1-8536-0be4b8783ca7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Release</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index1_Release</objectName>
  <x>340.8888</x>
  <y>328.9761</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{bd1488b8-dfc0-48f8-80db-21f899f3408a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.50000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>380.2927</x>
  <y>372.9617</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{70fbe521-a69d-45de-b056-52358ef4539f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Delay</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index1_Delay</objectName>
  <x>392.2054</x>
  <y>328.9761</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{ad8b5897-aaca-485d-b0f4-12723d84012a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8.2473</x>
  <y>516.8315</y>
  <width>500.3369</width>
  <height>96.2186</height>
  <uuid>{ebccfe0c-c88a-475f-8960-eb0c68dc0465}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Amplitude Envelope</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Amp_Delay</objectName>
  <x>392.2054</x>
  <y>525.0788</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{ba22dd34-221f-4885-be63-0227b478280f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>380.2927</x>
  <y>569.0644</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{cd2e5022-9b80-4261-b2cf-1327ea35b419}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Delay</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Amp_Release</objectName>
  <x>340.8888</x>
  <y>525.0788</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{f94fee0f-a85f-49bc-92bb-1b449b5524b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.50000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>328.9761</x>
  <y>569.0644</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{da15df18-48b8-43ab-a879-b4da10429f3a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Release</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Amp_Sustain</objectName>
  <x>289.5722</x>
  <y>525.0788</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{a629f388-497b-45cd-a7d6-232a4699a56c}</uuid>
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
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>277.6595</x>
  <y>569.0644</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{c109df79-b140-4292-bbb1-ae448090e932}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Sustain</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Amp_Decay</objectName>
  <x>239.172</x>
  <y>525.9952</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{d9a06f46-e411-492d-9402-3cb584ef32c4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>7.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>227.2592</x>
  <y>569.9808</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{eefade2c-bcf8-4fa7-83bd-e4d449daf2cd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Decay</label>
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
  <x>176.859</x>
  <y>569.9808</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{ccdc65d8-5b7e-4745-96ef-5bb738bc55f3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Attack</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Amp_Attack</objectName>
  <x>188.7718</x>
  <y>525.9952</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{5971a2e0-a072-46fb-ba71-f5cf75fb8e71}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00100000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00200000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Modulation_Index_1</objectName>
  <x>197.9355</x>
  <y>146.6189</y>
  <width>59.5639</width>
  <height>30.2401</height>
  <uuid>{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>5.000</label>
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
  <x>448.1039</x>
  <y>146.6189</y>
  <width>59.5639</width>
  <height>30.2401</height>
  <uuid>{c03c8ac7-b287-4328-8e07-bbf81f16291a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.702</label>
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
  <x>258.4157</x>
  <y>127.3751</y>
  <width>250.1684</width>
  <height>15.5783</height>
  <uuid>{9e41022a-6d97-415e-82ef-dafd223f6de8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>20.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.70200000</value>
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
  <x>258.4157</x>
  <y>146.6189</y>
  <width>179.6081</width>
  <height>30.2401</height>
  <uuid>{dd30e1bc-c2a4-4d61-8df6-fafe394c7687}</uuid>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>341.8052</x>
  <y>222.6774</y>
  <width>69.644</width>
  <height>50.4002</height>
  <uuid>{a41c9bd7-bf11-4aeb-99d0-39e0949d0da0}</uuid>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Modulator2_Frequency</objectName>
  <x>341.8052</x>
  <y>194.27</y>
  <width>69.644</width>
  <height>28.4074</height>
  <uuid>{4613a393-76fd-495c-8e3b-95f1257e8326}</uuid>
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
  <maximum>8</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1.3853</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>297.8196</x>
  <y>184.1899</y>
  <width>32.0729</width>
  <height>45.8184</height>
  <uuid>{42146cc9-014a-446b-94e1-296f9c3f8fdb}</uuid>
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
  <x>8.2473</x>
  <y>417.8638</y>
  <width>500.3369</width>
  <height>96.2186</height>
  <uuid>{2b908e19-7b7a-4099-abf4-3e060fa656e4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Index 2 Envelope</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index2_Attack</objectName>
  <x>188.7718</x>
  <y>427.9438</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{70c1e395-5dc8-42c3-923c-7b6b04588cf5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00500000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00200000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>176.859</x>
  <y>471.9295</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{d284520a-164a-4154-8970-243ef73a20c4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Attack</label>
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
  <x>227.2592</x>
  <y>471.9295</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{2ff653e2-2cda-4b35-a23d-fd4e5a930335}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Decay</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index2_Decay</objectName>
  <x>239.172</x>
  <y>427.9438</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{be98d863-e324-4d93-9707-37e2a0cfa0a4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>277.6595</x>
  <y>471.0131</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{1ffb88b9-70cb-4cfe-843b-1770af84f0d4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Sustain</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index2_Sustain</objectName>
  <x>289.5722</x>
  <y>427.0274</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{ce5c7dd7-4e42-4a83-a5eb-5038b38c32f8}</uuid>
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
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>328.9761</x>
  <y>471.0131</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{8d6e0855-4fdb-4515-a62e-766fe44774bd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Release</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index2_Release</objectName>
  <x>340.8888</x>
  <y>427.0274</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{e1c1697e-7895-4abd-b00d-f793cb7c156a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>15.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.50000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>380.2927</x>
  <y>471.0131</y>
  <width>69.644</width>
  <height>31.1565</height>
  <uuid>{df3ad43d-3389-4e0a-bfee-f056a7f9f6a3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Delay</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Index2_Delay</objectName>
  <x>392.2054</x>
  <y>427.0274</y>
  <width>44.902</width>
  <height>44.902</height>
  <uuid>{33e5ac1d-ccdb-4c7b-ae3f-1193d7c9cae3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>8.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#ffff00</color>
  <textcolor>#ffff00</textcolor>
  <backgroundColor>#6c6c00</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#ffff00</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>516.8315</x>
  <y>2.7491</y>
  <width>347.3034</width>
  <height>614.8828</height>
  <uuid>{83d181cd-786c-4fb4-8a58-cd73850512b0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># FM Synthesis
--------------------

### 2 Modulators->Carrier with envelopes

------------------

As we introduce more oscillators into the FM algorithm (either as modulators or carriers) more complex modulations are possible. Spectral possibilties also increase although control of discord in the timbre becomes more of an issue.
A simple algorithm using three oscillators is that of a carrier's frequency being modulated by the audio output of two modulators simulataneously.
If the ratios of the two modulators are offset slightly a dramatic spectral modulation is heard simular to the effect of lowpass filter with its cutoff modulated by an LFO.
Another approach is to give the envelope of one of modulators a very short percussive nature in order that it reflects the immediate attack of a sound such as the sound of a mallet striking a resonating object the 2nd modulator can be used to create the spectrum of the sustain portion or the main body of the sound.
Some presets are provided - first click on 'load bank' in order to access them.
This example is also playable from a MIDI keyboard if 'MIDI' is chosen.</label>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <color>#fafafa</color>
  <bgcolor mode="background">#2f3f86</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Preset 1" number="0" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.80000001</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.800</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.80000001</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >1.34480000</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.40357050</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >324.99987793</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >325.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >10.88000011</value>
<value id="{7020c475-84e1-497d-abcc-1651846cd081}" mode="1" >0.00500000</value>
<value id="{39ac87aa-d118-4cee-98a5-30005f1b85b9}" mode="1" >0.00500000</value>
<value id="{39ac87aa-d118-4cee-98a5-30005f1b85b9}" mode="4" >0.005</value>
<value id="{e4a41d1d-7b92-4910-a33f-0505d9b85493}" mode="1" >3.00000000</value>
<value id="{e4a41d1d-7b92-4910-a33f-0505d9b85493}" mode="4" >3.000</value>
<value id="{a92eed39-9f56-4cb4-bb3d-20f8c9ab692e}" mode="1" >3.00000000</value>
<value id="{c44e6e8e-a319-4ad7-936f-1dbad8fe5d88}" mode="1" >0.00000000</value>
<value id="{c44e6e8e-a319-4ad7-936f-1dbad8fe5d88}" mode="4" >0.000</value>
<value id="{1256d78b-64b4-4a33-b1a2-c6e147788a64}" mode="1" >0.00000000</value>
<value id="{aede005f-af85-4a2e-826f-3b03c1a663a7}" mode="1" >2.70000005</value>
<value id="{aede005f-af85-4a2e-826f-3b03c1a663a7}" mode="4" >2.700</value>
<value id="{bd1488b8-dfc0-48f8-80db-21f899f3408a}" mode="1" >2.70000005</value>
<value id="{80742be8-4ca4-4e7c-b845-5e6f911ce892}" mode="1" >0.00000000</value>
<value id="{80742be8-4ca4-4e7c-b845-5e6f911ce892}" mode="4" >0.000</value>
<value id="{ad8b5897-aaca-485d-b0f4-12723d84012a}" mode="1" >0.00000000</value>
<value id="{ba22dd34-221f-4885-be63-0227b478280f}" mode="1" >0.00000000</value>
<value id="{0ae5e1b4-46bc-456b-a7b6-d91b2d4196f9}" mode="1" >0.00000000</value>
<value id="{0ae5e1b4-46bc-456b-a7b6-d91b2d4196f9}" mode="4" >0.000</value>
<value id="{f94fee0f-a85f-49bc-92bb-1b449b5524b8}" mode="1" >5.40000010</value>
<value id="{ab141074-a7d2-4397-9da2-71162ac152c2}" mode="1" >5.40000010</value>
<value id="{ab141074-a7d2-4397-9da2-71162ac152c2}" mode="4" >5.400</value>
<value id="{a629f388-497b-45cd-a7d6-232a4699a56c}" mode="1" >0.93000001</value>
<value id="{ad993d2c-666e-4e49-8edc-b890b66c4b6a}" mode="1" >0.93000001</value>
<value id="{ad993d2c-666e-4e49-8edc-b890b66c4b6a}" mode="4" >0.930</value>
<value id="{d9a06f46-e411-492d-9402-3cb584ef32c4}" mode="1" >7.00000000</value>
<value id="{d366e403-6bae-49e9-90b7-920e1ff2e8f0}" mode="1" >7.00000000</value>
<value id="{d366e403-6bae-49e9-90b7-920e1ff2e8f0}" mode="4" >7.000</value>
<value id="{a8c5f4b0-7281-4c50-af8d-28fde5ff3d72}" mode="1" >0.72091001</value>
<value id="{a8c5f4b0-7281-4c50-af8d-28fde5ff3d72}" mode="4" >0.721</value>
<value id="{5971a2e0-a072-46fb-ba71-f5cf75fb8e71}" mode="1" >0.72091001</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >10.88000011</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >10.880</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >3.83999991</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >3.840</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >3.83999991</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.38530004</value>
<value id="{70c1e395-5dc8-42c3-923c-7b6b04588cf5}" mode="1" >0.24484999</value>
<value id="{73bb721b-c83a-4160-8f97-b42f630f0a22}" mode="1" >0.24484999</value>
<value id="{73bb721b-c83a-4160-8f97-b42f630f0a22}" mode="4" >0.245</value>
<value id="{3442268c-7bc6-453c-bbcd-1f7905129062}" mode="1" >3.00000000</value>
<value id="{3442268c-7bc6-453c-bbcd-1f7905129062}" mode="4" >3.000</value>
<value id="{be98d863-e324-4d93-9707-37e2a0cfa0a4}" mode="1" >3.00000000</value>
<value id="{f40d9c14-a210-42bc-b14d-aadfd20aef98}" mode="1" >0.97000003</value>
<value id="{f40d9c14-a210-42bc-b14d-aadfd20aef98}" mode="4" >0.970</value>
<value id="{ce5c7dd7-4e42-4a83-a5eb-5038b38c32f8}" mode="1" >0.97000003</value>
<value id="{46dd58b4-4123-45d0-a987-2dd91b62fd7d}" mode="1" >2.54999995</value>
<value id="{46dd58b4-4123-45d0-a987-2dd91b62fd7d}" mode="4" >2.550</value>
<value id="{e1c1697e-7895-4abd-b00d-f793cb7c156a}" mode="1" >2.54999995</value>
<value id="{3fcd62b4-c140-44ee-9c42-8fdb4d4f2a93}" mode="1" >0.00000000</value>
<value id="{3fcd62b4-c140-44ee-9c42-8fdb4d4f2a93}" mode="4" >0.000</value>
<value id="{33e5ac1d-ccdb-4c7b-ae3f-1193d7c9cae3}" mode="1" >0.00000000</value>
</preset>
</bsbPresets>
