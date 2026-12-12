<CsoundSynthesizer>
<CsOptions>
--env:SSDIR+=../../SourceMaterials
-m128
</CsOptions>
<CsInstruments>

sr = 48000
ksmps = 64
nchnls = 2
0dbfs = 1

/*****Play sound file from harddisk with some features*****/
; written by joachim heintz, andres cabrera and victor lazzarini
; mar 2009 / dec 2011 / aug 2025


instr Play

  // GUI input
  file:S = chnget("_Browse")
  loop:i = chnget("loop")
  skip:i = chnget("skip")
  cvrt:i = chnget("convertsr")  ; 1=yes 0=no
  dB:k   = chnget("db")

  file_duration:i = filelen(file)
  file_sr:i = filesr(file)
  file_chns:i = filenchnls(file)


  // send a message if the sr of the file doesn't match the sr of the orchestra
  if (file_sr != sr) then
    if (cvrt == 1) then
      warn:S = sprintf({{WARNING:\n
Samplerate of the file is %d, but samplerate of the orchestra is %d.
Samplerate will be converted by changing speed of reading.\n}}, file_sr, sr)
    elseif (cvrt == 0) then
      warn:S = sprintf({{WARNING:\nSamplerate of the file is %d, but samplerate
of the orchestra is %d. Samplerate will not be converted, so you will
have changes in tempo and pitch.\n}}, file_sr, sr)
    else
      warn:S = ""
    endif
  endif
  mess:S = sprintf("\nFILE INFO:\nLength = %.3f, Samplerate = %d, Channels = %d",
                   file_duration, file_sr, file_chns)
  chnset(strcat(warn, mess), "message")

  aout[] = diskin2(file, 1, skip, loop, 0, 1-cvrt)
  out(aout * interp(lag(ampdb(dB), 0.1)))

  // for fun, show progress bar and time
  tsec:k init skip
  progress:k = (tsec % file_duration)
  chnset(sprintfk("%02d:%02d:%02d.%02d",
                  int(progress/3600),
                  int(progress/60),
                  int(progress),
                  int(frac(progress)*1000)), "time")
  chnset(progress/file_duration, "progressbar")

  tsec:k += 1/kr

endin

instr Monitor
  chnset 0, "play"

  aOut[] = monitor()
  numchnls:i = lenarray(aOut)
  db0:k = lagud(dbamp(rms(aOut[0])+0.000001), 0.05, 0.5)
  db1:k = init(0)
  if numchnls >= 2 then
    db1:k = lagud(dbamp(rms(aOut[1])+0.000001), 0.05, 0.5)
  endif

  if metro(20) == 1 then
    chnset db0, "vu0"
    chnset db1, "vu1"
  endif
endin

schedule(Monitor, 0, -1)

</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>


<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>72</x>
 <y>179</y>
 <width>556</width>
 <height>680</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#81aaa4</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBKnob" version="2">
  <objectName>db</objectName>
  <x>405</x>
  <y>376</y>
  <width>80</width>
  <height>80</height>
  <uuid>{55343c20-40da-4e1a-a7ce-283a8b3c6046}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-18.00000000</minimum>
  <maximum>18.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>4.95000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f5de5a</color>
  <textcolor>#363114</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse</objectName>
  <x>372</x>
  <y>109</y>
  <width>100</width>
  <height>30</height>
  <uuid>{f8cc5a8e-5d74-4e6a-b0ef-14b3536bee69}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>ClassicalGuitar.wav</stringvalue>
  <text>Open File</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>16</fontsize>
  <font>Liberation Sans</font>
  <flatStyle>true</flatStyle>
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
 <bsbObject type="BSBButton" version="2">
  <objectName>_Pause</objectName>
  <x>83</x>
  <y>142</y>
  <width>60</width>
  <height>60</height>
  <uuid>{ae8f2ca0-5960-4a9b-853d-22682c1c7916}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>⏸</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>32</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#efefef</color>
  <pressedColor>#c1ff97</pressedColor>
  <borderColor>#969696</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>loop</objectName>
  <x>148</x>
  <y>236</y>
  <width>25</width>
  <height>25</height>
  <uuid>{855b6884-ed0d-41cc-9a8d-0f3c0315c598}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <borderColor>#adadad</borderColor>
  <textColor>#303030</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <padding>3.3333</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>21</x>
  <y>208</y>
  <width>88</width>
  <height>30</height>
  <uuid>{bd6fb429-6df6-4f5a-8c1c-4f6dc140ba25}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>skiptime</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>130</x>
  <y>208</y>
  <width>59</width>
  <height>30</height>
  <uuid>{7a8c2d5d-63af-4119-a8fe-ef9729ae54d7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>loop</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>400</x>
  <y>450</y>
  <width>88</width>
  <height>30</height>
  <uuid>{aa0fbe1b-dc9c-4327-aea7-150a02671a6c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>volume</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#484848</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>message</objectName>
  <x>25</x>
  <y>485</y>
  <width>463</width>
  <height>236</height>
  <uuid>{060268f7-354f-4607-9414-e03dde72fec9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>WARNING:

Samplerate of the file is 44100, but samplerate of the orchestra is 48000.
Samplerate will be converted by changing speed of reading.

FILE INFO:
Length = 20.088, Samplerate = 44100, Channels = 2</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>JetBrains Mono</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <padding>8</padding>
  <color>#000000</color>
  <bgcolor mode="background">#d9d9d9</bgcolor>
  <bordercolor>#7e6c83</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>convertsr</objectName>
  <x>221</x>
  <y>236</y>
  <width>25</width>
  <height>25</height>
  <uuid>{57f660c3-d691-455f-adc2-8dc2b9ad37dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <borderColor>#adadad</borderColor>
  <textColor>#303030</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>3</borderRadius>
  <padding>3</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>202</x>
  <y>208</y>
  <width>62</width>
  <height>30</height>
  <uuid>{3c00cb24-4168-42b6-9712-2c3b164a713f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>convert</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>314</x>
  <y>266</y>
  <width>39</width>
  <height>29</height>
  <uuid>{cb2a8386-7d8a-48dc-9054-c28ee0f3f3a2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>hh</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>350</x>
  <y>266</y>
  <width>39</width>
  <height>29</height>
  <uuid>{f0b3453f-2fed-4ad0-9770-5b4f474bb9c0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>min</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>385</x>
  <y>266</y>
  <width>39</width>
  <height>29</height>
  <uuid>{072b078f-ff66-412c-acf3-e3d3947ef197}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>sec</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>427</x>
  <y>266</y>
  <width>39</width>
  <height>29</height>
  <uuid>{f1be4380-79a4-40f9-a994-cef2cee3b3c1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>ms</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>269</x>
  <y>208</y>
  <width>193</width>
  <height>52</height>
  <uuid>{39ddd5a0-7219-4007-b12b-0c8269b25eab}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>(sample rate conversion if the sr of the file doesn't match the sr of the orchestra)</label>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>19</x>
  <y>21</y>
  <width>448</width>
  <height>85</height>
  <uuid>{b6052bac-c509-4ba4-bcea-1249daef98d7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># SOUNDFILE PLAYER

---------------------

Playing from hard disk</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse</objectName>
  <x>19</x>
  <y>110</y>
  <width>351</width>
  <height>28</height>
  <uuid>{e34d9fad-e494-4adc-a38c-41fd0dd4cd22}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.000</label>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#f2f1f0</bgcolor>
  <background>nobackground</background>
  <bordercolor>#4d6662</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>424</x>
  <y>427</y>
  <width>39</width>
  <height>29</height>
  <uuid>{71259b28-fa5e-431e-977a-9cb3ca0c488e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>dB</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#484848</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBController" version="2">
  <objectName>progressbar</objectName>
  <x>23</x>
  <y>333</y>
  <width>463</width>
  <height>24</height>
  <uuid>{0000f5bd-f63d-4038-8718-ec35cd866db9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2/>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.59127817</xValue>
  <yValue>0.00000000</yValue>
  <type>fill</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#7e6c83</borderColor>
  <borderWidth>2</borderWidth>
  <color>#c5a3cb</color>
  <randomizable group="0" mode="both">false</randomizable>
  <bgcolor>#7e6c83</bgcolor>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>play</objectName>
  <x>19</x>
  <y>142</y>
  <width>60</width>
  <height>60</height>
  <uuid>{32b4a871-bb88-486a-829a-1335bf4a4d41}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text> ▶ </text>
  <pressedText>■</pressedText>
  <eventLine>i "Play" 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>21.3333</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3f3f3</color>
  <pressedColor>#8eff42</pressedColor>
  <borderColor>#949494</borderColor>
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
  <objectName>time</objectName>
  <x>316</x>
  <y>288</y>
  <width>170</width>
  <height>41</height>
  <uuid>{9f3d93fe-2cb5-4746-834f-966b5d25cbff}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>00:00:11.877</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>JetBrains Mono</font>
  <fontsize>20</fontsize>
  <precision>3</precision>
  <format/>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu0</objectName>
  <x>21</x>
  <y>380</y>
  <width>370</width>
  <height>36</height>
  <uuid>{f01ebd13-2bac-4f6c-9c3c-684d3b7d2d8e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#464646</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu1</objectName>
  <x>23</x>
  <y>421</y>
  <width>370</width>
  <height>36</height>
  <uuid>{113afd4a-1c46-49a8-af01-759aeafdd07b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#4b4b4b</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>skip</objectName>
  <x>35</x>
  <y>235</y>
  <width>70</width>
  <height>31</height>
  <uuid>{b365db1a-54a9-4ea0-b178-448cf21e4cec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>13.3333</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>0.00000000</value>
  <resolution>0.01000000</resolution>
  <minimum>0.00000000</minimum>
  <maximum>9999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
</bsbPanel>
