/* Getting started..  Control structures

Let's add tones

*/
; written by Alex Hofmann (Mar. 2010) - Incontri HMT-Hannover 
; modernized 2026

<CsoundSynthesizer>
<CsInstruments>

seed(0)  ; makes the random choice each time different

instr 100  ; Oscillator
  threshold:i = p4
  env:a = madsr(0.1, 0.1, 0.9, 0.1)
  pitch:i = 60 + random(0, threshold)

  ; Sine-Osc, producing random freqs between 440 and 1760 hz
  sig:a = oscili(0.1, mtof(pitch), -1, random(0, 1)) * env
  out(sig, sig)
endin

; A range loop, counting from 1 to num (the end is inclusive)..
instr 1
  threshold:i = p4
  num:i = p5
  for idx:i in [1 ... num] do
    schedule(100, 0, 1, threshold)
  od
endin

; The same iterations, with the range starting at zero..
instr 2
  threshold:i = p4
  num:i = p5
  for idx:i in [0 ... num - 1] do
    schedule(100, 0, 1, threshold)
  od
endin


schedule(1, 0, 0., 24, 11)
schedule(2, 3, 0., 24, 5)
schedule(2, 5, 0., 12, 5)
schedule(2, 7, 0., 2, 5)
schedule(1, 10, 0., 24, 11)
schedule(2, 13, 0., 24, 5)
schedule(2, 15, 0., 12, 5)
schedule(2, 17, 0., 2, 5)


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
 <bgcolor mode="background">#ffffff</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBScope" version="2">
  <objectName/>
  <x>24</x>
  <y>26</y>
  <width>350</width>
  <height>150</height>
  <uuid>{bd0a0ae1-2149-4248-82ce-26a3860e190b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <objectName2/>
  <value>-255.00000000</value>
  <type>scope</type>
  <source>output</source>
  <zoomx>2.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <mode>0.00000000</mode>
  <triggermode>TriggerUp</triggermode>
  <antialias>true</antialias>
  <bgcolor>#161616</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#c4c4c4</gridcolor>
  <showoverlay>true</showoverlay>
  <showruler>false</showruler>
 </bsbObject>
</bsbPanel>
