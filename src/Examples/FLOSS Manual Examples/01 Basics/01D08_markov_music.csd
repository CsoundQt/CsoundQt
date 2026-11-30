<CsoundSynthesizer>
<CsOptions>
-m128
</CsOptions>
<CsInstruments>

seed 0

; ****User defined opcodes for markov chains****
opcode Markov, i, i[][]i
  iMarkovTable[][], iPrevEl xin
  iRandom = random(0, 1)
  iNextEl = 0
  iAccum  = iMarkovTable[iPrevEl][iNextEl]
  while iAccum < iRandom do
    iNextEl += 1
    iAccum  += iMarkovTable[iPrevEl][iNextEl]
  od
  xout iNextEl
endop

opcode Markovk, k, k[][]k
  kMarkovTable[][], kPrevEl xin
  kRandom = random(0, 1)
  kNextEl = 0
  kAccum  = kMarkovTable[kPrevEl][kNextEl]
  while kAccum < kRandom do
    kNextEl += 1
    kAccum  += kMarkovTable[kPrevEl][kNextEl]
  od
  xout kNextEl
endop

; ****Definitions for notes****
; notes as proportions and a base frequency
giNotes[] = array(1, 9/8, 6/5, 5/4, 4/3, 3/2, 5/3)
giBasFreq = 330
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
gkDurs[] = array(1, 1/2, 1/3)
; probability of durations as markov matrix:
; first -> anything
; second -> mostly self
; third -> mostly second
gkProbDurs[][] = init(3, 3)
gkProbDurs = [1/3, 1/3, 1/3,
              0.2, 0.6, 0.3,
              0.1, 0.5, 0.4]

; ****Set first note and duration for markov process****
giPrevNote = init(1)
gkPrevDur  = init(1)

; ****Instrument for durations****
instr trigger_note
  if metro(1/gkDurs[gkPrevDur]) == 1 then
    schedulek select_note, 0, 1
    gkPrevDur = Markovk(gkProbDurs, gkPrevDur)
  endif
endin

; ****Instrument for pitches****
instr select_note
  ; choose next note according to markov matrix and previous note
  ; and write it to the global variable for (next) previous note
  giPrevNote = Markov(giProbNotes, giPrevNote)
  ; call instr to play this note
  schedule play_note, 0, 2, giPrevNote
  turnoff
endin

; ****Instrument to perform one note****
instr play_note
  ; get note as index in ginotes array and calculate frequency
  iNote = p4
  iFreq = giBasFreq * giNotes[iNote]
  ; random choice for mode filter quality and panning
  iQ   = random(10, 200)
  iPan = random(0.1, .9)
  ; generate tone and put out
  aImp = mpulse(1, p3)
  aOut = mode(aImp, iFreq, iQ)
  aL, aR pan2 aOut, iPan
  out(aL, aR)
endin

schedule trigger_note, 0, 100

</CsInstruments>
</CsoundSynthesizer>

;example by joachim heintz
<bsbPanel>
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
