<CsoundSynthesizer>
<CsMeta>
plugins = ["pathtools"]
</CsMeta>
<CsOptions>
--nosound
-m0
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

/****SOUNDFILE MERGER****
joachim heintz june 2010, aug 2025**/




Outarray@global:a[] init 64


opcode isRealtime():b
  Sval = getcfg(4)
  xout strcmp(Sval, "1") == 0
endop


instr Main
  if isRealtime() then
    prints("This should be run in offline mode\n")
    outvalue "info/setmarkdown", "**This should be run in offline mode**"
    outvalue "info/visible", 1
    exitnow
  else
    outvalue "info/visible", 0
    schedule(Render, 0, 0)
  endif
  turnoff
endin

instr Render
  // user input
  infiles:S = chnget("_MBrowse")  ; filenames, separated by '|'

  ; pcm16: 14
  ; pcm24: 18
  ; pcm32: 15
  ; float32: 16
  sndformats:i[] = [14, 18, 15, 16]
  sndformat:i = sndformats[chnget:i("format")]

  // convert to array of filenames
  Infiles@global:S[] = strsplit(infiles, "|")
  numchnls:i = lenarray(Infiles)

  // get longest file duration and ensure not to omit samples if ksmps != 1
  file_duration:i = 0
  for file:S in Infiles do
    dur:i = filelen(file)
    file_duration= dur > file_duration ? dur : file_duration
  od
  file_duration = (ksmps == 1) ? file_duration : file_duration + ksmps/sr

  // call as many instances of ReadFile as needed
  for idx:i in [0 ... numchnls-1] do
    schedule(ReadFile, 0, file_duration, idx)
  od

  // call instrument to collect the single audio streams and write to disk
  schedule(Collect, 0, file_duration, numchnls)
  schedule(Exit, file_duration+0.1, 0)
endin

instr ReadFile
  indx = p4
  Outarray[indx] = diskin:a(Infiles[indx])
endin

instr OutvalueS
  addr:S = p4
  msg:S = p5
  outvalue addr, msg
  turnoff
endin

instr Collect
  numchnls:i = p4
  outfile:S = chnget("_SaveBrowse")
  channels:a[] = slicearray(Outarray, 0, numchnls-1)
  fout(outfile, 18, channels)
  kdone = 0
  if lastcycle() == 1 && kdone == 0 then
    kdone = 1
    println("File %s with %d channels written to disk", outfile, lenarray(Infiles))
    if chnget:k("locate") == 1 then
      schedulek(OutvalueS , 0, 0, "_Locate",outfile)
    endif
  endif
endin

instr Exit
  exitnow
endin

schedule(Main, 0, 0.1)

</CsInstruments>
</CsoundSynthesizer>











<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>394.5</width>
 <height>363.75</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#bab9a7</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_MBrowse</objectName>
  <x>100</x>
  <y>93</y>
  <width>394</width>
  <height>26</height>
  <uuid>{dcd7f769-c32b-4cc8-bc82-9848d5b36937}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#cecece</bgcolor>
  <background>nobackground</background>
  <bordercolor>#6f6f53</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Render</objectName>
  <x>17</x>
  <y>205</y>
  <width>146</width>
  <height>56</height>
  <uuid>{a9b11523-b4f3-419f-8637-88da098e53f3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Press to render</description>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Merge</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>20</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#efedd7</color>
  <pressedColor>#989789</pressedColor>
  <borderColor>#8f8e80</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>1.5</borderWidth>
  <borderRadius>2.25</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>R</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>13</y>
  <width>322</width>
  <height>116</height>
  <uuid>{46df577d-4fc5-4d07-a9cb-08d73733ad30}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># SOUNDFILE MERGER

---------------------

**Merges multiple mono files to a multichannel file.**

Press "Merge" to render the output offline</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>3.75</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0.75</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_MBrowse</objectName>
  <x>16</x>
  <y>95</y>
  <width>75</width>
  <height>30</height>
  <uuid>{2bd4b80f-e135-4f46-a93c-a836d5866f8d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Select Files</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#efedd7</color>
  <pressedColor>#989789</pressedColor>
  <borderColor>#8f8e80</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>86</x>
  <y>283</y>
  <width>220</width>
  <height>51</height>
  <uuid>{41f159a1-1c5b-4038-97ed-fe891503d56f}</uuid>
  <widgetName>info</widgetName>
  <visible>false</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**This should be run in offline mode**</label>
  <font>Noto Sans</font>
  <fontsize>10.5</fontsize>
  <padding>9</padding>
  <color>#202020</color>
  <bgcolor mode="background">#faece4</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>3.75</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_SaveBrowse</objectName>
  <x>95</x>
  <y>134</y>
  <width>167</width>
  <height>26</height>
  <uuid>{81425910-2f09-4bc8-bd07-6a50320ff813}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <precision>3</precision>
  <color>#000000</color>
  <bgcolor mode="nobackground">#cecece</bgcolor>
  <background>nobackground</background>
  <bordercolor>#6f6f53</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_SaveBrowse</objectName>
  <x>15</x>
  <y>130</y>
  <width>75</width>
  <height>30</height>
  <uuid>{9f3f762c-15b9-4d0f-a936-5f150798e45d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Output File</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>12</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#efedd7</color>
  <pressedColor>#989789</pressedColor>
  <borderColor>#8f8e80</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>format</objectName>
  <x>15</x>
  <y>165</y>
  <width>95</width>
  <height>30</height>
  <uuid>{ca0f586e-19f6-4c63-8716-a2b37a74ab5e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>16 bit int</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>24 bit int</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name> 32 bit int</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>32 bit float</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#efedd7</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#a3a292</bordercolor>
  <borderWidth>1.5</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>locate</objectName>
  <x>126</x>
  <y>168</y>
  <width>20</width>
  <height>20</height>
  <uuid>{b6608279-c04f-45c1-855a-f8ac3e442382}</uuid>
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
  <borderWidth>0.75</borderWidth>
  <borderRadius>2.25</borderRadius>
  <padding>2.25</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>147</x>
  <y>166</y>
  <width>177</width>
  <height>26</height>
  <uuid>{c675cec6-3202-4aa3-9c69-abd068509562}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Show file in browser after rendering</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>3.75</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0.75</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
