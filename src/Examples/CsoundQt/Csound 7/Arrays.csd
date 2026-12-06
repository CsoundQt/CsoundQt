<CsoundSynthesizer>
<CsOptions>
-m128
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

seed(0)

/* CSOUND 7 — What's new 2: ARRAYS
   ===============================

   Arrays are in Csound since 2013 but Csound 7 offers many new features which
   make using arrays easier and more similar to other programming languages.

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

instr Arr_1

  mess:S = {{# Literal arrays

It is now possible to write an array in the way we know from other programming languages:

```csound
myarray:type[] = [element 1, element 2, ...]
```

where `type` is `i`, `k`, `a` or `S`, for i-rate, k-rate, a-rate or string arrays. This is a simple example for an i-array:

```csound
myarray:i[] = [1,2,3,5,8]
  prints("Elements in myarray:\n")
  show:S = "  "
  for item:i in myarray do
    show = strcat(show, sprintf("%d ", item))
  od
  prints(show)
  prints("\n")

```

returns:

```
Elements in myarray:
  1 2 3 5 8
```}}

  selectOption(mess, p1)

  myarray:i[] = [1,2,3,5,8]
  prints("Elements in myarray:\n")
  show:S = "  "
  for item:i in myarray do
    show = strcat(show, sprintf("%d ", item))
  od
  prints(show)
  prints("\n")

endin

instr Arr_2

  mess:S = {{# String arrays

This is a simple example for a string array. It does not matter whether we 
give it a variable name, or write it directly into brackets. Both forms 
are possible:

```csound
myarray:S[] = ["one","two","three","five","eight"]
for el in myarray do
  ...
od
```

or

```csound
for el in ["one","two","three","five","eight"] do
  ...
od
```

The code

```csound
myarray:S[] = ["one","two","three","five","eight"]
prints("Elements in myarray:")
show:S = "  "
for item:S in myarray do
  show = strcat(show,sprintf("\"%s\" ", item))
od
prints(show)
prints("\n")
```

returns:

```
Elements in myarray:
  "one" "two" "three" "five" "eight"
```}}

  selectOption(mess, p1)

  myarray:S[] = ["one","two","three","five","eight"]
  prints("Elements in myarray:\n")
  show:S = "  "
  for item:S in myarray do
    show = strcat(show,sprintf("\"%s\" ", item))
  od
  prints(show)
  prints("\n")
endin

instr Arr_3

  mess:S = {{# k- and a-arrays

It is also possible to insert k- and a-variables in the `[...]` short form of array declaration. (Behind the curtain it is only another way of calling the opcode `fillarray`.)

This example creates a k-array with two random envelopes, and an audio array with two audio signals. As a proof of concept, the audio signals are swapped from time to time.

```csound

// two random k-rate envelopes in an array
  env:k[] = [randomi:k(-20,0,15,3),randomi:k(-20,0,15,3)]

  // two mono sound streams
  a1 = diskin:a("fox.wav",randomi:k(.7,1.1,1,3),0,1)
  a2 = diskin:a("ClassGuitMono.flac",randomi:k(.8,1.3,1,3),0,1)

  // apply envelopes and put into array
  audio:a[] = [a1*ampdb(env[0]), a2*ampdb(env[1])]

  // sometimes swap the audio channels (clicks may occur)
  if (randomh:k(0,2,1,3) > 1) then
    audio = [audio[1], audio[0]]
  endif

  // output
  out(audio)

```}}

  selectOption(mess, p1)

  // two random k-rate envelopes in an array
  env:k[] = [randomi:k(-20,0,15,3),randomi:k(-20,0,15,3)]

  // two mono sound streams
  a1 = diskin:a("fox.wav",randomi:k(.7,1.1,1,3),0,1)
  a2 = diskin:a("ClassGuitMono.flac",randomi:k(.8,1.3,1,3),0,1)

  // apply envelopes and put into array
  audio:a[] = [a1*ampdb(env[0]), a2*ampdb(env[1])]

  // sometimes swap the audio channels (clicks may occur)
  if (randomh:k(0,2,1,3) > 1) then
    audio = [audio[1], audio[0]]
  endif

  // output
  out(audio)

endin

instr Arr_4

  mess:S = {{# Ranges with ...

Csound 7 offers a nice shortcut for the `genarray` opcode. The syntax is:

```csound
[from ... to, increment]
```

If the increment is not specified, it is 1. Here are two simple examples:

```csound
// integers from 1 to 10 (included)
myarr1:i[] = [1 ... 10]
// print the content
printarray(myarr1,"%d","Content of myarr1:")

// frequency values from 200 to 2000, in steps of 100
myarr2:i[] = [200 ... 2000, 100]
// print the content
printarray(myarr2,"%d","Content of myarr2:")
```

And this is the output:

```
content of myarr1:
  1 2 3 4 5 6 7 8 9 10

content of myarr2:
  200 300 400 500 600 700 800 900 1000 1100
  1200 1300 1400 1500 1600 1700 1800 1900 2000
```}}

  selectOption(mess, p1)

  // integers from 1 to 10 (included)
  myarr1:i[] = [1 ... 10]
  // print the content
  printarray(myarr1, "%d", "Content of myarr1:")

  // frequency values from 200 to 2000, in steps of 100
  myarr2:i[] = [200 ... 2000, 100]
  // print the content
  printarray(myarr2, "%d", "Content of myarr2:")

endin

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>822</width>
 <height>712</height>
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
  <label>What's New in Csound 7: Array Features</label>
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
  <objectName>arr1Button</objectName>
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
  <text>Literal arrays</text>
  <eventLine>i "Arr_1" 0 0</eventLine>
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
  <objectName>arr2Button</objectName>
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
  <text>String arrays</text>
  <eventLine>i "Arr_2" 0 0</eventLine>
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
  <objectName>arr3Button</objectName>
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
  <text>k / a arrays</text>
  <eventLine>i "Arr_3" 0 5</eventLine>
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
  <objectName>arr4Button</objectName>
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
  <text>Ranges</text>
  <eventLine>i "Arr_4" 0 0</eventLine>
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
  <label># Ranges with ...

Csound 7 offers a nice shortcut for the `genarray` opcode. The syntax is:

```csound
[from ... to, increment]
```

If the increment is not specified, it is 1. Here are two simple examples:

```csound
// integers from 1 to 10 (included)
myarr1:i[] = [1 ... 10]
// print the content
printarray(myarr1,"%d","Content of myarr1:")

// frequency values from 200 to 2000, in steps of 100
myarr2:i[] = [200 ... 2000, 100]
// print the content
printarray(myarr2,"%d","Content of myarr2:")
```

And this is the output:

```
content of myarr1:
  1 2 3 4 5 6 7 8 9 10

content of myarr2:
  200 300 400 500 600 700 800 900 1000 1100
  1200 1300 1400 1500 1600 1700 1800 1900 2000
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
