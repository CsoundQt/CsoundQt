<CsoundSynthesizer>
<CsOptions>
-m128
</CsOptions>
<CsInstruments>

; ---------------------------------------------------------------
; Widget Animation demo

; Instrument 99 animates widgets at a display rate using
; outvalue "<channel>/<property>", <value>
; where <property> is the name of a widget property WITHOUT the
; internal "CSQT_" prefix (see the "Show Properties" button in a
; widget's Properties dialog for the list of a widget's properties).

; Properties can be changed with numbers (position, size, visibility,
; value, ...) or strings (colour, text, ...). A property message never
; changes the widget's current value, so you can move/recolour a knob
; while it keeps controlling a Csound channel.
; ---------------------------------------------------------------

sr = 44100
ksmps = 64
nchnls = 2
0dbfs = 1

instr Synth
  ; a small synth driven by the "amp" and "cutoff" widgets
  kamp = chnget("amp")
  kcut = chnget("cutoff")
  if kamp == 0 then
    kamp = 0.4
  endif
  if kcut == 0 then
    kcut = 0.6
  endif
  kcut = port(kcut, 0.05)
  a1   = vco2(kamp*0.22, 110)
  a2   = vco2(kamp*0.14, 110.7)
  aout = (a1 + a2) * 0.5
  aout = butlp(aout, 150 + 7000*kcut)
  out aout, aout
endin

; short percussive hit, triggered by the button
instr 2
  a1   = pluck(0.5, 220, 220, 0, 1)
  a2   = pluck(0.3, 440, 440, 0, 1)
  a3   = pluck(0.2, 660, 660, 0, 1)
  aout = (a1 + a2 + a3) * 0.5
  aout *= linsegr:a(0, 0.001, 1, 0.2, 0)

  out aout, aout
endin

instr OutvalueS
  ; use outvaluek in csound >= 7.1
  addr:S = p4
  msg:S = p5
  outvalue addr, msg
  turnoff
endin

instr Main
  kt   = eventtime()
  kamp = chnget("amp")

  ; All property messages are sent at ~30 Hz (a display rate), not at k-rate.
  if metro(30) == 1 then

    ; --- colour: cycle a hex colour on three widgets ---
    kred = 127 + 120*sin(kt*0.8)
    kgrn = 127 + 120*sin(kt*1.1 + 2.1)
    kblu = 127 + 120*sin(kt*1.5 + 4.2)
    Scol = sprintfk("#%02x%02x%02x", kred, kgrn, kblu)
    schedulek(OutvalueS, 0, 0, "cutoff/color", Scol)
    schedulek(OutvalueS, 0, 0, "meter/color", Scol)
    schedulek(OutvalueS, 0, 0, "status/color", Scol)

    ; --- position: glide the "mover" knob around (kept in the left column) ---
    kx = 15 + 80*(0.5 + 0.5*sin(kt*0.7))
    ky = 200 + 50*(0.5 + 0.5*sin(kt*1.0 + 1.0))
    outvalue "mover/x", int(kx)
    outvalue "mover/y", int(ky)
    ; ...and re-colour it in counter-phase
    Smcol = sprintfk("#%02x%02x%02x",
                     120 + int(120*sin(kt*1.3)),
                     120 + int(120*sin(kt*1.3 + 2.1)),
                     120 + int(120*sin(kt*1.3 + 4.2)))
    schedulek(OutvalueS, 0, 0, "mover/color", Smcol)

    ; --- size: pulse the meter width ---
    outvalue "meter/width", int(180 + 120*(0.5 + 0.5*sin(kt*1.7)))

    ; --- visibility: blink the button once a second ---
    outvalue "pulse/visible", (int(kt*1.5) % 2)

    ; --- text: show the elapsed time on the button ---
    schedulek(OutvalueS, 0, 0, "pulse/text", sprintfk("t = %4.1f s", kt))

    ; feed the meter and the display with numeric channels
    chnset kamp, "meter"
    chnset kt, "status"
  endif
endin

schedule(Synth, 0, -1)
schedule(Main, 0, -1)

</CsInstruments>
</CsoundSynthesizer>










<bsbPanel units="pt">
 <label>Widget Animation</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>430</width>
 <height>313</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#ebebf0</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>15</y>
  <width>457</width>
  <height>134</height>
  <uuid>{a0000000-0000-4000-8000-000000000002}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Widget Animation Demo

--------------------

Instrument 99 changes widget properties with outvalue "channel/property": colour (cutoff, meter, status, mover), position (mover, x/y), width (meter), visibility and text (pulse). The cutoff knob and amp slider still work normally.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#141428</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>cutoff</objectName>
  <x>20</x>
  <y>170</y>
  <width>90</width>
  <height>90</height>
  <uuid>{a0000000-0000-4000-8000-000000000003}</uuid>
  <widgetName>cutoff</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Filter cutoff. Its colour is animated from Csound.</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.19960000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#c7388a</color>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>amp</objectName>
  <x>125</x>
  <y>170</y>
  <width>300</width>
  <height>24</height>
  <uuid>{a0000000-0000-4000-8000-000000000004}</uuid>
  <widgetName>amp</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Amplitude.</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.61333333</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">true</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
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
 </bsbObject>
 <bsbObject type="BSBController" version="2">
  <objectName>meter</objectName>
  <x>125</x>
  <y>202</y>
  <width>206</width>
  <height>30</height>
  <uuid>{a0000000-0000-4000-8000-000000000005}</uuid>
  <widgetName>meter</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Level meter whose colour and width are animated.</description>
  <objectName2/>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.61333333</xValue>
  <yValue>0.00000000</yValue>
  <type>fill</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#5cb490</borderColor>
  <borderWidth>1</borderWidth>
  <color>#c7388a</color>
  <randomizable group="0" mode="both">false</randomizable>
  <bgcolor>#e1e1e6</bgcolor>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>status</objectName>
  <x>125</x>
  <y>240</y>
  <width>150</width>
  <height>38</height>
  <uuid>{a0000000-0000-4000-8000-000000000006}</uuid>
  <widgetName>status</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Elapsed time. Its colour is animated.</description>
  <label>24.367</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Mono</font>
  <fontsize>18</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#c7388a</color>
  <bgcolor mode="nobackground">#f08484</bgcolor>
  <bordercolor>#b03b3b</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>pulse</objectName>
  <x>290</x>
  <y>240</y>
  <width>135</width>
  <height>38</height>
  <uuid>{a0000000-0000-4000-8000-000000000007}</uuid>
  <widgetName>pulse</widgetName>
  <visible>false</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Triggers a hit. Its visibility and text are animated.</description>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>t = 24.4 s</text>
  <eventLine>i 2 0 4</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>16</fontsize>
  <font/>
  <flatStyle>true</flatStyle>
  <color>#4ce36f</color>
  <pressedColor>#143d1d</pressedColor>
  <borderColor>#a2f178</borderColor>
  <textColor>#000000</textColor>
  <pressedTextColor>#c5c5c5</pressedTextColor>
  <borderWidth>3</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>mover</objectName>
  <x>15</x>
  <y>230</y>
  <width>100</width>
  <height>100</height>
  <uuid>{a0000000-0000-4000-8000-000000000008}</uuid>
  <widgetName>mover</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Moved around and re-coloured from Csound (no channel value is changed).</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.53000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#96cc04</color>
  <textcolor>#003040</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>2</border>
  <borderColor>#003040</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
</bsbPanel>
