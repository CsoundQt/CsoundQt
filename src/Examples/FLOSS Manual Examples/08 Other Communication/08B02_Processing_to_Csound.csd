<CsoundSynthesizer>
<CsOptions>
-o dac
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 8
nchnls = 1
0dbfs = 1

; handle used to reference osc stream
gihandle OSCinit 12001

instr 1
  ; initialise variable used for analog values
  ana0@global:k = init(0)
  ; read in OSC channel '/analog/0'
  gktrigana0 OSClisten gihandle, "/analog/0", "i", ana0
  ; print changed values to terminal
  printk2(ana0)
endin

</CsInstruments>
<CsScore>
i 1 0 3600
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
