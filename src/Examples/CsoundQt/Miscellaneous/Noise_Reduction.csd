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
1. Start csound
2. Browse for a soundfile (the first channel is loaded into the table).
3. Shift+drag over a noise-only part of the waveform. The selection is sent
   to instr SelectionChanged, which captures its average PVS magnitude
   spectrum into giNoise (one value per FFT bin).
4. Start file playback
5. Turn the Reduction knob. During playback every PVS frame is copied into
   arrays with pvs2array, attenuated bin by bin with a smoothed
   decision-directed Wiener filter, converted back to a PVS signal with
   pvsfromarray, and resynthesized with pvsynth.

*/

fft@global:i  = 1024
hop@global:i  = 256
bins@global:i = fft / 2 + 1

; Averaged noise profile, one value per FFT bin
ginoise@global:k[] init bins

profile@global:k = init(0)  ; 1 when a noise profile is available


; Upper median (second largest) of five k-rate values. It rejects isolated
; one-bin gain spikes (musical noise) while keeping two-bin-wide peaks, which
; preserves narrow high-frequency speech harmonics better than a true median.
; The first four values are reduced to their top two; merging the fifth gives
; the overall top two, and the second of those is returned.
opcode UpperMedian5(a:k, b:k, c:k, d:k, e:k):k
  k1    = max(a, b)  ; winners of the two pairs
  k2    = min(a, b)  ; their runners-up
  k3    = max(c, d)
  k4    = min(c, d)
  kmax  = max(k1, k3)  ; largest of the first four
  sec:k = max(max(k2, k4), min(k1, k3))
  xout(max(sec, min(kmax, e)))  ; insert the fifth value into the top two
endop


; Watch the file browser and reload when the selected file changes.
instr Main
  chnset(0, "play")
  sndfile:S = chnget("_Browse1")

  if eventcycles() > 1 && changed(sndfile) == 1 then
    turnoff2(Play,           0, 1)
    turnoff2(CaptureProfile, 0, 0)
    chnset(k(0), "play")
    schedulek(LoadFile, 0, 0.001)
  endif
endin


; Load the selected soundfile into a mono GEN01 table and point the waveform
; widget at it. GEN01 -1 skips normalization, so playback has the file level.
instr LoadFile
  sndfile:S = chnget:S("_Browse1")
  if strlen(sndfile) == 0 then
    sndfile = "noisy-p232_023.flac"
  endif
  itab:i = ftgen(0, 0, 0, -1, sndfile, 0, 0, 1)
  profile = 0
  chnset(itab, "wave")
  chnset(0, "waveCursor")
  outvalue("wave/selection", "")
  chnset("Loaded file. Start playback, then Shift-drag over a noise-only region.", "status")
  turnoff
endin


; The waveform widget calls this instrument when a selection is committed.
; p4 is the table, p5 and p6 are the selection start and end in seconds.
instr SelectionChanged
  tab:i, start:i, end:i = passign(4)

  turnoff2i(CaptureProfile, 0, 0)
  if tab > 0 && end > start then
    schedule CaptureProfile, 0, -1, tab, start, end
  else
    profile = 0
    chnset("Selection cleared. Noise reduction disabled.", "status")
  endif
  turnoff()
endin


; Analyze the selected region of the table and average the PVS power of all
; its frames. Smooth the profile across frequency to avoid isolated noisy bins.
instr CaptureProfile
  tab:i = p4
  start:i = p5
  end:i = p6
  dur:i = max(end - start, 0.001)
  ikr = sr / max(ksmps, 1)

  cap:k[] = init(fft + 2)  ; interleaved PVS amplitudes and frequencies
  acc:k[] = init(bins)     ; power accumulator
  sm:k[]  = init(bins)     ; smoothed profile copy

  profile = 0
  fsrc = pvstanal(1, 1, 1, tab, 0, 0, start, fft, hop)
  frames:k = init(0)
  prev:k = init(-1)
  cnt:k = init(0)

  if cnt == 0 then
    status:S = sprintfk("Capturing noise profile from %.2f s to %.2f s...", start, end)
    chnsetks(status, "status")
  endif

  frame:k = pvs2array(cap, fsrc)
  if frame != prev then
    for i:k in [0 ... bins - 1] do
      amp:k = cap[2 * i]
      acc[i] += amp * amp
    od
    prev = frame
    frames += 1
  endif

  cnt += 1
  if cnt >= dur * ikr then
    if frames > 0 then
      c:k = frames
      for i:k in [0 ... bins-1] do
        ginoise[i] = acc[i] / c
        sm[i] = ginoise[i]
      od
      ; five-bin frequency smoothing of the noise power profile

      for i:k in [0 ... bins-1] do
        k0 = max(i - 2, 0)
        k1 = max(i - 1, 0)
        k2 = min(i + 1, bins - 1)
        k3 = min(i + 2, bins - 1)
        ginoise[i] = (sm[k0] + 4 * sm[k1] + 6 * sm[i] + 4 * sm[k2] + sm[k3]) / 16
      od
      profile = 1
      status  = sprintfk("Noise profile ready: %.2f s (%d frames). Play and turn Reduction.", dur, c)
      chnsetks(status, "status")
    else
      chnsetks(  "Selection is too short to capture a noise profile.", "status")
    endif
    turnoff()
  endif
endin


; Loop the table through PVS. If a noise profile is ready, apply a
; decision-directed Wiener gain per bin. The gain is upper-median filtered
; over five bins, smoothed over three bins and lightly smoothed in time to
; suppress musical noise without dulling high-frequency speech. The Reduction
; knob (0..100) scales the attenuation in dB towards a -40 dB maximum floor;
; 0 is bypass.
instr Play

  itab:i = chnget("wave")
  if itab <= 0 then
    turnoff()
  endif

  tabsr:i = ftsr(itab)
  dur:i   = ftlen(itab) / max(tabsr, 1)

  fsrc = pvstanal(1, 1, 1, itab, 0, 1, 0, fft, hop)

  amount:k = chnget:k("reduction") / 100
  amount   = min(max(amount, 0), 1)

  arr:k[] = init(fft + 2)  ; interleaved amplitudes and frequencies
  g:k[] = init(bins)       ; raw Wiener gains
  med:k[] = init(bins)     ; gains upper-median filtered across five bins
  gsm:k[] = init(bins)     ; gains smoothed across neighbouring bins
  prevG:k[] = init(bins)   ; previous output gain per bin (time smoothing)
  prevY:k[] = init(bins)   ; previous enhanced power per bin (DD estimator)
  frame:k = pvs2array(arr, fsrc)
  if changed(frame) == 1 then
    if profile == 1 then
      ; Decision-directed Wiener gain estimate (slightly over-subtracted).
      i:k = 0
      while i < bins do
        x:k = arr[2 * i]
        n:k = max(ginoise[i] * 1.1, 1e-12)
        gamma:k = (x * x) / n
        xi:k = 0.99 * (prevY[i] / n) + 0.01 * max(gamma - 1, 0)
        g[i] = xi / (1 + xi)
        i += 1
      od

      ; Upper-median filter over five bins removes isolated narrow-band gain
      ; spikes while keeping 2-bin-wide speech peaks.
      i = 0
      while i < bins do
        k0 = max(i - 2, 0)
        k1 = max(i - 1, 0)
        k2 = min(i + 1, bins - 1)
        k3 = min(i + 2, bins - 1)
        med[i] = UpperMedian5(g[k0], g[k1], g[i], g[k2], g[k3])
        i += 1
      od

      ; Smooth the gain over three neighbouring bins.
      i = 0
      while i < bins do
        k0 = max(i - 1, 0)
        k1 = min(i + 1, bins - 1)
        gsm[i] = 0.25 * med[k0] + 0.5 * med[i] + 0.25 * med[k1]
        i += 1
      od

      ; Light temporal gain smoothing, then apply the Reduction amount. The
      ; DD state uses the pre-temporal gain so speech onsets are not delayed.
      i = 0
      while i < bins do
        x = arr[2 * i]
        g_now:k = gsm[i]
        gain:k = 0.6 * g_now + 0.4 * prevG[i]
        prevG[i] = gain
        blend:k = pow(max(gain, 0.01), amount)
        arr[2 * i] = x * blend
        prevY[i] = (x * g_now) * (x * g_now)
        i += 1
      od
    else
      ; No profile: clear the estimator state and leave the signal untouched.
      i = 0
      while i < bins do
        prevG[i] = 0
        prevY[i] = 0
        i += 1
      od
    endif
  endif

  fsig pvsfromarray arr, hop, fft, 1
  aout = pvsynth(fsig)

  env:a = linsegr(0, 0.02, 1, 0.05, 0)
  outall(aout * env)

  ; move the waveform cursor along with the looping playback
  pos:k = init(0)
  pos += ksmps / sr
  if pos >= dur then
    pos = pos % dur
  endif
  if metro(30) == 1 then
    chnset(pos * tabsr, "waveCursor")
  endif
endin


schedule "Main", 0, -1
schedule "LoadFile", 0, 0.001

</CsInstruments>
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
2. Start the performance and click **Play / Stop** (or press **Space**). Playback loops the audio.
3. **Shift+drag** across a noise-only section of the waveform to capture the profile.
4. Turn **Reduction** to control how much of the noise profile is subtracted (0% = bypass).

The profile stores the average noise power of the selected region, bin by bin. Playback uses `pvstanal`, `pvs2array` / `pvsfromarray` and `pvsynth` with an upper-median- and time-smoothed decision-directed Wiener filter to suppress noise without dulling high-frequency speech.</label>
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
  <objectName>_Browse1</objectName>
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
  <stringvalue>noisy-p232_021.flac</stringvalue>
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
  <objectName>_Browse1</objectName>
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
  <label/>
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
  <cursor>216016</cursor>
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
  <x>17</x>
  <y>472</y>
  <width>134</width>
  <height>54</height>
  <uuid>{b7a10000-0000-4000-8000-000000000005}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Play / Stop
(space)</text>
  <eventLine>i "Play" 0 -1</eventLine>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>true</latched>
  <fontsize>13</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>medium</shadow>
  <color>#f5f53a</color>
  <pressedColor>#caca4d</pressedColor>
  <borderColor>#83919e</borderColor>
  <textColor>#31363b</textColor>
  <pressedTextColor>#30353a</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut>Space</keyboardShortcut>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>reduction</objectName>
  <x>180</x>
  <y>453</y>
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
  <value>28.00000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <color>#e5e536</color>
  <textcolor>#202020</textcolor>
  <backgroundColor>#5f5f16</backgroundColor>
  <usebackground>true</usebackground>
  <border>1.5</border>
  <padding>0</padding>
  <borderColor>#5f5f16</borderColor>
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
  <y>467</y>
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
  <label>Noise profile ready: 0.56 s (105 frames). Play and turn Reduction.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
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
