<CsoundSynthesizer>
<CsOptions>
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>

/*
Noise Reduction with PVS
========================

This example loads a soundfile into a Csound function table, shows it in a
waveform widget, and uses a selection of the waveform as a noise profile.

Workflow:
1. Browse for a soundfile (the first channel is loaded into the table).
2. Start the performance and click "Play / Stop" to loop the file.
3. Shift+drag over a noise-only part of the waveform. The selection is sent
   to instr SelectionChanged, which captures its average PVS magnitude
   spectrum into giNoise (one value per FFT bin).
4. Turn the Reduction knob. During playback every PVS frame is copied into
   arrays with pvs2array, attenuated bin by bin with spectral subtraction,
   converted back to a PVS signal with pvsfromarray, and resynthesized with
   pvsynth. The knob sets the subtraction amount: 0 is the original signal.

The table is loaded with GEN01 -1 so it is not post-normalized and retains the
original soundfile level. Only the first channel is used so that the loaded
table is mono, as expected by pvstanal.
*/

sr     = 44100
ksmps  = 64
nchnls = 2
0dbfs  = 1

gifft  = 1024
gihop  = 256
giBins = gifft / 2 + 1

; Averaged noise profile, one value per FFT bin
ginoise@global:k[] init giBins

gkprofile init 0                     ; 1 when a noise profile is available


; Watch the file browser and reload when the selected file changes.
instr Main
  sndfile:S = chnget:S("_Browse")

  if eventcycles() > 1 && changed(sndfile) == 1 then
    turnoff2(instrnum("Play"), 0, 1)
    turnoff2(instrnum("CaptureProfile"), 0, 0)
    chnset k(0), "play"
    schedulek LoadFile, 0, 0.001
  endif
endin


; Load the selected soundfile into a mono GEN01 table and point the waveform
; widget at it. GEN01 -1 skips normalization, so playback has the file level.
instr LoadFile
  sndfile:S = chnget:S("_Browse")
  if strlen(sndfile) == 0 then
    sndfile = "ClassGuitMono.flac"
  endif
  itab:i = ftgen(0, 0, 0, -1, sndfile, 0, 0, 1)
  gkprofile = 0
  chnset(itab, "wave")
  chnset(0, "waveCursor")
  outvalue "wave/selection", ""
  outvalue "status", "Loaded file. Start playback, then Shift-drag over a noise-only region."
  turnoff
endin


; The waveform widget calls this instrument when a selection is committed.
; p4 is the table, p5 and p6 are the selection start and end in seconds.
instr SelectionChanged
  itab   = p4
  istart = p5
  iend   = p6

  turnoff2i(instrnum("CaptureProfile"), 0, 0)
  if itab > 0 && iend > istart then
    schedule CaptureProfile, 0, -1, itab, istart, iend
  else
    gkprofile = 0
    outvalue "status", "Selection cleared. Noise reduction disabled."
  endif
  turnoff
endin


; Analyze the selected region of the table and average the PVS power of all
; its frames. Smooth the profile across frequency to avoid isolated noisy bins.
instr CaptureProfile
  itab   = p4
  istart = p5
  iend   = p6
  idur   = max(p3, 0.001)
  ikr    = sr / max(ksmps, 1)

  kcap[] init gifft + 2   ; interleaved PVS amplitudes and frequencies
  kacc[] init giBins      ; power accumulator
  ksm[] init giBins       ; smoothed profile copy

  gkprofile = 0
  fsrc pvstanal 1, 1, 1, itab, 0, 0, istart, gifft, gihop
  kframes init 0
  kprev init -1
  kcnt init 0

  if kcnt == 0 then
    outvaluek "status", sprintfk("Capturing noise profile from %.2f s to %.2f s...", istart, iend)
  endif

  kframe pvs2array kcap, fsrc
  if kframe != kprev then
    ki = 0
    while ki < giBins do
      kamp = kcap[2 * ki]
      kacc[ki] += kamp * kamp
      ki += 1
    od
    kprev = kframe
    kframes += 1
  endif

  kcnt += 1
  println "kcont: %d, idur*ikr: %d, giBins: %d", kcnt, idur * ikr, giBins
  
  if kcnt >= idur * ikr then
    println "smoothing, kframes: %d", kframes
    if kframes > 0 then
      kc = kframes
      ki = 0
      while ki < giBins do
        ginoise[ki] = kacc[ki] / kc
        ksm[ki] = ginoise[ki]
        ki += 1
      od
      ; five-bin frequency smoothing of the noise power profile
      ki = 0
      while ki < giBins do
        println "smoothing ki: %d", ki
        k0 = max(ki - 2, 0)
        k1 = max(ki - 1, 0)
        k2 = min(ki + 1, giBins - 1)
        k3 = min(ki + 2, giBins - 1)
        ginoise[ki] = (ksm[k0] + 4 * ksm[k1] + 6 * ksm[ki] + 4 * ksm[k2] + ksm[k3]) / 16
        ki += 1
      od
      gkprofile = 1
      println "finished"    
      chnsetks sprintfk("Noise profile ready: %.2f s (%d frames). Play and turn Reduction.", idur, int(kc)), "status"
    else

      chnsetks "Selection is too short to capture a noise profile.", "status"
    endif
    turnoff
  endif
endin


; Loop the table through PVS. If a noise profile is ready, apply a
; decision-directed Wiener gain per bin, smoothed across frequency to avoid
; musical noise. The Reduction knob (0..100) blends between bypass and full
; filtering; the decision-directed state always tracks the unfiltered gain.
instr Play
  itab:i = chnget("wave")
  if itab <= 0 then
    turnoff
  endif

  itabsr = ftsr(itab)
  idur   = ftlen(itab) / max(itabsr, 1)

  fsrc pvstanal 1, 1, 1, itab, 0, 1, 0, gifft, gihop

  kamount = chnget:k("reduction") / 100
  kamount = min(max(kamount, 0), 1)

  karr[] init gifft + 2   ; interleaved amplitudes and frequencies
  kg[] init giBins        ; raw Wiener gains
  kgsm[] init giBins      ; gains smoothed across neighbouring bins
  kprevY[] init giBins    ; previous output power per bin (DD estimator)
  kframe pvs2array karr, fsrc
  if changed(kframe) == 1 then
    if gkprofile == 1 then
      ; Decision-directed Wiener gain estimate.
      ki = 0
      while ki < giBins do
        kx    = karr[2 * ki]
        kn    = max(ginoise[ki], 1e-12)
        kgamma = (kx * kx) / kn
        kxi   = 0.98 * (kprevY[ki] / kn) + 0.02 * max(kgamma - 1, 0)
        kg[ki] = kxi / (1 + kxi)
        ki += 1
      od

      ; Smooth the gain over three neighbouring bins.
      ki = 0
      while ki < giBins do
        k0 = max(ki - 1, 0)
        k1 = min(ki + 1, giBins - 1)
        kgsm[ki] = 0.25 * kg[k0] + 0.5 * kg[ki] + 0.25 * kg[k1]
        ki += 1
      od

      ; Apply the Reduction amount and update the DD state.
      ki = 0
      while ki < giBins do
        kx      = karr[2 * ki]
        kgain   = kgsm[ki]
        kout    = kx * kgain
        kblend  = max(0.02, 1 - kamount * (1 - kgain))
        karr[2 * ki] = kx * kblend
        kprevY[ki] = kout * kout
        ki += 1
      od
    else
      ; No profile: clear the estimator state and leave the signal untouched.
      ki = 0
      while ki < giBins do
        kprevY[ki] = 0
        ki += 1
      od
    endif
  endif

  fout pvsfromarray karr, gihop, gifft, 1
  aout pvsynth fout

  aenv linsegr 0, 0.02, 1, 0.05, 0
  out(aout * aenv, aout * aenv)

  ; move the waveform cursor along with the looping playback
  kpos init 0
  kpos += ksmps / sr
  if kpos >= idur then
    kpos = kpos % idur
  endif
  if metro(30) == 1 then
    chnset(kpos * itabsr, "waveCursor")
  endif
endin


schedule "Main", 0, -1
schedule "LoadFile", 0, 0.001

</CsInstruments>
<CsScore>

</CsScore>
</CsoundSynthesizer>




<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>900</width>
 <height>586</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#eef2f5</bgcolor>
 <foreground>#202020</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>18</x>
  <y>10</y>
  <width>864</width>
  <height>150</height>
  <uuid>{b7a10000-0000-4000-8000-000000000001}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Noise Reduction with PVS

1. Load a soundfile with **Browse** (the first channel is loaded).
2. Start the performance and click **Play / Stop**. Playback loops the audio.
3. **Shift+drag** across a noise-only section of the waveform to capture the profile.
4. Turn **Reduction** to control how much of the noise profile is subtracted (0% = bypass).

The profile stores the average noise power of the selected region, bin by bin. Playback uses `pvstanal`, `pvs2array` / `pvsfromarray` and `pvsynth` with a smoothed decision-directed Wiener filter to reduce musical-noise artifacts.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="background">#dbe7f0</bgcolor>
  <bordercolor>#b9c9d6</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>_Browse</objectName>
  <x>18</x>
  <y>176</y>
  <width>160</width>
  <height>34</height>
  <uuid>{b7a10000-0000-4000-8000-000000000002}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue>/home/em/Downloads/noisy_testset_wav/p232_023.wav</stringvalue>
  <text>Browse Soundfile</text>
  <eventLine/>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#c0d4e7</color>
  <pressedColor>#31363b</pressedColor>
  <borderColor>#83919e</borderColor>
  <textColor>#31363b</textColor>
  <pressedTextColor>#ffffff</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBLineEdit" version="2">
  <objectName>_Browse</objectName>
  <x>188</x>
  <y>176</y>
  <width>694</width>
  <height>34</height>
  <uuid>{b7a10000-0000-4000-8000-000000000003}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>/home/em/Downloads/noisy_testset_wav/p232_023.wav</label>
  <instant>false</instant>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <color>#232627</color>
  <bgcolor mode="nobackground">#e6e7e8</bgcolor>
  <background>nobackground</background>
  <bordercolor>#aab8bd</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBWaveform" version="2">
  <objectName>wave</objectName>
  <x>18</x>
  <y>222</y>
  <width>864</width>
  <height>220</height>
  <uuid>{b7a10000-0000-4000-8000-000000000004}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description>Shift+drag to select a noise profile; click to set the cursor; Ctrl+drag to pan; wheel to zoom.</description>
  <value>101</value>
  <objectName2>waveCursor</objectName2>
  <cursor>0</cursor>
  <color>#2aa7e0</color>
  <bgcolor>#15191d</bgcolor>
  <cursorcolor>#ff9600</cursorcolor>
  <selectioncolor>#66ffffff</selectioncolor>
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
 <bsbObject type="BSBButton" version="2">
  <objectName>play</objectName>
  <x>20</x>
  <y>460</y>
  <width>134</width>
  <height>54</height>
  <uuid>{b7a10000-0000-4000-8000-000000000005}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Start or stop looping playback of the loaded soundfile.</description>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Play / Stop</text>
  <pressedText>Stop</pressedText>
  <eventLine>i "Play" 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>13.3333</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#214231</color>
  <pressedColor>#5c9375</pressedColor>
  <borderColor>#8bddb0</borderColor>
  <textColor>#ffffff</textColor>
  <pressedTextColor>#000000</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>6</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>reduction</objectName>
  <x>180</x>
  <y>448</y>
  <width>96</width>
  <height>96</height>
  <uuid>{b7a10000-0000-4000-8000-000000000006}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description>Amount of noise reduction applied to the spectrum.</description>
  <minimum>0.00000000</minimum>
  <maximum>100.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>1.00000000</step>
  <value>100.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#f57c00</color>
  <textcolor>#202020</textcolor>
  <backgroundColor>#efe4d6</backgroundColor>
  <usebackground>false</usebackground>
  <border>0</border>
  <padding>0</padding>
  <borderColor>#512900</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>176</x>
  <y>544</y>
  <width>104</width>
  <height>24</height>
  <uuid>{b7a10000-0000-4000-8000-000000000007}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Reduction (%)</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>2</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eef2f5</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>status</objectName>
  <x>324</x>
  <y>456</y>
  <width>558</width>
  <height>62</height>
  <uuid>{b7a10000-0000-4000-8000-000000000008}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Capturing noise profile from 0.05 s to 0.16 s...</label>
  <alignment>left</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <precision>3</precision>
  <format/>
  <padding>8</padding>
  <color>#1e3a24</color>
  <bgcolor mode="background">#e1efe3</bgcolor>
  <bordercolor>#9fc3a4</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>6</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
</bsbPanel>
