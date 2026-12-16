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
  sendTrigger:k = 1
  floatmsg:k = 1.23456789
  strmsg:S = "bla bla"
  oscsend(sendTrigger, "", 47120, "/exmp_2/more", "fs", floatmsg, strmsg)
endin

instr Receive
  receiveFloat:k  = init(0)
  receiveString:S = ""
  if osclisten(giPortHandle, "/exmp_2/more", "fs", 
               receiveFloat, receiveString) == 1 then
    println("receiveFloat = %f\nreceiveString = '%s'\n", 
            receiveFloat, receiveString)
  endif
endin

</CsInstruments>
<CsScore>
i "Receive" 0 3 ;start listening process first
i "Send" 1 1    ;then after one second send message
</CsScore>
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
 <zoom>100</zoom>
</bsbPanel>
