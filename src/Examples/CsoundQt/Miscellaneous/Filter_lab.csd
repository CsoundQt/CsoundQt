<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

; This file implements as UDOs the basic parametric equalizers from
; Zoelzer's DAFX book (Chapter 2).
; They are a set of calculations for biquad filter coefficients to
; produce controllable second order filters.

opcode lpf2pole, a, ak
  ain, fc:k xin
  if changed(fc) == 1 then
    value:k = tan($M_PI * fc / sr)
    denom:k = 1 + ($M_SQRT2 * value) + (value^2)
    numb0:k = (value^2)
    b0:k    = numb0/denom
    numb1:k = 2 * (value^2)
    b1:k    = numb1/denom
    numb2:k = (value^2)
    b2:k    = numb2/denom
    numa1:k = 2 *((value^2) - 1)
    a1:k    = numa1/denom
    numa2:k = 1 - ($M_SQRT2 * value) + (value^2)
    a2:k    = numa2/denom
    disp:S  = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, 1, a1, a2)
  xout(filt)
endop

opcode hpf2pole, a, ak
  ain, fc:k xin
  if changed(fc) == 1 then
    value:k = tan($M_PI * fc / sr)
    denom:k = 1 + ($M_SQRT2 * value) + (value^2)
    num0:k  = 1
    b0:k    = num0/denom
    numb1:k = -2
    b1:k    = numb1/denom
    numb2:k = 1
    b2:k    = numb2/denom
    numa1:k = 2 *((value^2) - 1)
    a1:k    = numa1/denom
    numa2:k = 1 - ($M_SQRT2 * value) + (value^2)
    a2:k    = numa2/denom
    disp:S  = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\n\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, 1, a1, a2)
  xout(filt)
endop

opcode loshelf, a, akk
  ain, fc:k, gain:k xin

  trig:k = changed(fc, gain)
  if trig == 1 then
    value:k = tan($M_PI * fc / sr)
    if gain >= 0 then
      v0:k    = 10^(gain/20)
      denom:k = 1 + ($M_SQRT2 * value) + (value^2)
      numb0:k = 1 + (sqrt(2*v0) * value) + (v0 * value^2)
      b0:k    = numb0/denom
      numb1:k = 2 * ((v0 * value^2) - 1)
      b1:k    = numb1/denom
      numb2:k = 1 - (sqrt(2*v0) * value) + (v0 * value^2)
      b2:k    = numb2/denom
      numa1:k = 2 *((value^2) - 1)
      a1:k    = numa1/denom
      numa2:k = 1 - ($M_SQRT2 * value) + (value^2)
      a2:k    = numa2/denom
    else
      v0    = 10^(-gain/20)
      denom = 1 + (sqrt(2*v0) * value) + (v0 * value^2)
      numb0 = 1 + ($M_SQRT2 * value) + (value^2)
      b0    = numb0/denom
      numb1 = 2 * ((value^2) - 1)
      b1    = numb1/denom
      numb2 = 1 - (sqrt(2*v0) * value) + (value^2)
      b2    = numb2/denom
      numa1 = 2 *((v0 * value^2) - 1)
      a1    = numa1/denom
      numa2 = 1 - (sqrt(2*v0) * value) + (v0 * value^2)
      a2    = numa2/denom

    endif
    disp:S = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, 1, a1, a2)
  xout(filt)
endop

opcode hishelf, a, akk
  ain, fc:k, gain:k xin
  trig:k = changed(fc, gain)

  if trig == 1 then
    value:k = tan($M_PI * fc / sr)
    v0:k    = 10^(gain/20)
    if gain >= 0 then
      v0 = 10^(gain/20)
      denom:k = 1 + ($M_SQRT2 * value) + (value^2)
      numb0:k = v0 + (sqrt(2*v0) * value) + (value^2)
      b0:k = numb0/denom
      numb1:k = 2 * ((value^2) - v0)
      b1:k = numb1/denom
      numb2:k = v0 - (sqrt(2*v0) * value) + (value^2)
      b2:k = numb2/denom
      numa1:k = 2 *((value^2) - 1)
      a1:k = numa1/denom
      numa2:k = 1 - ($M_SQRT2 * value) + (value^2)
      a2:k = numa2/denom
    else
      v0    = 10^(-gain/20)
      denom = v0 + (sqrt(2*v0) * value) + (value^2)
      numb0 = 1 + ($M_SQRT2 * value) + (value^2)
      b0    = numb0/denom
      numb1 = 2 * ((value^2) - 1)
      b1    = numb1/denom
      numb2 = 1 - ($M_SQRT2 * value) + (value^2)
      b2    = numb2/denom
      denom = 1 + (sqrt(2/v0) * value) + ((value^2)/ v0)
      numa1 = 2 *(((value^2)/ v0) - 1)
      a1    = numa1/denom
      numa2 = 1 - (sqrt(2/v0) * value) + ((value^2)/ v0)
      a2    = numa2/denom

    endif
    disp:S = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, 1, a1, a2)
  xout(filt)
endop

opcode eq2pole, a, akkk
  ain, fc:k, gain:k, q:k xin

  if changed(fc, gain, q) == 1 then
    value:k = tan($M_PI * fc / sr)
    v0:k    = 10^(gain/20)
    if gain >= 0 then
      v0 = 10^(gain/20)
      denom:k = 1 + (value / q) + (value^2)
      numb0:k = 1 + (v0 * value / q) + (value^2)
      b0:k = numb0/denom
      numb1:k = 2 * ((value^2) - 1)
      b1:k = numb1/denom
      numb2:k = 1 - (v0 * value / q) + (value^2)
      b2:k = numb2/denom
      numa1:k = 2 *((value^2) - 1)
      a1:k = numa1/denom
      numa2:k = 1 - (value / q) + (value^2)
      a2:k = numa2/denom
    else
      v0    = 10^(-gain/20)
      denom = 1 + (v0 * value / q) + (value^2)
      numb0 = 1 + (value / q) + (value^2)
      b0    = numb0/denom
      numb1 = 2 * ((value^2) - 1)
      b1    = numb1/denom
      numb2 = 1 - (value / q) + (value^2)
      b2    = numb2/denom
      numa1 = 2 *((value^2) - 1)
      a1    = numa1/denom
      numa2 = 1 - (v0 * value / q) + (value^2)
      a2    = numa2/denom

    endif
    disp:S = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\n\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, 1, a1, a2)
  xout(filt)
endop

opcode allpass1, a, ak
  ain, fc:k xin
  trig:k = changed(fc)
  if trig == 1 then
    value:k = tan($M_PI * fc / sr)
    c:k = (value - 1) / (value + 1)
    d:k = - cos(2* $M_PI* fc / sr)
    b0:k = c
    b1:k = 1
    a0:k = 1
    a1:k = c
    disp:S = sprintfk("b0=%.3f      b1=%.3f\n\na1=%.3f", b0, b1, a1)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, 0, a0, a1, 0)
  xout(filt)
endop

opcode allpass2, a, akk
  ain, fc:k, fb:k xin
  trig:k = changed(fc, fb)
  if trig == 1 then
    value:k = tan($M_PI * fb / sr)
    c:k = (value - 1) / (value + 1)
    d:k = - cos(2* $M_PI* fc / sr)
    b0:k = - c
    b1:k = d * (1 - c)
    b2:k = 1
    a0:k = 1
    a1:k = d * (1 - c)
    a2:k = - c
    disp:S = sprintfk("b0=%.3f      b1=%.3f      b2=%.3f\na1=%.3f      a2=%.3f", b0, b1, b2, a1, a2)
    chnset(disp, "coef")
  endif
  filt:a = biquad(ain, b0, b1, b2, a0, a1, a2)
  xout(filt)
endop


instr main
  anoise = noise(1, 0)
  type:k = chnget:k("type")
  freq:k = chnget:k("freq")
  gain:k = chnget:k("gain")
  q:k    = chnget:k("Q")

  if type == 0 then
    filt:a = lpf2pole(anoise, freq)
  elseif type == 1 then
    filt = hpf2pole(anoise, freq)
  elseif type == 2 then
    filt = loshelf(anoise, freq, gain)
  elseif type == 3 then
    filt = hishelf(anoise, freq, gain)
  elseif type == 4 then
    filt = eq2pole(anoise, freq, gain, q)
  elseif type == 5 then
    filt = allpass1(anoise, freq)
  elseif type == 6 then
    filt = allpass2(anoise, freq, q)
  else
    filt = anoise
  endif

  ; Output to spectrograph
  chnset(filt, "spec")

  aout = filt*0.02
  aout = clip(aout, 0, 0.3)  ; For ear and speaker protection from unstable filters
  out(aout, aout)
endin

schedule(main, 0, -1)

</CsInstruments>
</CsoundSynthesizer>





















<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>808</x>
 <y>138</y>
 <width>755</width>
 <height>510</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#cccccc</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>freq</objectName>
  <x>32</x>
  <y>205</y>
  <width>709</width>
  <height>35</height>
  <uuid>{0bd0d91d-2f3a-441f-a01b-6d78738906f2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>20000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>4062.85613540</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">true</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#101010</bgcolor>
  <foreground>#93e153</foreground>
  <fillcolor>#317631</fillcolor>
  <bordercolor>#7bbc46</bordercolor>
  <borderWidth>0</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>409</x>
  <y>211</y>
  <width>41</width>
  <height>24</height>
  <uuid>{1f0cb546-0de6-44c0-b80a-6a098d0fd56d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Hz</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#d8d8d8</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>410</x>
  <y>70</y>
  <width>190</width>
  <height>26</height>
  <uuid>{a7205100-c056-490d-afc0-c38e7300043b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Biquad Coefficients</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>type</objectName>
  <x>213</x>
  <y>121</y>
  <width>176</width>
  <height>30</height>
  <uuid>{0479174b-721c-44ca-9e46-0bc62bc7ebe2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>2nd order low-pass</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>2nd order hi-pass</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>2nd order low shelving</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>2nd order high shelving</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Parametric eq</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>First order All Pass</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Second Order All Pass</name>
    <value>6</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Bypass</name>
    <value>7</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>4</selectedIndex>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>gain</objectName>
  <x>12</x>
  <y>87</y>
  <width>80</width>
  <height>80</height>
  <uuid>{3d171c0d-cb02-4d2c-8388-0961068b8e4e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-20.00000000</minimum>
  <maximum>36.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>18.50000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#512900</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>59</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8c0420dc-4fcb-499f-9317-517e837c038a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Gain</label>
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
  <x>364</x>
  <y>180</y>
  <width>80</width>
  <height>25</height>
  <uuid>{a2bdce04-8f5e-40fb-a743-e09d6a8eec89}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency</label>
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
 <bsbObject type="BSBKnob" version="2">
  <objectName>Q</objectName>
  <x>102</x>
  <y>88</y>
  <width>80</width>
  <height>80</height>
  <uuid>{ddba3cab-bc78-416b-b421-8fb9d8b845b1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.10000000</minimum>
  <maximum>100.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>18.83125000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#512900</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>104</x>
  <y>60</y>
  <width>80</width>
  <height>25</height>
  <uuid>{81820bef-c5cc-45b0-8ded-49e9160158e1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Q</label>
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
  <x>213</x>
  <y>94</y>
  <width>130</width>
  <height>25</height>
  <uuid>{f7d12575-56ae-49e5-b37f-8661a728d2bb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Filter type</label>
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
  <x>13</x>
  <y>5</y>
  <width>709</width>
  <height>49</height>
  <uuid>{5cd431c8-1032-4c45-8ddf-beaaaa72f1dd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Biquad Filter Lab</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>28</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#b3b3b3</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freq</objectName>
  <x>346</x>
  <y>210</y>
  <width>80</width>
  <height>25</height>
  <uuid>{346e0238-dc71-49e2-a8e5-f2a54a8ef489}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>4063</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <bold>true</bold>
  <padding>3</padding>
  <color>#fefefe</color>
  <bgcolor mode="nobackground">#f5f5f5</bgcolor>
  <bordercolor>#31363b</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>coef</objectName>
  <x>410</x>
  <y>95</y>
  <width>229</width>
  <height>75</height>
  <uuid>{b65bc204-822e-41e4-a1ad-06fc931ce015}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>b0=1.098      b1=-1.701      b2=0.875

a1=-1.701      a2=0.973</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <padding>10</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>9</x>
  <y>243</y>
  <width>739</width>
  <height>319</height>
  <uuid>{f9ef549d-7746-46fc-b827-8404d76ad231}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>4096</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>20000</maxfreq>
  <minamp>-60</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
</bsbPanel>
