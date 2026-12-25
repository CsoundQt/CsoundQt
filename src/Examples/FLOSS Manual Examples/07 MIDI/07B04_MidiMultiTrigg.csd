<CsoundSynthesizer>
<CsOptions>
-Ma
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 1
0dbfs = 1

; assign all incoming midi to instr 1
massign(0, 1)
instrs@global:i = ftgen(0, 0, -5, -2, 2, 3, 4, 10, 100)  ; instruments to be triggered

opcode MidiTrig, 0, io
  ; triggers the first inum instruments in the function table ifn by a midi event
  ; with fractional numbers containing channel and note number information

  ; -- if inum=0 or not given, all instrument numbers in ifn are triggered
  fn:i, num:i xin
  num = (num == 0 ? ftlen(fn) : num)
  note:i = notnum()
  chn:i = midichn()
  iturnon = 0
turnon:
  iinstrnum tab_i iturnon, fn
  if iinstrnum > 0 then
    fracnum:i = iinstrnum + chn/100 + note/100000
    event_i "i", fracnum, 0, -1
  endif
  loop_lt iturnon, 1, num, turnon
  end:k = release()
  if end == 1 then
    kturnoff = 0
turnoff:
    instrnum:k = tab(kturnoff, fn)
    if instrnum > 0 then
      fracnum2:k = instrnum + chn/100 + note/100000
      event("i", -fracnum2, 0, 1)
      loop_lt kturnoff, 1, num, turnoff
    endif
  endif
endop

instr 1  ; global midi instrument
  ; -- trigger the first two instruments in the giInstrs table
  MidiTrig(instrs, 2)
endin

instr 2
  chn:i  = int(frac(p1)*100)
  note:i = round(frac(frac(p1)*100)*1000)
  prints(  "instr %f: ichn = %f, inote = %f\n", p1, chn, note)
  printks( "instr %f playing!%n", 1, p1)
endin

instr 3
  chn:i  = int(frac(p1)*100)
  note:i = round(frac(frac(p1)*100)*1000)
  prints(  "instr %f: ichn = %f, inote = %f\n", p1, chn, note)
  printks( "instr %f playing!%n", 1, p1)
endin

</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>
;Example by Joachim Heintz, using code of Victor Lazzarini
