/*Getting started.. Realtime Interaction: MIDI Notes

Configure MIDI in Settings/Audio or use the virtual MIDI Keyboard

The opcode 'massign' can be used to make new connections between MIDI 
and csound instruments. In this case, "massign 0, 1" assigns all channels 
to instrument 1.

The options midi-key-cps and midi-velocity-map place the
frequency and amplitude of each MIDI note event as the p4 and p5
arguments passed to the instrument selected by massign


*/
<CsoundSynthesizer>
<CsOptions>
 --midi-key-cps=4 --midi-velocity-amp=5
</CsOptions>

<CsInstruments>

massign(0, 1)  ; assign all midi-channels to instr 1

instr 1
  gain:i = 0.2
  note:a = oscili(p5*gain, p4) + oscili(p5*gain, p4+4)*cossegr:a(0, 1, 1, 1, 0)
  env:a  = madsr(0.01, 0.1, 0.9, 0.01)  
  note *= env
  out(note)
endin

instr monitor
  ; read the signals being sent to the outputs
  outsigs:a[] = monitor()
  
  ; send the dB value of the first channel to the vu widget
  rmsval:k = rms(outsigs[0])
  chnset(dbamp(lagud(rmsval, 0.1, 0.4)), "vu1")
endin

schedule(monitor, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann & Joachim Heintz (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026



<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>803</x>
 <y>279</y>
 <width>563</width>
 <height>397</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#075fa2</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu1</objectName>
  <x>13</x>
  <y>19</y>
  <width>39</width>
  <height>280</height>
  <uuid>{2c1bbd6c-a5af-4f94-aa02-7261701e2cfe}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#bcbdbe</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#bcbdbe</bordercolor>
 </bsbObject>
</bsbPanel>
