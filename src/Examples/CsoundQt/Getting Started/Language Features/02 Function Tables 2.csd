/*Getting started.. Function-Tables

It is also possible to create and fill an f-table from within the orchestra. In this case, the 'ftgen' opcode is used.

Filling an f-table directly from within the orchestra looks like this:
giMyNumbers ftgen 12, 0, -7, -2, 1, 2, 3, 4, 5, 6, 7
Here the f-table No. 12 has the size 7 and is filled with this list of numbers: [1, 2, 3, 4, 5, 6, 7]


gir ftgen ifn, itime, isize, igen, iarga [, iargb ] [...] 
gir     - the number of the table created. Global variables can be read independent from the current instrument, useful here
ifn     - is the number of the F-Table, and will be your later keycode to read it out
          If ifn is zero, the number is assigned automatically.
itime   - normally 0, indicates when the table is allocated
isize   - size of the table
igen    - the number of the GEN ROUTINE
iaga..b - arguments used by the GEN ROUTINES to calculate the numbers

; Original written by Alex Hofmann (Mar. 2010) - Incontri HMT-Hannover 

*/
<CsoundSynthesizer>
<CsInstruments>

; a sinewave will be generated and stored into Table No. 1
sine:i = ftgen(0, 0, 4096, 10, 1)

; a sinewave and 6 harmonics
sineharm:i = ftgen(0, 0, 4096, 10, 1, 1, 1, 1, 1, 1, 1, 1)

; White Noise
wnoise:i = ftgen(0, 0, 4096, 21, 1)

tabnums@global:i[] = [sine, sineharm, wnoise]


instr 1
  amp:i = p4
  pch:i = p5
  num:i = tabnums[p2 % lenarray(tabnums)]
  env:a = madsr(0.1, 0.1, 1, 0.3)
  sig:a = oscili(amp, cpspch(pch), num)
  out(sig*env, sig*env)
  chnset(num, "tabplot")
endin

</CsInstruments>

<CsScore>
;ins strt dur  amp  freq  		table-number
t 0 220

i 1 1 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0 
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0
i 1 + 0.5 0.3 10.0

e
</CsScore>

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
  <x>6</x>
  <y>223</y>
  <width>400</width>
  <height>158</height>
  <uuid>{ed41ad63-73be-4960-b6fe-183b565ce956}</uuid>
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
  <showoverlay>false</showoverlay>
  <showruler>true</showruler>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>6</x>
  <y>5</y>
  <width>396</width>
  <height>58</height>
  <uuid>{912fe89d-708b-44c9-b6f5-537c335d210f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>In this graph, one can see the result of the  generated F-Table values.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>7</x>
  <y>193</y>
  <width>398</width>
  <height>31</height>
  <uuid>{28be8cb0-7e8b-49fd-b163-95402e5aef94}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The output-waveform..</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBTableDisplay" version="2">
  <objectName>tabplot</objectName>
  <x>7</x>
  <y>61</y>
  <width>395</width>
  <height>126</height>
  <uuid>{cb83a7f4-aa95-43fb-aa95-c6d924d4f6af}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <foreground>#ffc103</foreground>
  <background>#181818</background>
  <gridcolor>#48a0a0a0</gridcolor>
  <axiscolor>#bebebe</axiscolor>
  <samplerate>1</samplerate>
  <range>0.00</range>
  <linewidth>1</linewidth>
  <plottype>line</plottype>
  <pointradius>0</pointradius>
  <zoom>1.000000</zoom>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>5</x>
  <y>396</y>
  <width>478</width>
  <height>278</height>
  <uuid>{1697d034-15a9-4dd0-b946-c5387d5063e0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>```csound
gir ftgen ifn, itime, isize, igen, iarga [, iargb ] [...] 
```

&lt;br>&lt;/br>

| Arg  | Description |
|------|-------------|
| **gir** | Number of the table created. |
| **ifn** | Number of the F-Table, usually 0, which lets csound assign a number |
| **itime** | Normally 0, indicates when the table is allocated |
| **isize** | Size of the table |
| **igen**  | GEN routine number | 
| ...       | The rest of the arguments |</label>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>4</padding>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
