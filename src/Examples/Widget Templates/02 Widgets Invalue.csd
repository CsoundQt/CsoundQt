/* Getting Started .. Realtime Interaction: Widgets 2

*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  kfreq = chnget("freq")
  asig  = oscil(0.1, kfreq)
  out(asig, asig)
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>





<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#4a85a5</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>12</y>
  <width>209</width>
  <height>38</height>
  <uuid>{19774345-2e9f-4969-bf1e-dcb12478dea6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Using Widgets</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>26</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>50</y>
  <width>365</width>
  <height>93</height>
  <uuid>{61b4de03-c3bd-49a6-9e54-2f027c7d8b0d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>You can receive Widget values in the Csound orchestra using "channels". You use channel names to identify them, and you must set the channel name in the Widget and in the orchestra's invalue opcode.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>200</y>
  <width>380</width>
  <height>220</height>
  <uuid>{ba0489e8-4f09-443d-bd82-4a57532c1e31}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Enter the slider's properties by right-clicking (or control-clicking) and selecting "Properties". This will open the Widget Properties dialog, which will allow you to set the Widget's channel name. Set the channel name to "freq" (without the quotes).
Now run Csound, and notice how the widget is controlling the frequency of the oscillator!</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="background">#3e5e76</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>freq</objectName>
  <x>10</x>
  <y>155</y>
  <width>366</width>
  <height>20</height>
  <uuid>{2d44d97e-66cb-491f-bb9e-d9e6f20e16f5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>300.00000000</minimum>
  <maximum>1000.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>630.87431694</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#ccfbf1</bgcolor>
  <foreground>#115e59</foreground>
  <fillcolor>#2dd4bf</fillcolor>
  <bordercolor>#223e4d</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#0f766e</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>425</y>
  <width>380</width>
  <height>51</height>
  <uuid>{56667bda-b29d-49dc-a2d0-560ec1aa5f6c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>You can change a slider's range in its properties dialog, if you want a broader or smaller range.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
