<CsoundSynthesizer>
<CsOptions>
-m128
</CsOptions>
<CsInstruments>

seed(0)

; ****User defined opcodes for markov chains****
opcode Markov, i, i[][]i
  iMarkovTable[][], prevEl:i xin
  iRandom  = random(0, 1)
  nextEl:i = 0
  accum:i  = iMarkovTable[prevEl][nextEl]
  while accum < iRandom do
    nextEl += 1
    accum  += iMarkovTable[prevEl][nextEl]
  od
  xout(nextEl)
endop

opcode Markovk, k, k[][]k
  kMarkovTable[][], prevEl:k xin
  kRandom  = random(0, 1)
  nextEl:k = 0
  accum:k  = kMarkovTable[prevEl][nextEl]
  while accum < kRandom do
    nextEl += 1
    accum  += kMarkovTable[prevEl][nextEl]
  od
  xout(nextEl)
endop

; ****Definitions for notes****
; notes as proportions and a base frequency
notes@global:i[] = array(1, 9/8, 6/5, 5/4, 4/3, 3/2, 5/3)
basFreq@global:i = 330
; probability of notes as markov matrix:
; first -> only to third and fourth
; second -> anywhere without self
; third -> strong probability for repetitions
; fourth -> idem
; fifth -> anywhere without third and fourth
; sixth -> mostly to seventh
; seventh -> mostly to sixth
giProbNotes[][] = init(7, 7)
giProbNotes = fillarray(0.0, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0,
  0.2, 0.0, 0.2, 0.2, 0.2, 0.1, 0.1,
  0.1, 0.1, 0.5, 0.1, 0.1, 0.1, 0.0,
  0.0, 0.1, 0.1, 0.5, 0.1, 0.1, 0.1,
  0.2, 0.2, 0.0, 0.0, 0.2, 0.2, 0.2,
  0.1, 0.1, 0.0, 0.0, 0.1, 0.1, 0.6,
  0.1, 0.1, 0.0, 0.0, 0.1, 0.6, 0.1)

; ****Definitions for durations****
; possible durations
durs@global:k[] = array(1, 1/2, 1/3)
; probability of durations as markov matrix:
; first -> anything
; second -> mostly self
; third -> mostly second
gkProbDurs[][] = init(3, 3)
gkProbDurs = [1/3, 1/3, 1/3,
              0.2, 0.6, 0.3,
              0.1, 0.5, 0.4]

; ****Set first note and duration for markov process****
prevNote@global:i = init(1)
prevDur@global:k  = init(1)

; ****Instrument for durations****
instr trigger_note
  if metro(1/durs[prevDur]) == 1 then
    schedulek(select_note, 0, 1)
    prevDur = Markovk(gkProbDurs, prevDur)
  endif
endin

; ****Instrument for pitches****
instr select_note
  ; choose next note according to markov matrix and previous note
  ; and write it to the global variable for (next) previous note
  prevNote = Markov(giProbNotes, prevNote)
  ; call instr to play this note
  schedule play_note, 0, 2, prevNote
  turnoff()
endin

; ****Instrument to perform one note****
instr play_note
  ; get note as index in ginotes array and calculate frequency
  note:i = p4
  freq:i = basFreq * notes[note]
  ; random choice for mode filter quality and panning
  q:i   = random(10, 200)
  pan:i = random(0.1, .9)
  ; generate tone and put out
  imp:a = mpulse(1, p3)
  aOut  = mode(imp, freq, q)
  l:a, r:a pan2 aOut, pan
  out(l, r)
endin

schedule trigger_note, 0, 100

</CsInstruments>
</CsoundSynthesizer>

;example by joachim heintz

<bsbPanel units="pt">
 <label/>
 <objectName/>
 <x>100</x>
 <y>100</y>
 <width>320</width>
 <height>240</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#353535</bgcolor>
 <foreground>#f0f0f0</foreground>
</bsbPanel>
