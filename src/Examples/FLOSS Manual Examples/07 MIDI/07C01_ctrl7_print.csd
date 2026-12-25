<CsoundSynthesizer>
<CsOptions>
-Ma -odac
; activate all MIDI devices
</CsOptions>
<CsInstruments>
0dbfs = 32768
; 'sr' and 'nchnls' are irrelevant so are omitted
ksmps = 32

instr 1
  ctrl:k    = ctrl7(1, 1, 0, 127)  ; read in controller 1 on channel 1
  trigger:k = changed(ctrl)        ; if 'kCtrl' changes generate a trigger ('bang')
  if trigger = 1 then
    ; Print kCtrl to console with formatting, but only when its value changes.
    printks("Controller Value: %d%n", 0, ctrl)
  endif
endin

</CsInstruments>
<CsScore>
i 1 0 3600
</CsScore>
<CsoundSynthesizer>
;example by Iain McCurdy
