<CsoundSynthesizer>
<CsInstruments>

nchnls   = 2
nchnls_i = 2

;; -------------------------------------------------------------

A4    = 442
ksmps = 64

massign 0, 0

gkSpectrumFFTSize = init(4096)
giFFTSizes[] = [2048, 4096, 8192]

instr AudioTest
  ; kon1, kon2, kon3, kon4, kon5,kon6, kon7, kon8 init 0
  ksignalFreq init A4
  ilevelExp = 0.33
  iuiRefreshRate = 24
  irange = 48
  iminAmp = db(-60)
  imeterUpLag = 0.0
  imeterDownLag = 0.08
  iswitchlag = 0.3

  kdb init -999999
  kSpectrumSelect init 1

  ; ----- UI input -----
  ktrig = metro(iuiRefreshRate)
  ksignal = chnget("signaltype")
  kfftSizeIndex = chnget("fftsize")
  kfftSize = giFFTSizes[kfftSizeIndex]
  if changed(kfftSize) == 1 then
    outvalue "spec/fftsize", kfftSize
  endif
  
  kdb = chnget("leveldb")
  kamp = ampdb(kdb)
  
  if ktrig == 1 then
    kon1 = chnget("on1")
    kon2 = chnget("on2")
    kon3 = chnget("on3")
    kon4 = chnget("on4")
    kon5 = chnget("on5")
    kon6 = chnget("on6")
    kon7 = chnget("on7")
    kon8 = chnget("on8")
    kSpectrumSelect = chnget("spmenu")
    ksignalFreq = chnget("signalfreq")
  endif

  ; Output

  if ksignal == 0 then
    asig = noise(1, 0)
  elseif ksignal == 1 then
    asig = pinker()
  elseif ksignal == 2 then
    asig = oscili(1, ksignalFreq)
  elseif ksignal == 3 then
    asig = vco2(1, ksignalFreq)
  endif

  asig *= interp(lag(kamp, 0.1))
  ; output to graph
  ; display asig, ksmps/sr*2
  chnset asig, "scope"

  aout1 = asig*interp(lag(kon1, iswitchlag))
  koutamp1 maxk aout1, ktrig, 1
  outch 1, aout1

  aout2 = asig*interp(lag(kon2, iswitchlag))
  koutamp2 maxk aout2, ktrig, 1
  outch 2, aout2

  if nchnls <= 2 goto skipOutput

  aout3 = asig*interp(lag(kon3, iswitchlag))
  koutamp3 maxk aout3, ktrig, 1
  outch 3, aout3

  aout4 = asig*interp(lag(kon4, iswitchlag))
  koutamp4 maxk aout4, ktrig, 1
  outch 4, aout4

  if nchnls <= 4 goto skipOutput

  aout5 = asig*interp(lag(kon5, iswitchlag))
  koutamp5 maxk aout5, ktrig, 1
  outch 5, aout5

  aout6 = asig*interp(lag(kon6, iswitchlag))
  koutamp6 maxk aout6, ktrig, 1
  outch 6, aout6

  if nchnls <= 6 goto skipOutput

  aout7 = asig*interp(lag(kon7, iswitchlag))
  koutamp7 maxk aout7, ktrig, 1
  outch 7, aout7

  aout8 = asig*interp(lag(kon8, iswitchlag))
  koutamp8 maxk aout8, ktrig, 1
  outch 8, aout8

skipOutput:

  ; Audio Input

  imin = db(-irange)

  kamp1 maxk inch(1), ktrig, 1
  kamp1 = lagud(kamp1, imeterUpLag, imeterDownLag)

  kamp2 maxk inch(2), ktrig, 1
  kamp2 = lagud(kamp2, imeterUpLag, imeterDownLag)

  kamp3 maxk inch(3), ktrig, 1
  kamp3 = lagud(kamp3, imeterUpLag, imeterDownLag)

  kamp4 maxk inch(4), ktrig, 1
  kamp4 = lagud(kamp4, imeterUpLag, imeterDownLag)

  kamp5 maxk inch(5), ktrig, 1
  kamp5 = lagud(kamp5, imeterUpLag, imeterDownLag)

  kamp6 maxk inch(6), ktrig, 1
  kamp6 = lagud(kamp6, imeterUpLag, imeterDownLag)

  kamp7 maxk inch(7), ktrig, 1
  kamp7 = lagud(kamp7, imeterUpLag, imeterDownLag)

  kamp8 maxk inch(8), ktrig, 1
  kamp8 = lagud(kamp8, imeterUpLag, imeterDownLag)

  if ktrig == 0 kgoto skipDisplay
  chnset dbamp(kamp1), "in1"
  chnset dbamp(koutamp1), "vu1"
  chnset dbamp(kamp2), "in2"
  chnset dbamp(koutamp2), "vu2"
  
  if nchnls <= 2 goto skipDisplay

  chnset dbamp(kamp3), "in3"
  chnset linlin(dbamp(koutamp3), 0, 1, -irange, 0), "vu3"
  chnset dbamp(kamp4), "in4"
  chnset linlin(dbamp(koutamp4), 0, 1, -irange, 0), "vu4"
  if nchnls <= 4 goto skipDisplay

  chnset dbamp(kamp5), "in5"
  chnset linlin(dbamp(koutamp5), 0, 1, -irange, 0), "vu5"
  chnset dbamp(kamp6), "in6"
  chnset linlin(dbamp(koutamp6), 0, 1, -irange, 0), "vu6"
  if nchnls <= 6 goto skipDisplay

  chnset dbamp(kamp7), "in7"
  chnset linlin(dbamp(koutamp7), 0, 1, -irange, 0), "vu7"
  chnset dbamp(kamp8), "in8"
  chnset linlin(dbamp(koutamp8), 0, 1, -irange, 0), "vu8"

skipDisplay:

  ; update text display at slower rate
  ktrig2 = metro(iuiRefreshRate*0.33)

  if ktrig2 == 1 then
    chnset round(dbamp(kamp1)), "indb1"
    chnset round(dbamp(kamp2)), "indb2"
    chnset round(dbamp(kamp3)), "indb3"
    chnset round(dbamp(kamp4)), "indb4"
    chnset round(dbamp(kamp5)), "indb5"
    chnset round(dbamp(kamp6)), "indb6"
    chnset round(dbamp(kamp7)), "indb7"
    chnset round(dbamp(kamp8)), "indb8"
  endif

  if kSpectrumSelect == 0 then
    aSpectrumOut = 0
  else
    aSpectrumOut inch kSpectrumSelect
    ; low shelf
    aSpectrumOut = pareq(aSpectrumOut, 30, 0, 0.1, 1)
  endif
  ; without denorming the cpu usage shoots to 100% in some cases
  denorm aSpectrumOut
  
  chnset aSpectrumOut, "spec"

endin

instr led
  Schan = p4
  chnset 1, Schan
  if lastcycle() == 1 then
    kOut = 0
    chnset kOut, Schan
  endif
endin


instr MidiNote  ; midi note input
  ichn = p4
  ikey = p5
  ivel = p6
  chnset 1, "notein"
  schedule "led", 0, 0.1, "notein"
  if timeinstk() == 1 then
    Smsg = sprintf("Note %d, vel=%d, chan=%d", ikey, ivel, ichn)
    chnset Smsg, "display"
  endif

  iamp = db(ivel/127 * 48 - 48)
  aenv = linsegr(0, 0.05, 1, 0.05, 0)
  aout = oscili(iamp*aenv, mtof(ikey))
  outch 1, aout

endin

instr MidiCC
  ichan, icc, ival = p4, p5, p6
  schedule "led", 0, 0.1, "ccin"
  Smsg = sprintf("CC %d: %d (chan=%d)", icc, ival, ichan)
  if eventcycles() == 0 then
    chnset Smsg, "displaycc"
  endif
endin

instr 3
  ; generate midi note
  noteondur 1, 60, 100, p3
endin

instr MidiIn
  iMidiNote = nstrnum("MidiNote")
  kstatus   = init(0)
  kstatus, kchan, kdata1, kdata2 midiin
  if kstatus == 144 && kdata1 > 0 then
    schedulek iMidiNote + kdata1/1000, 0, -1, kchan, kdata1, kdata2
  elseif kstatus == 128 || (kstatus == 144 && kdata1 == 0) then
    turnoff2 iMidiNote+kdata1/1000, 4, 1
  elseif kstatus == 176 then
    schedulek MidiCC, 0, 0.1, kchan, kdata1, kdata2
  endif
endin

instr Setup
  chnset 0, "graph-index"
  chnset 1, "spectrum-index"
  chnset "...", "display"
  chnset "...", "displaycc"
  chnset 0, "notein"
  chnset 0, "ccin"
  
  for idx in [1 ... 8] do
    chnset 0, sprintf("vu%d", idx)
    chnset -120, sprintf("in%d", idx)
    chnset 0, sprintf("indb%d", idx)
  od

  chnset sr, "samplerate"
  chnset nchnls, "nchnls"
  chnset nchnls_i, "nchnls_i"
  
  for i0 in [1 ... nchnls] do
    outvalue sprintf("on%d/enabled", i0), 1
    outvalue sprintf("vu%d/enabled", i0), 1
  od

  for i0 in [nchnls+1 ... 8] do
    outvalue sprintf("on%d/enabled", i0), 0
    outvalue sprintf("vu%d/enabled", i0), 0
  od
  
  for i0 in [1 ... nchnls_i] do
    outvalue sprintf("in%d/enabled", i0), 1
    outvalue sprintf("indb%d/enabled", i0), 1
  od
  
  for i0 in [nchnls_i+1 ... 8] do
    outvalue sprintf("in%d/enabled", i0), 0
    outvalue sprintf("indb%d/enabled", i0), 0
  od
  
  turnoff
endin

schedule(AudioTest, 0, -1)
schedule(MidiIn, 0.02, -1)
schedule(Setup, 0.02, -1)

</CsInstruments>
</CsoundSynthesizer>















































<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>702</width>
 <height>620</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#414141</bgcolor>
 <foreground>#f0f0f0</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>342.42</x>
  <y>58.32</y>
  <width>388.61</width>
  <height>341.84</height>
  <uuid>{f046b35f-13ea-4c0f-9282-b4b6007fc90e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Audio Output</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>3</padding>
  <locked>true</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#535353</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>4</x>
  <y>290</y>
  <width>335.4896</width>
  <height>109.1352</height>
  <uuid>{d25e4c33-85be-48ad-a3f4-b071e3baa5fe}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>MIDI I/O</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>3</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#535353</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>4.042</x>
  <y>9.239</y>
  <width>726.9904</width>
  <height>45.6173</height>
  <uuid>{dc5604fd-41c0-4189-abe2-55c72f10172b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label> Audio / MIDI Test</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ffffff</color>
  <bgcolor mode="background">#636363</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>4.042</x>
  <y>58.3209</y>
  <width>335.4896</width>
  <height>229.2416</height>
  <uuid>{6b0524fe-c62b-443e-a7cc-2786168abc62}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Audio Input</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>3</padding>
  <locked>true</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#535353</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18.4169</x>
  <y>235.7361</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{cf92f08d-bb58-4a3d-acda-479165db96d4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>1</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>button1</objectName>
  <x>212.496</x>
  <y>337.2219</y>
  <width>103.9383</width>
  <height>50.2368</height>
  <uuid>{a3545b15-5470-4efb-9dfd-eee56bc47d2a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Send out a midi note to any connected port</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Generate note</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>12</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#fdfdfd</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>signaltype</objectName>
  <x>569.9281</x>
  <y>255.2262</y>
  <width>109.1352</width>
  <height>28.8717</height>
  <uuid>{6d7e91db-0e40-4c78-8ff3-e01a436b45af}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Kind of signal sent to the output</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>whitenoise</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pinknoise</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>sine</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>saw</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#3e3e3e</bgcolor>
  <foreground>#bed0d4</foreground>
  <bordercolor>#758284</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>60.1618</x>
  <y>235.7361</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{00820929-c5f2-4b95-857d-8f65bc444510}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>2</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>99.3188</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{731bae72-8739-4e2d-bcf8-dac396e37ccc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>3</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>140.3166</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{727c9851-0e1b-4fc9-8afc-fd6c62f253be}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>4</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>180.7371</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{2846ddf1-0e08-457a-8d28-e6dd839a2eb8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>5</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>221.1575</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{f55bd16e-cd68-44a7-8b08-2f9e1183ab42}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>6</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>262.1554</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{34ecffc5-5d86-422e-97fc-e5c9fd0e0aa7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>7</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>302.5758</x>
  <y>236.7483</y>
  <width>23.67</width>
  <height>18.48</height>
  <uuid>{4c976814-f547-431d-ab74-e9225f3aff12}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>8</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>0</padding>
  <locked>false</locked>
  <color>#dadada</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on1</objectName>
  <x>353.47</x>
  <y>183.97</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{55747531-f2e1-4e50-9839-3e788d995014}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>1</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>1</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>603.9968</x>
  <y>177.8499</y>
  <width>83.1506</width>
  <height>25.9846</height>
  <uuid>{a498f284-9d66-4ec8-9c40-07632ace83b4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Level</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#d3a954</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on2</objectName>
  <x>405.94</x>
  <y>184.2</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{6fa42161-ada8-4ca1-a785-00e8d9ca3d0c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>2</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>2</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on3</objectName>
  <x>458.48</x>
  <y>184.2</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{aeb8b307-415d-4a1f-83a6-edd57e6e525d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>3</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>3</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on4</objectName>
  <x>510.45</x>
  <y>184.2</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{28590fdc-f133-43b3-99b8-7d7c379d5f79}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>4</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>4</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on5</objectName>
  <x>353.97</x>
  <y>343.57</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{7a266b0a-9e69-4579-b3d5-bf911c9ae383}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>5</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>5</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on6</objectName>
  <x>405.94</x>
  <y>343.57</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{e04bef86-57d9-46fc-8e12-508e8b42f03f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>6</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>6</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on7</objectName>
  <x>458.48</x>
  <y>343.57</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{987ad683-ffda-4c02-ba76-fba80eef6f99}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>7</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>7</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>on8</objectName>
  <x>510.45</x>
  <y>343.57</y>
  <width>50.24</width>
  <height>50.24</height>
  <uuid>{eb86882f-def6-42b6-90ae-22f49f88a876}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Turn on to send audio to this channel</description>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>8</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>28</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#4a2600</color>
  <pressedColor>#f5943f</pressedColor>
  <borderColor>#564341</borderColor>
  <textColor>#9a9a9a</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>0</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>8</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15.5907</x>
  <y>297.9563</y>
  <width>85.4603</width>
  <height>27.1394</height>
  <uuid>{3112a9ff-3ad0-4640-be66-9c8f659b03c2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Note received</label>
  <alignment>left</alignment>
  <valignment>bottom</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15.5907</x>
  <y>344.7286</y>
  <width>85.4603</width>
  <height>27.1394</height>
  <uuid>{67bb9df3-11b5-4f60-a18d-7f0dd3cb6dd2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>CC received</label>
  <alignment>left</alignment>
  <valignment>bottom</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>displaycc</objectName>
  <x>45.0399</x>
  <y>366.6711</y>
  <width>145.5136</width>
  <height>25.9846</height>
  <uuid>{37470029-ec0e-4126-921e-eb82afe59857}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>MIDI input CC messages</description>
  <label>...</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#f3f3f3</color>
  <bgcolor mode="background">#272727</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>leveldb</objectName>
  <x>598.8</x>
  <y>93.54</y>
  <width>93.54</width>
  <height>93.54</height>
  <uuid>{f8080f9c-7129-4dca-882f-9a3d2607106b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Sets the volume of the output signal</description>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>1.00000000</step>
  <value>-32.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#ffd88b</color>
  <textcolor>#ffd88b</textcolor>
  <backgroundColor>#343627</backgroundColor>
  <usebackground>true</usebackground>
  <border>0</border>
  <padding>5</padding>
  <borderColor>#555555</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>samplerate</objectName>
  <x>491.397</x>
  <y>20.7877</y>
  <width>62.363</width>
  <height>27.1394</height>
  <uuid>{650b8432-c87b-4a3c-8b0e-cbb2b482c252}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>48000</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>JetBrains Mono</font>
  <fontsize>16</fontsize>
  <precision>0</precision>
  <format/>
  <padding>2</padding>
  <color>#f57c00</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>nchnls_i</objectName>
  <x>644.4172</x>
  <y>20.7877</y>
  <width>31.1815</width>
  <height>27.1394</height>
  <uuid>{4fe7d33b-9e2f-41c1-9a8e-ef1d0f723b31}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Set number of channels in Edit|Configuration|Run</description>
  <label>2</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>JetBrains Mono</font>
  <fontsize>16</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#f57c00</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>397.8526</x>
  <y>20.7877</y>
  <width>93.5444</width>
  <height>27.1394</height>
  <uuid>{9abf6954-2dc5-492c-bfb6-d4d40850f9f9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Sample Rate</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#cdcdcd</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>561.2666</x>
  <y>20.7877</y>
  <width>83.1506</width>
  <height>27.1394</height>
  <uuid>{eaacf58e-e1b3-4a36-8cc7-18bc45a9d98f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Set number of channels in Edit|Configuration|Run</description>
  <label>Channels</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#cdcdcd</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>spmenu</objectName>
  <x>4.042</x>
  <y>613.2357</y>
  <width>93.5444</width>
  <height>28.8717</height>
  <uuid>{a8934883-bf45-4155-be13-834e1b5f9a9b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Spectrograph channel</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>None</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 1</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 2</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 3</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 4</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 5</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 6</name>
    <value>6</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 7</name>
    <value>7</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Input 8</name>
    <value>8</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#3e3e3e</bgcolor>
  <foreground>#bed0d4</foreground>
  <bordercolor>#758284</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>572.8153</x>
  <y>232.1288</y>
  <width>101.0511</width>
  <height>23.0974</height>
  <uuid>{8afe76f5-61f5-4669-b921-f9520406a099}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Signal Type</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#ababab</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>signalfreq</objectName>
  <x>680.2182</x>
  <y>255.2262</y>
  <width>37.5333</width>
  <height>28.8717</height>
  <uuid>{53268cff-714e-423a-902b-7351141be7ec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Frequency of the generated signal (saw, sine)</description>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <color>#f57c00</color>
  <bgcolor mode="background">#272727</bgcolor>
  <value>1000.00000000</value>
  <step>1.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>4000.00000000</maximum>
  <bordercolor>#758284</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>1</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>683.1053</x>
  <y>232.1288</y>
  <width>31.1815</width>
  <height>23.0974</height>
  <uuid>{ae79f074-43a6-4d48-965c-5f07fcc4d3ac}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Hz</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#a4a4a4</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>fftsize</objectName>
  <x>98.7413</x>
  <y>613.2357</y>
  <width>93.5444</width>
  <height>28.8717</height>
  <uuid>{13bbe66e-eb51-4cd5-b44e-59eb1ee3e6dd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>FFT size</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>2048</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>4096</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>8192</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#3e3e3e</bgcolor>
  <foreground>#bed0d4</foreground>
  <bordercolor>#758284</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>display</objectName>
  <x>45.6173</x>
  <y>320.4763</y>
  <width>145.5136</width>
  <height>25.9846</height>
  <uuid>{23d21873-0a2e-49e7-826a-9c6e4613e89a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>MIDI input notes</description>
  <label>...</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#f3f3f3</color>
  <bgcolor mode="background">#272727</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in2</objectName>
  <x>62.363</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{dff5c758-6ef9-4c17-9096-68c25c5fafb8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in1</objectName>
  <x>21.9425</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{733f880f-dbe6-43bd-93dc-ec633a0f78c3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in3</objectName>
  <x>103.9383</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{00719c73-78e7-477c-89e0-027caab08d48}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in4</objectName>
  <x>143.7813</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{fb742b82-b354-4ab5-8cee-d4579f1a1c98}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in5</objectName>
  <x>185.3566</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{6afdf700-3d48-40e3-ab43-ea1f3679820f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in6</objectName>
  <x>225.777</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{826da4a0-55e9-4d35-99b4-b20e1f1d33c7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in7</objectName>
  <x>266.7749</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{27bf4ddf-2e7c-4b4f-8ca1-9b6ff75d697d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>in8</objectName>
  <x>307.1953</x>
  <y>85.4603</y>
  <width>14.4359</width>
  <height>145.5136</height>
  <uuid>{92b27e66-4065-4726-816f-3752986b8659}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b9b9b9</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b9b9b9</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb2</objectName>
  <x>51.9691</x>
  <y>255.2262</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{647cc93d-f278-474f-9efe-397ef1e22adf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-14</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb1</objectName>
  <x>10.3938</x>
  <y>255.2262</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{6020d615-b765-4bca-97e3-810a3c0774f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-14</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb3</objectName>
  <x>92.967</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{5cf612a7-df07-4cfe-9e01-c0c98c58bbf4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb4</objectName>
  <x>133.3874</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{da01e34b-57da-4892-987b-e7e485337a33}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb5</objectName>
  <x>173.8079</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{7f7b5c97-21e7-4d2e-9aae-ae28d9c742bf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb6</objectName>
  <x>214.8057</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{21644b5f-836d-4ce7-9ea3-af25e6fbe72a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb7</objectName>
  <x>255.2262</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{47deccba-ed76-4ecc-8ec3-7dd1025ea175}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>indb8</objectName>
  <x>295.6466</x>
  <y>256.381</y>
  <width>37.5333</width>
  <height>21.9425</height>
  <uuid>{880c3f40-c68f-4e45-ad37-c90f82946c9e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Input level in dB</description>
  <label>-inf</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#55ff7f</color>
  <bgcolor mode="background">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>nchnls</objectName>
  <x>677.9084</x>
  <y>20.7877</y>
  <width>31.1815</width>
  <height>27.1394</height>
  <uuid>{86f8803b-048b-41bc-9064-fa11c48d4e79}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Set number of channels in Edit|Configuration|Run</description>
  <label>2</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>JetBrains Mono</font>
  <fontsize>16</fontsize>
  <precision>0</precision>
  <format/>
  <padding>5</padding>
  <color>#f57c00</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>667.5146</x>
  <y>20.7877</y>
  <width>20.7877</width>
  <height>27.1394</height>
  <uuid>{2304a8df-ac5e-4dad-b602-bbae9fc2f372}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>/</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#cdcdcd</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>4.042</x>
  <y>403.0495</y>
  <width>726.9904</width>
  <height>206.1442</height>
  <uuid>{2c259d7a-7d19-424b-84d2-d9b074f300ff}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Click on the spectrograph to show
frequency and note of the nearest peak</description>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>kaiser</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>16000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>line</rendermode>
  <source>audio</source>
  <userealfreqs>true</userealfreqs>
  <decimate>true</decimate>
  <pointsize>3</pointsize>
  <pointopacity>0.95</pointopacity>
  <gausswidth>25</gausswidth>
  <gausspower>false</gausspower>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#aaff7f</foreground>
  <gridcolor>#00a34c</gridcolor>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>570.5055</x>
  <y>286.4076</y>
  <width>145.5136</width>
  <height>101.0511</height>
  <uuid>{14f06bba-795a-403a-95bc-3574e2dcd449}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Shows the signal sent to the outputs</description>
  <objectName2>scope</objectName2>
  <value>-255.00000000</value>
  <type>scope</type>
  <source>named</source>
  <zoomx>2.00000000</zoomx>
  <zoomy>4.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>TriggerUp</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#92ff60</foreground>
  <gridcolor>#50a11b</gridcolor>
  <showoverlay>false</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>ccin</objectName>
  <x>17.9005</x>
  <y>366.6711</y>
  <width>25.9846</width>
  <height>25.9846</height>
  <uuid>{936f837c-ae15-4b39-9deb-f46ccf6f9b52}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Blinks when a CC message is received</description>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#303030</color>
  <borderColor>#adadad</borderColor>
  <textColor>#009ae7</textColor>
  <borderWidth>0</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>0</padding>
  <checkstyle>full</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>notein</objectName>
  <x>18.4779</x>
  <y>320.4763</y>
  <width>25.9846</width>
  <height>25.9846</height>
  <uuid>{1791981f-e22f-4faa-b2df-5f1e9513bc34}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Blinks when a MIDI note is received</description>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#303030</color>
  <borderColor>#adadad</borderColor>
  <textColor>#ff8045</textColor>
  <borderWidth>0</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>0</padding>
  <checkstyle>full</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu1</objectName>
  <x>368.4034</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{c78ec7ef-8adf-40ae-b182-74ac0ad48839}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu2</objectName>
  <x>423.8371</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{9286b1ba-3211-49d1-a944-89f2d9b8d4f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu3</objectName>
  <x>474.0739</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{14e2b763-0e52-49c0-b5bf-d2137df59748}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu4</objectName>
  <x>527.1979</x>
  <y>84.3055</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{95b70f17-b0cb-473b-9428-a37f3dc8c298}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu5</objectName>
  <x>371.868</x>
  <y>245.9872</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{c951ca8a-2e28-4f95-b064-42583a369a44}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu6</objectName>
  <x>422.6822</x>
  <y>245.9872</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{38950321-4bda-47d8-a7b0-cd66afe71519}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu7</objectName>
  <x>474.6514</x>
  <y>245.9872</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{2ad614e3-3ce8-4670-93a9-7d23e85987ee}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu8</objectName>
  <x>527.1979</x>
  <y>245.9872</y>
  <width>14.4359</width>
  <height>93.5444</height>
  <uuid>{8a8d2f9b-74ee-4cb2-856b-72f2d5f89f81}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#b8b9ba</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#b8b9ba</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>624.7844</x>
  <y>159.372</y>
  <width>38.6881</width>
  <height>27.1394</height>
  <uuid>{773d6d03-2da1-41a6-8bd7-8a4201362f13}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>dB</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#d3a954</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
