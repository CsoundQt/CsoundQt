<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 128
nchnls = 2
0dbfs = 1

instr 1
	kfreq invalue "freq"

	outvalue "freq", kfreq
	ainput inch 1
	krms rms ainput
	outvalue "rms", krms
	
	alow butlp  ainput, kfreq
	krmslow rms alow
	outvalue "low", krmslow
	
	ahi buthp  ainput, kfreq
	krmshi rms ahi
	outvalue "hi", krmshi
endin

</CsInstruments>
<CsScore>
i 1 0 9600
e
</CsScore>
</CsoundSynthesizer>

<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>624</x>
 <y>230</y>
 <width>313</width>
 <height>218</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#e2e6e7</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName>chann</objectName>
  <x>47</x>
  <y>211</y>
  <width>185</width>
  <height>126</height>
  <uuid>{c67c31d2-9e30-4092-bb24-a1a8b40b7528}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Rms values for the complete signal and for two separate parts of the spectrum. Use the knob to select crossover frequency</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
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
 <bsbObject type="BSBController" version="2">
  <objectName/>
  <x>39</x>
  <y>20</y>
  <width>30</width>
  <height>150</height>
  <uuid>{19ad6187-b142-45ce-98fd-835004f905cd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>rms</objectName2>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.00000000</xValue>
  <yValue>0.08194354</yValue>
  <type>fill</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#3a3033</borderColor>
  <borderWidth>1</borderWidth>
  <color>#c83c6d</color>
  <bgcolor>#3a3033</bgcolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>39</x>
  <y>170</y>
  <width>40</width>
  <height>20</height>
  <uuid>{3ba5f2aa-74d1-474a-b335-3eedf90b8c6e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Rms</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBController" version="2">
  <objectName/>
  <x>79</x>
  <y>20</y>
  <width>15</width>
  <height>150</height>
  <uuid>{dabef942-d7a0-4f55-ad58-27c248892842}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>low</objectName2>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.00000000</xValue>
  <yValue>0.06023977</yValue>
  <type>fill</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#2d1744</borderColor>
  <borderWidth>1</borderWidth>
  <color>#aa55ff</color>
  <bgcolor>#2d1744</bgcolor>
 </bsbObject>
 <bsbObject type="BSBController" version="2">
  <objectName/>
  <x>109</x>
  <y>20</y>
  <width>15</width>
  <height>150</height>
  <uuid>{a1e351b4-9225-48df-b2e0-4c305c5b5d3b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <objectName2>hi</objectName2>
  <xMin>0.00000000</xMin>
  <xMax>1.00000000</xMax>
  <yMin>0.00000000</yMin>
  <yMax>1.00000000</yMax>
  <xValue>0.00000000</xValue>
  <yValue>0.05761124</yValue>
  <type>fill</type>
  <pointsize>1</pointsize>
  <exponent>1.00000000</exponent>
  <bordermode>border</bordermode>
  <borderColor>#31300d</borderColor>
  <borderWidth>1</borderWidth>
  <color>#eae53f</color>
  <bgcolor>#31300d</bgcolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>79</x>
  <y>170</y>
  <width>25</width>
  <height>20</height>
  <uuid>{c26fc2d2-a713-4ece-b7c7-ee5251d46f78}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Lo</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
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
  <x>109</x>
  <y>170</y>
  <width>25</width>
  <height>20</height>
  <uuid>{d7b0a663-0979-4aaf-956b-6a947d25a3e1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Hi</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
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
  <objectName>freq</objectName>
  <x>149</x>
  <y>41</y>
  <width>104</width>
  <height>104</height>
  <uuid>{0b3529e7-a1e7-4d37-8303-ff64b6e949e5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>100.00000000</minimum>
  <maximum>1000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>132.58000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#feec22</color>
  <textcolor>#3d3a35</textcolor>
  <backgroundColor>#706b61</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>159</x>
  <y>146</y>
  <width>81</width>
  <height>22</height>
  <uuid>{9a777856-ad48-4915-a0a5-2650bf2f1e11}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Crossover</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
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
</bsbPanel>
