<CsoundSynthesizer>
<CsInstruments>

seed(0)

wave@global:i = ftgen(0, 0, 2^10, 10, 1, 0, 1/4, 0, 1/16, 0, 1/64, 0, 1/256, 0, 1/1024)

instr 1  ; an instrument with no 'humanising'
  note:i = p4
  env:a  = linen(0.1, 0.01, p3, 0.01)
  sig:a  = poscil(env, cpsmidinn(note), wave)
  out(sig, sig)
endin

instr 2  ; an instrument with 'humanising'
  note:i = p4

  ; generate some i-time 'static' random paramters
  rndAmp:i = random(-3, 3)  ; amp. will be offset by a random number of decibels
  rndNte:i = random(-5, 5)  ; note will be offset by a random number of cents

  ; generate some k-rate random functions
  ampWob:k = rspline(-1, 1, 1, 10)    ; amplitude 'wobble' (in decibels)
  nteWob:k = rspline(-5, 5, 0.3, 10)  ; note 'wobble' (in cents)

  ; calculate final note function (in CPS)
  cps:k = cpsmidinn(note+(rndNte*0.01)+(nteWob*0.01))

  ; amplitude envelope (randomisation of attack time)
  env:a = linen(0.1*ampdb(rndAmp+ampWob), 0.01+rnd(0.03), p3, 0.01)
  sig:a = poscil(env, cps, wave)
  out(sig, sig)
endin

</CsInstruments>
<CsScore>
t 0 80
#define SCORE(i) #
i $i 0 1   60
i .  + 2.5 69
i .  + 0.5 67
i .  + 0.5 65
i .  + 0.5 64
i .  + 3   62
i .  + 1   62
i .  + 2.5 70
i .  + 0.5 69
i .  + 0.5 67
i .  + 0.5 65
i .  + 3   64 #
$SCORE(1)  ; play melody without humanising
b 17
$SCORE(2)  ; play melody with humanising
e
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy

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
