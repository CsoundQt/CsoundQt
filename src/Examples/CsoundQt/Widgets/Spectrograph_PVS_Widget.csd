<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>

FFTSIZE@global:i = 2048
WINSIZE@global:i = 2048     ; at least FFTSIZE, can be larger
HOP@global:i = 512          


mask@global:i = ftgen(0, 0, 2048, 7, 1, 2048, 1)

instr Main
  ksrc  = chnget("source")
  kproc = chnget("process")
  krender = chnget("render")
  kreal   = chnget("real")
  kthresh = chnget("thresh")
  kratio  = chnget("scale")
  kshift  = chnget("shift")
  kblur = chnget("blur")
  kvol  = chnget("volume")
  
  if changed(kreal) == 1 then
    chnset 0, "render"
    if kreal == 0 then
      outvaluek "render/menuitems", "points,gaussianhull"
      outvaluek "spec/userealfreqs", "true"
    else
      outvaluek "render/menuitems", "line,fill,step,stepfill"
      outvaluek "spec/userealfreqs", "false"
    endif
  endif

  if changed(krender) == 1 then
    mode:S = invalue("render/getitem")
    outvaluek "spec/rendermode", mode
  endif
  
  kpart = lag(ksrc == 0 ? 1 : 0, 0.05)
  know = lag(ksrc == 1 ? 1 : 0, 0.05)
  ksweep = lag(ksrc == 2 ? 1 : 0, 0.05)

  kmod1 = 0.75 + 0.35 * oscili:k(1, 0.27)
  kmod2 = 0.75 + 0.35 * oscili:k(1, 0.21)
  apart = oscili(0.18 * kmod1, chnget:k("f1")) * lag(chnget:k("partial1"), 0.4)
  apart += oscili(0.14 * kmod2, chnget:k("f2")) * lag(chnget:k("partial2"), 0.4)
  apart += oscili(0.11, chnget:k("f3")) * lag(chnget:k("partial3"), 0.4)
  apart += oscili(0.06 * kmod1, chnget:k("f4")) *lag(chnget:k("partial4"), 0.4)
  apart += oscili(0.012, chnget:k("f5")) * lag(chnget:k("partial5"), 0.4)

  anoise = pinkish(0.12) + oscili(0.10, 441.3) + oscili(0.05, 1320.7)

  kfreq1 = 330 + 260 * (0.5 + 0.5 * oscili:k(1, 0.13))
  kfreq2 = 660 + 520 * (0.5 + 0.5 * oscili:k(1, 0.09))
  asweep = oscili(0.16, kfreq1) + oscili(0.10, kfreq2) + oscili(0.012, 2637.3)

  asig = (kpart * apart + know * anoise + ksweep * asweep) * linsegr(0, 0.4, 1, 0.4, 0)
  
  fsig = pvsanal(asig, FFTSIZE, HOP, WINSIZE, 2)
  fstencil = pvstencil(fsig, 0, ampdb(kthresh), mask)
  fscale = pvscale(fsig, kratio)
  fshift = pvshift(fsig, kshift, 50)
  fblur = pvsblur(fsig, kblur, 1.0)
  fband = pvsbandp(fsig, chnget:k("bandlow"), chnget:k("bandlowfull"), 
                         chnget:k("bandhighfull"), chnget:k("bandhigh"))

  if kproc == 1 then
    pvsout(fstencil, "spec")
    aout = pvsynth(fstencil)
  elseif kproc == 2 then
    pvsout(fscale, "spec")
    aout = pvsynth(fscale)
  elseif kproc == 3 then
    pvsout(fshift, "spec")
    aout = pvsynth(fshift)
  elseif kproc == 4 then
    pvsout(fblur, "spec")
    aout = pvsynth(fblur)
  elseif kproc == 5 then
    pvsout(fband, "spec")
    aout = pvsynth(fband)
  else
    pvsout(fsig, "spec")
    aout = pvsynth(fsig)
  endif

  aout *= ampdb(kvol)
  out(aout, aout)
  kpeak = chnget:k("peak")
  chnset(kpeak, "peakdisplay")
endin

schedule(Main, 0, -1)
</CsInstruments>
</CsoundSynthesizer>

















<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>900</width>
 <height>706</height>
 <visible>true</visible>
 <uuid/>
 <startupPreset>0</startupPreset>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>4</y>
  <width>864</width>
  <height>168</height>
  <uuid>{e1000000-0000-4000-8000-000000000001}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Spectrograph: PVS Mode

This widget plots a Csound f-signal (PVS) directly. The instrument publishes a PVS
channel with `pvsout(fsig, "spec")`; the Spectrograph has Channel `spec`, Source `PVS`,
and reads the analysis frame directly - no second FFT runs in CsoundQt.

**Source** switches between `partials` (inharmonic tones + quiet partial/noise),
`noise` and `gliss`. **Process** compares `original`, `pvstencil` (threshold),
`pvscale` (ratio), `pvshift` (Hz), `pvsblur` (time) and `pvsbandp` (fixed band).
Only the relevant slider affects each process.

**Real freqs** toggles actual PVS frequencies (default) versus uniform FFT bin centers.
**Points** mode draws each bin as a point at its frequency and magnitude. **Gaussian Hull**
adds the sum of Gaussians centered on all points. **Point Radius**, **Point Opacity** and
**Gaussian Width** are widget properties. **Peak Hz** shows the Peak Channel while held.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>4</padding>
  <textformat>markdown</textformat>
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
  <x>20</x>
  <y>189</y>
  <width>60</width>
  <height>22</height>
  <uuid>{1d5e57d9-07fb-411c-a76a-a32750eb863b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Source</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>source</objectName>
  <x>86</x>
  <y>185</y>
  <width>148</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000003}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>partials</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>noise</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>gliss</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>2</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>246</x>
  <y>189</y>
  <width>62</width>
  <height>22</height>
  <uuid>{93fd8d3a-659c-41d8-b193-369659c8d71a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Process</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>process</objectName>
  <x>314</x>
  <y>185</y>
  <width>165</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000005}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>original</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pvstencil</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pvscale</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pvshift</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pvsblur</name>
    <value>4</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>pvsbandp</name>
    <value>5</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>4</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>492</x>
  <y>189</y>
  <width>54</width>
  <height>22</height>
  <uuid>{9f96c9cc-6145-452a-8c96-a4fff007ad0f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Render</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>render</objectName>
  <x>552</x>
  <y>185</y>
  <width>120</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000007}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>points</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>gaussianhull</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>1</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>684</x>
  <y>189</y>
  <width>74</width>
  <height>22</height>
  <uuid>{560c15a3-8379-4af7-9504-1a7599822b2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Real freqs</label>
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
 <bsbObject type="BSBDropdown" version="2">
  <objectName>real</objectName>
  <x>764</x>
  <y>185</y>
  <width>116</width>
  <height>30</height>
  <uuid>{e1000000-0000-4000-8000-000000000009}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>real</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>bins</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
  </bsbDropdownItemList>
  <selectedIndex>0</selectedIndex>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <flatStyle>true</flatStyle>
  <bgcolor>#eff0f1</bgcolor>
  <foreground>#34393a</foreground>
  <bordercolor>#adbdc2</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>230</y>
  <width>86</width>
  <height>22</height>
  <uuid>{983beb71-769c-4d1e-bdde-085c6352fa95}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Stencil dB</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>thresh</objectName>
  <x>112</x>
  <y>230</y>
  <width>308</width>
  <height>18</height>
  <uuid>{e1000000-0000-4000-8000-000000000011}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-49.87012987</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#a19fc8</foreground>
  <fillcolor>#cdcbff</fillcolor>
  <bordercolor>#a19fc8</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a19fc8</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>440</x>
  <y>230</y>
  <width>52</width>
  <height>22</height>
  <uuid>{0d5a2c61-85d4-415a-b51a-19cae717a28d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Scale</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>scale</objectName>
  <x>502</x>
  <y>230</y>
  <width>308</width>
  <height>18</height>
  <uuid>{e1000000-0000-4000-8000-000000000013}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.25000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>1.89366883</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#a19fc8</foreground>
  <fillcolor>#cdcbff</fillcolor>
  <bordercolor>#a19fc8</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a19fc8</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>274</y>
  <width>86</width>
  <height>22</height>
  <uuid>{a5eb6d14-cfe8-4ee2-88ad-b05b9f1df177}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Shift Hz</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>shift</objectName>
  <x>114</x>
  <y>275</y>
  <width>308</width>
  <height>18</height>
  <uuid>{e1000000-0000-4000-8000-000000000015}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-500.00000000</minimum>
  <maximum>500.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-81.16883117</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#a19fc8</foreground>
  <fillcolor>#cdcbff</fillcolor>
  <bordercolor>#a19fc8</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a19fc8</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>440</x>
  <y>275</y>
  <width>52</width>
  <height>22</height>
  <uuid>{c6af85a1-822b-42e1-9faa-b7b4e98de091}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Blur s</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>blur</objectName>
  <x>502</x>
  <y>275</y>
  <width>308</width>
  <height>18</height>
  <uuid>{e1000000-0000-4000-8000-000000000017}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.52597403</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#a19fc8</foreground>
  <fillcolor>#cdcbff</fillcolor>
  <bordercolor>#a19fc8</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a19fc8</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>20</x>
  <y>312</y>
  <width>86</width>
  <height>22</height>
  <uuid>{aefc6eea-ae65-47b6-800e-9ab3d031f4f7}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Volume dB</label>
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
 <bsbObject type="BSBHSlider" version="2">
  <objectName>volume</objectName>
  <x>112</x>
  <y>315</y>
  <width>308</width>
  <height>18</height>
  <uuid>{e1000000-0000-4000-8000-000000000019}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>false</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-40.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-14.54545455</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#a19fc8</foreground>
  <fillcolor>#cdcbff</fillcolor>
  <bordercolor>#a19fc8</bordercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>1</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>0</thumbRadius>
  <fillMode>fill</fillMode>
  <backgroundMode>jump</backgroundMode>
  <rulermode>compact</rulermode>
  <rulerscale>linear</rulerscale>
  <rulercolor>#a19fc8</rulercolor>
  <bodySize>true</bodySize>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>442</x>
  <y>318</y>
  <width>52</width>
  <height>22</height>
  <uuid>{b667ad2a-417c-455f-9285-5e22f32eec1f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Peak Hz</label>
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
 <bsbObject type="BSBDisplay" version="2">
  <objectName>peakdisplay</objectName>
  <x>497</x>
  <y>317</y>
  <width>160</width>
  <height>28</height>
  <uuid>{e1000000-0000-4000-8000-000000000021}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>-1.0</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Liberation Mono</font>
  <fontsize>13</fontsize>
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
  <y>355</y>
  <width>860</width>
  <height>352</height>
  <uuid>{e1000000-0000-4000-8000-000000000022}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>PVS spectrum of channel spec: source, process and real-frequency mode are controlled from the panel.</description>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>100</minfreq>
  <maxfreq>6000</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>gaussianhull</rendermode>
  <source>pvs</source>
  <userealfreqs>true</userealfreqs>
  <decimate>true</decimate>
  <pointsize>3</pointsize>
  <pointopacity>0.95</pointopacity>
  <gausswidth>25</gausswidth>
  <gausspower>false</gausspower>
  <peakchannel>peak</peakchannel>
  <bgcolor>#08121c</bgcolor>
  <foreground>#66d9ff</foreground>
  <gridcolor>#2e6c80</gridcolor>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial1</objectName>
  <x>19.7332</x>
  <y>709.2664</y>
  <width>30</width>
  <height>30</height>
  <uuid>{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>1</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#73691b</color>
  <pressedColor>#ffc533</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#2a2a2a</textColor>
  <pressedTextColor>#24260a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial2</objectName>
  <x>61</x>
  <y>709</y>
  <width>30</width>
  <height>30</height>
  <uuid>{44846eb2-bba7-437f-96b6-8971daa5dc0d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>2</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#73691b</color>
  <pressedColor>#ffc533</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#2a2a2a</textColor>
  <pressedTextColor>#24260a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial3</objectName>
  <x>102</x>
  <y>709</y>
  <width>30</width>
  <height>30</height>
  <uuid>{4e1b034c-30f0-48b1-b432-70b0db15b276}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>3</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#73691b</color>
  <pressedColor>#ffc533</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#2a2a2a</textColor>
  <pressedTextColor>#24260a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial4</objectName>
  <x>143</x>
  <y>709</y>
  <width>30</width>
  <height>30</height>
  <uuid>{e3a1889e-7c10-4bb4-a152-7e263caf6dad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>4</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#73691b</color>
  <pressedColor>#ffc533</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#2a2a2a</textColor>
  <pressedTextColor>#24260a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial5</objectName>
  <x>183.8004</x>
  <y>709.2664</y>
  <width>30</width>
  <height>30</height>
  <uuid>{a1a9e90f-a5c3-4373-9ade-b884f506347a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>5</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>16</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#73691b</color>
  <pressedColor>#ffc533</pressedColor>
  <borderColor>#525252</borderColor>
  <textColor>#2a2a2a</textColor>
  <pressedTextColor>#24260a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandlow</objectName>
  <x>460</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{6c18c037-8db4-4b84-bc9e-23c3cb1857cb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>620.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandlowfull</objectName>
  <x>526</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{89027ab7-cb8a-49d6-8e45-b2c915c751f6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1080.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandhighfull</objectName>
  <x>593</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{9cc38f47-eaff-4af0-b50c-d44d80d7b558}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1820.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandhigh</objectName>
  <x>660</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{e4320e52-66a2-4a3e-825a-629eec23641c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>3080.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>f1</objectName>
  <x>14.66</x>
  <y>741.97</y>
  <width>39</width>
  <height>27</height>
  <uuid>{e0dfdb64-bc91-40f9-bae4-710a67a22e70}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>440.00000000</value>
  <step>1.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>600.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>f2</objectName>
  <x>56.37</x>
  <y>741.69</y>
  <width>39</width>
  <height>27</height>
  <uuid>{6d9f8ec6-c258-44ba-a3b4-8034420aea76}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>660.00000000</value>
  <step>1.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>2000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>f3</objectName>
  <x>98.38</x>
  <y>741.69</y>
  <width>38.34</width>
  <height>27.06</height>
  <uuid>{dc27dd8a-5319-4c0d-b4ab-61b14efaeb7c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1110.00000000</value>
  <step>5.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>3000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>0</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>f4</objectName>
  <x>139.27</x>
  <y>741.69</y>
  <width>38.34</width>
  <height>27.06</height>
  <uuid>{03fd2eaa-88e8-43a0-9dad-b2621c2e67cc}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1760.00000000</value>
  <step>5.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>3000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>0</padding>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>f5</objectName>
  <x>180.42</x>
  <y>741.97</y>
  <width>38.34</width>
  <height>27.06</height>
  <uuid>{c4075784-38ec-4d52-bd90-7414a685d24e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>center</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>2640.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>50.00000000</minimum>
  <maximum>3000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>0</padding>
  <mouseControl act=""/>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="chord1" number="0" created="2026-12-22T07:32:28Z" recalled="2026-12-22T10:37:56Z" >
<value id="{e1000000-0000-4000-8000-000000000003}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000005}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000007}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000009}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000011}" mode="1" >-64.67532349</value>
<value id="{e1000000-0000-4000-8000-000000000013}" mode="1" >2.12500000</value>
<value id="{e1000000-0000-4000-8000-000000000015}" mode="1" >-116.88311768</value>
<value id="{e1000000-0000-4000-8000-000000000017}" mode="1" >0.97077924</value>
<value id="{e1000000-0000-4000-8000-000000000019}" mode="1" >-29.87013054</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="1" >-1.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="4" >-1.0</value>
<value id="{e1000000-0000-4000-8000-000000000022}" mode="1" >0.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="1" >1.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="4" >1</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="1" >1.00000000</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="4" >1</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="1" >1.00000000</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="4" >1</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="1" >1.00000000</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="4" >1</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="1" >1.00000000</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="4" >1</value>
<value id="{6c18c037-8db4-4b84-bc9e-23c3cb1857cb}" mode="1" >620.00000000</value>
<value id="{89027ab7-cb8a-49d6-8e45-b2c915c751f6}" mode="1" >1080.00000000</value>
<value id="{9cc38f47-eaff-4af0-b50c-d44d80d7b558}" mode="1" >1820.00000000</value>
<value id="{e4320e52-66a2-4a3e-825a-629eec23641c}" mode="1" >3080.00000000</value>
<value id="{e0dfdb64-bc91-40f9-bae4-710a67a22e70}" mode="1" >440.00000000</value>
<value id="{6d9f8ec6-c258-44ba-a3b4-8034420aea76}" mode="1" >660.00000000</value>
<value id="{dc27dd8a-5319-4c0d-b4ab-61b14efaeb7c}" mode="1" >1110.00000000</value>
<value id="{03fd2eaa-88e8-43a0-9dad-b2621c2e67cc}" mode="1" >1760.00000000</value>
<value id="{c4075784-38ec-4d52-bd90-7414a685d24e}" mode="1" >2640.00000000</value>
</preset>
<preset name="tristan" number="1" created="2026-12-22T07:39:07Z" recalled="2026-12-22T10:36:50Z" >
<value id="{e1000000-0000-4000-8000-000000000003}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000005}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000007}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000009}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000011}" mode="1" >-64.67532349</value>
<value id="{e1000000-0000-4000-8000-000000000013}" mode="1" >2.12500000</value>
<value id="{e1000000-0000-4000-8000-000000000015}" mode="1" >-116.88311768</value>
<value id="{e1000000-0000-4000-8000-000000000017}" mode="1" >0.97077924</value>
<value id="{e1000000-0000-4000-8000-000000000019}" mode="1" >-29.87013054</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="1" >-1.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="4" >-1.0</value>
<value id="{e1000000-0000-4000-8000-000000000022}" mode="1" >0.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="1" >1.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="4" >1</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="1" >1.00000000</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="4" >1</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="1" >1.00000000</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="4" >1</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="1" >1.00000000</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="4" >1</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="1" >1.00000000</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="4" >1</value>
<value id="{6c18c037-8db4-4b84-bc9e-23c3cb1857cb}" mode="1" >620.00000000</value>
<value id="{89027ab7-cb8a-49d6-8e45-b2c915c751f6}" mode="1" >1080.00000000</value>
<value id="{9cc38f47-eaff-4af0-b50c-d44d80d7b558}" mode="1" >1820.00000000</value>
<value id="{e4320e52-66a2-4a3e-825a-629eec23641c}" mode="1" >3080.00000000</value>
<value id="{e0dfdb64-bc91-40f9-bae4-710a67a22e70}" mode="1" >350.00000000</value>
<value id="{6d9f8ec6-c258-44ba-a3b4-8034420aea76}" mode="1" >496.00000000</value>
<value id="{dc27dd8a-5319-4c0d-b4ab-61b14efaeb7c}" mode="1" >625.00000000</value>
<value id="{03fd2eaa-88e8-43a0-9dad-b2621c2e67cc}" mode="1" >835.00000000</value>
<value id="{c4075784-38ec-4d52-bd90-7414a685d24e}" mode="1" >1110.00000000</value>
</preset>
<preset name="c-spec" number="2" created="2026-12-22T07:42:18Z" recalled="2026-12-22T10:36:47Z" >
<value id="{e1000000-0000-4000-8000-000000000003}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000005}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000007}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000009}" mode="1" >0.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000011}" mode="1" >-64.67532349</value>
<value id="{e1000000-0000-4000-8000-000000000013}" mode="1" >2.12500000</value>
<value id="{e1000000-0000-4000-8000-000000000015}" mode="1" >-116.88311768</value>
<value id="{e1000000-0000-4000-8000-000000000017}" mode="1" >0.97077924</value>
<value id="{e1000000-0000-4000-8000-000000000019}" mode="1" >-29.87013054</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="1" >-1.00000000</value>
<value id="{e1000000-0000-4000-8000-000000000021}" mode="4" >-1.0</value>
<value id="{e1000000-0000-4000-8000-000000000022}" mode="1" >0.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="1" >1.00000000</value>
<value id="{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}" mode="4" >1</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="1" >1.00000000</value>
<value id="{44846eb2-bba7-437f-96b6-8971daa5dc0d}" mode="4" >1</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="1" >1.00000000</value>
<value id="{4e1b034c-30f0-48b1-b432-70b0db15b276}" mode="4" >1</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="1" >1.00000000</value>
<value id="{e3a1889e-7c10-4bb4-a152-7e263caf6dad}" mode="4" >1</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="1" >1.00000000</value>
<value id="{a1a9e90f-a5c3-4373-9ade-b884f506347a}" mode="4" >1</value>
<value id="{6c18c037-8db4-4b84-bc9e-23c3cb1857cb}" mode="1" >620.00000000</value>
<value id="{89027ab7-cb8a-49d6-8e45-b2c915c751f6}" mode="1" >1080.00000000</value>
<value id="{9cc38f47-eaff-4af0-b50c-d44d80d7b558}" mode="1" >1820.00000000</value>
<value id="{e4320e52-66a2-4a3e-825a-629eec23641c}" mode="1" >3080.00000000</value>
<value id="{e0dfdb64-bc91-40f9-bae4-710a67a22e70}" mode="1" >526.00000000</value>
<value id="{6d9f8ec6-c258-44ba-a3b4-8034420aea76}" mode="1" >1052.00000000</value>
<value id="{dc27dd8a-5319-4c0d-b4ab-61b14efaeb7c}" mode="1" >1580.00000000</value>
<value id="{03fd2eaa-88e8-43a0-9dad-b2621c2e67cc}" mode="1" >2105.00000000</value>
<value id="{c4075784-38ec-4d52-bd90-7414a685d24e}" mode="1" >2370.00000000</value>
</preset>
</bsbPresets>
