<CsoundSynthesizer>
<CsOptions>
-Ma -m128
; activates all midi devices, suppress note printings
</CsOptions>
<CsInstruments>
0dbfs = 32768
; no audio so 'sr' or 'nchnls' aren't relevant
ksmps = 32

; using massign with these arguments disables default instrument triggering
massign(0, 0)

instr 1
  status:k, chan:k, data1:k, data2:k midiin        ; read in midi
  trigger:k = changed(status, chan, data1, data2)  ; trigger if midi data change
  if trigger = 1 && status != 0 then               ; if status byte is non-zero...
    ; -- print midi data to the terminal with formatting --
 printks("status:%d%tchannel:%d%tdata1:%d%tdata2:%d%n",
          0,kstatus,kchan,kdata1,kdata2)
  endif
endin

</CsInstruments>
<CsScore>
i 1 0 3600 ; instr 1 plays for 1 hour
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
