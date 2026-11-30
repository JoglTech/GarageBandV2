#!/usr/bin/env python3
"""Generates the Thomis GaragenBand user manual (HTML + PDF).

    python3 docs/manual/build_manual.py

Writes docs/manual/manual.html and, if Google Chrome / Chromium is found,
docs/UserManual.pdf. Screenshots live in docs/manual/images (1480 x 920 px,
taken with the app's --screenshot option).
"""

import html
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DOCS = os.path.dirname(HERE)
IMG_W, IMG_H = 1480, 920


# --------------------------------------------------------------------------- helpers

def shot(image, crop=None, markers=(), caption="", width="100%"):
    """A (cropped) screenshot with numbered markers.

    crop    = (x, y, w, h) in screenshot pixels (None = whole image)
    markers = [(number, x, y), ...] in screenshot pixels
    """
    x, y, w, h = crop or (0, 0, IMG_W, IMG_H)
    size = IMG_W / w * 100
    pos_x = 0 if w == IMG_W else x / (IMG_W - w) * 100
    pos_y = 0 if h == IMG_H else y / (IMG_H - h) * 100
    dots = "".join(
        f'<span class="marker" style="left:{(mx - x) / w * 100:.2f}%;top:{(my - y) / h * 100:.2f}%">{n}</span>'
        for n, mx, my in markers)
    cap = f"<figcaption>{caption}</figcaption>" if caption else ""
    return (f'<figure style="width:{width}"><div class="shot" style="aspect-ratio:{w}/{h};'
            f'background-image:url(images/{image});background-size:{size:.3f}% auto;'
            f'background-position:{pos_x:.3f}% {pos_y:.3f}%">{dots}</div>{cap}</figure>')


def legend(items):
    rows = "".join(f'<tr><td class="num"><span class="marker inline">{n}</span></td><td><b>{t}</b></td><td>{d}</td></tr>'
                   for n, t, d in items)
    return f'<table class="legend">{rows}</table>'


def keys(*k):
    return "".join(f"<kbd>{html.escape(x)}</kbd>" for x in k)


def tip(text, kind="tip"):
    label = {"tip": "Tipp", "note": "Hinweis", "warn": "Achtung"}[kind]
    return f'<div class="box {kind}"><b>{label}:</b> {text}</div>'


# --------------------------------------------------------------------------- content

CONTENT = f"""
<section class="cover">
  <img class="cover-logo" src="../../src/app/icons/app/trumpet.svg" alt="">
  <h1>Thomis GaragenBand</h1>
  <p class="subtitle">Benutzerhandbuch &ndash; Schnellstart</p>
  <p class="cover-text">Aufnehmen, arrangieren, mischen und exportieren &ndash;<br>
  alles, was du für deinen ersten Song brauchst.</p>
  <p class="cover-foot">Version 1.0 &middot; macOS und Windows</p>
</section>

<section class="toc">
  <h2>Inhalt</h2>
  <ol>
    <li><a href="#start">Installation und Start</a></li>
    <li><a href="#overview">Das Hauptfenster im Überblick</a></li>
    <li><a href="#quick">Dein erster Song in 6 Schritten</a></li>
    <li><a href="#transport">Abspielen, Cycle und LCD</a></li>
    <li><a href="#tracks">Spuren</a></li>
    <li><a href="#record">Aufnehmen</a></li>
    <li><a href="#import">Audiodateien importieren</a></li>
    <li><a href="#regions">Regionen bearbeiten</a></li>
    <li><a href="#smart">Klang formen: Smart Controls</a></li>
    <li><a href="#library">Die Library (Patches)</a></li>
    <li><a href="#save">Speichern und Öffnen</a></li>
    <li><a href="#export">Song exportieren</a></li>
    <li><a href="#keys">Tastenkürzel</a></li>
    <li><a href="#help">Tipps und Problemlösung</a></li>
  </ol>
  {tip("In diesem Handbuch steht <kbd>⌘</kbd> für die Befehlstaste am Mac. Unter Windows verwendest du stattdessen "
       "<kbd>Strg</kbd>, und statt <kbd>⌥</kbd> (Option) die Taste <kbd>Alt</kbd>. Die Beschriftungen in der App sind englisch "
       "&ndash; im Text stehen sie in <span class='ui'>dieser Schrift</span>.", "note")}
</section>

<section id="start">
  <h2><span class="chap">1</span> Installation und Start</h2>
  <h3>macOS</h3>
  <p>Starte <span class="ui">ThomisGaragenBand.app</span> per Doppelklick. Beim ersten Aufnehmen fragt macOS,
  ob die App das Mikrofon verwenden darf &ndash; bitte <b>erlauben</b>, sonst kann nichts aufgenommen werden.</p>
  <h3>Windows</h3>
  <ol>
    <li>Die heruntergeladene ZIP-Datei mit Rechtsklick &rarr; <b>Alle extrahieren&hellip;</b> entpacken.</li>
    <li>Im entpackten Ordner <span class="ui">bin</span> öffnen und <span class="ui">ThomisGaragenBand.exe</span> starten.</li>
    <li>Erscheint &bdquo;Der Computer wurde durch Windows geschützt&ldquo;: <b>Weitere Informationen &rarr; Trotzdem ausführen</b>.</li>
  </ol>
  {tip("Beim Start öffnet sich ein neuer, leerer Song mit einer Audiospur. Die App verwendet automatisch "
       "das Standard-Audiogerät deines Computers (Lautsprecher bzw. Kopfhörer und Mikrofon).", "note")}
</section>

<section id="overview" class="pagebreak">
  <h2><span class="chap">2</span> Das Hauptfenster im Überblick</h2>
  {shot("overview.jpg", markers=[(1, 124, 160), (2, 540, 47), (3, 960, 14), (4, 1290, 14), (5, 296, 72),
                                  (6, 420, 110), (7, 860, 64), (8, 930, 230), (9, 1070, 760), (10, 104, 28)])}
  {legend([
      (1, "Library", "Klangvorlagen (Patches) für die ausgewählte Spur."),
      (2, "Transport", "Zurück, Vor, Anfang, Play/Stop, Aufnahme, Cycle."),
      (3, "LCD", "Position (Takt.Schlag), Tempo, Taktart und Tonart."),
      (4, "Master-Lautstärke", "Gesamtlautstärke mit Pegelanzeige."),
      (5, "Neue Spur", "Fügt eine Audiospur hinzu."),
      (6, "Spur-Header", "Name, Mute, Solo, Aufnahme, Monitoring, Lautstärke, Panorama."),
      (7, "Lineal", "Taktnummern; oben der gelbe Cycle-Bereich."),
      (8, "Arrangement", "Hier liegen deine Aufnahmen als blaue <i>Regionen</i>."),
      (9, "Smart Controls", "Effekte und Einstellungen der ausgewählten Spur."),
      (10, "Ansicht", "Library und Smart Controls ein- und ausblenden."),
  ])}
</section>

<section id="quick" class="pagebreak">
  <h2><span class="chap">3</span> Dein erster Song in 6 Schritten</h2>
  <ol class="steps">
    <li><b>Tempo einstellen.</b> Im LCD auf die Tempozahl doppelklicken, z.&nbsp;B. <i>100</i> eintippen, Enter.</li>
    <li><b>Metronom und Einzähler einschalten.</b> Das Metronom-Symbol und <span class="ui">1234</span> rechts neben dem LCD anklicken.</li>
    <li><b>Spur scharf schalten.</b> Im Spur-Header den roten Punkt anklicken. Kopfhörer aufsetzen!</li>
    <li><b>Aufnehmen.</b> <kbd>R</kbd> drücken &ndash; nach einem Takt Einzählen läuft die Aufnahme. Mit <kbd>Leertaste</kbd> stoppen.</li>
    <li><b>Weitere Spuren.</b> Mit <span class="ui">+</span> eine neue Spur anlegen und die nächste Stimme aufnehmen.</li>
    <li><b>Speichern und exportieren.</b> <kbd>⌘</kbd><kbd>S</kbd> speichert den Song, <kbd>⌘</kbd><kbd>E</kbd> exportiert ihn z.&nbsp;B. als MP3.</li>
  </ol>
  {tip("Mit <kbd>Return</kbd> springst du jederzeit an den Anfang, mit <kbd>⌘</kbd><kbd>Z</kbd> machst du jeden Schritt rückgängig &ndash; "
       "es gibt unbegrenztes Rückgängig/Wiederholen.")}
</section>

<section id="transport">
  <h2><span class="chap">4</span> Abspielen, Cycle und LCD</h2>
  {shot("play.jpg", crop=(400, 0, 680, 86),
        markers=[(1, 444, 70), (2, 481, 70), (3, 519, 70), (4, 558, 70), (5, 596, 70), (6, 634, 70),
                 (7, 715, 70), (8, 823, 70), (9, 891, 70), (10, 992, 70), (11, 1036, 70)])}
  {legend([
      (1, "Zurück", "Einen Takt zurück (<kbd>,</kbd>)."),
      (2, "Vor", "Einen Takt vor (<kbd>.</kbd>)."),
      (3, "Zum Anfang", "Springt an den Songanfang (<kbd>Return</kbd>)."),
      (4, "Play / Stop", "Startet und stoppt die Wiedergabe (<kbd>Leertaste</kbd>)."),
      (5, "Aufnahme", "Startet die Aufnahme auf der scharf geschalteten Spur (<kbd>R</kbd>)."),
      (6, "Cycle", "Wiederholt den gelben Bereich im Lineal endlos (<kbd>C</kbd>)."),
      (7, "Position", "Takt und Schlag. Mit dem Pfeil rechts im LCD auf Minuten:Sekunden umschalten."),
      (8, "Tempo", "Ziehen (hoch/runter) oder doppelklicken und eintippen."),
      (9, "Taktart / Tonart", "Anklicken, um sie aus einer Liste zu wählen."),
      (10, "Einzähler", "Zählt vor jeder Aufnahme einen Takt ein."),
      (11, "Metronom", "Klick bei der Wiedergabe (<kbd>K</kbd>)."),
  ])}
  <div class="nobreak">
  <h3>Der Abspielpositionszeiger und der Cycle-Bereich</h3>
  {shot("play.jpg", crop=(620, 58, 860, 120), width="100%")}
  <ul>
    <li><b>Position setzen:</b> in den unteren Teil des Lineals klicken oder ziehen.</li>
    <li><b>Cycle-Bereich festlegen:</b> im oberen Streifen des Lineals von links nach rechts ziehen &ndash; er wird gelb und ist sofort aktiv.
      Einen bestehenden Bereich verschiebst du, indem du ihn anfasst und ziehst.</li>
    <li><b>Zoomen:</b> mit dem kleinen Schieberegler oben rechts, mit <kbd>⌘</kbd> + Mausrad oder <kbd>⌘</kbd><kbd>+</kbd> / <kbd>⌘</kbd><kbd>-</kbd>.</li>
  </ul>
  </div>
</section>

<section id="tracks">
  <h2><span class="chap">5</span> Spuren</h2>
  {shot("overview.jpg", crop=(250, 88, 370, 92),
        markers=[(1, 420, 110), (2, 320, 163), (3, 348, 163), (4, 376, 163), (5, 404, 163), (6, 480, 163), (7, 593, 163), (8, 279, 163)],
        width="85%")}
  {legend([
      (1, "Name", "Doppelklick zum Umbenennen."),
      (2, "Mute", "Schaltet die Spur stumm (<kbd>M</kbd>)."),
      (3, "Solo", "Nur diese Spur(en) hören (<kbd>S</kbd>)."),
      (4, "Aufnahme bereit", "Schaltet die Spur für die Aufnahme scharf."),
      (5, "Monitoring", "Du hörst das Mikrofon live mit &ndash; nur mit Kopfhörern verwenden!"),
      (6, "Lautstärke", "Fader mit Pegelanzeige. Doppelklick auf den Knopf = 0&nbsp;dB."),
      (7, "Panorama", "Links/Rechts-Verteilung. Doppelklick = Mitte."),
      (8, "Symbol", "Anfassen und nach oben/unten ziehen, um die Reihenfolge der Spuren zu ändern."),
  ])}
  <ul>
    <li><b>Neue Spur:</b> <span class="ui">+</span> über den Spuren, Doppelklick in die freie Fläche unter den Spuren oder <kbd>⌥</kbd><kbd>⌘</kbd><kbd>N</kbd>.</li>
    <li><b>Spur löschen, verschieben, umbenennen:</b> Rechtsklick auf den Spur-Header.</li>
    <li><b>Reihenfolge ändern:</b> Spur-Symbol ziehen oder <kbd>⌥</kbd><kbd>⌘</kbd><kbd>↑</kbd> / <kbd>↓</kbd>.</li>
  </ul>
</section>

<section id="record">
  <h2><span class="chap">6</span> Aufnehmen</h2>
  {shot("overview.jpg", crop=(226, 640, 394, 280), markers=[(1, 242, 687), (2, 242, 717), (3, 242, 748), (4, 242, 781)], width="62%")}
  {legend([
      (1, "Record Level", "Eingangspegel. Stelle ihn so ein, dass die Pegelanzeige beim lautesten Singen/Spielen nicht rot wird."),
      (2, "Input", "Welches Gerät und welcher Kanal aufgenommen wird, z.&nbsp;B. <span class='ui'>1 (Scarlett Solo USB)</span>."),
      (3, "Monitoring", "Eingang live mithören."),
      (4, "Noise Gate", "Unterdrückt leises Rauschen in Pausen; Regler = Schwelle."),
  ])}
  <h3>So nimmst du auf</h3>
  <ol class="steps">
    <li>Spur auswählen und den <b>roten Punkt</b> im Spur-Header anklicken (es ist immer nur eine Spur scharf).</li>
    <li>Unten in den Smart Controls (<span class="ui">Track</span>) den <b>Input</b> wählen und den <b>Record Level</b> einstellen.</li>
    <li>Abspielposition an die gewünschte Stelle setzen.</li>
    <li><kbd>R</kbd> drücken. Mit eingeschaltetem Einzähler (<span class="ui">1234</span>) hörst du erst einen Takt Klick.</li>
    <li>Mit <kbd>Leertaste</kbd> oder erneut <kbd>R</kbd> stoppen. Die Aufnahme erscheint als neue Region.</li>
  </ol>
  {tip("Nimmst du über eine bestehende Region auf, wird der überlappende Teil ersetzt &ndash; genau wie in GarageBand. "
       "Mit <kbd>⌘</kbd><kbd>Z</kbd> holst du die alte Aufnahme zurück.")}
  {tip("Monitoring über Lautsprecher erzeugt Rückkopplungen (lautes Pfeifen). Nutze dafür immer Kopfhörer.", "warn")}
</section>

<section id="import">
  <h2><span class="chap">7</span> Audiodateien importieren</h2>
  <p>Ziehe eine oder mehrere Audiodateien (WAV, AIFF, MP3, M4A, FLAC&hellip;) direkt aus dem Finder bzw. Explorer
  in das Arrangement &ndash; auf eine Spur oder in die freie Fläche darunter (dann entsteht eine neue Spur).
  Alternativ: Menü <span class="ui">File &rarr; Import Audio File&hellip;</span> (<kbd>⇧</kbd><kbd>⌘</kbd><kbd>I</kbd>);
  die Datei landet dann an der Abspielposition auf der ausgewählten Spur.</p>
</section>

<section id="regions" class="pagebreak">
  <h2><span class="chap">8</span> Regionen bearbeiten</h2>
  <p>Jede Aufnahme bzw. importierte Datei ist eine <b>Region</b>. Ausgewählte Regionen haben einen hellen Kopf.</p>
  {shot("select.jpg", crop=(620, 58, 480, 306),
        markers=[(1, 905, 97), (2, 726, 100), (3, 1104, 100), (4, 765, 135), (5, 1088, 230), (6, 730, 281)], width="88%")}
  {legend([
      (1, "Verschieben", "Region in der Mitte anfassen und ziehen &ndash; auch auf andere Spuren. Mit <kbd>⌥</kbd> gedrückt wird kopiert."),
      (2, "Fade-In", "Obere linke Ecke nach rechts ziehen: Die Region wird sanft eingeblendet."),
      (3, "Fade-Out", "Obere rechte Ecke nach links ziehen: Die Region wird ausgeblendet."),
      (4, "Fade-Kurve", "Zeigt den Verlauf; die Wellenform folgt der Lautstärke."),
      (5, "Kürzen", "Unteren linken oder rechten Rand ziehen (Mauszeiger &harr;)."),
      (6, "Region-Lautstärke", "Wird angezeigt, wenn sie nicht 0&nbsp;dB ist."),
  ])}
  <h3>Auswählen</h3>
  <ul>
    <li><b>Klick</b> wählt eine Region aus, <kbd>⇧</kbd>- oder <kbd>⌘</kbd>-Klick fügt weitere hinzu.</li>
    <li><b>Rahmen ziehen</b> in einer freien Fläche wählt alle berührten Regionen aus &ndash; auch über mehrere Spuren.</li>
    <li><kbd>⌘</kbd><kbd>A</kbd> wählt alle Regionen aus. Alle folgenden Befehle wirken auf die ganze Auswahl.</li>
  </ul>
  <h3>Wichtige Befehle (auch per Rechtsklick)</h3>
  <table class="simple">
    <tr><td>An Abspielposition teilen</td><td>{keys("⌘", "T")}</td></tr>
    <tr><td>Ausschneiden / Kopieren / Einfügen</td><td>{keys("⌘", "X")} {keys("⌘", "C")} {keys("⌘", "V")}</td></tr>
    <tr><td>Duplizieren (direkt dahinter)</td><td>{keys("⌘", "D")}</td></tr>
    <tr><td>Löschen</td><td>{keys("⌫")} oder {keys("Entf")}</td></tr>
    <tr><td>Region-Lautstärke ändern</td><td>Rechtsklick &rarr; <span class="ui">Region Gain&hellip;</span></td></tr>
    <tr><td>Fades entfernen</td><td>Rechtsklick &rarr; <span class="ui">Remove Fades</span></td></tr>
  </table>
  {tip("Das Magnet-Symbol über den Spuren (<kbd>G</kbd>) lässt Regionen am Taktraster einrasten. Zum freien Verschieben ausschalten.")}
</section>

<section id="gain" class="nobreak">
  {shot("gain.jpg", crop=(530, 395, 420, 130), width="70%",
        caption="Region-Lautstärke: gilt für alle ausgewählten Regionen.")}
</section>

<section id="smart" class="pagebreak">
  <h2><span class="chap">9</span> Klang formen: Smart Controls</h2>
  <p>Die Smart Controls unten zeigen die Effekte der <b>ausgewählten Spur</b>. Mit <kbd>B</kbd> blendest du sie ein und aus.</p>
  {shot("overview.jpg", crop=(620, 600, 860, 320),
        markers=[(1, 742, 693), (2, 888, 760), (3, 948, 693), (4, 1020, 778), (5, 812, 880), (6, 1262, 693), (7, 1272, 778)], width="90%")}
  {legend([
      (1, "Compressor Amount", "Gleicht laute und leise Stellen aus &ndash; mehr = dichter und präsenter."),
      (2, "Gain-Reduction-LEDs", "Zeigen, wie stark der Kompressor gerade arbeitet."),
      (3, "Low / Mid / High", "Bässe, Mitten und Höhen anheben oder absenken (&plusmn;12&nbsp;dB)."),
      (4, "Mid Freq / Low Cut", "Frequenz des Mitten-Reglers; Low Cut entfernt tiefes Brummen und Rumpeln."),
      (5, "Schalter", "Kompressor bzw. EQ ein-/ausschalten."),
      (6, "Ambience", "Kurzer Raumklang."),
      (7, "Reverb", "Großer Hall."),
  ])}
  <p class="small">Knöpfe: ziehen (hoch/rechts = mehr), <kbd>⇧</kbd> beim Ziehen = fein, Doppelklick = Standardwert.
  Beim Darüberfahren zeigt ein Tooltip den genauen Wert.</p>
  <h3>EQ-Ansicht</h3>
  {shot("eq.jpg", crop=(620, 630, 860, 290), width="90%",
        caption="Der Reiter <span class='ui'>EQ</span> zeigt die Wirkung des Equalizers als Kurve.")}
</section>

<section id="master" class="nobreak">
  <h3>Master: Gesamtklang</h3>
  {shot("master.jpg", crop=(620, 630, 860, 290), width="90%",
        caption="Reiter <span class='ui'>Master</span>: Gesamtlautstärke, Stärke von Ambience und Reverb für alle Spuren, Metronom-Lautstärke.")}
  {tip("<b>Hall ganz ausschalten:</b> Für eine Spur <span class='ui'>Ambience</span> und <span class='ui'>Reverb</span> "
       "in den Smart Controls auf 0&nbsp;% drehen (oder den Patch <span class='ui'>Effects &rarr; Dry</span> wählen). "
       "Für den ganzen Song im Reiter <span class='ui'>Master</span> beide Regler auf 0&nbsp;%.")}
</section>

<section id="library">
  <h2><span class="chap">10</span> Die Library (Patches)</h2>
  <div class="two">
    {shot("library.jpg", crop=(0, 58, 250, 400), markers=[(1, 40, 228), (2, 226, 260), (3, 40, 291), (4, 226, 350)], width="100%")}
    <div>
      <p>Ein <b>Patch</b> ist eine fertige Klangeinstellung (Kompressor, EQ, Hall) für einen bestimmten Zweck &ndash;
      z.&nbsp;B. <i>Bright Vocal</i> für Gesang oder <i>Fingerstyle Bass</i>.</p>
      {legend([
          (1, "Aktueller Patch", "der ausgewählten Spur."),
          (2, "Suche", "Patches nach Namen finden."),
          (3, "Zurück", "zur Kategorienliste."),
          (4, "Patches", "Anklicken = auf die Spur anwenden."),
      ])}
      <p>Danach kannst du alles in den Smart Controls feinjustieren. <span class="ui">Revert</span> (unten)
      stellt den Original-Patch wieder her. Die Library blendest du mit <kbd>Y</kbd> ein und aus.</p>
    </div>
  </div>
</section>

<section id="save" class="nobreak">
  <h2><span class="chap">11</span> Speichern und Öffnen</h2>
  <ul>
    <li><b>Speichern:</b> <kbd>⌘</kbd><kbd>S</kbd> &ndash; beim ersten Mal wählst du Namen und Ort.</li>
    <li><b>Speichern unter:</b> <kbd>⇧</kbd><kbd>⌘</kbd><kbd>S</kbd>. <b>Öffnen:</b> <kbd>⌘</kbd><kbd>O</kbd>. <b>Neu:</b> <kbd>⌘</kbd><kbd>N</kbd>.</li>
  </ul>
  <p>Ein Song besteht aus zwei Teilen, die immer zusammengehören:</p>
  <pre>Mein Song.gbproj        &larr; Projektdatei (Spuren, Regionen, Effekte, Tempo &hellip;)
Mein Song Media/        &larr; alle Aufnahmen als WAV-Dateien</pre>
  {tip("Kopierst oder verschiebst du einen Song, nimm <b>immer beide</b> mit. Die .gbproj-Datei darfst du umbenennen, den Media-Ordner nicht.", "warn")}
  <p>Ungespeicherte Änderungen erkennst du am Zusatz &bdquo;Edited&ldquo; im Fenstertitel. Beim Schließen fragt die App nach.</p>
</section>

<section id="export" class="pagebreak">
  <h2><span class="chap">12</span> Song exportieren</h2>
  <p>Menü <span class="ui">File &rarr; Export Song to Disk&hellip;</span> (<kbd>⌘</kbd><kbd>E</kbd>):</p>
  {shot("export.jpg", crop=(496, 365, 492, 190), markers=[(1, 509, 411), (2, 509, 447), (3, 509, 505), (4, 974, 538)], width="76%")}
  {legend([
      (1, "Format", "WAV, AIFF, FLAC, Apple Lossless, MP3, AAC, Ogg Vorbis oder Opus."),
      (2, "Qualität", "Bittiefe (verlustfrei) bzw. Bitrate (komprimiert)."),
      (3, "Bereich", "Ist der Cycle an, wird nur der gelbe Bereich exportiert, sonst der ganze Song."),
      (4, "Export", "Speicherort wählen &ndash; fertig."),
  ])}
  <table class="simple">
    <tr><th>Wofür?</th><th>Empfehlung</th></tr>
    <tr><td>Weitergeben, Handy, Streaming</td><td>MP3 320&nbsp;kbit/s oder AAC 256&nbsp;kbit/s</td></tr>
    <tr><td>Archiv, Weiterbearbeitung</td><td>WAV 24-bit oder FLAC 24-bit</td></tr>
    <tr><td>Apple-Geräte, verlustfrei</td><td>Apple Lossless (ALAC)</td></tr>
    <tr><td>Möglichst kleine Dateien</td><td>Opus 96&ndash;128&nbsp;kbit/s</td></tr>
  </table>
  {tip("Stumm geschaltete Spuren werden nicht exportiert, Solo wird berücksichtigt &ndash; exportiert wird genau das, was du hörst. "
       "Am Ende werden 2 Sekunden angehängt, damit der Hall ausklingen kann.", "note")}
</section>

<section id="keys" class="pagebreak">
  <h2><span class="chap">13</span> Tastenkürzel</h2>
  <div class="two">
  <table class="simple keys">
    <tr><th colspan="2">Wiedergabe</th></tr>
    <tr><td>Play / Stop</td><td>{keys("Leertaste")}</td></tr>
    <tr><td>Aufnahme</td><td>{keys("R")}</td></tr>
    <tr><td>Zum Anfang</td><td>{keys("Return")}</td></tr>
    <tr><td>Takt zurück / vor</td><td>{keys(",")} {keys(".")}</td></tr>
    <tr><td>Cycle</td><td>{keys("C")}</td></tr>
    <tr><td>Metronom</td><td>{keys("K")}</td></tr>
    <tr><th colspan="2">Ansicht</th></tr>
    <tr><td>Library</td><td>{keys("Y")}</td></tr>
    <tr><td>Smart Controls</td><td>{keys("B")}</td></tr>
    <tr><td>Einrasten (Snap)</td><td>{keys("G")}</td></tr>
    <tr><td>Zoom</td><td>{keys("⌘", "+")} {keys("⌘", "-")}</td></tr>
    <tr><th colspan="2">Spuren</th></tr>
    <tr><td>Neue Spur</td><td>{keys("⌥", "⌘", "N")}</td></tr>
    <tr><td>Spur löschen</td><td>{keys("⌘", "⌫")}</td></tr>
    <tr><td>Spur hoch / runter</td><td>{keys("⌥", "⌘", "↑")} {keys("⌥", "⌘", "↓")}</td></tr>
    <tr><td>Mute / Solo</td><td>{keys("M")} {keys("S")}</td></tr>
  </table>
  <table class="simple keys">
    <tr><th colspan="2">Bearbeiten</th></tr>
    <tr><td>Rückgängig / Wiederholen</td><td>{keys("⌘", "Z")} {keys("⇧", "⌘", "Z")}</td></tr>
    <tr><td>Alle Regionen auswählen</td><td>{keys("⌘", "A")}</td></tr>
    <tr><td>Ausschneiden</td><td>{keys("⌘", "X")}</td></tr>
    <tr><td>Kopieren / Einfügen</td><td>{keys("⌘", "C")} {keys("⌘", "V")}</td></tr>
    <tr><td>Duplizieren</td><td>{keys("⌘", "D")}</td></tr>
    <tr><td>Teilen</td><td>{keys("⌘", "T")}</td></tr>
    <tr><td>Löschen</td><td>{keys("⌫")}</td></tr>
    <tr><th colspan="2">Datei</th></tr>
    <tr><td>Neu / Öffnen</td><td>{keys("⌘", "N")} {keys("⌘", "O")}</td></tr>
    <tr><td>Speichern</td><td>{keys("⌘", "S")}</td></tr>
    <tr><td>Speichern unter</td><td>{keys("⇧", "⌘", "S")}</td></tr>
    <tr><td>Audio importieren</td><td>{keys("⇧", "⌘", "I")}</td></tr>
    <tr><td>Song exportieren</td><td>{keys("⌘", "E")}</td></tr>
    <tr><th colspan="2">Maus</th></tr>
    <tr><td>Scrollen / horizontal</td><td>Mausrad / {keys("⇧")}+Mausrad</td></tr>
    <tr><td>Zoomen</td><td>{keys("⌘")}+Mausrad</td></tr>
  </table>
  </div>
  <p class="small">Unter Windows: {keys("Strg")} statt {keys("⌘")}, {keys("Alt")} statt {keys("⌥")}, {keys("Entf")} statt {keys("⌫")}.</p>
</section>

<section id="help" class="pagebreak">
  <h2><span class="chap">14</span> Tipps und Problemlösung</h2>
  <dl class="faq">
    <dt>Ich höre nichts.</dt>
    <dd>Master-Lautstärke oben rechts prüfen, Mute/Solo der Spuren prüfen. Die App nutzt das Standard-Ausgabegerät des
        Systems &ndash; ggf. in den System-Toneinstellungen das richtige Gerät wählen und die App neu starten.</dd>
    <dt>Die Aufnahme bleibt leer bzw. es kommt eine Meldung zum Mikrofon.</dt>
    <dd>Mac: <i>Systemeinstellungen &rarr; Datenschutz &amp; Sicherheit &rarr; Mikrofon</i> &rarr; Thomis GaragenBand erlauben.
        Windows: <i>Einstellungen &rarr; Datenschutz &rarr; Mikrofon</i>. Außerdem den richtigen <span class="ui">Input</span> wählen.</dd>
    <dt>Es pfeift oder koppelt.</dt>
    <dd>Monitoring ist über Lautsprecher aktiv &ndash; Kopfhörer verwenden oder Monitoring ausschalten.</dd>
    <dt>Die Aufnahme ist leicht verschoben.</dt>
    <dd>Geräte haben eine kleine Verzögerung. Region einfach mit ausgeschaltetem Einrasten (<kbd>G</kbd>) zurechtschieben.</dd>
    <dt>Es klingt verzerrt.</dt>
    <dd>Pegelanzeigen dürfen nicht rot werden: Record Level, Spur- oder Master-Lautstärke reduzieren.</dd>
    <dt>Zu viel Hall.</dt>
    <dd>Ambience/Reverb der Spur oder im Master-Reiter herunterdrehen (siehe Kapitel&nbsp;9).</dd>
    <dt>Ich habe mich vertan.</dt>
    <dd><kbd>⌘</kbd><kbd>Z</kbd> &ndash; beliebig oft.</dd>
  </dl>
  <p class="end">Viel Spaß beim Musikmachen!</p>
</section>
"""

CSS = """
@page { size: A4; margin: 16mm 15mm 18mm 15mm;
        @bottom-center { content: counter(page); font: 9pt -apple-system, 'Segoe UI', Helvetica, sans-serif; color: #888; } }
* { box-sizing: border-box; }
body { font: 10.5pt/1.5 -apple-system, 'Segoe UI', 'Helvetica Neue', Helvetica, Arial, sans-serif; color: #1d1d1f; margin: 0; }
h1, h2, h3 { line-height: 1.2; }
h2 { font-size: 19pt; margin: 0 0 10px; color: #1b3d73; border-bottom: 2px solid #d7e3f5; padding-bottom: 6px; }
h3 { font-size: 12.5pt; margin: 16px 0 6px; color: #1b3d73; break-after: avoid; }
h2 { break-after: avoid; }
.chap { display: inline-block; background: #2f7cf6; color: #fff; border-radius: 6px; padding: 0 9px; margin-right: 8px; }
section { margin-bottom: 14px; }
.pagebreak { break-before: page; }
.nobreak { break-inside: avoid; }
figure { margin: 10px auto 12px; break-inside: avoid; }
figcaption { font-size: 9pt; color: #555; text-align: center; margin-top: 5px; }
.shot { position: relative; width: 100%; background-repeat: no-repeat; border-radius: 6px;
        box-shadow: 0 1px 6px rgba(0,0,0,.35); border: 1px solid #111; }
.marker { position: absolute; transform: translate(-50%, -50%); width: 20px; height: 20px; border-radius: 50%;
          background: #ff9f0a; color: #000; font: bold 10.5pt/20px -apple-system, 'Segoe UI', sans-serif; text-align: center;
          border: 2px solid #fff; box-shadow: 0 1px 4px rgba(0,0,0,.6); }
.marker.inline { position: static; transform: none; display: inline-block; }
table { border-collapse: collapse; }
.legend { width: 100%; margin: 4px 0 8px; font-size: 9.8pt; break-inside: avoid; }
.legend td { padding: 3px 6px; vertical-align: top; border-bottom: 1px solid #eef1f6; }
.legend td.num { width: 30px; }
.legend td:nth-child(2) { white-space: nowrap; width: 1%; }
.simple { width: 100%; font-size: 9.8pt; margin: 6px 0 10px; break-inside: avoid; }
.simple th { text-align: left; background: #eaf1fb; color: #1b3d73; padding: 5px 7px; }
.simple td { padding: 4px 7px; border-bottom: 1px solid #eef1f6; }
.keys td:last-child { white-space: nowrap; }
kbd { display: inline-block; min-width: 18px; padding: 0 5px; margin: 0 1px; border: 1px solid #b9bec7; border-bottom-width: 2px;
      border-radius: 4px; background: #f6f7f9; font: 9pt/16px -apple-system, 'Segoe UI', sans-serif; text-align: center; }
.ui { font-family: Menlo, Consolas, monospace; font-size: 9.2pt; background: #eef2f8; padding: 0 4px; border-radius: 3px; }
.box { border-radius: 6px; padding: 8px 11px; margin: 10px 0; font-size: 9.8pt; break-inside: avoid; }
.box.tip { background: #eaf7ee; border-left: 4px solid #34a853; }
.box.note { background: #eaf1fb; border-left: 4px solid #2f7cf6; }
.box.warn { background: #fdf1e7; border-left: 4px solid #ff9f0a; }
ol.steps li { margin-bottom: 5px; }
pre { background: #f4f6f9; border-radius: 6px; padding: 8px 12px; font-size: 9.3pt; }
.small { font-size: 9pt; color: #555; }
.two { display: grid; grid-template-columns: 1fr 1fr; gap: 18px; align-items: start; }
#library .two { grid-template-columns: 38% 1fr; break-inside: avoid; }
.faq dt { font-weight: bold; margin-top: 10px; color: #1b3d73; }
.faq dd { margin: 2px 0 0 0; }
.end { text-align: center; font-size: 13pt; color: #1b3d73; margin-top: 30px; }
.toc ol { font-size: 12pt; line-height: 1.9; }
.toc a { color: #1d1d1f; text-decoration: none; }
.cover { height: 255mm; display: flex; flex-direction: column; align-items: center; justify-content: center; text-align: center;
         background: linear-gradient(160deg, #3a62a8 0%, #233c6c 100%); color: #fff; border-radius: 10px; margin: 0; }
.cover h1 { font-size: 38pt; margin: 18px 0 6px; }
.cover .subtitle { font-size: 16pt; opacity: .9; margin: 0 0 30px; }
.cover-text { font-size: 12pt; opacity: .85; }
.cover-foot { margin-top: 60px; font-size: 10pt; opacity: .7; }
.cover-logo { width: 160px; height: 160px; }
.toc { break-before: page; }
"""


def find_chrome():
    candidates = [
        "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
        "/Applications/Chromium.app/Contents/MacOS/Chromium",
        r"C:\Program Files\Google\Chrome\Application\chrome.exe",
        shutil.which("google-chrome"), shutil.which("chromium"), shutil.which("chromium-browser"),
    ]
    return next((c for c in candidates if c and os.path.exists(c)), None)


def main():
    page = ("<!doctype html><html lang='de'><head><meta charset='utf-8'><title>Thomis GaragenBand – Benutzerhandbuch</title>"
            f"<style>{CSS}</style></head><body>{CONTENT}</body></html>")
    html_path = os.path.join(HERE, "manual.html")
    with open(html_path, "w", encoding="utf-8") as f:
        f.write(page)
    print("wrote", html_path)

    chrome = find_chrome()
    if not chrome:
        print("Chrome/Chromium not found - open manual.html in a browser and print it to PDF.")
        return 0
    pdf_path = os.path.join(DOCS, "UserManual.pdf")
    subprocess.run([chrome, "--headless=new", "--disable-gpu", "--no-pdf-header-footer",
                    f"--print-to-pdf={pdf_path}", "file://" + html_path], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print("wrote", pdf_path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
