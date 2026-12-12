<CsoundSynthesizer>
<CsOptions>
-odac
</CsOptions>
<CsInstruments>

nchnls = 1
0dbfs  = 1

; random frequency
instr 1
  x:k    = random(-p6, p6)
  freq:k = p5*2^x
  aout   = oscil(p4, freq, 1)
  out(aout)
endin

; random change of frequency
instr 2
  x:k    = init(.5)
  freq:k = p5*2^x
  v:k    = random(-p6, p6)
  v:k    = v*(1 - p7)
  x:k    = x + v
  aout   = oscil(p4, freq, 1)
  out(aout)
endin

; random change of change of frequency
instr 3
  v:k    = init(0)
  x:k    = init(.5)
  freq:k = p5*2^x
  a:k    = random(-p7, p7)
  v:k    = v + a
  v:k    = v*(1 - p8)
  x:k    = x + v
  v:k    = (x < -p6 || x > p6?-v : v)
  aout   = oscili(p4, freq, 1)
  out(aout)

endin

</CsInstruments>
<CsScore>

f1 0 32768 10 1
; i1    p4      p5      p6
; i2    p4      p5      p6      p7
;       amp     c_fr    rand    damp
; i2 0 20       .1      600     0.01    0.001
;       amp     c_fr    d_fr    rand    damp
;       amp     c_fr    rand
; i1 0 20       .1      600     0.5
; i3    p4      p5      p6      p7      p8
i3 0 20         .1      600     1       0.001   0.001
</CsScore>
</CsoundSynthesizer>
;example by martin neukom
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
