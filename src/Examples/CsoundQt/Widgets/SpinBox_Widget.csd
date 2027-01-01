<CsoundSynthesizer>
<CsInstruments>

instr 1
  kamp  = chnget("amp")
  kfreq = chnget("freq")
  env:a = interp(lag(chnget:k("on"), 2)) * madsr:a(0.5, 0, 1, 0.5)
  aout  = oscil(kamp/ 10, kfreq) * env
  out(aout, aout)
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>










<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>635</x>
 <y>201</y>
 <width>303</width>
 <height>219</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eff0f1</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>51</y>
  <width>274</width>
  <height>209</height>
  <uuid>{fb0b903a-20d0-4307-b80b-69ddd86d4e33}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>SpinBox widgets allow insertion of numbers with the keyboard and the mouse. They work in a similar way to other text or value widgets.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>12</padding>
  <locked>true</locked>
  <color>#292c32</color>
  <bgcolor mode="background">#bfccea</bgcolor>
  <bordercolor>#afbbd6</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>35</x>
  <y>7</y>
  <width>218</width>
  <height>49</height>
  <uuid>{0df0bb40-d88d-4022-a006-19902725d853}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>SpinBox Widget</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#292c32</color>
  <bgcolor mode="nobackground">#bfccea</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>freq</objectName>
  <x>130</x>
  <y>148</y>
  <width>80</width>
  <height>30</height>
  <uuid>{0cc03e61-cc21-4839-983f-4de92e55cd2d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <color>#232323</color>
  <bgcolor mode="background">#dcdcdc</bgcolor>
  <resolution>10.00000000</resolution>
  <minimum>10</minimum>
  <maximum>24000</maximum>
  <showArrows>true</showArrows>
  <value>960</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>amp</objectName>
  <x>130</x>
  <y>183</y>
  <width>80</width>
  <height>30</height>
  <uuid>{ee8084d6-7831-4975-8cac-acd49502e1d7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <color>#232323</color>
  <bgcolor mode="background">#dcdcdc</bgcolor>
  <resolution>0.10000000</resolution>
  <minimum>0</minimum>
  <maximum>2</maximum>
  <showArrows>true</showArrows>
  <value>0.5</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>48</x>
  <y>151</y>
  <width>80</width>
  <height>25</height>
  <uuid>{96332145-309f-415d-aa55-16c7240bc9b2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Freq</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#3a3e47</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>48</x>
  <y>183</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8cadb868-6f73-4336-9628-1bb720666234}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Amp</label>
  <alignment>right</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#3a3e47</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>on</objectName>
  <x>130</x>
  <y>218</y>
  <width>25</width>
  <height>25</height>
  <uuid>{0f6fefc8-b316-4460-905b-588bf79c8e4f}</uuid>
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
  <color>#e5ebf8</color>
  <borderColor>#a2aec7</borderColor>
  <textColor>#7096d4</textColor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <padding>2</padding>
  <checkstyle>full</checkstyle>
  <circle>true</circle>
  <keyboardShortcut/>
 </bsbObject>
</bsbPanel>
