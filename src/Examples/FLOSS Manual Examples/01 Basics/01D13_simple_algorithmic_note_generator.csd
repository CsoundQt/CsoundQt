<CsoundSynthesizer>
<CsOptions>
-m0
</CsOptions>
<CsInstruments>

0dbfs = 1

giNotes = ftgen(0, 0, -100, -17, 0, 48, 15, 53, 30, 55, 40, 60, 50, 63,
                60, 65, 79, 67, 85, 70, 90, 72, 96, 75)
durs@global:i = ftgen(0, 0, -100, -17, 0, 2, 30, 0.5, 75, 1, 90, 1.5)

instr 1
  dur:k  = init(0.5)               ; initial rhythmic duration
  trig:k = metro(2/dur)            ; metronome freq. 2 times inverse of duration
  ndx:k  = trandom(trig, 0, 1)     ; create a random index upon each metro 'click'
  dur:k  = table(ndx, durs, 1)     ; read a note duration value
  schedkwhen(trig, 0, 0, 2, 0, 1)  ; trigger a note!
endin

instr 2
  ; read a random value from the function table
  note:i = table(rnd(1), giNotes, 1)
  env:a  = linsegr(0, 0.005, 1, p3-0.105, 1, 0.1, 0)  ; amplitude envelope
  plk:i  = random(0.1, 0.3)                           ; point at which to pluck the string
  dtn:i  = random(-0.05, 0.05)                        ; random detune
  sig:a  = wgpluck2(0.98, 0.2, cpsmidinn(note+dtn), plk, 0.06)
  out(sig * env)
endin
</CsInstruments>

<CsScore>
i 1 0    300  ; start 3 long notes close after one another
i 1 0.01 300
i 1 0.02 300
e
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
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
