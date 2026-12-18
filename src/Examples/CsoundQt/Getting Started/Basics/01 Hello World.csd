<CsoundSynthesizer>
<CsInstruments>
/* Getting started 1.1 - Hello World

The smallest useful Csound instrument: print a greeting, then play a short
sine tone. Press Run, or click

This is a multi-line comment

*/

; An instrument is a named block of code. This one is a simple sine tone.
instr 1
  ; Writes a string to the Csound console. \n prints a new line 
  prints("Hello World!\n")
    
  ; generates a 440 Hz sine wave at one quarter of full scale.
  ; This is an audio signal, declared as such by the ":a" suffix
  signal:a = oscils(0.25, 440, 0)
  
  ; sends the audio signal to both output channels. Notice that
  ; here signal does not need the suffix
  out(signal, signal)
endin

</CsInstruments>

<CsScore>
; Score
; Call instrument 1 at time 0 for 1 seconds
i 1 0 1

</CsScore>

</CsoundSynthesizer>




<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>460</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#20282e</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>600</width>
  <height>355</height>
  <uuid>{3313e6cd-5971-4fd5-9538-184fa44ba154}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Introduction to the basic structure of an instrument</description>
  <label># Hello World

This is the smallest complete Csound example.

- `prints()` writes text to the console.
- `oscils()` creates a sine wave.
- `out()` sends audio to the speakers.

Lines beginning with `;` are comments, they are ignored by Csound.</label>
  <font>JetBrains Mono</font>
  <fontsize>11</fontsize>
  <padding>10</padding>
  <locked>false</locked>
  <color>#20282e</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <bordercolor>#b8c6d1</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBConsole" version="2">
  <objectName/>
  <x>11</x>
  <y>382</y>
  <width>600</width>
  <height>280</height>
  <uuid>{f5110231-cdd7-4e10-9b34-694f0f0b7f40}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Csound messages appear here</description>
  <font>ProggyCleanTT</font>
  <fontsize>16</fontsize>
  <color>#20282e</color>
  <bgcolor mode="background">#f8ffd7</bgcolor>
 </bsbObject>
</bsbPanel>
