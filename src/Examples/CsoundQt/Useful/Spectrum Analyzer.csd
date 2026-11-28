<CsoundSynthesizer>
<CsInstruments>

A4 = 442

gi_fftSizes[] = [2048, 4096, 8192, 16384]
gk_fftSize    = init(4096)
gk_peakFreq   = init(0)
gk_peakGain   = init(0)

gi_refreshRates[] = [10, 12, 15, 18, 20, 24, 30]
gk_refreshRate    = init(20)


instr PlayPeak
  ; play the detected peak frequency
  kamp  = ampdb(gk_peakGain)
  apeak = oscili(kamp, sc_lag(gk_peakFreq, 0.1))
  apeak *= linsegr:a(0, 0.1, 1, 0.1, 0)
  outch 1, apeak
endin

instr Spectrum
  k0 = chnget("ch1")
  k1 = chnget("ch2")
  k2 = chnget("ch3")
  k3 = chnget("ch4")
  kplayPeak   = chnget("playpeak")
  kfilterlow  = chnget("filterlow")
  kinGain     = chnget("ingain")
  gk_peakGain = chnget("peakgain")
  krefreshRateIdx = chnget("refreshrateidx")
  kfftSizeIndex   = chnget("fftsize")
  
  ; We need to use chnget to receive the peak information
  kpeak = chnget("peak")
  khasPeak = kpeak > 0 ? 1:0
  gk_peakFreq = samphold(kpeak, khasPeak)

  if kplayPeak == 1 && changed(khasPeak) == 1 then
    if khasPeak == 1 then
      schedulek(PlayPeak, 0, -1)
    else
      turnoff2(PlayPeak, 0, 1)
    endif
  endif

  kfftSize = gi_fftSizes[kfftSizeIndex]
  krefreshRate = gi_refreshRates[krefreshRateIdx]

  if kfftSize != gk_fftSize || krefreshRate != gk_refreshRate then
    gk_fftSize = kfftSize
    gk_refreshRate = krefreshRate
    reinit dispReset
  endif

  a0 inch 1
  a1 inch 2
  a2 = init(0)
  a3 = init(0)
  a0 *= k0
  a1 *= k1
  if nchnls > 2 then
    a2 inch 3
    a2 *= k2
    if nchnls > 3 then
      a3 inch 4
      a3 *= k3
    endif
  endif

  amix = sum(a0, a1, a2, a3)
  amix *= ampdb(kinGain)

  ; filter low frequencies from spectrum
  if kfilterlow == 1 then
    aspectrum = pareq(amix, 30, 0, 0.05, 1)
  else
    aspectrum = amix
  endif

  denorm aspectrum

dispReset:
  iperiod = 1/i(gk_refreshRate)
  print iperiod
  dispfft aspectrum, iperiod, i(gk_fftSize)

endin

instr PostInit
  ; this needs to run at a point where the fft curve already
  ; exists, which, depending on gk_fftSize, is, at the latest,
  ; 16384 / sr (16384 / 44100 = 0.37...)
  outvalue "spectrum/findfft", "aspectrum"
  outvalue "spectrum/peakchannel", "peak"
  for idx in [1 ... nchnls] do
    outvalue sprintfk("ch%d/enabled", idx), 1
  od
  if nchnls < 4 then
    for idx in [nchnls+1 ... 4] do
      outvalue sprintfk("ch%d/enabled", idx), 0
    od
  endif
  turnoff
endin


schedule "Spectrum", 0, -1
schedule "PostInit", 16384/sr + 0.01, -1

</CsInstruments>
<CsScore>

</CsScore>
</CsoundSynthesizer>

































<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>625</x>
 <y>177</y>
 <width>1051</width>
 <height>691</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#212121</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBGraph" version="2">
  <objectName>spectrum</objectName>
  <x>10</x>
  <y>58</y>
  <width>1000</width>
  <height>500</height>
  <uuid>{ae3dee92-fc91-44c4-9b0f-b8656a7eb4f3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Spectrum - Press mouse to show/play peak</description>
  <value>0</value>
  <objectName2/>
  <zoomx>8.00000000</zoomx>
  <zoomx>8.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <modex>lin</modex>
  <modey>lin</modey>
  <showSelector>false</showSelector>
  <showGrid>true</showGrid>
  <showTableInfo>false</showTableInfo>
  <showScrollbars>false</showScrollbars>
  <enableTables>false</enableTables>
  <enableDisplays>true</enableDisplays>
  <all>true</all>
  <bgcolor>#000000</bgcolor>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>ch1</objectName>
  <x>11</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{5aae7b7e-875a-492f-89cb-dbb779039dbe}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>ch2</objectName>
  <x>40</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{00c02e40-ab30-4c76-8737-0f1c375df75a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>ch3</objectName>
  <x>69</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{cb2805f4-c9ec-4a28-ba5c-459a2e3cec59}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>ch4</objectName>
  <x>98</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{2192eed2-7818-45d5-8593-200cb766966c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>false</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>fftsize</objectName>
  <x>145</x>
  <y>570</y>
  <width>80</width>
  <height>30</height>
  <uuid>{e3a55dea-950a-4c43-a7ef-50f107379f17}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
   <bsbDropdownItem>
    <name>16384</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#3e3e3e</bgcolor>
  <foreground>#bed0d4</foreground>
  <bordercolor>#4e5658</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>30</x>
  <y>600</y>
  <width>80</width>
  <height>25</height>
  <uuid>{342a2cbb-91b5-413b-9de1-aa82f1d74a0d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Channels</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#eff0f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>145</x>
  <y>600</y>
  <width>80</width>
  <height>25</height>
  <uuid>{09805d02-0ae6-4f4c-9c39-6b7e61fb1356}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>FFT Size</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>playpeak</objectName>
  <x>460</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{f8803c6a-6fba-459f-a113-0e33c0ff19d1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>435</x>
  <y>600</y>
  <width>80</width>
  <height>25</height>
  <uuid>{67e8666d-183c-491d-b465-61d7a1a218d5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Play peak</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#eff0f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>ingain</objectName>
  <x>585</x>
  <y>565</y>
  <width>56</width>
  <height>56</height>
  <uuid>{ce2ca6ad-fa91-4b89-a2eb-7c092f529f22}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>1</midichan>
  <midicc>7</midicc>
  <description>Input Gain (dB)</description>
  <minimum>-24.00000000</minimum>
  <maximum>24.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>2.66400000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#f57c00</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#000000</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>505</x>
  <y>580</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8e80da70-b7b1-4f2d-935c-3e78f2730099}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Gain (dB)</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#eff0f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>peakgain</objectName>
  <x>720</x>
  <y>565</y>
  <width>56</width>
  <height>56</height>
  <uuid>{5951dec6-0e29-4eed-a7c9-3438955fabc4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Input Gain (dB)</description>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#f57c00</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>640</x>
  <y>580</y>
  <width>80</width>
  <height>25</height>
  <uuid>{b1e91595-3134-4b62-943e-17e7f17b2058}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Peak Gain (dB)</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#eff0f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>340</x>
  <y>600</y>
  <width>100</width>
  <height>26</height>
  <uuid>{d9b44e66-bfec-4a49-ba48-e52e29d1e889}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Filter low freqs</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#eff0f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>filterlow</objectName>
  <x>375</x>
  <y>570</y>
  <width>30</width>
  <height>30</height>
  <uuid>{761ac268-c49b-4473-a0df-c045ea9fdaa4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Enable Channel 1</description>
  <selected>true</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <color>#2f2f2f</color>
  <borderColor>#4d4d4d</borderColor>
  <textColor>#dfdfdf</textColor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>5</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>refreshrateidx</objectName>
  <x>250</x>
  <y>570</y>
  <width>80</width>
  <height>30</height>
  <uuid>{6aab35af-5577-4c32-a245-d69c50b0dfcd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>FFT size</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>10</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>12</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>15</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>18</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>20</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>24</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>30</name>
    <value>6</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>4</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#3e3e3e</bgcolor>
  <foreground>#bed0d4</foreground>
  <bordercolor>#4e5658</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>250</x>
  <y>600</y>
  <width>84</width>
  <height>25</height>
  <uuid>{432a9bd1-1587-40a7-a618-e256a453b4e4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Refresh Rate</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>795</x>
  <y>570</y>
  <width>196</width>
  <height>48</height>
  <uuid>{13da7982-27d8-46ae-a425-3aecf9e1c34c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Press mouse in spectrum display to show nearest  peak</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>13</fontsize>
  <padding>7</padding>
  <locked>false</locked>
  <color>#efefef</color>
  <bgcolor mode="background">#30353a</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>1000</width>
  <height>50</height>
  <uuid>{272ab196-d807-4b5f-a506-2f391cf651f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Spectrum Analyzer</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#efefef</color>
  <bgcolor mode="background">#30353a</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
