/* Getting started 1.2 - Document structure

A .csd file has three main sections, some of which are optional: 

* CsOptions (optional)
* CsInstruments
* CsScore   (optional)

User-interface elements (Widgets) are also saved in the .csd file
but are not shown as code, the widgets appear in the widgets panel
*/

<CsoundSynthesizer>
<CsOptions>
--suppress-version  ; Do not print csound version
</CsOptions>

<CsInstruments>

; This is the header, it is not neded when running in csoundqt

sr     = 44100  ; samplerate, set directly in Edit/Configuration/Audio
ksmps  = 64     ; samples per cycle, same as sr
nchnls = 2      ; number of channels, also set in the configuration
0dbfs  = 1      ; amplitude maximum, not needed defaults to 1 in csoundqt

instr First
  prints(">>> First instrument!\n")
endin

instr Second
  prints(">>> Second instrument!\n")
endin

instr Third
  prints(">>> Third instrument!\n")
endin

; An instrument can also be started from the orchestra
; This starts the "Third" instrument at time=1 for 0.01 seconds
schedule(Third, 1, 0.01)

</CsInstruments>
<CsScore>
i "First"  0 0.01
i "Second" 1 0.01
e
</CsScore>
</CsoundSynthesizer>



<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>420</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#20282e</foreground>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>600</width>
  <height>400</height>
  <uuid>{ccd6f9ba-0f7f-4aee-9f23-e2f33a188351}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>The four sections of a Csound document</description>
  <label># Document structure

A Csound file has the following structure:

```xml
&lt;CsoundSynthesizer>
  &lt;CsOptions>...&lt;/CsOptions>
  &lt;CsInstruments>...&lt;/CsInstruments>
  &lt;CsScore>...&lt;/CsScore>
  &lt;bsbPanel>...&lt;/bsbPanel>
&lt;/CsoundSynthesizer>
```

- **CsOptions**: command line flags (optional)
- **CsInstruments**: header settings and instrument code.
- **CsScore**: when notes are playe (optional)
- **bsbPanel**: the CsoundQt widget layout, not shown to the user</label>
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
</bsbPanel>
