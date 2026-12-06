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

; ****Sequence of units as array****/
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
  ; set min and max duration
  minDur:i = .1
  maxDur:i = 2
  ; set min and max pitch
  minPch:i = 36
  maxPch:i = 84

  ; trigger as many instances of instr play as needed
  thisNote:i = 0
  start:i    = 0
  print:i    = 1

  ; for each note to be played
  until thisNote == howMany do

    ; calculate iMidiPch and iDur depending on type
    if distrib == 0 then
      printf_i "%s", print, "... uniform distribution:\n"
      printf_i "%s", print, "EQUAL LIKELIHOOD OF ALL PITCHES AND DURATIONS\n"
      midiPch:i = random(minPch, maxPch)  ; midi note
      dur:i = random(minDur, maxDur)      ; duration
    elseif distrib == 1 then
      printf_i "... linear low distribution with %d units:\n", print, units
      printf_i "%s", print, "LOWER NOTES AND LONGER DURATIONS PREFERRED\n"
      midiPch:i = linrnd_low(minPch, maxPch, units)
      dur:i = linrnd_high(minDur, maxDur, units)
    elseif distrib == 2 then
      printf_i "... linear high distribution with %d units:\n", print, units
      printf_i "%s", print, "HIGHER NOTES AND SHORTER DURATIONS PREFERRED\n"
      midiPch:i = linrnd_high(minPch, maxPch, units)
      dur:i = linrnd_low(minDur, maxDur, units)
    else
      printf_i "... triangular distribution with %d units:\n", print, units
      printf_i "%s", print, "MEDIUM NOTES AND DURATIONS PREFERRED\n"
      midiPch:i = trirnd(minPch, maxPch, units)
      dur:i = trirnd(minDur, maxDur, units)
    endif

    ; call subinstrument to play note
    event_i "i", "play", start, dur, int(midiPch)

    ; increase start tim and counter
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
  dur:i = random(p3, p3*1.5)
  p3    = dur
  ; get midi note and convert to frequency
  midiNote:i = p4
  freq:i = cpsmidinn(midiNote)
  ; generate note with karplus-strong algorithm
  aPluck = pluck(.2, freq, freq, 0, 1)
  aPluck = linen(aPluck, 0, p3, p3)
  ; filter
  filter:a = mode(aPluck, freq, .1)
  ; mix aPluck and aFilter according to MidiNote
  ; (high notes will be filtered more)
  mix:a = ntrpol(aPluck, filter, midiNote, 36, 84)
  ; panning also according to MidiNote
  ; (low = left, high = right)
  pan:i = (midiNote-36) / 48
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
