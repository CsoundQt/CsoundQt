/* Getting Started .. Realtime Interaction: Widgets 2

Make the Widgets-panel visible, by clicking the Widgets symbol 
in the toolbar or pressing Cmd+1 for Mac or Ctrl+1 for Windows and Linux.

*/

<CsoundSynthesizer>
<CsInstruments>


instr 1
  freq:k = chnget:k("freq")
  sig:a  = oscil(0.1, lag(freq, 0.1))
  out(sig, sig)
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>





<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#075fa2</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>10</x>
  <y>21</y>
  <width>377</width>
  <height>152</height>
  <uuid>{61b4de03-c3bd-49a6-9e54-2f027c7d8b0d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Using Widgets

--------------


You can receive Widget values in the Csound orchestra using "channels". You use channel names to identify them, and you must set the channel name in the Widget and in the orchestra's invalue opcode.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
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
  <x>10</x>
  <y>300</y>
  <width>377</width>
  <height>227</height>
  <uuid>{ba0489e8-4f09-443d-bd82-4a57532c1e31}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Enter the slider's properties by right-clicking (or control-clicking) and selecting "Properties". This will open the Widget Properties dialog, which will allow you to set the Widget's channel name. The channel is set to `freq`.
When csound is running the slider sends the value to csound, which reads it via the `chnget` opcode

----------------
You can change a slider's range in its properties dialog, if you want a broader or smaller range.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#f1f1f1</color>
  <bgcolor mode="background">#1d73b5</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>freq</objectName>
  <x>10</x>
  <y>225</y>
  <width>366</width>
  <height>21</height>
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
  <value>540.98360656</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#043354</bgcolor>
  <foreground>#65bff0</foreground>
  <fillcolor>#1d73b5</fillcolor>
  <bordercolor>#65bff0</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>2</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a1a1a1</rulercolor>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freq</objectName>
  <x>175</x>
  <y>226</y>
  <width>60</width>
  <height>20</height>
  <uuid>{ed08dc20-2950-4d5f-a0a5-6509625ede4c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>541</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>ProggyCleanTT</font>
  <fontsize>16</fontsize>
  <precision>0</precision>
  <format/>
  <padding>4</padding>
  <color>#e5fbff</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
