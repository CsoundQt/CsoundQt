<CsoundSynthesizer>
<CsOptions>
-odac -m0
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1
seed(0)


; ****Possible durations as array****
durs@global:i[]  = array(3/2, 1, 2/3, 1/2, 1/3, 1/4)
lenDurs@global:i = lenarray(durs)

; ****Possible pitches as array****
; initialize array with 31 steps
scale@global:i[]  = init(31)
lenScale@global:i = lenarray(scale)
; iterate to fill from 65 hz onwards
iStart = 65
iDenom = 3  ; start with 3/2
iCnt   = 0
until iCnt = lenScale do
  scale[iCnt] = iStart
  iStart = iStart * iDenom / (iDenom-1)
  iDenom += 1  ; next proportion is 4/3 etc
  iCnt   += 1
  enduntil

  ; ****Sequence of units as array****
  sequence@global:i[] = array(0, 1.2, 1.4, 2.2, 2.4, 3.2, 3.6)
  seqIndx@global:i    = 0  ; startindex

  ; ****Udo definitions****
opcode linrnd_low, i, iii
  ; linear random with precedence of lower values
  min:i, max:i, maxCount:i xin
  ; set counter and initial (absurd) result
  count:i = 0
  rnd:i   = max
  ; loop and reset iRnd
  until count == maxCount do
    uniRnd:i = random(min, max)
    rnd:i    = uniRnd < rnd ? uniRnd : rnd
    count += 1
    enduntil
    xout(rnd)
endop

opcode linrnd_high, i, iii
  ; linear random with precedence of higher values
  min:i, max:i, maxCount:i xin
  ; set counter and initial (absurd) result
  count:i = 0
  rnd:i   = min
  ; loop and reset iRnd
  until count == maxCount do
    uniRnd:i = random(min, max)
    rnd:i    = uniRnd > rnd ? uniRnd : rnd
    count += 1
    enduntil
    xout(rnd)
endop

opcode trirnd, i, iii
  min:i, max:i, maxCount:i xin
  ; set a counter and accumulator
  count:i = 0
  accum:i = 0
  ; perform loop and accumulate
  until count == maxCount do
    uniRnd:i = random(min, max)
    accum += uniRnd
    count += 1
    enduntil
    ; get the mean and output
    rnd:i = accum / maxCount
    xout(rnd)
endop

; ****One instrument to perform all distributions****
; 0 = uniform, 1 = linrnd_low, 2 = linrnd_high, 3 = trirnd
; the fractional part denotes the number of units, e.g.
; 3.4 = triangular distribution with four sub-units

instr notes
  ; how many notes to be played
  howMany:i = p4
  ; by which distribution with how many units
  which:i   = sequence[seqIndx]
  distrib:i = int(which)
  units:i   = round(frac(which) * 10)

  ; trigger as many instances of instr play as needed
  thisNote:i = 0
  start:i    = 0
  print:i    = 1

  ; for each note to be played
  until thisNote == howMany do

    ; calculate iMidiPch and iDur depending on type
    if distrib == 0 then
      printf_i "%s", print, "... uniform distribution:\n"
      printf_i "%s", print, "EQUAL LIKELINESS OF ALL PITCHES AND DURATIONS\n"
      scaleIndx:i = random(0, lenScale-.0001)  ; midi note
      durIndx:i   = random(0, lenDurs-.0001)   ; duration
    elseif distrib == 1 then
      printf_i "... linear low distribution with %d units:\n", print, units
      printf_i "%s", print, "LOWER NOTES AND LONGER DURATIONS PREFERRED\n"
      scaleIndx:i = linrnd_low(0, lenScale-.0001, units)
      durIndx:i   = linrnd_low(0, lenDurs-.0001, units)
    elseif distrib == 2 then
      printf_i "... linear high distribution with %d units:\n", print, units
      printf_i "%s", print, "HIGHER NOTES AND SHORTER DURATIONS PREFERRED\n"
      scaleIndx:i = linrnd_high(0, lenScale-.0001, units)
      durIndx:i   = linrnd_high(0, lenDurs-.0001, units)
    else
      printf_i "... triangular distribution with %d units:\n", print, units
      printf_i "%s", print, "MEDIUM NOTES AND DURATIONS PREFERRED\n"
      scaleIndx:i = trirnd(0, lenScale-.0001, units)
      durIndx:i   = trirnd(0, lenDurs-.0001, units)
    endif

    ; call subinstrument to play note
    dur:i = durs[int(durIndx)]
    pch:i = scale[int(scaleIndx)]
    event_i "i", "play", start, dur, pch

    ; increase start time and counter
    start    += dur
    thisNote += 1
    ; avoid continuous printing
    print:i = 0
    enduntil

    ; reset the duration of this instr to make all events happen
    p3 = start + 2

    ; increase index for sequence
    seqIndx += 1
    ; call instr again if sequence has not been ended
    if seqIndx < lenarray(sequence) then
      event_i "i", "notes", p3, 1, howMany
      ; or exit
    else
      event_i "i", "exit", p3, 1
    endif
endin


; ****Instruments to play the sounds and exit csound****
instr play
  ; increase duration in random range
  dur:i = random(p3*2, p3*5)
  p3    = dur
  ; get frequency
  freq:i = p4
  ; generate note with karplus-strong algorithm
  aPluck = pluck(.2, freq, freq, 0, 1)
  aPluck = linen(aPluck, 0, p3, p3)
  ; filter
  filter:a = mode(aPluck, freq, .1)
  ; mix aPluck and aFilter according to freq
  ; (high notes will be filtered more)
  mix:a = ntrpol(aPluck, filter, freq, 65, 65*16)
  ; panning also according to freq
  ; (low = left, high = right)
  pan:i = (freq-65) / (65*16)
  aL, aR pan2 mix, pan
  out(aL, aR)
endin

instr exit
  exitnow()
endin
</CsInstruments>
<CsScore>
i "notes" 0 1 23 ;set number of notes per instr here
e 99999 ;make possible to perform long (exit will be automatically)
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
