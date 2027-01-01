<CsoundSynthesizer>

<CsInstruments>

/***** AUDIO LATENCY TEST (DSP only) *****/

/*  Round-trip latency measurement.

    - instr 1 plays a 0.5 s linear sweep (100 Hz - 10 kHz)
      and stores the exact same signal in table 1.
    - instr 2 records the loopback input into table 2.
    - instr 3 computes the matched-filter cross-correlation
          corr = IFFT( FFT(input) * conj(FFT(sweep)) )
      The position of the first strong correlation peak is the round-trip
      latency. Unlike plain deconvolution this does NOT divide by the
      sweep spectrum, so noise and non-loopback audio cannot blow up into
      random "peaks".

    Setup: connect the selected output channel to the selected input
    channel (cable, or a software loopback), then run. The result is
    printed on the Csound console. */


opcode nextpow2(num:i):(i)
  xout(2^ceil(log(num)/log(2)))
endop

; ---- measurement parameters ---------------------------------------
sweepDur@global:i = 0.8   ; sweep length (s)
ifade@global:i    = 0.01  ; fade in/out (s)

; capture window: next power of two >= 1 s (required by the FFT)
totalLen@global:i = nextpow2(sweepDur * sr)
totalDur@global:i = totalLen / sr

; ---- tables -------------------------------------------------------
; table 1: reference sweep, table 2: recorded loopback
tabref@global:i   = ftgen(0, 0, totalLen, 2, 0)
tabinput@global:i = ftgen(0, 0, totalLen, 2, 0)

prints(">>> total length: %d\n", totalLen)

; ------------------------------------------------------------------
; emit the sweep and store it as the reference
; ------------------------------------------------------------------

instr Sweep
  freq:k  = linseg(100, sweepDur, 10000)
  sweep:a = oscili(0.5, freq)
  env:a   = linseg:a(0, ifade, 1, sweepDur - 2*ifade, 1, ifade, 0)
  sweep:a = sweep * env

  ; sequential write, same signal that is played
  k0 = tablewa(tabref, sweep, 0, 0)
  outch(chnget:k("output"), sweep)
  chnset(sweep, "specout")
endin

; ------------------------------------------------------------------
; Record the loopback input
; ------------------------------------------------------------------
instr RecordSweep
  sig:a = inch(chnget:k("input"))
  k0    = tablewa(tabinput, sig, 0, 0)
  chnset(sig, "specin")
endin

; ------------------------------------------------------------------
; Measure latency via cross-correlation
; ------------------------------------------------------------------
instr Measure
  sweep:k[] = init(totalLen)
  input:k[] = init(totalLen)
  copyf2array(sweep, tabref)
  copyf2array(input, tabinput)
  n:i = totalLen

  ; matched filter: IFFT( FFT(input) * conj(FFT(sweep)) )
  kSf:Complex[] = rfft(sweep)
  kXf:Complex[] = rfft(input)
  kProd:Complex[] = kXf * conj(kSf)
  corr:k[] = rifft(kProd)
  corrAbs:k[] = abs(corr)
  cmax:k, cidx:k = maxarray(corrAbs)
  es:k   = dot(sweep, sweep)
  ex:k   = dot(input, input)
  xpk:k  = maxarray(abs(input))
  conf:k = cmax / (sqrt(es*ex) + 1e-12)

  ; first arrival, refined to the local maximum
  lat:k  = cidx
  arr:k  = -1
  kThr:k = 0.5 * cmax
  dx:k   = 0
  while dx < n do
    if corrAbs[dx] >= kThr then
      arr = dx
      dx = n
    else
      dx += 1
    endif
  od
  if arr >= 0 then
    kEnd:k = min(arr + 256, n)
    loc:k = corrAbs[arr]
    lat = arr
    dx = arr
    while dx < kEnd do
      corrVal:k = corrAbs[dx]
      if corrVal > loc then
        loc = corrVal
        lat = dx
      endif
      dx += 1
    od
  endif

  ; sidelobe: zero the main-lobe, then use maxarray
  lo:k = max(0, cidx - 128)
  hi:k = min(n, cidx + 129)
  dx = lo
  while dx < hi do
    corrAbs[dx] = 0
    dx += 1
  od
  second:k = maxarray(corrAbs)
  ratio:k = cmax / (second + 1e-12)

  println("\n--- LATENCY TEST ---")
  println("capture %.2f s | input peak %.3f | correlation %.3f | peak/sidelobe %.1f",
          totalDur, xpk, conf, ratio)
  if ex < 1e-9 then
    println("NO SIGNAL: input is silent. Enable audio input and select the right channel.")
  elseif xpk >= 0.995 then
    println("WARNING: input is clipping (peak %.3f). Lower the input gain.", xpk)
  endif
  if ratio < 2.0 || conf < 0.02 then
    println("NO LOOPBACK DETECTED: input does not contain the test sweep.")
    println("Connect output to input, then check channel and gain.")
  else
    latMs:k = (lat / sr) * 1000
    println("\n>>> ROUND-TRIP LATENCY = %d samples / sr = %dHz = %.2f ms <<<",
            lat, sr, latMs)
    chnset latMs, "latency"
  endif
  turnoff
endin


instr Start
  ; do not allow a second measurement while one is recording
  chnset 0, "latency"
  if active(2) == 0 then
    schedule(Sweep, 0, sweepDur)
    schedule(RecordSweep, 0, totalDur)
    schedule(Measure, totalDur + 0.05, 10)
  else
    prints("Measurement already running - please wait\n")
  endif
  turnoff()
endin


chnset 0, "latency"

</CsInstruments>
</CsoundSynthesizer>












<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>898</width>
 <height>620</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#f7f2e8</bgcolor>
 <foreground>#313131</foreground>
 <zoom>100</zoom>
 <contextMenuInPerformance>true</contextMenuInPerformance>
 <mouseChngetSupport>detect</mouseChngetSupport>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>21</x>
  <y>20</y>
  <width>355</width>
  <height>44</height>
  <uuid>{a1344146-bffd-4838-8ac0-55b71aa9d1f0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>AUDIO LATENCY TEST</label>
  <alignment>center</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>13</x>
  <y>171</y>
  <width>376</width>
  <height>249</height>
  <uuid>{347c7284-0293-4759-a480-3bb703ae762b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>This example connects one input of your audio device to one output, to measure the latency.
&lt;br>&lt;/br>

If you need to REDUCE the latency:
&lt;br>&lt;/br>

1. Go to **Configure/Advanced**
2. Click *Buffer Size (-b)* and set to 256 or lower
3. Click *HW Buffer Size (-B)* and set to 1024 or lower
4. Restart this example to hear the difference.</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>14</fontsize>
  <padding>12</padding>
  <textformat>markdown</textformat>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="background">#f7ebd0</bgcolor>
  <bordercolor>#eadec5</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>45</x>
  <y>121</y>
  <width>180</width>
  <height>40</height>
  <uuid>{47f4a4fa-3be2-44be-a6e4-94862f4594ad}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Output Channel</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>input</objectName>
  <x>233</x>
  <y>79</y>
  <width>69</width>
  <height>33</height>
  <uuid>{2bad2879-b557-4aa0-9d34-7ae09440b16f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>32</maximum>
  <showArrows>true</showArrows>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBSpinBox" version="2">
  <objectName>output</objectName>
  <x>233</x>
  <y>123</y>
  <width>69</width>
  <height>33</height>
  <uuid>{ebabca49-b3e9-46ea-b0bf-53674b5b632a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <alignment>left</alignment>
  <font>Noto Sans</font>
  <fontsize>20</fontsize>
  <color>#000000</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <resolution>1.00000000</resolution>
  <minimum>1</minimum>
  <maximum>32</maximum>
  <showArrows>true</showArrows>
  <value>1</value>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>45</x>
  <y>76</y>
  <width>180</width>
  <height>40</height>
  <uuid>{1cc9ba95-0c05-4580-859f-6bfca02a4bb3}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Input Channel</label>
  <alignment>right</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>18</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>0</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName/>
  <x>90</x>
  <y>442</y>
  <width>219</width>
  <height>70</height>
  <uuid>{ceae40bf-f9b7-4c1b-9ee5-734af4c223fb}</uuid>
  <widgetName>start</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>Start Measurement</text>
  <eventLine>i "Start" 0 1</eventLine>
  <latch>false</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>18.6667</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <shadow>none</shadow>
  <color>#a8ff83</color>
  <pressedColor>#c3c3c3</pressedColor>
  <borderColor>#adadad</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>3</borderWidth>
  <borderRadius>8</borderRadius>
  <baseline>0</baseline>
  <halign>center</halign>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
 <bsbObject type="BSBSpectrogram" version="2">
  <objectName>specout</objectName>
  <x>398</x>
  <y>17</y>
  <width>500</width>
  <height>300</height>
  <uuid>{73f0096a-fccf-444b-b14a-223bdc6c23d1}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>4096</fftsize>
  <updatefreq>20</updatefreq>
  <history>2</history>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>10000</maxfreq>
  <colormap>viridis</colormap>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
 </bsbObject>
 <bsbObject type="BSBSpectrogram" version="2">
  <objectName>specin</objectName>
  <x>398</x>
  <y>320</y>
  <width>500</width>
  <height>300</height>
  <uuid>{acc55604-a40f-4f11-b939-2e4d937aba68}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>4096</fftsize>
  <updatefreq>20</updatefreq>
  <history>2</history>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>10000</maxfreq>
  <colormap>viridis</colormap>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>latency</objectName>
  <x>90</x>
  <y>530</y>
  <width>219</width>
  <height>65</height>
  <uuid>{1ad43efb-8a3b-437a-bb60-4b28ba8a165a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>48.0 ms</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>24</fontsize>
  <precision>3</precision>
  <format>%.1f ms</format>
  <padding>4</padding>
  <color>#34393a</color>
  <bgcolor mode="background">#eff0f1</bgcolor>
  <bordercolor>#aebdc2</bordercolor>
  <bordermode>true</bordermode>
  <borderradius>8</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>92</x>
  <y>529</y>
  <width>51</width>
  <height>25</height>
  <uuid>{0ea0f4db-ef26-4cb4-9635-a144b81e9848}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <presetinclude>true</presetinclude>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>latency</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#626262</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
