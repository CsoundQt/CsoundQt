<CsoundSynthesizer>
<CsOptions>
-m128
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

0dbfs = 1

seed(0)

/* CSOUND 7 — What's New 1: VARIABLES
   ==================================

   Variables can now have any name except opcode names and other constants.
   The type of a variable is declared explicitly then.
   Global variables are declared via the @global signifier.

   Each button plays a short audio example and writes the matching Markdown
   text into the Text Browser with outvalue "<name>/setmarkdown". Starting a
   new example stops any example that is still sounding.
*/

// written by joachim heintz 2025

selection@global:k = init(-1)
dry@global:a init 0

opcode selectOption(mess:S, instrnum:i):()
  if eventcycles() == 0 then
    outvalue "docs/setmarkdown", mess
    if selection >= 0 then
      turnoff2(selection, 0, 1)  
    endif
    selection = instrnum
  endif
endop

instr Old

  mess:S = {{# Old way (before Csound 7)

Variable names had to start with `i`, `k`, `a` or `S` to declare their 
type: i-rate, k-rate, a-rate or string. This is a typical example:

```csound
instr Old

  iFreq = p4
  iDb = p5

  kGliss = randomi:k(iFreq*0.9,iFreq*1.1,3,3)
  aSound = vco2(ampdb(iDb),kGliss)
  outall(linenr:a(aSound,.1,.1,.01))

endin
```}}
  selectOption(mess, p1)
  
  iFreq = p4
  iDb = p5

  kGliss = randomi:k(iFreq*0.9,iFreq*1.1,3,3)
  aSound = vco2(ampdb(iDb),kGliss)
  outall(linenr:a(aSound,.1,.1,.01))

endin

instr New

  mess:S = {{# New way (Csound 7)

Any name is allowed; the type is declared with `:i`, `:k`, `:a` and so on. The same example:

```csound
instr New

  freq:i = p4
  dB:i = p5

  glissando:k = randomi(freq*0.9,freq*1.1,3,3)
  sound:a = vco2(ampdb(dB),glissando)
  outall(linenr(sound,.1,.1,.01))

endin
```

We do not write `randomi:k` here: the new parser chooses the appropriate version of `randomi`. 
It is still recommended for doubtful cases.}}

  ; One-shot: a string outvalue would re-render on every control cycle.
  selectOption(mess, p1)

  freq:i = p4
  dB:i = p5

  glissando:k = randomi(freq*0.9,freq*1.1,3,3)
  sound:a = vco2(ampdb(dB),glissando)
  outall(linenr(sound,.1,.1,.01))

endin

instr Globals

  mess:S = {{# Global variables

Before Csound 7 a global variable started with `g`, for example `gkFreq` or `gaReverb`. 
Csound 7 uses the `@global` specifier instead. Here the global audio variable `dry` is 
sent to another instrument for reverberation:

```csound

dry@global:a init 0
  
instr Globals

  dry += diskin:a("fox.wav") / 3
  dry += pinkish(.05)
  schedule(GlobalsReverb,0,p3+3)

endin

instr GlobalsReverb

  wet:a = reverb2(dry,2,.5)
  outall(dry/5+wet/2)
  dry = 0

endin
```}}

  selectOption(mess, p1)

  dry += diskin:a("fox.wav") / 3
  dry += pinkish(.05)
  schedule(GlobalsReverb, 0, p3+3)

endin

instr GlobalsReverb

  wet:a = reverb2(dry,2,.5)
  outall(dry/5+wet/2)
  dry = 0

endin

instr Conflicts

  mess:S = {{# Name conflicts

A variable can be an opcode name, in which case it will shadow the opcode 
within the instrument where the variable is defined

```csound
instr Shadow

  db:i = p4

endin
```

Csound will compile fine, but the opcode db will not be available
in this instrument

}}

  selectOption(mess, p1)
  
  db:i = p4
  iamp = db(-6)
  
endin

</CsInstruments>
</CsoundSynthesizer>




<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>411</x>
 <y>98</y>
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
  <label>What's New in Csound 7: Variable Declaration</label>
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
  <objectName>oldButton</objectName>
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
  <text>Legacy Style</text>
  <eventLine>i "Old" 0 3 400 -10</eventLine>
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
  <objectName>newButton</objectName>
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
  <text>New Syntax</text>
  <eventLine>i "New" 0 3 400 -10</eventLine>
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
  <objectName>globalsButton</objectName>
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
  <text>Globals</text>
  <eventLine>i "Globals" 0 3</eventLine>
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
  <objectName>conflictsButton</objectName>
  <x>15</x>
  <y>209</y>
  <width>200</width>
  <height>42</height>
  <uuid>{0d48ac7b-aeef-4148-a6da-613ff90375a6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Name Conflicts</text>
  <eventLine>i "Conflicts" 0 0</eventLine>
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
  <label># Global variables

Before Csound 7 a global variable started with `g`, for example `gkFreq` or `gaReverb`. 
Csound 7 uses the `@global` specifier instead. Here the global audio variable `dry` is 
sent to another instrument for reverberation:

```csound

dry@global:a init 0
  
instr Globals

  dry += diskin:a("fox.wav") / 3
  dry += pinkish(.05)
  schedule(GlobalsReverb,0,p3+3)

endin

instr GlobalsReverb

  wet:a = reverb2(dry,2,.5)
  outall(dry/5+wet/2)
  dry = 0

endin
```</label>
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
