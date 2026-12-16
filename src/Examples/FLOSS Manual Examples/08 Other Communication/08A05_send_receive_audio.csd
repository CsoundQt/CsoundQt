<CsoundSynthesizer>
<CsOptions>
-m 128
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 128
nchnls = 2
0dbfs = 1

giPortHandle OSCinit 47120

instr Send
  sendTrigger:k = init(1)
  send:a = poscil(.2, 400)
  OSCsend sendTrigger, "", 47120, "/exmp_5/audio", "a", send
  sendTrigger += 1
endin

instr Receive
  receive:a = init(0)
  kGotIt OSClisten giPortHandle, "/exmp_5/audio", "a", receive
  out(receive, receive)
endin

</CsInstruments>
<CsScore>
i "Receive" 1 3
i "Send" 0 5
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
