<CsoundSynthesizer>
<CsOptions>
-odac -dm0
</CsOptions>
<CsInstruments>
sr = 44100
ksmps = 8
nchnls = 1
0dbfs = 1

FLpanel "Record Gesture", 500, 90, 0, 0
record@global:k, hRecord@global:i FLbutton "Rec/Stop", 1, 0, 22, 100, 25, 5, 5, -1
play@global:k, hPlay@global:i FLbutton "Play", 1, 0, 22, 100, 25, 110, 5, -1
save@global:k, ihsave FLbutton "Save to HD", 1, 0, 21, 100, 25, 290, 5, 0, 4, 0, 0
load@global:k, ihload FLbutton "Load from HD", 1, 0, 21, 100, 25, 395, 5, 0, 5, 0, 0
val@global:k, hval@global:i FLslider "Control", 0, 1, 0, 23, -1, 490, 25, 5, 35
FLpanel_end
FLrun

data@global:i = ftgen(1, 0, 1048576, -2, 0)  ; Table for controller data.

opcode RecordController, 0, Ki
  val2:k, fn:i xin
  _:i = ftgen(1, 0, ftlen(fn), -2, 0)  ; erase table
  tableiw i(val2), 1, fn               ; write initial value at index 1.
  ; (Index 0 will be used be storing the complete gesture duration.)
  ndx:k = init(2)      ; Initialise index
  kTime = timeinsts()  ; time since this instrument started in seconds
  ; Write a data event only when the input value changes
  if changed(val2) == 1 && ndx <= (ftlen(fn)-2) && kTime>0 then
    ; Write timestamp to table location defined by current index.
    tablew(kTime, ndx, fn)
    ; Write slider value to table location defined by current index.
    tablew(val2, ndx + 1, fn)
    ; Increment index 2 steps (one for time, one for value).
    ndx = ndx + 2
  endif
  ; sense note release
  rel:k = release()
  ; if we are in the final k-cycle before the note ends
  if(rel == 1) then
    ; write total gesture duration into the table at index 0
    tablew(kTime, 0, fn)
  endif
endop

opcode PlaybackController, k, i
  fn:i xin
  ; read first value
  ; initial controller value read from index 1
  val2:i = table(1, fn)
  ; initial value for k-rate output
  val3:k = init(val2)
  ; Initialise index to first non-zero timestamp
  ndx:k = init(2)
  ; time in seconds since this note started
  kTime = timeinsts()
  ; first non-zero timestamp
  timeStamp:i = tablei(2, fn)
  ; initialise k-variable for first non-zero timestamp
  timeStamp2:k = init(timeStamp)
  ; if we have reached the timestamp value...
  if kTime >= timeStamp2 && timeStamp2>0 then
    ; ...Read value from table defined by current index.
    val3 = table(ndx+1, fn)
    timeStamp2 = table(ndx+2, fn)  ; Read next timestamp
    ; Increment index. (Always 2 steps: timestamp and value.)
    ndx = limit(ndx+2, 0, ftlen(fn)-2)
  endif
  xout(val3)
endop

; cleaner way to start instruments than using FLbutton built-in mechanism
instr 1
  ; trigger when button value goes from off to on
  onTrig:k = trigger(record, 0.5, 0)
  ; start instrument with a held note when trigger received
  schedkwhen(onTrig, 0, 0, 2, 0, -1)
  ; trigger when button value goes from off to on
  onTrig = trigger(play, 0.5, 0)
  ; start instrument with a held note when trigger received
  schedkwhen(onTrig, 0, 0, 3, 0, -1)
endin

instr 2                ; Record gesture
  if record == 0 then  ; If record button is deactivated...
    turnoff()          ; ...turn this instrument off.
  endif
  ; call UDO
  RecordController(val, data)
  ; Generate a sound.
  porttime:k = linseg(0, 0.001, 0.02)
  val2:k = portk(val, porttime)
  sig:a = poscil(0.2, cpsoct((val2*2)+7))
  out(sig)

endin

instr 3              ; Playback recorded gesture
  if play == 0 then  ; if play button is deactivated...
    turnoff()        ; ...turn this instrument off.
  endif
  val2:k = PlaybackController(data)
  ; send initial value to controller
  FLsetVal_i = i((val2), hval)
  ; Send values to slider when needed.
  FLsetVal = changed((val2), val2, hval)
  ; Generate a sound.
  porttime:k = linseg(0, 0.001, 0.02)
  val2 = portk(val, porttime)
  sig:a = poscil(0.2, cpsoct((val2*2)+7))
  out(sig)
  ; stop note when end of table reached
  kTime = timeinsts()  ; time in seconds since this note began
  ; read complete gesture duration from index zero
  recTime:i = tablei(0, data)
  ; if we have reach complete duration of gesture...
  if kTime >= recTime then
    ; deactivate play button (which will in turn, turn off this note.)
    FLsetVal 1, 0, hPlay
  endif
endin

instr 4  ; save table
  ftsave("ControllerData.txt", 0, data)
endin

instr 5  ; load table
  ftload("ControllerData.txt", 0, data)
endin

</CsInstruments>
<CsScore>
i 1 0 3600
</CsScore>
</CsoundSynthesizer>
;example by Iain McCurdy
