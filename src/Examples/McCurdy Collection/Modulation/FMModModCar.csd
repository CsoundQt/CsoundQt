; Written by Iain McCurdy, 2008


; Modified for QuteCsound by René, November 2010
; Tested on Ubuntu 10.04 with csound-double cvs August 2010 and QuteCsound svn rev 733

; Notes on modifications from original csd:
; Add table(s) for exp slider
; Instrument 1 is activated by MIDI and by the GUI
; Removed presets (included in QuteCsound)
; Cannot display more than one space in Label, so can't display the schematic shown below:

  ; FM Synthesis: Modulator->Modulator->Carrier
  ; ---------------------------------------------
  ; +-----+
  ; |Mod.1|
  ; +--+--+
  ; |
  ; +--+--+
  ; |Mod.2|
  ; +--+--+
  ; |
  ; +--+--+
  ; |Car. |
  ; +--+--+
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

    index1@global:k = chnget:k("Modulation_Index_1")
    index2@global:k = chnget:k("Modulation_Index_2")

    carRatio@global:k  = chnget:k("Carrier_Frequency")
    mod1Ratio@global:k = chnget:k("Modulator1_Frequency")
    mod2Ratio@global:k = chnget:k("Modulator2_Frequency")

    carAmp@global:k = chnget:k("Carrier_Amplitude")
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

  ; Portamento time (to be applied to k-rate variables in order to implement damping)
  porttime:i  = .02
  porttime2:k = linseg(0, .001, porttime, 1, porttime)  ; Final variable will ramp up

  basefreq2 = portk(basefreq2, porttime2)  ; Portamento applied
  index12:k = portk(index1, porttime2)     ; Portamento applied
  index22:k = portk(index2, porttime2)     ; Portamento applied
  carAmp2   = portk(carAmp2, porttime2)    ; Portamento applied

  ; Calcualate the peak deviation of the modulator from the values given for base
  ; frequency and the index of modulation
  peakdeviation1:k = basefreq2 * index12
  ; Calcualate the peak deviation of the modulator from the values given for base
  ; frequency and the index of modulation
  peakdeviation2:k = basefreq2 * index22

  antiClick:a = linsegr(0, 0.001, 1, 0.01, 0)  ; Anti click envelope

  ; Output  opcode amplitude          |     frequency      | function_table
  ; Define the modulator waveform
  modulator1:a = oscili(peakdeviation1, basefreq2 * mod1Ratio, sine)
  ; Define the modulator waveform
  modulator2:a = oscili(peakdeviation2, (basefreq2 * mod2Ratio) + modulator1, sine)
  ; Define the carrier waveform (note how its frequency is modulated (through addition) by
  ; the audio output of the modulator waveform)
  carrier:a = oscili(carAmp2*antiClick, (basefreq2 * carRatio) + modulator2, sine)
  ; Send the audio output of the carrier waveform *only* to the outputs
  out(carrier, carrier)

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
 <x>413</x>
 <y>238</y>
 <width>915</width>
 <height>410</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>2</x>
  <y>2</y>
  <width>512</width>
  <height>400</height>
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
  <objectName>b5732</objectName>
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
  <objectName>Carrier_Amplitude</objectName>
  <x>448</x>
  <y>328</y>
  <width>60</width>
  <height>30</height>
  <uuid>{745d6bee-b951-4a03-9fe8-9e10d5ae4556}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.600</label>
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
  <x>8</x>
  <y>310.5</y>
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
  <value>0.60000002</value>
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
  <y>328</y>
  <width>180</width>
  <height>30</height>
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
  <x>27</x>
  <y>200</y>
  <width>358</width>
  <height>83</height>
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
  <x>127</x>
  <y>202</y>
  <width>32</width>
  <height>46</height>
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
  <x>43</x>
  <y>212</y>
  <width>80</width>
  <height>28</height>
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
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>Modulator1_Frequency</objectName>
  <x>166</x>
  <y>212</y>
  <width>80</width>
  <height>28</height>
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
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>166</x>
  <y>241</y>
  <width>70</width>
  <height>50</height>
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
  <x>43</x>
  <y>241</y>
  <width>70</width>
  <height>50</height>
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
  <x>8</x>
  <y>86</y>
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
  <x>8</x>
  <y>68.5</y>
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
  <x>448</x>
  <y>86</y>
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
  <x>8</x>
  <y>129</y>
  <width>180</width>
  <height>30</height>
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
  <x>8</x>
  <y>111.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>100.00000000</maximum>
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
  <objectName>Modulation_Index_2</objectName>
  <x>448</x>
  <y>171</y>
  <width>60</width>
  <height>30</height>
  <uuid>{c03c8ac7-b287-4328-8e07-bbf81f16291a}</uuid>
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
  <x>8</x>
  <y>153.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{9e41022a-6d97-415e-82ef-dafd223f6de8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>100.00000000</maximum>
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
  <x>8</x>
  <y>171</y>
  <width>180</width>
  <height>30</height>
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
  <x>290</x>
  <y>241</y>
  <width>70</width>
  <height>50</height>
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
  <x>290</x>
  <y>212</y>
  <width>80</width>
  <height>28</height>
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
  <maximum>20</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>251</x>
  <y>202</y>
  <width>32</width>
  <height>46</height>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Peak_Dev_1</objectName>
  <x>444</x>
  <y>210</y>
  <width>60</width>
  <height>28</height>
  <uuid>{bde34782-49c0-47e9-a5bb-1151657e6610}</uuid>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Peak_Dev_2</objectName>
  <x>444</x>
  <y>242</y>
  <width>60</width>
  <height>28</height>
  <uuid>{f81f2df4-7205-480a-87e3-6d851d08312b}</uuid>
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
  <x>375</x>
  <y>212</y>
  <width>80</width>
  <height>38</height>
  <uuid>{72e281e6-31e1-429b-8e9b-fddb7a4b7809}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>P. Dev. 1</label>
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
  <x>375</x>
  <y>243</y>
  <width>80</width>
  <height>38</height>
  <uuid>{c9bd7c94-edba-4166-8960-1821efe2e88d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>P. Dev. 2</label>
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
  <x>8</x>
  <y>356</y>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>_GetPresetName</objectName>
  <x>187</x>
  <y>360</y>
  <width>110</width>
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
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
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
  <x>514</x>
  <y>2</y>
  <width>386</width>
  <height>400</height>
  <uuid>{d4bdb5ce-87d8-4c8c-9c64-40ec2eed6f5a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label># FM Synthesis
--------------------

### Modulator->Modulator->Carrier

------------------

This three oscillator algorithm has the audio output of a modulator modulating the frequency of a second modulator, the audio output of which modulates the frequency of a carrier.
The modulation index control for modulator 2, as well as controlling the amount of influence modulator 2 has on the carrier, inevitably also governs the influence modulator 1 has on the carrier.
This type of arrangement is capable of generating extremely complex and sometimes chaotic spectra therefore care and subtlety are probably needed.
Note that 'Modulation Index 1' is also controllable from the number box beneath the slider. This is included to permit fine and precise control of this parameter.
Some of the presets in this example demonstrate the more extreme and strident spectra possible with this FM algorithm.
When the 'On/Off' switch is off the instrument can be played from MIDI.</label>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Modulation_Index_1</objectName>
  <x>447</x>
  <y>127</y>
  <width>60</width>
  <height>25</height>
  <uuid>{77159a2b-6e7d-40c4-b46c-670447e8b46a}</uuid>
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
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>_SetPresetIndex</objectName>
  <x>124</x>
  <y>360</y>
  <width>62</width>
  <height>29</height>
  <uuid>{83cb76ab-986e-4d11-bd7f-6db0cba83113}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>0.00000000</value>
  <resolution>1.00000000</resolution>
  <minimum>0.00000000</minimum>
  <maximum>7.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <randomizable group="0">false</randomizable>
  <mouseControl act="continuous"/>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Init" number="0" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >1.00000000</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.23295900</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >99.99994659</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >100.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >3.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >3.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >3.000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >3.00000000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >3.000</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >3.00000000</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.00000000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >99.99994659</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >100.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >99.99994659</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >100.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 1</value>
</preset>
<preset name="Preset 1" number="1" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >8.98519993</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.26172400</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >122.00006866</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >122.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >18.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >18.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >18.000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >4.67530012</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >4.675</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >4.67530012</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.00360000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >122.00006866</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >122.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >122.00006866</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >122.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Init</value>
</preset>
<preset name="Preset 2" number="2" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >0.99919999</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.18132000</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >69.99961090</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >70.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >0.00070000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >0.00070000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >0.001</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >17.14299965</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >17.143</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >17.14299965</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.00000000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >69.99961090</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >70.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >69.99961090</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >70.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >2.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 1</value>
</preset>
<preset name="Preset 3" number="3" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >1.00000000</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.75259250</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >3622.00048828</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >3622.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >74.80519867</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >74.80519867</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >74.805</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >74.80000305</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >74.800</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >74.80000305</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >2.00000000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >3622.00048828</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >3622.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >3622.00048828</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >3622.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >2.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 1</value>
</preset>
<preset name="Preset 4" number="4" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >4.00000000</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.21115001</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >85.99971771</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >86.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >100.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >100.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >100.000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >5.71430016</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >5.714</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >5.71430016</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.00100005</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >85.99971771</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >86.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >85.99971771</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >86.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >3.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 3</value>
</preset>
<preset name="Preset 5" number="5" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >1.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >1.30009997</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.37726951</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >271.00033569</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >271.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >1.29999995</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >1.29999995</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >1.300</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >4.00000000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >4.000</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >4.00000000</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >1.29999995</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >271.00033569</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >271.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >271.00033569</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >271.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >4.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 4</value>
</preset>
<preset name="Preset 6" number="6" recalled="2026-12-16T00:56:35Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >15.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >14.00000000</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.17926300</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >69.00029755</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >69.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >31.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >31.00000000</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >31.000</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >3.11689997</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >3.117</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >3.11689997</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >13.00000000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >69.00029755</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >69.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >69.00029755</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >69.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Init</value>
</preset>
<preset name="Preset 7" number="7" recalled="2026-12-16T00:56:34Z" >
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="1" >0.00000000</value>
<value id="{24979132-c53f-4414-ac6b-6b4f503ecfe8}" mode="4" >0</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="1" >0.60000002</value>
<value id="{745d6bee-b951-4a03-9fe8-9e10d5ae4556}" mode="4" >0.600</value>
<value id="{06814721-6151-4baa-84e2-8f39843b07a4}" mode="1" >0.60000002</value>
<value id="{6f8fc775-201d-40f9-931b-687c9b3ef417}" mode="1" >15.00000000</value>
<value id="{fd4b783c-f008-4a1c-b2e6-50340aad9093}" mode="1" >12.97229958</value>
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.22243200</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >93.00016785</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >93.000</value>
<value id="{9cf53cef-488f-4075-b87f-dc2c3e6a21e6}" mode="1" >1.29869998</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="1" >1.29869998</value>
<value id="{c80205fb-7ad4-4b4e-878c-8bf7bf8737c0}" mode="4" >1.299</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="1" >4.15579987</value>
<value id="{c03c8ac7-b287-4328-8e07-bbf81f16291a}" mode="4" >4.156</value>
<value id="{9e41022a-6d97-415e-82ef-dafd223f6de8}" mode="1" >4.15579987</value>
<value id="{4613a393-76fd-495c-8e3b-95f1257e8326}" mode="1" >13.00000000</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="1" >93.00016785</value>
<value id="{bde34782-49c0-47e9-a5bb-1151657e6610}" mode="4" >93.000</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="1" >93.00016785</value>
<value id="{f81f2df4-7205-480a-87e3-6d851d08312b}" mode="4" >93.000</value>
<value id="{dace86e6-2bd1-4e11-8230-036973772d8f}" mode="1" >4.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="1" >0.00000000</value>
<value id="{f21d8bf3-cad5-40b6-ac3f-bbdcbe8f2a57}" mode="4" >Preset 4</value>
</preset>
</bsbPresets>
