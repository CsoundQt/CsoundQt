/* Getting started.. File Output

Now we are going to write an audiofile to hardisk. 

The easiest way, is pressing the red "Record" button in the toolbar

But when automating the process (eg. for sound-installations), it is useful 
to trigger the process from csound and give each recorded file a unique name. 
In this case date and time fits best.

The date information is stored into a stringvariable. This string becomes 
included into the file name. 

Make sure you save this file first to a known location, as the audio file 
will be created in the same directory as the running file

*/

<CsoundSynthesizer>
<CsInstruments>

instr 1
  ; generate a testtone
  amp:i  = 0.5
  freq:k = line(p4, 3, p5)
  sig:a  = poscil3(amp, freq)
  out(sig)
  
  ; prepare writing the audiofile with it's unique name
  today:S = dates(-1)  ; Returns date and time as a string but including the weekday
  
  ; extract useful information from the string
  time:S   = strsub(today, 10, 19)  ; cut the time information
  hour:S   = strsub(time, 1, 3)
  minute:S = strsub(time, 4, 6)
  sec:S    = strsub(time, 7, 9)
  year:S   = strsub(today, 19, 24)  ; cut the year information
  day:i    = strtol(strsub(today, 8, 10))   ; cut the day information
  month:S  = strsub(today, 4, 7)    ; cut the month information
  
  ; create a unique filename as stringvariable
  fileName:S = sprintf("%s-%s-%02d-%s_%s_%s-sweep.wav", year, month, day, hour, minute, sec)
  fout(fileName, 15, sig)  ; write the audio-file to disk as wav-float32
endin

instr end
  Sfiles[] = directory(".", ".wav")
  prints("Generated files: ")
  printarray(Sfiles)
  turnoff
endin

</CsInstruments>
<CsScore>
i 1 0 1 200 500
i 1 3 1 1000 800
i 1 5 1 500 700
i "end" 7 0.01
e
</CsScore>
</CsoundSynthesizer>
; written by Alex Hofmann (Mar. 2010) - Incontri HMT-Hannover 
; modernized 2026
<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>0</x>
 <y>0</y>
 <width>217</width>
 <height>80</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#ffffff</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>137</x>
  <y>55</y>
  <width>80</width>
  <height>25</height>
  <uuid>{31b59d0f-c6d7-4353-b51e-78dec450ad9f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Nothing here...</label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#000000</color>
  <bgcolor mode="nobackground">#ffffff</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>noborder</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
