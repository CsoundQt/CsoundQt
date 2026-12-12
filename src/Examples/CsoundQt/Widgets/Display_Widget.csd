<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

gibeats = init(0)

instr 1  ; Always on
  ktime  = timeinsts()
  ktempo = chnget("tempo")
  if metro(30) == 1 then
    chnset(ktime, "time")
  endif
  kfreq = ktempo/60
  ktrig = metro(kfreq)
  if ktrig == 1 then
    schedulek(2, 0, 0.5)
    schedulek(Tick, 0, 0.1)
  endif
endin

instr 2  ; triggered once every second from instr 1
  ibar  = int(gibeats/4)
  ibeat = (gibeats % 4) 
  Sloc  = sprintf("Bar:Beat - %i:%i", ibar, ibeat)
  chnset(Sloc, "location")
  gibeats = gibeats + 1
  turnoff
endin

instr Tick
  out oscili(0.2, 1000) * madsr:a(0.01, 0.05, 0.1, 0.1) 
endin

schedule 1, 0, -1

</CsInstruments>
</CsoundSynthesizer>







<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>292</x>
 <y>90</y>
 <width>435</width>
 <height>298</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#c7d8e1</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>82</x>
  <y>5</y>
  <width>211</width>
  <height>40</height>
  <uuid>{8910a9af-b5e5-40df-a55d-f3ccb55c17be}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Display Widget</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#bfccea</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>45</y>
  <width>362</width>
  <height>66</height>
  <uuid>{e525e33c-5cae-41a8-ac9d-80bcae4880c0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Display widgets are labels whose value can be set from Csound through channels. The Display Widget can display both numbers and text.</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#b8c3c8</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>97</x>
  <y>142</y>
  <width>116</width>
  <height>29</height>
  <uuid>{b0670b97-c937-4c65-9751-c2aeaf31107b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Time elapsed:</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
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
  <x>166</x>
  <y>230</y>
  <width>80</width>
  <height>25</height>
  <uuid>{c23fb7ff-a3d4-4e89-9628-1b0f3221e3db}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Tempo (bpm)</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>time</objectName>
  <x>213</x>
  <y>135</y>
  <width>116</width>
  <height>42</height>
  <uuid>{c21e0e5c-fe9a-442a-838c-3cc6a6a79766}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>141.90</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Mono</font>
  <fontsize>20</fontsize>
  <precision>2</precision>
  <format/>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="background">#ddf0e2</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>location</objectName>
  <x>10</x>
  <y>270</y>
  <width>367</width>
  <height>48</height>
  <uuid>{12fa0947-bffd-4521-8e3b-93f0a01c7861}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Bar:Beat - 50:3</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>24</fontsize>
  <precision>3</precision>
  <format/>
  <padding>5</padding>
  <color>#aaff7f</color>
  <bgcolor mode="background">#32373c</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>tempo</objectName>
  <x>66</x>
  <y>204</y>
  <width>246</width>
  <height>24</height>
  <uuid>{938d9e77-1b7d-49f2-abf5-ed38893270f0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>30.00000000</minimum>
  <maximum>180.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>84.87804878</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>tempo</objectName>
  <x>167</x>
  <y>203</y>
  <width>68</width>
  <height>26</height>
  <uuid>{cacc9d21-8be0-474f-a070-8a5be7834973}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>85</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>2</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
