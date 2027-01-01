<CsoundSynthesizer>
<CsInstruments>

0dbfs = 1

; Drives the two VU meters with chnset. The meters are output only: they just
; follow the dB value written to their channel.

instr 1
  ; vertical meter, range -90 .. 0 dB
  kph1 = phasor(0.20)
  kdbv = -90 + 90 * (0.5 + 0.5 * sin(2 * 3.14159265 * kph1))
  chnset kdbv, "vudb_vert"

  ; horizontal meter, range -90 .. +6 dB
  kph2 = phasor(0.55)
  kdbh = -90 + 100 * (0.5 + 0.5 * sin(2 * 3.14159265 * kph2))
  chnset kdbh, "vudb_horiz"

  asig  = diskin2("../../SourceMaterials/ClassicalGuitar.wav", 1, 0, 200)
  kgain = chnget("gain")
  asig *= a(lag(db(kgain), 0.1))
  kdb = vudb(asig, 0.0, 0.5)
  kdbcursor = lagud(kdb, 0, 20)
  
  if kdb > 0 then
    chnset k(1), "clip"
  endif

  if metro(30) == 1 then
    chnset kdb, "vudb2"
    chnset kdbcursor, "vudb2_cursor"
  endif
  outall(asig * a(lag(db(kgain), 0.1)))
endin

schedule 1, 0, -1

</CsInstruments>
</CsoundSynthesizer>



































<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>497</width>
 <height>595</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eaeaea</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>512</x>
  <y>198</y>
  <width>206</width>
  <height>413</height>
  <uuid>{75705f33-373b-413d-8336-5d0864a926d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>LED mode</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <bold>true</bold>
  <padding>8</padding>
  <locked>true</locked>
  <color>#4f4f4f</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#b9b9b9</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>11</x>
  <y>3</y>
  <width>705</width>
  <height>173</height>
  <uuid>{693b9425-a8c0-4502-a99e-50594ba159ec}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># VU Meter Widget
-------------------------

The VU Meter is **output only**: it follows the dB value written to its channel. **It always works in dB**. 

**Range**: the range is configurable (default -90 to 0 dB).  

**Orientation**: the bar can be vertical or horizontal, according to its width/height.

**Cursor**: it has a cursor which can also be set via a channel.  

**Ruler**: the ruler can be hidden or set to "full" to show more precise ticks

**Render mode**: a vu meter can select between two render modes, "continuous" and "LED". </label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>10</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#31363b</color>
  <bgcolor mode="background">#b9b9b9</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>25</x>
  <y>199</y>
  <width>20</width>
  <height>359</height>
  <uuid>{35353dda-5ced-4564-ae81-0319d4e322ea}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>full</rulermode>
  <rulercolor>#6d6d6d</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#808080</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_horiz</objectName>
  <x>76</x>
  <y>199</y>
  <width>339</width>
  <height>21</height>
  <uuid>{07e60557-2eb3-46df-a978-29b8ca8ec59a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>6.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#6d6d6d</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#808080</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>76</x>
  <y>252</y>
  <width>20</width>
  <height>88</height>
  <uuid>{2f7b0285-44f9-4a06-a176-82bbdb51de38}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>full</rulermode>
  <rulercolor>#6d6d6d</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#808080</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>116</x>
  <y>272</y>
  <width>174</width>
  <height>41</height>
  <uuid>{90725201-c304-4dfb-abe3-e52ace00da1e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The ruler is adapted to the size of the meter</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#31363b</color>
  <bgcolor mode="background">#d5ffce</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>76</x>
  <y>360</y>
  <width>333</width>
  <height>292</height>
  <uuid>{1ddec04f-aa8c-42b6-b1df-ec6425dfb86f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Inter</font>
  <fontsize>16</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#d4d4d4</color>
  <bgcolor mode="background">#4f4f4f</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>112</x>
  <y>391</y>
  <width>20</width>
  <height>188</height>
  <uuid>{d00bc45e-f84f-4acb-8bf3-fb835fcfd0f3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#d4d4d4</rulercolor>
  <exponent>0.30000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#d4d4d4</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>185</x>
  <y>391</y>
  <width>20</width>
  <height>188</height>
  <uuid>{079f7a97-516f-4131-b4b3-6fb3e25c87f4}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#d4d4d4</rulercolor>
  <exponent>0.55000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#d4d4d4</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>258</x>
  <y>391</y>
  <width>20</width>
  <height>188</height>
  <uuid>{4cee766b-b444-4b80-8232-fd5cd7844821}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>full</rulermode>
  <rulercolor>#d4d4d4</rulercolor>
  <exponent>0.80000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#d4d4d4</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>87</x>
  <y>605</y>
  <width>310</width>
  <height>34</height>
  <uuid>{0b2ce519-8c47-4196-a469-d1571ec12951}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Different skew exponentials, low to high</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <locked>false</locked>
  <color>#31363b</color>
  <bgcolor mode="background">#d5ffce</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb2</objectName>
  <x>459</x>
  <y>234</y>
  <width>20</width>
  <height>340</height>
  <uuid>{1a6e70d9-0028-41ec-9b37-032640ef5b50}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>12.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2>vudb2_cursor</objectName2>
  <rulermode>full</rulermode>
  <rulercolor>#6d6d6d</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#cfe5ff</cursorcolor>
  <cursorwidth>2</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#808080</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>gain</objectName>
  <x>434</x>
  <y>575</y>
  <width>70</width>
  <height>70</height>
  <uuid>{e80594ff-d3f5-46e2-ab30-56be434540a9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-24.00000000</minimum>
  <maximum>24.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.10000000</step>
  <value>-10.30000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#4a8fff</color>
  <textcolor>#2b3d54</textcolor>
  <backgroundColor>#565e74</backgroundColor>
  <usebackground>true</usebackground>
  <border>0.5</border>
  <padding>3</padding>
  <borderColor>#54617e</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>3digits</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>441</x>
  <y>627</y>
  <width>53</width>
  <height>33</height>
  <uuid>{2c3d06db-367c-41bf-88e6-f1f91f281471}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>gain
(dB)</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#4a2600</color>
  <bgcolor mode="nobackground">#31363b</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb_vert</objectName>
  <x>332</x>
  <y>391</y>
  <width>20</width>
  <height>188</height>
  <uuid>{91633819-bae2-45c0-bf7e-685af8a5dcb9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <mode>continuous</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>hide</rulermode>
  <rulercolor>#d4d4d4</rulercolor>
  <exponent>1.50000000</exponent>
  <cursorcolor>#000000</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#141414</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#d4d4d4</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBCheckBox" version="2">
  <objectName>clip</objectName>
  <x>459</x>
  <y>213</y>
  <width>20</width>
  <height>20</height>
  <uuid>{81967fce-4ae5-4e97-bf58-b60f958361dc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <selected>false</selected>
  <label/>
  <pressedValue>1</pressedValue>
  <flatStyle>true</flatStyle>
  <color>#141414</color>
  <borderColor>#141414</borderColor>
  <textColor>#ff5500</textColor>
  <borderWidth>0.5</borderWidth>
  <borderRadius>0</borderRadius>
  <padding>0</padding>
  <checkstyle>full</checkstyle>
  <circle>false</circle>
  <keyboardShortcut/>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb2</objectName>
  <x>526</x>
  <y>234</y>
  <width>16</width>
  <height>340</height>
  <uuid>{e338d423-928f-4169-a2ef-63f84d623cee}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>12.00000000</maximum>
  <mode>led</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb2</objectName>
  <x>553</x>
  <y>234</y>
  <width>24</width>
  <height>340</height>
  <uuid>{1a63b4d2-b63f-4234-8051-675225dc7f78}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>12.00000000</maximum>
  <mode>led</mode>
  <ledsize>10</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#434343</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#434343</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>595</x>
  <y>212</y>
  <width>106</width>
  <height>383</height>
  <uuid>{6c7f944f-4239-4156-909c-8743d59cc246}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label/>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#4f4f4f</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb2</objectName>
  <x>621</x>
  <y>234</y>
  <width>16</width>
  <height>340</height>
  <uuid>{8ea9e5db-2360-4933-95e6-aed948dcb934}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>12.00000000</maximum>
  <mode>led</mode>
  <ledsize>6</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#1f2326</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vudb2</objectName>
  <x>648</x>
  <y>234</y>
  <width>24</width>
  <height>340</height>
  <uuid>{7d73bd9f-0937-4930-9776-d1754fa78d54}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-90.00000000</minimum>
  <maximum>12.00000000</maximum>
  <mode>led</mode>
  <ledsize>10</ledsize>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#434343</bgcolor>
  <bgcolormode>false</bgcolormode>
  <bordercolor>#4f4f4f</bordercolor>
  <bodySize>true</bodySize>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Original" id="0" sortOrder="0" created="2026-12-02T07:15:43Z" >
<value id="{35353dda-5ced-4564-ae81-0319d4e322ea}" mode="1" >-90.00000000</value>
<value id="{07e60557-2eb3-46df-a978-29b8ca8ec59a}" mode="1" >-90.00000000</value>
<value id="{2f7b0285-44f9-4a06-a176-82bbdb51de38}" mode="1" >-90.00000000</value>
<value id="{d00bc45e-f84f-4acb-8bf3-fb835fcfd0f3}" mode="1" >-90.00000000</value>
<value id="{079f7a97-516f-4131-b4b3-6fb3e25c87f4}" mode="1" >-90.00000000</value>
<value id="{4cee766b-b444-4b80-8232-fd5cd7844821}" mode="1" >-90.00000000</value>
<value id="{586b75f6-bb76-460f-9286-534ff87278c1}" mode="1" >-90.00000000</value>
<value id="{1a6e70d9-0028-41ec-9b37-032640ef5b50}" mode="1" >-90.00000000</value>
<value id="{e80594ff-d3f5-46e2-ab30-56be434540a9}" mode="1" >-22.01759911</value>
</preset>
</bsbPresets>
