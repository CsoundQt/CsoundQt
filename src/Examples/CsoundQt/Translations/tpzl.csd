<CsoundSynthesizer>
<CsInstruments>

/*
fn seqTest() S {
    let middleC = 256;
    let pattern = [1/1, 6/5, 3/2, 9/5, 2/1, 12/5, 3, 18/5] * middleC;
    let detune = [-0.04, 0.04];
    (
          (1 lfimp seq(pattern * 0.25, 8) + detune) smoothSaw(5) * 1.4
        + (2 lfimp seq(pattern * 1.0,  8) + detune) smoothSaw(4)
        + (4 lfimp seq(pattern * 2.0,  8) + detune) smoothSaw(3) * 0.7
    ) combn(3/8, 4) * 0.2 |> outlet
}
*/

instr SeqTest
  patter:i[] = [1/1, 6/5, 3/2, 9/5, 2/1, 12/5, 3, 18/5]
  f0:k = mtof(int(chnget:k("pitch")))
  detune:k  = chnget("detune")
  combdel:k = chnget:k("delay")
  
  freq1:k = int(phasor(1/8)*8) * f0 * 0.25
  sig1:a[] = [butlp(vco2(1, freq1+detune), 5*freq1),
              butlp(vco2(1, freq1-detune), 5*freq1)]
  
  freq2:k = int(phasor(1/4)*8) * f0 
  sig2:a[] = [butlp(vco2(1, freq2+detune), 4*freq2),
              butlp(vco2(1, freq2-detune), 4*freq2)]
  
  freq3:k = int(phasor(1/2)*8) * f0 * 2
  sig3:a[] = [butlp(vco2(1, freq3+detune), 3*freq3),
              butlp(vco2(1, freq3-detune), 3*freq3)]
  
  sig:a[] = sig1*1.4 + sig2 + sig3*0.7
  sig = run(create(vcomb, lenarray(sig), "akki->a"), sig, chnget:k("decay1"), combdel, 2)
  
  sig *= interp(db:k(lag:k(chnget:k("vol"), 0.5)))
  out(sig)
  
endin

schedule(SeqTest, 0, -1)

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
 <zoom>100</zoom>
 <bsbObject type="BSBKnob" version="2">
  <objectName>pitch</objectName>
  <x>41</x>
  <y>26</y>
  <width>80</width>
  <height>80</height>
  <uuid>{5b38de5c-7e50-4f10-88cd-1a221148f647}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>48.00000000</minimum>
  <maximum>72.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>64.80000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>int</format>
  <integerMode>true</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>detune</objectName>
  <x>136</x>
  <y>26</y>
  <width>80</width>
  <height>80</height>
  <uuid>{7a218440-7424-48f8-ab86-d15e85db0e30}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>3.06200000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>41</x>
  <y>94</y>
  <width>80</width>
  <height>25</height>
  <uuid>{12e128a3-12bd-4900-9ad7-171bbc1cc0d5}</uuid>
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
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>136</x>
  <y>95</y>
  <width>80</width>
  <height>25</height>
  <uuid>{d18a38e1-585b-4cf4-9e1e-1c84f2179a80}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>detune</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>vol</objectName>
  <x>230</x>
  <y>26</y>
  <width>80</width>
  <height>80</height>
  <uuid>{42266172-ff1b-42ea-8a57-c5b086e5572e}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>-60.00000000</minimum>
  <maximum>12.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>-25.30320000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f5d03d</color>
  <textcolor>#6d5d4e</textcolor>
  <backgroundColor>#937e69</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>230</x>
  <y>94</y>
  <width>80</width>
  <height>25</height>
  <uuid>{e8243423-ec88-4083-8b1c-cce2f66f7dbf}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>vol</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>decay1</objectName>
  <x>80</x>
  <y>129</y>
  <width>80</width>
  <height>80</height>
  <uuid>{080fe67e-f1ab-4043-a7c9-90f0de7ccc1b}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>7.30000000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#feec22</color>
  <textcolor>#3d3a35</textcolor>
  <backgroundColor>#706b61</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>decay2</objectName>
  <x>183</x>
  <y>128</y>
  <width>80</width>
  <height>80</height>
  <uuid>{1ac5e2fd-c593-4c97-95a1-491682ea53ba}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>1.00000000</minimum>
  <maximum>10.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>5.48920000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#feec22</color>
  <textcolor>#3d3a35</textcolor>
  <backgroundColor>#706b61</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#6b5c4c</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>80</x>
  <y>198</y>
  <width>80</width>
  <height>25</height>
  <uuid>{a17a0edd-6ae9-44cf-be2c-6ef9842888ce}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>decay1</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>183</x>
  <y>197</y>
  <width>80</width>
  <height>25</height>
  <uuid>{29c85522-1e0a-483c-ab99-260a81631898}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>decay2</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
 <bsbObject type="BSBKnob" version="2">
  <objectName>delay</objectName>
  <x>132</x>
  <y>230</y>
  <width>80</width>
  <height>80</height>
  <uuid>{ac0ecea9-03df-4919-9700-0c4cdbee45be}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <minimum>0.00010000</minimum>
  <maximum>2.00000000</maximum>
  <exponent>1.00000000</exponent>
  <step>0.00000000</step>
  <value>0.37500000</value>
  <mode>lin</mode>
  <mouseControl act="">continuous</mouseControl>
  <resolution>0.01000000</resolution>
  <randomizable group="0">false</randomizable>
  <color>#f57017</color>
  <textcolor>#232627</textcolor>
  <backgroundColor>#624e3a</backgroundColor>
  <usebackground>true</usebackground>
  <border>1</border>
  <padding>0</padding>
  <borderColor>#873e0d</borderColor>
  <showvalue>true</showvalue>
  <flatstyle>true</flatstyle>
  <format>auto</format>
  <integerMode>false</integerMode>
 </bsbObject>
 <bsbObject type="BSBLabel" version="2">
  <objectName/>
  <x>132</x>
  <y>299</y>
  <width>80</width>
  <height>25</height>
  <uuid>{d49a95f7-45b5-4c1e-94cf-56b3c4683c84}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>delay</label>
  <alignment>center</alignment>
  <valignment>center</valignment>
  <font>Noto Sans</font>
  <fontsize>10</fontsize>
  <padding>5</padding>
  <locked>false</locked>
  <color>#202020</color>
  <bgcolor mode="nobackground">#eff0f1</bgcolor>
  <bordercolor>#000000</bordercolor>
  <bordermode>false</bordermode>
  <borderradius>1</borderradius>
  <borderwidth>0</borderwidth>
 </bsbObject>
</bsbPanel>
