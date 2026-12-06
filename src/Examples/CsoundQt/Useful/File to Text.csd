<CsoundSynthesizer>
<CsOptions>
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 64  ; necessary for this solution
nchnls = 1
0dbfs = 1

; By Andres Cabrera 2009
; and joachim heintz 2025 (version for csound 7)


instr Main

  ; Receive the file names from the text boxes
  infile:S  = invalue("_Browse1")
  outfile:S = invalue("_Browse2")

  ; Check duration and sample rate
  infile_len:i = filelen(infile)
  infile_sr:i  = filesr(infile)

  ; Receive decimation value and type
  decimation:i = invalue("decimation")
  type:i = invalue("type")

  ; Start and end
  start:i = invalue("start") / 1000
  end:i = invalue:i("end")/1000
  end = (end > infile_len) ? infile_len : end
  p3 = end - start

  ; Clear result display
  chnset("", "result")

  ; Now do all in one k-cycle
  count_samples:k init 0
  while (count_samples < p3*sr) do

    ; Read file beginning with start time
    stream_all:a[] = diskin(infile, 1, start)

    ; only use first channel and convert to k-rate
    stream:k = k(stream_all[0])

    ; set initial values for analysis
    accum:k         init 0
    counter:k       init 0
    print_counter:k init 0

    // if peak
    if (type == 0) then

      // on the run ...
      if (counter < decimation) then

        if (abs(stream) > abs(accum)) then
          accum = stream
        endif
        counter += 1

        // ... reaching decimation value
      else
        fprintks(outfile, "%f\n", accum)
        print_counter += 1
        counter = 0
        accum   = 0
      endif

      // if average
    else

      // on the run ...
      if (counter < decimation) then
        accum   += abs(stream)
        counter += 1

        // ... reaching decimation value
      else
        fprintks(outfile, "%f\n", accum/counter)
        print_counter += 1
        counter = 0
        accum   = 0
      endif

    endif

    // increment counting
    count_samples += 1

  od

  // print result to widget
  chnset(sprintfk("Written %d values to %s%s!", print_counter, pwd(), outfile), "result")

  // stop csound
  event("e", 0, 0)

endin
schedule(Main, 0, 1)


</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>

<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>767</x>
 <y>212</y>
 <width>581</width>
 <height>405</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#8a9da2</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>decimation</objectName>
  <x>94</x>
  <y>289</y>
  <width>80</width>
  <height>25</height>
  <uuid>{5985ba7b-3a4f-42f8-b0bd-1396aeef44ef}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>-1e+10</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1000</value>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse1</objectName>
  <x>94</x>
  <y>210</y>
  <width>363</width>
  <height>30</height>
  <uuid>{8ccac1d4-3d0f-4b78-ac22-54a0e0737f9e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>fox.wav</label>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#e6ddd5</bgcolor>
  <background>nobackground</background>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse1</objectName>
  <x>461</x>
  <y>210</y>
  <width>100</width>
  <height>30</height>
  <uuid>{d2185fce-b4fa-4050-ab3f-423836a05f50}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>fox.wav</stringvalue>
  <text>Browse</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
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
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Play</objectName>
  <x>425</x>
  <y>296</y>
  <width>136</width>
  <height>89</height>
  <uuid>{a1dc4742-c982-44ec-835e-f768af82eaf7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Run</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>20</fontsize>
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
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>213</y>
  <width>80</width>
  <height>25</height>
  <uuid>{3528a3f8-9966-435b-b433-fc9954eeebfa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>File to load</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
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
  <x>10</x>
  <y>285</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8dce1321-3b31-448a-a9d7-d297b8bfd079}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Decimation</label>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>start</objectName>
  <x>94</x>
  <y>320</y>
  <width>80</width>
  <height>25</height>
  <uuid>{7e459bdb-9dbc-480d-bbe5-b01b7fbd0098}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>-1e+12</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>0</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>320</y>
  <width>86</width>
  <height>27</height>
  <uuid>{31fab7b1-bca8-4c5c-ae61-99d3d49c68c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Start time (ms)</label>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>end</objectName>
  <x>94</x>
  <y>355</y>
  <width>80</width>
  <height>25</height>
  <uuid>{34f55718-74e5-468a-b2b4-166af109c4fc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>-1e+12</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1100</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>355</y>
  <width>86</width>
  <height>25</height>
  <uuid>{7c13cdf3-8d2e-4a7f-a3ca-a40e9b94a71f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>End time (ms)</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>type</objectName>
  <x>275</x>
  <y>285</y>
  <width>122</width>
  <height>30</height>
  <uuid>{6ce4ec10-ce8a-42d4-8af3-9afda3c83a2a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>peak</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>average</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse2</objectName>
  <x>461</x>
  <y>246</y>
  <width>100</width>
  <height>30</height>
  <uuid>{74549d53-e04d-4ded-a29b-44c94f9a4b98}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>fox.txt</stringvalue>
  <text>Browse</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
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
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>250</y>
  <width>80</width>
  <height>25</height>
  <uuid>{ea8af674-e3ae-4137-9e01-57526b64613f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Destination file</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse2</objectName>
  <x>94</x>
  <y>247</y>
  <width>364</width>
  <height>29</height>
  <uuid>{39827a32-cd39-4b5a-8da5-ef292e89d626}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>fox.txt</label>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#e6ddd5</bgcolor>
  <background>nobackground</background>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>190</x>
  <y>285</y>
  <width>85</width>
  <height>30</height>
  <uuid>{018b532c-6f60-4be6-8abf-3ee1c2b64023}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Mode</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>result</objectName>
  <x>183</x>
  <y>322</y>
  <width>239</width>
  <height>64</height>
  <uuid>{d0805183-08d8-4fcf-99d4-ede3296593dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#ffaa00</color>
  <bgcolor mode="background">#1d1b1a</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>13</x>
  <y>10</y>
  <width>431</width>
  <height>184</height>
  <uuid>{2ce5d3e8-b6d5-4363-a2da-2060549917fa}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>This csd file writes the value sfrom an audio file to a text file, between the given time range,  in blocks of size determined by the decimation value

If decimation is 100, 100 audio samples will write a single value to the text file. **peak** stores the sample with the greatest abs. value, **average** stores the average of the block
</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#f9f9f9</color>
  <bgcolor mode="background">#586467</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
