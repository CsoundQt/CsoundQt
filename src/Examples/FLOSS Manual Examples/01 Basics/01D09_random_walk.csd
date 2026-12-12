<CsoundSynthesizer>
<CsOptions>
-m128 -odac
</CsOptions>
<CsInstruments>

nchnls = 2

seed(1)  ; change to zero for always changing results

; ****Settings for pitches****
; define the pitch street in octave notation
lowestPitch@global:i  = 7
highestPitch@global:i = 9
; set pitch startpoint, deviation range and the first direction
startPitch@global:i = 8
pitchDev@global:k   = init(0.2)  ; random range for next pitch
pitchDir@global:k   = init(0.1)  ; positive = upwards

; ****Settings for density****
; define the maximum and minimum density (notes per second)
lowestDens@global:i  = 1
highestDens@global:i = 8
; set first density
startDens@global:i = 3
; set possible deviation in range 0..1
; 0 = no deviation at all
; 1 = possible deviation is between half and twice the current density
densDev@global:k = init(0.5)
; set direction in the same range 0..1
; (positive = more dense, shorter notes)
densDir@global:k = init(0.1)

; ****Instrument for random walk****
instr walk
  ; set initial values
  pitch:k = init(startPitch)
  dens:k  = init(startDens)
  ; trigger impulses according to density
  if metro(dens) == 1 then
    ; 1) play current note
    schedulek(play, 0, 1.5/dens, pitch)
    ; 2) calculate next pitch
    ; define boundaries according to direction
    lowPchBound:k  = itchDir < 0 ? -pitchDev+itchDir : -pitchDev
    highPchBound:k = itchDir > 0 ? pitchDev+itchDir : pitchDev
    ; get random value in these boundaries
    pchRnd:k = random(lowPchBound, highPchBound)
    ; add to current pitch
    pitch += pchRnd
    ; change direction if maxima are crossed, and report
    if pitch > highestPitch && itchDir > 0 then
      itchDir:p = -itchDir
      printks(" Pitch touched maximum - now moving down.\n", 0)
    elseif pitch < lowestPitch && itchDir < 0 then
      itchDir:p = -itchDir
      printks("Pitch touched minimum - now moving up.\n", 0)
    endif
    ; 3) calculate next density (= metro frequency)
    ; define boundaries according to direction
    lowDensBound:k  = densDir < 0 ? -densDev+densDir : -densDev
    highDensBound:k = densDir > 0 ? densDev+densDir : densDev
    ; get random value in these boundaries
    densRnd:k = random(lowDensBound, highDensBound)
    ; get multiplier (so that kDensRnd=1 yields to 2, and kDens=-1 to 1/2)
    densMult:k = 2 ^ densRnd
    ; multiply with current duration
    dens *= densMult
    ; avoid too high values and too low values
    dens:k = dens > highestDens*1.5 ? highestDens*1.5 : dens
    dens:k = dens < lowestDens/1.5 ? lowestDens/1.5 : dens
    ; change direction if maxima are crossed
    if (kDens > giHighestDens && gkDensDir > 0) ||
    (kDens < giLowestDens && gkDensDir < 0) then
    densDir = -densDir
    if dens > highestDens then
      printks(" Density touched upper border - now becoming less dense.\n", 0)
    else
      printks(" Density touched lower border - now becoming more dense.\n", 0)
    endif
  endif
endif
endin

; ****Instrument to play one note****
instr play
  ; get note as octave and calculate frequency and panning
  oct:i  = p4
  freq:i = cpsoct(oct)
  pan:i  = ntrpol(0, 1, oct, lowestPitch, highestPitch)
  ; calculate mode filter quality according to duration
  q:i = ntrpol(10, 400, p3, .15, 1.5)
  ; generate tone and throw out
  imp:a = mpulse(1, p3)
  aMode = mode(imp, freq, q)
  aOut  = linen(aMode, 0, p3, p3/4)
  aL, aR pan2 aOut, pan
  out(aL, aR)
endin

</CsInstruments>
<CsScore>
i "walk" 0 999
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
<bsbPanel units="pt">
 <label/>
 <objectName/>
 <x>100</x>
 <y>100</y>
 <width>320</width>
 <height>240</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#353535</bgcolor>
 <foreground>#f0f0f0</foreground>
</bsbPanel>
