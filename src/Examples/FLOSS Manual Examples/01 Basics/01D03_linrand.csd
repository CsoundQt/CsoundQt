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

; ****Define opcodes for linear distribution****

opcode linrnd_low, i, ii
  ; linear random with precedence of lower values
  min:i, max:i xin
  ; generate two random values with the random opcode
  one:i = random(min, max)
  two:i = random(min, max)
  ; compare and get the lower one
  rnd:i = one < two ? one : two
  xout(rnd)
endop

opcode linrnd_high, i, ii
  ; linear random with precedence of higher values
  min:i, max:i xin
  ; generate two random values with the random opcode
  one:i = random(min, max)
  two:i = random(min, max)
  ; compare and get the higher one
  rnd:i = one > two ? one : two
  xout(rnd)
endop


; ****Instruments for the different distributions****

instr notes_uniform
  prints( "... instr notes_uniform playing:\n")
  prints( "EQUAL LIKELINESS OF ALL PITCHES AND DURATIONS\n")
  ; how many notes to be played
  howMany:i = p4
  ; trigger as many instances of instr play as needed
  thisNote:i = 0
  start:i    = 0
  until thisNote == howMany do
    midiPch:i = random(36, 84)  ; midi note
    dur:i = random(.5, 1)       ; duration
    event_i "i", "play", start, dur, int(midiPch)
    start    += dur  ; increase start
    thisNote += 1    ; increase counter
    enduntil
    ; reset the duration of this instr to make all events happen
    p3 = start + 2
    ; trigger next instrument two seconds after the last note
    event_i "i", "notes_linrnd_low", p3, 1, howMany
endin

instr notes_linrnd_low
  prints( "... instr notes_linrnd_low playing:\n")
  prints( "LOWER NOTES AND LONGER DURATIONS PREFERRED\n")
  howMany:i  = p4
  thisNote:i = 0
  start:i    = 0
  until thisNote == howMany do
    midiPch:i = linrnd_low(36, 84)  ; lower pitches preferred
    dur:i = linrnd_high(.5, 1)      ; longer durations preferred
    event_i "i", "play", start, dur, int(midiPch)
    start    += dur
    thisNote += 1
    enduntil
    ; reset the duration of this instr to make all events happen
    p3 = start + 2
    ; trigger next instrument two seconds after the last note
    event_i "i", "notes_linrnd_high", p3, 1, howMany
endin

instr notes_linrnd_high
  prints( "... instr notes_linrnd_high playing:\n")
  prints( "HIGHER NOTES AND SHORTER DURATIONS PREFERRED\n")
  howMany:i  = p4
  thisNote:i = 0
  start:i    = 0
  until thisNote == howMany do
    midiPch:i = linrnd_high(36, 84)  ; higher pitches preferred
    dur:i = linrnd_low(.3, 1.2)      ; shorter durations preferred
    event_i "i", "play", start, dur, int(midiPch)
    start    += dur
    thisNote += 1
    enduntil
    ; reset the duration of this instr to make all events happen
    p3 = start + 2
    ; call instr to exit csound
    event_i "i", "exit", p3+1, 1
endin


; ****Instruments to play the sounds and to exit csound****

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
i "notes_uniform" 0 1 23 ;set number of notes per instr here
;instruments linrnd_low and linrnd_high are triggered automatically
e 99999 ;make possible to perform long (exit will be automatically)
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
