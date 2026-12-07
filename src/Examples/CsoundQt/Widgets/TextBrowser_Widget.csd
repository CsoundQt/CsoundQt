<CsoundSynthesizer>
<CsInstruments>

; The panel on this example needs no audio: it demonstrates the Text Browser
; widget, which shows scrollable Markdown or HTML.

instr gui
  htmlbutton:k = chnget("htmlbutton")
  if changed(htmlbutton) == 1 then
    outvalue "htmltext/visible", htmlbutton
  endif
endin

schedule(gui, 0, -1)
</CsInstruments>
</CsoundSynthesizer>
















<bsbPanel>
 <label>Widgets</label>
 <objectName/>
 <x>100</x>
 <y>80</y>
 <width>620</width>
 <height>1000</height>
 <visible>true</visible>
 <uuid/>
 <bgcolor mode="background">#f4f4f4</bgcolor>
 <foreground>#202020</foreground>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>10</y>
  <width>600</width>
  <height>430</height>
  <uuid>{7c4d2b81-9a6f-4e35-b1c8-3f0a6d5e2a11}</uuid>
  <widgetName>markdowntext</widgetName>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label># Markdown Text Browser

This widget uses **Text Format: Markdown**. The document scrolls because it is
taller than its height.

## Text styles

**Bold**, *italic*, ~~strikethrough~~, `inline code`, and a
[CsoundQt website](https://csoundqt.github.io/) link. Links are ignored by
default; set the widget's *Links* property to *External* to open them.

## Preformatted code

```csound
instr 1
  aSignal = oscil(0.2, 440)
  out(aSignal)
endin
```

## Bullet list

- First item
- Second item with `inline code`
  - A nested item
  - Another nested item
- Third item

## Table

| Feature | Example |
|---------|---------|
| Bold | **bold text** |
| Italic | *italic text* |
| Inline code | `oscil` |
| Link | [CsoundQt](https://csoundqt.github.io/) |

## Image with a relative path

Images can have an absolute or a relative (to the .csd) path. Here is an image with a relative path

![CsoundQt logo](textbrowser-sample.png)

---------------------

> This should be a blockquote, but it is not supported...
</label>
  <css>/* Qt rich text supports a limited CSS subset.
   Edit the values below and apply to restyle the document. */

h1, h2, h3 {
    color: #2c3e50;
    font-weight: bold;
    margin-top: 12px;
    margin-bottom: 6px;
}

p {
    color: #232627;
    font-size: 10pt;
    line-height: 100%;
    margin-top: 6px;
    margin-bottom: 6px;
}

a {
    color: #2980b9;
    text-decoration: underline;
}

/* Inline code. */
code {
    font-family: monospace;
    font-size: 12px;
    background-color: #f4f4f4;
}

/* Fenced code blocks. */
pre {
    font-family: monospace;
    font-size: 10pt;
    background-color: #f4f4f4;
}

table {
    background-color: #ffffff;
    margin-top: 8px;
    margin-bottom: 8px;
}

blockquote {
    background-color: #e3e5f1;
    margin-top: 12px;
    margon-bottom: 12px;
}

</css>
  <font>Noto Sans</font>
  <fontsize>12</fontsize>
  <padding>8</padding>
  <color>#232627</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <bordercolor>#d1a69c</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBTextBrowser" version="2">
  <objectName/>
  <x>10</x>
  <y>471</y>
  <width>600</width>
  <height>430</height>
  <uuid>{b1e9f3c4-2d5a-4c78-9e60-8a4b7d1f0c22}</uuid>
  <widgetName>htmltext</widgetName>
  <visible>false</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <label>&lt;h2>HTML Text Browser&lt;/h2>
&lt;p>This widget uses &lt;b>Text Format: HTML&lt;/b>. Qt's rich-text engine
supports styling that Markdown has no syntax for.&lt;/p>
&lt;hr>
&lt;h3>Coloured and styled text&lt;/h3>
&lt;p>&lt;span style="color:#c0392b;">Red text&lt;/span>,
&lt;span style="color:#2980b9; font-weight:bold;">bold blue&lt;/span>,
&lt;span style="background-color:#f1c40f;">highlighted background&lt;/span>,
&lt;span style="text-decoration:underline;">underlined&lt;/span>.&lt;/p>
&lt;h3>Superscript and subscript&lt;/h3>
&lt;p>H&lt;sub>2&lt;/sub>O &amp;nbsp; x&lt;sup>2&lt;/sup> &amp;nbsp; 10&lt;sup>&amp;minus;3&lt;/sup>&lt;/p>
&lt;h3>Table with merged cells and cell colours&lt;/h3>
&lt;table border="1" cellpadding="4" cellspacing="0">
&lt;tr>&lt;th colspan="2" bgcolor="#dfe6ee">Merged header&lt;/th>&lt;/tr>
&lt;tr>&lt;td rowspan="2" bgcolor="#eef3f7">Spanning cell&lt;/td>&lt;td>Normal&lt;/td>&lt;/tr>
&lt;tr>&lt;td>Normal&lt;/td>&lt;/tr>
&lt;/table>
&lt;h3>Definition list and nested list&lt;/h3>
&lt;dl>
&lt;dt>chnget&lt;/dt>&lt;dd>Read a control channel.&lt;/dd>
&lt;dt>outvalue&lt;/dt>&lt;dd>Write a widget property.&lt;/dd>
&lt;/dl>
&lt;ol>&lt;li>First&lt;/li>&lt;li>Second&lt;ul>&lt;li>Nested A&lt;/li>&lt;li>Nested B&lt;/li>&lt;/ul>&lt;/li>&lt;/ol>
&lt;h3>Image with an explicit size and a relative path&lt;/h3>
&lt;p>&lt;img src="textbrowser-sample.png" width="240">&lt;/p>

&lt;hr/>

&lt;blockquote>HTML also supports horizontal rules, block quotes and per-element colours.&lt;/blockquote></label>
  <css>/* Qt rich text supports a limited CSS subset.
   Edit the values below and apply to restyle the document. */

h1, h2, h3 {
    color: #2c3e50;
    font-weight: bold;
    margin-top: 12px;
    margin-bottom: 6px;
}

p {
    color: #232627;
    font-size: 10pt;
    line-height: 100%;
    margin-top: 6px;
    margin-bottom: 6px;
}

a {
    color: #2980b9;
    text-decoration: underline;
}

/* Inline code. */
code {
    font-family: monospace;
    font-size: 12px;
    background-color: #f4f4f4;
}

/* Fenced code blocks. */
pre {
    font-family: monospace;
    font-size: 10pt;
    background-color: #f4f4f4;
}

table {
    background-color: #ffffff;
    margin-top: 8px;
    margin-bottom: 8px;
}

blockquote {
    background-color: #e3e5f1;
    margin-top: 12px;
    margon-bottom: 12px;
}
</css>
  <textformat>html</textformat>
  <font>Noto Sans</font>
  <fontsize>13</fontsize>
  <padding>8</padding>
  <color>#232627</color>
  <bgcolor mode="background">#ffffff</bgcolor>
  <bordercolor>#a6b4bc</bordercolor>
  <bordermode>border</bordermode>
  <borderradius>4</borderradius>
  <borderwidth>2</borderwidth>
 </bsbObject>
 <bsbObject type="BSBButton" version="2">
  <objectName>htmlbutton</objectName>
  <x>10</x>
  <y>446</y>
  <width>90</width>
  <height>24</height>
  <uuid>{e77cdb34-4b04-4921-8465-f4138ee006d5}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>0</midicc>
  <description/>
  <type>value</type>
  <pressedValue>1.00000000</pressedValue>
  <stringvalue/>
  <text>HTML         ▾</text>
  <eventLine/>
  <latch>true</latch>
  <momentaryMidiButton>false</momentaryMidiButton>
  <latched>false</latched>
  <fontsize>10</fontsize>
  <font>Noto Sans</font>
  <flatStyle>true</flatStyle>
  <color>#eeeeee</color>
  <pressedColor>#cbcbcb</pressedColor>
  <borderColor>#8d8d8d</borderColor>
  <textColor>#555555</textColor>
  <pressedTextColor>#1d1d1d</pressedTextColor>
  <borderWidth>2</borderWidth>
  <borderRadius>0</borderRadius>
  <baseline>0</baseline>
  <keyboardShortcut/>
  <pressTime>50</pressTime>
 </bsbObject>
</bsbPanel>
<bsbPresets>
<preset name="Original" number="0" created="2026-12-02T15:25:01Z" >
<value id="{e77cdb34-4b04-4921-8465-f4138ee006d5}" mode="1" >0.00000000</value>
<value id="{e77cdb34-4b04-4921-8465-f4138ee006d5}" mode="4" >0</value>
</preset>
</bsbPresets>
