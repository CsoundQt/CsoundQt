<CsoundSynthesizer>
<CsOptions>
  --env:SSDIR=../../SourceMaterials
</CsOptions>
<CsInstruments>
; example for csoundqt
; joachim heintz nov 2011
; modernized by Eduardo Moguillansky, 2026


opcode LpPhsr, a, kkkki
  loopstart:k, loopend:k, speed:k, dir:k, refdur:i xin

  start01:k = loopstart/refdur  ; start in 0-1 range
  end01:k   = loopend/refdur    ; end in 0-1 range

  ; phasor frequency for the whole irefdur range
  fqbas:i = 1 / refdur

  ; phasor frequency for the selected section
  fqrel:k  = fqbas / (end01-start01) * speed
  ndxrel:a = phasor(fqrel*dir)                         ; phasor 0-1
  timpt:a  = ndxrel * (loopend-loopstart) + loopstart  ; adjusted to start and end
  xout(timpt)
endop


instr Main
  ; receive the widget values
  loopstart:k = chnget("loopstart")
  loopend:k = chnget("loopend")
  back:k = chnget("back")    ; 1 = backwards
  speed:k = chnget("speed")  ; 1 = normal
  pitch:k = chnget("pitch")  ; in semitones
  db:k = chnget("db")        ; volume in db
  lock:k = chnget("lock")    ; phase locking on/off
  sndfile:S = chnget:S("_Browse")   ; soundfile


  if eventcycles() > 1 && changed(sndfile) == 1 then
    ; new soundfile
    println("Soundfile changed!, new soundfile: %s", sndfile)
    reinit reset
  endif

reset:
  ftsnd:i  = ftgen(0, 0, 0, 1, sndfile, 0, 0, 1)
  sndlen:i = filelen(sndfile)
  sndsr:i  = ftsr(ftsnd)

  ; set general values

  chnset(ftsnd, "wave")

  if (changed(loopstart) == 1 || changed(loopend) == 1) then
    outvalue "wave/selection", sprintfk("%.3f:%.3f", loopstart, loopend)
  endif

  dir:k = (back == 1 ? -1 : 1)
  ; set kloopend to isndlen if 0 or larger than isndlen
  loopend = (loopend == 0 || loopend > sndlen ? sndlen : loopend)

  timpt:a = LpPhsr(loopstart, loopend, speed, dir, sndlen)

  if metro(30) == 1 then
    chnset(k(timpt) * sndsr, "wavecursor")
  endif

  ; calculate audio and output result
  snd:a = mincer(timpt, ampdb(db), semitone(pitch), ftsnd, lock)
  out(snd)
endin

instr SelectionChanged
  itab = p4
  istart = p5
  iend = p6
  chnset(istart, "loopstart")
  chnset(iend, "loopend")
  turnoff
endin

schedule(Main, 0, -1)

</CsInstruments>
</CsoundSynthesizer>









<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>815</width>
 <height>475</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#aebfd1</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>111</y>
  <width>80</width>
  <height>25</height>
  <uuid>{5adeed74-95fd-4ed2-936f-911efaabe12a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>loop start</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>115</x>
  <y>111</y>
  <width>80</width>
  <height>25</height>
  <uuid>{ad9c8d7d-9bbb-466a-86fb-38fbec6537bd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>loop end</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>back</objectName>
  <x>243</x>
  <y>148</y>
  <width>20</width>
  <height>20</height>
  <uuid>{90e7e012-32e4-4423-8dc1-6143f35e2918}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#c0d4e7</color>
  <borderColor>#6c7782</borderColor>
  <textColor>#31363b</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>213</x>
  <y>111</y>
  <width>80</width>
  <height>25</height>
  <uuid>{5ba23af8-e23c-4c23-b63d-b2fd73f97ad3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>backwards</label>
  <alignment>left</alignment>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>speed</objectName>
  <x>133</x>
  <y>190</y>
  <width>200</width>
  <height>26</height>
  <uuid>{9629f5cd-f9f3-427d-80ed-a655e0b45b14}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 5</description>
  <minimum>0.00000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>1.08000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#c9f8ee</bgcolor>
  <foreground>#115e59</foreground>
  <fillcolor>#2dd4bf</fillcolor>
  <bordercolor>#115e59</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#0f766e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>pitch</objectName>
  <x>133</x>
  <y>226</y>
  <width>200</width>
  <height>26</height>
  <uuid>{cd230787-9b99-48bf-af84-b0b7dafb12d6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 5</description>
  <minimum>-24.00000000</minimum>
  <maximum>24.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-1.92000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#c9f8ee</bgcolor>
  <foreground>#115e59</foreground>
  <fillcolor>#2dd4bf</fillcolor>
  <bordercolor>#115e59</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#0f766e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>db</objectName>
  <x>133</x>
  <y>263</y>
  <width>200</width>
  <height>26</height>
  <uuid>{06d78383-e5a1-4edd-8ce7-a3e0f030e99d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 5</description>
  <minimum>-24.00000000</minimum>
  <maximum>12.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>6.24000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#c9f8ee</bgcolor>
  <foreground>#115e59</foreground>
  <fillcolor>#2dd4bf</fillcolor>
  <bordercolor>#115e59</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#0f766e</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>lock</objectName>
  <x>357</x>
  <y>148</y>
  <width>20</width>
  <height>20</height>
  <uuid>{7a28f302-916e-4246-a512-a38404dc7ea2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#c0d4e7</color>
  <borderColor>#6c7782</borderColor>
  <textColor>#31363b</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>332</x>
  <y>111</y>
  <width>80</width>
  <height>25</height>
  <uuid>{505cc402-7701-4e89-8f6e-f56bb80d73f0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>phase lock</label>
  <alignment>left</alignment>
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
  <x>15</x>
  <y>14</y>
  <width>399</width>
  <height>36</height>
  <uuid>{6a409679-366b-43ea-8021-31cd74a0b944}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>LOOPING WITH MINCER</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse</objectName>
  <x>15</x>
  <y>61</y>
  <width>396</width>
  <height>36</height>
  <uuid>{50508683-2963-48bd-a067-ea2d824403f2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>808loopMono.wav</stringvalue>
  <text>Browse Soundfile</text>
  <eventLine>i1 0 10</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#c0d4e7</color>
  <pressedColor>#31363b</pressedColor>
  <borderColor>#83919e</borderColor>
  <textColor>#31363b</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>189</y>
  <width>120</width>
  <height>27</height>
  <uuid>{423a136a-eb64-4cb7-88ba-44a85c811ec2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>speed</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>218</y>
  <width>129</width>
  <height>44</height>
  <uuid>{400f5c3f-9f72-452e-87b5-69da3b0f0534}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>transposition (semitones)</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>262</y>
  <width>120</width>
  <height>29</height>
  <uuid>{38c02e0e-3f48-4494-8245-a0464ea9f2d0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>volume</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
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
 <bsbObject type="BSBWaveform" version="2">
  <objectName>wave</objectName>
  <x>15</x>
  <y>315</y>
  <width>800</width>
  <height>160</height>
  <uuid>{2490dcb8-ef75-415d-9596-e73e89aa3020}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <value>101</value>
  <objectName2>wavecursor</objectName2>
  <cursor>187343</cursor>
  <color>#50c8ff</color>
  <bgcolor>#181818</bgcolor>
  <cursorcolor>#ff9600</cursorcolor>
  <selectioncolor>#46ffffff</selectioncolor>
  <selectionchangedinstr>SelectionChanged</selectionchangedinstr>
  <selectionchangeddur>-2.000000</selectionchangeddur>
  <showGrid>false</showGrid>
  <showAxes>true</showAxes>
  <autoRange>false</autoRange>
  <channels>0</channels>
  <range>1.000000</range>
  <zoom>1.000000</zoom>
  <offset>0</offset>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>speed</objectName>
  <x>336</x>
  <y>190</y>
  <width>60</width>
  <height>26</height>
  <uuid>{05a78c8c-d915-42dd-9f87-cb31f8fec3ca}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1.10000000</value>
  <step>0.10000000</step>
  <resolution>1.00000000</resolution>
  <minimum>-9999999.00000000</minimum>
  <maximum>9999999.00000000</maximum>
  <bordercolor>#a2afb4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>3</padding>
  <showPrefix>true</showPrefix>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>pitch</objectName>
  <x>336</x>
  <y>226</y>
  <width>60</width>
  <height>25</height>
  <uuid>{454ef723-40a7-40fe-aa20-c82a0f4daaf1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>-1.90000000</value>
  <step>0.10000000</step>
  <resolution>1.00000000</resolution>
  <minimum>-9999999.00000000</minimum>
  <maximum>9999999.00000000</maximum>
  <bordercolor>#a2afb4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>3</padding>
  <showPrefix>true</showPrefix>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>db</objectName>
  <x>336</x>
  <y>263</y>
  <width>60</width>
  <height>25</height>
  <uuid>{c27717f3-a8d4-44a7-ad77-65058cc50067}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>6.20000000</value>
  <step>0.10000000</step>
  <resolution>1.00000000</resolution>
  <minimum>-9999999.00000000</minimum>
  <maximum>9999999.00000000</maximum>
  <bordercolor>#a2afb4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>3</padding>
  <showPrefix>true</showPrefix>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>loopstart</objectName>
  <x>25</x>
  <y>143</y>
  <width>60</width>
  <height>32</height>
  <uuid>{fe167e4f-1c1b-4548-bfc7-4de1e205e8f0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>3.40000000</value>
  <step>0.10000000</step>
  <resolution>1.00000000</resolution>
  <minimum>0.00000000</minimum>
  <maximum>100.00000000</maximum>
  <bordercolor>#a2afb4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>3</padding>
  <showPrefix>true</showPrefix>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>loopend</objectName>
  <x>125</x>
  <y>143</y>
  <width>60</width>
  <height>32</height>
  <uuid>{1d7c612a-f347-4c5b-a407-fd49c1f72cda}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>5.90000000</value>
  <step>0.10000000</step>
  <resolution>1.00000000</resolution>
  <minimum>0.00000000</minimum>
  <maximum>100.00000000</maximum>
  <bordercolor>#a2afb4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>3</padding>
  <showPrefix>true</showPrefix>
  <prefixBaseline>-1</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>478</y>
  <width>253</width>
  <height>34</height>
  <uuid>{f21597a4-692d-4144-b7fa-69eeecc59a0e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Change the selection via **SHIFT**+**Drag**</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
  <x>413</x>
  <y>61</y>
  <width>342</width>
  <height>35</height>
  <uuid>{19457cab-90be-4225-a706-e2c14491336f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>808loopMono.wav</label>
  <instant>true</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <color>#232627</color>
  <bgcolor mode="nobackground">#e6e7e8</bgcolor>
  <background>nobackground</background>
  <bordercolor>#aab8bd</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
</bsbPanel>
