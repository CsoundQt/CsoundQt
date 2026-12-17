<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>

FFTSIZE@global:i = 2048
HOP@global:i = 512
mask@global:i = ftgen(0, 0, 2048, 7, 1, 2048, 1)

instr Main
  ksrc = chnget("source")
  kproc = chnget("process")
  krender = chnget("render")
  kreal = chnget("real")
  kthresh = chnget("thresh")
  kratio = chnget("scale")
  kshift = chnget("shift")
  kblur = chnget("blur")
  kvol = chnget("volume")

  if changed(krender) == 1 then
    if krender == 0 then
      outvaluek "spec/rendermode", "gaussianhull"
    elseif krender == 1 then
      outvaluek "spec/rendermode", "points"
    elseif krender == 2 then
      outvaluek "spec/rendermode", "fill"
    elseif krender == 3 then
      outvaluek "spec/rendermode", "line"
    else
      outvaluek "spec/rendermode", "step"
    endif
  endif
  if changed(kreal) == 1 then
    if kreal == 0 then
      outvaluek "spec/userealfreqs", "true"
    else
      outvaluek "spec/userealfreqs", "false"
    endif
  endif

  kpart = lag(ksrc == 0 ? 1 : 0, 0.05)
  know = lag(ksrc == 1 ? 1 : 0, 0.05)
  ksweep = lag(ksrc == 2 ? 1 : 0, 0.05)

  kmod1 = 0.75 + 0.25 * oscili:k(1, 0.17)
  kmod2 = 0.75 + 0.25 * oscili:k(1, 0.11)
  apart = oscili(0.18 * kmod1, 440.4) * chnget:k("partial1")
  apart += oscili(0.14 * kmod2, 663.8) * chnget:k("partial2")
  apart += oscili(0.11, 1108.6) * chnget:k("partial3")
  apart += oscili(0.06 * kmod1, 1760.5) * chnget:k("partial4")
  apart += oscili(0.012, 2637.3) * chnget:k("partial5")

  anoise = pinkish(0.12) + oscili(0.10, 441.3) + oscili(0.05, 1320.7)

  kfreq1 = 330 + 260 * (0.5 + 0.5 * oscili:k(1, 0.13))
  kfreq2 = 660 + 520 * (0.5 + 0.5 * oscili:k(1, 0.09))
  asweep = oscili(0.16, kfreq1) + oscili(0.10, kfreq2) + oscili(0.012, 2637.3)

  asig = (kpart * apart + know * anoise + ksweep * asweep) * linsegr(0, 0.4, 1, 0.4, 0)

  fsig = pvsanal(asig, FFTSIZE, HOP, FFTSIZE, 2)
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
  <x>246</x>
  <y>189</y>
  <width>62</width>
  <height>22</height>
  <uuid>{93fd8d3a-659c-41d8-b193-369659c8d71a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>492</x>
  <y>189</y>
  <width>54</width>
  <height>22</height>
  <uuid>{9f96c9cc-6145-452a-8c96-a4fff007ad0f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <bsbDropdownItemList>
   <bsbDropdownItem>
    <name>Gaussian Hull</name>
    <value>0</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Points</name>
    <value>1</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Fill</name>
    <value>2</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Line</name>
    <value>3</value>
    <stringvalue/>
   </bsbDropdownItem>
   <bsbDropdownItem>
    <name>Step</name>
    <value>4</value>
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
  <x>684</x>
  <y>189</y>
  <width>74</width>
  <height>22</height>
  <uuid>{560c15a3-8379-4af7-9504-1a7599822b2c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-80.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-70.64935065</value>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.25000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>2.12500000</value>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-500.00000000</minimum>
  <maximum>500.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-19.48051948</value>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.97077922</value>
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
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-40.00000000</minimum>
  <maximum>0.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-15.71428571</value>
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
  <pointsize>3</pointsize>
  <pointopacity>0.95</pointopacity>
  <gausswidth>15</gausswidth>
  <peakchannel>peak</peakchannel>
  <bgcolor>#08121c</bgcolor>
  <foreground>#66d9ff</foreground>
  <gridcolor>#2e6c80</gridcolor>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>partial1</objectName>
  <x>20</x>
  <y>708</y>
  <width>30</width>
  <height>30</height>
  <uuid>{88cbaff6-7f9e-4e15-ab35-fb0e1d57f7df}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>54</x>
  <y>708</y>
  <width>30</width>
  <height>30</height>
  <uuid>{44846eb2-bba7-437f-96b6-8971daa5dc0d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>88</x>
  <y>708</y>
  <width>30</width>
  <height>30</height>
  <uuid>{4e1b034c-30f0-48b1-b432-70b0db15b276}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>122</x>
  <y>708</y>
  <width>30</width>
  <height>30</height>
  <uuid>{e3a1889e-7c10-4bb4-a152-7e263caf6dad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>157</x>
  <y>708</y>
  <width>30</width>
  <height>30</height>
  <uuid>{a1a9e90f-a5c3-4373-9ade-b884f506347a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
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
  <x>204</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{6c18c037-8db4-4b84-bc9e-23c3cb1857cb}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>190.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandlowfull</objectName>
  <x>270</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{89027ab7-cb8a-49d6-8e45-b2c915c751f6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1010.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandhighfull</objectName>
  <x>337</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{9cc38f47-eaff-4af0-b50c-d44d80d7b558}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>1680.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
 <bsbObject type="BSBScrollNumber" version="2">
  <objectName>bandhigh</objectName>
  <x>404</x>
  <y>712</y>
  <width>60</width>
  <height>25</height>
  <uuid>{e4320e52-66a2-4a3e-825a-629eec23641c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <value>2930.00000000</value>
  <step>10.00000000</step>
  <resolution>1.00000000</resolution>
  <minimum>10.00000000</minimum>
  <maximum>6000.00000000</maximum>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>7</borderradius>
  <borderwidth>2</borderwidth>
  <padding>4</padding>
  <showTriangle>true</showTriangle>
  <prefixBaseline>0</prefixBaseline>
  <prefixVSize>80</prefixVSize>
  <prefixHSize>68</prefixHSize>
  <mouseControl act=""/>
 </bsbObject>
</bsbPanel>
