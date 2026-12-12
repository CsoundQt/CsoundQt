<CsoundSynthesizer>
<CsInstruments>

/* Adaptation from supercollider's bubbles, see tzpl's implementation:

fn bubbles() S =
    0.4 lfsaw * 24
    + [8, 7.23] lfsaw * 3
    + 81
    |> nnhz sinosc * 0.04
    |> combn(0.2, 4) outlet;

*/


instr Bubbles
  base:k = chnget("base")
  revtime:k = chnget("revtime")
  slow:k  = 2*phasor(0.4) - 1
  fast1:k = 2*phasor(chnget:k("phasor1")) - 1
  fast2:k = 2*phasor(chnget:k("phasor2")) - 1
  sig1:a = vco2(0.04, mtof(base+24*slow + 3*fast1))
  sig2:a = vco2(0.04, mtof(base+24*slow + 3*fast2))
  sig1 = butterlp(sig1, chnget:k("cutoff"))
  sig2 = butterlp(sig2, chnget:k("cutoff"))

  sig1 += vcomb(sig1, revtime, chnget:k("loop1"), 5)
  sig2 += vcomb(sig2, revtime+0.5, chnget:k("loop2"), 5)
  gain:a = interp(lag(db(chnget:k("gain")), 0.2))
  sig1 *= gain
  sig2 *= gain
  out(sig1, sig2)
  rms1:k = lagud(dbamp(rms(sig1+sig2)*0.5), 0.05, .5)
  if metro(30) == 1 then
    chnset rms1, "vu1"
  endif
  chnset sig1, "spec1"
  chnset sig2, "spec2"
endin

schedule(Bubbles, 0, -1)

</CsInstruments>
</CsoundSynthesizer>


<bsbPanel units="pt">
 <label/>
 <objectName/>
 <x>100</x>
 <y>100</y>
 <width>320</width>
 <height>240</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#f0f0f0</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBKnob" version="2">
  <objectName>base</objectName>
  <x>42</x>
  <y>68</y>
  <width>80</width>
  <height>80</height>
  <uuid>{9d1c5a15-9248-4837-a140-581f8f9166d8}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>48.00000000</minimum>
  <maximum>100.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>73.84920000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBVUMeter" version="2">
  <objectName>vu1</objectName>
  <x>558</x>
  <y>374</y>
  <width>38</width>
  <height>200</height>
  <uuid>{9df41d1c-0cf2-4af2-9a9d-013787ca165f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>0.00000000</maximum>
  <objectName2/>
  <rulermode>compact</rulermode>
  <rulercolor>#5a5a5a</rulercolor>
  <exponent>0.50000000</exponent>
  <cursorcolor>#ffffff</cursorcolor>
  <cursorwidth>1</cursorwidth>
  <bgcolor>#202020</bgcolor>
  <bgcolormode>true</bgcolormode>
  <bordercolor>#5a5a5a</bordercolor>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>gain</objectName>
  <x>605</x>
  <y>430</y>
  <width>80</width>
  <height>80</height>
  <uuid>{68341ac5-ddd2-4ea9-ad42-1087e7c50216}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>18.00000000</maximum>
  <exponent>0.50000000</exponent>
  <value>-2.59178804</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>628</x>
  <y>491</y>
  <width>32</width>
  <height>26</height>
  <uuid>{8f22b2e5-09cb-444f-83c1-3adcc4d6a68c}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>dB</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>ProggyCleanTT</font>
  <fontsize>16</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#9e9e9e</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>59</x>
  <y>134</y>
  <width>46</width>
  <height>26</height>
  <uuid>{67cd92c5-5194-470f-a2e1-1a5eb9d625fd}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>pitch</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>revtime</objectName>
  <x>302</x>
  <y>68</y>
  <width>80</width>
  <height>80</height>
  <uuid>{9e5870be-ba48-4e6a-8b82-c3c74f87025e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.01000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>6.28172200</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>311</x>
  <y>133</y>
  <width>61</width>
  <height>28</height>
  <uuid>{6904b18c-c85c-4c11-a8ef-7e70e5a03532}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>revtime</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>phasor1</objectName>
  <x>129</x>
  <y>19</y>
  <width>80</width>
  <height>80</height>
  <uuid>{52bd7588-142e-4de3-b616-3c9ef1ffe18f}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>16.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>7.75000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>140</x>
  <y>85</y>
  <width>61</width>
  <height>26</height>
  <uuid>{4f61d50b-7470-45f7-a4ea-f9eb3c0070a0}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>phasor1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>phasor2</objectName>
  <x>215</x>
  <y>18</y>
  <width>80</width>
  <height>80</height>
  <uuid>{ca5cd86e-063a-4f4b-95f4-161aee0f56c9}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>16.00000000</maximum>
  <exponent>1.00000000</exponent>
  <value>6.81250000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>226</x>
  <y>85</y>
  <width>61</width>
  <height>26</height>
  <uuid>{8039b995-270c-4322-8dbe-a2879f5e79b6}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>phasor2</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec1</objectName>
  <x>45</x>
  <y>249</y>
  <width>500</width>
  <height>220</height>
  <uuid>{94bf0220-3772-405c-8e85-2171909a963d}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>cutoff</objectName>
  <x>399</x>
  <y>68</y>
  <width>80</width>
  <height>80</height>
  <uuid>{bee1ea54-3fd2-4cbb-9a93-4acc9b857559}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>100.00000000</minimum>
  <maximum>16000.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>12273.43750000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>412</x>
  <y>135</y>
  <width>53</width>
  <height>26</height>
  <uuid>{7ace5aed-e325-418f-9f3f-01d8965973b5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>cutoff</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBSpectrograph" version="2">
  <objectName>spec2</objectName>
  <x>45</x>
  <y>473</y>
  <width>500</width>
  <height>220</height>
  <uuid>{7f34ab95-d058-47fb-b13e-9deea38f0c26}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <fftsize>2048</fftsize>
  <updatefreq>20</updatefreq>
  <windowtype>hann</windowtype>
  <beta>8.6</beta>
  <minfreq>0</minfreq>
  <maxfreq>0</maxfreq>
  <minamp>-90</minamp>
  <maxamp>0</maxamp>
  <rendermode>fill</rendermode>
  <peakchannel/>
  <bgcolor>#101010</bgcolor>
  <foreground>#40ff40</foreground>
  <gridcolor>#ffff7f</gridcolor>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>loop1</objectName>
  <x>129</x>
  <y>116</y>
  <width>80</width>
  <height>80</height>
  <uuid>{c358e467-e067-48f1-a686-ae0a6e52e903}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.01000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>0.20841871</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>140</x>
  <y>182</y>
  <width>61</width>
  <height>26</height>
  <uuid>{f404ddc0-9888-42f6-bae9-17ce3f6ed674}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>loop1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>loop2</objectName>
  <x>216</x>
  <y>116</y>
  <width>80</width>
  <height>80</height>
  <uuid>{372e34e4-f2fd-4a87-ab0f-3f1790d61c73}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.01000000</minimum>
  <maximum>4.00000000</maximum>
  <exponent>2.00000000</exponent>
  <value>0.39467690</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#dadada</color>
  <textcolor>#7a8588</textcolor>
  <backgroundColor>#f7f7f7</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <borderColor>#999999</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>227</x>
  <y>182</y>
  <width>61</width>
  <height>26</height>
  <uuid>{041a8614-db81-445e-820b-5ec9c3bd9f3a}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>loop2</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>11</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#8b8b8b</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
