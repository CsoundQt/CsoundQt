<CsoundSynthesizer>
<CsOptions>
-d -odac
</CsOptions>
<CsInstruments>

sr = 44100
ksmps = 500  ; the default krate can be too fast for the arduino to handle
nchnls = 2
0dbfs = 1

saw@global:i = ftgen(0, 0, 4096, 10, 1, 1/2, 1/3, 1/4, 1/5, 1/6, 1/7, 1/8)

instr 1

  ; Initialize the three variables to read
  pot:k    = init(0)
  light:k  = init(0)
  button:k = init(0)

  iPort serialBegin "/COM5", 9600  ; connect to the arduino with baudrate = 9600
  serialWrite iPort, 1             ; Triggering the Arduino (k-rate)

  value:k = 0
  kType serialRead iPort  ; Read type of data (pot, light, button)

  if (kType >= 128) then

    index:k = 0
    kSize serialRead iPort

loopStart:
    value = value << 7
    kByte serialRead iPort
    value = value + kByte
    loop_lt index, 1, kSize, loopStart
  endif

  if (value < 0) kgoto continue

  if (kType == 128) then  ; This is the potmeter
    pot = value
  elseif (kType == 129) then  ; This is the light
    light = value
  elseif (kType == 130) then  ; This is the button (on/off)
    button = value
  endif

  continue:

  ; Here you can do something with the variables kPot, kLight and kButton
  ; printks "Pot %f\n", 1, kPot
  ; printks "Light %f\n", 1, kLight
  ; printks "Button %d\n", 1, kButton

  ; Example: A simple oscillater controlled by the three parameters
  amp:k  = port(pot/1024, 0.1)
  freq:k = port((light > 100 ? light : 100), 0.1)
  aOut   = oscil(amp, freq, saw)

  if (button == 0) then
    out(aOut)
  endif

endin

</CsInstruments>
<CsScore>
i 1 0 60        ; Duration one minute
e
</CsScore>
</CsoundSynthesizer>
;example written by Sigurd Saue
