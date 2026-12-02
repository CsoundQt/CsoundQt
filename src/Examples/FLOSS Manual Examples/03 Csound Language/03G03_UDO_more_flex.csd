<CsoundSynthesizer>
<CsOptions>
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

giSine = ftgen(0, 0, 2^10, 10, 1)
seed(0)

opcode FiltFb(aSnd:a):a
  aDel = init(0)                           ; initialize delay signal
  iFb = .7                                 ; feedback multiplier
  kdB = randomi(-18, -6, .4)               ; random movement between -18 and -6
  aSnd = aSnd * ampdb(kdB)                 ; applied as dB to noise
  kFiltFq = randomi(100, 1000, 1)          ; random movement between 100 and 1000
  aFilt = reson(aSnd, kFiltFq, kFiltFq/5)  ; applied as filter center frequency
  aFilt = balance(aFilt, aSnd)             ; bring aFilt to the volume of aSnd
  ; random movement between .1 and .8 as delay time
  aDelTm = randomi(.1, .8, .2)
  aDel   = vdelayx(aFilt + iFb*aDel, aDelTm, 1, 128)  ; variable delay
  ; two random movements between -12 and 0 (dB) ...
  kdbFilt = randomi(-12, 0, 1)
  ; ... for the filtered and the delayed signal
  kdbDel = randomi(-12, 0, 1)
  aOut   = aFilt*ampdb(kdbFilt) + aDel*ampdb(kdbDel)  ; mix it
  xout(aOut)
endop

instr 1  ; white noise input
  aSnd = rand(.2)
  aOut = FiltFb(aSnd)
  out(aOut, aOut)
endin

instr 2        ; live audio input
  aSnd inch 1  ; input from channel 1
  aOut = FiltFb(aSnd)
  out(aOut, aOut)
endin

</CsInstruments>
<CsScore>
i 1 0 60 ;change to i 2 for live audio input
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
