<CsoundSynthesizer>
<CsOptions>
-m128
</CsOptions>
<CsInstruments>

seed(0)

/* CSOUND 7 — What's new 3: FOR LOOPS
   ==================================

   One of the most important extensions of Csound 7 is the introduction of
   for-loops. This simplifies many jobs which were a bit laborious before.

   Each button runs an example and writes the matching Markdown text into the
   Text Browser with outvalue "<name>/setmarkdown". Starting a new example
   stops any example that is still sounding.
*/

// written by joachim heintz 2025

selection@global:k = init(-1)

opcode selectOption(mess:S, instrnum:i):()
  if eventcycles() == 0 then
    outvalue "docs/setmarkdown", mess
    ; The last example starts separate PlaySine instruments.
    turnoff2(instrnum("PlaySine"), 0, 1)
    if selection >= 0 then
      turnoff2(selection, 0, 1)
    endif
    selection = instrnum
  endif
endop

instr I_Loop_Simple

  mess:S = {{# Simple for-loop

The basic syntax of the for-loop in Csound 7 is:

```csound
for var in array do
  ...
od
```

If the type is not specified, the variable follows the type of the array. In this example `num` is i-rate because the array is i-rate:

```csound
for num in [1,2,3,5,8] do
  print(num)
od
```

returns:

```
num = 1.000
num = 2.000
num = 3.000
num = 5.000
num = 8.000
```}}

  selectOption(mess, p1)

  // num is not specified: i-rate because of the i-rate array
  for num in [1,2,3,5,8] do
    print(num)
  od

endin

instr I_Loop_With_Counter

  mess:S = {{# Loop counter

If we use two variables in a for-loop, the second variable counts the iterations, starting at zero:

```csound
for var,i in array do
  ...
od
```

This is the code for a simple example:

```csound
for num,i in [1,2,3,5,8] do
  print(num,i)
od
```

It returns:

```
num = 1.000	i = 0.000
num = 2.000	i = 1.000
num = 3.000	i = 2.000
num = 5.000	i = 3.000
num = 8.000	i = 4.000
```}}

  selectOption(mess, p1)

  // the same but with loop counter
  for num,i in [1,2,3,5,8] do
    print(num,i)
  od

endin

instr S_Loop_With_Counter

  mess:S = {{# Reversing an array

This for-loop uses the counter to reverse a string array:

```csound
// an array of strings
arr:S[] = ["one","two","three","five","eight"]
// create an empty array for the reversed array
rev:S[] init lenarray(arr)
// loop with string variable s and counter i
for s,i in arr do
  // show the element for each loop
  prints("i = %d, s = \\"%s\\"\\n", i+1, s)
  // fill the second array in reverse order
  rev[i] = arr[lenarray(arr)-1-i]
od
// print the reversed array
prints("Reversed Array:\\n")
printarray(rev)
```

returns:

```
i = 1, s = "one"
i = 2, s = "two"
i = 3, s = "three"
i = 4, s = "five"
i = 5, s = "eight"
Reversed Array:
 "eight", "five", "three", "two", "one"
```}}

  selectOption(mess, p1)

  // an array of strings
  arr:S[] = ["one","two","three","five","eight"]
  // create an empty array for the reversed array
  rev:S[] init lenarray(arr)
  
  for s,i in arr do
    // show the element for each loop
    prints("i = %d, s = \"%s\"\n", i+1, s)
    // fill the second array
    rev[i] = arr[lenarray(arr)-1-i]
  od
  
  // print the reversed array
  prints("Reversed Array:\n")
  printarray(rev)
  turnoff

endin

instr Short

  mess:S = {{# Ranges

This for-loop uses the short form of the `genarray` opcode:

```csound
[start ... end, increment]
```

It iterates over an array of numbers, starting at 200, ending at 2000, in steps of 100. In each loop one instance of the instrument `PlaySine` is called, with the array element as frequency (p4 in the instrument call). This results in 20 sines with frequency ratios 2:3:4:5 ...

```csound
instr Short

  strt:i init 0
  for freq in [200 ... 2000, 100] do
    schedule(PlaySine,strt,5-strt,freq)
    strt += 1/8
  od

endin

instr PlaySine

  env:a = transeg(.1,p3,-3,0)
  outall(poscil:a(env,p4))

endin
```}}

  selectOption(mess, p1)

  strt:i init 0
  for freq in [200 ... 2000, 100] do
    schedule(PlaySine,strt,5-strt,freq)
    strt += 1/8
  od

endin

instr PlaySine

  env:a = transeg(.1,p3,-3,0)
  outall(poscil:a(env,p4))

endin

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>262</x>
 <y>102</y>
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
  <label>What's New in Csound 7: For-Loops</label>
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
  <objectName>simpleButton</objectName>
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
  <text>Simple loop</text>
  <eventLine>i "I_Loop_Simple" 0 0</eventLine>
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
  <objectName>counterButton</objectName>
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
  <text>Loop counter</text>
  <eventLine>i "I_Loop_With_Counter" 0 0</eventLine>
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
  <objectName>reverseButton</objectName>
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
  <text>Reverse array</text>
  <eventLine>i "S_Loop_With_Counter" 0 1</eventLine>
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
  <objectName>rangesButton</objectName>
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
  <eventLine>i "Short" 0 0</eventLine>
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
  <label># Reversing an array

This for-loop uses the counter to reverse a string array:

```csound
// an array of strings
arr:S[] = ["one","two","three","five","eight"]
// create an empty array for the reversed array
rev:S[] init lenarray(arr)
// loop with string variable s and counter i
for s,i in arr do
  // show the element for each loop
  prints("i = %d, s = \"%s\"\n", i+1, s)
  // fill the second array in reverse order
  rev[i] = arr[lenarray(arr)-1-i]
od
// print the reversed array
prints("Reversed Array:\n")
printarray(rev)
```

returns:

```
i = 1, s = "one"
i = 2, s = "two"
i = 3, s = "three"
i = 4, s = "five"
i = 5, s = "eight"
Reversed Array:
 "eight", "five", "three", "two", "one"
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
