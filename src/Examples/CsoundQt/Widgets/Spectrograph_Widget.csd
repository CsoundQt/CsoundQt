<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>

/*
Spectrograph Widget

The Spectrograph shows the current magnitude spectrum of a named audio
channel. Its Channel is a one-way audio channel from Csound to CsoundQt:

    chnset asig, "spec"

ANALYSIS SETTINGS

  fftsize    512, 1024, 2048, 4096 or 8192 (4096 here); larger values give
              finer frequency resolution but slower updates
  updatefreq 1 to 30 updates per second (20 here)
  windowtype hann, hanning or kaiser; beta (0-20) applies to kaiser only
  minfreq    lowest frequency
  maxfreq    highest frequency; 0 means Nyquist (4000 Hz here)
  minamp     dB mapped to the bottom of the plot, and the peak-detection
             threshold (-90 here)
  maxamp     dB mapped to the top of the plot (0 here)

RENDER MODES

  line     plain polyline
  fill     translucent bars under the curve (the default)
  step     staircase polyline
  stepfill staircase outline with the area filled
  
  The Render Mode menu below switches between all four while playing.

COLOURS

  bgcolor, foreground and gridcolor are independent. The Colours menu
  switches between three palettes with messages such as

    outvalue "spec/bgcolor", "#101010"
    outvalue "spec/foreground", "#aaff7f"
    outvalue "spec/gridcolor", "#00a34c"

INTERACTIONS

  Press and hold  after a short delay a dashed line marks the nearest peak
                  and labels it with frequency, note name and cents
  Drag            pans frequency and amplitude instead of selecting a peak
  Double-click    reset both axes to the configured ranges
  Wheel           pan amplitude (direction from Settings -> Widgets)
  Shift+wheel     pan frequency
  Ctrl+wheel      zoom frequency around the pointer
  Ctrl+Shift+wheel
                  zoom amplitude around the pointer
  With the widget focused: +/- zoom frequency, Ctrl+/- zoom amplitude,
                  arrow keys pan when that axis is zoomed

PEAK CHANNEL

  The Peak Channel is a k-rate control channel written by CsoundQt back into
  Csound. While the mouse is held on the spectrum it carries the peak
  frequency in Hz (0 when there is no peak); when released it is -1. The
  display below reads it with chnget:k("peak").

CHANGING IT FROM CSOUND

    outvalue "spec/fftsize", 8192
    outvalue "spec/updatefreq", 30
    outvalue "spec/windowtype", "kaiser"
    outvalue "spec/beta", 8.6
    outvalue "spec/minfreq", 200
    outvalue "spec/maxfreq", 4000
    outvalue "spec/minamp", -80
    outvalue "spec/maxamp", -10
    outvalue "spec/rendermode", "step"
    outvalue "spec/bgcolor", "#000080"
    outvalue "spec/foreground", "yellow"
    outvalue "spec/gridcolor", "#ffffff"
    outvalue "spec/peakchannel", "peak"
*/

instr 1
  ; A quiet chord. Each partial pulses at a different rate, so the
  ; peaks rise and fall 
  ka1 = 0.5 + 0.5 * oscili:k(1, 0.17)
  ka2 = 0.5 + 0.5 * oscili:k(1, 0.11)
  ka3 = 0.5 + 0.5 * oscili:k(1, 0.07)
  kshimmer = chnget:k("shimmer")
  
  kf0 = lag(chnget:k("freq"), 2)

  asig = oscili(0.16 * ka1, kf0)
  asig += oscili(0.12 * ka2, kf0 * 1.38)
  asig += oscili(0.10 * ka3, kf0 * 1.65)
  asig += oscili(0.08 * ka1, kf0 * 2)
  asig += oscili(0.05 * ka2, kf0 * 2.77)
  asig += oscili(0.04 * ka3, kf0 * 3.3)
  asig += oscili(0.03 * kshimmer, kf0 * 8)
  
  asig *= 2
  
  asig *= linsegr(0, 1, 1, 1, 0) * interp(lag(ampdb(chnget:k("vol")), 1))

  if changed(chnget:k("mode")) == 1 then
    Smode = invalue("mode/getitem")
    outvalue "spec/rendermode", Smode
  endif

  kpalette = chnget:k("colors")
  kprevcolors init -1
  if kpalette != kprevcolors then
    kprevcolors = kpalette
    if kpalette == 0 then
      outvalue "spec/bgcolor", "#101010"
      outvalue "spec/foreground", "#aaff7f"
      outvalue "spec/gridcolor", "#00a34c"
    elseif kpalette == 1 then
      outvalue "spec/bgcolor", "#181008"
      outvalue "spec/foreground", "#ffb84d"
      outvalue "spec/gridcolor", "#805c2e"
    else
      outvalue "spec/bgcolor", "#08121c"
      outvalue "spec/foreground", "#66d9ff"
      outvalue "spec/gridcolor", "#2e6c80"
    endif
  endif

  chnset asig, "spec"

  ; The Peak Channel is written by the widget back into Csound.
  kpeak = chnget:k("peak")
  chnset kpeak, "peakdisplay"
  out(asig, asig)
endin

schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
















</CsoundSynthesizer>
<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>900</width>
 <height>780</height>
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
  <uuid>{f1000000-0000-4000-8000-000000000001}</uuid>
  <widgetName>title</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>## Spectrograph</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>16</fontsize>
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
  <y>52</y>
  <width>858</width>
  <height>185</height>
  <uuid>{f1000000-0000-4000-8000-000000000002}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>The widget reads the audio channel **spec** (`chnset asig, "spec"`) and draws the current magnitude spectrum; the FFT runs in CsoundQt.

**Analysis:** FFT 512-8192 (4096 here), 1-30 updates/s, Hann/Hanning/Kaiser with beta, frequency window, dB range. Four render modes: **line, fill, step, stepfill**. Background, Foreground and Grid colour are independent - the Colours menu changes all three through `outvalue "spec/bgcolor", "#101010"` and friends.

**Interactions:** drag pans both axes, double-click resets the view. Wheel pans amplitude, **Shift+wheel** pans frequency, **Ctrl+wheel** zooms frequency and **Ctrl+Shift+wheel** zooms amplitude. With the widget focused, `+`/`-` zoom frequency, `Ctrl++` / `Ctrl+-` zoom amplitude, and arrow keys pan a zoomed axis.

**Peak:** press and hold on a peak - after a short delay a dashed line and a `frequency (note + cents)` label appear; dragging pans instead. The **Peak Channel** receives the frequency in Hz while held (0 if none) and -1 on release. The display below shows it.

Any setting can be changed while playing, e.g. `outvalue "spec/rendermode", "step"`, `"spec/fftsize", 8192`, `"spec/peakchannel", "peak"`. Enable *Channel Name Overlay* in edit mode for a channel label.</label>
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
  <objectName>mode</objectName>
  <x>20</x>
  <y>338</y>
  <width>170</width>
  <height>30</height>
  <uuid>{f1000000-0000-4000-8000-000000000003}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Render mode of the spectrum.</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>line</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>fill</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>step</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>step filled</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>colors</objectName>
  <x>207</x>
  <y>338</y>
  <width>170</width>
  <height>30</height>
  <uuid>{f1000000-0000-4000-8000-000000000004}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Background, foreground and grid colours.</description>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>green</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>amber</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>blue</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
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
  <objectName>shimmer</objectName>
  <x>390</x>
  <y>252</y>
  <width>290</width>
  <height>30</height>
  <uuid>{f1000000-0000-4000-8000-000000000005}</uuid>
  <widgetName>shimmer</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Level of the 880 Hz partial.</description>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>0.40689655</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#aebcd2</foreground>
  <fillcolor>#dfdfdf</fillcolor>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>peakdisplay</objectName>
  <x>720</x>
  <y>338</y>
  <width>155</width>
  <height>30</height>
  <uuid>{f1000000-0000-4000-8000-000000000006}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Peak frequency from the widget's Peak Channel (-1 when idle).</description>
  <label>-1.0</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Mono</font>
  <fontsize>14</fontsize>
  <precision>1</precision>
  <format/>
  <padding>2</padding>
  <color>#202020</color>
  <bgcolor mode="background">#ddf0e2</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>3</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec</objectName>
  <x>20</x>
  <y>373</y>
  <width>860</width>
  <height>360</height>
  <uuid>{f1000000-0000-4000-8000-000000000007}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Current magnitude spectrum of the spectrum channel.</description>
  <fftsize>4096</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>100</minfreq>
  <maxfreq>4000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel>peak</peakchannel>
  <bgcolor>#101010</bgcolor>
  <foreground>#aaff7f</foreground>
  <gridcolor>#00a34c</gridcolor>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>freq</objectName>
  <x>85</x>
  <y>252</y>
  <width>290</width>
  <height>30</height>
  <uuid>{a42e853d-5bce-412a-b89c-3add6b5aeadc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Level of the 880 Hz partial.</description>
  <minimum>80.00000000</minimum>
  <maximum>800.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>226.48275862</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#aebcd2</foreground>
  <fillcolor>#dfdfdf</fillcolor>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>freq</objectName>
  <x>203</x>
  <y>255</y>
  <width>60</width>
  <height>25</height>
  <uuid>{314c395b-d475-46c1-b7b0-9fd900a802be}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>226</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>0</precision>
  <format/>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="nobackground">#28ffaa7f</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>256</y>
  <width>65</width>
  <height>23</height>
  <uuid>{3dff06ab-3df3-4f38-8eda-58edf634102c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Frequency</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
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
  <x>497</x>
  <y>256</y>
  <width>65</width>
  <height>23</height>
  <uuid>{d9d520db-4eb6-4529-9246-9bfa630d3aff}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Schimmer</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#434343</color>
  <bgcolor mode="nobackground">#32484800</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>vol</objectName>
  <x>81</x>
  <y>292</y>
  <width>298</width>
  <height>36</height>
  <uuid>{f7c12ea0-c076-41a7-80c5-ba9e244001d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>0.40000000</exponent>
  <value>-7.24711142</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#aebcd2</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <borderWidth>1</borderWidth>
  <borderRadius>0</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>db</rulerscale>
  <rulercolor>#aebcd2</rulercolor>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>291</y>
  <width>65</width>
  <height>23</height>
  <uuid>{2e646347-6434-46a9-a6f3-13d1da5e7c19}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Volume</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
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
</bsbPanel>
