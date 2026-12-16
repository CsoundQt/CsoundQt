<CsoundSynthesizer>
<CsOptions>
-i adc -o dac -m128
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

/****** UDO definitions ******/
opcode createBuffer, i, i
  len:i xin
  ft:i = ftgen(0, 0, len*sr, 2, 0)
  xout(ft)
endop
opcode recordBuffer, 0, aik
  ain, ft:i, rec:k xin
  setksmps(1)      ; k=a here in this UDO
  ndx:k = init(0)  ; initialize index
  if rec == 1 then
    tablew(ain, a(ndx), ft)
    ndx = (ndx+1) % ftlen(ft)
  endif
endop
opcode keyPressed, k, kki
  key:k, down:k, ascii:i xin
  prev:k = init(0)  ; previous key value
  kOut   = (key == ascii || (key == -1 && prev == ascii) ? 1 : 0)
  prev   = (key > 0 ? key : prev)
  prev   = (prev == key && down == 0 ? 0 : prev)
  xout(kOut)
endop
opcode playBuffer, a, ik
  ft:i, play:k xin
  setksmps(1)      ; k=a here in this UDO
  ndx:k = init(0)  ; initialize index
  if play == 1 then
    read:a = table(a(ndx), ft)
    ndx    = (ndx+1) % ftlen(ft)
  endif
endop


instr RecPlay
  buffer:i = createBuffer(3)  ; buffer for 3 seconds of recording
  key:k, down:k sensekey
  recordBuffer(inch(1), buffer, keyPressed(key, down, 114))
  out(playBuffer(buffer, keyPressed(key, down, 112)))
endin

</CsInstruments>
<CsScore>
i 1 0 1000
</CsScore>
</CsoundSynthesizer>
;example written by joachim heintz
