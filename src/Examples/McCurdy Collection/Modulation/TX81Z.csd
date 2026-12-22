; Written by Iain McCurdy, 2009


; Modified for QuteCsound by René, November 2010
; Tested on Ubuntu 10.04 with csound-double cvs August 2010 and QuteCsound svn rev 733

; Notes on modifications from original csd:
  ; Use midi cc embeded in QuteCsound

; my flags on Ubuntu: -odac -b1024 -B2048 -+rtaudio=alsa -+rtmidi=alsa -Ma -m0
<CsoundSynthesizer>
<CsOptions>
--midi-key-oct=4 
--midi-velocity-amp=5
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>


sine@global:i = ftgen(0, 0, 1024, 10, 1)
twopeaks@global:i = ftgen(0, 0, 1024, 1, "twopeaks.aiff", 0, 0, 0)
fwavblnk@global:i = ftgen(0, 0, 1024, 1, "fwavblnk.aiff", 0, 0, 0)


instr 10  ; GUI
  trig:k = metro(10)
  if (trig == 1) then
    amp@global:k = chnget:k("Amplitude")
    c1@global:k = chnget:k("Control_1")
    c2@global:k = chnget:k("Control_2")
    vdepth@global:k = chnget:k("Vibrato_Depth")
    vrate@global:k = chnget:k("Vibrato_Rate")

    preset@global:k = chnget:k("Preset")
  endif
endin

instr 1  ; Tx81z instrument
  oct:i = p4
  ; Pitch bend information is read
  ; Pitch bend range in semitones (will be defined further later) - suggestion - this
  ; could be controlled by a counter
  semitoneBendRange:i = 2
  min:i = 0  ; Equilibrium position
  ; Max pitch displacement (in oct format)
  max:i = semitoneBendRange * .0833333
  ; Pitch bend variable (in oct format)
  bend:k = pchbend(min, max)
  freq:k = cpsoct(oct+ bend)
  porttime:i = 0.1  ; Portamento time
  ; Portamento time rises up quickly to desired value
  porttime2:k = linseg(0, 0.001, porttime, 1, porttime)
  c12:k = portk(c1, porttime2)  ; Portamento is applied to control variables
  c22:k = portk(c2, porttime2)  ; Portamento is applied to control variables
  kvel:i = p5                   ; Key velocity is read
  ; Amplitude is derived from on-screen amplitude control and key velocity / portamento is
  ; applied
  amp2:k = portk(amp * kvel, porttime2)

  ; Select the approriate fm opcode according to the setting of the 'type' menu box
  ; selecter
  if preset == 0 then
    ; Hammond b3 organ
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res:a = fmb3(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, sine, sine)

  elseif preset == 1 then
    ; Tubular bell
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmbell(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, sine, sine)

  elseif preset == 2 then
    ; Heavy metal
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmmetal(amp2, freq, c12, c22, vdepth, vrate, sine, twopeaks, twopeaks, sine, sine)

  elseif preset == 3 then
    ; Percussive flute
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmpercfl(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, sine, sine)

  elseif preset == 4 then
    ; Rhodes electric piano
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmrhode(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, fwavblnk, sine)

  elseif preset == 5 then
    ; Voice
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmvoice(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, sine, sine)

  elseif preset == 6 then
    ; Wurlitzer electric piano
    ; Output opcode amplitude | frequency | control_1 | control_2 | vibrato_depth |
    ; vibrato_rate | f.table_1 | f.table_2 | f.table_3 | f.table_4 | vibrato_f.table
    res = fmwurlie(amp2, freq, c12, c22, vdepth, vrate, sine, sine, sine, fwavblnk, sine)

  endif

  ; A simple MIDI responsive envelope to prevent clicks at the start and end of notes
  env:a = linsegr(0, 0.0001, 1, 3600, 1, 0.1, 0)
  out(res * env, res * env)  ; Send audio to outputs - multiply by amplitude envelope
endin

instr 2  ; Init
  chnset(0, "_PresetIndex")
endin
</CsInstruments>
<CsScore>
; Instr | start | duration
i 10 0 3600  ; GUI

i 2 0.1 0  ; Init
</CsScore>
</CsoundSynthesizer>



<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>401</x>
 <y>223</y>
 <width>1127</width>
 <height>454</height>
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
  <height>450</height>
  <uuid>{aa607456-d368-4d59-8497-d16d608404c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>94</y>
  <width>180</width>
  <height>30</height>
  <uuid>{541ace1b-b1de-4c04-8d84-1de90288dded}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Amplitude (CC#7)</label>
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
  <objectName>Amplitude</objectName>
  <x>8</x>
  <y>76.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{eac88081-deaa-45c0-b896-32a3ffedc74a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>1</midichan>
  <midicc>7</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.20000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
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
  <objectName>Amplitude</objectName>
  <x>448</x>
  <y>94</y>
  <width>60</width>
  <height>30</height>
  <uuid>{3be43919-ad18-4aef-b554-03c4b4d991c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.200</label>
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
  <objectName>Control_1</objectName>
  <x>448</x>
  <y>137</y>
  <width>60</width>
  <height>30</height>
  <uuid>{11dfc416-5a1d-40f4-bbaa-6b1b2e2bb7c2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.669</label>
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
  <objectName>Control_1</objectName>
  <x>8</x>
  <y>119.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{5e37a418-576c-419e-817f-2002fc5b805b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>1</midichan>
  <midicc>3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>99.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.66938776</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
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
  <y>137</y>
  <width>180</width>
  <height>30</height>
  <uuid>{afc5d077-588e-4d40-92cf-761ea81eb1da}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Control 1 (CC#3)</label>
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
  <y>266</y>
  <width>180</width>
  <height>30</height>
  <uuid>{7e72caae-d5e3-48e8-9285-1cbd12c5347c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Vibrato Rate (CC#2)</label>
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
  <objectName>Vibrato_Rate</objectName>
  <x>8</x>
  <y>248.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{254004da-2c79-4209-bf6e-0f8cdd5fafcc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>1</midichan>
  <midicc>2</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.60816324</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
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
  <objectName>Vibrato_Rate</objectName>
  <x>448</x>
  <y>266</y>
  <width>60</width>
  <height>30</height>
  <uuid>{f6bcb14a-ad2e-4303-9aab-c49730db24d0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.608</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>Preset</objectName>
  <x>182</x>
  <y>328</y>
  <width>200</width>
  <height>28</height>
  <uuid>{1fceb5fa-f31b-4507-9d73-2100cf426aec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>B3</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Bell</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Heavy Metal</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Percussive Flute</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Rhodes Electric Piano</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Voice</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Wurlitzer Electric Piano</name>
    <value>6</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>4</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.3333</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#e0e0e0</bgcolor>
  <foreground>#202020</foreground>
  <bordercolor>#9a9cc1</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>223</y>
  <width>180</width>
  <height>30</height>
  <uuid>{ffb0a5ee-ba0c-4308-b51d-892e1d37bd87}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Vibrato Depth (CC#1)</label>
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
  <objectName>Vibrato_Depth</objectName>
  <x>8</x>
  <y>205.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{64abd1d0-ef34-49d8-bbc4-0b1103c02d8b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>1</midichan>
  <midicc>1</midicc>
  <description/>
  <minimum>0.00010000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.60000002</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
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
  <objectName>Vibrato_Depth</objectName>
  <x>448</x>
  <y>223</y>
  <width>60</width>
  <height>30</height>
  <uuid>{da0544f6-bf20-4d77-bc1e-92be4a463d95}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Control_2</objectName>
  <x>448</x>
  <y>180</y>
  <width>60</width>
  <height>30</height>
  <uuid>{b7304e5e-85f4-43ab-85b3-76ff2664d3e4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>0.806</label>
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
  <objectName>Control_2</objectName>
  <x>8</x>
  <y>162.5</y>
  <width>500</width>
  <height>16</height>
  <uuid>{2f8b24c3-b597-4e5d-a3fc-0e388dc5cab4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>1</midichan>
  <midicc>4</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>99.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.80612242</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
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
  <y>180</y>
  <width>180</width>
  <height>30</height>
  <uuid>{523f1aa4-a5ac-4b2a-a389-8b68340ce13b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Control 2 (CC#4)</label>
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
  <x>117</x>
  <y>328</y>
  <width>58</width>
  <height>28</height>
  <uuid>{b9d4f7dc-3bbc-4ec1-925e-4c78662d8b5a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Type</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#e0e0e0</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>519</x>
  <y>4</y>
  <width>484</width>
  <height>449</height>
  <uuid>{8c20656f-f4e4-4c80-aa8d-bca0343f1b33}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Yamaha TX81Z Models
--------------------

A set of opcodes that implement presets from the FM synthesis module, the Yamaha TX81Z, have been written by John ffitch for Csound, based on work by Perry Cook. The seven different opcodes can be selected using the Type menu in the GUI. All seven opcodes share the same set of input arguments, the only difference between them in terms of setting them up is that some of them use waveforms besides sine waves for some of their operators (oscillators). The TX81Z implements four-operator FM algorithms and in theory there is no reason why these algorithms could not be implemented from first principles using individual oscillators.

The functions of Controls 1 and 2 are as follows:

| Opcode | Alg | Control 1 | Control 2 |
|--------|-----|-----------|-----------|
| Hammond B3 Organ | 4 | Total Mod. Index | Crossfade of the two modulators |
| Tubular Bell | 5 | Mod. Index 1 | Crossfade of two outputs |
| Heavy Metal | 4 | Total Mod. Index | Crossfade of the two modulators |
| Percussive Flute | 4 | Total Mod. Index | Crossfade of the two modulators |
| Rhodes Elec Piano | 5 | Mod. Index 1 | Crossfade of two outputs |
| Voice | ? | Vowel | Tilt |
| Wurlitzer Elec Piano | 5 | Mod. Index 1 | Crossfade of two outputs |

This example is MIDI-ified, responding to MIDI notes, key velocity, pitch bend and additional continuous controller assignments which double the funtions of the on-screen sliders. Enveloping of the sound is contained within the opcode.</label>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Init" id="0" sortOrder="0" >
<value id="{eac88081-deaa-45c0-b896-32a3ffedc74a}" mode="1" >0.50000000</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="1" >0.50000000</value>
<value id="{3be43919-ad18-4aef-b554-03c4b4d991c3}" mode="4" >0.500</value>
<value id="{11dfc416-5a1d-40f4-bbaa-6b1b2e2bb7c2}" mode="1" >1.18799996</value>
<value id="{11dfc416-5a1d-40f4-bbaa-6b1b2e2bb7c2}" mode="4" >1.188</value>
<value id="{5e37a418-576c-419e-817f-2002fc5b805b}" mode="1" >1.18799996</value>
<value id="{254004da-2c79-4209-bf6e-0f8cdd5fafcc}" mode="1" >5.30000019</value>
<value id="{f6bcb14a-ad2e-4303-9aab-c49730db24d0}" mode="1" >5.30000019</value>
<value id="{f6bcb14a-ad2e-4303-9aab-c49730db24d0}" mode="4" >5.300</value>
<value id="{1fceb5fa-f31b-4507-9d73-2100cf426aec}" mode="1" >0.00000000</value>
<value id="{64abd1d0-ef34-49d8-bbc4-0b1103c02d8b}" mode="1" >0.20008001</value>
<value id="{da0544f6-bf20-4d77-bc1e-92be4a463d95}" mode="1" >0.20008001</value>
<value id="{da0544f6-bf20-4d77-bc1e-92be4a463d95}" mode="4" >0.200</value>
<value id="{b7304e5e-85f4-43ab-85b3-76ff2664d3e4}" mode="1" >1.38600004</value>
<value id="{b7304e5e-85f4-43ab-85b3-76ff2664d3e4}" mode="4" >1.386</value>
<value id="{2f8b24c3-b597-4e5d-a3fc-0e388dc5cab4}" mode="1" >1.38600004</value>
</preset>
</bsbPresets>
