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

table_1@global:i = ftgen(0, 0, 1024, 10, 1)
table_2@global:i = ftgen(0, 0, 1024, 10, 1, 1, 1, 1, 1)
table_3@global:i = ftgen(0, 0, 1024, 10, 1, .5, 3, .1)


instr Send
  sendTrigger:k = init(1)
  table:k = init(table_1)
  kTime = init(0)
  OSCsend sendTrigger, "", 47120, "/exmp_4/table", "G", table
  if timeinsts() >= kTime+1 then
    sendTrigger += 1
    table       += 1
    kTime = timeinsts()
  endif
endin

instr Receive
  receiveTable:i = ftgen(0, 0, 1024, 2, 0)
  kGotIt OSClisten giPortHandle, "/exmp_4/table", "G", receiveTable
  aOut = poscil(.2, 400, receiveTable)
  out(aOut, aOut)
endin

</CsInstruments>
<CsScore>
i "Receive" 0 3
i "Send" 0 3
</CsScore>
</CsoundSynthesizer>
;example by joachim heintz
