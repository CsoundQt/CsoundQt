<CsoundSynthesizer>
<CsOptions>
; amend device number accordingly
-Q999
</CsOptions>
<CsInstruments>
0dbfs = 32768
; Example by Iain McCurdy

ksmps = 32  ; no audio so sr and nchnls omitted

seed(0)  ; random number generators seeded by system clock

instr 1
  ; read value in from p-field
  chn:k   = p4
  num:k   = random(48, 72.99)        ; note numbers chosen randomly across a 2 octaves
  vel:k   = random(40, 115)          ; velocities are chosen randomly
  dur:k   = random(0.2, 1)           ; note durations chosen randomly from 0.2 to 1
  pause:k = random(0, 0.4)           ; pauses betw. notes chosen randomly from 0 to 0.4
  moscil(chn, num, vel, dur, pause)  ; send a stream of midi notes
endin

</CsInstruments>
<CsScore>
;p1 p2 p3 p4
i 1 0  20 1
f 0 21 ; extending performance time prevents final note-off from being lost
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
