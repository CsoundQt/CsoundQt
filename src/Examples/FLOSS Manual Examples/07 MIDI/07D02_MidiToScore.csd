<CsoundSynthesizer>
<CsOptions>
; enter name of input midi file
-F InputMidiFile.mid
</CsOptions>
<CsInstruments>
0dbfs = 32768

; ksmps needs to be small to ensure accurate rendering of timings
ksmps = 8

massign(0, 1)

instr 1
  chan:i   = midichn()
  cps:i    = cpsmidi()      ; read pitch in frequency from midi notes
  vel:i    = veloc(0, 127)  ; read in velocity from midi notes
  dur:k    = timeinsts()    ; running total of duration of this note
  kRelease = release()      ; sense when note is ending
  if kRelease = 1 then      ; if note is about to end
    ; p1  p2  p3    p4     p5    p6
    event("i", 2, 0, dur, chan, cps, vel)  ; send full note data to instr 2
  endif
endin

instr 2
  dur:i = p3
  chan:i = p4
  cps:i = p5
  vel:i = p6
  startTime:i = times()  ; read current time since the start of performance
  ; form file name for this channel (1-16) as a string variable
  fileName:S = sprintf("Channel%d.sco", chan)
  ; write a line to the score for this channel's .sco file
            fprints(SFileName, "i%d\\t%f\\t%f\\t%f\\t%d\\n",\
                                 iChan,iStartTime-iDur,iDur,iCps,iVel)
endin

</CsInstruments>
<CsScore>
f 0 480 ; ensure this duration is as long or longer that duration of midi file
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
