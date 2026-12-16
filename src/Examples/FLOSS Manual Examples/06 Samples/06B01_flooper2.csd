<CsoundSynthesizer>
<CsOptions>
-odac ; activate real-time audio
--env:SSDIR+=../../SourceMaterials
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 32
nchnls = 2
0dbfs = 1

; Store audio in ram using gen01 function table
soundFile@global:i = ftgen(0, 0, 0, 1, "loop.wav", 0, 0, 0)


instr 1                            ; play audio from function table using flooper2 opcode
  amp:k = 1                        ; amplitude
  pitch:k = p4                     ; pitch/speed
  loopStart:k = 0                  ; point where looping begins (in seconds)
  loopEnd:k = nsamp(soundFile)/sr  ; loop end (end of file)
  crossFade:k = 0                  ; cross-fade time
  ; read audio from the function table using the flooper2 opcode
  sig:a = flooper2(amp, pitch, loopStart, loopEnd, crossFade, soundFile)
  out(sig, sig)  ; send audio to output
endin

</CsInstruments>
<CsScore>
; p4 = pitch
; (sound file duration is 4.224)
i 1 0 [4.224*2] 1
i 1 + [4.224*2] 0.5
i 1 + [4.224*1] 2
e
</CsScore>
</CsoundSynthesizer>
; example written by Iain McCurdy

<bsbPanel units="pt">
 <label>Widgets</label>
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
