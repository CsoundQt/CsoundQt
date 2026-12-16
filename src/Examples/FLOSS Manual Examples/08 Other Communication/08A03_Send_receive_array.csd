<CsoundSynthesizer>
<CsOptions>
-m 128
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

giPortHandle OSCinit 47120

instr Send
  sendTrigger:k = init(0)
  array:k[] = [1, 2, 3, 4, 5, 6, 7]
  if metro(1) == 1 then
    sendTrigger += 1
    array *= 2
  endif
  OSCsend sendTrigger, "", 47120, "/exmp_3/array", "A", array
endin

instr Receive
  receiveArray:k[] = init(7)
  kGotIt OSClisten giPortHandle, "/exmp_3/array", "A", receiveArray
  if kGotIt == 1 then
    printarray(receiveArray)
  endif
endin

</CsInstruments>
<CsScore>
i "Receive" 0 3
i "Send" 0 3
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
