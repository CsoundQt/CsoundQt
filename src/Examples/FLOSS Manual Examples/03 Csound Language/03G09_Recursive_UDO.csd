<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

opcode Recursion(ifreq:i, inparts:i, istart:p):a
  ; input: frequency, number of partials, first partial (default=1)
  ; decreasing amplitudes for higher partials
  iamp = 1/inparts/istart
  if istart < inparts then                       ; if inparts have not yet reached
    acall = Recursion(ifreq, inparts, istart+1)  ; call another instance of this UDO
  endif
  aout = oscils(iamp, ifreq*istart, 0)  ; execute this partial
  aout = aout + acall                   ; add the audio signals
  xout(aout)
endop

instr 1
  amix = Recursion(400, 8)  ; 8 partials with a base frequency of 400 Hz
  aout = linen(amix, .01, p3, .1)
  out(aout, aout)
endin

</CsInstruments>
<CsScore>
i 1 0 1
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
