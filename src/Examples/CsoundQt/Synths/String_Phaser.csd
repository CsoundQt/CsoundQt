<CsoundSynthesizer>
<CsOptions>
--midi-key-cps=4 --midi-velocity=5
</CsOptions>
<CsInstruments>

; by Sean Costello, August 23-26, 1999
; GUI and some additions by Josep M Comajuncosas, July 2001
; CsoundQt version by Andres Cabrera 2010

sr = 44100
ksmps = 64
nchnls = 2
0dbfs = 1

gasig2 = init(0)  ; global variable to send pulse waves to ensemble section
ga2    = init(0)  ; global variable to send output of ensemble to reverb


instr 1  ; Used to generate simple sawtooth-like waveforms
  ifreq = p4
  iharms = (sr*.4) / ifreq  ; Limits number of harmonics in bandlimited
  ; pulse waveform

  asig = gbuzz(1, ifreq, iharms, 1, .9, 2)
  kenv = madsr(1, 0, 1, 1.5)

  aout = kenv * asig * .45
  ; The output of instr 19 is sent to the "ensemble" chorusing
  ; section. None of the dry signal will be heard in the output.
  gasig2 = gasig2 + aout

endin


instr 22  ; Ensemble section. Takes static sawtooth waves,
  ; and produces an animated flanged/chorused/vibratoed
  ; output. The phase shifter follows the output
  ; of the ensemble.

  kVcf1 = chnget("Vcf1")
  kVcf2 = chnget("Vcf2")
  kLfoWave  = chnget("LfoWave")
  kLfoDepth = chnget("LfoDepth")
  kLfoFreq  = chnget("LfoFreq")
  kPhFreq   = chnget("PhFreq")
  kPhFdbk   = chnget("PhFdbk")
  kPhQ   = chnget("PhQ")
  kPhSep = chnget("PhSep")
  kPhStages = chnget("PhStages")
  
  ivib = p4 * .00025  ; Determines amount of pitch change/vibrato/
  ; chorusing. A value of 1 gives moderately thick
  ; chorusing, without excessive vibrato. Vary this
  ; according to taste.

  ; Lfos
  ktimea = oscil(4, 0.33, 1)
  ktimeb = oscil(4, 0.33, 1, .333)
  ktimec = oscil(4, 0.33, 1, .667)

  ktimed = oscil(1, 5.5, 1)
  ktimee = oscil(1, 5.5, 1, .333)
  ktimef = oscil(1, 5.5, 1, .667)


  ktime1 = (ktimea + ktimed) * ivib
  ktime2 = (ktimeb + ktimee) * ivib
  ktime3 = (ktimec + ktimef) * ivib

  ; Chorus
  adummy = delayr(.030)
  asig1  = deltap3(ktime1 + .012)
  asig2  = deltap3(ktime2 + .012)
  asig3  = deltap3(ktime3 + .012)
  delayw gasig2

  aVcfIn = (asig1 + asig2 + asig3) * .01
  ; Vcf
  klow  = limit(1-kVcf2, 0, 1)
  kband = mirror(kVcf2, 0, 1)
  khigh = limit(kVcf2-1, 0, 1)

  alow, ahigh, aband svfilter aVcfIn, kVcf1, 10
  aPhaserIn = mac(klow, alow, kband, aband, khigh, ahigh)

  out(aband, aband)
  ; Lfo
lfo:
  ilfowave = 10+i(kLfoWave)
  klfofrq  = oscil(kLfoDepth, kLfoFreq, ilfowave, -1)
  rigoto end
  ; rireturn
  igoto skip0
  if ilfowave == kLfoWave kgoto skip0
  reinit lfo

skip0:
  kmod = kPhFreq*(1+klfofrq)
  kmod = limit(kmod, 20, sr/4)

  ; Phaser
phaser:
  istages = i(kPhStages)

  aphs  = phaser2(aPhaserIn, kmod, kPhQ, istages, 2, kPhSep, kPhFdbk)
  aout2 = (aPhaserIn + aphs) * .5

  rireturn
  igoto skip1
  if istages == kPhStages kgoto skip1
  reinit phaser
skip1:

  ga2 = ga2 + aout2
  gasig2 = 0
end:
endin


instr 99  ; Simple implementation of Feedback Delay Network (FDN)
  ; reverb, as described by John Stautner and Miller
  ; Puckette, "Designing Multi-Channel Reverberators,"

  kRevWet   = chnget("RevWet")
  kRevSize  = chnget("RevSize")
  kRevColor = chnget("RevColor")

  atap = multitap(ga2, 0.00043, 0.0215, 0.00268, 0.0298, 0.00485, 0.0572, 0.00595, 0.0708, 0.00741, 0.0797, 0.0142, 0.134, 0.0217, 0.181, 0.0272, 0.192, 0.0379, 0.346, 0.0841, 0.504)
  aRvb_FreeL, aRvb_FreeR freeverb ga2, ga2, kRevSize, kRevColor

  out(aRvb_FreeL*kRevWet + ga2*(1-kRevWet), aRvb_FreeR*kRevWet + ga2*(1-kRevWet))

  ga2 = 0

endin

</CsInstruments>
<CsScore>

f1 0 32768 10 1      ; Sine wave for delay line modulation
f2 0 8192 9 1 1 .25  ; Cosine wave for gbuzz

; several shapes for the lfo
f10 0 32768 10 1                              ; sine
f11 0 32768 7 0 15360 1 2048 -1 15360 0       ; saw up
f12 0 32768 7 0 15360 -1 2048 1 15360 0       ; saw down
f13 0 32768 7 0 8192 1 8192 0 8192 -1 8192 0  ; triangle

; freeverb time constants, as direct (negative) sample, with arbitrary gains
f71 0 16 -2 -1116 -1188 -1277 -1356 -1422 -1491 -1557 -1617 0.8 0.79 0.78 0.77 0.76 0.75 0.74 0.73
f72 0 16 -2 -556 -441 -341 -225 0.7 0.72 0.74 0.76

; Global instrument for ensemble/phaser effect. p4 sets amount
; of pitch change in chorusing.
f0 3600
i22 0 3600 .9

; Global instrument for reverb.
i99 0 3600 .93 1.2 1 7000 1

e
</CsScore>
</CsoundSynthesizer>







<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>674</x>
 <y>160</y>
 <width>419</width>
 <height>351</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>5</x>
  <y>123</y>
  <width>197</width>
  <height>183</height>
  <uuid>{accac81c-0549-4f39-89bd-f30ebc1cabe5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Phaser</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <bordercolor>#9e9e9e</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>15</y>
  <width>225</width>
  <height>102</height>
  <uuid>{87b86b69-2ccf-49f8-a740-12da6b43bbc1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>LFO</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <bordercolor>#9e9e9e</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>238</x>
  <y>15</y>
  <width>159</width>
  <height>102</height>
  <uuid>{5fc6ec37-76f4-4ed4-bd1b-61859b587c8f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Hard Freeverb</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <bordercolor>#9e9e9e</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>LfoWave</objectName>
  <x>14</x>
  <y>70</y>
  <width>112</width>
  <height>28</height>
  <uuid>{3dd45672-e874-4f17-af99-0d7f46ee1043}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Sine</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Saw Down</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Saw Up</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Triangle</name>
    <value>3</value>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>180</x>
  <y>83</y>
  <width>41</width>
  <height>24</height>
  <uuid>{726f5238-9d67-4c2a-a3e1-56b428488266}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Depth</label>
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
  <x>135</x>
  <y>83</y>
  <width>41</width>
  <height>24</height>
  <uuid>{c91e5dc1-52a8-4f32-989e-58a3fb112d44}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Freq</label>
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
  <objectName>LfoDepth</objectName>
  <x>178</x>
  <y>38</y>
  <width>40</width>
  <height>40</height>
  <uuid>{55d4da74-c0fa-4bea-abe5-ae64d7232af5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.93000001</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>LfoFreq</objectName>
  <x>135</x>
  <y>38</y>
  <width>40</width>
  <height>40</height>
  <uuid>{2c434385-4be7-4f8f-bef3-0e0b3892bfad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00100000</minimum>
  <maximum>20.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>18.20009041</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>342</x>
  <y>83</y>
  <width>41</width>
  <height>24</height>
  <uuid>{fc151be8-3cbc-433e-b501-19855883065e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Color</label>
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
  <x>297</x>
  <y>83</y>
  <width>41</width>
  <height>24</height>
  <uuid>{9100d64e-fe82-4c38-b24e-881d33134bb2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Size</label>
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
  <x>257</x>
  <y>83</y>
  <width>41</width>
  <height>24</height>
  <uuid>{52b7f52b-ea05-4ba3-9913-037b8357bc12}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>d/w</label>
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
  <objectName>RevColor</objectName>
  <x>340</x>
  <y>38</y>
  <width>40</width>
  <height>40</height>
  <uuid>{c4e6f6b1-59cf-4eb6-8d93-4aa0c46f6ca3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.98000002</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>RevSize</objectName>
  <x>296</x>
  <y>38</y>
  <width>40</width>
  <height>40</height>
  <uuid>{874550d5-aa2c-4eaa-b0fd-0aec3075a0c4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.05000000</minimum>
  <maximum>0.99000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.92420000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>RevWet</objectName>
  <x>252</x>
  <y>38</y>
  <width>40</width>
  <height>40</height>
  <uuid>{d5658549-3527-409e-a69c-eb98c38a8092}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.94000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>60</x>
  <y>275</y>
  <width>41</width>
  <height>24</height>
  <uuid>{35c15a8b-a512-4d9e-b7c5-57e566276fc7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Order</label>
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
  <x>128</x>
  <y>269</y>
  <width>41</width>
  <height>24</height>
  <uuid>{ccc15056-4707-4134-8c7f-0c92e81b4fbf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Sep</label>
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
  <x>126</x>
  <y>202</y>
  <width>41</width>
  <height>24</height>
  <uuid>{153be116-2470-4657-bc01-f125c50262ed}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Q</label>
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
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>83</x>
  <y>202</y>
  <width>41</width>
  <height>24</height>
  <uuid>{4b078edb-bad8-400f-8f3f-b7773ae24415}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Fdbk</label>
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
  <x>35</x>
  <y>202</y>
  <width>41</width>
  <height>24</height>
  <uuid>{059d7a58-e93e-4f19-bbc1-39c3c883b98f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Freq</label>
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
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>PhStages</objectName>
  <x>62</x>
  <y>241</y>
  <width>37</width>
  <height>32</height>
  <uuid>{95465008-7833-49b2-a298-3991593482bc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <value>16.00000000</value>
  <resolution>1.00000000</resolution>
  <minimum>1.00000000</minimum>
  <maximum>16.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
  <padding>4</padding>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>PhSep</objectName>
  <x>126</x>
  <y>228</y>
  <width>40</width>
  <height>40</height>
  <uuid>{d2011f69-e261-4299-a5a5-aa2cd78f210f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.25000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>2.70625000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>PhQ</objectName>
  <x>126</x>
  <y>157</y>
  <width>40</width>
  <height>40</height>
  <uuid>{83b17987-41d6-4f70-9c25-6943e9f35d59}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>0.25000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>3.81250000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>PhFdbk</objectName>
  <x>82</x>
  <y>157</y>
  <width>40</width>
  <height>40</height>
  <uuid>{c67fe76f-be50-46fa-8e13-21164d40b28f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-0.99000000</minimum>
  <maximum>0.95000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.89179999</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>PhFreq</objectName>
  <x>38</x>
  <y>157</y>
  <width>40</width>
  <height>40</height>
  <uuid>{7781cd16-eaab-49e7-bf6f-95f7f9981766}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>200.00000000</minimum>
  <maximum>8000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>7376.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dc8730</color>
  <textcolor>#492d10</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#492d10</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>209</x>
  <y>123</y>
  <width>190</width>
  <height>183</height>
  <uuid>{49e3af03-7eca-401a-9592-aaa23125258a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Phaser</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#e0e0e0</bgcolor>
  <bordercolor>#9e9e9e</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBController" version="2">
  <objectName>Vcf1</objectName>
  <x>232</x>
  <y>147</y>
  <width>145</width>
  <height>150</height>
  <uuid>{54d46c69-3b11-4f33-934f-e487e18fb8d5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>Vcf2</objectName2>
  <xMin>100.00000000</xMin>
  <xMax>10000.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>2.00000000</yMax>
  <xValue>8107.47844828</xValue>
  <yValue>1.54296875</yValue>
  <type>crosshair</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#32e632</borderColor>
  <borderWidth>0</borderWidth>
  <color>#e66e32</color>
  <randomizable group="0" mode="both">false</randomizable>
  <bgcolor>#2a2e32</bgcolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>47</y>
  <width>41</width>
  <height>24</height>
  <uuid>{c97db846-5e62-45a4-b830-22a562d3695c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Shape</label>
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
<bsbPresets>
<preset name="Maxed out" number="1" >
<value id="{3dd45672-e874-4f17-af99-0d7f46ee1043}" mode="1" >3.00000000</value>
<value id="{55d4da74-c0fa-4bea-abe5-ae64d7232af5}" mode="1" >0.93000001</value>
<value id="{2c434385-4be7-4f8f-bef3-0e0b3892bfad}" mode="1" >18.20009041</value>
<value id="{c4e6f6b1-59cf-4eb6-8d93-4aa0c46f6ca3}" mode="1" >0.98000002</value>
<value id="{874550d5-aa2c-4eaa-b0fd-0aec3075a0c4}" mode="1" >0.92420000</value>
<value id="{d5658549-3527-409e-a69c-eb98c38a8092}" mode="1" >0.94000000</value>
<value id="{95465008-7833-49b2-a298-3991593482bc}" mode="1" >16.00000000</value>
<value id="{d2011f69-e261-4299-a5a5-aa2cd78f210f}" mode="1" >3.54999995</value>
<value id="{83b17987-41d6-4f70-9c25-6943e9f35d59}" mode="1" >3.81250000</value>
<value id="{c67fe76f-be50-46fa-8e13-21164d40b28f}" mode="1" >0.89179999</value>
<value id="{7781cd16-eaab-49e7-bf6f-95f7f9981766}" mode="1" >7376.00000000</value>
<value id="{54d46c69-3b11-4f33-934f-e487e18fb8d5}" mode="1" >7883.44824219</value>
<value id="{54d46c69-3b11-4f33-934f-e487e18fb8d5}" mode="2" >0.31999999</value>
</preset>
<preset name="Min" number="2" >
<value id="{3dd45672-e874-4f17-af99-0d7f46ee1043}" mode="1" >0.00000000</value>
<value id="{55d4da74-c0fa-4bea-abe5-ae64d7232af5}" mode="1" >0.56000000</value>
<value id="{2c434385-4be7-4f8f-bef3-0e0b3892bfad}" mode="1" >2.00090003</value>
<value id="{c4e6f6b1-59cf-4eb6-8d93-4aa0c46f6ca3}" mode="1" >0.14000000</value>
<value id="{874550d5-aa2c-4eaa-b0fd-0aec3075a0c4}" mode="1" >0.20039999</value>
<value id="{d5658549-3527-409e-a69c-eb98c38a8092}" mode="1" >0.19000000</value>
<value id="{95465008-7833-49b2-a298-3991593482bc}" mode="1" >1.00000000</value>
<value id="{d2011f69-e261-4299-a5a5-aa2cd78f210f}" mode="1" >0.77499998</value>
<value id="{83b17987-41d6-4f70-9c25-6943e9f35d59}" mode="1" >0.77499998</value>
<value id="{c67fe76f-be50-46fa-8e13-21164d40b28f}" mode="1" >-0.05880000</value>
<value id="{7781cd16-eaab-49e7-bf6f-95f7f9981766}" mode="1" >1292.00000000</value>
<value id="{54d46c69-3b11-4f33-934f-e487e18fb8d5}" mode="1" >1533.79309082</value>
<value id="{54d46c69-3b11-4f33-934f-e487e18fb8d5}" mode="2" >1.79999995</value>
</preset>
</bsbPresets>
