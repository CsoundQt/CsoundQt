<CsoundSynthesizer>
<CsOptions>
; amend device number accordingly
-Q999
</CsOptions>
<CsInstruments>
0dbfs = 32768
ksmps = 32  ; no audio so sr and nchnls omitted

instr 1
  ; arguments for midiout are read from p-fields
  status:i = init(p4)
  chan:i   = init(p5)
  data1:i  = init(p6)
  data2:i  = init(p7)
  skip:k   = init(0)
  if skip = 0 then
    midiout(status, chan, data1, data2)  ; send raw midi data (note on)
    ; ensure that the note on will only be executed once
    skip = 1
  endif
  ; normally output is zero, on final k pass output is 1
  krelease = release()
  if krelease = 1 then               ; i.e. if we are on the final k pass...
    midiout(status, chan, data1, 0)  ; send raw midi data (note off)
  endif
endin

</CsInstruments>
<CsScore>
;p1 p2 p3   p4 p5 p6 p7
i 1 0    4 144 1  60 100
i 1 1    3 144 1  64 100
i 1 2    2 144 1  67 100
f 0 5; extending performance time prevents note-offs from being lost
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
