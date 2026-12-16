<CsoundSynthesizer>
<CsOptions>
; real-time audio in and out are both activated
-iadc -odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

instr 1
  ; Print instructions
  prints( "Press 'r' to record, 's' to stop playback, ")
  prints( "'+' to increase pitch, '-' to decrease pitch.\\n")
  ; Sense keyboard activity
  kKey sensekey           ; sense activity on the computer keyboard
  aIn inch 1              ; read audio from first input channel
  pitch:k = init(1)       ; initialize pitch parameter
  dur:i   = init(2)       ; inititialize duration of loop parameter
  fade:i  = init(0.05)    ; initialize crossfade time parameter
  if kKey = 114 then      ; if 'r' has been pressed...
    trig:k = 1            ; set trigger to begin record-playback
  elseif kKey = 115 then  ; if 's' has been pressed...
    trig = 0              ; set trigger to turn off record-playback
  elseif kKey = 43 then   ; if '+' has been pressed...
    pitch = pitch + 0.02  ; increment pitch parameter
  elseif kKey = 45 then   ; if '-' has been pressed
    pitch = pitch - 0.02  ; decrement pitch parameter
  endif                   ; end of conditional branches
  ; Create sndloop instance
  aOut, rec:k sndloop aIn, pitch, trig, dur, fade  ; (kRec output is not used)
  out(aOut, aOut)                                  ; send audio to output
endin

</CsInstruments>
<CsScore>
i 1 0 3600 ; instr 1 plays for 1 hour
</CsScore>
</CsoundSynthesizer>
;example written by Iain McCurdy
