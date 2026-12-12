; Written by Iain McCurdy, 2006

; Demonstration of the wgclar opcode. This is a physically modelled clarinet - sounds more
; like pan pipes at times... Yuck!
; - The algorithm used is similar to that used by the wgflute opcode

; Kamp - amplitude

; Kfreq - the fundemental of the tone produced

; Kstiff - the stiffness of the reed - but i can't get it to do anything! Can you prove me
; wrong?

; Iatt/idek - attack and decay times.
; Note that these controls will implement an attack and decay characteristic that is more
; elaborate
; -Than just an amplitude envelope style attack and decay
; In order for the decay time parameter to work properly note duration must be extended.
; In a MIDI situation this could be done using linenr, linsegr or expsegr.

; Kngain - amplitude of breath/wind noise. The flute sound consists of 2 main elements:
; The resonant tone and the breath noise.
; This parameter controls the strength of the breath/wind noise.
; A useful range for this is about 0-1
; 0=No breath noise, 1=breath noise only

; Kvibf/kvibamp - this opcode implements vibrato that goes beyond just frequency
; modulation and includes modulation
; -Upon several other aspects of the sound including amplitude modulation
; A useful range for kvibamp (amplitude of vibrato) is 0-.25 where 0=no vibrato and .25=a
; lot of vibrato
; Kvibf is used to control vibrato frequency, a natural vibrato frequency is about 5 hz

; Ifn - a function table waveform must be given to define the shape of the vibrato,
; -This should normally be a sine wave.

; The opcode offers 3 further *optional* parameters:

; Iminfreq - a minimum frequency setting given to the algorithm
; - Typically this is set to a value below the frequency setting given by kfreq
; - If kfreq goes below iminfreq is can have a strange effect on the sound and the setting
; for kfreq no longer
; -Reflects the pitch that is actually heard.


; Modified for QuteCsound by René, March 2011
; Tested on Ubuntu 10.04 with csound-float 5.13.0 and QuteCsound svn rev 817


; Notes on modifications from original csd:
; Add tables for exp slider
; INIT instrument added


; my flags on Ubuntu: -odac -b1024 -B2048 -+rtaudio=alsa -+rtmidi=alsa -Ma -m0
<CsoundSynthesizer>
<CsOptions>

</CsOptions>
<CsInstruments>
sr     = 44100  ; Sample rate
ksmps = 64    ; Number of audio samples in each control cycle
nchnls = 2      ; Number of channels (2=stereo)
0dbfs  = 1      ; Maximum amplitude regardless of bit depth


giExp1 ftgen 0, 0, 129, -25, 0, 20.0, 128, 20000.0  ; Table for exp slider


instr 2  ; GUI
  ktrig metro 10
  if (ktrig == 1) then
    gkamp invalue "Amp"
    kfreq invalue "Freq"
    gkfreq tablei kfreq, giExp1, 1
    outvalue "Freq_Value", gkfreq
    gkstiff  invalue "Stiff"
    gkngain  invalue "NoiseGain"
    gkatt    invalue "Attack"
    gkdetk   invalue "Decay"
    gkvibf   invalue "VibFreq"
    gkvibamp invalue "VibAmp"
    kminfreq invalue "MinFreq"
    gkminfreq tablei kminfreq, giExp1, 1
    outvalue "MinFreq_Value", gkminfreq
  endif
endin

instr 1           ; MIDI activated instrument
  ioct octmidi    ; Read note values from MIDI input in the 'oct' format
  iamp ampmidi 1  ; Amplitude is read from incoming MIDI note

  ; Pitch bend information is read
  ; Pitch bend range in semitones (will be defined further later)
  iSemitoneBendRange = 2
  imin               = 0  ; Equilibrium position
  ; Max pitch displacement (in oct format)
  imax = iSemitoneBendRange * .0833333
  ; Pitch bend variable (in oct format)
  kbend pchbend imin, imax
  kfreq = cpsoct(ioct+ kbend)
  ; This envelope, although not used as a control signal for anything, serves to keep the
  ; instrument running after a note of has been received to facilitate the deccay time for
  ; wgclar
  aenv linsegr 1, 3600, 1, i(gkdetk), 0
  ; Waveform function table for the shape of the vibrato - should normally just be a sine
  ; wave or something similar
  ifn = 1
  kSwitch changed gkminfreq, gkatt, gkdetk
  if kSwitch = 1 then  ; If i-rate variable change trigger is '1'...
    reinit UPDATE      ; Begin a reinitialisation pass from label 'update'
  endif
UPDATE:
  ; An audio signal is created using the wgclar opcode. Note that i-rate variables must be
  ; converted from k-rate to i-rate sliders
  aclarinet wgclar gkamp*iamp, kfreq, gkstiff, i(gkatt), i(gkdetk), gkngain, gkvibf, gkvibamp, ifn, i(gkminfreq)
  rireturn  ; Return from reinitialisation pass to performance time passes
  outs aclarinet * aenv, aclarinet * aenv
endin

instr 3  ; GUI triggered instrument
  kSwitch changed gkminfreq, gkatt, gkdetk
  if kSwitch = 1 then  ; If i-rate variable change trigger is '1'...
    reinit UPDATE      ; Begin a reinitialisation pass from label 'update'
  endif
UPDATE:
  ; This envelope, although not used as a control signal for anything, serves to keep the
  ; instrument running after a note of has been received to facilitate the deccay time for
  ; wgclar
  aenv linsegr 1, 3600, 1, i(gkdetk), 0
  ; Waveform function table for the shape of the vibrato - should normally just be a sine
  ; wave or something similar
  ifn = 1
  ; An audio signal is created using the wgclar opcode. Note that i-rate variables must be
  ; converted from k-rate to i-rate sliders
  aclarinet wgclar gkamp, gkfreq, gkstiff, i(gkatt), i(gkdetk), gkngain, gkvibf, gkvibamp, ifn, i(gkminfreq)
  rireturn  ; Return from reinitialisation pass to performance time passes
  outs aclarinet * aenv, aclarinet * aenv
endin

instr 4  ; Init
  outvalue "Amp", 0.3
  outvalue "Freq", 0.525
  outvalue "Stiff", .3
  outvalue "NoiseGain", .1
  outvalue "Attack", .03
  outvalue "Decay", .03
  outvalue "VibFreq", 5.0
  outvalue "VibAmp", .1
  outvalue "MinFreq", 0.0
endin
</CsInstruments>
<CsScore>
f 1 0 131072 10 1  ; Sine wave (used for vibrato)

; Instr | start | duration
i 2 0 3600  ; GUI
i 4 0 0.1   ; Init
</CsScore>
</CsoundSynthesizer>
<bsbPanel units="pt">
 <label>Widgets</label>
 <objectName/>
 <x>758</x>
 <y>231</y>
 <width>824</width>
 <height>472</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">
  <r>239</r>
  <g>239</g>
  <b>239</b>
 </bgcolor>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>2</x>
  <y>2</y>
  <width>511</width>
  <height>466</height>
  <uuid>{aa607456-d368-4d59-8497-d16d608404c3}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>wgclar</label>
  <alignment>center</alignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="background">
   <r>147</r>
   <g>154</g>
   <b>255</b>
  </bgcolor>
  <bordercolor>
   <r>158</r>
   <g>158</g>
   <b>158</b>
  </bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>76</y>
  <width>220</width>
  <height>30</height>
  <uuid>{640b50b7-7200-4f81-8394-89d9843ae939}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Amplitude</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Amp</objectName>
  <x>8</x>
  <y>57</y>
  <width>500</width>
  <height>20</height>
  <uuid>{5585fa6f-0f63-4ac3-bf1b-809c2b1d9134}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <value>0.30000001</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Amp</objectName>
  <x>448</x>
  <y>76</y>
  <width>60</width>
  <height>30</height>
  <uuid>{b731b52e-e14a-476a-a583-f3b2bd885539}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.300</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>515</x>
  <y>2</y>
  <width>300</width>
  <height>466</height>
  <uuid>{74928ed2-b701-4668-9a11-74763d317e9b}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>wgclar</label>
  <alignment>center</alignment>
  <font>Liberation Sans</font>
  <fontsize>18</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="background">
   <r>147</r>
   <g>154</g>
   <b>255</b>
  </bgcolor>
  <bordercolor>
   <r>158</r>
   <g>158</g>
   <b>158</b>
  </bordercolor>
  <bordermode>border</bordermode>
  <borderradius>5</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>517</x>
  <y>24</y>
  <width>295</width>
  <height>441</height>
  <uuid>{d4bdb5ce-87d8-4c8c-9c64-40ec2eed6f5a}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>------------------------------------------------------------------------
wgclar is a wave guide physical model of a clarinet based on work by Perry Cook but re-coded for Csound by John ffitch. Attack time is the time taken to reach full blowing pressure. The author suggests that 0.1 corresponds to normal playing. Decay time is the time taken for the system to stop producing sound after blowing has stopped. The author suggests that 0.1 produces a smooth natural sounding end to a note. Values for reed stiffness should be negative. The useful range is approximately -0.44 to -0.18. The author suggests a value of -0.3 as representing normal reed stiffness. Noise gain controls the amount of simulated wind noise in the composite tone produced. The suggested range is 0 to 0.5. Vibrato is implemented within the opcode and does not need to be applied separately to the frequency parameter. Natural vibrato occurs at about 5 hertz. Minimum frequency (optional) defines the lowest frequency at which the model will play. This example can also be triggered via MIDI. MIDI note number, velocity and pitch bend are interpreted appropriately.</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
  <precision>3</precision>
  <color>
   <r>65</r>
   <g>65</g>
   <b>65</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>b8956</objectName>
  <x>8</x>
  <y>16</y>
  <width>120</width>
  <height>30</height>
  <uuid>{04d44ebe-12eb-4bb0-a3f5-9e4fd3e7830e}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <type>event</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>On / Off</text>
  <image>/</image>
  <eventLine>i 3 0 -1</eventLine>
  <latch>true</latch>
  <latched>false</latched>
  <flatStyle>true</flatStyle>
  <color>
   <r>203</r>
   <g>206</g>
   <b>255</b>
  </color>
  <pressedColor>#9a9cc1</pressedColor>
  <borderColor>#9a9cc1</borderColor>
  <textColor>#202020</textColor>
  <pressedTextColor/>
  <borderWidth>2</borderWidth>
  <borderRadius>5</borderRadius>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>121</y>
  <width>220</width>
  <height>30</height>
  <uuid>{6e0c35ca-d489-456c-a3c8-7b02cf334c36}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Frequency</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Freq</objectName>
  <x>8</x>
  <y>102</y>
  <width>500</width>
  <height>20</height>
  <uuid>{28514f48-2718-4dab-b43c-78c3cc4fba09}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <value>0.52499998</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Freq_Value</objectName>
  <x>448</x>
  <y>121</y>
  <width>60</width>
  <height>30</height>
  <uuid>{1ad30bb1-9a2f-461a-bf9e-cc7cc6c9d678}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>751.852</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>166</y>
  <width>220</width>
  <height>30</height>
  <uuid>{b6d928a2-0d92-4eaa-b1e8-9f3091c5794c}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Reed Stiffness</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Stiff</objectName>
  <x>8</x>
  <y>147</y>
  <width>500</width>
  <height>20</height>
  <uuid>{49a6777a-6ac7-430b-b827-547dc2686e49}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>-0.44000000</minimum>
  <maximum>-0.18000000</maximum>
  <value>-0.18000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Stiff</objectName>
  <x>448</x>
  <y>166</y>
  <width>60</width>
  <height>30</height>
  <uuid>{fca8b154-9112-4b23-8054-469dafd66230}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.300</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>211</y>
  <width>220</width>
  <height>30</height>
  <uuid>{55089f0d-6978-4aca-b682-ae666b30683e}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Noise Gain</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>NoiseGain</objectName>
  <x>8</x>
  <y>192</y>
  <width>500</width>
  <height>20</height>
  <uuid>{3439fd43-d6bf-41ba-88ab-efcbcda0122c}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>5.00000000</maximum>
  <value>0.10000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>NoiseGain</objectName>
  <x>448</x>
  <y>211</y>
  <width>60</width>
  <height>30</height>
  <uuid>{d78b9853-b96c-4bc2-a2d5-375b6a4869ae}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.100</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>256</y>
  <width>220</width>
  <height>30</height>
  <uuid>{d8273459-fbc3-40c2-b202-003f954906f6}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Attack Time (i-rate in seconds)</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Attack</objectName>
  <x>8</x>
  <y>237</y>
  <width>500</width>
  <height>20</height>
  <uuid>{ab819133-79c9-448f-a33b-8cbd65c8d6af}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <value>0.03000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Attack</objectName>
  <x>448</x>
  <y>256</y>
  <width>60</width>
  <height>30</height>
  <uuid>{22ea767e-1d44-46df-a57d-1b39aeeeaa04}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.030</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>301</y>
  <width>220</width>
  <height>30</height>
  <uuid>{eb9ca396-c5b9-439b-a2d6-173005d43519}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Decay Time (i-rate in seconds)</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>Decay</objectName>
  <x>8</x>
  <y>282</y>
  <width>500</width>
  <height>20</height>
  <uuid>{8efddf99-5c6c-4272-8941-b63cbfa97d8e}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <value>0.03000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>Decay</objectName>
  <x>448</x>
  <y>301</y>
  <width>60</width>
  <height>30</height>
  <uuid>{f23ee963-c062-4762-86c4-6695f28e2b01}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.030</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>345</y>
  <width>220</width>
  <height>30</height>
  <uuid>{a749092a-748d-4f5e-b805-f2397e3d8ec9}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Vibrato Frequency</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>VibFreq</objectName>
  <x>8</x>
  <y>326</y>
  <width>500</width>
  <height>20</height>
  <uuid>{2dbff1a3-6cbb-402a-adc0-3f5c90b8bab1}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>30.00000000</maximum>
  <value>5.00000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>VibFreq</objectName>
  <x>448</x>
  <y>345</y>
  <width>60</width>
  <height>30</height>
  <uuid>{358c97c4-62fa-47d1-b74c-38996c4d00f4}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>5.000</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>390</y>
  <width>220</width>
  <height>30</height>
  <uuid>{b4c83057-1e9b-411b-af13-ffd335111370}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Vibrato Amplitude</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>VibAmp</objectName>
  <x>8</x>
  <y>371</y>
  <width>500</width>
  <height>20</height>
  <uuid>{0d7af4e5-75ae-4266-ad8f-961bca178e91}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>0.30000000</maximum>
  <value>0.10000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>VibAmp</objectName>
  <x>448</x>
  <y>390</y>
  <width>60</width>
  <height>30</height>
  <uuid>{8dbc13b7-4506-4e59-8a2c-102bcd73c3cf}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>0.100</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>8</x>
  <y>435</y>
  <width>220</width>
  <height>30</height>
  <uuid>{6f91bfd5-5833-4370-a064-9c699e367c2e}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>Minimum Frequency (i-rate)</label>
  <alignment>left</alignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
 <bsbObject type="BSBHSlider" version="2">
  <objectName>MinFreq</objectName>
  <x>8</x>
  <y>416</y>
  <width>500</width>
  <height>20</height>
  <uuid>{d9213109-8987-4c5f-87b1-1aea6078283d}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <minimum>0.00000000</minimum>
  <maximum>1.00000000</maximum>
  <value>0.00000000</value>
  <mode>lin</mode>
  <mouseControl act="jump">continuous</mouseControl>
  <resolution>-1.00000000</resolution>
  <randomizable group="0">false</randomizable>
  <flatStyle>true</flatStyle>
  <bgcolor>#f0f0f0</bgcolor>
  <foreground>#34393a</foreground>
  <fillcolor>#dfdfdf</fillcolor>
  <bordercolor>#aebcd2</bordercolor>
  <rulercolor>#aebcd2</rulercolor>
  <borderWidth>2</borderWidth>
  <borderRadius>3</borderRadius>
  <thumbWidth>4</thumbWidth>
  <thumbPadding>0</thumbPadding>
  <thumbRadius>2</thumbRadius>
  <fillMode>fill</fillMode>
  <rulermode>hide</rulermode>
 </bsbObject>
 <bsbObject type="BSBDisplay" version="2">
  <objectName>MinFreq_Value</objectName>
  <x>448</x>
  <y>435</y>
  <width>60</width>
  <height>30</height>
  <uuid>{5c6e9bdc-a611-4f91-997f-b9ebf24f6f17}</uuid>
  <visible>true</visible>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <label>20.000</label>
  <alignment>right</alignment>
  <font>Liberation Sans</font>
  <fontsize>9</fontsize>
  <precision>3</precision>
  <color>
   <r>32</r>
   <g>32</g>
   <b>32</b>
  </color>
  <bgcolor mode="nobackground">
   <r>224</r>
   <g>224</g>
   <b>224</b>
  </bgcolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>1</borderwidth>
 </bsbObject>
</bsbPanel>
