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
 --midi-key-cps=4 --midi-velocity=5
</CsOptions>

<CsInstruments>

massign(0, 1)  ; assign all midi-channels to instr 1

instr 1
  gain:i = 1.0
  vel:i = p5
  amp:i = ampdb(ampmidicurve:i(vel, 40, 1))
  note:a = oscili(amp*gain, p4) + oscili(amp*gain, p4+4)*cossegr:a(0, 1, 1, 1, 0)
  env:a  = madsr(0.01, 0.1, 0.9, 0.01)  
  note *= env
  outall(note)

  msg:S = sprintf("Note: %d, vel: %d", ftom:i(p4), vel)
  chnset(msg, "disp")
endin

instr monitor
  ; read the signals being sent to the outputs
  outsigs:a[] = monitor()
  
  ; send the dB value of the first channel to the vu widget
  rmsval:k = rms(outsigs[0])
  amp:k = lagud(rmsval, 0.04, 0.4)
  if metro(30) == 1 then
    chnset(dbamp(amp), "vu1")
  endif
endin

schedule(monitor, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
; written by Alex Hofmann & Joachim Heintz (Dec. 2009) - Incontri HMT-Hannover 
; modernized 2026




<bsbPanel units="pt">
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>disp</objectName>
  <x>123</x>
  <y>130</y>
  <width>138</width>
  <height>43</height>
  <uuid>{06a1d9e8-f736-44dc-9816-c452d01fcb06}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Note: 72, vel: 90</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <precision>3</precision>
  <format/>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>14</x>
  <y>309</y>
  <width>320</width>
  <height>186</height>
  <uuid>{79c8943e-8667-4afb-bf32-4714b1b59344}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>**Configure MIDI in Settings/Audio or use the virtual MIDI Keyboard**
-------------------

The opcode **massign** can be used to make new connections between MIDI
and csound instruments. In this case, "massign 0, 1" assigns all channels
to instrument 1.

The options **midi-key-cps** and **midi-velocity** place the
frequency and velocity of each MIDI note event as the p4 and p5
arguments passed to the instrument selected by `massign`</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
