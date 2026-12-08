<CsoundSynthesizer>
<CsMeta>
plugins = ["klib", "else"]
</CsMeta>

<CsInstruments>

/*
This example uses the external plugins klib and else in
https://github.com/csound-plugins/csound-plugins
*/

ksmps  = 64
nchnls = 2
0dbfs  = 1

gi_refreshRate = 20

opcode makeCircBuffer(idur:i):i
  /* creates a circular buffer
  */
  ; quantize table length to ksmps
  inumsamples = ceil(sr*idur / ksmps) * ksmps
  itable = ftgen(0, 0, inumsamples, 2, 0)
  iobj = dict_new("str:float", 
                  "table", itable, 
                  "writePointer", 0, 
                  "readPointer", 0, 
                  "recDur", 0)
  xout iobj
endop

instr recCircBuffer
  ibuf, ichan passign 4
  itab    = dict_get:i(ibuf, "table")
  itablen = ftlen(itab)
  imaxdur = itablen / sr
  ftset itab, 0
  ktime  = timeinsts()
  asig   = inch(ichan)
  aindex = accum:a(1) % itablen
  tablew(asig, aindex, itab)
  dict_set ibuf, "recDur", min(ktime, imaxdur)
  kwritePointer = aindex[ksmps-1]
  dict_set ibuf, "writePointer", kwritePointer
  dict_set ibuf, "readPointer", ktime < imaxdur ? 0 : kwritePointer
endin

instr playCircBuffer
  ibuf, ispeed, ichan passign 4
  idur    = dict_get(ibuf, "recDur")
  itab    = dict_get(ibuf, "table")
  ioffset = dict_get(ibuf, "readPointer")
  ifade   = 0.08
  asig = table3(line:a(0, idur/ispeed, idur*sr), itab, 0, ioffset, 1)
  asig *= linsegr:a(0, ifade, 1, ifade, 0)
  outch ichan, asig
  if !isreleasing() && timeinsts:k() > (idur/ispeed - ifade - 2*ksmps/sr) then
    turnoff2 p1, 4, 1
  endif
endin

opcode toggleInstr(Sname:S, kgate:k, idt:i, kp4:O, kp5:O, kp6:O, kp7:O, kp8:O, kp9:O):()
  if changed2(kgate) == 0 kgoto skip
  if kgate == 1 then
    schedulek Sname, idt, -1, kp4, kp5, kp6, kp7, kp8, kp9
  else
    turnoff2 Sname, 0, 1
  endif
skip:
endop

instr main
  ; a circular buffer with a max. recording duration of 20 secs

  ibuf    = makeCircBuffer(20)
  itabnum = dict_get:i(ibuf, "table")
  
  prints("itabnum: %d\n", itabnum)

  krec  = chnget("record")
  kplay = 1 - krec

  toggleInstr "recCircBuffer", krec, 0, ibuf, 1
  toggleInstr "playCircBuffer", kplay, 0.01, ibuf, /*speed*/ 1, /*outchannel*/ 1
  
 
  sig:a = inch(1)
  vu:k = lagud:k(dbamp:k(rms(sig)), 0.05, 1)
  
  if metro(30) == 1 then
    chnset vu, "vu1"
  endif

  chnset metro(gi_refreshRate) == 1 ? -1 : itabnum, "plot"

endin

schedule "main", 0, -1


</CsInstruments>
</CsoundSynthesizer>





<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>610</width>
 <height>288</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#363636</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>28</x>
  <y>131</y>
  <width>864</width>
  <height>334</height>
  <uuid>{5d13f242-25ab-4a3d-a1ce-490cad12843f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#5a5a5a</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>record</objectName>
  <x>25</x>
  <y>30</y>
  <width>80</width>
  <height>80</height>
  <uuid>{b8ffa76d-0f30-4672-a916-b7fd3942830f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>REC</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>24</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#a23600</color>
  <pressedColor>#ff7733</pressedColor>
  <borderColor>#ff7733</borderColor>
  <textColor>#d0d0d0</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>6</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut>R</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBTableDisplay" version="2">
  <objectName>plot</objectName>
  <x>37</x>
  <y>141</y>
  <width>785</width>
  <height>314</height>
  <uuid>{773494f8-6777-408a-89a3-0e7ad186ebda}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <foreground>#ffc103</foreground>
  <background>#2f2f2f</background>
  <gridcolor>#48a0a0a0</gridcolor>
  <axiscolor>#bebebe</axiscolor>
  <samplerate>1</samplerate>
  <range>1.00</range>
  <linewidth>1</linewidth>
  <plottype>line</plottype>
  <pointradius>0</pointradius>
  <zoom>1.000000</zoom>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>125</x>
  <y>30</y>
  <width>253</width>
  <height>80</height>
  <uuid>{0ce7c4c9-e87d-4692-acf1-30fcca980c05}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Press the button or the key "R" to toggle recording</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>12</padding>
  <locked>false</locked>
  <color>#f0f0f0</color>
  <bgcolor mode="background">#5a5a5a</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu1</objectName>
  <x>832</x>
  <y>142</y>
  <width>40</width>
  <height>304</height>
  <uuid>{0e4bc55e-9f98-4cc7-bf8f-3835dda85d4d}</uuid>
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
