<CsoundSynthesizer>
<CsOptions>
-iadc -odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

seed(0)  ; random seed different each time

instr 1              ; master instrument
  ichoose = p4       ; 1 = real time audio, 2 = random amplitude movement
  ithresh = -12      ; threshold in dB
  kstat   = init(1)  ; 1 = under the threshold, 2 = over the threshold
  ; ;Choose input signal
  if ichoose == 1 then
    ain inch 1
  else
    kdB = randomi(-18, -6, 1)
    ain = pinkish(ampdb(kdB))
  endif
  ; ;Measure amplitude and trigger subinstruments if threshold is crossed
  afoll = follow(ain, .1)  ; measure mean amplitude each 1/10 second
  kfoll = downsamp(afoll)
  if kstat == 1 && dbamp(kfoll) > ithresh then  ; transition down->up
    event(   "i", 2, 0, 1)                      ; call instr 2
    printks( "Amplitude = %.3f dB%n", 0, dbamp(kfoll))
    kstat = 2                                       ; change status to "up"
  elseif kstat == 2 && dbamp(kfoll) < ithresh then  ; transition up->down
    event(   "i", 3, 0, 1)                          ; call instr 3
    printks( "Amplitude = %.3f dB%n", 0, dbamp(kfoll))
    kstat = 1  ; change status to "down"
  endif
endin

instr 2  ; triggered if threshold has been crossed from down to up
  asig = poscil(.2, 500)
  aenv = transeg(1, p3, -10, 0)
  out(asig*aenv, asig*aenv)
endin

instr 3  ; triggered if threshold has been crossed from up to down
  asig = poscil(.2, 400)
  aenv = transeg(1, p3, -10, 0)
  out(asig*aenv, asig*aenv)
endin

</CsInstruments>
<CsScore>
i 1 0 1000 2 ;change p4 to "1" for live input
e
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
