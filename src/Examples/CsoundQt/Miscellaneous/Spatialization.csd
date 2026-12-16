<CsoundSynthesizer>
<CsOptions>
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

; example for CsoundQt
; joachim heintz
; 2nd version feb 2011

; initialize vbap setup (in total 15 speakers for the different configurations)
; speaker number: 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
vbaplsinit(2, 15, -45, -22.5, 0, 22.5, 45, 67.5, 90, 112.5, 135, 157.5, -157.5, -135, -112.5, -90, -67.5)
; note that the method applied here is not really as it should.
; it's just used for being able to switch between the different configurations.
; actually, you should have the following setups:
; quadro: vbaplsinit 2, 4, -45, 45, 135, -135
; 5.0: vbaplsinit 2, 5, -45, 0, 45, 135, -135
; octo: vbaplsinit 2, 8, -22.5, 22.5, 67.5, 112.5, 157.5, -157.5, -112.5, -67.5

opcode XYToDegr(kx:k, ky:k, idir:o):(k, k)
  ; transforms the xy values in the range 0-1 (for instance from a CsoundQt controller
  ; widget) to degrees (anticlockwise or clockwise) and returns the radius in relation to
  ; the middle point
  ; idir=0 (default): anticlockwise; any other value = clockwise
  ka = kx - 0.5
  kb = ky - 0.5
  krad = sqrt(ka*ka + kb*kb)
  kazi_cos = cosinv(kb/krad)
  kazi_rad = (kx < 0.5 ? kazi_cos : 2*$M_PI-kazi_cos)  ; radians
  kazi_degr = (kazi_rad / (2*$M_PI)) * 360             ; degrees anticlockwise
  kdegr = (idir == 0 ? kazi_degr : 360 - kazi_degr)
  xout(kdegr, krad)
endop


instr 1
  ; gui input
  kconfig0 init -1
  kconfig = chnget("config")
  kmethod = chnget("method")
  Sfile = chnget("_Browse1")
  kchn1 = chnget("chn1")
  kchn2 = chnget("chn2")
  kchn3 = chnget("chn3")
  kchn4 = chnget("chn4")
  kchn5 = chnget("chn5")
  kchn6 = chnget("chn6")
  kchn7 = chnget("chn7")
  kchn8 = chnget("chn8")
  kx = chnget("x")
  ky = chnget("y")
  kgaindb = chnget("gaindb")
  kinsel = chnget("inputsel")
  kinchan = chnget("inchan")
  kgaindblive = chnget("gaindblive")
  kTrigDisp = metro(10)

  ; audio signal
  a0, a1, a2, a3, a4, a5, a6, a7, a8 init 0
  
  if kinsel == 0 then  ; sound file input
    asound = diskin2(Sfile, 1, 0, 1)[0]
    asound *= ampdb(kgaindb)
  elseif kinsel == 1 then  ; live input
    asound = inch(kinchan) *  ampdb(kgaindblive)
  else  ; noise / test signal
    asound = pinkish(.25)
  endif

  vuin:k = lagud(dbamp(rms(asound)+0.000001), 0.05, 0.5)
  if metro(30) == 1 then
    chnset(vuin, "livein")
  endif

  ; show input values
  chnset(kgaindb, "dbout")
  chnset(kgaindblive, "dboutlive")

  ; transform xy controller output to angle and radius
  kazi, kradius = XYToDegr(kx, ky)

  ; calculate vbap and route vbap output
  if kmethod == 0 then
    kazi    = 360 - kazi
    kspread = 100 - kradius * 150
    if kconfig == 0 then  ; stereo uses speaker 14 and 7 of vbaplsinit setup
      a0, a0, a0, a0, a0, a0, a2, a0, a0, a0, a0, a0, a0, a1, a0, a0 vbap16 asound, kazi, 0, kspread
      clear a3, a4, a5, a6, a7, a8
    elseif kconfig == 1 then  ; quadro uses speakers 1, 5, 9, 12 of vbaplsinit setup
      a1, a0, a0, a0, a2, a0, a0, a0, a3, a0, a0, a4, a0, a0, a0, a0 vbap16 asound, kazi, 0, kspread
      clear a5, a6, a7, a8
    elseif kconfig == 2 then  ; 5.0 uses speakers 2, 3, 4, 10, 11 of vbaplsinit setup
      a0, a1, a2, a3, a0, a0, a0, a0, a0, a4, a5, a0, a0, a0, a0, a0 vbap16 asound, kazi, 0, kspread
      clear a6, a7, a8
    else  ; octo uses speakers 2,4,6,8,10,11,13,15 of vbaplsinit setup
      a0, a1, a0, a2, a0, a3, a0, a4, a0, a5, a6, a0, a7, a0, a8, a0 vbap16 asound, kazi, 0, kspread
    endif

    ; calculate ambisonics and route output
  elseif kmethod == 1 then  ; first order
    aw, ax, ay, az bformenc1 asound, kazi, 0
    if kconfig == 0 then  ; stereo
      a1, a2 bformdec1 1, aw, ax, ay, az
      clear a3, a4, a5, a6, a7, a8
    elseif kconfig == 1 then  ; quadro
      a1, a4, a3, a2 bformdec1 2, aw, ax, ay, az
      clear a5, a6, a7, a8
    elseif kconfig == 2 then  ; 5.0
      a1, a3, a2, a5, a4 bformdec1 3, aw, ax, ay, az
      clear a6, a7,a8
    elseif kconfig == 3 then  ; octo
      a1, a8, a7, a6, a5, a4, a3, a2 bformdec1 4, aw, ax, ay, az
    endif
  elseif kmethod == 2 then  ; second order
    aw, ax, ay, az, ar, as, at, au, av bformenc1 asound, kazi, 0
    if kconfig == 0 then  ; stereo
      a1, a2 bformdec1 1, aw, ax, ay, az, ar, as, at, au, av
      clear a3, a4, a5, a6, a7, a8
    elseif kconfig == 1 then  ; quadro
      a1, a4, a3, a2 bformdec1 2, aw, ax, ay, az, ar, as, at, au, av
      clear a5, a6, a7, a8
    elseif kconfig == 2 then  ; 5.0
      a1, a3, a2, a5, a4 bformdec1 3, aw, ax, ay, az, ar, as, at, au, av
      clear a6, a7, a8
    elseif kconfig == 3 then  ; octo
      a1, a8, a7, a6, a5, a4, a3, a2 bformdec1 4, aw, ax, ay, az, ar, as, at, au, av
    endif
  elseif kmethod == 3 then  ; third order
    aw, ax, ay, az, ar, as, at, au, av, ak, al, am, an, ao, ap, aq bformenc1 asound, kazi, 0
    if kconfig == 0 then  ; stereo
      a1, a2 bformdec1 1, aw, ax, ay, az, ar, as, at, au, av, ak, al, am, an, ao, ap, aq
      clear a3, a4, a5, a6, a7 ,a8
    elseif kconfig == 1 then  ; quadro
      a1, a4, a3, a2 bformdec1 2, aw, ax, ay, az, ar, as, at, au, av, ak, al, am, an, ao, ap, aq
      clear a5, a6, a7, a8
    elseif kconfig == 2 then  ; 5.0
      a1, a3, a2, a5, a4 bformdec1 3, aw, ax, ay, az, ar, as, at, au, av, ak, al, am, an, ao, ap, aq
      clear a6, a7, a8
    elseif kconfig == 3 then  ; octo
      a1, a8, a7, a6, a5, a4, a3, a2 bformdec1 4, aw, ax, ay, az, ar, as, at, au, av, ak, al, am, an, ao, ap, aq
    endif
  endif

  ; send audio out
  outch(kchn1, a1, kchn2, a2, kchn3, a3, kchn4, a4, kchn5, a5, kchn6, a6, kchn7, a7, kchn8, a8)

  ; show azi and spread
  chnset(kspread, "spr")
  chnset(kazi,    "azi")

  ; show config
  if kconfig != kconfig0 then
    kconfig0 = kconfig
    if kconfig == 0 then  ; stereo
      SstL = sprintfk("%d", 1)
      SstR = sprintfk("%d", 2)
      SFL = sprintfk("%s", "")
      SFR = sprintfk("%s", "")
      SC = sprintfk("%s", "")
      SRR = sprintfk("%s", "")
      SRL = sprintfk("%s", "")
      Socto1 = sprintfk("%s", "")
      Socto2 = sprintfk("%s", "")
      Socto3 = sprintfk("%s", "")
      Socto4 = sprintfk("%s", "")
      Socto5 = sprintfk("%s", "")
      Socto6 = sprintfk("%s", "")
      Socto7 = sprintfk("%s", "")
      Socto8 = sprintfk("%s", "")
    elseif kconfig == 1 then  ; quadro
      SFL = sprintfk("%d", 1)
      SFR = sprintfk("%d", 2)
      SRR = sprintfk("%d", 3)
      SRL = sprintfk("%d", 4)
      SstL = sprintfk("%s", "")
      SstR = sprintfk("%s", "")
      SC = sprintfk("%s", "")
      Socto1 = sprintfk("%s", "")
      Socto2 = sprintfk("%s", "")
      Socto3 = sprintfk("%s", "")
      Socto4 = sprintfk("%s", "")
      Socto5 = sprintfk("%s", "")
      Socto6 = sprintfk("%s", "")
      Socto7 = sprintfk("%s", "")
      Socto8 = sprintfk("%s", "")
    elseif kconfig == 2 then      ; 5.0
      Socto1 = sprintfk("%d", 1)  ; according to the bformdec1 manual page,
      SC = sprintfk("%d", 2)      ; the
      Socto2 = sprintfk("%d", 3)  ; 4 speakers in the corners
      Socto5 = sprintfk("%d", 4)  ; are closer to octo
      Socto6 = sprintfk("%d", 5)  ; than to quadro position
      SstL = sprintfk("%s", "")
      SstR = sprintfk("%s", "")
      SFL = sprintfk("%s", "")
      SFR = sprintfk("%s", "")
      SRR = sprintfk("%s", "")
      SRL = sprintfk("%s", "")
      Socto3 = sprintfk("%s", "")
      Socto4 = sprintfk("%s", "")
      Socto7 = sprintfk("%s", "")
      Socto8 = sprintfk("%s", "")
    elseif kconfig == 3 then  ; octo
      Socto1 = sprintfk("%d", 1)
      Socto2 = sprintfk("%d", 2)
      Socto3 = sprintfk("%d", 3)
      Socto4 = sprintfk("%d", 4)
      Socto5 = sprintfk("%d", 5)
      Socto6 = sprintfk("%d", 6)
      Socto7 = sprintfk("%d", 7)
      Socto8 = sprintfk("%d", 8)
      SstL = sprintfk("%s", "")
      SstR = sprintfk("%s", "")
      SC = sprintfk("%s", "")
      SFL = sprintfk("%s", "")
      SFR = sprintfk("%s", "")
      SRR = sprintfk("%s", "")
      SRL = sprintfk("%s", "")
    endif
    
    chnset(SstL,   "stL")
    chnset(SstR,   "stR")
    chnset(SFL,    "FL")
    chnset(SFR,    "FR")
    chnset(SRR,    "RR")
    chnset(SRL,    "RL")
    chnset(SC,     "C")
    chnset(Socto1, "octo1")
    chnset(Socto2, "octo2")
    chnset(Socto3, "octo3")
    chnset(Socto4, "octo4")
    chnset(Socto5, "octo5")
    chnset(Socto6, "octo6")
    chnset(Socto7, "octo7")
    chnset(Socto8, "octo8")  
  endif
  
  ; show audio output
  out1:k = lagud(dbamp(rms(a1)+0.000001), 0.05, 0.5)
  out2:k = lagud(dbamp(rms(a2)+0.000001), 0.05, 0.5)
  out3:k = lagud(dbamp(rms(a3)+0.000001), 0.05, 0.5)
  out4:k = lagud(dbamp(rms(a4)+0.000001), 0.05, 0.5)
  out5:k = lagud(dbamp(rms(a5)+0.000001), 0.05, 0.5)
  out6:k = lagud(dbamp(rms(a6)+0.000001), 0.05, 0.5)
  out7:k = lagud(dbamp(rms(a7)+0.000001), 0.05, 0.5)
  out8:k = lagud(dbamp(rms(a8)+0.000001), 0.05, 0.5)
  
  if metro(30) == 1 then
    chnset(out1, "out1")
    chnset(out2, "out2")
    chnset(out3, "out3")
    chnset(out4, "out4")
    chnset(out5, "out5")
    chnset(out6, "out6")
    chnset(out7, "out7")
    chnset(out8, "out8")    
  endif
  
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>







<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>425</x>
 <y>52</y>
 <width>745</width>
 <height>646</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#c1b5b5</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBController" version="2">
  <objectName>x</objectName>
  <x>41</x>
  <y>130</y>
  <width>291</width>
  <height>291</height>
  <uuid>{5e148229-03df-4141-9486-525624c1fbed}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>y</objectName2>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.00687285</xValue>
  <yValue>0.53385417</yValue>
  <type>point</type>
  <pointsize>20</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#3cb646</borderColor>
  <borderWidth>1</borderWidth>
  <color>#00ea00</color>
  <randomizable group="0" mode="both">false</randomizable>
  <bgcolor>#232323</bgcolor>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>azi</objectName>
  <x>68</x>
  <y>478</y>
  <width>80</width>
  <height>34</height>
  <uuid>{0577b52b-2045-446c-a5a3-9a617ad871a1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>86.073</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>spr</objectName>
  <x>181</x>
  <y>478</y>
  <width>134</width>
  <height>36</height>
  <uuid>{275179fa-a22e-4a00-b0b6-0a5ac7686767}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>45.207</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>68</x>
  <y>454</y>
  <width>81</width>
  <height>33</height>
  <uuid>{1373e8d6-1d04-45fe-bc43-e038ec757e15}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Azimuth</label>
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
  <x>181</x>
  <y>454</y>
  <width>135</width>
  <height>34</height>
  <uuid>{18d339a7-88cd-481a-9d44-28444fb95118}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Spread (VBAP)</label>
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
  <x>533</x>
  <y>330</y>
  <width>159</width>
  <height>61</height>
  <uuid>{b0d93b81-7919-4c1a-804a-6ec74b229f6b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Speaker
Configuration</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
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
  <objectName>config</objectName>
  <x>561</x>
  <y>385</y>
  <width>101</width>
  <height>34</height>
  <uuid>{95ca37f2-69fb-4fee-9777-91d96def2e4c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Stereo</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Quadro</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>5.0</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Octo</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#f3e4e4</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#ab8787</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>524</y>
  <width>397</width>
  <height>188</height>
  <uuid>{73269565-546a-49ff-a2ba-8f97b4be21dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>For VBAP, the results given here are not as clean as they are if you use a proper vbaplsinit configuration. See the comment at the orchestra header for more.

Note that for Ambisonics the theoretical minimum for speakers are 4 (1st order), 6 (2nd order) or 8 (3rd order). But sometimes errors may sound good.

The Stereo configuration is more for fun. In general, use pan2 for this case.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>10</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#ddcfcf</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn1</objectName>
  <x>24</x>
  <y>771</y>
  <width>52</width>
  <height>27</height>
  <uuid>{745c8cba-6467-4659-9d40-ec087f7772a5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>501</x>
  <y>456</y>
  <width>213</width>
  <height>34</height>
  <uuid>{e2268fc2-cf52-45fa-b654-a8c601f1ccd5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Output </label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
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
  <objectName>chn2</objectName>
  <x>85</x>
  <y>772</y>
  <width>52</width>
  <height>27</height>
  <uuid>{19ec1833-8ce6-4442-a859-7279b5e3ddc1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>2</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn3</objectName>
  <x>145</x>
  <y>772</y>
  <width>52</width>
  <height>27</height>
  <uuid>{313fcf20-6a83-4d8a-98e2-3add34c94a4a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>3</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn4</objectName>
  <x>206</x>
  <y>773</y>
  <width>52</width>
  <height>27</height>
  <uuid>{34e8adc1-1b29-43b9-b3f9-cf7b993af60d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>4</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn5</objectName>
  <x>268</x>
  <y>772</y>
  <width>52</width>
  <height>27</height>
  <uuid>{ec7045f9-c406-454d-8541-f2a07c64cbc4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>5</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn6</objectName>
  <x>329</x>
  <y>773</y>
  <width>52</width>
  <height>27</height>
  <uuid>{9f018654-8404-43c5-a2bb-9c207144bcd6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>6</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn7</objectName>
  <x>390</x>
  <y>773</y>
  <width>52</width>
  <height>27</height>
  <uuid>{8af8cf71-dce7-49c4-be2b-c8ef25dd5990}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>7</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>chn8</objectName>
  <x>451</x>
  <y>774</y>
  <width>52</width>
  <height>27</height>
  <uuid>{35dfa325-e805-4129-b04d-aa970089b9a5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>1e+12</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>8</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>375</x>
  <y>331</y>
  <width>144</width>
  <height>60</height>
  <uuid>{98e48abf-89ce-48e5-bbb5-25a6fb9ef873}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Spatialization
Method</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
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
  <objectName>method</objectName>
  <x>400</x>
  <y>385</y>
  <width>101</width>
  <height>34</height>
  <uuid>{a6540d5f-318c-41e4-97d6-d853181689d1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>VBAP</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Ambi1st</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Ambi2nd</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Ambi3rd</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#f3e4e4</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#ab8787</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>FL</objectName>
  <x>26</x>
  <y>89</y>
  <width>28</width>
  <height>37</height>
  <uuid>{2baa3b91-94d6-44fe-b83d-d86b7b331a42}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>FR</objectName>
  <x>318</x>
  <y>89</y>
  <width>28</width>
  <height>37</height>
  <uuid>{c27fd2f8-c8e3-4c40-8315-ec135aeb65b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>RR</objectName>
  <x>322</x>
  <y>424</y>
  <width>28</width>
  <height>37</height>
  <uuid>{639850a5-f39d-413e-8ca0-8dccbd60c62c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>RL</objectName>
  <x>25</x>
  <y>421</y>
  <width>28</width>
  <height>37</height>
  <uuid>{507437ed-cec9-4681-9ea6-20121b0fde0f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>C</objectName>
  <x>167</x>
  <y>90</y>
  <width>28</width>
  <height>37</height>
  <uuid>{30abeef6-7a3d-49eb-85fe-70e1049e6e90}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo1</objectName>
  <x>101</x>
  <y>89</y>
  <width>28</width>
  <height>37</height>
  <uuid>{9d9f3f92-27b0-46cc-912b-acb665e487b9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo2</objectName>
  <x>234</x>
  <y>90</y>
  <width>28</width>
  <height>37</height>
  <uuid>{c8a7b62e-c4c6-4831-bc72-360ab59f3498}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo3</objectName>
  <x>330</x>
  <y>179</y>
  <width>28</width>
  <height>37</height>
  <uuid>{3e3bf62b-ae18-41f9-9e36-d3b2ed4367ae}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo4</objectName>
  <x>331</x>
  <y>312</y>
  <width>28</width>
  <height>37</height>
  <uuid>{a6eaacb0-e827-44d0-a122-c2aab6349912}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo6</objectName>
  <x>101</x>
  <y>419</y>
  <width>28</width>
  <height>37</height>
  <uuid>{7c78c72d-d97c-48fa-9bef-bca3a1717fb8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo5</objectName>
  <x>234</x>
  <y>420</y>
  <width>28</width>
  <height>37</height>
  <uuid>{0041afed-f6ad-444c-90c4-3bf7a3649ccb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo8</objectName>
  <x>12</x>
  <y>179</y>
  <width>28</width>
  <height>37</height>
  <uuid>{16ef8121-5396-477b-a814-f9cb020493f9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>octo7</objectName>
  <x>12</x>
  <y>314</y>
  <width>28</width>
  <height>37</height>
  <uuid>{e7be0a3a-37a6-419e-9e5d-af599c68a249}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>517</x>
  <y>773</y>
  <width>81</width>
  <height>33</height>
  <uuid>{deb50516-3eb8-4e8a-a104-9b624c7bec29}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Routing</label>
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
  <x>395</x>
  <y>468</y>
  <width>134</width>
  <height>29</height>
  <uuid>{af14ba94-8301-47b6-ae1a-25b3768524a5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <label>Logical Channel</label>
  <alignment>right</alignment>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>stL</objectName>
  <x>14</x>
  <y>251</y>
  <width>28</width>
  <height>37</height>
  <uuid>{d9443bce-ee55-4c3f-804c-7bedf8ac269b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>1</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>stR</objectName>
  <x>330</x>
  <y>250</y>
  <width>28</width>
  <height>37</height>
  <uuid>{6804ad44-12a5-4364-a9f6-d1e3fc06dd4f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>2</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>16</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>432</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{4d539943-c6c2-4a79-ab29-9db999c30a28}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>1</label>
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
  <x>480</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{e7407dce-f3f2-49c6-81fb-1656016f0c29}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>2</label>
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
  <x>528</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{50ca51fe-aed6-4bcd-a8c4-bfd5a5ec49fe}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>3</label>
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
  <x>576</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{2cebbd48-b449-48b3-b17d-639b903f5eda}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>4</label>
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
  <x>625</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{1d7f60ff-438c-4ef7-8de0-d7802ec8f995}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>5</label>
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
  <x>674</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{04fda73d-d74b-4b06-bb47-dd6e1261c224}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>6</label>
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
  <x>723</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{46c542da-feab-47e6-9075-8ed9fc77a6f9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>7</label>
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
  <x>772</x>
  <y>492</y>
  <width>38</width>
  <height>34</height>
  <uuid>{3e2117f1-dc8d-48bf-8eb1-8475d7962eca}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>8</label>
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
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse1</objectName>
  <x>665</x>
  <y>82</y>
  <width>113</width>
  <height>33</height>
  <uuid>{18fd38bd-5934-4738-a82d-8408b5cc9abd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>/home/em/dev/forks/CsoundQt/src/Examples/SourceMaterials/808loopMono.wav</stringvalue>
  <text>Open File</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#f3e4e4</color>
  <pressedColor>#9d8888</pressedColor>
  <borderColor>#828282</borderColor>
  <textColor>#343434</textColor>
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
  <x>20</x>
  <y>15</y>
  <width>770</width>
  <height>50</height>
  <uuid>{f3f21629-5cab-4c50-a594-46213a503e87}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>SPATIALIZATION WITH VBAP AND AMBISONICS</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>30</fontsize>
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
  <x>355</x>
  <y>82</y>
  <width>150</width>
  <height>34</height>
  <uuid>{d9071faa-6667-4dbf-9a97-34cd7235c636}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Select</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>inputsel</objectName>
  <x>502</x>
  <y>82</y>
  <width>158</width>
  <height>34</height>
  <uuid>{648ab791-c494-4111-8352-2cb7a3705f13}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Soundfile</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Live</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Noise (-12dB)</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#f3e4e4</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#ab8787</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>394</x>
  <y>129</y>
  <width>111</width>
  <height>34</height>
  <uuid>{e3801197-4d32-4f38-9077-2943ab90fd49}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Channel</label>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>inchan</objectName>
  <x>502</x>
  <y>131</y>
  <width>68</width>
  <height>30</height>
  <uuid>{3dab6935-ec45-4471-b38e-85c2a6318061}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>100</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>gaindb</objectName>
  <x>586</x>
  <y>267</y>
  <width>180</width>
  <height>27</height>
  <uuid>{fccbda71-c3c0-4b0b-9c1f-40769da4cf27}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-12.00000000</minimum>
  <maximum>12.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.73333333</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f7e8e8</bgcolor>
  <foreground>#9a7777</foreground>
  <fillcolor>#e5b1b1</fillcolor>
  <bordercolor>#a88282</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>gaindblive</objectName>
  <x>585</x>
  <y>217</y>
  <width>180</width>
  <height>27</height>
  <uuid>{8d1c283e-0003-4ca0-9f4d-043adc84e8f2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-12.00000000</minimum>
  <maximum>12.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-3.46666667</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f7e8e8</bgcolor>
  <foreground>#9a7777</foreground>
  <fillcolor>#e5b1b1</fillcolor>
  <bordercolor>#a88282</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>livein</objectName>
  <x>384</x>
  <y>217</y>
  <width>185</width>
  <height>23</height>
  <uuid>{91d25ad2-ab65-428d-b2d4-23797e89a4e5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-70.00000000</minimum>
  <maximum>12.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out1</objectName>
  <x>439</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{a9111762-38b9-488c-8dd7-c26d9da40a75}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out2</objectName>
  <x>487</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{fd91e8f1-1b9f-4dce-a962-00cf22379fe4}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out3</objectName>
  <x>535</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{94c69bc5-85f2-44ad-898c-ad7fca701464}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out4</objectName>
  <x>584</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{c75672c7-50f6-4daa-b363-fa954477400f}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out5</objectName>
  <x>633</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{a3c9a9aa-a9d1-4c6d-a074-761c096f1450}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out6</objectName>
  <x>682</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{da9c3a79-1307-45f4-9b30-3ba4753e7794}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out7</objectName>
  <x>731</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{277a682c-6381-4c1c-93fa-6b7f325a2ec1}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>out8</objectName>
  <x>780</x>
  <y>521</y>
  <width>23</width>
  <height>184</height>
  <uuid>{626bbfc7-f69f-4a10-9961-038a1ec033e5}</uuid>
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
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>dboutlive</objectName>
  <x>709</x>
  <y>218</y>
  <width>81</width>
  <height>36</height>
  <uuid>{eba756f6-e9b0-4341-92de-faef657d79d9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>-3.5 dB</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format>%.1f dB</format>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>dbout</objectName>
  <x>713</x>
  <y>269</y>
  <width>81</width>
  <height>36</height>
  <uuid>{83a91c31-6833-432e-ba05-32b4eec2c7ad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>3.7 dB</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <format>%.1f dB</format>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>595</x>
  <y>216</y>
  <width>63</width>
  <height>35</height>
  <uuid>{b5373098-14ac-47aa-9b91-1de9094d02b5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Gain</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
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
  <x>595</x>
  <y>265</y>
  <width>63</width>
  <height>35</height>
  <uuid>{5ace8f0d-bca1-418b-9bf3-2ff075f19f3d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Signal</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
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
</bsbPanel>
