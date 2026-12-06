<CsoundSynthesizer>
<CsOptions>
-m128
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 64
nchnls = 4
0dbfs = 1

/* CSOUND 7 — What's new 4: User Defined Opcodes
   =============================================

   User Defined Opcodes are not new but
   1. They have a new syntax, and
   2. If this syntax is being used, the arrays
      use pass-by-reference instead of pass-by-copy.

   The old syntax remains valid, and if used,
   it works as before as pass-by-copy.

   Each button runs an example and writes the matching Markdown text into the
   Text Browser with outvalue "<name>/setmarkdown". Starting a new example
   stops any example that is still sounding.
*/

// written by joachim heintz 2025

selection@global:k = init(-1)

opcode selectOption(mess:S, instrnum:i):()
  if eventcycles() == 0 then
    outvalue "docs/setmarkdown", mess
    if selection >= 0 then
      turnoff2(selection, 0, 1)
    endif
    selection = instrnum
  endif
endop


opcode Destructive(arr:i[]):()
  for v,i in arr do
    arr[i] = -v
  od
endop

instr TestDestructive

  mess:S = {{# Destructive UDOs

The syntax for the new UDOs in Csound 7 is:

```csound
opcode name(inargs):(outargs)
  ...
endop
```

The main difference to the old UDOs is that the input arguments are referenced directly by the UDO, and not passed as a copy. This means that any input can now be changed destructively.

```csound
opcode Destructive(arr:i[]):()
  for v,i in arr do
    arr[i] = -v
  od
endop

instr TestDestructive
  myarr:i[] = [1,2,3,4,5]
  printarray(myarr)
  Destructive(myarr)
  printarray(myarr)
  turnoff
endin
```

returns:

```
 1.0000 2.0000 3.0000 4.0000 5.0000
 -1.0000 -2.0000 -3.0000 -4.0000 -5.0000
```

showing that `myarr` has been changed by the UDO.}}

  selectOption(mess, p1)

  myarr:i[] = [1,2,3,4,5]
  printarray(myarr)
  Destructive(myarr)
  printarray(myarr)
  turnoff

endin


opcode NonDestructive, 0, i[]
  arr:i[] xin
  for v,i in arr do
    arr[i] = -v
  od
endop

instr TestNonDestructive

  mess:S = {{# Non-destructive UDOs

The syntax for the old UDOs in Csound 6 remains valid:

```csound
opcode name,outtypes,intypes
  ...
endop
```

If this old syntax is used, the arguments are passed as a copy of the variable, so no destructive operations can apply.

```csound
opcode NonDestructive, 0, i[]
  arr:i[] xin
  for v,i in arr do
    arr[i] = -v
  od
endop

instr TestNonDestructive
  myarr:i[] = [1,2,3,4,5]
  printarray(myarr)
  NonDestructive(myarr)
  printarray(myarr)
  turnoff
endin
```

returns:

```
 1.0000 2.0000 3.0000 4.0000 5.0000
 1.0000 2.0000 3.0000 4.0000 5.0000
```

showing that `myarr` has not been changed by the UDO.}}

  selectOption(mess, p1)

  myarr:i[] = [1,2,3,4,5]
  printarray(myarr)
  NonDestructive(myarr)
  printarray(myarr)
  turnoff

endin


opcode Route(asigs:a[],hwouts:k[]):()
  for h,i in hwouts do
    outch(h,asigs[i])
  od
endop

instr ArrayRouting

  mess:S = {{# Array routing

As one of many examples of what to do with UDOs: this UDO takes an array of audio signals and an array of hardware output channels, and routes the audio signals to the channels.

(You need four channels for the following example to run properly.)

```csound
opcode Route(asigs:a[],hwouts:k[]):()
  for h,i in hwouts do
    outch(h,asigs[i])
  od
endop

instr ArrayRouting

  // array of hardware output channels (starting at 1)
  hw_out_chnls:k[] = [1,4]

  // array of audio signals
  audio_sigs:a[] = [poscil:a(.2,500),poscil:a(.2,400)]

  // output
  Route(audio_sigs,hw_out_chnls)

endin
```

So the 500 Hz tone will output to channel 1, and the 400 Hz tone will output to channel 4.}}

  selectOption(mess, p1)

  // array of hardware output channels (starting at 1)
  hw_out_chnls:k[] = [1,4]

  // array of audio signals
  audio_sigs:a[] = [poscil:a(.2,500),poscil:a(.2,400)]

  // output
  Route(audio_sigs,hw_out_chnls)

endin



</CsInstruments>
<CsScore>

</CsScore>
</CsoundSynthesizer>

<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>233</x>
 <y>169</y>
 <width>1103</width>
 <height>795</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#f0f0f0</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>16</x>
  <y>14</y>
  <width>700</width>
  <height>38</height>
  <uuid>{321802e3-d5a0-407d-a4e1-df59e780d96b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>What's New in Csound 7: New UDOs</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>24</fontsize>
  <padding>3</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>destructiveButton</objectName>
  <x>15</x>
  <y>60</y>
  <width>200</width>
  <height>42</height>
  <uuid>{9c6b0259-6016-411d-b9c8-a14161cc2423}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Destructive</text>
  <eventLine>i "TestDestructive" 0 1</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>14</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#e7e5ff</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>8</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>nonDestructiveButton</objectName>
  <x>15</x>
  <y>109</y>
  <width>200</width>
  <height>42</height>
  <uuid>{d0f0f4c4-8aae-4855-918c-eda974cc7d04}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Non-destructive</text>
  <eventLine>i "TestNonDestructive" 0 1</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>14</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#e7e5ff</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>8</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>routingButton</objectName>
  <x>15</x>
  <y>159</y>
  <width>200</width>
  <height>42</height>
  <uuid>{be92a551-06c7-48d7-884c-f6d975ab5ba1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Array routing</text>
  <eventLine>i "ArrayRouting" 0 3</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>14</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#e7e5ff</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>8</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>222</x>
  <y>60</y>
  <width>600</width>
  <height>652</height>
  <uuid>{dca2180d-3708-4a41-8865-eee375f49ef0}</uuid>
  <widgetName>docs</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Destructive UDOs

The syntax for the new UDOs in Csound 7 is:

```csound
opcode name(inargs):(outargs)
  ...
endop
```

The main difference to the old UDOs is that the input arguments are referenced directly by the UDO, and not passed as a copy. This means that any input can now be changed destructively.

```csound
opcode Destructive(arr:i[]):()
  for v,i in arr do
    arr[i] = -v
  od
endop

instr TestDestructive
  myarr:i[] = [1,2,3,4,5]
  printarray(myarr)
  Destructive(myarr)
  printarray(myarr)
  turnoff
endin
```

returns:

```
 1.0000 2.0000 3.0000 4.0000 5.0000
 -1.0000 -2.0000 -3.0000 -4.0000 -5.0000
```

showing that `myarr` has been changed by the UDO.</label>
  <css>h1, h2, h3 {
    color: #2c3e50;
    font-weight: bold;
    margin-top: 8px;
    margin-bottom: 8px;
}

p {
    color: #232627;
    font-size: 14px;
    line-height: 110%;
    margin-top: 6px;
    margin-bottom: 6px;
}

code {
    font-family: monospace;
    font-size: 14px;
    background-color: #f0e8f0;
}

pre {
    font-family: monospace;
    font-size: 11px;
    background-color: #f0e8f0;
}

blockquote {
    color: #a03030;
    background-color: #f7f7f7;
}
</css>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>10</padding>
  <color>#232627</color>
  <bgcolor mode="background">#f8f8fc</bgcolor>
  <bordercolor>#b0b0b0</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
</bsbPanel>
