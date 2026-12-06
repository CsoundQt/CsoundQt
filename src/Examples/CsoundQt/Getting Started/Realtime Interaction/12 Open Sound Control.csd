/*Getting started.. Realtime Interaction: Open Sound Control

Open Sound Control (OSC) is a network protocol format for communication. 
With OSC you can easily send messages to other software.

In this example, two instruments are built, which show OSC usage with csound 

Instrument 1000 sends OSC messages to an IP-adress. You can generate values 
on two different channels, on the yellow side of the Widget Panel.
Instrument 1001 receives the OSC data from this IP-adress. When csound is 
running, you can see the reactions on the blue side

The port number is set via a widget

*/

<CsoundSynthesizer>
<CsInstruments>

; Define the IP adress, in this case it runs locally
#define IPADDRESS #"localhost"#

instr Send
  oscport:i = chnget("oscport")
  
  ; receive data from the Widget
  number:k  = chnget:k("sendNumber")  
  slider:k  = chnget:k("sendSlider")
  
  ; send data to the IP-adress, and port, when slider or number change
  oscsend number+slider, $IPADDRESS, oscport, "/blue", "ff", number, slider
endin


instr Receive
  ; Initialize the variables where the data will be placed
  numRcv:k, sldRcv:k = init(0)
  
  ; OSC port and handler
  oscport:i = chnget("oscport")
  handle:i = oscinit(oscport)
  
  ; "ff" defines the kind of data to receive, here two floating point numbers
  status:k = osclisten(handle, "/blue", "ff", numRcv, sldRcv)
  if (status == 1) then  
    ; Recieved some data, send the value to update the widgets
    chnset(numRcv, "rcvNumber")
    chnset(sldRcv, "rcvSlider")
  endif  
endin

schedule(Send, 0, -1)
schedule(Receive, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026







<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>456</x>
 <y>204</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#7da2a0</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>15</y>
  <width>149</width>
  <height>78</height>
  <uuid>{251e6b18-3cfc-4b47-8bf4-27722dd3fb37}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**OSC Port**</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#2a2a2a</color>
  <bgcolor mode="background">#dbffe1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>310</x>
  <y>100</y>
  <width>286</width>
  <height>407</height>
  <uuid>{954fadd5-cce1-413e-8112-89e726e598da}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**Receive**</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>true</locked>
  <color>#f4f4f4</color>
  <bgcolor mode="background">#1a63ff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>15</x>
  <y>100</y>
  <width>286</width>
  <height>407</height>
  <uuid>{0e2ba158-c297-43ef-a8c0-97ee46884040}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**Send**</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>true</locked>
  <color>#000000</color>
  <bgcolor mode="background">#f6ff11</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>sendNumber</objectName>
  <x>122</x>
  <y>165</y>
  <width>72</width>
  <height>30</height>
  <uuid>{054cd8e1-4a4f-44a5-9668-70e87bff0d9b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <value>41.60000000</value>
  <resolution>0.10000000</resolution>
  <minimum>-999999999999.00000000</minimum>
  <maximum>999999999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>sendSlider</objectName>
  <x>148</x>
  <y>225</y>
  <width>20</width>
  <height>200</height>
  <uuid>{10bd35db-21e2-4728-9b72-49ccd89f4343}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.61500000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#e1e2bf</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#588dff</fillcolor>
  <bordercolor>#588dff</bordercolor>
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
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>rcvNumber</objectName>
  <x>417</x>
  <y>165</y>
  <width>72</width>
  <height>30</height>
  <uuid>{c548dd30-0a6b-4914-ab04-38fcedf9b1da}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <value>41.59999847</value>
  <resolution>0.10000000</resolution>
  <minimum>-999999999999.00000000</minimum>
  <maximum>99999999999999.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <randomizable group="0">false</randomizable>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>rcvSlider</objectName>
  <x>360</x>
  <y>295</y>
  <width>200</width>
  <height>20</height>
  <uuid>{17bc5558-e8b2-4705-9b4c-417fe548d1d5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.61500001</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#e1f0ff</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#f6ff11</fillcolor>
  <bordercolor>#f6ff11</bordercolor>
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
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>oscport</objectName>
  <x>55</x>
  <y>45</y>
  <width>72</width>
  <height>30</height>
  <uuid>{23b7f431-445d-46b4-b1f0-547ba27afc62}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>JetBrains Mono</font>
  <fontsize>13</fontsize>
  <color>#303030</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>8000</minimum>
  <maximum>70000</maximum>
  <showArrows>true</showArrows>
  <randomizable group="0">false</randomizable>
  <value>47120</value>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>sendSlider</objectName>
  <x>120</x>
  <y>421</y>
  <width>80</width>
  <height>25</height>
  <uuid>{98463a56-ef4a-4b20-b396-a8a64441ae16}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.615</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>rcvSlider</objectName>
  <x>421</x>
  <y>294</y>
  <width>80</width>
  <height>25</height>
  <uuid>{2a06fabc-dac3-4307-9699-13e99f3d5e66}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.615</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <format/>
  <bold>true</bold>
  <padding>5</padding>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
