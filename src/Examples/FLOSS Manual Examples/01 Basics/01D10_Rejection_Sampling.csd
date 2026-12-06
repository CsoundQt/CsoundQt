<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 10
nchnls = 1
0dbfs = 1

; random number generator to a given density function
; kout  random number; k_minimum,k_maximum,i_fn for a density function

opcode rand_density, k, kki
  min:k, max:k, fn:i xin
loop:
  rnd1:k = random(0, 1)
  rnd2:k = random(0, 1)
  k2 = table(rnd1, fn, 1)
  if rnd2 > k2 kgoto loop
  xout(min+rnd1*(max-min))
endop

; random number generator to a given probability function
; kout  random number
; in: i_nr number of possible values
; i_fn1 function for random values
; i_fn2 probability functionExponential: Generate a uniformly distributed
; number between 0 and 1 and take its natural logarithm.

opcode rand_probability, k, iii
  nr:i, fn1:i, fn2:i xin
loop:
  rnd1:k = random(0, nr)
  rnd2:k = random(0, 1)
  k2 = table(int(rnd1), fn2, 0)
  if rnd2 > k2 kgoto loop
  kout = table(rnd1, fn1, 0)
  xout(kout)
endop

instr 1
  rnd:k = rand_density(400, 800, 2)
  aout  = poscil(.1, rnd, 1)
  out(aout)
endin

instr 2
  rnd:k = rand_probability(p4, p5, p6)
  aout  = poscil(.1, rnd, 1)
  out(aout)
endin

</CsInstruments>
<CsScore>
;sine
f1 0 32768 10 1
;density function
f2 0 1024 6 1 112 0 800 0 112 1
;random values and their relative probability (two dice)
f3 0 16 -2 2 3 4 5 6 7 8 9 10 11 12
f4 0 16  2 1 2 3 4 5 6 5 4  3  2  1
;random values and their relative probability
f5 0 8 -2 400 500 600 800
f6 0 8  2 .3  .8  .3  .1

i1 0 10
i2 0 10 4 5 6
</CsScore>
</CsoundSynthesizer>
;example by martin neukom
