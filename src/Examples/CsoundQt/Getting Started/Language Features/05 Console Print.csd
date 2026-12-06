/* Printing in Csound 7

This example demonstrates the printing opcodes: prints (initialisation),
printsk and println (performance), the historic print and printk, printarray
and ftprint for arrays/tables, and sprintf for building a string first.
*/

<CsoundSynthesizer>
<CsInstruments>

table@global:i = ftgen(1, 0, 8, -2, 0, 1, 2, 3, 4, 5, 6, 7)

instr PrintDemo
  ; ---- init time: prints(), print() and sprintf() ----
  count:i = 5
  freq:i  = 440.5
  iName:S = "sine"
  
  ; Print at init time
  prints("prints: %s, count=%d, freq=%.2f Hz\n", iName, count, freq)
  prints("specifiers: %%d=%d  %%05d=%05d  %%f=%f  %%.2f=%.2f  %%e=%e  %%g=%g  %%s=%s\n",
         count, count, freq, freq, freq, freq, iName)
  
  
  print(count, freq)
  msg:S = sprintf("sprintf: %s at %.1f Hz (count %d)", iName, freq, count)
  prints("%s\n", msg)

  array:i[] = [1, 2, 3, 4]
  printarray(array, "%d", "i-array:")

  ; ---- performance time ----
  phase:k = phasor:k(1)
  value:k = 100 + 900 * phase
  trig:k  = metro(2)
  chnset(value, "value")

  if trig == 1 then
    printsk("printsk: phase=%.3f  value=%d\n", phase, value)
    println("println: phase=%.3f  value=%d", phase, value)
    array:k[] = [value, value / 2, value / 4]
    printarray(array, trig, "%.1f", "k-array:")
    ftprint(table,    trig, 0, 8, 1, 8)
  endif
  printk(0.5, value)
endin

</CsInstruments>
<CsScore>
i 1 0 3
e
</CsScore>
</CsoundSynthesizer>



<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>840</x>
 <y>59</y>
 <width>608</width>
 <height>769</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#ffffff</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>12</x>
  <y>8</y>
  <width>576</width>
  <height>752</height>
  <uuid>{195541a2-8754-488f-9033-adadea125166}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>Csound offers opcodes to print out values and strings to the console. This can be done by using one of the opcodes starting with the word "print".

'print ' - displays values at i-rate. See instr 1.

'printf ' - prints various data with formatted output. The usage is quite similar to the C-Language expression "printf". This might sound complicated for beginners, but isn't! There are just a few things to know, and you get a very flexible tool, for formated data-output. See description below, and usage in "instr 2".

'printf_i ' - same like printf, but prints only at init-time

'prints ' - same like printf_i, but %s is not allowed
'printks ' - same at k-rate

'printk ' - prints values from control variables at specific time intervalls (instr 3)
'printk2 ' - prints a new value every time a control variable changes (this can crash with continous changes)

To write the output into a file use:

'fprints ' - similar to 'prints' but prints to a file
'fprintks ' - similar to 'printks' but prints to a file

To write the output into a string-variable use: (instr 4)
'sprintf ' - printf-style formatted output to a string variable
'sprintfk ' - printf-style formatted output to a string variable at k-rate
'puts ' - print a string constant or variable  to the console

Value specifier:
%i - integer number
%f - floating point number
%s - prints a character sting
%e - prints a float in standard form ([-]d.ddd e[+/-]ddd)

Output modification:
%n or \n - new line
%t or \t - write a tab character

For more information concerning the C value specifiers, go into the terminal, and read the C-Programming Languge 'printf' manual page. Type: "man -s3 printf"
Or see:
http://en.wikipedia.org/wiki/Printf#printf_format_placeholders
In the Csound Manual you find some information under: printks </label>
  <alignment>left</alignment>
  <valignment>top</valignment>
  <font>Liberation Sans</font>
  <fontsize>14</fontsize>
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
