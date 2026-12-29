BATUTA 1.84.8 - MIDI to orchestra, for every DAW

Install
  1. Quit your DAW (Logic Pro, Ableton Live, Cubase…).
  2. Unzip "Batuta 1.84.8.zip". Put the Batuta-1.84.8 folder in your Documents folder. Keep the older
     Batuta folders there too: the build borrows their JUCE files.
  3. Open Terminal (Cmd+Space, type Terminal, Enter), paste this line and press Enter:
       cd ~/Documents/Batuta-1.84.8 && bash build_mac.sh
  4. Wait for "Done. Batuta 1.84.8 is installed."
  It installs Batuta as an Audio Unit and a VST3 (Logic, Ableton Live, Cubase, Studio One, Reaper, Bitwig, FL Studio,
  Digital Performer...) and the Batuta app. Then: Batuta's song menu > Set up your DAW.

New in 1.84.8:
- A line sent on reaches the next instrument: the flute playing the violas' line, sent to Piano 1, now gives it those
  notes (before: Piano 1 got what the flute had of its own, nothing).
- An instrument's fader in the Console moves what you hear: the balance of the idea that plays it in that section (the
  snare of the percussion idea, from the rhythm idea's panel, before: no effect). It shows that level too.
- Menus open next to what you clicked, inside Batuta's window (the section's menu opened outside, away from its button).

New in 1.84.7:
- A new rhythm idea replaces the whole rhythm, your notes included: the bars you wrote by hand for the instruments playing
  the old rhythm (the clarinet's edited arpeggio, the flute's bars you had cleared) are part of what it asks to replace.
  The melody's bars stay. A new lead does the same for the melody's instruments. With ideas only it asks only when you
  have notes of yours there; otherwise it simply replaces.
- Deleting notes in a close-up no longer takes out notes of the next bar: a note that already crossed the bar line as
  played (a downbeat played a little early) leaves the next bar alone. Only a note you made longer takes those bars.

New in 1.84.6:
- Choosing an idea where something already plays its part (an idea of that kind, your orchestration's voices, notes you
  wrote for its instruments) asks: Replace or Add on top. Replace: the new idea plays that part with its own instruments;
  what played it, and the bars you wrote for them, go. Add on top: both play. Then the orchestrator's check, as always.
  In Ideas and on the Podium alike (the rhythm and lead buttons, an idea on bars). Working with ideas only, it just plays.
- Send to an instrument that already plays there asks: Replace (the line takes its place there) or Second track (its part
  stays on its track, the line plays on its second track; load it in Backstage > instrument > Playing > Second track).
- What you change on the Orchestration page shows on the Podium: the instruments whose voice changed (who plays it, its
  rhythm) lose the bars you had written for them there; the others keep theirs.
- Orchestration rhythms follow the ideas' rule: a chord you let go of before the bar ends keeps its rhythm to the end of
  the bar (or to your next chord).
- No more "yours" mark on hand-written bars.
- Auto quantize (Find the rhythm): a rolled chord (its notes coming in one after another, over up to a quarter second) is
  one chord, on the beat where its last note lands; and it takes out playing up to 140 ms early (was 100).

New in 1.84.5 (from the list of things that made no sense):
- Bars you wrote in an instrument's close-up follow a new harmony: reharmonize or correct a chord and their notes move
  to the nearest notes of the new chords (the melody you marked stays as you wrote it).
- The Second voice card stays in one octave for the whole phrase: it no longer jumps an octave where the line crosses
  the instrument's lowest or highest note. (The duet in thirds keeps moving with the tune, as a duet does; the send
  "the chord note under it" holds its note through passing notes since 1.84.4.)
- Changing an idea asks only where you orchestrated with voices and put an idea on top. Working with ideas only, a new
  idea simply replaces the old one.
- An instrument you marked Melody says so on its card ("Your melody"), even when its job there is another one.
- Hits on Auto that play off-beats say so on the Speed row ("Auto: off-beats"); 1/8 is a hit on every eighth.
- The melody you marked is read from the line you wrote, not its card's Double (+ 8va or + 8vb).
- Bars you wrote by hand are easy to see on the Podium: tinted in the family's colour with "yours" on them; click to
  open them (Batuta's version gives a bar back).
- One Undo takes back one thing: edits merge only while you drag (a fader, a curve, a note), never two clicks in a row.

New in 1.84.4 (your report of 20 Dec 12:09, the flute):
- Sending again from the same instrument to the same one replaces what it sent before, whatever it was (the same line
  or a harmony). Your song had two sends from Violin I to the flute (first "the chord note under it", later the same
  line), and the older one hid the newer: the flute hopped between chord notes. Now the newest plays (songs from
  before too).
- "The chord note under it" is a real second voice: it holds its note while that note is still in the chord and
  under the tune, instead of jumping to a new chord note under every passing note.
- A sent line goes into the instrument's range as one line (the whole line moves by an octave if it must), so it no
  longer jumps an octave in the middle of a run.
- Your melody counts everywhere: mark an instrument Melody (its group, on the Orchestration page or its card) and, where
  there is no tune line, it is the melody: a Melody card on the trumpets doubles it, a Second voice or Counter-line card
  writes around it, as with a tune you recorded. (Your report of 12:26: the horns were your melody, the trumpets' Melody
  card had nothing to play.)
- Reharmonize listens to the melody (your tune, the instrument you marked Melody, or the top of the chords you hold):
  chords that rub a semitone against a melody note that lasts are left out, and "fit my notes" keeps the melody on top
  of your piano part as you wrote it (only the chords under it move).
- Horns' + 8va (any card's Double) now doubles the bars you wrote in the close-up too.
- Stage: the list of who plays shows everyone who sounds (the trombones next to the horns were missing), with the group
  you gave them, in Backstage's order.
- Mixer fine-tune: an instrument that sounds without a fader of that idea now gets its fader (handle and all) in the
  group it plays in.

New in 1.84.3 (your rules):
- Following: what follows plays what it follows, always (sends, voices). Change the follower yourself (the violas made
  a harmony of the cellos they follow) and your notes stay, alone: the cellos don't change, and the cellos' note at
  that moment doesn't come back on top. A note you took out of the follower stays out.
- Ideas: picking a rhythm idea (or a melody, or a percussion idea) where the section already has one asks first:
  "You already have a rhythm idea in A. Change it?" Change it: the new idea plays with its own instruments. Where you
  orchestrated with voices, the voices doing that job hand it over (your rhythm voices for a rhythm idea, your melody
  voice for a melody); your other voices stay.
- Your groups count: on the Orchestration page, the group you give the instrument leading a voice (Melody, Rhythm...)
  is what that voice is. Violin I made Melody: a card on Violin II (Second voice, Counter-line) writes around it, as
  with ideas, and plays beside your voices.
- "Send the picked notes to..." opens only where to send them (it showed the articulations first).
- Every list and menu of instruments follows Backstage: keys and harp, strings, brass, woodwinds, choir, percussion
  A to Z (Send to, the voices' Who, Close-up's instrument, Ideas' instrument lists, the cards' players, Expression).

New in 1.84.2 (your reports of 20 Dec):
- Sending follows for real: send the violin's line to the flute (or the cello's to the horns), then reharmonize, change
  the key or the idea, and the flute plays the violin's new notes at once, new notes in between too, as an idea or a
  card would. It follows into bars you kept by hand too (notes you wrote there yourself stay). Sending the same
  instrument to the same one again replaces the old send (no doubled notes). Your earlier sends follow this way too.
- Close-up: clicking a note (to pick it or hear it) no longer changes it. Before, the smallest wobble snapped it to the
  grid and made those bars "yours", so they stopped following (that's why the horn missed the cello's middle note).
- Timpani: its card has Speed now (1/2 to 1/32, triplets too) with Hits; the timpani plays a hit on every step.
- Timpani close-up: only the notes a timpani has (within the range set in Backstage), names that don't overlap.
- Mixer > fine-tune: an instrument that sounds without a fader in that idea (notes sent to it, the timpani) shows its
  meter and says "plays" instead of "rests".
- The curve panel's Up / down shows where the curve sits in the section (0 to 127) and stays there when you let go.
- Recording a tune when the song already has chords and bass: the sections keep playing while you record (only the
  instruments playing the tune go quiet). Before, everything went silent.

New in 1.84.1 (protecting your songs: fixes from the code audit):
- A new song, a demo, or a MIDI file you open no longer saves over the song you had open: its first Save (Cmd+S) asks
  for a name. (Before, Cmd+S wrote the new song into the last song file you'd opened.) Saving under a name that's
  already taken still asks before replacing it.
- A song file that's damaged or isn't a Batuta song now says so, and your song stays as it was. (Before, it said
  "Opened", kept the old song and tied it to the broken file.) The same for copies in Bring back.
- Each song keeps its own safety copies (Music > Batuta > Recovery). Before, all new songs made in one Batuta shared a
  folder, so one song's copies could push out another's.
- If a safety copy can't be written (a full disk), Batuta tries again every 10 seconds, and after three failures tells
  you to save with Cmd+S.
- Opening or importing a MIDI file with no tempo at bar 1 starts at 120 BPM and changes where the file says (it used
  the first tempo from the very start).
- Every MIDI, score and template export checks that the file was really written. If not, it says so, and dragging
  into your DAW (Logic Pro, Ableton Live, Cubase...) doesn't hand over an old file.
- Tests: the old ensemble checks now follow the Podium-is-gold rule (bars you wrote by hand play even outside the
  ensemble; turning the instrument off in its section rests them). All 232,850 launch checks pass.

New in 1.84 (voices made easy to see: your ideas 1, 2 and 4):
- Podium: a third view, Voices, next to Sketch and Orchestration. Your notes take the colour of their voice, and each
  voice shows a tag at its first note with who plays it: click the tag to change the players.
- The bottom bar shows your voices as coloured chips. Pick notes, then click a chip to move them to that voice
  (or "+" for a new voice). With nothing picked, a chip selects all of that voice's notes.
- In the Voices view, the right panel shows one card per voice, with its colour, who plays it ("Who"), and its rhythm.
  Arrows step through the sections. "+ Add a voice", "Split again", and "Back to the idea here" are on the same page.

New in 1.83.11 (your reports of December 17, evening):
- Curves: Up / down and Intensity in the curve panel now change only this curve, in the section you're in (they changed
  every curve in every section). If an old song still has the old all-curves setting, a button there clears it.
- A section playing two or three notes at once (a divisi: violas or celli splitting a chord) no longer sounds louder:
  each note is sent a little softer (two notes 86%, three 80%), so the chord sounds as loud as the single line around it
  (your report of 20:34: viola and cello louder where they played two notes). Strings, brass and woodwinds; keys and
  harp keep their velocities.

New in 1.83.10 (your report: section A stuck at bar 32):
- The last section can be made shorter. A new song is 32 bars long, and the last section was always stretched back to
  the song's end, so A could never end before bar 32. Now, when you drag its end (or set its length) earlier: if the
  bars after it are empty, the song ends there too; if there's music after it, those bars become a new section.
  Cmd+Z undoes either.

New in 1.83.9 (library maps, checked against the manuals and the published delay table):
- Cinematic Studio Woodwinds: full articulation switching by CC58 from its manual's table (sustain, legato on / off,
  repetitions, staccatissimo, staccato, sfz, trills, flutter tongue, marcato), legato sent early by speed
  (220 / 130 / 90 ms) and short notes 60 ms early. Keep the Key Switch CC at 58 in its Config page.
- Cinematic Studio Brass: short notes 60 ms early, as the manual says.
- BBC SO Professional: every technique sent early by its own amount (legato, long, shorts, marcato, trills...), per
  instrument, from the published track-delay table (Spitfire publishes none; these are users' measurements).
- Berlin Woodwinds (SINE): legato, shorts and sustains early per instrument. Berlin Strings and Brass (SINE): shorts.
- Heavyocity NOVO: a map for the section instruments (Violin, Viola, Cello, Bass) with the five articulations the
  manual lists; NOVO and FORZO timing.
- Removed a doubled set of maps (EastWest, Sonuscore, Cremona, Session Strings, SINE) that showed twice in the list.

New in 1.83.8:
- Every menu that lists instruments (Send to, who plays a voice in Orchestrate, who plays your figure, the instrument
  cards, the close-up, Outputs, Curves, one instrument live) follows the Podium's order, under the group titles
  Strings, Brass, Woodwinds, Keys & harp, Voices, Percussion.
- Ideas: the Instruments filter is back: leads for strings, rhythms for brass, and so on.

New in 1.83.7 (your report of December 16, 22:13):
- Send to: notes you picked keep playing on the new instrument even when the source changes its idea (the Violin II
  figure you sent to the oboe stopped when the violins took "Soaring octaves").
- Send to also lands in bars you kept by hand in the close-up: the sent notes join yours there (bar 1 of the oboe
  skipped your tune for that reason).
- Right panel: clicking an instrument's group ("Rhythm", "Melody", "Flourish", "Percussion") opens its menu. The row
  covered it before. The group decides its Mixer fader (MELO, RHYT, FLOU, PERC), its light and its curve.

New in 1.83.6 (your reports of December 16, evening):
- Runs in the close-up: WRITE > Run up (or Run down, Arpeggio, Slide), then drag on the notes from where it starts to
  where it lands, then pick its notes: Auto (as fast as it takes to fit), 1/8, 1/8 triplets, 1/16, sextuplets, 1/32,
  1/32 triplets. It starts from the note before and lands on the note after. Drag the run's first or last note (higher,
  lower, earlier, later) and the run is written again between them. Esc cancels.
- The Podium shows the instruments that play in the sections on screen: a string-quartet section shows its four, not
  the whole orchestra. The others are behind "+ more", and come back as soon as you turn one on.
- A section's edge goes past bar 32: hold it at the score's right side and the view grows with it.
- Close-up articulations are dark and readable; the chosen one is dark with light letters.
- Deeper colours on the cream paper: notes, drum hits, curves, velocity stems, selected notes and the accents.
- An instrument you turn off in a section rests there, your written bars too (they come back when you turn it on).
- Recording past the last section makes it longer, instead of a new B section.
- Close-up quantize: Auto (finds the rhythm you played), 1/4, 1/8, 1/16, 1/32 and triplets. It quantizes at once,
  note ends too, and is kept right away.
- Clicking a group's name ("Rhythm") in the right panel opens its menu.
- 1/32 on every speed choice (instrument cards, the percussion card, "How fast").
- Click the close-up's bar numbers to move the playback there; double-click plays from there.
- The close-up no longer lags or sticks when you move the mouse; the curve sliders follow the mouse at once.
- Smaller X on the open instrument.
- Scrolling or zooming while playing: the view stays where you put it for 6 seconds.
- Bass notes recorded after splitting the voices go to the lowest voice (your report: the contrabass missed bars 2
  and 4). The same note twice in a voice plays once.

New in 1.83.5 (orchestrating by voices, as in Orchestral Tools' Eclectic):
- Sketch shows each note in its voice's colour (right-click > Orchestration > Voice colours in Sketch turns it off).
- A note two voices share: right-click > Orchestration > Also in > Voice N (it shows half in each colour).
- Podium, Sketch, Orchestrate panel: one row per voice, in every section. Click a voice: tick the instruments that play
  it (the first leads; the menu stays open to pick several), or choose a colour, or Nobody (the idea plays it).
  The first voice you give in a section keeps the idea playing around it.
- Colours: instrument combinations for one voice (Violins I and II, Flute and oboe, Horn and cello, Cellos and basses...).
  Save your own: click a voice > Save these instruments as a colour. Yours are under A colour, for any voice, any song.
- Who plays this note: right-click a note > Orchestration > Who plays this note here: the same menu, for its voice.
- More (in each section) still opens the full card: rhythms, finding the voices again.

New in 1.83.4:
- A rhythm idea on a section that plays your own orchestration alone: Batuta asks. On top (your orchestration stays,
  the idea plays around it), Replace (the idea plays instead), or Cancel. Before, nothing seemed to happen.
- Sketch: pick some notes, right-click > Orchestration > Voice 1, 2, 3... (or press 1 to 8). On the Podium, in
  Orchestration, you then choose who plays each voice.

New in 1.83.3:
- The old Sections page can't show any more. A click on the idea's name under a section (the strip at the bottom), a
  section's name in the score, and the other places that still opened it now go to the Podium on that section.

New in 1.83.2:
- Fixed: an articulation you chose in the open row (e.g. Violin II to Spiccato) was lost when the row folded. Now it
  is kept, and anything you change there is kept however you close it.
- The open instrument covers the whole score (under the ruler): taller notes, and taller Velocity and curve lanes.
  It is on the Podium's paper (cream, the same colours as the score).
- Zoom with the faders, as always (the - Fit + buttons are gone). Click the instrument's name for another one.
- While you draw a curve (the mod wheel in the row, or a group's curve under the score) its value shows, 0 to 127.
- The group curves under the score are taller; a curve made big is much taller.
- A curve made big: its tools in the right panel, as on the old Lights page: Up / down, Intensity, Smooth, Reset,
  what it sends now, and the Shapes (Off, Auto, More, Mine). Done makes it small again.
- The ruler: the time signature no longer covers the next bar's number.

New in 1.83.1:
- Fixed: 1.83.0 did not build on the Mac (one line only the test tool can use). Nothing else changed.

New in 1.83.0 (the redesign you approved, plus the fixes below):
- The score (Podium, Orchestration): click an instrument's name and it opens in its row: its notes, then an
  Articulation lane, Velocity and the curve (Mod wheel or Volume). Zoom with - Fit + at the row's top right; click the
  name again (or the X) and it folds back. The right panel becomes that instrument's tools: Edit (Select, Pencil,
  Erase, Artic.), Write (Run up, Run down, Arpeggio, Slide, Trill, Tremolo), Notes (Quantize, Whole section, Send the
  picked notes to...), Two tracks on a doubled instrument (Track 1 / Track 2, and move the picked notes to the other),
  Dynamics, Shape, Listen (Hear it, Solo, Loop), Batuta's version and Done. No "Why?" any more. The close-up window is
  gone (the percussion section's extra instruments still open their steps as before).
- Orchestration shows the beats in the grid, and the time signature on the ruler (where the view starts, and at each
  change), as in Sketch.
- Curves and Tempo, two new buttons in the bottom bar (next to Follow tempo): hidden until you want them. Curves shows
  four lanes under the score: Melody, Rhythm, Flourish, Percussion. Click a lane's name to make it big and draw:
  every instrument in that group follows it. Tempo shows the tempo lane.
- The Lights page is gone (its curves are under the score). The pages: Stage, Podium, Ideas, Mixer, Backstage.
- Mixer: one card per section (its idea and its lead together), with four faders: MELO, RHYT, FLOU, PERC. Each
  instrument is on the fader of its group here: the dot you choose in the Orchestrate panel, else as it plays. The
  pianos are no longer a group of their own, and a flourish is on its section's FLOU fader (no separate flourish
  card). The ||| button opens each instrument, as before. Songs you mixed before keep their balance.
- The group dot also picks the curve the instrument follows.

New in 1.82.9 (included in 1.83.0):
- Live plays your figure as the playback does: a 1-bar figure over a longer chord loops its one bar on fine steps
  (before: every note moved to the nearest 1/32), your strong notes stay strong, and while the music plays it keeps the
  bar's grid (a chord pressed a little early no longer starts the figure early or cuts the bar's last note).
- Fixed: recording chords with no tune in the section (One finger too), keys from the split (C4) up were sorted as
  another hand: a chord lost its bass, or went whole into the Bass line. Each chord now stays together in Chords, with
  its bass an octave below its lowest note.
- No section is made on its own: the last section ends with the song (a new section there: right-click a bar >
  Split at bar N).
- The mod wheel range on an instrument's card works when the dynamics go out on CC11 too (it was CC1 only).
- Mixer: a new instrument with a library loaded inside Batuta has its fader (more tracks: each a little narrower).
- Orchestrate panel: the button by each instrument is its group only (Melody, Rhythm, Flourish, Percussion), and the
  text beside it says that group (not its job).

New in 1.82.8:
- The checks of 15 Dec, against the build whose checklist you passed (1.72.7): what Batuta plays is the same, except
  what you asked for below.
- A bass you hold in your sketch is held: the cello and contrabass no longer strike it again every two bars.
- A note you stretch past its bar in the close-up takes those bars (Batuta's notes inside it go; bars you wrote stay).
- Fixed: after you shortened the last section (dragging its edge), the rest of the song had no section, so your notes
  there were silent. The bars after it now get a section of their own (the same idea).
- Backstage, Mixer, Orchestration and the menus list each instrument once: the solo strings are the Solo tracks under
  Violin I, Viola... (no separate Solo violin...), and Celesta shows once (the free slot is it).
- Orchestration: "+ solo" (or first chair, small section) on a card gives the instrument a row of its own under it
  ("Violin I Solo"), with the notes it plays, only in the sections where it plays.
- "One instrument, exactly as you play": in the score's order with the families, and each instrument's versions
  under it (Violin I Solo...): pick one and only that track plays; record and the take goes to it ("Who plays it: Solo"
  in those bars).
- The card: Speed is a row of its own under the rhythms (Auto, 1/2, 1/4, 1/8, 1/8 triplet, 1/16, 1/16 triplet), for
  every figure that moves; it stays once you pick a figure, whatever plays at that moment (before, it could hide).
- Mixer: the flourish channel has a meter (the instruments that play it, while its section plays).

New in 1.82.7:
- The lights switch your groups: where you put instruments in a group (their dots), its light turns them off and on
  in that section, also in sections you orchestrated and with your own ideas (no idea to choose). Built-in ideas: the
  lights as always.

New in 1.82.6:
- Orchestrate panel: a dot by each instrument: its group in this section (Melody, Rhythm, Flourish, Percussion), or
  "In every section". It decides the Mixer fader that moves it (Melody and Flourish: LEAD, Rhythm: RHYT, Percussion:
  PERC) and the light that switches it (Melody, Rhythm, Percussion off: it rests). A ring: as it plays (Batuta decides).

New in 1.82.5:
- Fixed: Logic crashed when you named your idea in "Make it an idea" (and could when naming an orchestration, a rhythm...):
  the name box closed the card waiting for the name. The card now waits under it.
- Your rule: what's written on the Podium is gold. Bars you write by hand always play (they no longer wait while the
  instrument rests or is out of the ensemble there, or in a section you orchestrated).
- Your idea, live: your sequence (the steps between the notes, applied to the chord you hold) and your rhythm, even
  played freely (before: plain spiccato 16ths). A figure's leftover last note no longer makes a bar of its own.
- A card's figure (arpeggios on the cello...) wins over your idea's figure for that instrument.
- Sections: Length makes a section cover the bars that are there (your music stays put); drag a section's edge on the
  strip with its name; right-click a bar: Split at bar N.
- Orchestration: a click in a row moves the playhead there, a double-click opens the instrument. A card you open goes
  back to the screen you were on. The panel has Players and Colour for the section (as on the stage). A version that
  doubles an instrument (+ solo, + chair, + small) shows on its row.
- The panel: INTO (section) FROM (the one before): the transition, for every section after the first.
- Looks: the lights become dots when the tools need the room; Sketch / Orchestration spaced; "auto · key switch" only
  where it fits; bar lines and notes never over the names, and they stop where the instruments end.

New in 1.82.4: THE REST OF THE PERCUSSION
- Orchestration: the percussion beyond the orchestra's own (xylophone, marimba, vibraphone, crotales, tubular bells, field
  drum, timbales, gong, tam-tam, triangle, tambourine, woodblocks, temple blocks, shakers... 34 of them) has a row each
  under Percussion when it plays. Click one: its steps (a tuned one, its notes). Right-click: switch it off here, solo,
  mute, save its MIDI.
- "+ more..." (the last row of Percussion, and "+ more percussion..." in the panel): every percussion instrument by kind
  (tuned, drums, cymbals and gongs, metal, wood and shakers), a tick on the ones playing here. Pick one: it plays in this
  section and its steps open.
- The panel lists them under Percussion with their switches.

New in 1.82.3:
- Fixed: Logic still crashed with 1.82.2 (the ideas list's builder held its room on the audio thread every time it was
  asked). The audio thread now asks a tiny function; the list is built once, on a thread of its own, when Batuta opens.
- The family names fit inside the names column; the glockenspiel is with the percussion.

New in 1.82.2:
- Orchestration: families in the order strings, brass, woodwinds, keys and harp, voices, percussion (the panel and
  the MusicXML score too). A free slot sits with what you chose for it (the choir with the voices).
- The instruments' names show whole (a wider names column); each family's name has a band of its own.
- Zoom in Orchestration: time along the bottom (the same as Sketch), the rows' size down the right (or Option + scroll).
- The panel's card: its words wrap beside Start / Change instead of running under it.
- The beat numbers under the chords show only where they fit.

New in 1.82.1:
- Fixed: Logic crashed as soon as Batuta played (the list of ideas was built on the audio thread, which has too little room for it).

New in 1.82.0: THE PODIUM AS A SCORE
- Sketch / Orchestration (Tab): Orchestration shows every instrument as a row, like a score, in its family's colour
  (strings red, brass gold, woodwinds green, percussion blue, keys and harp violet, voices teal; lighter: higher).
  Grey: it doesn't play in that section. A dot: a bar you edited. Families fold into one row (click the name; F
  folds or unfolds all). "+ N more" shows the instruments that don't play yet.
- The panel follows the section you click in (the pin keeps one): Orchestrate / Idea / Bars, then every instrument
  with what it does there and its switch. Switching one on opens its card (its job). Section menu: rename, length,
  split, join, build, transition, ending...
- The four lights (Melody, Rhythm, Flourish, Percussion) of the section you're in, at the top right of the score;
  on the ruler, each section's lights as dots after its name.
- Click a row: the instrument opens in place with Close-up's tools (percussion as its step grid). Edits are kept as
  you make them (Cmd+Z undoes); Back to Batuta's, Done. The Close-up window, the Notes tab and the Sections button
  are gone (every Close-up now opens in the score).
- Right-click: notes (velocity, up/down, longer, shorter, quantize, legato, find the rhythm, move to a line, Send to,
  Make it an idea, keyboard shortcuts); a row (open it, its card, solo, mute, save its MIDI); a section on the ruler
  (its menu); the tempo lane under the rows (a section's tempo, ritardando, accelerando).
- Send to: picked notes (of your sketch, or of an instrument) to other instruments: the same line, a harmony (a
  third above or below, a sixth below, an octave below, the chord note under it) or moved. They follow the original,
  or are their own copy.
- Make it an idea: your notes become the idea (they leave the sketch; the chords stay).
- 25 more instruments: alto and bass flute, English horn, E-flat and contrabass clarinet, saxophone, piccolo
  trumpet, bass trombone, euphonium, cimbasso, solo violin, viola, cello and bass, sopranos, altos, tenors, basses,
  celesta, harpsichord, organ, guitar, electric bass, synth pad, synth bass. Off until you switch one on (your songs
  play as before); in the score export with their transpositions. Batuta Link: outputs after the instruments moved
  (saved projects are moved for you).
- Volume you draw: in an opened instrument, the curve lane switches between the mod wheel and the volume (CC7, only
  where you draw it).
- Drag an instrument's name to your DAW: its MIDI. Keep an orchestration as yours and use it in any section or song
  (Orchestrate: Keep as mine, Mine). Backstage imports Cubase expression maps too.

New in 1.81.0: MAKE IT AN IDEA
- Select the notes of a figure you played (a bar or a few) on the Podium: Make it an idea. Name it, pick who plays
  it (it starts with the instruments that played it) and its articulation (from how it moves, or one you choose),
  only your figure or with the bass and held parts of the idea you played it over.
- It plays your figure on every chord, keeping its shape: the chord notes it climbs, and the notes between them (a
  note of the key stays in the key; a note leaning into a chord tone leans into the new chord's).
- Live: hold chords and it plays your figure on each (Make it sets LIVE to it). In the song: the section where you
  played it plays it (a lead on the same instruments comes off). It joins Ideas (Mine) and your library, for every
  song.

New in 1.80.0: ORCHESTRATE, FIXED AND GROWN
- An instrument on several voices (picked first or added with +) plays every voice it's on. Before, an instrument
  added with + played only the last voice it was on, and it counted as rhythm.
- An instrument on the tune and on other voices: the card asks: One track (divisi), or The tune on a second track
  (Batuta asks you to load it: its own track plays the other voices, the copy plays the tune).
- The Mixer shows what your orchestration plays: the tune's instruments (doubled ones too) in the tune group, the
  others in the rhythm group. The Orchestra's on/off switches work where you orchestrated: switch on an instrument
  and it plays its idea's part with your voices (on a voice's job it doubles it); switch one off and it's silent.
- Only my voices: the other instruments rest; they are no longer switched off, so your Mixer choices stay.
- ON TOP (card): a percussion idea and runs over your voices, also with Only my voices.
- Rhythms on a voice get the articulations from how they move (8ths staccato, fast strings spiccato, a tune
  legato), not the idea's.
- Arpeggios go over the whole chord (from the voice's lowest note, an octave up), not only that voice's notes.
- Live, as Smart plays an idea: the highest key is the tune (its voice, in that voice's register), the lowest the
  bass, the keys between the chords. Make it switches How you record to Smart.
- The card fits 8 voices: the rows get slimmer, then the roll smaller; the voice chips have their dot beside the
  name.

New in 1.79.0: HIT POINTS AND THE TEMPO HELPER
- Song menu, Your DAW: Hit points and the tempo helper. Moments in the picture the music must hit, in seconds:
  add one at the cursor, by its time (12.5, 0:12.5 or a timecode 00:00:12:12), or from your DAW's markers (a MIDI
  file). Name them. Strike it: the orchestra accents it (whoever plays strikes, a held note struck again), with the
  crash and a timpani stroke. Just a mark: only for the tempo helper.
- They stay at their time when the tempo changes; each shows where it falls (bar, beat, on the downbeat).
- The tempo helper: the tempos (60-180) that put your hit points on downbeats within a frame. Use it: the song at
  that tempo (set your DAW to it too).
- Red flags on the Podium's ruler (click one: the card).
- The rhythm grid: one button per beat (quarter, 8ths, triplet, 16ths, 16th triplets, 3 over 2 beats), so 2 bars
  fit; Your figure fits in NOTES.

New in 1.78.0: ORCHESTRATE, LIVE
- In a section you orchestrated, playing live follows your choices: your keys go to your voices (the top key to the
  top voice, the bottom key to the bass, the others to the nearest), each on its instruments, in its rhythm.
  A grid or a preset plays on the chord you hold, with its accents; your figure follows that chord. Instruments in
  no voice: the idea around it plays them, or (off) nobody.
- Articulations from the rhythm, live too: fast short notes on strings spiccato, short notes staccato, held ones
  sustain, a tune legato.
- Recording as Orchestrate: a piano where you haven't orchestrated yet; your orchestration where you have.
- Backstage, Playing feel: Chords for a tune alone, on or off. Off: where you play only a tune, Batuta adds no
  chords of its own (the harmony plays only chords you played or named).

New in 1.77.0: YOUR RHYTHM GRID
- In the Orchestrate card, a voice's rhythm opens its grid: a preset fills it, then change any step. Each beat
  divided in 1, 2, 3, 4 or 6 (8ths, triplets, 16ths, 16th triplets, mixed), or 3:2 (three over two beats).
  Click a step: a note, accented, held from the step before, a rest. 1 or 2 bars. Notes: the chord, top, bottom,
  up, down, broken. Swing. Colour notes on or off.
- From the notes you picked: select a figure you played in the roll: its rhythm, accents and shape become the
  voice's rhythm, and its shape follows every chord (Notes: Your figure).
- Save as my rhythm: My rhythms, at the top of the preset menu, in every song.
- Same for all voices. Clear.
- Start from (Strings, Woodwinds, Brass...) adds up: Strings + Brass, each voice played by both.

New in 1.76.0: ORCHESTRATE (you decide what plays what)
- Orchestrate is Batuta's main way of working now (it was Magic piano). Your sketch stays exactly as you played it:
  your voices, and who plays each one in each section, are kept beside it. Change anything, any time.
- The Podium's panel has a fourth tab, Orchestrate: your notes in their voices' colours; select notes and move them
  to a voice (or press 1-8); every section with who plays each voice there. Click a section's name: the Sections
  window. Click a voice, or Edit: the Orchestrate card on that section. Idea: a section back to its idea. Same: the
  same as the section before.
- The Orchestrate card opens on what you chose, to change it.
- Ideas stay as they are, for when you're short of time (their extras too).

New in 1.75.1
- Held chords: an idea that swells its chords (long notes that grow) holds a chord you wrote for two bars as one
  swell. It was struck and swelled again at every bar line.
- Magic piano: while you record you hear a piano (Piano 1, your keys as you play them), not the idea.
- Ideas: a section you made with Magic piano says "Your orchestration" (with the idea around it, if it plays).
  Rename gives it your own name.
- Close-up: a note you click or move on a second track is heard on the second track, with its own articulation
  (it was heard on the first track).
- A bass pushed off the beat for a few bars still strikes the first beat of the push: no small silence at the bar line.

New in 1.75.0
  - Magic piano. Podium > How you record > Magic piano: play your piano part on the whole keyboard; when you stop,
    the Magic piano card opens on those bars (also: pick bars > Magic piano... in the Bars panel). Batuta finds the
    voices; drag a box over notes (or click, shift-click) and move them to any voice, or make a new one (keys 1-8).
    Each voice: one instrument or several (the first leads, the others double it), and a rhythm from a library of
    50 (held, pulses, accented 16ths such as 3+3+3+3+2+2, gallops, syncopations, film ostinatos, arpeggios,
    oom-pah / march / waltz, measured tremolo). Start from an orchestration colour, then change anything.
    The rhythm restarts each bar; a chord change between hits is struck when it comes; the notes it writes keep
    their lengths (spiccato 16ths stay spiccato). Your own lines (voices played as written) are now legato when
    they sing.

New in 1.74.1
  - Articulations by phrase, as an orchestrator marks a part. For the notes you play, how long you held each key no
    longer decides (you play on one patch, often a legato patch): Batuta reads the phrase itself, its rhythm, its
    shape, where it breathes. A sung phrase is one slur (quick pickups, turns and triplets included); quick repeated
    notes and quick arpeggios inside it are played short; a detached phrase keeps one bowing (staccato, or spiccato
    when fast); marcato only on real accents (a syncopated long note, a clearly louder note on the beat); held chords
    sustain. Your legato notes are held into the next one so the legato patch connects them.
  - Cinematic Studio Strings and Brass: articulations switched by CC58, from each manual's table (every articulation,
    legato on / off with it). Keep the Key Switch CC at 58 in the library's Config page. Woodwinds: needs a tester.

New in 1.74.0
  - Find the rhythm. Quantize now has Auto (the new default): Batuta works out, beat by beat, the 8ths, 16ths,
    32nds and triplets you meant (mixed in one phrase), takes out playing early or late, and tidies the lengths
    (legato stays legato). In the score, Quantize Auto (Q). In a close-up, Quantize > Find the rhythm.
    Scores you export (MusicXML) and the score view get the same pass, so played triplets are written as triplets.
  - Carry on from your mod wheel. Where your recorded mod wheel stops, Batuta keeps your level for a bar, then eases
    into its own dynamics (no jump). Just before your wheel starts, it eases toward it. REC menu: on or off.
  - BBC SO Professional maps: the note says BBC SO's own keyboard calls the first key C-1 (the same key as C-2 in
    your DAW (Logic Pro, Ableton Live, Cubase...)).

New in 1.73.0
  - Keep my voices (Podium > Bars): your piano part split into its voices, each on its own instrument, exactly as you
    played it. Strings, woodwinds, brass, strings with the flute on top, horns and low strings, or your own choice for
    each voice. More voices than instruments: the inner ones share one (divisi). The idea keeps playing around your
    voices, or switch it off to hear only them. Each voice becomes one of your lines; hear each one before you keep it.
  - My palette (Podium > Bars): save how bars sound (the idea, its lead and percussion, the players, the colour, the
    knobs and every instrument you changed) under a name, on this computer. Use it on any bars, in any song.
  - Four new transitions between sections (Sections, the menu between two sections): string run, harp glissando,
    brass rip, falling run. They follow the chords and land on the new one. Choose the run's notes (the chord's scale,
    pentatonic, whole tone, chromatic, harmonic minor) and its length (1 or 2 beats, or a bar).

New in 1.72.8
  - Podium > Notes: the Velocity slider follows a drag (before: only a click moved it). One Cmd+Z undoes it.
  - "Batuta's chord lengths again in these bars": the apostrophe shows correctly (before: "Batutaâ€").
  - Playing feel > Timing of this track: "Use the library's" sits beside "Yours…", no longer on top of the ms value.

New in 1.72.7
  - An instrument that answers the tune (Horn anthem: "the violins answer in the gaps") rests where there's no tune.
    Before, with only chords recorded, Violin I held a D in every bar.
  - A lead idea on top shows as "+ Horn anthem (lead)", and trying other ideas live says once that it stays on top
    (− Lead on the section takes it off).

New in 1.72.6
  - Reharmonize (and every other window): Use these chords now closes the window at once (before: in your DAW the
    chords changed and the window stayed open).
  - The bars you picked ("Bar 8 · G7") no longer show on top of an open window.
  - Your tune in the Reharmonize window stays inside its box (a note held past the bars ran under the text).
  - The message after it says "New chords in bar 8" for one bar (before: "bars 8–8").

New in 1.72.5 (Smart follows your two hands)
  - Smart: your left hand is the bass and chords, your right hand the tune, wherever they are. The split moves with your
    hands. A chord played alone stays a chord (before: its top note went to the lead). A melody note still held as you
    play the next stays the tune (before: it joined the chords and the accompaniment jumped). The second voice under
    your tune plays in Smart too, and your tune alone doesn't fire the percussion. What you record follows the same rule.

New in 1.72.4
  - A solo left on now shows on every page: a red "SOLO · Viola ×" under the logo (two names, then "+1" and so on).
    Click it: every solo is turned off and everything plays again (Cmd+Z puts the solos back).
  - Close-up from a LIVE card in a song with no sections yet: it opens at bar 1 (before: nothing happened).

New in 1.72.3 (your notes name the chords)
  - On the Podium, move, add, delete, lengthen or re-pitch notes of your Chords, Bass or Pad lines: every chord they touch
    is named again from its notes, even one you set with Reharmonize, a film move or Correct chord. The bass moved to
    the third: Bm/D. A seventh added: Bm7/D. A ninth: Cadd9. The B down to B-flat in G B D: Gm. D under C E G: C/D.
    The chord keeps its root while your notes allow it. The tune never renames a chord. Cmd+Z undoes both together.
  - Backstage, Second track: its line now says each track has its own fader in the Console.

New in 1.72.2 (a fix)
  - An instrument with a second track (Cello and Cello 2, say): in the Console, its own track keeps the rhythm and now has
    its fader in the rhythm idea's Fine-tune panel (before: it said "rests" there, with no fader). Cello 2 (the tune) keeps
    its fader in the lead's panel. Each fader moves only its own track; pan, M and S move both.

New in 1.72.1 (your notes follow the chords; the last chord; film moves from your chord)
  - YOUR NOTES FOLLOW THE CHORD: when you correct a chord, use a reharmonization (any mood or film move) or drag a
    chord's length, the notes you played for the harmony on the Podium (chords, pads, bass; never the tune) move to
    the new chord: each to the nearest note of it, the lowest to its bass. Before, only the playback changed and the
    Podium kept your old notes. A note held over a chord's edge is cut there; one chord now held where there were two:
    your notes there become one held note. Notes outside the chords you changed don't move. Cmd+Z undoes it all.
  - THE LAST CHORD (and one before an empty stretch) CAN BE DRAGGED: point at its end on the CHORD row and drag.
    Longer: your notes of that chord are held to the new end; past the song's end, bars are added. Shorter: your notes
    are cut there. Before, only the line between two chords could be dragged.
  - FILM MOVES START FROM YOUR CHORD: the first chord of the bars you picked stays exactly as it is (its 7th, its
    bass), and the move goes on from it (Major third up from your D: F sharp). Only moves that start on a chord like
    yours are offered (a move from a major chord, on a major chord). Before, a move could change your first chord too,
    and with it the movement from the chords before. "Two keys at once" is now your chord, then the one a half step
    up over the same bass.

New in 1.72 (half time and double time, chord lengths on the Podium, film-score reharmonizing)
  - HALF TIME AND DOUBLE TIME: Ideas > a rhythm, percussion or full-ensemble idea > "Rhythm speed in Opening"
    (or "Percussion speed"): 0.5x, 1x, 2x. 0.5x plays the rhythm's figures twice as long (one bar of the pattern over
    two), 2x twice as fast. Your tune never changes speed. The chords, bass, figures and drums still follow your
    chords bar by bar. It's for the section you're on (or the bars picked, or the whole song, as Apply to says), and
    live. The section's name shows it: "Candlelight 0.5x". At 1x everything plays exactly as in 1.71.3.
  - DRAG CHORD LENGTHS ON THE PODIUM: on the CHORD row, point at the line between two chords (it turns blue) and drag
    it, to the half beat (Ctrl: the 16th). One chord gets longer, the other shorter; drag all the way and one takes
    the other's place (two chords in a bar become one for the whole bar). The orchestra follows. A chord you set
    shows in red. It's kept when you add or delete bars, transpose, save and reopen. Double-click a chord > "Batuta's
    chord lengths again in these bars" undoes it there (or Cmd+Z right away).
  - FILM SCORE REHARMONIZE: Podium > pick bars > Reharmonize... has a second row, FILM SCORE: Wonder, Heroic,
    Nostalgia, Sadness, Mystery, Menace, Tension, Peace, Love. Each holds the chord moves film composers use for that
    feeling (64 in all: chromatic mediants, the Lydian lift, the rising borrowed cadence, the Neapolitan, the
    tritone, the lament bass...), moved into your key or onto your chord. Batuta only offers the ones your tune fits
    (its notes stay chord tones or good colours), with the feeling written under each. A move can change how long the
    chords last (three chords over two bars, one chord over both): drag them on the Podium after if you like.

New in 1.71.3 (second tracks in Close-up)
  - CLOSE-UP EDITS EACH TRACK: an instrument with its second track playing (Violin I keeps the rhythm, Violin I 2
    plays the tune) shows two buttons at the top of Close-up: Violin I and Violin I 2. Violin I shows and edits its
    rhythm (before, Close-up showed the tune there and the rhythm was nowhere); Violin I 2 shows and edits the tune.
    Keep my edit saves it for that track only (before, an edit there played on both tracks, the same notes twice).
    Violin I 2 follows Violin I's mod wheel, shapes and pedal: change those on Violin I. Hear it plays both tracks as
    the song does (before, the second track was silent while you listened); Solo, only the one you're on.
    Edits you made before 1.71.3 in bars where Violin I had both parts now stay on Violin I (its rhythm): if one was
    a tune, write it again on Violin I 2.
  - SECTIONS: the card says "the rhythm here + Violin I 2 plays the lead (Close-up: both)" where it has both.
  - CONSOLE: the Rhythm column lists Vln I (its rhythm), the Lead column Vln I 2. Before, Violin I showed only in
    the lead, and its rhythm had no fader.
  - BACKSTAGE > PLAYING: Second track and Versions side by side. One under the other, the strings' panel ran under
    the bottom bar (the Versions line and How it plays them were hidden): fixed.

New in 1.71.2 (your report of 6 Dec, and Batuta Link removed)
  - YOUR KEYBOARD AFTER TRYING IDEAS: trying an idea in Ideas (pointing at it, or Play it) plays the whole idea, so it
    switched your keyboard from One line to Keyboard in two. It never switched back: on the Podium a tune played below
    C4 went to the chords. Now leaving Ideas gives you back the One line you had chosen (your report of 19:27).
    The same on the Sections page: changing a card in the LIVE column plays the whole idea while you're there, and
    leaving Sections gives you back One line. (If you chose Keyboard in two yourself in the Live menu, it stays.)
  - DRAG MIDI GIVES EVERY TRACK: the small section, first chair and soloist versions and the extra percussion
    (xylophone, triangle...) are in Drag MIDI too, not only in Export MIDI. Its arrow lists every track in Backstage's
    order: versions under their instrument, the extra percussion with the percussion.
  - SECOND TRACK, INSIDE BATUTA: when an instrument has the rhythm and the tune at once ("Before the orchestra plays"
    suggests a second track), accepting it makes "Violin I 2" (or any instrument) inside Batuta: the same instrument
    and patch, loaded by itself. It plays the tune where Violin I also has the rhythm; Violin I keeps the rhythm. It
    shows in Backstage (the instrument's row: "+ Violin I 2", and Playing > Second track: open its instrument, or
    remove it), has its own track in Drag MIDI and Export MIDI right after its instrument, and follows its
    instrument's fader, mute and solo. (Before, it needed a copy of the track in your DAW with Batuta Link.)
    Backstage > Playing > Versions is the new name of the small section / first chair / soloist outputs.
  - BATUTA LINK IS GONE: Batuta plays your instruments inside it, and Drag MIDI gives every track. The installer
    removes the old Batuta Link plug-ins. Gone with it: Backstage > ... > Second tracks, Names from your DAW, Forget
    which tracks were linked; the warning about paused DAW tracks; the 27-track template (Set up your DAW now lists
    the tracks Drag MIDI gives you). "On its DAW track (Batuta Link)" in the loading menu is now "Nothing loaded".
  - Messages say where things are now: Backstage (was Outputs), Lights (was Expression), Console (was Mixer, also in
    Undo), song menu > Your DAW, Live menu > Cymbal crash. The Stage's Orchestration panel says what plays the part.

New in 1.71.1 (your check of 5 Dec)
  - PLAYING FEEL fits its panel again: with the sixth switch (Rest where I rest), the last box, "I write legato notes
    early", hung below the panel, over your track list. The panel is taller now. Nothing else changes.

New in 1.71.0: 526 new ideas (2,500 in all) and "Rest where I rest"
  - 2,500 IDEAS. The 526 new ones come after the 1,974 you had, in three new groups in Ideas:
    - PULSES WITH AIR (Rhythm, 180): chords on rhythms with rests in the bar, not wall-to-wall eighths or sixteenths:
      breathing eighths, tresillo, push and rest, bursts of three, heartbeat, dotted push, call and answer, bounce and
      float... on strings, high or low strings, pizzicato, brass, woodwinds, piano, harp, strings and winds, hybrid. 40
      of them move (ostinatos that breathe). Names start with "Air:".
    - RHYTHMIC ARPEGGIOS (Rhythm, 200): arpeggios that combine a movement (up, down, up and down, broken, in thirds,
      falling thirds, pedal, in and out, turns) with a rhythm of runs and rests (gallop climb, run and stop, bursts,
      climb and land, 3+3+2 with breaths, syncopated...), for action and adventure. Names start with "Arpeggio:".
    - HARMONISED LEADS (Lead, 146): your tune in three or four voices, the harmony always in the song's key (soli):
      brass, strings, woodwinds, horns and strings, reeds, low strings, brass and strings, bells and keys... in 3rds and
      6ths, close triads, strict parallels, the tune in the middle, smart harmony, open voicing. Names start with "Soli".
  - REST WHERE I REST (Playing feel, off until you switch it on): where you lift your hands for a beat or more (no chord,
    pad or bass note held), the harmony, pads and bass rest too, even in an arpeggio or a pulse: a chord you cut before
    the bar is cut in the playback and in Drag MIDI too. Your tune and the percussion keep playing; sections where you
    played no chords are left alone. Batuta doesn't record your sustain pedal, so it goes by the keys you hold.
  - NOTHING ELSE CHANGES: the 1,974 ideas you had play note for note as before (checked one by one, on three songs,
    written and live), your songs open with the same ideas (they're saved by name), and with Rest where I rest off the
    playback is the same as 1.70.7.

New in 1.70.7 (your report of 4 Dec, 21:11)
  - LIVE ON ONE INSTRUMENT PLAYS EXACTLY YOUR KEYS. With "One instrument, exactly as you play", the instrument now plays
    the keys you hold, as you hold them: a chord on the piano is the whole chord. Before, the section's job for that
    instrument (its rhythm, how many notes it plays) was put on your keys, so a chord held on Piano 1 came out as one
    note of the section's piano part. Instruments that play one note at a time (flute, trumpet...) still take your top
    note. Nothing else changes: every other live mode, playback, recording and Drag MIDI are note for note as in 1.70.6
    (checked by replaying 14 of your reports with both versions).

New in 1.70.6 (your checks of 4 Dec)
  - THE CHORDS QUESTION ("keep your chords, or use Batuta's?") comes only right after you record a melody over your own
    chords. Opening a song, an older one too, never asks.
  - "BRING YOUR SONG BACK?" comes only when Batuta opens empty and a song closed in the last hour (its track deleted in
    the DAW by mistake). It no longer asks every time a song opens. Batuta's copies are still in the song menu >
    Bring back a song.
  - A TRACK THAT MAKES NO SOUND: when Batuta sends notes to an instrument inside it and nothing comes out (no sound
    loaded in it), Batuta says so, naming the track. For a Solo, First chair or Small section track it offers to let
    the full section play instead. (Your String quartet was played on the Solo tracks, which made no sound.)
  - CHANGING THE ENSEMBLE keeps what you added: when the new ensemble leaves out an instrument you switched on yourself
    (your bass drum), Batuta asks whether to keep it, instead of switching it off without a word.
  - A PLAYER'S CARD changes the section of the song you're in (what you hear on playback). After trying an idea it
    changed only LIVE, so your piccolo rested on its card still played back. A switch at the top of the card,
    "Section A | LIVE", changes only what your keys play when you want that.

New in 1.70.5 (your checks of 3 Dec, night)
  - FINE-TUNE'S "Copy to..." MENU in the new look (it was the only menu still grey-blue).
  - BACKSTAGE: the piano's (and the timpani's) explanation moved to the Articulations tab, where it has room (at 12
    points it ran under Copy · Paste · Profiles and Test it); the five "Loudest note" buttons fit inside the panel.
  - BACKSTAGE: A SECOND TRACK CAN BE REMOVED AGAIN. Pick it (a small section, first chair, solo, or an extra percussion),
    Instrument tab, click Plays: change which version it is, or "Remove this track". Since 1.70.0 that menu could no
    longer be reached. Cmd+Z brings the track back.
  - The automatic check now also finds text running into a button, and long notes over several lines.
  - IDEAS: A PERCUSSION IDEA WHOSE INSTRUMENTS ARE SWITCHED OFF SAYS SO. When the ensemble there leaves out its
    instruments (for example "Strings and piano" has no bass drum or toms), the idea used to stay silent without a
    word. Now an amber line under the idea names them, with a "Switch them on" button (Cmd+Z undoes it), and a
    message tells you when you apply it. Nothing in the sound changes unless you press the button.
  - IDEAS: a layer's description stays under its name and never runs under the buttons (when it's longer, point at
    the layer to read it). While you hear an idea, "previewing" takes the place of the label at its right instead
    of being written over it.
  - SECTIONS: on an instrument's card, a long section name is cut with "..." before the buttons, and the bars and
    idea layer go on their own line under it.
  - IDEAS, CHECKED ON ALL 1,974 IDEAS (a new check draws every one):
    . The idea's name has the whole width: the favourite, Similar and Save as mine moved into the Preview's header,
      beside its play button (308 long names were cut with "...").
    . A long description gets a third line (33 ideas were cut after two).
    . Apply to: when the idea's name doesn't fit beside "- Rhythm  - Lead  - Perc", those buttons go up to the first
      line, where the bars were (point at the section to see its bars).
    . The layer buttons (e.g. "Arp. up-down 1/16T", "a 10th below") take the room the layer's name doesn't need, so
      neither is cut.

New in 1.70.4 (your checks of 3 Dec, evening)
  - THE MIXER'S METERS WORK: each fader has a meter beside it (green, yellow near 0 dB, red over it) with a fine line
    for the peak of the last 2 seconds: in Fine-tune each instrument, on the Console the groups of the section that
    plays now, and Master (left and right; its peak in dB under it). They show what you hear, after the faders. Before
    1.70.4 the meters were drawn but never received the sound. Measuring changes nothing in the sound.
  - ZOOMED IN ON A FAMILY, A CLICK ON A PLAYER OPENS ITS CARD (as in the whole hall). Before, the name tags on the
    seats took the click and changed who plays it; that choice is on the card (Who plays it).

New in 1.70.3 (your checks of 3 Dec, afternoon; one change in sound: Batuta's suggested chords hold across bars)
  - IDEAS: the "- Rhythm", "- Lead" and "- Perc" buttons on the picked section in Apply to work again (since 1.70.0 the
    section's card took their click). A new automatic check finds any button hidden under a bigger clickable area on
    every page: these three were the only ones.
  - BATUTA'S CHORDS OVER SEVERAL BARS (when your tune plays alone): one box across the bars, as your own chords, and
    their notes are held across the bars (before: the same chord struck again in every bar), suggested and kept.
  - STAGE > ORCHESTRATION: "What changed" shows three parts at a time again (with the 12-point text it had room for one,
    so it looked empty); the colour buttons and the Selected part box are more compact.

New in 1.70.2 (your checks of 3 Dec; the sound engine is the same as 1.69.15)
  - TWO TEXT SIZES ONLY, as you asked: titles 15, everything else 12 (buttons, labels, numbers, the small capitals).
    Buttons, rows and boxes were resized so every text fits at 12. The two very big numbers stay big: Tap tempo's BPM
    and the Live screen's section name. The short capitals of narrow columns (a Close-up lane's name, DRAW, a Mixer
    group's name) are in Inter capitals, as Lexend Zetta is too wide at 12 for them.
  - FINE-TUNE: each fader's group shows as a line in the group's colour (Rhythm gold, Lead coral, Piano lavender,
    Percussion green), with the same colour by the group's name in the top row; a gold dot: another version plays it.
  - SECTIONS: a cell's marks (your change, the bars you edited) sit after its words, never on top of them.
  - STAGE (the Logo look): the ring around the part you picked is centred on its seats.
  - STAGE: with a card open, clicking a player in the list on the left (or in the hall) opens that player's card. Before,
    a hidden button of the Sections page could answer instead and save the tempo map as a MIDI file.
  - IDEAS: Edit MIDI is the same size as the button above it.

New in 1.70.1 (fixes to the new look from your checks; the sound engine is the same as 1.69.15)
  - TEXT IS NEVER SQUEEZED. Before, a text too long for its box was drawn narrower (down to 70% of its width), so the
    spacing between letters changed from place to place. Now every text keeps its real shape; where one didn't fit,
    the layout gives it room.
  - ONE TYPE SCALE EVERYWHERE: 9, 10.5, 12, 13, 15 and 20 (before, 18 different sizes, like 11.5 or 13.5, sat side by
    side). The Zetta labels have one letter spacing (and a tighter one only for the narrow lane names in the Close-up).
  - THE MENUS IN THE NEW LOOK: dark warm glass, Inter 12, a gold tick on what's picked, the current value of a submenu in
    amber, headers in Zetta caps. Tooltips, text fields and scrollbars too.
  - THE CARDS IN THE NEW LOOK: Playing feel (gold sliders and switches), Reharmonize, Variations, Key, Set up your DAW,
    the orchestrator's check, Save first?, Rename, Tap tempo, Notes outside the key, and the Stage's Orchestration panel.
  - THE STAGE CARD ALWAYS FITS: it measures itself first. A long left column drops its two small notes and closes up;
    a long right column (strings: many articulations) packs four or five across. A long articulation name (Double /
    triple tonguing, Staccatissimo) takes two cells instead of being squeezed. Beside the mod wheel, a short title
    (Countermelody) and short words in the drop-down (the whole in its menu).
  - IDEAS: the layer cards never overlap ("As is" over "Edit MIDI"): with many layers the preview gets shorter and the
    cards change to two compact rows, or one row from seven layers. A long idea name in the list takes two lines; a long
    description under a layer shows on hover.
  - A CHORD OVER SEVERAL BARS IS ONE BOX on the Podium (and its name once on Sections). Correct it: all its bars change.
  - THE CHORDS QUESTION IS ASKED ONCE on the Podium ("You played your own chords: keep them, or use Batuta's?"):
    answered, or left when you go to another page, it stays answered until you record new chords or a new tune. And
    after "Keep them" (Batuta's chords), it no longer asks about "your own" chords.
  - SECTIONS: a section that builds shows a small crescendo mark (before, a line across its name); a long idea name
    under a section shows the first idea and "+ 2 more" (the whole on hover); the chord names and the tempo number no
    longer touch.
  - IDEAS: Edit MIDI is the same size as the button above it (the octave), right edges lined up; the line saying what
    each layer does has room again under its name.
  - Checked by a new automatic test on every screen and card: no text cut, squeezed or overlapping another, and no two
    buttons on top of each other.

New in 1.70.0 (the new look: every screen as the approved mockups; the engine is the same as 1.69.15)
  - THE HALL, WITHOUT GLASS. Dark, warm panels over the hall; the same type everywhere (titles 20, headings 15, buttons
    and body 12, small 10.5, tiny 9, labels in Lexend Zetta caps); buttons 28 high, chips 22.
  - THE TOP BAR: your song, the tempo (BPM, its curve, the time signature, the key), the lit Batuta logo centred over the
    piano, undo and redo, and the pages as icons (the page you are on shows its name). Point at an icon: its name.
  - THE BOTTOM BAR: the sections as a strip (a line, a dot, the name, its idea), play, REC, Loop, Follow tempo, the
    knobs of the page (a gold arc, the value under the name), Live, the tools, Drag MIDI.
  - EVERY PAGE REDRAWN as the mockups: the Stage card, the Podium and its panel (Lines, Notes, Bars), Ideas (three
    panels: the list, the idea with its preview and layer cards, Apply to), Sections (the timeline, the columns, the
    cells), Lights (a dark room: the sections, pp to ff, the curve, who follows it, Shapes and Follow), the Mixer
    (plates per section, brass faders), Fine-tune, the Close-up, Backstage (the list, the Instrument, Articulations and
    Playing tabs).
  - MENUS grouped A to Z with submenus; each submenu shows its current value.
  - A NEW ICON for the Batuta app: the orchestra and the baton on black, with BATUTA under them.
  - SMALL ADDITIONS THE MOCKUPS ASKED FOR: in the Podium's Notes panel, Shorter, Longer and Legato for the notes you
    picked; the Sections page has the Stage's knobs.
  - Every button, menu and option of 1.69.15 is still there (a few moved into a menu: see "what changed").

New in 1.69.15
  - THE SAFETY NET. Batuta keeps its own copies of your song in Music > Batuta > Recovery, whatever the DAW saves: a few
    seconds after you stop changing things (in the background, about 2 ms of Batuta's time), and a last one, with your
    instruments, when its track goes. When a Batuta opens without the song you were working on (Logic's undo of a
    deleted track brings it back as it was last saved; a project you didn't save), it offers it back: "Bring your song
    back?". Any copy, any time: song menu > Bring back a song. The newest 30 copies of each song; songs untouched for 30
    days go.
  - DELETE NEVER REACHES THE DAW from Batuta's window: with nothing selected in Batuta it does nothing and says so.
  - NOTES THAT RING ON INTO THE NEXT SECTION. A section's Close-up also shows the first bar of the next section (shaded):
    stretch a note into it and it rings on. A note ringing in from before shows faintly at the start of the next
    section's Close-up. (Batuta never cut such a note; Close-up had nowhere to stretch it to.)
  - THE TIMPANI KEEP THEIR NOTES (your report of 1 Dec, 20:10) WITH A DRUM-STYLE MAP. A map with a key for each articulation (made from the General
    MIDI drums one) replaced every timpani note with its Hit key, so the cascade you saw in Close-up played one note.
    Now such a map replaces the notes only of instruments without pitch (drums, cymbals, untuned percussion); the
    timpani, the glockenspiel and tuned percussion always play their notes. Give the timpani a key-switch (or UACC) map
    to switch its hits and rolls.

New in 1.69.14
  - YOUR RANGE IS THE RANGE BATUTA WRITES FOR. Backstage's Lowest and Highest only folded the notes into your range at
    the end; the engine still wrote and played each instrument within its own built-in range, so a rising horn tune
    fell an octave at Batuta's top (F4, key 77) whatever you set. Now your range is the instrument's range, live and in
    the playback (a tune is still placed in the comfortable middle first; your range is how far it may go).
  - ONLY A WHOLE OCTAVE AWAY MOVES THE PART. Lowest or Highest a whole octave (or two) from the instrument's own note,
    give or take two keys, means "your library has it an octave higher or lower" (1.69.9); anything else is a range.
    1.69.9 to 1.69.13 took six keys off as an octave: your trombone (31-74) played an octave low.

New in 1.69.13
  - HELD CHORDS HOLD OVER THE BAR LINE. When Batuta holds a chord (Sustain, pads, held bass, tremolo) and the chord stays
    the same into the next bar, it's one long note, struck once, not again at every bar line. It's struck again when the
    chord changes, at a new section, and where you struck it yourself (As is, a bar you edited). Tunes, pulses, stabs
    and arpeggios play as before. In the playback, Drag MIDI and the score.

New in 1.69.12 (from your reports of 1 Dec, 10:29 to 11:08)
  - THE TIMPANI ON THE RHYTHM NO LONGER BRINGS IN THE BASSOON. With an instrument off in the ensemble (your Choir, with
    nothing loaded on it), Batuta gives the jobs it would have played to free players. That check didn't count the
    timpani as playing the rhythm, so it gave "the rhythm" to the bassoon too. Now only the jobs of instruments that
    are off are covered.
  - REST STAYS REST. An instrument you put on Rest yourself never takes another's job (the same check took the resting
    bassoon because it had nothing to do).

New in 1.69.11 (from your reports of 30 Nov, 21:03 and 21:09)
  - DIVISI DOES WHAT YOU SELECT ON "AS IS". With an As is idea, Divisi a3 did nothing: the cellos and basses always
    played only your lowest key, the violas one note. Now: Off, one note per section (as before); a2 / a3, up to two or
    three of the keys you play, the cellos and basses too; Library, all of them. Live and in the playback.
  - A KEY YOU CHANGE IN A DRUM'S MAP PLAYS AT ONCE. Live, Batuta works out the drum patterns once and keeps them; that
    memory didn't notice a key changed inside a map (or the Octave, Lowest, Highest in Backstage), so the bass drum
    kept its old key until the song was reopened. Your keys replayed, the Hit key changed halfway (12 to 24): before,
    every hit stayed on 12; now they move to 24 at once.
  - TEST IT PLAYS ON YOUR KEYS: the Octave menu, Lowest and Highest, and the drum note you chose, as the song does.

New in 1.69.10
  - EVERY PERCUSSION INSTRUMENT ON THE KEYS YOU CHOOSE. The percussion section (triangle, tambourine, timbales, gongs,
    cowbells, castanets... all 30 untuned ones) comes with a key map (Symphony Series Percussion's): in 1.69.8 it won
    over the keys you chose in "Notes it plays", so they all played its C2; 1.69.9 fixed the normal hit but not the third
    key (the roll). Now all three keys you choose win. Checked for every instrument, with its key map and without.

New in 1.69.9
  - THE DRUM NOTE YOU CHOOSE IS THE ONE SENT. Console > the bass drum (or snare, cymbals) > "Notes it plays - your kit":
    whatever note or octave you chose, Batuta still sent C1 (the kick of General MIDI), because the drum's built-in map
    (a hit = C1) won over your choice. Now your note wins, for hits, rolls played as fast hits and flams; the map's own
    keys are still used for the articulations you didn't choose a note for (a roll key, an accent key...). The same in
    the CALIBRATE test note and the crash at a new section.
  - A CHORD ON "AS IT IS" PLAYS THE WHOLE CHORD, LIVE. Batuta treated "As it is" as a tune, so with the articulation on
    Auto it sent the Legato key switch with your chord. Legato patches (Spitfire's, most others) play one note at a
    time, so only one note of the chord sounded. Now a chord you hold gets Sustain (Long); a tune you play legato on
    "As it is" (one key over another) still gets Legato. Batuta always sent every note: Divisi wasn't the cause.
  - YOUR LIBRARY'S KEYS. An instrument's range is always the same, but libraries put it on different keys (one has the
    violins' lowest note an octave below another). Backstage > Lowest (or Highest): choose the key your library puts
    the instrument's lowest (highest) note on. An octave or more away from the real note, Batuta moves every note by
    those octaves (the same music, on your library's keys) and tells you. A few keys away (a library missing its lowest
    notes): no move, those notes go up an octave as before. The Octave menu, when you choose one, wins. Drums and key
    switches never move.

New in 1.69.8 (from your report of 30 Nov, 15:16)
  - A PLAYER'S CARD STAYS WHERE IT OPENED. Choosing Rest for the trumpet (on Countermelody) hid a row of the card, so the
    card shrank and jumped down: the next click on the same spot landed on Melody (or Countermelody), and the trumpet
    played again. Now the card keeps its place whatever you choose; it moves up only as far as it must when it grows past
    the bottom of the window. On the stage card, clicking Rest rests it; clicking Rest again gives it back to Auto.
  - THE SAME ON THE SECTIONS PAGE. The player's card there also keeps its top while you change its role, so a card that
    gets shorter (Rest hides the countermelody row) can't slide under your mouse. Tested with your song: trumpet in A,
    Countermelody > Rest > Auto > Rest, every click did exactly that.
  - (This was in the earlier versions too: it showed when a choice changed the card's height. It has nothing to do with
    Spitfire or Kontakt.)

New in 1.69.7 (from your note of 30 Nov)
  - THE PLAYERS' TAGS NO LONGER OVERLAP in a family's close-up (Stage > Strings, Woodwinds, Brass, Percussion,
    Keys & harp), in all three looks: the Hall, the Showroom and the Logo stage. Every tag is placed first, then the
    tags that touch are moved apart, so each one can be read and clicked. A tag moved off its seat keeps a fine line
    and a small dot on the seat. In the Showroom, the bass clarinet's and contrabassoon's tags were hidden right
    under the piccolo's: now each has its own. Nothing else changed.

New in 1.69.6 (from your checklist of 26 Nov: all 116 passed)
  - THE MIXER'S NAMES on one line: each track's short name as on a score (Vln I, Vla, Tpt, Hn, Picc, Fl, B.Cl, Cbsn,
    B.D., Timp...) right over its own fader. A track you renamed keeps your name. Nothing else changed.

New in 1.69.5 (from your notes of 26 Nov)
  - THE PICCOLO, an instrument of the orchestra as the flute: its card, Close-up, Mixer fader and output (above the
    flute). It plays when you give it a part (the ideas don't use it yet).
  - ONE ORDER EVERYWHERE: Backstage, Sections and the Mixer list keys and harp, strings, brass, woodwinds (piccolo,
    flute, oboe, clarinet, bass clarinet, bassoon, contrabassoon), the choir on its own, then the percussion A to Z.
  - THE MIXER'S NAMES no longer overlap (on two heights, track by track).
  - THE REGISTER KNOB is heard on the next chord, even the same chord pressed again.
  - Songs saved with 1.69.4 open with the piccolo added; their bass winds keep their settings (this check caught a fault
    that would have reset them).

New in 1.69.4 (from your checklist and notes of 25 Nov, 23:13 and after)
  - BASS CLARINET AND CONTRABASSOON ARE INSTRUMENTS OF THE ORCHESTRA, exactly as the flute: the same card (players,
    role, figure, articulation, octave, level, double), their own Close-up, Mixer faders among the woodwinds, their own
    outputs (25 and 26, listed under the clarinet and the bassoon), live as every instrument. The ideas that name them
    play them as their layer says (a held pad, the bass...). Your songs and output templates are converted when they
    open: each bass wind's track, map and settings, and the instrument loaded on it inside Batuta, move to its new
    output; every other output keeps its place.
  - EFFECTS IN CLOSE-UP: an effect you recorded shows in every instrument's Close-up (the strings, the timpani, the
    cymbals...): Close-up rebuilt its notes without the effects.
  - Recorded effects light the instruments' own faders in the Mixer's Fine-tune (checked with your song).

New in 1.69.3 (from your notes of 25 Nov, 19:59 and after)
  - A CHORD YOU HOLD IS HELD: a chord held over several bars played again at every barline (Strings held chords).
    Now it's tied on, unless you press it again.
  - THE SAME CHORD STAYS IN ITS OCTAVE LIVE: the keys of a chord arrive a few milliseconds apart, and each half-pressed
    chord moved the next one, so the same chord could jump an octave depending on how your fingers landed. Now a chord
    is led on from the chord before it, not from itself while you press it.
  - LIVE STARTS FRESH WHEN THE SONG STARTS, as the playback does: what you played before pressing play (a stray key) no
    longer moves the octave of the first chord you record.
  - BASS CLARINET AND CONTRABASSOON ARE WOODWINDS: their card has Role (Bass, Harmony, Pad, Melody, Counter-line,
    Rhythm), Plays, Speed, Octave and Level, like the other woodwinds, and the ideas' own roles for them are played (an
    idea's "Bass clarinet holds" is a held pad now, not the bass line doubled). Their tag reads like the others: Bass,
    Pad... or Rest.
  - CLOSE-UP OPENS ON THE EFFECT: double-click an instrument that plays an effect you recorded: Close-up opens on the
    bar of the effect (it opened on the section's first bar, where the effect wasn't).
  - A Mac build fix: a menu label (C#°7) your Mac's compiler refused.

New in 1.69.2 (from your notes of 25 Nov, 14:49 and after)
  - LIVE PLAYS THE SONG'S OWN NOTES: live now plays the same note sequence the playback writes (for the chord parts,
    bass lines, rhythms, drums and most percussion), not a simplified version of it. A chord held across bars keeps
    the moving lines going instead of starting them again each bar. Some parts are still simplified live (tuned
    percussion such as xylophone and marimba, some walking bass lines, running scales into the next chord).
  - EFFECTS YOU RECORDED SHOW WHERE YOU CAN EDIT THEM: their instruments light up in the Mixer, and in Sections each
    instrument's card has "Effects you recorded here" with Take out / Put back / Delete.
  - BASS CLARINET AND CONTRABASSOON have a bass-wind card (Doubles the bass / Holds the bass, and the octave) and tags,
    not "Auto" and not a percussion card.
  - ONE FINGER PLAYS THE KEY'S CHORDS: each key of the song's scale plays its degree's chord (C major: D is Dm, G is G;
    D major: E is Em, F sharp is F#m), and Sections > Live > One finger plays chooses Triads, 7th chords, 9th chords,
    Sus2 or Sus4. A key outside the scale (the black keys in C major) plays a passing diminished chord into the chord
    a half step up (the new default: C sharp plays C#dim7 into Dm), or that chord's secondary dominant (A7), or the
    plain major chord, as you choose in the same menu.
  - CHORDS YOU REHARMONIZE KEEP THEIR COLOURS: change C to Cmaj9 in the Podium and the arpeggios play the 7th and the 9th.

New in 1.69.1 (from your notes of 25 Nov)
  - ARPEGGIOS PLAY THE NOTES YOU PLAY: a C minor triad arpeggiates C, E flat, G; add the 7th, 9th or 11th (or any
    colour, a sharp 11 too) and they join the arpeggio. The movements in the key take your added notes into their
    scale. Where each instrument sits and the voice leading stay as they were. Live and the playback the same.
  - EVERY IDEA THAT MOVES IN THE KEY HAS ITS OWN LINES: each movement (Scale wave, Turns, Falling thirds, Sighs) has 96
    lines now, not one; the 340 moving ideas each have their own (Lost in the crowd and Ice cathedral played the same
    falling thirds). Songs that use them sound different: that is the change.
  - EFFECTS YOU PLAY WHILE RECORDING GO INTO THE SONG: each instrument's notes, as live played them, in the playback,
    the score and the MIDI; a roll or a tutti hold as long as you held its key. Outside a recording they stay live only.
  - SEARCH LOOKS THROUGH THE WHOLE LIBRARY, whatever group, filter or meter is open (it looked only in the open group:
    "interlocking" found nothing while Moving in the key was open).
  - A CARD YOU CHANGE IN LIVE IS HEARD: after "Play and record one line", live played only that line's instruments, so
    your snare (and the idea's strings, bass and drums) stayed silent (your report of 10:34). Changing a LIVE card or
    trying an idea live now plays the whole idea again, and says so.
  - THE SHOWROOM ZOOMED IN: no black beyond the picture's edge (the woodwinds, the keys); the picture always fills it.
  - A FASTER BUILD: the ideas file is in small pieces, so the build no longer sits for minutes on it.

New in 1.69
  - 265 MORE IDEAS, WRITTEN BY HAND (736 hand-written in all, 1,974 ideas in the library). More underscore beds,
    drama, romance, action, trailer, thriller, horror, mystery, war, western, period, superhero, holiday, comedy,
    animation, games levels, sci-fi and documentary, and 17 new themes for your tune ("Theme: courage", "Theme:
    the agent", "Theme: the winter carol"...). Many use the movements in the key, so holding one chord moves.
    Every one has its Use, Feel, Intensity and Mood for the filters. Nothing else changed in the engine.

New in 1.68 (1.67 was folded into this version: everything below)
  - EFFECTS ON KEYS: the lowest octave of your keyboard (C0-B0; Sections > Live menu > Effects on keys to move it or
    turn it off) plays orchestral effects on the chord you hold, in the key: C hit, C# low boom, D swell, D# braam,
    E riser, F fall, F# harp glissando, G timpani roll, G# cymbal swell, A woodwind run, A# stinger, B tutti hold.
    The rolls and the tutti hold last while you hold the key. They play on the instruments inside Batuta and on
    your Links alike, with each library's own articulations, and they aren't recorded.
  - LIVE AND THE PLAYBACK, CLOSER: a figure that walks the scale (broken thirds and fourths, and the new movements)
    starts again on each new chord live, as it does in the playback; before, live could carry on from the last chord
    and play other notes of the scale.
  - HOLD A CHORD, THE ORCHESTRA MOVES THROUGH THE KEY: four new movements on your key's scale, with your chord's notes
    in it: Scale wave (up and down the scale), Turns (round the chord's notes), Falling thirds, and Sighs (a note above
    the chord's note falling onto it: 4-3, 6-5). Live and the playback play them the same. New songs open on one of
    them ("Tides of the key"); the group "Moving in the key" in Ideas has them all.
  - 471 NEW IDEAS, WRITTEN BY HAND for modern scoring: underscore beds, drama, romance, inspirational, action,
    superhero, war, trailer, suspense, mystery, crime, horror, fantasy, sci-fi, games, animation, comedy, holiday,
    western, documentary, period; themes for your tune, tune instruments, percussion. (1,709 ideas in all.)
  - FILTERS LIKE A SCORING LIBRARY: in Ideas, USE (Underscore, Drama, Action, Suspense, Horror, Sci-fi, Trailer,
    Comedy, Games... 22 in all), FEEL (held, flowing, pulsing, driving, stabs, moving in the key), INTENSITY (1 a
    whisper to 5 full force) and MOOD; search finds them by those words too. Every idea has them, the old ones too.

New in 1.66 (from your report of 24 Nov, 15:51)
  - A CHORD STILL HELD WHEN THE RECORDING STOPS KEEPS ITS LENGTH: your second chord, held to the end of the take, was
    cut to a tenth of a beat (the playback had already stopped and its position gone back to the start). Now it lasts
    to where the recording stopped, with its bass.

New in 1.65
  - THE SECTIONS IN LIGHTS: each section is marked on the curves, for the whole orchestra's curves and for a track's: a
    line where it starts, a band in its colour and its name, so you see which section you are drawing in.
  - YOUR DAW'S TEMPO CHANGES, INSIDE BATUTA TOO: a faster section you set in Logic's tempo track was heard only while
    Logic played; Batuta's own playback and editing stayed at one tempo. Now, when Logic stops after playing through
    the change, Batuta takes Logic's tempo changes into the song (as "Learn tempo map from DAW" does, Cmd+Z undoes it).
    Logic at one tempo all along: as before, the song simply takes that tempo.
  - THE TEMPO YOU ARE IN, SHOWN: the tempo box at the top shows the tempo where the playhead (or your cursor) is, with
    the wave sign when the song changes tempo; each change is marked on the Podium and Lights rulers ("150 BPM"), and in
    the Sections tempo lane, as before.

New in 1.64 (from your report of 24 Nov, 10:08)
  - A CHORD HELD OVER SEVERAL BARS SOUNDS ALL THE WAY: with the "As is" ideas (your chords on your attacks), where the
    song's chord changed under a chord you held (a chord you corrected or reharmonized: Gm then Gm9), the parts stopped
    where the first chord ended and the next bar was silent. Now they move to the new chord, or keep holding the same one.
  - YOUR CHORDS, THEN A TUNE: Batuta no longer asks whether to keep its chords as if you had none. It asks: keep yours,
    or replace them with Batuta's, written from your tune (Cmd+Z to undo).
  - A COLOUR INSTRUMENT WITH NO TUNE: a glockenspiel (celesta, harp...) you give the Colour job sparkles on the top notes
    of your chords when the song has no tune line (it was silent).

New in 1.63 (from your reports and notes of 23 Nov, evening)
  - EVERY RECORDED CHORD GETS ITS BASS: chords played legato (each held a moment into the next) lost their bass: Batuta
    took the last chord's lowest key again and wrote nothing (A minor, C and E minor in your take). Now each chord gets
    its own bass, an octave under its lowest key.
  - ONE INSTRUMENT AS IS: every key is a real key: a key of a chord let go stops, struck again it sounds again (before,
    the chord kept ringing as it was and the repeated note wasn't sent).
  - SEVERAL CHORDS IN A BAR: a click picks that chord (not the bar's first), Correct chord corrects it; double-click a
    chord to correct it at once.
  - SECTIONS IN THE TOP BAR: one click from anywhere, between Ideas and Lights.
  - NO TUNE, NO INVENTED TUNE: with chords recorded and no tune line, the playback made a tune of the top notes of your
    chords and the violins and horns held it; live they were silent. Now the tune instruments rest in the playback too.

New in 1.62 (from your reports of 23 Nov, 18:36 and 18:39)
  - THE MIXER ON THE SOUND ITSELF: Batuta sent the right volume (MIDI CC7) the instant you moved a fader, but your
    Symphony Series instruments in Kontakt ignore CC7, so nothing changed. For instruments loaded inside Batuta the
    faders (groups and Fine-tune) now turn the sound up and down, as the pan already did. Measured on your song with an
    instrument inside Batuta: the LEAD fader at -20 dB, the horn 19.8 dB softer; back at 0 dB, exactly as before.
  - A FADER BACK AT 0 dB: nothing was sent at 0 dB, so the instrument stayed at the last level. Now it goes back.
  - "LOUDER OR SOFTER" (Backstage): for an instrument inside Batuta it now moves its volume too, up to 9 dB either way
    (it only shifted the mod wheel, which some libraries hardly follow).
  - YOUR EDITED NOTES FOLLOW THEIR PART: notes you change in an instrument's part (Close-up) now wait where its idea no
    longer gives it a part (you took the lead off, chose another idea), and come back with it. Notes you write on an
    instrument that wasn't playing still always play. (An edit made before 1.62 keeps playing: in your song, open the
    horn's bar 1 in Close-up and choose Batuta's version.)
  - EVERY PART FOLLOWS WHERE YOU PLAY: a part that couldn't move a whole octave stayed where it was; now it goes as far
    as its range allows, with the Register knob too. The pianos didn't follow your hands at all; now they do. Checked
    on every rhythm idea in three octaves: 1,302 of 1,343 parts follow; the others are brass, oboes and bells kept in
    their good range on purpose.
  - Checked on your own two songs, played back as Batuta plays them into the instruments inside it, after the same
    actions you took.

New in 1.61 (from your 1.60 checklist)
  - THE MIXER REACHES AN INSTRUMENT YOU ADD TO AN IDEA: adding a flute or a clarinet to an idea's layer (Ideas) makes
    your own copy of the idea, and the copy started at 0 dB: the faders you had set no longer reached it, and its knobs
    were lost. The copy now keeps the original's faders (the idea's and each section's) and knobs. Checked on three
    demos: a lead's second voice and an ensemble's tune with an added instrument, the fader moved before and after,
    written and live.
  - THE REGISTER KNOB MOVES EVERY INSTRUMENT: chords move smoothly as before; the tune, the second voice, the
    countermelody and the bass now move an octave from three quarters up (or a quarter down). Before, only the tune
    moved, and only at 80%. A lead idea on top keeps the knobs you turn on it (Ideas, the lead shown): before, only the
    rhythm idea's knob counted.
  - OCTAVES ON THE KEYBOARD: chords in one hand position stay in one register. Before, each chord was judged on its
    own: G-B-D just under middle C dropped the orchestra an octave while C-E-G next to it didn't, so the octave came and
    went. Now the register changes only when your hands move most of an octave. Checked: 408 chord changes in one hand
    position, no jumps; three progressions an octave up and down, live against the playback, on all 498 rhythm ideas.
  - A FULL ENSEMBLE: - LEAD AND - RHYTHM: an idea with its own tune can now lose its tune (the rhythm plays alone) or
    its rhythm (the tune plays alone) in a section, in Ideas (next to - PERC), the section menu and the LIVE column.
  - DRUM CARDS: an ostinato, a pulse, 1/4, 1/8, 1/16, a roll, a crescendo roll and a waltz chosen on the bass drum, snare,
    cymbals or toms card are what they play, in the playback and live. Before, only the toms' 16ths did anything.
  - SECOND VOICES ON FAST RUNS: each note of your tune gets its second voice once, when you press it, as the playback
    writes it. Before, it was worked out again a moment later: a note pressed on the beat took a chord note, then
    changed, so the second voice seemed late; and a second voice repeating its note under a new note of the tune was not
    played again. Checked: 5,472 notes of fast runs (96, 132, 168 BPM, legato and detached, every lead with a second
    voice) at 44.1 kHz / 1024 and 48 kHz / 256: every second voice with its tune note, within 2 ms.

New in 1.60 (live and the playback: one engine)
  - LIVE PLAYS WITH THE PLAYBACK'S OWN CODE: held, pulsing, arpeggiated, ostinato, waltz and running-chord parts live are
    now written by the same code that writes the playback, on the chord you hold: the same chord note for each part,
    the same octave, the same register, the same move to the next chord, the same variation for that bar. Before, live
    had its own copy of those rules, and the copy drifted (parts an octave away from the playback, or on another chord
    note). The bass and the timpani follow the playback's choices too (the bass moves to the nearest note; the timpani
    takes the key's home note or its dominant).
  - THE REGISTER FOLLOWS YOUR HANDS IN THE PLAYBACK TOO: the same chord played an octave higher lifts the orchestra live
    and, now, in what you recorded.
  - THE REGISTER KNOB: it moves chord voicings smoothly, up to an octave either way, live and in the playback. Before, it
    did nothing between 20% and 80% and then moved everything an octave.
  - WHAT YOU TRIED IS WHAT YOU RECORDED: recording while trying an idea (Ideas, PLAY IT), the bars you recorded take that
    idea, so the playback is the orchestration you played to.
  - LIVE KNOWS YOUR KEY BEFORE ANYTHING IS RECORDED: from what you've been playing (major, minor or harmonic minor).
  - Checked a new way: three progressions played live, then recorded through REC, then played back, on all 498 rhythm
    ideas, comparing every part's notes and octave bar by bar, with the Register knob low, middle and high.

New in 1.59 (from your report of 22 Nov, 19:19, and your notes)
  - THE PLAYBACK FOLLOWS THE CHORDS YOU RECORD: chords played with no tune line were read as if their top note were a
    tune, so only plain chords were allowed: D, D+, D(add11), D was read as D for four bars and every rhythm idea played
    the first chord all through, unlike live. Chords are now read as you play them (augmented, added notes; a new
    chord type, add11). Checked: three progressions played live, then recorded, on every rhythm idea, bar by bar.
  - LIVE TAKES THE SAME NOTE OF THE CHORD AS THE PLAYBACK: a part playing one or two notes of the chord (the horns on the
    3rd: E over C, C over A minor, A over F) took another chord note live (the 5th). Live now takes the one its job in
    the chord gives it, as the playback.
  - LIVE KNOWS YOUR KEY BEFORE ANYTHING IS RECORDED: runs and broken 3rds live were in C major until the song had notes;
    now they're in the key of what you've been playing. Checked: Dm, B flat, F, C on every rhythm idea: 55 ideas
    differed live from the playback, now 1.
  - YOUR CHORDS AND BATUTA'S BASS: 3 keys or more together stay in the Chords line; Batuta writes the bass on its own
    Bass line, an octave under your lowest key (green, to change as you like). A bass you play well under the chord
    (a pianist's left hand) is still your bass. Recording those bars again gives the new chords a new bass.
  - SECOND VOICES IN THE RIGHT PLACE: a second voice is placed under the instrument that plays the tune, as you hear it
    (a clarinet a 6th below a cello is a 6th below the cello; it sounded a 3rd above), with no octave jumps it doesn't
    need, and its interval counted in a seven-note scale (in a pentatonic key a "6th" landed on the octave).
  - THE SECOND VOICE'S FADER: an instrument you add to the second voice follows the lead idea's faders in the Mixer.
  - TAKE OFF THE RHYTHM OR THE PERCUSSION: next to "- LEAD" in Ideas, in a section's menu and in the LIVE column:
    "- RHYTHM" (the lead plays alone) and "- PERC" (also the idea's own drums and timpani; "+ PERC" brings them back).
  - CLOSE-UP: it opens on the whole section (the idea), with zoom in and out; < > go section by section. QUANTIZE is a
    button again (the picked notes, or everything you see, to the SNAP grid; Q too), and it now works on Batuta's notes
    as well (it only touched bars you had edited before).

New in 1.58 (from your report of 22 Nov, 12:32)
  - NO NOTE LEFT HANGING: when nothing should be playing (your keys up, the pedal up, no playback), 0.4 s later Batuta
    lets go of any note an instrument still has and sends it "all notes off" once, on the channels it played. For the
    instruments inside Batuta and for Batuta Link. A piano held by your pedal keeps ringing; a track you play yourself
    is left alone. (Replaying your report here sends every note-off; the safety net is for what an instrument keeps.)
  - A KEY SWITCH NO LONGER STAYS DOWN: playing a Link's track yourself, the articulation key Batuta taps first had its
    "let go" put before its "press", so the key stayed held (it could sound, or keep the library in that articulation).
  - AN IDEA FOR A FEW BARS OF A SECTION SHOWS AS A.1: choose an idea for a couple of bars inside A and those bars become
    their own section, A.1, with that idea and its instruments, in Sections, the Mixer and live; the rest stays A (a
    second change in A: A.2). All of A picked: A takes the idea. A lead on a few bars goes over A's rhythm in A.1.
  - AN IDEA ON NEW BARS PLAYS: an idea put on bars after your last section (4 new bars you recorded) was kept on bars no
    section played, so clicking it did nothing. Those bars now become a new section with the idea (a lead goes over the
    rhythm before it).
  - REPORTS CARRY YOUR ARTICULATION MAPS and the instruments inside Batuta, so a report replays exactly what you hear.
  - Note: a recording starts where the cursor is. In your report the second recording started at bar 1 (the cursor was
    there), so it replaced your first 4 bars; put the cursor on bar 5 to record the next 4.

New in 1.57 (from your report: harmonies, the cello arpeggio, every meter)
  - A HARMONY LIVE PLAYS THE PLAYBACK'S NOTES ON FAST LINES: a second voice "on the chord" (violas a 3rd above, horns a
    3rd below...) moves to a chord note on the strong beats. Live missed those beats, because a note played by hand is
    a few milliseconds after the beat, and it took the tune key you were still holding in a legato line for the chord.
    Now it allows for the few milliseconds (as the playback does for a take you didn't quantize) and uses the chord your
    other hand holds (with none, the song's chord there). Checked: every lead idea, a fast legato 16th tune, at 87.5,
    120, 143 and 160 BPM: 229 of 229 harmony and doubling lines play the same notes live as in the playback.
  - GLOCKENSPIEL, HARP, CELESTA "COLOUR" ON A TUNE: the playback adds them only on the tune's important notes (strong
    beats, long notes), an octave up. Live added them on every note, at another octave. Now live does as the playback.
    Live can't know how long you will hold a note, so on a slow tune (your last note a beat or longer) it counts the
    note as long.
  - A RHYTHM PART ASKED FOR AN ARPEGGIO ARPEGGIATES: a cello (or any instrument) with the Rhythm job and an arpeggio,
    broken-chord or Alberti movement repeated its bass note, in the playback and live. Now it plays the arpeggio.
  - A FLOURISH "ALL THE TIME" PLAYS LIVE TOO: in the playback its instruments (the violins, say) leave their part for
    the flourish, wave after wave. Live kept their part and only resting instruments played the flourish, every other
    two beats. Now live does as the playback.
  - EVERY TIME SIGNATURE: an instrument's rhythm in bars longer than 4/4 (5/4, 7/4, 12/8...) was cut after 16 steps
    live. Live now carries patterns of up to 32 steps. Checked on all 498 rhythm ideas in 4/4, 3/4, 6/8, 5/4, 7/8, 7/4
    and 12/8: nothing keeps playing after you let go; 14 to 22 ideas per meter differ, the same known kinds as in 1.56
    (below).
  - WHERE LIVE AND THE PLAYBACK STILL DIFFER, AND WHY (the playback is the finished orchestration; live has to answer
    the instant you press a key, without knowing what you will play next):
      the piano's left hand (the playback writes it from the bass line of the whole bar),
      timpani rolls and drum fills (written where the phrase ends, which live can't know),
      tuned percussion (vibraphone, tubular bells) that the playback adds only at certain moments.
  - Batuta Link 1.57 goes with Batuta 1.57 (the build installs both). If they can't share the instruments' channel,
    Batuta keeps playing on its own instead of stopping.

New in 1.56 (live sounds like the playback)
  - LIVE PLAYS WHAT THE SONG PLAYS: live had its own, simpler way of playing an idea, so it could differ from the
    playback of what you recorded. In Interlocking strings, live gave each violin section a four-note chord on every
    sixteenth; the song plays one shimmering line (violins I on the beat, II off it). Marches, waltzes, stabs, 3+3+2
    rhythms, running scales and held chords differed the same way. Now live learns each instrument's rhythm and how
    many notes it strikes together from the song's own arranger, section by section. Checked on all 498 rhythm ideas:
    472 identical; the rest differ only in small voicing details, a piano's left hand, or timpani rolls.
  - ONE TEMPO: with Logic stopped, live played at Logic's tempo while REC and Batuta's playback used the song's. Now
    live, REC and playback all use the song's tempo while Logic is stopped (when Logic plays, everything follows it).
  - A FIRST NOTE A LITTLE EARLY IS RECORDED: after the count-in, a note played just before the first beat was dropped
    (the delay corrections were counted against it). It is kept and goes on the first beat.
  - THE TEMPO YOU SET IN BATUTA STAYS: it was put back to Logic's tempo a moment later. Now the song takes Logic's
    tempo only when you change it in Logic.
  - TAKES STAY WHERE YOU PLAYED THEM: a take whose first note was off the beat (a pickup, a syncopation) was read as
    late, moved by up to three quarters of a beat, and that amount was added to "Takes land late?" each time (166 ms in
    your report). Now only a small delay (up to 150 ms) counts as late, a take no longer changes that setting, and
    the amount it had built up in older songs goes back to none.

New in 1.55
  - ONE DYNAMICS CONTROLLER: CC1, CC11 or both is now one choice for all of Batuta. Choosing it in Lights (the curves)
    or in the Live menu (your mod wheel) sets both. Before, they were two separate settings: changing it in Lights left
    your wheel on CC1.

New in 1.54 (from your report)
  - THE CYMBAL CRASH IS ONLY THE CRASH: the percussion of the catalogue (mark tree, gong, triangle, shakers...) is filed
    under the cymbals inside Batuta, so a hard key crashed all of them (43 outputs at once in your report). Now only
    your Cymbals output crashes.
  - PODIUM: you hear a note when you pick it up, at each new pitch and each new place as you move it, and when you draw
    one, on the instrument that plays that line there (as in the close-up). It was never connected in the Podium.
  - A HORN NOTE LEFT ON: a note heard while editing, then another on a different instrument before the first ended,
    left the first one sounding. It is let go now.
  - A shape pushed past the song's last bar stops there (it shrank to nothing and vanished).

New in 1.53
  - NO MORE SPINNING WHEEL AFTER EVERY CHANGE: with instruments loaded inside Batuta, every edit made Batuta save a copy
    of each instrument's whole patch (megabytes for big libraries) into the file Synthfonia reads, about a second later,
    on the thread that draws the window. Now the patches are copied only when you load or remove an instrument, and the
    file is written in the background. (In the app and in every DAW.)
  - CLOSE-UP, NOTES: you also hear a note at each new place as you slide it in time (and when you stretch it).
  - MIXER, FLOURISH FADER: it now makes the flourish's notes softer too, and silent at the bottom. Before it only sent
    a volume message (CC7), which many libraries don't listen to.

New in 1.52 (the fixes from your checklist)
  - WHAT YOU RECORD PLAYS BACK IN THE OCTAVE YOU HEARD: a clarinet (or any lead) sounded an octave or two higher while
    you recorded than in playback. Live and playback now use one rule: your notes stay where you played them when they
    suit the instrument, an instrument moves by whole octaves only to fit its range, then the idea's own octave. With
    the keyboard in two, the Melody and Bass octave knobs are written into the take too (you heard them). Checked on
    every lead instrument of every idea: 27552 of 27552 notes the same live and in playback.
  - ONE FINGER IN ONLY CHORDS: recording into your Chords line with One finger wrote only the key you pressed. It
    writes the chord you heard now (as with the keyboard in two, Smart and the whole orchestra). On one instrument
    (exactly as you play) and into a tune line, One finger stays out of the way.
  - LOGIC SHOWS "SCORE DESIGN LAB": Batuta's plug-in version was stuck at 1.9.0, so Logic kept its old details (the
    maker "Batuta"). It is 1.52.0 now: Logic reads it again.
  - CLOSE-UP, NOTES: you hear a note when you place it, pick it up and at each new pitch as you move it.
  - CLOSE-UP, MOD WHEEL: no more spikes. A quick stroke could shoot a point to the top or the bottom, and a stroke
    crossing into the next bar drew that bar backwards.
  - CLOSE-UP, SHAPES: drag a shape from the footer (SHAPE) onto a bar: it goes on that bar only. A click still puts it
    on every bar you see (a message says so).
  - MIXER, PAN: a real stereo pan now (the sound moves across), for the instruments inside Batuta. Before it was a
    balance that only turned the far side down: a third of the way across was barely heard. Tracks of your own in
    the DAW get the pan as CC10 (some libraries ignore it: pan those in the DAW's mixer).
  - MIXER, FLOURISHES: the flourish fader works when you play live too (it was only in the song).
  - THE CRASH KEY: only the cymbals crash. Striking the key again for the crash read as a new chord, and the drums and
    the rest of the percussion fired with it.

New in 1.51
  - CLOSE-UP AND LIGHTS ARE ONE CURVE FOR A TRACK: the mod wheel you draw in a bar's close-up is where drawing that
    track in Lights starts, and drawing that track in Lights replaces it (it no longer snaps back to the close-up).
    Drawing the Rhythm or Melody curves (everyone) keeps what you drew in the close-up.
  - A NEW BATUTA STARTS ON A NEW, EMPTY SONG: add Batuta in a new DAW session and it opens on "New song" (it used to
    open on the demo song). A project you saved in your DAW still opens with its own song.
  - THE SECTIONS STRIP'S LINE: the line that follows the playback over the sections at the bottom left pieces of
    itself behind (two lines, half drawn). The whole strip is redrawn now.

New in 1.50
  - THE MOD WHEEL YOU RECORDED ON ONE INSTRUMENT CAN BE EDITED: it goes into that instrument's own curve in Lights
    (pick the instrument there), and you draw over it like any curve. Before (1.48-1.49) it was kept apart and drawing
    in Lights snapped back to it. A take you recorded in 1.48 or 1.49: draw on that instrument's curve once and it
    becomes editable the same way.
  - RECORDING ONE INSTRUMENT AFTER ANOTHER NO LONGER MOVES THE FIRST ONE: recording the clarinet and then the choir
    into the same line used to hand the clarinet's notes over to the choir. Now a take goes into the line you picked
    only if that line is empty or already on the same instrument; otherwise it goes into the instrument's own line
    (named after it, "Clarinet", played by the clarinet). Change "played by" there like any line.
  - SYNTHFONIA SAW "BATUTA ISN'T OPEN" WITH BATUTA OPEN: fixed (a new shared block on the Mac). Install Synthfonia 1.7.1
    with this.

New in 1.49
  - SECTIONS, IN SCORE ORDER: the bass clarinet and contrabassoon are on the Orchestra page now, right below the
    bassoons (before, they were on the More pages). The timpani moved down to the percussion, after the pianos, with
    the bass drum, snare, cymbals and toms. More 1 and More 2 keep the rest of the percussion section.

New in 1.48
  - YOUR MOD WHEEL, ON ONE INSTRUMENT ONLY: record a line "as is" on one instrument (REC on only the Cello, say) and
    the mod wheel you played shapes that instrument's dynamics only. Before, it was drawn into the whole Melody or
    Rhythm curve and changed every instrument playing the tune or the rhythm.
  - NO MORE MIXED-UP LETTERS at the bottom: the status under the play button ("D · bar 7 · only the Clarinet...")
    and Live's line ("Bar 14 · Space plays and stops...") were only half redrawn when they changed, so old and new
    letters showed on top of each other. They are redrawn whole now.

New in 1.47
  - THE SCORE'S RULER: a section's name (like "A (inverted)") no longer prints over the bar numbers. The numbers under
    the name step aside; the rest stay.

New in 1.46
  - SYNTHFONIA FOLLOWS ONLY AN OPEN BATUTA. Batuta now tells Synthfonia (1.7) many times a second that it is open.
    Before, Synthfonia played the last song Batuta had left on your Mac (often a demo) even when no Batuta was in the
    project. Install Synthfonia 1.7 with this.

New in 1.45
  - NAMES: no composers, songs or film scores are named in Batuta any more (ideas and demos describe their style
    instead: "a classical serenade", "Snare crescendo", "Golden-age film", "Snap pizzicato"...). Sample players and
    libraries are no longer used as examples in hints. Library names stay only on the ready-made articulation maps
    for those libraries, and DAW names only in Set up your DAW and the Logic articulation-set import, each with a
    note that the names belong to their owners and Batuta isn't affiliated with them.

New in 1.44
  - BATUTA IS UNDER SCORE DESIGN LAB in every DAW's plug-in menu, like Synthfonia (Logic: AU Instruments > Score
    Design Lab > Batuta; Batuta Link the same way). Only the name changed: your projects with Batuta still open.
    If Logic still shows the old place: Logic Pro > Settings > Plug-in Manager, select Batuta, Reset & Rescan Selection.
  - TWO BATUTAS IN ONE PROJECT each play their own instruments: playing the second one's track no longer sounds through
    the first one's instruments, and the first one doesn't go quiet. (They shared one channel; now each has its own.
    Batuta Link, for older projects, follows the first Batuta.)

New in 1.43
  - ONE WAY FOR EVERY DAW: YOUR INSTRUMENTS INSIDE BATUTA. "Set up your DAW" now shows the same four steps for
    every DAW: Batuta on an instrument track; your instruments loaded inside Batuta (Backstage), with nothing to
    route and no Batuta Link; mixing by section on Batuta's own outputs (strings 3-4, woodwinds 5-6, brass 7-8,
    percussion 9-10, keys and harp 11-12), with how to turn those on in your DAW; and Drag MIDI when you want every
    instrument on its own track. Pick your DAW for the two lines that differ.
  - Batuta Link is still installed, for older projects that use it, but nothing asks for it any more.
  - Backstage > MORE: "Symphony Series maps on every output" is gone.

New in 1.42
  - READY FOR EVERY DAW:
    - Batuta Link is now a VST3 too (an instrument with a MIDI output), for every DAW that isn't Logic. Logic keeps
      the Audio Unit MIDI FX.
    - "Set up your DAW" (song menu) has the steps for Logic Pro, Ableton Live, Cubase / Nuendo, Studio One, Reaper,
      Bitwig and FL Studio, and what works anywhere else: Batuta's own MIDI out (outputs 1-16 on channels 1-16),
      Batuta Link, instruments inside Batuta (no routing at all) and Drag MIDI. Batuta remembers your DAW.
    - NOTE NAMES: song menu > Note names: middle C as C3 (Batuta's own, as in Logic and Cubase), C4 or C5, to
      match what your DAW shows. Every note name in Batuta follows (the split, key switches, the close-up).
    - The last Logic-only words are gone from the hints (MIDI FX slot, Smart Controls, the Mixer's +...).
    - Pro Tools needs an AAX version, which isn't made yet: there, use the Batuta app with your instruments inside
      it, or Drag MIDI.

New in 1.41
  - ADD AND DELETE BARS ON THE PODIUM: right-click a bar number on the score: add an empty bar before or after it,
    add several, delete it (or the bars you picked), or a time signature from there. With bars picked, the panel
    on the right has "Add bars..." and "Delete these bars" too. Empty bars join the section they land in; what
    follows moves later (or earlier). Cmd+Z undoes it.
  - A SECTION LONGER OR SHORTER CHANGES THE SCORE TOO: in Sections (its length menu, or dragging its edge), a
    longer section gets empty bars at its end and a shorter one loses its last bars; the sections after it move
    with their music. Option-drag an edge to only move the line between two sections, as before.
  - ORCHESTRATION closes with its own x (or Esc), and sits below the buttons at the top instead of over them.
  - "DAW" INSTEAD OF "LOGIC" everywhere in Batuta's words (it works in every DAW). Logic's own things keep their
    name: Logic articulation sets, Logic's Studio Strings.

New in 1.40
  - DRAGGING SHAPES WORKS (Lights and the close-up): a crescendo, diminuendo, swell, fp or sfz now follows the mouse
    as you drag it or stretch its edges, and lands when you let go. Before, Batuta rewrote the whole song at every
    move of the mouse (about a sixth of a second each time), so the shape seemed stuck.
  - VELOCITIES, SEVERAL AT ONCE (close-up): click a velocity to pick it, Shift-click to add more, or drag a box in
    the Velocity lane to pick all the notes in it (notes you pick in the roll count too). Drag any of them up or
    down: they all move together, keeping their differences. Hold Option while dragging: all to the same value.
  - STRING QUARTET FOR ONE SECTION: chosen in Orchestra for one section only, a string quartet (piano trio,
    woodwind quintet) now plays your solo strings there, like it does for the whole song.
  - DOUBLED BY: in a player's card (Stage or Sections), under Players, "Doubled by": + Ensemble, + Small section,
    + First chair, + Solo (the versions you have in Backstage). They play the same part too, in that section, to
    make it more present - the first chair on top of the section, the section under the soloist...

New in 1.39 (the close-up)
  - THE MOD WHEEL LANE: you can draw the curve all the way up now. Its top part sat under the shapes strip, so up
    there a click picked the shapes instead of drawing, and the high points looked greyed out. The strip now sits
    above the curve. The slanted shading across the lane is gone too (it was the glow of the line, filled wrong).
  - SHAPES (crescendo, diminuendo, swell, fp, sfz) can be dragged and stretched in the close-up, including the ones
    you chose for a whole bar with the SHAPE buttons at the bottom (those didn't move before).
  - NOTES MOVE TO ANOTHER BAR: drag a run, an arpeggio or any notes from one bar into another (before, they stopped
    at the bar line). Show more bars (2, 4, 8 or Section at the top) to drag further. Dragging follows the zoom too.
  - ZOOMED OUT, THE RULER SHOWS BARS: the beat numbers (13.1, 13.2...) only when there is room for them; otherwise
    just the bar numbers, every 2, 4 or 8 bars when they are close together.

New in 1.38
  - NO MORE STRANGE CHARACTERS: the dots and arrows in some menus and messages showed as "â€¦" and the like (the
    Bars menu: Move everything later..., Put empty bars in..., Take bars out..., Other number..., the two bar
    questions, a library message). Fixed everywhere they appeared.
  - LIVE: YOUR MOD WHEEL AS CC1, CC11 OR BOTH: Sections > Live menu > "The wheel's dynamics go out as": CC1
    (dynamics, most orchestral libraries), CC11 (expression, volume) or both. Batuta Link sends it that way to every
    track you play live. (Install Batuta Link 1.38 with it: the build does both.)
  - "PLAY MY OWN" CHORDS: after you choose it, Batuta's question about its suggested chords goes away (it stayed
    on the score until you had recorded chords).
  - YOUR LINES IN CLEARLY DIFFERENT COLOURS on the score: vermilion, blue, green, purple, amber, teal, magenta,
    umber (the first ones were all reds and oranges).

New in 1.37
  - ONE SMART, LIVE AND RECORDED: Smart (follows your hands, no split) works the same way when you play live and
    in what you record. Of the keys you hold together, the lowest is the bass, the highest the tune, the rest the
    chords, wherever you play them; a key alone is the tune. (In a section with no tune, the top note joins the
    chords and a key alone is the bass.) Live Smart used to treat a key alone below F4 as a chord note.

New in 1.35
  - THE HALL IS THE FIRST LOOK: a new Batuta opens the Stage on the Hall (the whole orchestra). The Showroom and
    the Logo stage are still in the menu at the top right of the Stage, and Batuta remembers the one you choose.
  - THE PLAYER YOU PICKED stands in a warm gold light on the floor (instead of the white ring) on the Showroom
    and the Hall; in the Hall, under each instrument of its section.
  - RECORD SMART: in Your lines (Lines menu on the Podium) "How you record" has a third choice, SMART, next to
    Split C4 and One line (also in the pencil's menu: Everything, Smart). No split: of the notes you play
    together, the lowest goes into the Bass line, the highest into the Lead, the rest into the Chords, wherever
    you play them. Choosing Smart for live (Sections) records the same way.
  - Flourishes: "Rushing scales" no longer names a film score.

New in 1.34
  - THREE LOOKS FOR THE STAGE, YOUR CHOICE (the menu at the top right of the Stage): Showroom (one of each
    instrument on the rug, the first look for a new user), Hall (the whole orchestra in the concert hall) and
    Logo stage. Batuta remembers the one you chose.
  - The Showroom and the Hall are the new 3D renders. A soft warm light comes on over each instrument that plays,
    tinted by its job, with no edges or circles; in the Hall, over every instrument of the section.
  - Easier to click: each player answers in an area around its instruments, wider than them (the thin flute,
    oboe and clarinet each get a full strip). Where areas overlap, the nearest instrument wins.
  - A new app icon: the logo and the word BATUTA in white on warm wood.

New in 1.33
  - THE LOGO STAGE'S LIGHTS, CALMER ("Rings"): a playing seat stays dark and a fine ring of its instrument's colour
    lights around it, with a small dot in the middle; it brightens with each note. No more glossy balls or halos.
    The seats are a little smaller and finer, and the stage light over them a touch softer.

New in 1.32
  - THE CONCEPT'S PROPORTIONS: the top bar uses the logo kit's own top-bar logo (symbol, line and BATUTA) at the
    concept's size, bigger than before. The buttons at the top, on the Stage and at the bottom are lower, with
    lighter, slightly smaller text; the knobs are smaller, with a gold pointer; panel names are smaller gold
    capitals so they never run into the buttons next to them.

New in 1.31
  - THE STAGE, CLEANER (both looks): who's playing is a list at the top left (its colour, its name, its job; click
    one for its card), instead of name tags over the stage. The colour key is gone, and what's going on is one
    quiet line at the right of the family buttons. The look (Hall or Logo stage) is a small menu next to it.
  - Panels and buttons like the concept: darker glass with a fine gold edge (easier to read over the stage),
    panel names in small gold capitals (Lexend Zetta), buttons with a warm hairline and cream when chosen.

New in 1.30
  - THE LOGO STAGE: a second look for the Stage, chosen at the top right of the Stage: Hall | Logo stage.
    The logo stage is Batuta's logo as the stage: the seats in the logo's rows on a dark walnut floor, a gold
    line for each riser, the podium and the baton. When a part plays, a warm stage light comes on over its seats
    and they light in the part's own colour; a gold ring marks whoever has the tune, and the baton turns to them.
    Everything works the same on both looks: click a seat for the player's card, the families' camera glides,
    Live, the tags, Lights and the other places. Batuta remembers the look you chose.
    The Hall is today's hall photo; it will become the new 3D render when it's ready.

New in 1.29
  - A SILENCE WITH AN IDEA OF ITS OWN: the first idea you give a Silence is exactly what plays there, alone - "As it
    is (piano)" plays only your piano chord, a resolution before the next section. Before, the Silence kept the
    idea of the section it was copied from, so the violins and the rest came in too. Changing the idea of the
    section before or after it no longer touches it ("the whole song" leaves Silences as they are, too).
  - THE PIANOS' SUSTAIN PEDAL in the close-up (Piano 1 and 2): a PEDAL lane under the mod wheel shows Batuta's
    pedal (lifted and pressed again at each chord change). Drag in it to draw a press, click a press to take it
    away. Right-click: Batuta's, every bar, every 2 beats, every beat, or no pedal. KEEP MY EDIT saves it; the
    bars you leave alone keep Batuta's. It goes to your piano as the sustain pedal (CC64).
  - Batuta tells Synthfonia where its Silences are (Synthfonia 1.6 rests there).

New in 1.28
  - EMPTY BARS IN, BARS OUT (the film's cut changed): Song menu > Bars:
      Move everything later... - type 1: the whole song starts at bar 2.
      Put empty bars in... - type "9 3": 3 empty bars at bar 9; what was at bar 9 now starts at bar 12.
      Take bars out... - the opposite: bars go, what follows moves earlier.
    Or right-click a section > Empty bars before it / after it (1, 2, 3, 4, 8 or any number).
    Everything moves together: your music, chords, sections and their settings, Lights curves, tempo map and time
    signatures. The empty bars are a section of their own, "Silence", where the orchestra plays nothing.
    One Cmd+Z undoes it.
  - FIXED: a song couldn't grow past its last bar (a new song is 32 bars; recording a little past it made it, say,
    37, and that was the limit). Every timeline now shows 4 empty bars after the end: draw, record or drag there
    and the song grows. A section's Length can be longer than what's left of the song, and the last section's
    end can be dragged past the song's end.

New in 1.27
  - SYNTHFONIA FOLLOWS YOUR SONG (Synthfonia 1.4, Song page > "Follow Batuta: on"): Batuta now shares the song's
    chords and its tune (the Melody lines), what each section's ideas are (your own ideas too), and where it plays
    when it plays on its own (Logic stopped). Synthfonia plays the chords with you, on time, and the tune if you
    turn it on there. A change in Batuta reaches Synthfonia in about a second (it was six).

New in 1.26
  - DRAG A SECTION ALONG THE TIMELINE (Sections): pick up a section's block and drop it between two others, or after
    the last one. The sections in between slide over; nothing is overwritten. Its music comes with it: the lines you
    recorded, the chords and keys (your corrections too), time signatures, the bars you edited in the close-up, ideas
    on single bars, the Lights curves and their knobs, your recorded mod wheel, its tempo, and the section's own
    settings, name and transition. Option-drag drops a copy instead. One Cmd+Z undoes it. A click (no drag) still
    picks the section, a double-click renames it, and the edges still make it longer or shorter.
  - Adding, duplicating and deleting sections now carry the Melody, Flourish and Percussion curves too (before, only
    the Rhythm curve and each track's own curve followed the bars), and the knobs set on a stretch move with it.

New in 1.25
  - PANNING WORKS WITH EVERY LIBRARY: Batuta now pans the sound itself, inside, for the instruments it plays (as Logic
    pans a stereo track: the other side goes down). Before, it sent the library a pan message (CC10) that many
    libraries ignore, so the knobs seemed to do nothing. Batuta no longer sends CC10 to its instruments: each library
    keeps its own panning and Batuta's knob moves it from there. A drag on a knob is one undo step. (Drag MIDI still
    writes CC10 into the MIDI file, for other setups.)
  - MASTER VOLUME: a MASTER fader at the right of the Console, for everything Batuta plays (all its instruments, after
    every section's balance). Double-click: 0 dB. Saved with the song; one undo step per drag.
  - SAVE: the first item of the song menu, and Cmd+S. It saves the song in its file; the first time, it asks for a
    name. "Save as..." gives it a new name. In Logic, Cmd+S reaches Batuta when Batuta's window is the one you clicked
    last (otherwise Logic saves its project); the menu always works.
  - ENTER, on every page and in every window (the close-up too): the playback goes back to bar 1, as in Logic.
  - A CLICK ON A BAR, on every timeline (Sketch, Sections, Lights, the Podium's score, the close-up's beat numbers,
    Ideas' bar by bar): the playback goes there, to the start of the bar (in the close-up, to the beat). The close-up
    now shows where the playback will start when stopped too.
  - CHORD SUGGESTIONS FOR BARS YOU ADD LATER: Batuta suggests chords bar by bar now, wherever your tune plays alone.
    Before, once you had kept its chords (or had any chord line), bars you recorded later got no suggestion. "Keep
    them" adds the new chords to your same Chords and Bass lines; the bars you already have stay as they are.

New in 1.24
  - ONE TYPOGRAPHY EVERYWHERE: every window now uses the same few sizes. Button text has one size per button height
    (before, buttons of the same height used 11 to 14.5 px), titles have three sizes (window, card, panel), small
    labels and running text two each. The Key window's buttons are drawn like every other button, and every window
    closes with the same x.
  - NOTHING CUT OFF: a check went through every screen and every button the audit clicks and found 312 texts that
    didn't fit their box. All fixed: long idea names go on two lines, the layer buttons in Ideas are as wide as their
    words need (1/16T and Arp. only when even that is too long), the section heads in Sections put the idea on its own
    line, the library notes in Backstage show two lines and end in "more" (click it for all of it), messages at the
    bottom get as many lines as they need, the status line under the play button shortens itself, and the Playing feel
    switches have one short line each (the whole explanation on hover).
  - Where a box is really too narrow for a name (a 2-bar section in the timeline, a short chord), the name ends in "..."
    and pointing at it shows the whole of it, as in Logic.
  - Batuta Link is unchanged; no need to restart Logic beyond the usual install.

New in 1.23
  - THE MIXER AND THE VERSIONS: M and S now act on the instrument, every version of it together (its own track, small
    section, first chair, solo). Before, they changed only the main track, which is silent while a version plays, so
    the Mixer seemed to stop working for them. Each column also shows which version plays in that section.
  - A SECTION'S OWN COLOUR now decides which version plays there (Chamber and Transparent choose soloists or small
    sections); before, Batuta looked at the song's colour, so the version and the Mixer didn't match the section.
  - The drums Batuta adds on its own (timpani, cymbals, toms where the idea has no drums) follow the PERC fader.
  - PANNING: a pan knob above each fader in the Mixer's 24-track window (CC10, the whole song, every version of the
    instrument, written and live, Drag MIDI too). Drag it; double-click: the library's own pan (nothing is sent until you
    touch it: many orchestral libraries are panned for their seat already). ORCHESTRA SEATING pans everyone as an
    orchestra sits in one click (first violins left, cellos and basses right, winds and brass across the middle);
    click it again for the libraries' own.
  - THE PERCUSSION SECTION IN THE CLOSE-UP: every instrument in Sections > MORE (triangle, tambourine, woodblocks,
    xylophone, marimba...) has its close-up now: the Close-up button on its card, or the instrument menu at the top of
    any close-up. An untuned one shows a step per sound (its hit, its other sound, its roll), like the bass drum; a
    tuned one shows its notes, like the glockenspiel. WHOLE SECTION repeats the bar through the section. Your bars are
    kept, saved, heard with HEAR IT, and move with TRANSPOSE (the tuned ones).
  - The Mixer's 24 tracks are grouped by family, so an instrument placed among another family's tracks (the harp)
    joins its own group instead of getting a narrow box with its name cut off.
  - Install both Batuta and Batuta Link (build_mac.sh does): they talk on a new channel for the pan, so restart Logic.
  - CHECKED: every player version x every colour (song and section), written and live: every track that plays carries
    its fader (749 checks); M/S on every version; pan written, live and saved.

New in 1.22
  - THE MIXER FOLLOWS YOUR INSTRUMENTS: when an instrument has nothing loaded (in Backstage, or no Batuta Link playing
    it in Logic), the song gives its part to one you have; the Mixer now shows that too (before, it showed faders for
    instruments that didn't play and missed the ones that took over). Live playing and the LIVE column do the same.
  - The harp is in COLOURS (Mixer and the Outputs' groups), not in Woodwinds.
  - LIGHTS RESPONDS LIKE LOGIC: the curves keep 8 points a beat (32nd notes; before 2), and what you draw is sent to
    Logic exactly, on a 1/32 grid (before, everything was softened over about a beat each side, so a pop on one note
    spread over the bar). Batuta's own shaping on top (each section's level, the phrase, the swells) still glides. The
    line on screen shows every point, at any zoom. Draw a pop on one note: that note pops. Smoothness (per track) and the
    Smooth button are there for a softer curve. Your older songs open with the same curve.
  - SAVING A SONG gives it the name you typed: the song button shows it (it said "New song"). A song you saved before
    without a name opens with its file's name.
  - CHECKED: 121,143 engine combinations (new: the Mixer shows exactly who plays with instruments missing, live hands the
    tune on, an older curve keeps its shape, and a pop drawn on one 16th note reaches Logic on that note and comes back).

New in 1.21
  - TRANSPOSE (the key card's TRANSPOSE TO...) now moves everything that is yours:
    - bars you kept in the close-up move into the new key (they stayed in the old one), in the instrument's range;
    - chords you set by hand (and Logic's marker chords) move to the same degree with the new mode's quality: C major
      to C minor makes your C chord C minor and your E minor chord E flat major (before, they only moved by semitones);
    - a song with more than one key: each stretch moves by the same distance in its own key, and keeps its key plan
      (before, the whole range counted as the key at its start);
    - modes with a different number of notes (major to a pentatonic...): the notes spread over the new mode's degrees, so
      a note of the key stays a note of the key.
  - A transposition by a tritone goes up from a lower key and down from a higher one: there and back gives every note back
    (before, both ways went down, an octave lower).
  - Recording with One finger, unchanged and checked: the chords written are the ones Batuta played; your tune is written
    as you played it (with white keys on, the notes you heard). Use the keyboard in two (chords below the split, tune
    above) to record both in one take: with the whole keyboard, a single key always becomes a chord.
  - CHECKED: 121,056 engine combinations (1,643 new: every demo moved into all 12 keys in its own mode and into 12 other
    modes, with a kept bar, a chord you set, a One finger take and a second key; there and back).

New in 1.20
  - ENSEMBLES: a Woodwind quintet (or any ensemble) now silences everyone outside it everywhere. Before, four things
    brought a switched-off instrument back: bars you kept in the close-up (they now wait, and return with the
    instrument), a line you gave its own instrument (the ensemble's players take it), your own flourish line
    (it fell back to the violins; now the ensemble's players), and a second voice played live (it fell back to the viola).
  - With the orchestra nearly whole (only a piano or the choir off), idle instruments no longer double the tune: the
    "everyone plays" rule is for ensembles you choose (quartets, quintets, chamber orchestra).
  - THE LEAD MENU on the Podium puts a lead in the lead's place, as Ideas does: a lead playing alone is replaced (before,
    two leads played), the old lead's fixes go, and the LEAD row shows a lead playing alone.
  - Live percussion follows a section's own ensemble too.
  - CHECKED: 119,413 engine combinations (17,221 new: every ensemble on every demo with your kept bars, lines and
    flourish, written and live; the LEAD menu); every ensemble x every demo x 8 live modes in the plugin; lead changes on
    every section of every demo, written and live, also while you hold keys.

New in 1.19
  - ARTICULATIONS IN THE CLOSE-UP: a fourth tool, ARTIC. (key A). Its row shows this instrument's articulations
    (a tick: your library has it in Backstage). Pick one and click a note, drag across notes, or draw a box: they get
    it. Or select notes (Cmd+A for all) and press 1-9. Staccato for a fast 2-bar run takes two seconds. Right-click a
    note for the full list. Your choices show on the notes (a dot, a wedge, an accent, slashes for tremolo), and
    Auto gives the note back to Batuta.
  - EACH SECTION CAN HAVE ITS OWN SETTINGS: under the Stage knobs, switch "Whole song" to "Only <section>": Energy,
    Density, Register, Swing and Colour then change that section only. In Orchestration, "Only" does the same for the
    ensemble (a string quartet in the verse, the full orchestra in the chorus), the colour, and each instrument's
    on/off switch. A section with its own settings shows a dot by its name; "Like the song" puts it back.
  - CHECKED: 102,192 engine combinations (3,905 new ones: a section's own colour, ensemble and knobs change only that
    section), the brush, saving and opening, and every button on the Podium, Ideas, Sections, Stage, Lights and
    Backstage.

New in 1.18
  - LEGATO AND SUSTAIN, LIVE: Auto follows your playing again: one note at a time plays legato, a chord sustain. Sustain
    you choose stays sustain. Legato you choose plays your lines legato, and a chord still plays sustain (a legato patch
    plays one note at a time). A tune you play legato (the next key down before you let go of the last) stays a line:
    legato stays on, and the library's auto-divisi stays off (it switched to "chord" for a moment).
  - THE TUNE'S PLAYERS SOUND TOGETHER: two or more instruments on the tune live use Backstage's timing for each
    articulation (a legato transition speaks later than a sustain); the quicker ones wait by the difference so they
    arrive together. The slowest isn't delayed.
  - A LEGATO YOU CHOOSE in the song joins only notes that nearly touch (a 16th apart at most): a breath stays a breath.
  - LESS LOAD ON KONTAKT: clicking a step in the close-up plays only that hit on its own output (before, every
    instrument restarted for it); while HEAR IT loops, your changes are sent at most every 150 ms.
  - GLUE in the drums' and timpani's close-up: switch GLUE on and drag across steps: one long note on that row, so the
    library holds the key (a flam, a roll, any sound that keeps going). G glues the steps you picked, Shift+G cuts a
    long note back into steps.
  - WHITE KEYS follow the key and its mode in every mode: in the 5- and 6-note modes (pentatonics, blues, whole
    tone...) the white keys share the mode's notes and each C is its first note; in the 8-note ones (the diminished
    scales) the black keys play the notes in between, so none is left out.
  - CHECKED: 98,287 engine combinations (white keys in all 12 keys and every mode), the live legato, sustain, auto-divisi
    and timing checks, the close-up with glue, and every button, menu and window on the Podium, Ideas, Sections,
    Stage, Lights and Backstage.

New in 1.17
  - THE DRUMS IN THE CLOSE-UP MATCH THE INSTRUMENT AND BACKSTAGE: each row is a sound of that instrument as Backstage
    plays it. The toms: High, Mid and Low tom, on the keys you chose (a tick shows a key you set yourself). A library
    with a key for each articulation (Symphony Series percussion and the like): one row per articulation it has
    (hit, accent, edge, flam, roll, crescendo roll, choke), with its key. Below the steps, PAINT: Hit, Accent, Flam,
    Roll (Choke when your library has it). A roll you drag across steps is one roll as long as you paint it.
  - THE TIMPANI IN THE CLOSE-UP: a step sequencer too, one row per note it reaches, with Hit, Accent and Roll.
  - YOU HEAR YOUR DRUM EDITS: clicking a step plays it; while HEAR IT loops, every change goes in at once (no restart).
    The same for every instrument's notes in the close-up.
  - THE SPLIT ON SCREEN IS YOUR SPLIT: the recording badge, BOTH HANDS, ALL: SPLIT AT, the messages and the Sections
    menu show the note you chose (they always said C4), and a red line marks it on the score's keyboard.
  - THE PLAYER'S CARD CHANGES WHAT YOUR KEYS PLAY: trying an idea, it opens on the LIVE column (it said "what you play
    live"); otherwise the section your keys play. Before, it always changed a section, so octave, doubling,
    articulation and the rest seemed to do nothing while you tried ideas.
  - OCTAVE moves the whole part, written and live: 8va is an octave up for every note (a note past the instrument's
    top folds back). Before, chords and bass lines were voiced back toward the middle and lost most of it.
  - LEGATO AND SUSTAIN: the one you choose is the one you get, live too (live used to swap them by how you played).
    A Legato you choose joins the line: each note overlaps the next so the library plays the slur.
  - THE MOD WHEEL RANGE is one fader with two ends: drag either end (its softest and loudest), drag the middle to
    move the range, double-click for 0-100%.
  - SWITCHING A PLAYER ON while you try ideas brings it in: it gets a job of its family (harmony, bass, rhythm,
    colour) in what you play, and keeps it as you try other ideas until you switch it off. The Stage card has a
    PLAYING / RESTING switch at the top, for here only.
  - THE CONSOLE WHILE YOU TRY IDEAS: a LIVE column first, for the idea you're trying. A try-out built on a section
    follows that section's faders as they are now (before, faders you moved after pressing PLAY IT didn't reach it).
  - CHECKED: 97,800 combinations in the engine, including every idea with every Console group fader pulled down,
    406 ideas through octave, doubling, legato, sustain and switching players on, written and live; the close-up
    shortcuts; every button, menu and window on the Podium, Ideas, Sections, Stage, Lights and Backstage clicked
    (3,064 checks, 0 problems).

New in 1.16: ready for launch
  - ONE FINGER RECORDING: what you record with One finger is written as you heard it: the chord Batuta played on
    each key, not only the key (a chord you play yourself stays as you played it).
  - THE DRUMS IN THE CLOSE-UP are a step sequencer: one row per sound (bass drum, snare, side stick, clap, hi-hats,
    ride, crash, china, splash, the toms), one cell per step. Click a step to add a hit (Shift+click: an accent),
    click a hit to take it away, drag to paint. Snap sets the steps (1/16, 1/8, 1/4). The arrows up and down move a
    hit to the next sound.
  - THE CLOSE-UP HAS THE SCORE'S SHORTCUTS: Cmd+Z / Shift+Cmd+Z (undo, redo inside it), Cmd+A, Cmd+C, Cmd+X, Cmd+V
    (pastes where the mouse is, or at the playhead), Cmd+D (a copy right after), Q (quantize), the arrows (left and
    right nudge the notes you picked by a step, Shift by a beat; with nothing picked they go to the next bars; up and
    down move them), Delete, V / P / E (select, pencil, erase), Enter (the section's first bar), Space, Esc.
  - FLOURISHES IN THE CLOSE-UP are gold, so you see them, and you edit them like any note.
  - CHANGING IDEAS, checked in every combination (17,000 checks): a full ensemble replaces everything; a rhythm
    replaces the rhythm (the lead and percussion stay); a lead replaces the lead; percussion replaces the
    percussion. The Style and Idea knobs (Logic's Smart Controls) now follow the same rules (before, the lead stayed).
  - AN INSTRUMENT SWITCHED OFF (or not in the ensemble you chose) never plays a flourish either (it did).
  - THE SPLIT: Batuta's 8th control is the split, and a keyboard's 8th knob (Komplete Kontrol maps the first
    eight) or a Smart Control could move it without you noticing: the most likely reason it was at A3. Controllers
    can't move it any more. To set it: the
    keyboard menu in the Podium (ALL: SPLIT AT ...) > Split at. Your song keeps the split it has: set it back to
    C4 there.
  - XYLOPHONE, MARIMBA, VIBRAPHONE, CROTALES, TUBULAR BELLS: their card is a melodic one: the tune, held chords,
    arpeggios up / down / up and down / down and up / random, broken chords, Alberti, pulse, hits, rolls, and
    their octave.
  - 300 MORE FULL-ENSEMBLE IDEAS, about 20 in each style (Film, Fantasy, Action, Romantic, Ballad, Classical,
    Chamber, Folk, Horror, Trailer, Hybrid, Minimal, Ambient, Latin, Jazz): 491 full ensembles in all.
  - LIVE: a player never gets more than 12 notes at once (a doubled seven-note chord was cut off at the top).
  - CHECKED: 65,000 combinations in the engine (every idea on a song and live, every kind of idea over every
    other, 600 rounds of random card choices, every percussion instrument with every figure and speed, every
    demo's tracks and score, 200 random songs), and every button, menu and window clicked.

New in 1.15: your fixes
  - SMALL SECTION, FIRST CHAIR, SOLO always sound: choose one with nothing loaded on its output (or with its instrument
    taken away) and the ensemble plays it instead, never silence. Loaded, it plays: live and in the song.
  - OCTAVE on the player's card and in Sections now works live (before, it only changed the written song: playing
    live, your hands' register cancelled it).
  - HOW FAST and VARIATIONS on the drums and percussion change what plays live (Batuta kept the old pattern).
  - A NEW IDEA plays as that idea: what you changed on the players for the old one (role, figure, how fast,
    articulation, octave, level, variations, patterns, the mod wheel's range) is let go. Who plays (ensemble, small
    section, solo) stays. Cmd+Z brings it all back.
  - TEMPO: drag the BPM up or down (Shift: in tenths). Click it to type it, or TAP it (click TAP on the beat, or
    press any key, four times or more).
  - THE SECTIONS CARD: when it's taller than the room, scroll it (wheel or trackpad over it); its Close-up is at
    the top too.
  - ITS KEYS (Backstage, each output): a library that plays an instrument an octave up or down (xylophones,
    celestas, glockenspiels...): move it by octaves, and set its lowest and highest key. Batuta keeps every note
    inside, by octaves, written and live.
  - THE SCORE for Sibelius, Dorico, MuseScore, Finale: Song menu > Export the score (MusicXML). It goes to
    Music > Batuta > Scores (Finder shows it).
  - THE STAGE: click the conductor's stand: the Podium.
  - THE DEMOS use the whole orchestra now: the percussion section (xylophone, marimba, vibraphone, crotales,
    tubular bells, tam-tam, piatti, field drum, woodblocks, tambourine, triangle...), percussion ideas in the big
    moments, flourishes, and the instruments they left silent (choir, piano, snare, toms, harp, celesta, glockenspiel).
  - THE APP'S ICON: the same size and margins as every Mac app, the symbol centred.

New in 1.14: delete what you made, ask before replacing, and fixes
  - DELETE WHAT YOU MADE (each goes to the Trash, so you can still take it back):
      Songs: Song menu > Delete a saved song.
      Your maps: Backstage > an output's library menu > Delete one of your maps (outputs that used it play plain notes).
      Profiles: Backstage > Profiles > Delete a profile.
      Output templates: Backstage > More > Delete an output template.
      Ideas: on one of your ideas, YOUR IDEA > Delete this idea (Cmd+Z brings it back); Packs > Delete from your
      library, Delete a saved pack.
  - REMOVE INSTRUMENTS LOADED INSIDE BATUTA: Backstage > an output's instrument menu > Remove (its name);
    or Backstage > More > Remove every instrument loaded inside Batuta.
  - SAVING WITH A NAME THAT ALREADY EXISTS asks first: Replace, or Cancel (songs, maps, profiles, templates, packs,
    ideas in your library). Song menu also has Save "the song's name" (the same file).
  - THE APP ASKS BEFORE CLOSING when the song changed since you saved it: Save, Don't save, or Cancel.
  - LIBRARY DETECTION: Batuta remembered "Kontakt" itself as one library (the first map you picked, Forzo brass) and
    used it for every library in Kontakt. Now it only remembers a map for a real patch, reads the patch name inside
    Kontakt's saved state, and when it can't tell which library it is, it says so instead of guessing.
  - THE STAGE: click anywhere on a player (its chairs, its instrument), not only its small spot: its card opens,
    with the mod wheel's lowest and highest.
  - TEMPO: click the BPM and type any tempo (decimals too, 20 to 300). A section's own tempo is typed too.
  - THE APP'S ICON: the Batuta symbol is smaller and centred, the same size as Sonotation's.

New in 1.13: the fixes you asked for, and your keys in the song's key
  - SMALL ENSEMBLES KEEP THEIR ARTICULATIONS: with a string quartet (or any small group), changing chords no longer
    changes articulations. The articulation now follows the idea's level, not how hard you hit each new chord.
  - NO CLIPPING IN THE APP: the Batuta app (without Logic) plays every library you load 8 dB quieter, so they don't
    clip. In Logic nothing changes.
  - SAVE YOUR SONGS IN THE APP: Song menu > "Save the song..." and "Open a saved song" (kept in Music > Batuta > Songs).
    A saved song keeps everything: sections, ideas, your recording, the instruments loaded with their patches.
  - HOW FAST, FOR EVERY MOVING FIGURE: Sections > an idea > an instrument: when it plays pulse, arpeggios, ostinato,
    march, trills... the card now always has "How fast": Half, Quarter, 8ths, 8th triplets, 16ths, 16th triplets
    (or Auto, as the idea says).
  - DRUMS GET DRUM OPTIONS: bass drum, snare and cymbals (and timpani, toms) in a section's card now show what a
    percussion instrument does (Here / Plays: hits, rolls, patterns... / How fast), not the strings' options.
  - Live > Your keys in the song's key:
      White keys: the white keys play the song's key, on both sides of the split. C plays the key's first note, D its
      second, and so on: the same shapes in every song. The black keys play the notes outside the key (passing notes).
      Nearest: every key plays itself, except a key outside the song's key, which plays the nearest note of the key.
    Both follow the key of each section. What you record is what you hear (the notes of the key).
  - One finger now builds its chord in the song's key. Before, Batuta's live side didn't know the song's key and
    built every One finger chord in C major.

New in 1.12: sustain or legato, and auto-divisi, follow your playing
  - A chord on a section plays sustain with the library's auto-divisi on; a line (your tune) plays legato with
    divisi off, and the legato speed follows how fast you play. Live and in playback, in Logic and inside Batuta.
  - Libraries with their own key switch for sustain and for legato: Batuta picks the key (chord: the sustain key,
    line: the legato key).
  - Libraries with one key switch for both (or no legato key) and a legato CC: Batuta turns legato on and off with
    the CC (chord: off, line: on). The Outputs page shows which way your library goes (Legato row).
  - Before, a chord played on a legato idea kept the legato key, and the legato CC could go out even to libraries
    with their own keys.

New in 1.11: Batuta on its own, templates and profiles that load the instruments, Kontakt's pages
  - Batuta is also an app now (Applications > Batuta): no Logic needed. Options > Audio/MIDI Settings: choose your
    keyboard and your speakers. Load your instruments inside Batuta (Outputs page): with no Logic, they're what you hear.
  - Output templates (Outputs > More) now keep the instruments inside Batuta too, with their patches: loading a
    template opens them. Synthfonia 1.2 saves its whole orchestra as one of these templates: open it here too.
  - Library profiles (Profiles on each output) keep the instrument inside Batuta with its patch: loading a profile
    opens it, with its map, timing and calibration. Profiles saved in Synthfonia 1.2 open here too.
  - Kontakt libraries with several pages (Mixer, Options...): the pages now change when you click them. Kontakt runs
    a library's pages and buttons inside its sound engine, and Batuta let a resting instrument sleep; now an
    instrument keeps running while its window is open.

New in 1.10: Batuta shares your orchestra and your song with Synthfonia
  - Every time your orchestra or your sections change, Batuta writes them to one small file in your user folder
    (Library > Application Support > Score Design Lab > Orchestra.xml). Nothing for you to do.
  - In Synthfonia 1.0: Orchestra > "Use Batuta's orchestra" opens the same instruments (the ones loaded inside
    Batuta), with the maps and the mod wheel calibration you set here. Instruments that play on Logic tracks come
    with their maps; you load their library in Synthfonia once.
  - Song > "Use Batuta's song" brings your sections, each on the Synthfonia ensemble named like its idea.
  - The percussion stays out: Synthfonia has its own drums.

New in 1.9.9: the Mixer for the extra instruments, and each instrument's mod wheel range
  - The extra instruments follow the Mixer: the percussion section follows the idea that asks for it (a lead's
    tambourine follows the lead's PERC fader), and the bass clarinet and contrabassoon follow whoever plays the bass.
    In 1.9.8 the bass winds could miss every fader in an ensemble that rests the bassoon.
  - Sections > click an instrument > MOD WHEEL RANGE: its lowest and highest point (0-100% of its range) in that
    section. With the mod wheel all the way down it plays at the lowest, all the way up at the highest; the written
    dynamics stay inside it too. Reset brings back its whole range.
  - Batuta and its Links talk on a new channel (restart Logic after installing, so both are the new version).

New in 1.9.8: the Mixer follows who really plays
  - Each fader now moves the instruments that really play that part of the idea in that section. With an
    ensemble (Brass ensemble, String quartet...), a colour, or a lead or percussion idea on top, the idea's tune
    or chords often go to other instruments: their faders follow them there. Before, a fader moved the
    instruments the idea names on paper (some of them resting), so some faders seemed dead.
  - Under each fader: the tracks it really moves in that section. Resting tracks are left alone.
  - Live too: the LEAD fader reaches whoever plays the tune in every ensemble.

New in 1.9.7: what your keys play, latch, smoother chords, finding ideas, reading your libraries
  - Always in sight (bottom left): what your keys play now ("Keys > Enchanted forest + Violas lead") and how
    (the section at the cursor, the playhead, or an idea you're trying; split at C4, one line...).
  - Live > Latch: let go of a chord and it keeps playing until your next chord (your tune still lets go).
  - Live > One finger: one key below the split plays the key's chord on it.
  - Voice leading, live: from one chord to the next, each voice of the chords moves to its nearest note, as players
    do, instead of the whole block jumping.
  - Building with the wheel (Live > The wheel > Build): the percussion now comes in last, with the timpani.
  - Ideas: SEARCH (any word: brass, pizzicato, horror, harp...), a heart to keep favourites (for every song; the
    FAVORITES chip shows them), MOOD (epic, heroic, driving, tense, dark, tender, calm, ethereal, playful, exotic) and
    SIMILAR (the ideas most like the one you're looking at).
  - Your libraries: a plug-in that names its articulations on a control of its own ("Technique", "Articulation")
    gets its map made by Batuta from those names, and Batuta turns that control itself: no key switches. Spitfire's
    own plug-ins (BBC Symphony Orchestra...) are recognised: set their technique switching to UACC.
  - Reports (song name menu > Save a report) now hold the keys you played in the last five minutes and the song, so
    they can be replayed note for note.

New in 1.9.6: chords that stay, a percussion curve, flourishes live, 64 Modern ideas
  - Chords stay put: let go of one key of a chord and nothing new fires; the chord keeps sounding until you add a
    key and the chord changes (as The Orchestra does). Let go of the whole chord and it stops. Your tune still lets
    go of each note.
  - Only the lead: the tune keeps its shape over the instrument's whole range. Each instrument moves by one octave
    for the whole line (before, every note found its own octave, so a tune going up fell back: one octave, repeated).
    Past the very top or bottom of an instrument, the note folds to the nearest octave it has.
  - Only the lead (or a tune key alone with the keyboard in two): no percussion, no drums.
  - Flourishes play live: the section's flourish instruments (resting there) decorate what you play: runs, a harp
    glissando, sparkle, trills, brass rips. Before, a flourish only played in the written song.
  - Lights: a fourth curve, Percussion: the drums, the timpani and the percussion section follow it (it follows the
    rhythm curve until you draw it).
  - 64 new ideas in Modern (Ideas > Modern): 30 rhythms (ponticello motors, col legno ticks, 3 against 4, gated chord
    cycles, braams, minimal cells, pizzicato machines...), 18 full ensembles, 10 leads and 6 percussion grooves.

New in 1.9.5: try before you apply, knobs on what you picked
  - PLAY IT is a try-out: your keyboard plays the idea as it would sound in the section you'd put it in (a lead over
    that section's rhythm, percussion with it, an ensemble on its own). Nothing in your song changes until you press
    the button beside it (SET AS THE LEAD OF... / APPLY TO...). After that, your keyboard plays the section again.
  - Lights: Up / down, Intensity and Depth act only on what you picked: the bars you selected (or else the section
    you're in), on the curve you're looking at (rhythm, melody, flourish) or the track you opened. The line above the
    knobs says what they act on.
  - Mixer: with a lead or percussion idea added to a section, every fader still works: the percussion section follows
    the percussion idea's PERC fader, live too, and a card only shows faders that move something there.
  - Brass ensemble (and any ensemble without the orchestra's drums): no percussion at all. The timpani stays.
  - Every combination of ideas in a section (ensemble, rhythm, lead, percussion, in any order, edited or not, in every
    ensemble) checked: 5,040 of them, none silent, the accompaniment and the tune always there, live too.

New in 1.9.4: each part on its own, your mix per section, real ensembles
  - Keyboard split at C4: the tune keys never restart the rhythm section under them.
  - An idea replaces only its own part: a percussion idea the percussion, a lead the lead, a rhythm idea
    the rhythm; a full-ensemble idea everything. The Ideas button says which ("SET AS THE PERCUSSION OF...").
  - The count-in plays all 4 clicks (the first one was lost, so you played an eighth early).
  - After you change an idea, clicking another idea plays that one again (your copy stays under Mine).
  - Lights: bar numbers easy to read; shapes for everyone (swell, crescendo, diminuendo, fp, sfz, pulse)
    anywhere on the timeline, dragged across bar lines.
  - Mixer: M (mute) and S (solo) on every track; each section keeps its own balance.
  - Ensembles re-orchestrate every idea for their players: the tune, the bass (the lowest player) and the
    chords always there, nobody idle, no percussion unless the ensemble has some. String quartet, piano
    trio, woodwind quintet: one note per player, on your Solo versions; Chamber orchestra on your Small
    sections (Backstage > + ADD on an instrument).
  - The report: the song name box (top left, the arrow) > Save a report (something went wrong).

New in 1.9.3: no echoes, takes on the beat
  - No echoes: the same note struck again while it's still sounding, within a moment (the song and your
    live playing both playing it), plays once. Inside Batuta and on Batuta Link tracks.
  - A note Logic plays from a region that Batuta's song already has (within half a beat) isn't played
    again live.
  - REC with a count-in: if your first note comes a quarter to three quarters of a beat late, the take
    is moved onto the beat (an eighth late too, which the grid alone can't tell), and REC learns the delay
    for the next takes. A message says how much; Cmd+Z undoes it.
  - Takes land late? REC menu: "Measure it" can now measure up to a second.
  - The report (song name box > Save a report) shows each click and each key you recorded against the beat,
    and how many echoes were stopped.

New in 1.9.2: what you pick is what plays
  - PLAY IT now wins while Logic plays. Before, with Logic playing, your keys played the song's section
    instead of the idea you chose (837 of the 854 ideas fired other instruments). Moving the cursor no
    longer switches you off it either. To follow the song again: Live > Follow the song.
  - While you play LIVE, clicking another idea in Ideas makes it what your keyboard plays.
  - A rhythm or full-ensemble idea you pick replaces everything in the section (a lead or percussion you
    had on top comes off). Leads and percussion: "Use it alone" or "Add on top of the idea there".
  - Batuta adds no percussion and no bass winds of its own: only what the ideas name. Checked: none of
    the 783 non-percussion ideas plays drums, timpani or percussion it doesn't name.
  - Percussion with no library in Logic (a marimba, rototoms, a gong...) plays on the orchestra's
    glockenspiel, toms or cymbals instead, in the song and live. Ideas shows which, or "no library:
    silent" (triangle, shakers, woodblocks... until you give them a track in Logic).
  - Energy, Density, Register, Swing: in Ideas they move the idea you're looking at, and they work live:
    Energy changes the dynamics, Density makes the figures faster or slower, Swing swings them.

New in 1.9.1: fixes
  - Percussion only where the idea plays it. Batuta no longer adds marimba, tambourine, triangle and
    the rest over ideas without drums or timpani (that was the same pattern "over everything").
  - Picking an idea: what you click is what plays. A full-ensemble idea replaces the whole section
    (its lead and percussion picks are cleared), and you can always change it again (no more stuck ideas).
  - Recording: a take that sits behind the beat all through (like an eighth late) is put on the beat by
    itself, and REC learns that delay, so the next takes come in on time. A toast says by how much;
    Cmd+Z undoes it. Off: REC menu > Takes land late > Put late takes on the beat by themselves.
  - Mixer: headroom. 0 dB is now Kontakt volume 100 (not 127), and every fader goes up to +4 dB.
  - Mixer: the percussion section A to Z, in wider strips (two rows), with names you can read.
  - Ideas: instruments in score order: flute, oboe, clarinet, bass clarinet, bassoon, contrabassoon,
    brass, strings, pianos, harp, celesta, glockenspiel, choir, then percussion A to Z. The layers too.
  - Podium: Enter takes you back to bar 1. Lines always opens your lines (even with notes or bars picked).
  - 40 new ideas for the whole orchestra (Film, Trailer, Action, Fantasy, Horror, Hybrid, Modern, Romantic,
    Classical, Ambient, Ballad, Chamber, Folk, Latin, Jazz, and five Tutti in Signature). All 173 ideas
    for the whole ensemble are checked: every instrument each one names plays.

New in 1.9: one screen, the hall
  Only the look and the way you get around changed. The engine, your songs and every 1.6 control are
  the same.
  - One window. The concert hall is always there, and the top bar has six places instead of pages:
    Stage, Podium, Ideas, Lights, Console and Backstage. Going to a place moves the camera and changes
    the lights in the hall. It doesn't swap the window.
  - The new logo: the seating plan with the baton, in white inside the plugin. The app icon is the
    colour one.
  - Stage: the players glow in the colour of their job (melody, counter-line, harmony, pad, rhythm,
    bass, colour). Silent players stay dark. Click a player and their card opens beside their chair,
    with a line to it: Players, Role, Figure, Articulation, Octave, Level, Double, Variation, Why,
    Reset and Close-up. Click outside it or press Esc to close it. "Orchestration" opens the
    ensemble, the orchestra colour and what changed.
  - The section strip in the bottom bar replaces the Sections page:
      Live; your sections, sized by their bars, each with its idea; + add; split; check; and the
      whole grid.
    Click a section to go there, and click it again for its menu. The grid (every player in every
    section, the timeline, transitions, Map) is still there: click the dots at the end of the strip.
  - Podium: your music on a cream sheet across the lower half of the hall, which stays lit above it.
    The tools are on the paper's top edge. Lines ▾ opens your lines and recording. Bars you pick open
    their glass card (idea, Reharmonize, Variations, Transpose, Key, In Sonotation, Hear).
    "▾ lower the score" shows the whole stage.
  - Lights: the curves glow across the hall, with rhythm in amber, melody in coral and flourish in
    lilac. There's no box. Shapes ▾, Settings ▾ and Tracks ▾ open glass cards. Tags on the
    players show which curve they follow; click one to give that player its own curve.
  - Backstage: the hall goes to cool work lights while you set outputs and articulations.
  - Live: full screen, only the hall. The section name sits at the bottom and the players light up
    as you play. Press Esc to go back.
  - Fewer duplicate buttons. Pages and the Sections timeline are gone, and play, REC, Loop and
    Follow tempo are only in the bottom bar. Messages now float above the bottom bar.

New in 1.6
  - Separate outputs for mixing. Batuta now has 16 stereo outputs (1-2 is the main one). In Logic,
    insert Batuta as Multi-Output (16xStereo), then in the Mixer click + under Batuta's channel for
    each output you want. In Outputs, an instrument inside Batuta has "Out 1-2" next to it: choose
    its output, or "Every instrument inside Batuta by section" (strings 3-4, woodwinds 5-6,
    brass 7-8, percussion 9-10, keys and harp 11-12). An output Logic hasn't turned on yet plays
    out of 1-2, so nothing goes silent.
  - The articulation map is found by itself. When you load a patch in an instrument inside Batuta,
    Batuta reads what's loaded (the plug-in, its program, the instrument file name) and chooses the
    map: Symphony Series by family, Cinematic Studio, Heavyocity NOVO/FORZO/VENTO, Spitfire UACC,
    Orchestral Tools SINE, Sonokinetic Ostinato, and your own maps by their library name. When you
    choose a map yourself, Batuta remembers it for that patch (in Music > Batuta > Maps you
    chose.xml) and chooses it every time you load that patch, in any project.
  - The Signature collection: 32 new ideas, shown first (Rhythm > Signature, Lead > Signature, and
    the Signature family of full-ensemble ideas): accented string motors, interlocking strings,
    world grooves under film harmony, glass arpeggios, octave doublings, braams, taiko engines.
    They come after the others: your songs keep their ideas.
  - Every button checked: an automatic test now clicks every button, menu item and window button
    on every page (a demo song and an empty one) and checks saving and reopening, undo, and live
    playing (only what should sound, silence after letting go). It found:
  - Fixed: three Sections settings were lost when you reopened a project: "Stay on your choice
    above" (live follows the song), the switch keys (C0 = LIVE...) and the variation setting.
  - Clicking Split or the tempo in a song with no sections yet now says what to do.

New in 1.5
  - Instruments inside Batuta (from Sonotation's hosting). In Outputs, choose an output and, under its
    name, "Plays on its Logic track (Batuta Link)" > Inside Batuta > your instrument (Kontakt...).
    Batuta plays that output itself: no Logic track or Link needed for it. "Open" shows the
    instrument's window to choose its patch. Everything is saved with your Logic project.
    The instruments are shared out over your Mac's processor cores, and only the ones playing use
    any power. For now they all come out of Batuta's own stereo output (separate outputs come next).
  - Fixed: the percussion ideas used only the orchestra's timpani, bass drum, snare, cymbals and
    toms, so they all sounded alike. 16 new percussion ideas use the whole percussion section
    (shakers, tambourine, hand percussion, metals, woods, mallets, military, gongs, hybrid hits...).
    They come after the others: your songs keep their ideas.
  - Fixed: PLAY IT with a percussion idea played no percussion. Now the idea's percussion plays live,
    in the LIVE column and in sections, the orchestra's drums too.
  - Fixed (Rule 3): where a percussion idea is chosen, Batuta adds no percussion of its own.

New in 1.4.11
  - Fixed (Rules 3 and 4 of the specification): a percussion idea applied to a few bars replaced
    everything there, so only percussion played. Now bars with an idea of their own keep everything
    of their section and change only that idea's layer: a percussion idea plays with the rhythm and
    the lead, a lead goes on top of the rhythm, a rhythm keeps the lead. Live playing in those bars
    keeps your Sections choices too.
  - A percussion idea (on a section or on bars) replaces the rhythm's own drums and timpani, even
    when they share a layer with other instruments; everything else keeps playing. Batuta adds no
    percussion of its own where the ideas chose it.
  - New: song menu > Save a report (something went wrong). It saves a text file in
    Music > Batuta > Reports with what Batuta heard and did in the last minutes (keys, Logic's
    play and stop, links starting and stopping, your edits, Logic changing a setting), the outputs
    and their links, and the song. Send it to me with what went wrong.

New in 1.4.10
  - Fixed: Batuta's settings could be changed by Logic itself. Batuta told Logic each time you changed
    the ensemble, idea, style or section in its window, as if you had turned one of its knobs; with
    automation on Batuta's track, Logic put its old values back when you pressed Play (an ensemble
    with instruments switched OFF, another idea, more instruments). Now Batuta never tells Logic it
    "moved" a knob, the knobs that shape the song (style, idea, section, colour, ensemble, octaves,
    split, follow, phrases, fills, legato) can't be automated, and Logic can't change them while it
    plays. Dynamics, Humanize, Timing, Build and Swing can still be automated.
  - When Logic (a Smart Control or a controller) changes one of Batuta's settings, Batuta says so.
  - Fixed: adding an instrument to an idea that the ensemble had switched off left it OFF. Now it's
    switched on. In Sections, click OFF next to an instrument's name to switch it on; giving it a
    role there switches it on too.
  - Fixed: while Batuta's own track hears your keyboard, notes Logic plays from a region on an
    instrument track (for example notes Logic recorded there while the track was armed) aren't
    handed to Batuta as your playing. The Link window counts them.
  - Fixed: a second track you deleted (a copy of an instrument's track, for its lead) kept the lead:
    the tune went to a track that wasn't there, and you heard nothing. A second track only counts
    while its Link plays; otherwise the instrument's own track plays the lead again.

New in 1.4.9
  - Fixed: changing an idea (adding an instrument, its sliders, a Sections role) brought in other
    percussion (a marimba, a cabasa...): Batuta picked its percussion again each time. Now it keeps
    the percussion it picked in each section; the percussion card has "Batuta picks this section's
    percussion again" when you want a new pick.
  - Fixed: recording, a chord you play on a moving figure (arpeggios, pulses) waited for the figure's
    next note (up to an 8th) before sounding. While you record, it sounds the moment you play it.

New in 1.4.8
  - Fixed: with instrument tracks record-armed in Logic, Logic sends your keyboard to them and not to
    Batuta's track: each armed track played your keys on its own instrument (the same instruments
    whatever the idea), and the orchestra didn't answer. Now an armed Link hands your keys to Batuta,
    which arranges them as usual, whichever tracks are armed or selected; a key Batuta also hears
    itself is played once.
  - The switch at the bottom of the Link window: your keyboard on this track GOES TO BATUTA (the
    default), PLAYS THIS INSTRUMENT (to play that track yourself), or MUTED.
  - The Link window's "Your keyboard on this track" line counts the keys sent to Batuta, the ones
    Batuta had already, any played on the track, and Batuta's own MIDI out kept out.

New in 1.4.7
  - Fixed: a track that also receives Batuta's own MIDI out (Logic's Internal MIDI In set to Batuta's
    track, often copied when you duplicate a track), armed or monitoring, played the whole orchestra on
    its instrument (the Cabasa playing everything, the Cello solo firing on its own). Its Link now
    recognises Batuta's own notes and never plays them a second time.
  - Fixed: in an older song (without the percussion outputs), the template's percussion tracks
    followed their number to another instrument. Older songs now open with the whole percussion
    section and the bass winds, and a track named for an instrument the song doesn't have stays put.
  - Sections: Orchestra / More 1 / More 2 under the instrument names: the percussion beyond the
    orchestra's own and the bass winds have their rows. Click one: Auto (the idea, or Batuta picks),
    Plays (pulse, ostinato, hits, roll, crescendo roll; tuned ones also the tune, arpeggios, held
    chords), how fast, level; or Rests. Where an idea or you choose percussion, Batuta adds no other.
  - Ideas: a layer's instruments menu has Percussion (more) and Bass winds: an idea can have shakers
    and a cabasa in 16ths, the marimba in arpeggios. Live, the idea's percussion plays too.
  - Batuta Link window: "Reaching this track" says what arrives besides Batuta's part: your keys
    played on this track, your keys left to Batuta, Batuta's own MIDI out kept out.

New in 1.4.6
  - Live, the octave you choose in Sections (and in an idea) is kept: the horns an octave up stay
    an octave up (past the top of the instrument it folds back).
  - Sections: a Double row (As the idea / None / + 8vb / + 8va), live and in the song.
  - Live, "only the harmony" plays the idea's whole accompaniment (chords, pads and bass), as split
    at C4 does: every string section in a strings idea, not only the violins.
  - Changing ideas and leads: a whole ensemble with its own tune replaces the lead you had; bars
    with their own idea take the section's new one; live follows what you just changed.
  - Ensembles (Orchestra): live now plays the ensemble you chose, the way the song does (a piano trio:
    piano, violin and cello take every job), and the ensemble picks the players: a string quartet,
    a piano trio or a woodwind quintet the soloists, a chamber orchestra or strings and piano the
    small sections, where you have them mapped (otherwise the nearest that sounds).
  - REC: takes land late? REC menu > Takes land late? > Measure it: tap 10 quarter notes along with
    the song; Batuta measures how late you land on your setup and moves takes that much earlier
    (now up to 400 ms).
  - Ideas: changing a built-in idea's instruments makes your copy and uses it where you're looking
    (the section, the bars you selected or the whole song) and in LIVE. Your idea > Save to your
    library keeps it for every song; Packs > From your library brings it into another song.
  - Sketch: How you record > one line lists every one of your lines, and Single instrument.
  - Outputs > More: Save these outputs as a template / Load an output template (your libraries and
    maps, set up once). Each project keeps its own copy of the maps it uses: changing a map in
    another song no longer changes this one.
  - Cinematic Studio style legato (one key for the articulation, a second key whose velocity turns
    legato on or off): live and when you play a track yourself, both keys go out with their
    velocities, so sustains and shorts turn legato off.

New in 1.4.5
  - Fixed: opening a project, a Batuta Link could move to another instrument because of its track's
    name (1.4.2 renumbered the outputs, so an older template's "16 Harp" pointed at output 16, the
    bass clarinet now). A Link in a saved project keeps its output; renaming a track afterwards
    still moves its Link. If 1.4.2 or 1.4.3 already moved some Links in a project, choose their
    output again in the Link window once (the filters make it quick) and save.

New in 1.4.4
  - Sketch: as many lines as you need. The list under "Your lines" scrolls (the mouse wheel or
    the Up / Down arrows), and a new line shows itself.
  - Outputs: Save as mine, Use on, Profiles, Logic art. set and Test it on every output, plain notes,
    drums, pianos and phrase libraries too.
  - New arpeggios, written and live: down-up, in 3rds and in 4ths (up the scale), random (every note
    once per round, never the same twice in a row), pedal (the low note between the others) and
    in-out (outside notes closing in). In Sections > Figure, and in 51 new ideas: Rhythm ideas for
    strings, woodwinds, piano, harp and mallets, and Modern / Hybrid ones (Broken 3rds machine,
    Minimal 4ths, Random glass, Pedal engine, Closing in, Down-up waves, Synth arp in 4ths, Three
    against four, Glitch pulse). Your songs keep their ideas: the new ones come after.

New in 1.4.3
  - Fixed: playing live, the selected idea's chords also went to the marimba and other percussion
    (and the bass clarinet). Live, you hear the idea's own instruments only; the extra percussion
    joins with its rhythm only where the idea plays drums, and the marimba, vibraphone and the other
    tuned ones never take your chord. The song itself is unchanged.

New in 1.4.2
  - The percussion is in alphabetical order (Agogo, Anvil, Bass drum...), the orchestra's own
    percussion (timpani, snare, cymbals...) mixed in with the rest.
  - Bass clarinet and Contrabassoon, in the Woodwinds: under the clarinet and the bassoon. Batuta
    writes for them under the bass line (the contrabassoon an octave down in big, dark sections; the
    bass clarinet in calm, warm or dark ones). + Add > Bass winds puts them back if you removed them.
  - The output numbers go in order down the list: 1, 2, 3... A version keeps its instrument's
    number with a letter (5a, 5b, 5c). The numbered Logic template follows.
    Your 1.4.1 template still works: a track's instrument name wins over its old number.
  - Symphony Series Percussion map: hits C2 (accents D2), edge E2, tremolo roll G2, crescendo roll
    A2, flam B2 (Kontakt's names, C3 = middle C). A roll that leads into the next section, or under
    a crescendo, uses the crescendo roll. New songs start their percussion on this map.
  - Batuta Link window: filters (All, Strings, Woodwinds, Brass, Percussion, Keys, Small sections,
    First chairs, Solos) with how many outputs each has; the list follows Batuta's numbers.

Earlier: new in 1.4.1
  - Mixer: an idea's fine-tune window has PERCUSSION SECTION: a fader for each percussion
    instrument, under the idea's PERC group (Kontakt's volume, CC7).
  - Orchestra: the stage lists the percussion section playing in the section you're in (lit while
    it sounds). Expression: the percussion follows the Cymbals lane, the tuned ones the
    Glockenspiel lane (their names say so).
  - Live: the percussion section plays with you too: in the section you stand on, each instrument
    plays its pattern there (the shaker's eighths, the tambourine's backbeat); marimba, vibraphone,
    xylophone and bells play the chord you hold.
  - Quicker: Batuta works out every track about four times faster after each change.
  - After Logic quits badly, Batuta Links no longer think Batuta is still there.

New in 1.4
  - Every articulation for every instrument: strings get portato, whole-tone trill, con sordino,
    flautando, harmonics, sul ponticello, sul tasto, col legno, Bartok pizzicato, glissando,
    repetitions and swell; brass muted, stopped (horns), flutter tongue, rips, falls, double and
    triple tonguing; woodwinds flutter tongue, rips, staccatissimo; timpani normal hit, accent, roll,
    flam and damped; glockenspiel roll; harp harmonics, glissando, bisbigliando and etouffe.
    Map the ones your library has (Outputs, LEARN): Batuta uses them. The others still work:
    Batuta plays the nearest one your library has, by itself. The menus show which (a tick: your
    library has it; an arrow: what it plays instead).
  - Timpani rolls are rolls: your library's roll if you map it, else Batuta writes the strokes
    (about 15 a second, growing with the dynamics); after the roll, normal hits again.
  - Versions of an instrument: Outputs > + Add > Small section, First chair or Solo. Each one is its
    own output with its own library and its own Logic track (Batuta Link). Chamber and Transparent
    use them by themselves (a solo violin for the tune, a small section for the rest); in Sections,
    PLAYERS chooses who plays an instrument in each section.
  - The percussion section: 35 more instruments from the Symphony Series Percussion list (xylophone,
    marimba, vibraphone, crotales, tubular bells, field drum, rototoms, timbales, piatti, suspended
    cymbal, gong, tam-tam, triangle, tambourine, sleigh bells, mark tree, agogo, castanets, claves,
    woodblocks, shakers, guiro, ratchet...). Each is its own output. Batuta writes for all of them
    and picks a few per section: sparkle in quiet sections, a groove where the music moves, bells
    in latin rhythms, piatti and tam-tam on the climax, a swell or a fill into a bigger section.
    One with no library or no track is simply silent. New songs have them all; an older project
    keeps its outputs (Outputs > + Add > Percussion).
  - Batuta arranges for the orchestra you have: once you use Batuta Links, an instrument with no
    Link doesn't get the tune, the bass or a counter-line: they go to the nearest instrument that
    plays (a horn's tune to the trombone or the cellos). Outputs > More > Forget which tracks were
    linked starts again.
  - Outputs: the families fold (Strings, Brass, Woodwinds, Percussion, Keys and harp), an
    instrument's versions fold under it, the list scrolls. Every row says its Link: "Link 3a" when a
    Batuta Link plays it. COPY an output's articulations, PASTE TO... other outputs (tick them), or
    APPLY TO ALL of the family, once: change one later (the basses' key switches on C4) and only
    that one changes.
  - Numbers everywhere: outputs are 1-24, a version is its instrument's number with a letter (3a,
    3b, 3c), the percussion goes on from 25. Batuta Link shows its number big in its window.
  - Set up Logic: the template has a track for every output, named with its number ("03c Violin I
    Solo"), in Batuta's order. A Link on a track named that way plays that output by itself, and
    new Links take the outputs in Batuta's order.

New in 1.3
  - Outputs: a change to an output's articulations, keys or controls changes that output only.
    When other tracks use the same map, this track gets its own copy first ("Use this map on"
    shares a map on purpose). Choosing a library for one output no longer moves the others,
    and a track's timing and calibration (Feel) stay on that track.
  - "As is" live: each instrument plays exactly the keys you hold that it reaches, the bass your
    lowest key. Letting go of a key only stops that note: no more notes you didn't play, none
    missing (the chord used to be voiced again on every change).
  - Divisi, who does it (Outputs, strings): Off, a2, a3 (Batuta divides) or Library: the track
    gets the whole chord and Batuta turns your library's auto-divisi on (its CC) where it plays
    chords. Learning the auto-divisi CC picks Library for that track.
  - Batuta suggests chords for a tune alone: right after you record only a melody, the chords
    Batuta hears in it (they play already) show faintly in Sketch, with "Keep them" (written into
    your Chords and Bass lines, to change as you like) or "Play my own" (your keyboard goes to the
    Chords line: press REC).
  - Time signatures like Logic: the time signature in the header sets the whole song from bar 1,
    or a change from the cursor's bar on; right-click a bar number in Sketch for a change there.
    A change lasts until the next one; your notes stay where they are in time. Changes show in
    Sketch's ruler; click one in the header's menu to remove it.
  - Octave doubling: a layer's octave menu (Ideas) also has "Also an octave above (8va)" and
    "Also an octave below (8vb)": the same instruments play both octaves, written and live.
  - Expression: Up / down and Intensity move the curves you see (rhythm, melody, flourish), and
    what you draw is what's sent.
  - Recording in Batuta: notes land where you played them. Batuta takes off the sound card's round
    trip (you play to what you hear); REC's menu > "Takes land late? Move them earlier" for more.
  - Second tracks: Batuta Link on a second track says what it plays and how many notes it has, or
    why it is silent (no section has that instrument in both the rhythm and the lead with
    "divisi (second track)" chosen in the orchestrator's check).
  - Zoom like Sonotation's Edit screen: the pill sliders (- and + at the ends, a knob to drag) on
    Sketch's roll and the close-up editor (time along the bottom, notes down the right side), on
    Expression's curve and Sections' timeline (time). Scroll, pinch and the keys still zoom, and
    the sliders follow. Fit (Sketch, close-up) shows everything again.
  - Labels with arrows and dots that showed odd characters (Outputs, the crash message) are fixed.

Playing live in Logic: arm the instrument tracks (important)
  Logic runs only the selected track and record-armed tracks in real time; the others are
  processed ahead in big chunks and paused when quiet. So a Link on a track that isn't armed
  hears Batuta late, or not at all.
  1. Click R (record) on every instrument track that has a Batuta Link (and keep Batuta's
     track selected). The Links skip the keys Batuta already plays: nothing doubles.
  2. Logic > Settings > Audio > Devices: I/O Buffer Size 128 (or 64).
  3. Logic > Settings > Audio > General: Process Buffer Range: Small.
  4. File > Project Settings > General: untick "Only load plug-ins needed for project
     playback".
  To record, use Batuta's REC button (not Logic's Record): Logic then records nothing on the
  armed tracks, and they can stay armed.

Komplete Kontrol (optional)
  The build also installs Batuta as a VST3. In Komplete Kontrol: Preferences > Plug-ins >
  Rescan. Then load Batuta inside Komplete Kontrol on Batuta's track (instead of Batuta
  directly), so your Kontrol keyboard's knobs show Batuta's knob pages. Use one Batuta per
  project: either inside Komplete Kontrol or directly on the track, not both.

New in 1.2
  - Mixer (the new seventh tab): your song by section, each section and its cards in its colour
    from Sections, scrolling left and right. Each section shows its ideas and its flourish; an idea in
    several sections has one balance (move it in one, it moves in all). Each idea has four faders in dB: Rhythm, Lead, Pianos,
    Percussion. Click an idea's name for its 24 tracks, one fader each (a group fader moves
    its tracks together and keeps your fine-tuning), and its Shorts: that idea's staccato,
    spiccato, pizzicato and marcato against its other notes. Volume only: Batuta sends
    Kontakt's volume (CC7), 0 dB = CC7 127; velocity, the mod wheel and expression never
    change. Nothing is sent until you move a fader. Double-click a fader: back to 0 dB.
  - Library controls (Outputs, at the end of a library's articulation list), by CC: Legato
    speed (fast in quick runs, slow in long lines), Legato on/off (for libraries with sustain
    and legato in the same slot) and Auto-divisi (on where the track plays chords, off for
    lines, or always on / off). Pick the CC or LEARN it by moving the controller; then its
    values. When the library divides, Batuta's own Divisi stands aside on those tracks.
  - Every idea plays only the instruments it lists (what its card shows). Batuta no longer adds
    pianos, drums, celesta or choir by itself (a lead like "Violins, flute an octave above"
    brought the drums in). Checked on all 600 ideas, alone and with a rhythm idea. To have
    them, choose an idea that names them, or give the track a role in Sections.
  - Library controls, smarter: where a part plays several notes at once (a held chord), the
    legato switch turns OFF (legato plays one note at a time; your sustains are on that slot)
    and the library's divisi turns ON; on a line, legato ON and divisi OFF. An arpeggio or an
    ostinato plays one note at a time: divisi stays off. Live, legato speed follows how fast
    you play. These are MIDI CCs: in Kontakt, right-click the knob > Learn MIDI CC#
    Automation, then LEARN it in Outputs.
  - Expression by the job: two curves instead of one master. The RHYTHM curve goes to every
    instrument while it plays the rhythm (chords, figures, bass, pads, percussion); the MELODY
    curve to every instrument while it carries the tune, its second voice, a counter-line or the
    flourish. Section by section: when the tune moves from the violins and flute (bars 1-4) to
    the horns (bars 8-16), the melody curve moves with it. One stream per track, never doubled;
    where an instrument changes job at a section edge it glides from one curve to the other.
    The two are independent: draw the rhythm from p to ff under a tune that stays at mf. The
    sections show in their colours on the curve; under it, who follows which curve where you
    point. A track can still have its own curve (click it). CC1 only by default (Both sent the
    same curve on CC1 and CC11: soft got softer twice).
  - A third curve, FLOURISH: every instrument while it plays the flourish (runs, sweeps,
    sparkle) follows it. Until you draw it, it is the melody curve.
  - Recording with the mod wheel draws it into the curve of what you record (your Flourish line
    into the Flourish curve): the lead, a second
    voice, a counter-line or your flourish into the Melody curve; the rhythm or the bass into the
    Rhythm curve; both hands into both. Only the bars you played change.
  - Live follows the section you stand on: with Logic stopped, your keyboard plays the idea of
    the section where the cursor is (it stayed on the LIVE column's idea). PLAY IT in Ideas
    plays that idea until you move the cursor. Sections > Live menu: "The section at the
    cursor" (the default), LIVE, or a fixed section.
  - "As is" ideas (115, first under Rhythm and under Lead): your notes exactly as you play them,
    with one articulation only. Rhythm: your chords on your attacks and your bass line, for
    strings, upper strings, basses and cellos, violas and cellos, violins, brass, horns, low
    brass, woodwinds, in sustain, staccato, spiccato, marcato, pizzicato, tremolo, trills (each
    as its family plays them). Lead: your tune on violins, all violins, violas, cellos, violins
    and cellos in octaves, horns, trumpets, trombones, flute, oboe, clarinet, bassoon, from
    legato to trills. The first 600 ideas keep their numbers.
  - The demos have their expression back, drawn: the rhythm curve's arc (rising where a section
    builds), the melody curve a step above, breathing with each section.
  - Expression: picking a track to fine-tune, the ones playing that job here (this section's
    idea, at the cursor) show in green, first; tracks with their own curve show green where
    they play.
  - Sketch: QUANTIZE (where SNAP was): the grid (1/1 to 1/32, and triplets), snapping while you
    draw and move, and quantizing the selected notes with a strength (100% on the grid, 50%
    halfway). Q quantizes the selection. Selecting with a box picks only the lines that are on.
    KEYS lists the shortcuts: Cmd+C / X / V / D / A, Delete, Option-drag (a copy), Ctrl-drag
    (off the grid), arrows, Q. Letters now reach Batuta however the Mac sends them (Cmd+a = Cmd+A).
  - Ideas: RESET (your changes to an idea's sliders) no longer sits on the header, and it leaves
    your Mixer volumes alone.
  - Lead first, rhythm after: adding a rhythm idea to a section that has only a lead now puts the
    rhythm under it (it replaced the lead). And right after you choose ideas (APPLY in Ideas,
    the RHYTHM / LEAD picks in Sketch), the orchestrator's check opens if an instrument is in
    both (the cellos in the rhythm and in the lead).
  - REC's count-in: exactly the beats you chose (4), then beat 1, on the same clock as Batuta's
    playback and the click (it gave a fifth click and started late). What you play in the
    count-in isn't recorded; a note a hair early lands on beat 1.
  - Logic's tempo with Logic stopped: change it and Batuta's song takes it (it only did while
    Logic played). A demo keeps its own tempo and tells you which to set in Logic.
  - Mixer moves are heard at once: while the song plays (the new volume goes out right away, not
    at each track's next note) and while you hold a chord live (nothing restarts).
  - Keyswitches can be on any octave (C-2 to G8): low instruments often have theirs on C4 and
    up. The menu used to stop at B1.
  - Lead ideas: APPLY gives two choices, "With the rhythm" (on top of the section's rhythm
    idea) or "Use it alone" (only the lead).
  - Recording (Sketch, right panel): "Recording into" the section at the cursor, with its
    three picks: RHYTHM (a rhythm idea or a full ensemble), LEAD (or none) and FLOURISH (or
    none). How you record: BOTH HANDS (split at C4: chords left, tune right) or ONE LINE
    (the whole keyboard for the rhythm, the lead, the bass, a second voice, your flourish, or
    one instrument). The first take in a song with no sections makes section A from your
    picks.
  - The orchestrator's check: right after you record, the instruments asked to play two parts
    at once (the rhythm's and the lead's tune or second voice) with a fix that moves a whole
    part for the whole section: to the nearest instrument of the same family that already
    plays the rhythm (divided), a second voice to a free instrument that blends, or a second
    track. Or "the tune takes it", or leave it. Do all the suggestions, or Later: the check
    chip in Sections shows "clashes" until you choose.
  - Opening a MIDI file starts clean, like a new file: the sections it finds, your notes on
    Piano 1 as written ("As it is (piano)"), no expression drawn; choose each section's ideas.
  - Mixer: each flourish your song uses has its own volume fader, after the ideas.
  - Flourish, the third layer (Sections, right-click a section > Flourish): runs, scales,
    sweeps, sparkle, trills and rips in front of the music, neither the melody nor the
    accompaniment. Six to start: Rushing scales, Woodwind runs, Harp glissando, Sparkle,
    Trills, Brass rips. Each section has its own (or none), played by its own instruments or
    by Strings, Woodwinds, Brass, Colours or your choice, and where: into each phrase, on the
    tune's long notes, section starts, all the time, section ends. Batuta writes it from your
    tune and chords, never on the instruments playing the tune; they leave what else they play
    where the flourish plays. "Edit these notes" turns Batuta's flourish into your Flourish
    line in Sketch; "Write your own" gives you that line to draw or record (only the flourish's
    instruments answer your keyboard). The Sections grid shows who plays it.
  - New demo, Moonlit flight: an original fantasy misterioso (D minor, 3/4) with a rhythm
    idea, a lead idea and a flourish in each section: violins and glockenspiel, then flute
    with celesta sparkle, clarinet with flute runs, horns while the violins rush, and a harp
    sweep home.
  - REC with a click: with Logic stopped, REC counts 4 beats in on a click (Batuta's own
    sound, on its track), then Batuta plays from the cursor and records, the click going on
    (accent on each bar's first beat). REC's menu: count-in 4 beats, 2 beats or none, and the
    click on or off. With Logic playing, use Logic's metronome and count-in.
  - Playing or recording only one line: the panel's "Into one line" now also sets your
    keyboard to that line (it left the whole orchestra answering). Only the tune brings its
    second voice too (cellos with violas a 3rd above: both). The piano roll dims what's outside
    the range of the instruments that answer, and names them.
  - Live second voices use the idea's interval (a 3rd above, a 6th below...); before, live
    always used SMART. Choir and celesta no longer double a lead idea's instruments.
  - A new song plays live straight away: PLAY IT in Ideas works before you add any section
    (it was silent). HEAR IT plays the idea you are looking at; on a song with nothing
    written yet it plays it over an example (C, Am, F, G). In a new song, APPLY becomes
    "Start section A (4 bars) with it".
  - Playback: Batuta no longer draws an expression curve of its own on a song (it starts
    flat until you draw one; the ideas' levels, building sections, swells, crescendos and
    diminuendos still shape it). No sforzandos or "fp" unless you turn them on (Expression
    tab, the switches next to "Sforzando" and "fp, then crescendo"); songs saved with 1.1
    have them switched off too. Your own written legato notes are left as you wrote them:
    legato only where you overlap two notes, and nothing is stretched.
  - Playing live over the song: on the instruments you play, the song's dynamics (its mod
    wheel and expression curves, swells and sforzandos) and its articulation changes stand
    aside; your notes start at full expression with your mod wheel (or a medium dynamic),
    and when you stop the song's own come back. Nothing left over from the last playback.
  - A new song starts empty: no sections, no ideas, no expression drawn. Sections > + Add
    section > "The first section: 4 bars" (then the next 4 bars after it, and so on); drag
    a section's end to make it longer. Bars after the last section stay silent.
  - The outputs (new songs and the Logic template) in this order: Piano 1, Piano 2, Violins I,
    Violins II, Violas, Cellos, Basses, Trumpets, Horns, Trombones, Tuba, Flutes, Clarinets,
    Oboes, Bassoons, Harp, Bass drum, Toms, Snare, Timpani, Cymbals, Celesta, Glockenspiel,
    Choir. Your saved songs keep theirs.
  - Batuta Link added to many tracks at once (select the 24 tracks, add it once): each Link
    takes the next output no Link plays yet, in order. (A plugin can't rename Logic tracks:
    the template from song menu > Set up Logic comes with the tracks named.)
  - Ideas come in four kinds, and the Ideas page is a funnel: 1, the kind (Rhythm, Lead,
    Percussion, Full ensemble); 2, which one (a figure: pulses and stabs, ostinatos and
    runs, arpeggios, plucked, dances, held chords; an instrument: strings, woodwinds, brass,
    keys; drums or timpani; or a family for the full ensembles); 3, the idea.
    The library has 600 ideas: 352 rhythm, 68 lead, 55 percussion and 125 full ensembles.
    Rhythm figures in the spirit of phrase libraries, each on the ensembles that suit it
    (strings, high or low strings, woodwinds, brass, piano, harp, pizzicato, strings and
    winds, hybrid, mallets): pedal-note ostinatos, rocking, climbing, circling and leaping
    sixteenths, triplet swirls, gallops, 3+3+2 and 3+2+2+1 stabs, anticipations, arpeggio
    contours, scale runs, trills and swells. Leads: every section instrument on the tune,
    with a second voice (3rds, 6ths, 10ths, 5ths) or an octave doubling. Percussion: toms,
    kick and timpani rhythms named by where they hit ("Toms on 1, 2&, 4").
    World rhythms on the strings: the Cuban cinquillo, son clave and habanera, the bossa nova
    clave and baião from Brazil, the Arabic maqsum, the West African 12/8 bell, Balkan aksak
    (3+3+3+3+2+2), Indian khanda (5+5+6), flamenco bulerías accents, and violins interlocking
    like a Balinese gamelan.
  - Meters: 52 ideas made for 3/8, 3/4, 5/8, 5/4, 6/8, 6/4, 7/8, 7/4, 9/8, 11/8 and 12/8,
    with the groupings each is felt in (7/8 as 2+2+3 or 3+2+2, 5/4 as 3+2 or 2+3, 9/8 as
    3+3+3 or the Turkish 2+2+2+3, 6/8 lilting or in hemiola...). The bass marks the groups.
    In Ideas, under Rhythm, the meter chips show only the ideas made for that meter (the dot
    marks your song's).
  - Layered loops: 48 grooves of several rhythmic layers at once, for strings, brass and
    woodwinds: gallops against off-beats, triplets against sixteenths, pulses under swells,
    interlocking players.
  - Second tracks: when a section's rhythm idea and its lead idea use the same instrument
    (violins in the staccatos and violins on the lead), Batuta says so. In Logic, select that
    track and duplicate it (Track > New Track With Duplicate Settings): the copy's Batuta Link
    becomes its second track by itself (Link channels 25-32, named like "Violins I 2"), with
    the same library and settings. The original track plays the rhythm, the copy the lead,
    in the song and live. Outputs > 2ND TRACKS lists them (and removes one). A second Link on
    the same output when no lead needs it stays a plain double, for layering two libraries.
    (Export MIDI doesn't include the second tracks yet.)
  - Your mod wheel, section by section: every take keeps your wheel. In each section, each
    line's dynamics are Batuta's (your wheel ignored), Mine (exactly as you played) or Both
    (your wheel sets the level, Batuta keeps its swells, phrase shapes and accents on top).
    The ▾ next to REC sets it for the next take (Both by default); change it later in
    Sections: right-click a section > Dynamics in... > the line.
  - Modern rhythms: the gallop (long-short-short sixteenths), off-beat pulses, accents on the
    "and", 3+3+2 stabs and kicks. These rhythms, the world rhythms and each figure's path
    through the chord play the same way live as in the song.
  - Toms instead of snare: the percussion leans on toms (low, mid and high, in eighths or
    sixteenths, 3+3+2 hits), drum fills run across the toms, and the snare stays only where it
    belongs (marches, Bolero, big band, the spy theme, pop drums).
  - A section plays a rhythm idea with a lead idea (and a percussion idea) on top: pick a
    lead or percussion idea and APPLY adds it to the section ("Add as the lead of..."). The
    section shows both: "Strings 8ths, accents on 1 and 3 + Violins lead". Take it off again
    with "- LEAD" / "- PERC" in Ideas, or right-click the section in Sections. Live, with the
    keyboard in two: your left hand plays the rhythm idea, your right hand the lead.
    A rhythm idea with no lead takes the whole keyboard (live and when you record), so you can
    record the bass and chords anywhere. The drums of a percussion idea play in the song, not
    live (the timpani do play live).
  - REC (top of Batuta, next to Follow tempo): records what you play into your sketch, without
    recording anything in Logic. Choose what you record in Sketch (the menu where the pencil
    is: everything split at C4, or only one line: the chords, the lead, the bass, a second
    voice...), press REC, play, press REC again (or Space). With Logic stopped, Batuta plays
    from the cursor; or press Play in Logic (not Record) and Batuta records while it plays.
    Your mod wheel (or pedal) during the take becomes the dynamics of only the instruments of
    the line you recorded, in those bars: record the chords, then the lead on top with its own
    wheel, then the bass, and each keeps its own dynamics. With REPLACE, only the instruments
    of the line you record go quiet while you record; you hear the rest of the song.
  - A new, empty song is silent: the drums play only in bars where your sketch has music.
  - Cymbal crash, live: hold a chord in the bass-and-chords zone, let go of its lowest note
    and strike it again hard (velocity 100 or more, in any key): the cymbals crash at the
    velocity you played and ring on. The bass keeps playing the note you lifted for half a
    second, so it doesn't move while you strike it again; if you don't, it follows the keys
    you still hold. The note is the Hit key of the Cymbals output in Outputs (General
    MIDI C#2, or choose or LEARN your library's crash key). Change how hard, or turn it off: Sections >
    LIVE menu > Cymbal crash. (The crash isn't recorded into your sketch yet.)
  - Your keyboard on armed tracks: when Logic sends your playing to every record-armed track,
    each Batuta Link now skips the keys Batuta already heard, even when Logic runs that track
    late in big chunks. Before, those raw keys could reach the instruments too: your tune on
    the violas and cellos, or C2-E2 setting off a percussion patch.
  - Section edges in the timeline are easy to grab (a wide zone around the line).
  - The two ideas called "Minuet" are told apart: the flute one is "Courtly minuet".
  - Your live settings (split, octaves, timing, pedal, crash...) come back when you reopen a
    project.

New in 1.1
  Fits right into Logic
  - Tempo map both ways. Song menu > Logic > Learn tempo map: press play in Logic and Batuta
    writes down every tempo change (ramps too). Save tempo map and markers (or drag "Map" in
    Sections onto Logic's tracks at bar 1, choose Import when Logic asks about the tempo, then
    delete the small "Tempo map" track it adds).
    Sections has a tempo lane: a section's own tempo, a ritardando or accelerando into the
    next one.
  - Logic markers become sections: song menu > Learn markers (a MIDI file exported from Logic
    with File > Export > All Tracks as MIDI File). Its tempo comes along too.
  - Set up Logic (song menu, and the first time Batuta opens): a 24-track template with the
    song's tempo map, time signatures and sections as markers. In Logic: File > Open, pick it.
    Save it as your Logic template once and every song starts ready.
  Musical intelligence
  - Reharmonize (Sketch, pick bars): richer, darker, brighter, more modal, simpler or a
    surprise. Four options under your tune, hear each, use one: the orchestra follows.
  - Variations of your tune (Sketch, pick bars): heroic, tender, minor (or major), a waltz in
    3/4, augmented, a fragment in sequence, inverted, ornamented. Into a section, or as new
    bars at the end.
  - Countermelody: a new role (and ideas "Tune and countermelody", "Woodwind dialogue",
    "Lush strings"...). A tune of its own: against yours, moving where yours holds.
  - Transitions: the diamond between two sections in Sections (or right-click a section):
    riser, swell, pickup run, drum fill, silence then hit, modulation up a step. They're a
    starting point: the diamond's menu > Edit its notes opens each instrument close up, and
    your notes stay. Endings too (right-click the last section > Edit the ending's notes).
  - Endings: right-click the last section > How the song ends: big final hit, fade on a held
    chord, ritardando to the tonic, Picardy third, echo of the theme, stinger.
  Sound and realism
  - Articulations by phrase (Outputs, per track, on by default): legato across a slur, one
    bowing through a figure, accents on syncopations.
  - Divisi for the strings (Outputs): a2 or a3, the other notes go to string sections with room.
  - Library profiles (Outputs > Profiles): a library's map, timing and calibration saved once
    for every project; export and import the file to share it.
  - A library's timing and calibration belong to the library: set them on one track and every
    track on that library gets them; a track that moves to another library takes its values.
  - Changing a track's library moves the rest of its family that was on the same library to
    it (their articulation changes follow). LEARN keeps every track on that map in step.
  Learning and sharing
  - Why? (close-up): click a note for one line on why Batuta wrote it. The Sections card says
    why too.
  - Score view (Orchestra > Score): real notation, four bars at a time. Export MusicXML for
    Sibelius, Dorico, MuseScore or Finale.
  - Idea packs (Ideas > Packs): Dark fairy tale, Epic hybrid, Golden Age Hollywood. Show or
    hide them, export your ideas as a pack, import a friend's.
  The demo songs use all of it: tempo changes, transitions, endings, variations of their
  themes, a countermelody, a reharmonized repeat, divisi, a modulation.
  Playing and recording
  - No LIVE button: your keyboard always plays the orchestra. With Logic stopped you hear
    what you play; with Logic playing you hear the song and yourself.
  - Your keyboard in two (Logic's names, middle C = C3): below C4 your lowest note is the
    bass and the rest the chords and rhythm figures; from C4 up every note is the melody
    (the idea adds the second voice: a 3rd, 4th, 6th... above or below).
  - One menu in Sketch's toolbar (where Draw was): Everything (split at C4), Only one line
    (the tune, the second voice, the chords, the bass...) or One instrument. Live, Logic's
    record and the pencil all follow it.
  - Recording is Logic's record button on Batuta's track (Live on or off). Set Batuta's
    Replace / On top like Logic's (plugins can't see Logic's setting). With Replace, the
    song goes quiet while you record, so you hear only your new take.
  - Follow tempo / Free (the button next to Loop and Play): with FOLLOW TEMPO (the default)
    a new chord in an arpeggio or ostinato comes in on the figure's next note (the next 8th,
    the next 16th...); a hair late, it joins at once, in time. FREE: the moment you play it.
    The tune is always free, and held chords always change at once.
  - Live plays like the written arrangement: Trio sonata's cellos in pizzicato, tremolo where
    the idea has tremolo, loud basses accented, fast arpeggios spiccato.
  - Every melody instrument is heard: one that can't reach your note plays it an octave or
    two lower or higher (the horns under the violins), instead of staying silent.
  - Live, your tune and held chords go to the library exactly as you play them: each note from
    key down to key up, at your velocity, with your mod wheel as expression. Nothing is
    stretched or re-struck, and the key switch isn't repeated, so the library's own legato and
    portamento (by velocity, with its threshold) react to your playing. Fast lines don't choke:
    every change reaches the Links in order, even when Logic runs their tracks in bigger blocks.
  - Live arpeggios, ostinatos and piano figures follow your mod wheel (or pedal) note by note
    while you hold a chord: no more jump in loudness at the next chord.
  - Your sustain pedal, live (Sections > LIVE menu): Dynamics (on by default: with a
    continuous, half-pedal sustain pedal, up is soft and down is loud, so both hands are
    free), Sustain for the pianos (a real sustain pedal for Piano 1 and 2; the rest of the
    orchestra ignores it), or Off. The mod wheel and an expression pedal (CC11) always shape
    the dynamics too: whichever you moved last sets the level. (The piano parts Batuta writes
    already pedal at each chord change, except in dry figures.)
  - I write legato notes early (Outputs > Playing feel, on by default, up to an 8th): on
    woodwinds, brass and strings Batuta keeps your notes exactly where you wrote them, and a
    tune note written up to an 8th before an idea change is the new idea's note: the new
    idea's instrument plays it, with its articulation and its key switch just before it.
    Off: Batuta sends legato notes early itself, by each library's timing. Pianos,
    percussion and short notes always play where they are.
  - Second voice per instrument (Sections card, and the LIVE card): Smart, 3rd below, 6th below,
    3rd above, 6th above, 4th below, 5th below, 3rds & 6ths, or More for every interval.
  - The choir doesn't copy plucked or bouncing string parts: it sings them as held chords.
  - Record-arm your instrument tracks in Logic to keep them awake: the Links skip the keys
    Batuta already plays, so nothing doubles.
  - Logic pauses plug-ins on tracks that have no regions and aren't selected. In Logic: File >
    Project Settings > General, untick "Only load plug-ins needed for project playback". If a
    track still goes quiet while you play live, Batuta names it (select it once, or record-arm it).
  - The tune parts play together: a new key in the tune sounds on the melody and the second
    voice at the same moment, even a repeated note.
  - Octave per instrument, per section: 15mb, 8vb, Normal, 8va, 15ma (Sections card).
  Knobs (for your keyboard's knobs, Logic's Smart Controls and automation)
  - Page 1, Play: Style, Idea (within the style), Section, Orchestra colour, Ensemble,
    Bass zone octave, Melody zone octave, Split point.
  - Page 2, Feel: Dynamics (like the mod wheel), Humanize, Timing, Build, Follow tempo /
    Free, Phrases breathe, Fills, Legato written early.  Page 3: Swing.
  - They follow the window both ways: turn a knob and Batuta changes; change it in Batuta
    and the knob follows.
  - In Logic: open the Smart Controls (B key) on Batuta's track; your keyboard's knobs
    control them. Komplete Kontrol: Batuta is installed as a VST3 too (see below).
  Cleaner
  - New look: readable buttons, one bright button per area, rests as dots in Sections, full
    section names, a quieter stage, a section band in Sketch, brighter text.
  - Things that were in two places now live in one: Open and Import in the song menu,
    transposing the whole song in the KEY card, every LIVE setting in Sections' LIVE column,
    picking ideas in Ideas, Duplicate in a section's menu, saving MIDI in Outputs.
  Fixes
  - Long songs: a Link held only 8192 events, so in long songs a track went silent before
    the end (and bounces stopped there). It holds 65536 now.
  - Delete, the arrow keys and Cmd+Z reach Batuta: a click in Batuta's window now takes the
    keyboard from Logic (before, Logic got them, so deleting selected notes did nothing).
  - New song (song menu > New song...): an empty song in Logic's tempo and time signature,
    32 bars and one section. Draw or record your tune and chords in Sketch.
  - Sections: Delete removes the picked section and its bars (what follows moves up), or, with
    an instrument's card open, makes that instrument rest there. Also in the section's menu.
    Cmd+Z brings it back.
  - Runs and risers follow the chord under them (over A in D Mixolydian they play C#, not C),
    and they no longer cover the instrument that carries the tune.
  - The tempo map file now has a small region in it: Logic skipped a file with only tempo
    and markers, so dragging it did nothing.
  - The LIVE column's card has a Close-up button too: it opens that instrument in the section
    you picked (live itself has no written bars).
  - MIDI you already dragged into Logic keeps the key switches it had: after changing a
    library, drag it again (tracks played through Batuta Link change by themselves).

New in 1.0.2
  - Demos keep their own time signature and tempo. Before, Logic's 4/4 and tempo were
    copied onto a demo, so Gothic carousel (3/4) ended early and its last bars were empty.
    Now Batuta tells you the song's time signature and tempo: set Logic to them and the bars
    line up (Batuta follows Logic again once they match).
  - Ten more demo songs (song menu > Use a demo song), all originals written for Batuta:
      Albion             a British period drama (D major, 84 BPM)
      First light        a heroic build, from one piano to the full orchestra (A minor / C, 80 BPM)
      Distant orbit      space and time: a ticking arpeggio, long notes (A minor, 96 BPM)
      Skyline rush       superhero action over the city (D major, 140 BPM)
      Romance            piano and strings, classical (E flat major, 72 BPM)
      Serenata in G      in the style of Mozart (G major, 132 BPM)
      Dust and glory     an old western (D major, 112 BPM)
      Midnight on Fifth  classic film noir (C minor, swing, 84 BPM)
      Fate in C          in the style of Beethoven (C minor, 116 BPM)
      Celtic voyage      a sea journey with fiddles (D Mixolydian, 100 BPM)
  - Piano: over a chord with another note in the bass (D7/F#), the left hand now plays the
    chord's own notes (it played a C sharp there before).

New in 1.0.1
  - Live: a new note in the tune no longer restarts the accompaniment. Players whose notes
    didn't change keep going; only a new chord (or letting go and playing again) restarts.
  - LIVE on: only what you play sounds (the sketch is silent). LIVE off: only the sketch
    plays, your keys on Batuta's track don't. LIVE is off when Batuta opens. It's also a
    plug-in parameter ("Live"), so Logic can automate it.
  - Ensembles (Orchestra, the top line): Full orchestra, String orchestra, String quartet,
    Chamber orchestra, Woodwind quintet, Brass ensemble, Winds and brass, Strings and piano,
    Piano trio, Epic hybrid. Batuta re-orchestrates for the players you have: the tune, the
    bass and the chords always find someone ("takes the melody (not in this ensemble)").
  - What changed (Orchestra): compared with the full orchestra, for the colour and the
    ensemble; the list scrolls (mouse wheel or swipe over it, or the arrows) and says where.
  - Exported MIDI (EXPORT MIDI and DRAG MIDI) now carries the articulation changes: key
    switches, CC values (UACC), program changes, so the file plays right on your library.
    EXPORT MIDI > untick "Include the articulation changes" for a clean file.
  - Demo songs (song menu > Use a demo song): Fantasy in F, Gothic carousel (a dark
    fairy-tale waltz: E minor, 3/4, music box, choir, clockwork, a Phrygian shadow)
    and Ignition (an action trailer: drone, pulse, braams, rise, theme with choir, action,
    breakdown, final hits). All three are originals.


New in 1.0
  Playing live
  - Your keyboard on an instrument track: select a track that has a Batuta Link and play -
    you hear that instrument. The Link selects its sustain (or legato) first and sends a
    medium mod wheel if you haven't moved yours. Link window: YOUR KEYBOARD ON THIS TRACK:
    PLAYS / MUTED (mute it if you drag Batuta's MIDI onto a track with a Link).
  - What your keyboard on Batuta's track plays on (Sketch > DRAW INTO menu, or Sections >
    LIVE menu): the whole orchestra; only the instruments of the line you draw into
    (draw into Harmony = the idea's harmony instruments); smart, fixed ranges (below C2
    bass, C2-B3 chords, C4 up lead); smart, follows your hands (lowest note bass, highest
    lead, the rest chords); or one instrument, exactly as you play. Smart leaves the second
    voice and counter-line out.
  - Record INTO ONE LINE while live is on one instrument: that line keeps the instrument.
    Any line: click its role in YOUR LINES > Played by. That instrument plays it exactly;
    the ones that had that line in the idea rest there.
  - The register follows your hands: the same chord an octave up lifts the orchestra an
    octave (instruments that can't go there stay put).
  - Notes outside an instrument's range are silent live (never moved to another octave).
  - Figures follow your chord: minor, major, 7ths, 9ths - arpeggios, ostinatos and broken
    chords walk every note you hold.
  - The mod wheel, live (Sections > LIVE menu): dynamics, build (players join and figures
    get busier as you push it up) or both.
  - While the song plays (Logic or Batuta's own play), what you hold follows the idea under
    the playhead, a bar with its own idea included, even with no notes written.
  - Ideas: PLAY IT next to HEAR IT - your keyboard plays the idea you're looking at.

  Dynamics and shapes
  - Shapes are things you handle (Expression, a track; and the close-up): drag one to move
    it, drag an edge to stretch it, double-click an empty spot to add one, right-click to
    change it or remove it, Delete removes the one you picked. Touching one makes the shapes
    of those bars yours. REWRITE SHAPES HERE gives them back to Batuta.
  - The whole curve: Expression > FOLLOW tab > Up / down and Intensity (0-200%), or hold
    Shift and drag the curve. Shapes depth goes to 200%.
  - Each track: Floor (never softer) and Ceiling (never louder).
  - Phrases breathe: each phrase of the tune leans toward its highest note and relaxes.
  - Accents with the library's own articulations: a sforzando or marcato shape on winds,
    brass and strings plays the library's sfz / marcato / fp instead of jerking the wheel.

  Outputs > PLAYING FEEL
  - HUMANIZE: a few ms of spread and a little velocity life (0 = a machine).
  - TIMING, EVERY TRACK and TIMING OF THIS TRACK (-250 to +100 ms), on top of each
    library's own; exported MIDI is shifted the same way.
  - CALIBRATE BY EAR: play the softest and loudest mod wheel, set where your library is
    useful, and how loud it is next to the others. Batuta evens it out.
  - BALANCE THE FAMILIES, PHRASES BREATHE, FILLS INTO BIG SECTIONS (a cymbal swell,
    timpani roll or harp glissando on free players), RITARDANDO IN EXPORTED MIDI, KEEP MY
    CHORD RHYTHM (your staccato / pizzicato chords: the harmony plays your rhythm).

  Writing
  - The close-up: 1, 2, 4, 8 bars or the whole SECTION; WRITE: run up / down (the key's
    scale), arpeggio up / down (the chord), slide, trill, tremolo - over the notes you pick
    or the last beat you see.
  - Second voice interval per idea layer (Ideas > the layer's chip): SMART first (mostly
    3rds, a 6th or 4th where it suits), or any of the 24.
  - Key changes: if notes now fall outside the new key, Batuta asks "N notes fall outside
    F Dorian. Move them into the key?" Yes moves them to the nearest note (quick chromatic
    passing notes stay); one Cmd+Z puts them back.
  - Chords are read from your chord, pad and bass lines (not the tune's passing notes), so
    a D stays a D, an A over E is A/E. 7ths and 9ths are kept.

  Playback and checks
  - Click an empty spot in Sketch: the cursor goes there; double-click plays from there.
  - Sections: scroll through the song. Over the timeline: swipe or scroll to move along,
    pinch, Cmd+scroll or the - + next to TIMELINE to zoom. Over the grid: swipe sideways
    (or Shift+scroll) to move through the sections; the columns and the timeline follow
    each other.
  - LOOP (next to play): the bars you picked, the section at the cursor, 1, 2 or 4 bars.
  - CHECK (Sections, top left): the tune covered, notes too high or low, muddy low chords,
    too many players for a quiet idea - click one to fix it.
  - More libraries: EastWest Hollywood Orchestra, Sonuscore The Orchestra, NI Cremona
    Quartet, NI Session Strings Pro 2, Orchestral Tools SINE (key switches or CC). Their
    keys are starting points: press TEST IT, then LEARN.
  - Demo song in F (the same piece, up a minor third), with the off notes fixed.

Not tried on a Mac yet (1.0): your keyboard through the Links on instrument tracks, the
live modes and the mod wheel build in Logic, shapes dragging with a trackpad, CALIBRATE
and TIMING with real libraries, the new library presets' keys, LOOP in Logic.

New in 0.9
  - Batuta works out which line is what when you open or import MIDI from anywhere:
      one piano track    -> split like two hands: lead, harmony, bass
      several tracks     -> the highest single-note line is the lead, the lowest the bass,
                            lines with chords are harmony, a line that moves with the lead
                            is a second voice, one that moves on its own a counter-line
      a clear track name -> wins ("Lead", "Bass", "Voice 2", "Counter", "Chords"...)
    The message after opening says what it decided; change any line in Sketch > Your lines.
  - IMPORT MIDI... (Sketch, bottom right, and the song menu): adds a MIDI file to this song
    at the playhead (or at the bars you picked). A melody goes into your lead line, a bass
    into your bass line. OPEN MIDI... still starts a new song from a file.
  - Dropping a MIDI file on Batuta asks: add it at the playhead, at the bars you picked,
    or open it as a new song.
  - CAPTURE WHAT LOGIC PLAYS (Sketch > Your lines): copy a region in Logic, paste it on
    Batuta's track, press CAPTURE and play it once. When Logic stops, its notes are in your
    sketch (split or into one line, replace or on top, as set above). No recording, no
    export. One Cmd+Z undoes it.
  - Smoother dynamics. The mod wheel (and CC11) is smoothed over about a beat each side,
    shapes are gentler, and it never jumps (at most 1-3 steps of 127 per 1/16 beat).
  - Sections flow into each other: each section gets a level from its idea (quiet ideas
    softer, big ones louder) and the level eases across each section edge - over one bar,
    or two when the change is big. No more volume boosts when a new section starts.
    A track with its own drawn curve keeps it.
  - Pianos never hit too hard: the loudest note is 100 (Outputs > a piano output >
    Loudest note: 80, 90, 100, 110, 127). Velocities near the top are eased in.
  - Expression: drawing is one smooth stroke and one Cmd+Z (it was one undo per pixel and
    felt laggy). On a track you see two lines: yellow = what you draw, coloured = what it
    sends (with shapes, section levels and smoothing).
  - Rest from Ideas: click a layer's instruments - "<instrument> rests here" (or the whole
    layer) for that section only; the idea stays as it is. They show "(rests)".
  - New demo song: an original epic-fantasy piece in D, 3:30 at 88 BPM. A misty prologue
    (D Dorian), a pastoral tune (D major) that comes back three times - alone, with its
    second voice, and as the triumph - a longing bridge (B minor), the darkening (D minor),
    a heroic horn theme (D minor / Dorian), the triumph (D major with the Mixolydian C),
    a farewell and a quiet ending. Five lines: Lead, Second voice, Runs (counter-line),
    Piano chords, Bass. Song menu > Use the test song.
  - Why not Cmd+V from Logic: Logic keeps copied regions to itself, plugins can't read
    them - CAPTURE does that job. Dragging a region from Logic onto Batuta works only if
    Logic hands over a file (not tried yet).

New in 0.8
  - Your lines (Sketch, right side, with nothing selected): each line says what it is:
    LEAD, SECOND VOICE, COUNTER-LINE, HARMONY, BASS, PAD or OTHER (ignored). The switch
    turns a line off, DRAW (or the DRAW chip at the top) picks the line the pencil writes
    into, + NEW LINE adds one, double-click a name to rename it.
  - Second voice: a new role. It plays your Second voice line if you wrote one; if not,
    it follows the melody at an interval - 24 of them: 2nds, 3rds, 4ths, 5ths, 6ths, 7ths,
    10ths, 12ths, above or below, strict or leaning to the chord, 3rds-and-6ths.
    The variation strip picks the interval (the list names each one).
    Your Counter-line line is played by the Counter-line role the same way.
  - 13 new ideas with a second voice (family Duets): Duet in thirds, Sweet sixths,
    Trumpets in harmony, Woodwind duet, Cello and viola, Trio sonata, Fiddles in harmony,
    Mariachi trumpets, Sax section, Anthem in harmony, Uneasy seconds, Open fourths,
    Choir in harmony. 128 ideas in all.
  - Editing like Logic's piano roll: Cmd+X, Cmd+C, Cmd+V (at the playhead), Cmd+D
    (duplicate after them), Delete, Cmd+A, arrows (Shift: an octave), Option-drag copies,
    Ctrl-drag moves off the grid, Cmd+Z. Right-click a note: the same, and Move to line.
  - Recording on Batuta's track: arm it in Logic and record. The notes appear in Sketch as
    you play; when you stop recording they go into your sketch (one Cmd+Z):
      SPLIT (2 HANDS): below middle C the lowest note is the bass and the rest harmony;
                       above it the highest is the lead and the rest harmony
      INTO ONE LINE:   all into the line you pick (bass, then harmony, then lead...)
      REPLACE / ADD ON TOP: what happens to the bars you record over
    When Logic plays your region back, notes already in the sketch are not arranged live
    again, so you hear each note once. Notes you play along that aren't there still play.

New in 0.7
  - Numbered variations: every figure (pizzicato walk, arpeggio, pulse, ostinato, march,
    hits...) has 24, and it develops every 2 bars, so it never sounds the same twice.
    The strip  < VAR 7 >  NEW  heart  lock  is in each Ideas layer and in the Sections
    card. NEW picks one you haven't tried there; the arrows bring back the ones you
    tried; the heart keeps a favourite in this song and in every song (Music > Batuta >
    Favorite Variations.xml); the lock stops it changing. The number opens all 24.
    Every change is one Cmd+Z.
  - About 50 more ideas (115 in all), in new families: Action, Fantasy, Horror, Hybrid,
    Ambient, Jazz, Latin, Basics, and more Classical, Romantic, Baroque, Ballad...
  - "As it is": a role that plays your MIDI exactly as you wrote it (notes, timing,
    lengths, velocities). Sections card > Role > AS IT IS, or the idea Basics >
    "As it is (piano)". A level you pick (p...ff) scales the velocities.
  - Zoom both ways, in Sketch and in the close-up window:
      time (wider/narrower):  trackpad pinch, or Cmd + scroll (trackpad or Magic Mouse)
      notes (taller/shorter): Option + scroll (trackpad or Magic Mouse)
      move: scroll up/down for notes, sideways (or Shift + scroll) for time
    and the  - <-> +  and  - up/down +  buttons; click the arrows to fit again.
  - Close-up: 1 / 2 / 4 BARS rebuilt (tested here with clicks; tell me if it still
    doesn't change on your Mac).
  - Windows and the Sections card move by dragging any empty spot, not just the top.
    The Sections card is now tall enough for everything (Octave and Level aren't covered).
  - Logic's timeline is the truth: while Logic plays, each bar's time signature comes
    from Logic (bar lines move, notes don't), and the tempo of the first bar.
  - Key of this section: Sections > a section's menu > "Key of this section..."
  - DRAG MIDI: the arrow next to it picks the tracks - one, several or all.
  - The demo song is now 3:29 at 102 BPM: D minor, a 3/4 waltz bridge in B flat major,
    then the theme a step higher in E minor, 11 sections with their own ideas and builds.
  - Notes never go outside an instrument's range (octave changes fold back in).

New in 0.6.2
  - Orchestral Tools presets for Berlin Strings, Woodwinds, Brass and Berlin Orchestra
    (SINE, KS Area Start = C-2, every articulation loaded). Spitfire UACC covers Albion,
    Symphonic, Chamber, Studio and Spitfire Symphony Orchestra in Kontakt.

New in 0.6.1
  - Presets: Heavyocity NOVO, FORZO, VENTO (key switches C-1 to G-1) and Orchestral
    Tools Berlin Strings in SINE (set KS Area Start to C-2). Check each with TEST IT.

New in 0.6
  - LIVE column in Sections: its own idea and instruments for what you play on your
    keyboard. "Live follows" (LIVE, A, B...), and optional switch keys (lowest octave).
    Your mod wheel shapes the dynamics live and when Logic plays back a recording.
  - + ADD SECTION (a copy of any section at the end) and DUPLICATE: no limit.
  - Click the chords row in Sections to play from there.
  - EXPORT MIDI (Outputs): all outputs, each as its own file, one output, or the bars
    you picked; every row also has its own MIDI to drag into Logic. No key switches.
  - Legato: notes overlap and are sent early (per library and speed); legato notes keep
    your sketch's velocity (portamento / speed); short notes carry loudness in velocity.
  - Presets: Spitfire UACC, Cinematic Studio Strings / Brass / Woodwinds timing, Logic
    Studio Strings, Sonokinetic phrase libraries (chords + pattern keys), General MIDI drums.
  - Ideas: octave per layer, EDIT MIDI opens the exact notes; in the close-up,
    USE IN THE WHOLE SECTION turns a bar into a pattern that follows every chord.
  - Windows can be dragged by their top bar.

New in 0.5
  - Choose how long each section lasts: Sections > the "4 BARS" chip on a section
    (2, 4, 8, 12, 16 or any number). The sections after it move.
  - BUILD (gentle or strong): the section grows across its whole length - fewer
    players and softer at first, everyone and louder at the end, drum fills and
    rolls only at the very end. An 8-bar A builds once instead of starting over.

New in 0.4
  - Pianos play like pianists: left hand (bass, octaves, Alberti, waltz) and right hand
    (chords, arpeggios, pulsing chords, the melody), a style for each idea, and the
    sustain pedal (CC64) at every chord change. Piano 2 adds a second piano part that
    doesn't get in the way (Sections: set it to "As written" to hear your sketch).
  - Drums use articulations by themselves: hit, accent, flam, roll, choke. Each one is
    its own key (like Symphony Series Percussion): set them in Outputs with LEARN.
    Rolls swell with the mod wheel. A kit without a roll key gets fast hits instead.

Not yet tried on a real Mac or in Logic - tell me anything that looks or sounds wrong.
Not tried on a Mac: trackpad / Magic Mouse zoom, reading time signatures from Logic,
recording and CAPTURE on Batuta's track in Logic, dragging a region onto Batuta, and whether Logic lets the Cmd keys reach Batuta
(if not, the right-click menu does the same).

Product names (DAWs, sample libraries) belong to their owners. Batuta and Score Design Lab aren't affiliated with them;
the names are used only to say what Batuta works with.
