/* Getting started..  Control structures

*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  ; The end of the range is inclusive:
  for idx in [1 ... 5] do
    prints("Take a  T-Shirt and put it in the bag! \n")
    prints(" Now we have %i T-Shirts in the bag..\n", idx)
  od
endin



instr 2
  ; The same five iterations can start at zero. The range [0 ... 4]
  ; also ends inclusively, so it has five elements.
  for idx in [0 ... 4] do
    prints("Take a  T-Shirt and put it in the bag! \n")
    prints(" Now we have %i T-Shirts in the bag..\n", idx+1)
  od
endin

</CsInstruments>
<CsScore>
i 1 0 0
i 2 1 1
e
</CsScore>
</CsoundSynthesizer>
; written by Alex Hofmann (Mar. 2010) - Incontri HMT-Hannover 

<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>1013</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#ffffff</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>57</x>
  <y>46</y>
  <width>80</width>
  <height>25</height>
  <uuid>{8f2703e4-5434-4ee1-8ddd-dd5a2a139033}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Nothing here...</label>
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
</bsbPanel>
