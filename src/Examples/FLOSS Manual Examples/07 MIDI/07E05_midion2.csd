<CsoundSynthesizer>
<CsOptions>
; amend device number accordingly
-Q999
</CsOptions>
<CsInstruments>
0dbfs = 32768

ksmps = 32  ; no audio so sr and nchnls irrelevant

instr 1
  ; read values in from p-fields
  chn:k = p4
  ; note numbers chosen randomly across a 2 octaves
  num:k  = random(48, 72.99)
  vel:k  = random(40, 115)                ; velocities are chosen randomly
  rate:k = randomi(1, 2, 1)               ; rate at which new notes will be output
  trig:k = metro(rate^2)                  ; 'new note' trigger
  midion2(chn, int(num), int(vel), trig)  ; send midi note if ktrig=1
endin

</CsInstruments>
<CsScore>
i 1 0 20 1
f 0 21 ; extending performance time prevents the final note-off being lost
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
