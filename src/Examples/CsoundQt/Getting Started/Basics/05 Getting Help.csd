/* Getting started 1.5 - Getting help

Select an opcode in the editor and press Shift+F1 to open its manual entry.
Press F1 to open the quick help

The status bar always shows a short description of the opcode at the cursor
*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  ; Select expon or oscili and press Shift+F1 for help.
  freq:k = expon(1000, 10, 500)
  signal:a = oscili(0.2, freq)
  chnset(freq, "freqsweep")
  out(signal, signal)
endin

; Run instr 1 for 10 seconds
schedule(1, 0, 10)

; Signal that the performance is finished. Otherwise csound keeps
; running, waiting for events
eventi("e", 10)

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>440</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#20282e</foreground>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>600</width>
  <height>300</height>
  <uuid>{6eed0236-32ca-4e50-967c-fd52e7cfe88b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>How to look up opcodes in CsoundQt</description>
  <label># Getting help

CsoundQt offers several ways to learn about an opcode:

- Place the cursor in a word like "oscili" or "expon" and press **Shift+F1** to show the manual page for that opcode
- Place the cursor in an opcode and press **F1** to show quick help for that object
- The statusbar always shows the signature for any opcode near the cursor.
- Use the Help menu to open the Csound manual.

Try it with these opcodes:

```csound
kFreq = expon(1000, 10, 500)
aSignal = oscili(0.2, kFreq, 1)
out(aSignal, aSignal)
```</label>
  <font>JetBrains Mono</font>
  <fontsize>11</fontsize>
  <padding>10</padding>
  <color>#20282e</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <bordercolor>#b8c6d1</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freqsweep</objectName>
  <x>10</x>
  <y>320</y>
  <width>200</width>
  <height>60</height>
  <uuid>{1e420d05-c42b-4071-b7c0-d1a039c83644}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Live frequency</description>
  <label>500.0</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <precision>1</precision>
  <format/>
  <padding>4</padding>
  <color>#ffffff</color>
  <bgcolor mode="background">#1a5f8b</bgcolor>
  <bordercolor>#1a5f8b</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>213</x>
  <y>324</y>
  <width>380</width>
  <height>45</height>
  <uuid>{73e3dce0-55f3-478b-80e6-1fbcd17321ac}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The frequency display updates while the note plays.</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>4</padding>
  <locked>false</locked>
  <color>#20282e</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
