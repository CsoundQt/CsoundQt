<CsoundSynthesizer>
<CsInstruments>

/*

Waveform widget example.

The widget draws the samples of a Csound f-table.

- Send the table number to its table channel ("waveTable")
  to select what to display. Send a negative value to redraw
  the current table.
- The cursor position (in samples) is read/written through
  the cursor channel ("waveCursor" in this example): set it with 
  chnset/outvalue, read it with chnget. Clicking in
  the widget moves the cursor and updates the channel.
- Clicking sets the cursor. Ctrl+drag pans the view. The mouse
  wheel zooms in/out around the mouse and Shift+wheel scrolls.
- The waveform is kept after the performance stops, so it can
  still be inspected and zoomed.
- There is a selection which can be set via Shift-drag. When the
  selection changes, the instrument set in "Selection Changed Instr" is 
  called with the new selection range, as `i <instr> p3 <tabnum> <selstart> <selend>`
  (see the instr SelectionChanged below)

*/

giWave = ftgen(0, 0, 0, 1, "../../SourceMaterials/ClassicalGuitar.wav", 0, 0, 0)

gk_playing init 0

selStart@global:k init 0
selEnd@global:k init 0

instr 1
  ; Setup the waveform widget
  chnset giWave, "waveTable"
  chnset ftlen(giWave) / 4, "waveCursor"
  chnset 0, "play"
  turnoff
endin

instr 2
  kkey, kdown = sensekey()
  if kkey == 32 && kdown == 1 then
    if active:k(10) > 0 then
      chnset k(0), "play"
      turnoff2 10, 4, 1
    else
      chnset k(1), "play"
      schedulek 10, 0, -1
    endif
  endif
endin


opcode playsample(tab:i, speed:k, loopstart:O, loopend:O, start:o):(a, a, k)
  ; Plays a mono/stereo table like flooper2 and reports the position.
  ; loopstart/loopend are in seconds; loopend 0 means the end of the table.
  ; start is the initial position in seconds. Loop crossfade is 50 ms.
  ichan = ftchnls(tab)
  idur = ftlen(tab) / ichan / ftsr(tab)
  kpos init limit(start, 0, idur)
  kls = limit(loopstart, 0, idur)
  kle = loopend > 0 ? loopend : idur
  if eventcycles() == 0 && kle < start then
    kle = idur
  endif
  if kle <= kls then
    kls = 0
    kle = idur
  endif

  kxf = min(0.05, (kle - kls) / 2)
  if ichan == 1 then
    a0 = flooper2(1, max(speed, 0), kls, kle, kxf, tab, start)
    a1 = a0
  else
    a0, a1 = flooper2(1, max(speed, 0), kls, kle, kxf, tab, start)
  endif

  kposition = kpos
  kpos += max(speed, 0) * ksmps / sr

  if eventcycles() == 0 then
    kcyclelo = kls + kxf
    kcyclehi = kle
  endif

  if kpos >= kcyclehi then
    kwrapped = kcyclelo + (kpos - kcyclehi) % (kcyclehi - kcyclelo)
    kcyclehi = kpos >= idur ? (loopend > 0 ? loopend : idur) : kle
    kpos = kwrapped
    kcyclelo = kls + kxf
  endif

  xout(a0, a1, kposition)
endop

instr 10
  itab = chnget("waveTable")
  ipos = chnget("waveCursor")
  klastcursor init ipos
  kspeed = chnget("speed")
  kamp   = ampdb(chnget:k("ampdb")); should be a channel
  tabsr:i = ftsr(itab)
  a0, a1, kplayhead = playsample(itab, kspeed, selStart, selEnd, ipos / tabsr)
  kcursor = chnget:k("waveCursor")
  if !isreleasing() && kcursor != klastcursor then
    schedulek 10, 0, -1
    turnoff
  endif
  if metro(30) == 1 && !isreleasing() then
    klastcursor = kplayhead * tabsr
    chnset klastcursor, "waveCursor"
  endif
  aenv = linsegr:a(0, 0.1, 1, 0.1, 0) * kamp
  out a0*aenv, a1*aenv
  outch 10, a0
endin

instr SelectionChanged
  itabnum, istart, iend passign 4  
  selStart init istart       ; Sets the global variables
  selEnd   init iend
  if active:i(10) > 0 then   ; Whenever the selection changes, playback is reset
    turnoff2i 10, 0, 1
    schedule 10, 0, -1
  endif
endin

schedule 1, 0.1, 1
schedule 2, 0.2, -1

</CsInstruments>
</CsoundSynthesizer>





<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>820</width>
 <height>511</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#262626</bgcolor>
 <foreground>#f0f0f0</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>16</x>
  <y>10</y>
  <width>400</width>
  <height>38</height>
  <uuid>{6f2b2b1e-0001-4a1a-9a10-000000000001}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Waveform Widget</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#dddddd</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBWaveform" version="2">
  <objectName>waveTable</objectName>
  <x>20</x>
  <y>56</y>
  <width>800</width>
  <height>240</height>
  <uuid>{6f2b2b1e-0002-4a1a-9a10-000000000002}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Click to set the cursor, Shift-Drag to set a loop</description>
  <value>101</value>
  <objectName2>waveCursor</objectName2>
  <cursor>842286</cursor>
  <color>#50c8ff</color>
  <bgcolor>#181818</bgcolor>
  <cursorcolor>#ff9600</cursorcolor>
  <selectioncolor>#46ffffff</selectioncolor>
  <selectionchangedinstr>SelectionChanged</selectionchangedinstr>
  <selectionchangeddur>-2.000000</selectionchangeddur>
  <showGrid>false</showGrid>
  <showAxes>true</showAxes>
  <autoRange>true</autoRange>
  <channels>0</channels>
  <range>1.000000</range>
  <zoom>1.000000</zoom>
  <offset>0</offset>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>24</x>
  <y>413</y>
  <width>793</width>
  <height>243</height>
  <uuid>{6f2b2b1e-0003-4a1a-9a10-000000000003}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>* **Wheel**: zoom
* **Shift+Wheel** / **horiz. scroll** / **Ctrl+drag**: pan
* **Click**: set cursor
* **Shift+drag**: selection
-------------------

The table to display is set with chnset/outvalue on the "waveTable" channel. 

The cursor is set/read on the "waveCursor" channel and by clicking.

For interleaved (e.g. stereo soundfile) tables set Channels to the number of channels (0 = auto); channels are stacked in separate lanes.

When the selection is modified (via **Shift-drag**), the instrument set in "Selection Changed Instr" is called with the table number, the selection start and the selection end as parameter `p4`, `p5` and `p6`</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>10</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#dddddd</color>
  <bgcolor mode="background">#474747</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>159</x>
  <y>376</y>
  <width>80</width>
  <height>25</height>
  <uuid>{3fe7d589-56e6-4e1d-b83b-71b1ec7731bc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>speed</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#a3a3a3</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>speed</objectName>
  <x>160</x>
  <y>305</y>
  <width>80</width>
  <height>80</height>
  <uuid>{0b2db20b-536c-4814-9953-153944b006ae}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.10000000</minimum>
  <maximum>5.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>1.02071000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#f57c00</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>2</border>
  <borderColor>#f7a34f</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>play</objectName>
  <x>34</x>
  <y>319</y>
  <width>100</width>
  <height>61</height>
  <uuid>{f8d0095d-f980-424a-aded-e5707096f251}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Press Spacebar to play/pause</description>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>play/stop
[spacebar]</text>
  <eventLine>i 10 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>14</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#214231</color>
  <pressedColor>#5c9375</pressedColor>
  <borderColor>#8bddb0</borderColor>
  <textColor>#ffffff</textColor>
  <pressedTextColor>#000000</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>ampdb</objectName>
  <x>259</x>
  <y>305</y>
  <width>80</width>
  <height>80</height>
  <uuid>{986a2553-0a73-476f-970a-8b93cf41aa89}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>0.50000000</exponent>
  <value>-11.92880280</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#f57c00</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>2</border>
  <borderColor>#f7a34f</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>259</x>
  <y>376</y>
  <width>80</width>
  <height>25</height>
  <uuid>{76073b6e-a45a-4a62-866a-c89a64b17096}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>vol</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#a3a3a3</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
