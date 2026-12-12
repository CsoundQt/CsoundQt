<CsoundSynthesizer>
<CsInstruments>
sr = 44100
ksmps = 4410  ; very high because of printing
nchnls = 2
0dbfs = 1

; global scalar variables should be inititalized in the header

giMyVar = init(0)
mykvar@global:k = init(0)

instr 1
  ; global i-variable
  giMyVar = giMyVar + 1
  print(giMyVar)
  ; global k-variable
  mykvar = mykvar + 1
  printk(0, mykvar)
  ; global S-variable updated just at init-time
  gSMyVar1 = sprintf("This string is updated just at init-time: mykvar = %d\n", i(mykvar))
  printf("%s", mykvar, gSMyVar1)
  ; global S-variable updated at each control-cycle
  gSMyVar2 = sprintfk("This string is updated at k-time: mykvar = %d\n", mykvar)
  printf("%s", mykvar, gSMyVar2)
endin

instr 2
  ; global i-variable, gets value from instr 1
  giMyVar = giMyVar + 1
  print(giMyVar)
  ; global k-variable, gets value from instr 1
  mykvar = mykvar + 1
  printk(0, mykvar)
  ; global S-variable updated just at init-time, gets value from instr 1
  printf("Instr 1 tells: '%s'\n", mykvar, gSMyVar1)
  ; global S-variable updated at each control-cycle, gets value from instr 1
  printf("Instr 1 tells: '%s'\n\n", mykvar, gSMyVar2)
endin

</CsInstruments>
<CsScore>
i 1 0 .3
i 2 0 .3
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
</bsbPanel>
