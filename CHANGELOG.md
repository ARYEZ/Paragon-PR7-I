# Changelog

Each version's notes appear on its GitHub Release page.

## 0.9.0

- **ART STYLE: a second look for the GUITAR page.** SETTINGS has a new ART STYLE section. **TRON** is the glowing
  guitar on its red grid, exactly as before (the default). **COMIC** is the same guitar painted like a poster:
  copper-orange metal binding, frets and hardware, two accent stripes across the body in the family's pink-to-orange
  gradient, all seven strings drawn bold in their colours, a black ink outline, and the grid redrawn in comic ink with
  halftone dots and a hard drop shadow.
- **BACKGROUND: your own picture behind the guitar.** CHOOSE PICTURE... takes any JPG or PNG and puts it behind the
  guitar in either style. It's shown as it is, with its colours untouched, scaled to fill the window and cut at the
  edges that don't fit (a 16:9 picture, such as 3200 x 1800, fits exactly). PR7-I keeps its own copy, so the original
  can be moved or deleted. GRID switches back to the style's own grid; YOUR PICTURE switches to the picture again.
- The choices are saved on this computer, like FINISH, so every PR7-I you open uses them. They aren't part of a
  project or a preset.
- The frets and strings are in the same place in every look, so notes, the hand window and the capo line up whatever
  you choose. Nothing about the sound changed.

## 0.8.3

- **The header shows the PR7-I mark alone**, at the left where the word PARAGON was: PARAGON is off every family app's header (the owner's choice). The plug-in's name (how DAWs find it) and the pedal's badge are unchanged.

## 0.8.2

- **CHECK FOR UPDATES works when GitHub is asked too often.** GitHub answers its update address only 60 times an hour per internet connection, and every Paragon app and plug-in on the computer (and PR7-U, which asks for all of them at once) counts against the same 60, so the check stopped at "GitHub answered 403 (asked too often)". When GitHub's API says no, the newest release is now read from GitHub's web pages instead (its page, its files list, and every newer version's notes from its CHANGELOG.md), which that limit doesn't cover (`Updates.cpp`, the family's copy).

## 0.8.1

- **The headstock wears the PR7-I logo.** The plain PARAGON lettering, mostly cut off at the window's edge, is
  replaced by the PR7-I mark in the plugin's own slanted lettering, with its two speed cuts and a bright orange 7
  (as in the header), moved toward the nut so all of it shows. Under it a tapered neon swoosh sweeps toward the
  tip with PARAGON in small letters beneath, and a thin neon pinstripe runs along the headstock's lower edge.
  Nothing else in the picture moved: the frets, notes and string names are where they were. Nothing about the
  sound changed.

## 0.8.0

- **The guitar at 75%, with half the headstock showing.** The guitar is drawn a little smaller and moved left, so
  the neck ends at the nut with the start of the headstock beyond it: the tuners, the strings fanning out to their
  posts and the first letters of PARAGON. More of the body's curves show too. All 24 frets still fit, notes light up
  on the new frets, and the string names stay just past the nut. Nothing about the sound changed.

## 0.7.9

For recording the lists on a real guitar, with a guitarist instead of a sample library:

- **Each note is cut at its own pick.** The importer used to time the first dozen notes of a file and cut every
  later note at that same distance from the grid. That's right for a render, where every note sits on the grid,
  but a person drifts: a note played more than 30 ms early lost its pick attack. Now every note is found where it
  was actually played, within 0.4 s either side of its place on the grid, and cut from its own pick. When the
  timing varies, the row's message says how much ("played from 40 ms early to 85 ms late"). Renders import exactly
  as before.
- **SAVE PLAYER GUIDES** on the RENDERS page: for each sustain and palm-mute list, a click track to play along to
  and a cue sheet. The click counts in three beats before every note and the note lands on the fourth (150 BPM). The
  count-in clicks are higher when the next note starts a new fret, dynamic or degree of muting, and a low tick marks
  when to stop the string. The cue sheet (a CSV file that opens in a spreadsheet) lists every note with its time,
  fret, dynamic or degree, stroke and repeat number. Both line up with the list's MIDI file from time zero. About 1.5 GB
  for all 14 lists.

## 0.7.8

- **CHECK FOR UPDATES**, as the studio has: on SETTINGS, in the ABOUT card. It asks GitHub whether there's a newer
  Paragon PR7-I and says UP TO DATE, or "x.y.z IS READY" with what's new in every version since yours, and three
  choices: **UPDATE**, **DOWNLOAD ONLY** or **LATER**.
- **UPDATE** downloads the zip (with a progress bar and CANCEL; a broken or cut-off download is deleted) into
  `Documents\Paragon\Paragon PR7-I\Updates`, unpacks it, and says **THE UPDATE INSTALLS WHEN YOU CLOSE** your DAW.
  PR7-I can't replace itself while the DAW has it loaded (Windows locks the file), so a small helper waits for the
  DAW to close, then copies the new `Paragon PR7-I.vst3` over the old one. It restarts nothing. On Windows a command
  window may stay open for it until then: leave it, it closes itself. What it did goes in `update log.txt` in that
  folder. The next time PR7-I opens, it says **UPDATED TO x.y.z** once (or, if the copy didn't happen, where the log is).
- If PR7-I isn't allowed to write to your VST3 folder (`C:\Program Files\Common Files\VST3` without administrator
  rights), it says so and opens the unpacked folder, so you can copy `Paragon PR7-I.vst3` across yourself.
- **A quiet check:** when PR7-I's window opens, at most once a day, it asks GitHub without showing anything. If
  there's a newer version, the key lights up and the SETTINGS tab gets a small orange dot. You can switch it off under
  the key ("CHECK ONCE A DAY WHEN PR7-I OPENS"). Nothing about you is sent: only the plug-in's name, which GitHub
  requires.
- The download and install code is the studio's, copied unchanged, so all the PR7 plug-ins update the same way.

## 0.7.7

- **A guitar folder loads however its zips were unzipped.** Windows' "Extract All" puts each zip into a new folder
  named after it, so a guitar sent in parts landed as `Metal GTX L\Metal GTX L part 1 of 8...\Metal GTX L\Sustain`,
  and choosing `Metal GTX L` loaded nothing: PR7-I only looked for `Sustain`, `Mute`, `Release` and `FretNoise`
  straight inside the chosen folder. Now it looks up to three folders down and joins the pieces, so choosing the folder
  above them works. If the same take is in two places, the one nearest the top wins (an import writes straight into
  the chosen folder, so it replaces an older copy further down). Choosing the `Sustain` folder itself by mistake also
  works.

## 0.7.6

- **A guitar folder can hold up to 8 different sustains a stroke.** Until now PR7-I loaded only 2 sustain takes a
  stroke (all the reference gives, so all its render lists ask for), and left out any more a folder had. A folder
  converted from another sample library can have more: the free library you loaded has 3 a side, so a chord repeated
  or a note re-picked now cycles through 3 (or 6) recordings instead of 2. Your rendered folders play exactly as before
  (they only hold 2), and the render lists haven't changed: nothing to re-render.
- **Two new converted folders, a left and a right guitar.** That library's stereo files are two different
  performances (measured: lined up and subtracted, left and right leave -5 to -14 dB, as two separate takes do; a copy
  would leave under -40 dB). So each side is a guitar of its own: load one in PR7-I and the other in PR7-A for a real
  double track, each with 3 takes a stroke, its own release noises and fret noises.

## 0.7.5

From the second A/B suite comparison (with your re-rendered sustain v2 takes and every noise imported):

- **Short notes ring on a moment, as the reference's do.** A note let go within about 1.2 seconds of its start keeps
  sounding at nearly full level for about 0.15 s after the note-off, then stops; a note held longer damps at once (as
  0.7.3 matched). The reference does exactly this (0.15-0.2 s, then a sharp stop), and PR7-I had faded every note
  straight away, so short notes, chugs, palm mutes and power chords ended about 40 ms early. The next note on the same
  string still cuts a ringing note at once, so fast riffs stay tight.

What the comparison showed already matching: picks now land within about 1 ms of the reference's on sustain (palm
mutes within 3 ms, from 12 ms late), repeated sustained notes use 8 different takes over 24 hits (the reference 10; PR7-I
had 3), long notes end like the reference's, fret noise is there at the reference's level.

## 0.7.4

- **Unpitched noises import, and play the reference's way.** Your guitar instrument plays its unpitched release (a scrape
  as the finger leaves the string) on **every** note let go between 51 and 1173 ms after it started (its Unpitched
  Release page at factory settings). PR7-I had guessed "now and then" (12%) and so refused your render, which rightly
  had a scrape on every hit. The import now takes a scrape on every hit (and still refuses a render where the noises
  sound at their notes' pitch: Pitched Release left on); the engine plays the next scrape in turn on every note let
  go in that window, whether or not a pitched release plays. SCRAPES is now 100% by default.
- **Old projects and presets** saved with RELEASE at 80 ms or SCRAPES at 12% (the old defaults) now open with 40 ms and
  100%. A value you set yourself stays as it was.

## 0.7.3

Fixes from the first A/B suite comparison: your guitar instrument (at factory settings) and PR7-I playing the same
428 notes, measured note by note. Levels, tone and pitch already matched within about 1 dB and a few cents; these
are the differences it found.

- **Picks land on time, every take.** The reference's picks land a steady 5.4 ms after each note-on. PR7-I's landed
  4.6 ms after on sustain but 17 ms on palm mutes and power chords (up to 22 ms in repeated notes), and wandered twice
  as much from hit to hit, because each imported take had a slightly different stretch before its pick. PR7-I now finds
  the pick in every take (the same way the suite measures it) and starts each note so the pick lands exactly 5.4 ms
  after the note-on. Tighter chugs; nothing to re-import.
- **Never the same recording twice in a row on a string.** A palm-muted low A played one take twice running (the
  reference never does). If the next take in turn is the very recording just played, the one after it plays instead.
- **Note endings like the reference.** RELEASE's default is 40 ms (was 80): the reference's notes fall 20 dB within
  about 50 ms of the note-off. Projects and presets keep the RELEASE they were saved with. Release noises now play in
  full for notes held up to half a second, a third at one second, and none from 1.25 s (the reference: none at 1.5 s;
  PR7-I had them up to 2 s).
- **New sustain lists, "v2"**: each note's two down takes in a row, then its two ups, as the palm-mute v2 lists already
  do. The first sustain lists alternated down, up, down, up, and alternating makes your guitar instrument hand back the
  same take, so PR7-I kept only one sustain take a stroke: the suite heard repeated low-A sustains alternate just two
  recordings. Same length as before (about 28 minutes a string). Render the seven "PR7-I Sustain v2" lists and import
  them; renders of the old sustain lists won't import right into the new layout.

## 0.7.2

**The guitar at 85%, lined up with PR7-A.**

- **85% size** (as PR7-A 0.4.2): more of the body shows beside the neck. The nut stays where it was; the frets sit a
  little closer together. PR7-I and PR7-A now use exactly the same camera, so the nut, every fret, the strings and the
  lit notes sit on the same spots in both: switching between them, only the body changes.
- **The pickup switch and volume knob are gone from the picture.** At 85% the switch's pale tip landed alone in the
  bottom left corner and caught the eye; PR7-A never had them either.

## 0.7.1

**The A/B suite, and power chords that follow FORCE STRING.**

- **Power chords now go on the forced string.** With a force-string keyswitch held on the low A, an E5 (the E key with
  power chords on) was played on the open E string instead of at the 7th fret of the low A, because PR7-I let the
  forced string go for any chord. A power chord is one key, so now its root goes on the forced string and the fifth
  and octave are fretted from there, as on the reference. Ordinary chords are unchanged. The A/B suite found this before
  anything was rendered.
- **The A/B suite** (`tools/ab-suite`, for the owner's ears and our numbers): one 6-minute MIDI file to render through
  the reference guitar and through PR7-I, then compared section by section: noise floor, pick timing, levels by velocity,
  tone, pitch, decay, how notes end (release noises included), how many different takes come round in fast runs, how
  tight chugs and rests are, power chords, fret noise.
## 0.7.0

**Two finishes for the rack, OBSIDIAN and AURORA**, your choice, as PR7-G and PR7-B have them. SETTINGS > FINISH has
the two buttons.

- **OBSIDIAN** is the pearl black rack you've had since 0.5.0, and the default. Every page is identical to 0.6.4's
  pearl black, pixel for pixel.
- **AURORA** is a pearl white rack. It's drawn **10% less bright than full white** (pure white becomes 230 out of 255),
  the same softer white the other PR7s settled on, so it doesn't glare against the dark guitar page. The lettering,
  the keys and knobs, their neon rings and the orange screens keep their own colours.
- On both, the keys and knobs are black in neon pink-to-orange rings.
- **What happens to an old setting:** PR7-I had three finishes in its settings file but no button to choose one, and
  the rack was always pearl black. If that file says Pearl White, Pearl Black, or nothing at all, PR7-I opens in
  Obsidian. If it says White + Neon, it opens in Aurora. The choice is saved on this computer, so every PR7-I you open
  uses it.
- **One change from before:** until now the rack stayed pearl black whatever the finish was. It now follows your
  choice. If you prefer it always black, stay on Obsidian (nothing changes) and tell me.
- Also fixed: unless a finish had been saved (and there was no button to save one), the black rack's fine pearl grain
  was the white finish's speckle. It's now always the one for the finish shown. The difference is tiny (a couple of
  brightness steps out of 255 on the grain), but it's why the rack can look very slightly different from 0.6.4.

## 0.6.4

**More of the different palm mutes kept, on the thin strings especially.**

- When it imports a render, PR7-I leaves out takes that are copies of one it already has (the reference repeats its
  recordings). It counted two takes as copies when they were **99% alike**; now it takes **99.9%**. Your v2 imports
  showed why: the low A kept 1531 palm mutes but the high E only 806, and the reference's real copies measure 100% alike
  while its most alike *different* takes measured 98.8%, right under the old line. On the thin strings some real,
  different takes were likely being thrown away as copies. Real copies are still left out.
- **Re-import your palm-mute renders** (the G, B and high E strings at least) to get the takes the old line dropped.
  Re-importing clears that string's old takes first. Sustain and the noises can stay as they are, but re-importing them
  does no harm.

## 0.6.3

**The guitar back to full size, and a HIDE RACK button.**

- **The full-size guitar is back**, as it was in 0.4: the neck across the whole window, the body's horns big beside it. The
  headstock is off the right edge again at this size (the smaller guitar was what made room for it).
- **HIDE RACK** (bottom right of the GUITAR page): slides the rack away so the whole guitar shows; **SHOW RACK** brings it
  back when you want to change a setting. The button sits where the rack never covers it.
- PR7-I **remembers the rack hidden or shown with your project**. Presets don't change it, and projects saved before this
  version open with the rack shown.

## 0.6.2

**New palm-mute lists ("v2") that get about half as many again different palm mutes from your guitar instrument.**

- **What your checks found:** your guitar instrument has 8 different down-stroke palm mutes and 6 up-strokes for every note, on every string. But it only plays all of them when the same stroke repeats. When down and up strokes take turns, it rotates through just 4 of each. The first palm-mute lists alternated down, up, down, up, so they captured only about 4 different palm mutes per stroke (fewer on the thin strings).
- **The v2 lists** play each note's 8 downs in a row, then its 8 ups, the way your palm mute check did. That should capture about 6 different downs and 6 different ups per note instead of 4. PR7-I then plays them in turn, so fast chugs have more variety than before, and more than your guitar instrument itself uses when alternate-picking.
- **Same length:** about 53 minutes per string, the same keyswitches and settings as before (the factory articulation map, DI, effects off, one guitar). They're named "PR7-I Mute v2 - String 7 (low A)" and so on, so they can't be mixed up with the first ones. **Renders of the first palm-mute lists won't import correctly against the new layout.** Render the v2 lists and import those.
- **Re-importing a string now clears its old takes first.** Before, a re-import only wrote the takes it kept, so earlier ones could stay behind and play as if they were new. Importing the v2 palm mutes replaces the old ones cleanly.
- Sustain lists are unchanged (byte for byte), and so are the sound and your presets.

## 0.6.1

**The palm-mute rows say what's really there, and a check for the thin strings' palm mutes.**

- **"494 of 2000 takes" looked like a failed load, but it wasn't.** Each palm-mute list renders 8 takes of every stroke, more than your guitar instrument has, so that none are missed. The importer leaves out the renders that are exact copies of an earlier take (playing a copy as if it were a different take is what made 0.2.1 sound like a machine gun). The rows now say, for example, "494 different takes (the other 1506 notes rendered were copies of these, left out)". Everything you imported was loading and playing all along.
- **The palm mute check** (`PR7-I Palm Mute Check.mid`, about 4.3 minutes): five palm-muted notes from the high E down to the low A, each played 16 times down and 16 times up. Your imports kept about 4 different palm mutes a stroke on the low A but only about 2 on the high E. Rendered once, this check shows whether your guitar instrument really has fewer on the thin strings, or whether the copy test is merging takes that are only nearly the same: it now says how alike the "copies" are (the original's true repeats are identical: 1.0000).
- Nothing about the sound changed.

## 0.6.0

**The noises: release noises, scrapes and fret noise, from your guitar instrument.** This is the biggest thing your renders were missing next to the original: the small sounds a real guitar makes between notes.

- **Releases.** Every time you let go of a sustained note, PR7-I plays the sound of the finger leaving the string, at that note's pitch. It works the way your noise check measured the original:
  - it starts the instant the key is let go;
  - it's a touch louder for harder notes;
  - it's full for notes held up to a second, fades for longer ones, and is gone for notes held 2 seconds or more;
  - palm mutes don't get one;
  - a note cut short by the next note on its string, or by MONO, doesn't get one either.
- **Power chords** get their own release, one per chord, from their own renders. If those aren't imported yet, each string plays its own.
- **Scrapes.** Now and then (about 1 release in 8, like the original) an unpitched scrape is mixed in, the next one in turn, and never on two releases in a row.
- **Fret noise on F#0**, the same key as your guitar instrument, so your MIDI parts work unchanged. Its recordings play in turn, as the original's 13 do, and velocity sets how loud.
- **A third page on the rack, NOISES:**
  - **RELEASE NOISE** and **FRET NOISE** levels (all the way down is off);
  - **SCRAPES**, how often a release gets one;
  - a screen showing what's been imported.

  The noises are on by default at the level they were rendered, the way you compare against the original.
- **Importing them.** The RENDERS page has a new **NOISES** tab with a row per noise list (each string's releases, power chords, unpitched, fret noise). Click MIDI to save a list or drag it into your DAW; IMPORT... the render or drop it on the row. SAVE ALL LISTS now saves the noise lists too.
- **The importer checks each render** so a wrong one can't fill your guitar with the wrong sounds:
  - it lines the render up with the list by itself;
  - it leaves out silent hits and exact copies;
  - it refuses a render where the notes can still be heard (the notes' Volume wasn't turned down);
  - it refuses one with no releases, or with a "scrape" on almost every note (Pitched Release wasn't turned down);
  - it refuses a string's releases dropped on another string's row (their pitches are wrong).
- **What's a guess:** where between 1 and 2 seconds of holding the releases stop. The original gave a release at 1 second and none at 2; PR7-I fades between the two. How it all sounds next to the original is for your ears.

## 0.5.0

**The GUITAR page rebuilt: a family rack unit across the top, a smaller guitar with its whole headstock.** This is the mock-up you approved, now working.

- **The rack.** All of the page's controls now sit on one rack unit across the top of the window, built from the same parts as PR7-G's units: the black pearl chassis with the red glow, the PARAGON PR7-I badge, stamped lettering, orange LED screens, big knobs with their values on small screens, and small keys with neon stripes. It's always the black finish, whatever finish you've chosen elsewhere, because it sits on the dark guitar page.
- **Two pages**, switched by the PAGE keys under the badge (the lit stripe shows which page is open):
  - **PLAYING:** TONE, BITE, ATTACK, TRANSPOSE, VEL > VOL, RELEASE, POLY WINDOW and VARIATION.
  - **FRETTING:** PICKING MODE, FRETTING MODE and PERFORMANCE on screens; FORCE STRING and HAND POSITION as knobs; CAPO, HAND SPAN, HAND RESET and MONO as small screens (drag up or down to change one, click MONO, double-click for the default).
- **On both pages:**
  - the screen, showing the key map, what's latched (SUSTAIN or PALM MUTE, POWER for power chords) with its keyswitch, and the last note: its note, velocity, take, string, fret and dynamic;
  - the KEY MAP keys (SPLIT, FACTORY) and the VARIATION on/off key;
  - OUTPUT: an LED meter, LEVEL and OUTPUT. The status light top right goes out while the plugin is bypassed.
- **NOW PLAYING is gone.** The rack's screen shows the same things. Nothing sits under the neck any more.
- **The guitar is a third smaller and lower**, re-rendered with the camera pulled back so the red grid floor still fills the window. Frets 0 to 24 now span about 920 pixels, and both pickups and both horns show. The note dots on the neck are sized to fit the closer strings.
- **The headstock.** The whole headstock is now in the picture, traced from your photo of the 7-string's headstock: smoothed like the body, with a neon edge and seven tuners. Each tuner has a post with a glowing ring on the face and a button outlined in neon along the top edge. The strings run over the nut to their own posts: the low A to the post nearest the nut, the high E to the one at the tip.
- **PARAGON on the headstock**, where the maker's name sits. It glows in the soft neon of the guitar's edges and is written in the rack badge's own lettering (InterDisplay Black Italic).
- **Nothing about the sound changed.** Your presets, projects and imported renders work as before.

## 0.4.7

**Smoother body edges.** The guitar body's outline flows as one smooth curve now, with no small corners, and the straight runs stay straight.

- **Why it wasn't smooth:** the body's outline was traced from your photo and stored as about 100 short straight lines, so every curve was a chain of tiny corners. The trace also picked up a little raggedness from the photo's wood grain and compression.
- **Now** the outline is resampled every millimetre and gently smoothed along its length when the guitar is built. The horn tips round off the way a real body's edges do. The neck join from 0.4.6 stays clean and parallel.

## 0.4.6

**A clean join where the body meets the neck.** You spotted that the body's glowing edge met the neck at a slant. That's fixed.

- **Why it slanted:** the body is traced from your photo, and along the neck the trace followed the photo's neck. That neck leans very slightly, so beside our perfectly straight neck the body's edge ran at a shallow angle from the 24th fret up to the horn.
- **Now** along the neck the body follows our own neck's edge, tucked just under the fretboard. The horn curves straight down onto the neck at the 19th fret, and the edge runs parallel to the fretboard. Nothing else in the picture changed.

## 0.4.5

**The page's controls stay readable over the guitar.** Every floating control (the knobs, menus and boxes) now sits on a soft dark backing, so a glowing body edge behind one can't cut across its label. The guitar still shows through.

- **Why now:** your second guitar instrument, PR7-A, has a long horn that runs right through the knob row. The backing fixes that there, and PR7-I gets it too so the two pages stay identical. Here it mostly shows behind TONE, where the RG's horn passes.
- **For PR7-A:** the 3D guitar can now be headless, and the body tracer handles photos with a drop shadow. Neither changes PR7-I's guitar.

## 0.4.4

**The GUITAR page is black again, not grey.** You were right that it looked greyer than PR7-D, so I measured both.

- **What was wrong:** the floor and the body in the guitar picture sat at a brightness of about 27 out of 255. The same parts of PR7-D's drum kit picture sit at about 5. The glowing parts matched; only the blacks had come out dark grey.
- **Why:** the lights in the guitar's 3D scene were about five times brighter than they needed to be, and the light that gives the body its gloss was also lighting the floor.
- **Now** the lights are at a fifth of what they were, and the gloss light only touches the guitar. The floor is black (about 1, the kit's is 3), and the body keeps a faint gloss (about 24, a kit drum shell is about 30). The neon edges, frets, strings and grid are unchanged.

## 0.4.3

**Notes land on time.** Your A/B render showed PR7-I's picks landing about 15 ms after your guitar instrument's. This fixes it.

- **What your two renders showed:** I lined up the same chug riff from both plugins. The pitches, levels, decay and tone match closely, within about 1 dB in every frequency band. But PR7-I's picks came 15 ms later by one measure and 22 ms later by another.
- **Why:** when PR7-I imports a take, it keeps 30 ms of sound from before the pick, and it used to play every take from the very start of that. So each pick landed 30 ms after its note-on, where your guitar instrument's land about 15 ms after.
- **Now** each note starts 15 ms into that lead-in, with a 1 ms fade so there's no click, and the pick lands 15 ms after the note-on. On 16ths at 120 BPM, 15 ms is an eighth of the gap between notes, so tight riffs should sit noticeably closer to the drums.
- **What can't be checked here:** whether it feels tighter to you. Tested to the sample with made-up takes.

## 0.4.2

**Repeated palm mutes no longer machine-gun.** On a chug, the same palm-mute take kept coming back several times in a row. That was a bug, and this fixes it.

- **What was wrong:** your palm-mute import kept only the different takes. That's about 3 or 4 per stroke on most notes; the rest were exact copies and left out. But PR7-I still counted through all 8 take slots, and an empty slot fell back to the first take. So eight chugs on one note played take 1, 2, 3, then take 1 five times running.
- **Now** PR7-I steps through only the takes a note actually has, in turn: 1, 2, 3, 1, 2, 3. That's the same in-turn order you liked in 0.2.0, just without the empty slots. Sustain sounds exactly as before, because both of its takes are always there.
- **NOW PLAYING** counts the takes that are there ("take 2 of 3"), not the 8 slots.
- **What can't be checked here:** how much closer this gets your chugs to your guitar instrument. Tested with made-up takes only.

## 0.4.1

**A fix for the tabs.** Clicking a tab could leave the page you came from lit as well, as in your screenshot where GUITAR and RENDERS were both lit on the RENDERS page.

- **Why:** when you click a tab, the old tab is switched off, and the plugin counted that as a click on the old tab too. So it briefly went back to the old page, and that tab stayed lit next to the new one. It's been there since the first tabs.
- **Now** only the tab you clicked lights up, and a test checks every switch between the four tabs.

## 0.4.0

**The new GUITAR page.** The guitar fills the window in the same Tron look as PR7-D's drums, laid out the way your guitar instrument's main page works, mirrored: headstock on the right, heaviest string on top. Every note lights up on its string and fret as you play.

- **The guitar:** our own 3D model, rendered the same way as PR7-D's drum kit. The body is traced from your RG photo (no name or logo on it), gloss black with a neon edge that runs pink on top to orange underneath. The fretboard has glowing frets and inlays, and the strings glow in their colours. Only the horns and the top of the body show, as on your guitar instrument's page.
- **On the neck:** sustained notes are solid dots and palm mutes are rings, and each string lights up from the note to the bridge. The hand's reach is a lit window with a bracket underneath (HAND 1–4 · AUTO). A forced string glows along its length. **Drag the capo** along the neck from the nut, and double-click it to take it off.
- **New controls** (each is our own version of what your guitar instrument has):
  - **CAPO:** nothing plays below it, and its fret rings like an open string.
  - **HAND SPAN:** how many frets the hand reaches. Auto keeps 4, or 5 in polyphonic mode.
  - **HAND RESET:** how long the hand waits, with nothing held, before going back down the neck. It was a fixed second before.
  - **MONO:** one note at a time.
  - **ECONOMY picking:** alternate picking, except that crossing to the next string in the direction the pick is already moving keeps the same stroke.
  - **PERFORMANCE:** Rhythm, Lead (mono) or Chords (polyphonic) sets the fretting controls in one go. The menu shows Custom once you change them.
  - **POLY WINDOW:** notes played that close together are fretted as one chord. It delays the guitar by the same amount, and your DAW makes up for that, so notes still land on time.
  - **BITE:** brighter, with less low-mid.
  - **ATTACK:** the first few milliseconds of each note louder, more so the harder you play. It boosts the take's own pick sound; it isn't a separate pick noise.
- **NOW PLAYING:** shows what the last note did: sustain, palm mute or power chord, how muted it was, down or up stroke, which take, the note, its velocity, string and fret.
- **DOUBLE TRACKING** has its place on the page but comes in a later release.
- **The render lists and imports** moved to their own **RENDERS** tab.
- **Presets** saved before 0.4.0 load with the new controls at their defaults, so they sound the same.
- **What can't be checked here:** how ATTACK and BITE sound on your real renders, and how the page feels in use. Everything was tested with made-up tones, plus a check that every coloured pixel of the page stays in the family's colours.

## 0.3.0

**Palm mute.** Import your palm-mute renders and play them the way your own map works: C-1 at velocities 1-59 plays palm mute, 60-119 plays sustain.

- **Importing palm mutes.** RENDERS on the GUITAR page now has **SUSTAIN** and **PALM MUTE**. Choose PALM MUTE, then drop each string's palm-mute WAV on its row. Each string's list has 2,000 notes: every fret, Jupiter's five degrees of muting, and eight takes each of a down and an up stroke. Copies of the same take are left out (Jupiter has 6 different up strokes), and the row says how many.
- **Velocity sets how muted the note is**, as in your guitar instrument. Velocity picks one of the five degrees, from very muted to half muted.
- **KEY MAP** (under THE GUITAR):
  - **Split** (the default, your own map): C-1 plays palm mute at 1-59 and sustain at 60-119. Each zone is spread over its whole range, the way your SCALING setting does, so 1-59 reaches all five degrees of muting and 60-119 all three sustain dynamics. Velocities 120-127 play the hardest sustain, because rake and pinch harmonics aren't rendered yet. C#-1 does the same as power chords.
  - **Factory:** C-1 sustain, C#-1 palm mute, D#-1 and E-1 power chords.
- **Power chords** (C#-1 in your map) play the root, the fifth and the octave as three strings fretted together, so D5 is a barre. This is our stand-in until power chords are rendered.
- **Palm mutes in turn.** Each stroke's palm-mute takes play in turn, just as sustain's do: down 1, up 1, through to down 8, up 8.
- **The fretboard** shows palm-muted notes as rings and sustained notes as solid dots.
- **Until a string's palm mutes are imported,** its palm-muted notes play the softest sustain takes instead.
- **SETTINGS** lists the keyswitches for both maps. SAVE ALL LISTS saves the palm-mute lists too.
- **What can't be checked here:** how your real palm mutes sound in PR7-I. Everything was tested with made-up tones; the first listen is yours. The Tron-look GUITAR page comes next, after you approve a mock-up.

## 0.2.2

**0.2.0's sound back: the takes in turn again.** You heard 0.2.1 as all machine gun and 0.2.0 as far better. You were right, and this explains why and puts it back.

- **Why 0.2.1 machine-gunned.** Your guitar instrument has two takes of each stroke. 0.2.0 plays them in turn: down 1, up 1, down 2, up 2. That's the widest spacing two takes allow, so the same recording comes back no sooner than every fourth note. 0.2.1 picked them at random instead, and a coin toss between two often gives the same take every other note. Its rule against repeats compared each note with the last note on the string, which with alternate picking is always the other stroke, so it never did anything.
- **The takes in turn again**, exactly as 0.2.0 played them. A test now holds that order, so it can't change unnoticed.
- **A released note rings out under the next one again**, as in 0.2.0. 0.2.1 cut it short when the string was picked again.
- **VARIATION is off (0%) by default**, which gives you exactly 0.2.0's sound. Projects and presets saved with 0.2.1 load with it off too, because 0.2.1's 50% was never something you chose.
- **VARIATION is now an experiment to judge by ear.** Turned up, it now and then swaps the in-turn take for a neighbouring dynamic's take (turned to the note's level) or a neighbouring fret's take (a semitone away, played at the note's pitch). It never repeats the take that stroke played last on that string. It also makes each note a touch different in timing, level and tuning. If it doesn't help, leave it at 0.
- Still in from 0.2.1: imports leave out takes that are copies of other takes.

## 0.2.1

**Ready for your renders: more variety from the two takes per stroke, and imports that leave out copies.** Your guitar instrument turned out to have two different sustain takes per stroke (the round-robin check you rendered), so PR7-I now makes the most of them.

- **No pattern on repeated notes.** Each stroke picks one of its takes at random, never the one that just played on that string. In 0.2.0 they went round in a fixed order.
- **Borrowing.** A note can also use its neighbouring dynamic's takes, turned to its own level, and the neighbouring frets' takes, shifted a semitone to its pitch. This is the same idea as your instrument's own "anti-repetition". A chugged note now draws on up to ten recordings per stroke instead of two, with its own takes still the most likely.
- **VARIATION** (new, on SOUND, 50% by default): each note comes out a touch different, as no two picks are. Up to 3 ms later into its take, up to half a dB louder or quieter, a few cents sharp or flat. Fully down gives you the takes exactly as recorded, with no borrowing.
- **Re-picking a string stops it completely.** In 0.2.0, a note released and picked again straight away could overlap its own fade-out, which a single string can't do.
- **Imports leave out copies.** When two takes of the same note, dynamic and stroke are the same recording (an instrument with fewer takes than the list asks for), the copy isn't saved, and the row says how many were left out.
- **What can't be checked here:** how the borrowed takes blend in by ear. If anything sounds off, turn VARIATION down.

## 0.2.0

**PR7-I plays a guitar now: your renders from your guitar instrument, on the strings and frets a player would use.** The drums are gone. This is the first half of the playing engine (sustain); palm mute and the Tron-look guitar page come in 0.3.0.

- **Render lists.** On the new GUITAR page, each of the seven strings has a MIDI file to render through your guitar instrument. Click MIDI to save it, drag it straight onto a track, or use SAVE ALL LISTS. Each file holds every fret from open to the 24th, at three dynamics, with two takes each of a down and an up stroke: 300 notes and about 28 minutes per string. The files set your instrument's own keyswitches themselves (force string, sustain, picking direction, legato off), so you just load one and bounce it.
- **Importing a render.** Drop the bounced WAV on its string's row (or click IMPORT...). PR7-I finds where your DAW actually started the notes, cuts every take at its pick, checks each one's pitch, and saves them in the guitar's folder.
  - It refuses a file that's clearly wrong: another string's render, one that stopped early, or silence. In those cases nothing is saved, and the row says what's wrong.
  - The guitar's folder can be anywhere (CHOOSE FOLDER...). The takes stay on your computer; none ship with the plugin.
- **The playing engine.**
  - Each note goes on the string and fret a player would choose. A virtual hand stays where you're playing, open strings are used low on the neck, and a string already ringing is avoided. A chord's lowest note moves the hand first, so drop A's D5 is a one-finger barre at the 5th fret.
  - One note per string: a new note on a ringing string stops it, as re-picking does. Releasing a note damps its string over RELEASE, and other strings ring on.
  - Picking alternates down and up, and each stroke cycles its two takes, so the same take never plays twice in a row.
  - Velocity picks the dynamic, and VEL > VOL sets how much it changes the level within that dynamic.
- **Controls:** FRETTING MODE (Natural or Polyphonic), PICKING MODE (Alternate, Down, Up), FORCE STRING, HAND POSITION (Auto or a fret), TRANSPOSE, VEL > VOL, RELEASE, TONE, and the preset's LEVEL.
- **Your instrument's default keyswitches work the same way here:** force string C-2 to F#-2 (G-2: off), hand position A#-2 (by velocity, B-2: Auto), sustain C-1, picking C7 / C#7 / D7. SETTINGS lists them in your note-name style.
- **The fretboard** along the bottom of the window lights each note on its string and fret, shades the hand's reach, and highlights a forced string. Each string has its colour from PR7-D's Tron kit: pink on the low A, through red, to orange on the high E. It's a plain first version; 0.3.0 gives it the full Tron look.
- **Gaps are filled.** Until every string is imported, missing notes are played by the nearest takes, shifted to the right pitch, so you can try it after rendering a single string.
- **Removed:** the drum kit and the DRUMS page, the mixer, and the whole effects rack. PR7-G after PR7-I does the amp and effects, as you do now.
- **New presets:** Init, Tight Rhythm, Chords, Lead Up The Neck, Down Picked. These are ways of playing; the sound itself comes from your renders.
- **What can't be checked here:** how it sounds with your real renders. Everything was tested with made-up tones at the right pitches, so the first listen is yours.

## 0.1.0

**PR7-I's first version: its own plugin, made from PR7-D's code.** This is the starting point for the guitar
instrument, not a guitar yet: until the guitar engine arrives (the next stage), it still plays PR7-D's drum kit.

- **Its own plugin.** It's called Paragon PR7-I, with its own plugin ID, so it installs beside PR7-D and every other
  sibling without replacing any of them. It keeps its presets in its own folder ("Paragon PR7-I") and its own
  settings, so nothing mixes with PR7-D's.
- **Its own logo.** The header reads PR7-I. The I is built from the P's own parts, a thick stem with a bar at the top
  and bottom, so it doesn't read as a 1 next to the slanted 7.
- **The groove player is gone.** The GROOVES tab, with tap-to-find and riff match, belonged to the drums. Five tabs
  are left: DRUMS, MIXER, FX, PRESETS and SETTINGS.
- **The song track is gone**, along with the song creator, the grid editor, edit play style and bounce. The strip
  along the bottom of the window is empty for now. It's kept for the guitar's note view, which will show the string
  and fret each note plays on. The on-screen keyboard stays off, as you asked in PR7-D.
- **Still there until the guitar engine replaces them:** the DRUMS page (kit, kit view, drum sequencer, drum
  machine), the MIXER and the effects. They're the only sound source for now, and they hold the parts the guitar will
  reuse: the sample engine (velocity layers, round-robins, streaming from disk), MIDI handling and velocity curves,
  and IMPORT A RENDER.
- **Use PR7-G for the amp.** PR7-I will put out a clean DI guitar; put PR7-G after it for amps, cabinets and pedals.
