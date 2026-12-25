<CsoundSynthesizer>
<CsOptions>
--midi-key-cps=4 --midi-velocity=5
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 64
nchnls = 2
0dbfs = 1

; Make sure CsOptions are not ignored in the preferences,
; Otherwise Realtime MIDI input will not work.

giatttimemax = 2
gidectimemax = 2
gireltimemax = 4

instr 1  ; Subtractive synth
  kosctype = chnget("osctype")

  kftype   = chnget("ftype")
  kffreq   = chnget("ffreq")
  kffreq   = portk(kffreq, 0.02)  ; smooth signal
  kfres    = chnget("fres")
  kfres    = portk(kfres, 0.02)  ; smooth signal
  kfatt    = chnget("fatt")
  kfdec    = chnget("fdec")
  kfsus    = chnget("fsus")
  kfrel    = chnget("frel")
  kfenvamt = chnget("fenvamt")

  kaatt = chnget("aatt")
  kadec = chnget("adec")
  kasus = chnget("asus")
  karel = chnget("arel")

  klvl = chnget("lvl")

  ifreq = p4        ; in cps
  iamp  = (p5/127)  ; MIDI velocity to linear amp

  itype = i(kosctype)

  if (itype == 0) then
    aosc = oscil(iamp, ifreq, 1)
  elseif (itype == 1) then
    aosc = oscil(iamp, ifreq, 2)
  elseif (itype == 2) then
    aosc = vco2(iamp, ifreq)
  elseif (itype == 3) then
    aosc = vco2(iamp, ifreq, 2, 0.5)
  endif

  kfenv = madsr(giatttimemax*i(kfatt), gidectimemax*i(kfdec), i(kfsus), gireltimemax*i(kfrel))
  kfenv = (kfenv*kfenvamt) + 1

  if (kftype == 0) then
    aosc = moogladder(aosc, kffreq*kfenv, kfres)
  elseif (kftype == 1) then
    aosc = moogvcf2(aosc, kffreq*kfenv, kfres)
  elseif (kftype == 2) then
    aosc = rezzy(aosc, kffreq*kfenv, kfres*100)
  elseif (kftype == 3) then
    aosc = lowresx(aosc, kffreq*kfenv, kfres/3)
  endif

  aenv = madsr(giatttimemax*i(kaatt), gidectimemax*i(kadec), i(kasus), gireltimemax*i(karel))

  out(aosc*aenv*klvl, aosc*aenv*klvl)
endin

instr 98  ; Play note
  koscfreq = chnget("oscfreq")
  event "i", 1, 0, 3, i(koscfreq), 100
  turnoff
endin

instr 99  ; Always on

  kcont    = chnget("cont")
  koscfreq = chnget("oscfreq")

  if kcont == 1 then
    ktrig = metro(0.5)
    schedkwhen ktrig, 0.1, 10, 1, 0, 1, koscfreq, 100
  endif
endin


</CsInstruments>
<CsScore>
f 1 0 1024 7 -1 1024 1            ; Saw wave
f 2 0 1024 7 1 512 1 0 -1 512 -1  ; Square wave

i 99 0 3600
</CsScore>
</CsoundSynthesizer>


<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>502</x>
 <y>203</y>
 <width>613</width>
 <height>433</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>216</x>
  <y>44</y>
  <width>243</width>
  <height>189</height>
  <uuid>{b542d9ea-d625-4ba4-8f8c-b250b4c6d3ca}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Filter</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#bababa</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>2</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>ffreq</objectName>
  <x>231</x>
  <y>52</y>
  <width>49</width>
  <height>49</height>
  <uuid>{e077a857-fca6-48f0-ba58-0e8ed2a8eb99}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>100.00000000</minimum>
  <maximum>5000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>895.76000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>232</x>
  <y>95</y>
  <width>58</width>
  <height>26</height>
  <uuid>{fcf41807-f149-4dfe-ac5c-47576b9933a2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Cut Freq</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>fres</objectName>
  <x>233</x>
  <y>117</y>
  <width>48</width>
  <height>48</height>
  <uuid>{bc1eac8b-d1bd-4aae-939d-6ebd3ad98585}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.79920000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>220</x>
  <y>160</y>
  <width>77</width>
  <height>24</height>
  <uuid>{eda74469-1888-4351-93c2-f8e464611280}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Resonance</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>ftype</objectName>
  <x>323</x>
  <y>67</y>
  <width>110</width>
  <height>30</height>
  <uuid>{6fbb28f4-5242-4967-ac09-2e2f8a9f296e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>moogladder</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name> moogvcf2</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name> rezzy</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name> lowresx</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.3333</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>fatt</objectName>
  <x>330</x>
  <y>100</y>
  <width>20</width>
  <height>100</height>
  <uuid>{1547e11c-c289-4a0f-9bbc-f6ee054dae98}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.27000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>fdec</objectName>
  <x>358</x>
  <y>100</y>
  <width>20</width>
  <height>100</height>
  <uuid>{f8b9b548-92dc-412a-82ea-e6e678dddfc1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.24000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>fsus</objectName>
  <x>383</x>
  <y>100</y>
  <width>20</width>
  <height>100</height>
  <uuid>{7afe30e7-06f5-4f94-8806-3e36833df753}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.28000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>frel</objectName>
  <x>410</x>
  <y>100</y>
  <width>20</width>
  <height>100</height>
  <uuid>{a40e816b-1b4e-4093-b0ff-ba3930ffa741}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.02000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>331</x>
  <y>200</y>
  <width>18</width>
  <height>24</height>
  <uuid>{18226ee2-5436-49f1-a2d2-a2e7c33c2a9f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>A</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>359</x>
  <y>200</y>
  <width>18</width>
  <height>24</height>
  <uuid>{d49c4838-e7af-43e7-8e86-b4374c49a2d9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>D</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>384</x>
  <y>200</y>
  <width>18</width>
  <height>24</height>
  <uuid>{1522064a-d37e-436e-b2f6-6c9bfdd16df9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>S</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>410</x>
  <y>199</y>
  <width>18</width>
  <height>24</height>
  <uuid>{b485842b-80e7-4e4c-9ccf-e3cf104f187f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>R</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>465</x>
  <y>44</y>
  <width>124</width>
  <height>189</height>
  <uuid>{9e3d556f-e489-435d-bc7c-97a868c27d64}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amp Env</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#bababa</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>2</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>44</y>
  <width>200</width>
  <height>189</height>
  <uuid>{73adfc9f-4df8-45e4-86c8-6a71a4dadc3b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Oscillator</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#bababa</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>2</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>osctype</objectName>
  <x>18</x>
  <y>70</y>
  <width>154</width>
  <height>30</height>
  <uuid>{174520cb-035b-421b-935b-dcf96933287e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Saw</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Square</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Band-Lim. Saw</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Band-lim Square</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>13.3333</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>aatt</objectName>
  <x>479</x>
  <y>65</y>
  <width>20</width>
  <height>100</height>
  <uuid>{9c20c1f0-dac8-49c8-a022-14477e73432e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>adec</objectName>
  <x>506</x>
  <y>65</y>
  <width>20</width>
  <height>100</height>
  <uuid>{3e1a333a-8f89-4086-bfb2-0db2e61e1a89}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.00000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>asus</objectName>
  <x>531</x>
  <y>65</y>
  <width>20</width>
  <height>100</height>
  <uuid>{02d697b0-77e4-4d0c-add5-30e36794ece0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.52000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>arel</objectName>
  <x>558</x>
  <y>65</y>
  <width>20</width>
  <height>100</height>
  <uuid>{2e9cf2ae-7997-4391-9363-0ea7ba3fe217}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Slider variation 17</description>
  <minimum>0.00000100</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.10000100</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>2</borderRadius>
  <thumbWidth>8</thumbWidth>
  <thumbPadding>2</thumbPadding>
  <thumbRadius>4</thumbRadius>
  <fillMode>thumb</fillMode>
  <backgroundMode>nudge</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>480</x>
  <y>164</y>
  <width>18</width>
  <height>24</height>
  <uuid>{ed8bc21e-980d-438e-a004-8797008451b4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>A</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>508</x>
  <y>164</y>
  <width>18</width>
  <height>24</height>
  <uuid>{9db192c7-a3b1-452d-ab86-7bc39b5a097e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>D</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>533</x>
  <y>164</y>
  <width>18</width>
  <height>24</height>
  <uuid>{6e841111-90a7-44e2-94df-541c3d28aed5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>S</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>559</x>
  <y>163</y>
  <width>18</width>
  <height>24</height>
  <uuid>{90de043d-9e1a-484e-86c1-2cf0d364f1d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>R</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>9</x>
  <y>8</y>
  <width>581</width>
  <height>29</height>
  <uuid>{5e72b2e3-b9d2-462e-ba03-7d05e8ca2d8b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Simple subtractive synth</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#cbedff</bgcolor>
  <bordercolor>#cbceff</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>b9111</objectName>
  <x>19</x>
  <y>124</y>
  <width>93</width>
  <height>28</height>
  <uuid>{c54488fe-3549-4ff1-b78d-04f3503fb0ac}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Note</text>
  <eventLine>i98 0 3</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.3333</fontsize>
  <font/>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>oscfreq</objectName>
  <x>127</x>
  <y>110</y>
  <width>50</width>
  <height>50</height>
  <uuid>{310cd814-0603-4752-be69-051bb802ff29}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>110.00000000</minimum>
  <maximum>880.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>459.04100000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>lvl</objectName>
  <x>532</x>
  <y>183</y>
  <width>50</width>
  <height>50</height>
  <uuid>{bafb9667-fb81-4451-9ea9-12b70119e65a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.57575800</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>485</x>
  <y>198</y>
  <width>45</width>
  <height>26</height>
  <uuid>{aa166cf5-67fa-49f5-aaee-33408c17c8b8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Level</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>9</x>
  <y>241</y>
  <width>580</width>
  <height>148</height>
  <uuid>{731d1212-45ea-43d2-9703-84c12261bdd9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>1.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>NoTrigger</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>fenvamt</objectName>
  <x>290</x>
  <y>188</y>
  <width>38</width>
  <height>38</height>
  <uuid>{c0ba12ff-f822-4db9-b0cd-23cfd062a63e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>4.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>219</x>
  <y>196</y>
  <width>77</width>
  <height>24</height>
  <uuid>{1755a6b9-28ba-49b2-b7ef-6529543f27f1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Env Amount</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>cont</objectName>
  <x>23</x>
  <y>192</y>
  <width>20</width>
  <height>20</height>
  <uuid>{832c39a1-c6e6-4455-bbd7-5e2df1a01f51}</uuid>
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
  <color>#f3f3f3</color>
  <borderColor>#adadad</borderColor>
  <textColor>#303030</textColor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <padding>3</padding>
  <checkstyle>x</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>41</x>
  <y>192</y>
  <width>114</width>
  <height>25</height>
  <uuid>{59143ad4-f7e2-4a17-9d87-3e522b91b13e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Continuous notes</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#e0e0e0</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
