<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

giPch = ftgen(0, 0, 4, -2, 7.09, 8.04, 8.03, 8.04)
seed(0)  ; random seed different each time

instr 1       ; master instrument with event pool
  itimes = 7  ; number of events to produce
  icnt   = 0  ; counter
  istart = 0
  Slines = ""
loop:                          ; start of the i-time loop
  idur    = random(1, 2.9999)  ; duration of each note:
  idur    = int(idur)          ; either 1 or 2
  itabndx = random(0, 3.9999)  ; index for the giPch table:
  itabndx = int(itabndx)       ; 0-3
  ; random pitch value from the table
  ipch  = table(itabndx, giPch)
  Sline = sprintf("i 2 %d %d %.2f\n", istart, idur, ipch)  ; new scoreline
  ; append to previous scorelines
  Slines = strcat(Slines, Sline)
  ; recalculate start for next scoreline
  istart = istart + idur
  loop_lt icnt, 1, itimes, loop  ; end of the i-time loop
  puts(Slines, 1)                ; print the scorelines
  scoreline_i Slines             ; execute them
  ; calculate the total duration
  iend = istart + idur
  ; set p3 to the sum of all durations
  p3 = iend
  print(p3)  ; print it
endin

instr 2  ; plays the notes
  asig = pluck(.2, cpspch(p4), cpspch(p4), 0, 1)
  aenv = transeg(1, p3, 0, 0)
  out(asig*aenv, asig*aenv)
endin

</CsInstruments>
<CsScore>
i 1 0 1 ;p3 is automatically set to the total duration
e
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
