<CsoundSynthesizer>
<CsOptions>
-m 128
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

oschandler@global:i = oscinit(47120)

instr Send
  sendTrigger:k = 1
  sendValue:k   = 17
  oscsend(sendTrigger, "", 47120, "/exmp_1/int", "i", sendValue)
endin

instr Receive
  receiveValue:k = init(0)
  gotit:k = osclisten(oschandler, "/exmp_1/int", "i", receiveValue)
  if gotit == 1 then
    println("Message Received for '%s' at time %f: received value = %d\n",
            "/exmp_1/int", times:k(), receiveValue)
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
