<CsoundSynthesizer>
<CsOptions>
; amend device number accordingly
-Q999
</CsOptions>
<CsInstruments>
0dbfs = 32768
ksmps = 32  ; no audio so sr and nchnls irrelevant

instr 1
  ; play a midi note
  ; read in values from p-fields
  chan:i  = init(p4)
  note:i  = init(p5)
  veloc:i = init(p6)
  skip:k  = init(0)  ; 'skip' flag ensures that note-on is executed just once
  if skip = 0 then
    midiout(144, chan, note, veloc)  ; send raw midi data (note on)
    skip = 1                         ; flip flag to prevent repeating the above line
  endif
  krelease = release()           ; normally zero, on final k pass this will output 1
  if krelease = 1 then           ; if we are on the final k pass...
    midiout(144, chan, note, 0)  ; send a note off
  endif

  ; send continuous controller data
  cCnum:i = p7
  cCval:k = line(0, p3, 127.1)        ; continuous controller data function
  cCval   = int(cCval)                ; convert data function to integers
  trig:k  = changed(cCval)            ; generate a trigger each time kCCval changes
  if trig = 1 then                    ; if kCCval has changed...
    midiout(176, chan, cCnum, cCval)  ; ...send a controller message
  endif
endin

</CsInstruments>
<CsScore>
;p1 p2 p3   p4 p5 p6  p7
i 1 0  5    1  60 100 1
f 0 7 ; extending performance time prevents note-offs from being lost
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
