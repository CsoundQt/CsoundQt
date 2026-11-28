<CsoundSynthesizer>
<CsInstruments>

/*
Spectrogram Widget 

The Spectrogram is a scrolling time/frequency image. Its Channel is a one-way
audio channel from csound to CsoundQt: 

    chnset asig, "spec"

CsoundQt performs the FFT, colour mapping and drawing. No dispfft opcode is 
needed in the score.

The horizontal axis is time: new columns enter at the right and the whole
configured history fills the widget width. "Span" in the top right corner is
the visible time window. The vertical axis is frequency. Amplitude is mapped 
onto the chosen colormap with the min/max dB range.

ANALYSIS SETTINGS

  fftsize     512, 1024, 2048, 4096 or 8192 
  updatefreq  1 to 30 updates per second
  windowtype  hann, hanning or kaiser; beta controls the Kaiser window
  history     1 - 60 seconds
  minfreq / maxfreq  frequency window; minfreq 0 = DC, maxfreq 0 = Nyquist
                     (0/2000 here shows up to 2 kHz)
  minamp / maxamp    amplitude range in dB (-90/0 here)
  colormap   viridis, magma, inferno, plasma, grayscale or hot

INTERACTIONS

  Click        select the nearest local peak. It is highlighted and labelled
               with its frequency, note name and cent deviation.
  Drag         pan time and frequency; the image follows the pointer.
  Wheel        pan frequency.
  Shift+wheel  pan time.
  Ctrl+wheel   zoom the time axis around the pointer.
  Ctrl+Shift+wheel
               zoom the frequency axis around the pointer.
  Panels can invert the wheel direction in Settings -> Widgets.

CHANGING IT FROM CSOUND

  Any analysis property can be sent as a message without rewriting the csd:

    outvalue "spec/fftsize", 4096
    outvalue "spec/updatefreq", 30
    outvalue "spec/history", 20
    outvalue "spec/windowtype", "kaiser"
    outvalue "spec/beta", 8.6
    outvalue "spec/minfreq", 200
    outvalue "spec/maxfreq", 6000
    outvalue "spec/minamp", -80
    outvalue "spec/maxamp", -10
    outvalue "spec/colormap", "magma"

*/

instr 1
  ; Slow, gentle chord. Each partial has its own tremolo rate, so the
  ; horizontal bands in the spectrogram pulse at different speeds.
  kdrift = chnget:k("drift")
  kglow = chnget:k("glow")
  ka1 = 0.5 + 0.5 * oscili:k(1, 0.13)
  ka2 = 0.5 + 0.5 * oscili:k(1, 0.09)
  ka3 = 0.5 + 0.5 * oscili:k(1, 0.05)
  ka4 = 0.5 + 0.5 * oscili:k(1, 0.03)
  kglide = oscili:k(1, 0.07)

  kf0 = lag(lag(chnget:k("freq"), 2), 2)
  asig = oscili(0.20 * ka1, kf0)
  asig += oscili(0.13 * ka2, kf0*2)
  asig += oscili(0.08 * ka3, kf0*3)
  asig += oscili(0.05 * ka4, kf0*4 + kdrift * kglide)
  asig += oscili(kglow * 0.06, kf0*8 * (oscili:k(0.05, 0.07)+1))

  kmap = chnget:k("colormap")
  if changed(kmap) == 1 then
    Smap = invalue("colormap/getitem")
    outvalue "spec/colormap", Smap
  endif
  
  if changed(chnget:k("fftsize")) == 1 then
    Sfft = invalue("fftsize/getitem")
    outvalue "spec/fftsize", strtolk(Sfft)
  endif

  chnset asig, "spec"
  out(asig, asig)
endin

</CsInstruments>
<CsScore>
i 1 0 3600
</CsScore>
</CsoundSynthesizer>
















</CsoundSynthesizer>



<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>900</width>
 <height>740</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#efefef</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>10</y>
  <width>860</width>
  <height>40</height>
  <uuid>{e1000000-0000-4000-8000-000000000001}</uuid>
  <widgetName>title</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>## Spectrogram</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <padding>2</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#232627</color>
  <bgcolor mode="nobackground">#efefef</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>58</y>
  <width>857</width>
  <height>160</height>
  <uuid>{e1000000-0000-4000-8000-000000000002}</uuid>
  <widgetName>description</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The widget reads the audio channel **spec** (`chnset asig, "spec"`); CsoundQt does the FFT and the drawing. New data enter at the right and the whole **history** fills the width. **Span** shows the visible time window.

**Analysis:** FFT 512-8192, 1-30 updates/s, Hann/Hanning/Kaiser window with beta, frequency range, dB range and one of six colormaps. Open the widget properties to customize

**Click** a peak to see its frequency, note name and cents. **Drag** pans time and frequency. **Wheel** pans frequency, **Shift+wheel** pans time, **Ctrl+wheel** zooms time and **Ctrl+Shift+wheel** zooms frequency.

Every setting can be changed while playing, e.g. `outvalue "spec/fftsize", 4096` or `outvalue "spec/colormap", "magma"`. The Colormap menu does the latter. The sliders move a partial and raise a harmonic so there is something to watch. Turn on *Channel Name Overlay* in edit mode for a channel label.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>4</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#414141</color>
  <bgcolor mode="nobackground">#efefef</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>colormap</objectName>
  <x>18</x>
  <y>245</y>
  <width>100</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000003}</uuid>
  <widgetName>colormap</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Colormap used to paint amplitude.</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>viridis</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>magma</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>inferno</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>plasma</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>grayscale</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>hot</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>drift</objectName>
  <x>179</x>
  <y>655</y>
  <width>300</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000004}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Depth of the glide of the fourth partial.</description>
  <minimum>0.00000000</minimum>
  <maximum>180.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>82.80000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#8d99ab</foreground>
  <fillcolor>#9abbcb</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>glow</objectName>
  <x>509</x>
  <y>655</y>
  <width>300</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000005}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Level of the 880 Hz partial.</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.40333333</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#c6afb6</foreground>
  <fillcolor>#e8cdd5</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>hide</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBSpectrogram" version="2">
  <objectName>spec</objectName>
  <x>18</x>
  <y>290</y>
  <width>860</width>
  <height>330</height>
  <uuid>{e1000000-0000-4000-8000-000000000006}</uuid>
  <widgetName>spectrogram</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Scrolling time/frequency image of the spectrum channel.</description>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <history>10</history>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>4000</maxfreq>
  <colormap>plasma</colormap>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>286</x>
  <y>632</y>
  <width>80</width>
  <height>25</height>
  <uuid>{896a8dcf-2280-45f7-898a-a5c10120695a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Partial Drift</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>627</x>
  <y>631</y>
  <width>80</width>
  <height>25</height>
  <uuid>{3ba2a385-c4a1-497a-b7a3-a358d34ef5c2}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Brightness</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>drift</objectName>
  <x>306</x>
  <y>660</y>
  <width>43</width>
  <height>22</height>
  <uuid>{9f692277-6154-46e6-a1ca-d5522a35f659}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>82.8</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>1</precision>
  <format/>
  <bold>true</bold>
  <padding>4</padding>
  <color>#303536</color>
  <bgcolor mode="nobackground">#32003048</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>glow</objectName>
  <x>648</x>
  <y>659</y>
  <width>43</width>
  <height>22</height>
  <uuid>{d4eec9cb-44b4-48de-9253-ef34ff9a7b6d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>0.40</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <precision>2</precision>
  <format/>
  <bold>true</bold>
  <padding>4</padding>
  <color>#303536</color>
  <bgcolor mode="nobackground">#32003048</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>freq</objectName>
  <x>32</x>
  <y>636</y>
  <width>60</width>
  <height>60</height>
  <uuid>{3357e819-19a3-4afa-85f3-39e8f038c183}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>80.00000000</minimum>
  <maximum>800.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>317.80166480</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57c00</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#4a2600</backgroundColor>
  <usebackground>false</usebackground>
  <border>1</border>
  <borderColor>#cb8700</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>23</x>
  <y>687</y>
  <width>80</width>
  <height>25</height>
  <uuid>{fd38c88c-f13b-4276-a487-224f5efcfb17}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDropdown" version="2">
  <objectName>fftsize</objectName>
  <x>123</x>
  <y>245</y>
  <width>100</width>
  <height>30</height>
  <uuid>{d656e1ae-002e-44e7-82e8-3ab5bf6574a5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>FFT Size used for anylisis, can also be set on the widget properties</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>1024</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>2048</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>4096</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>8192</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <randomizable group="0">false</randomizable>
 </bsbObject>
</bsbPanel>
