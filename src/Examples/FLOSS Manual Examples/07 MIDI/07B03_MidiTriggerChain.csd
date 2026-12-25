<CsoundSynthesizer>
<CsOptions>
-Ma
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

massign(0, 1)  ; assign all incoming midi to instr 1
instr 1        ; global midi instrument, calling instr 2.cc.nnn
  ; (c=channel, n=note number)
  note:i = notnum()                      ; get midi note number
  chn:i = midichn()                      ; get midi channel
  nstrnum:i = 2 + chn/100 + note/100000  ; make fractional instr number
  ; -- call with indefinite duration
  event_i "i", nstrnum, 0, -1, chn, note
  end:k = release()  ; get a "1" if instrument is turned off
  if end == 1 then
    event("i", -nstrnum, 0, 1)  ; then turn this instance off
  endif
endin

instr 2
  chn:i  = int(frac(p1)*100)
  note:i = round(frac(frac(p1)*100)*1000)
  prints(  "instr %f: ichn = %f, inote = %f\n", p1, chn, note)
  printks( "instr %f playing!%n", 1, p1)
endin

</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>
;Example by Joachim Heintz, using code of Victor Lazzarini
