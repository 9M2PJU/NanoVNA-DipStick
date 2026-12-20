# Dude Tested firmware changelog

## DT-2.01 (4" NanoVNA-H4)
DT-2.0 with a simpler Choke Check. Nothing else is changed, and an update keeps
your calibrations, the THRU step in them, saved results and settings.
- **Choke Check has no JIG key.** It was a second kind of zero to understand
  beside the THRU step. On the 6m and 2m rows MEASURE now reads the leads
  itself, in two steps the screen walks you through: clip the two leads
  together and press MEASURE, part them and press MEASURE, then put the choke
  between them and press MEASURE. On 160m to 10m nothing changes. The
  measurement is the one tanganyika's JIG made (#76).
- **A lead reading that cannot be right is refused**, with the reason: leads
  that did not read as joined, or that still read as joined when they should be
  apart. Before, a choke left between the leads could be taken as "joined",
  and a choke could then show as gain (+21 dB was seen on 6m).
- **A row the leads upset shows "leads?"** in place of a dB number, with no
  squares, so it cannot pass for a rating.
- **The lead readings are forgotten when Choke Check is opened again**, since
  the leads may not be the same ones.
- **Each theme has its own colors for the rating.** Green, yellow and red on DT
  and Phosphor (Phosphor showed "good" as white and a warning as green);
  darker on Day; blue, yellow and vermilion on CB Safe, which no longer sets
  green against red; reds by brightness on Night, where the rating squares are
  now red too.
- Accepted on one unit: the lead steps ran on one H4 beside an F V2 Rev.D on
  the same choke and leads, and the two agreed within a few dB. The released
  file differs from the one that ran only in the theme colors, which were
  checked in the simulator.

## DT-2.0 (4" NanoVNA-H4)
- **The firmware is in two parts, to make room.** DT-1.17 had 20 bytes to
  spare below the place where the stock firmware keeps its factory
  calibration. The file now goes around it: part A as before, the factory
  calibration left alone, and part B above it with four of DipStick's fonts.
  That frees about 22 KB for fixes and features. The layout is
  KJ5HST's, from issue #147, first tried on his H4.
- **The H4 file is a `.dfu` or a `.hex`, not a `.bin`.** A `.bin` of both parts
  would carry zeros across the factory calibration and erase it. With
  dfu-util: `dfu-util -a 0 -D NanoVNA-H4_DipStick-DT-2.0.dfu`, then switch off and on.
- **DipStick checks that both parts belong together.** If the second part is
  missing, cut short or from another build, the H4 says so on its screen and
  goes to update mode. Nothing is drawn from it.
- The calibration slots, saved results and settings are where they were, so an
  update from DT-1.x keeps them.
- Known: a first install over the stock firmware loses what was saved in stock
  slots 1 and 2. The factory calibration in slot 0 is kept and imported, and
  the backup from the install steps holds all of them.
- **New: Custom range.** BANDS has a fifth row, Custom range: type a start
  and an end frequency and it works like a band of your own, for anything the
  lists do not have (8m, 4m, Freenet, PMR446, a filter's passband). Antenna
  Check, the charts and Tune Mode run on it, and the sweep is exactly what you
  typed. It uses a calibration that covers the range, or its own from This band
  only. One range is kept, also when the unit is off, and results saved on it
  show as Custom. From issue #119; it also answers #226, #243 and #251.
- **New: Everything, a fourth range in Calibrate.** One calibration over 1.5 to
  1000 MHz. DipStick uses it only where no other calibration reaches: between
  HF and VHF/UHF, between VHF/UHF and LoRa, and for a custom range anywhere
  in it, which then opens without calibrating first. It is rough, with its
  points 5 MHz apart, so HF all bands, VHF/UHF, LoRa/33cm and This band only
  stay the accurate ones and are still chosen wherever they cover the range.
  Its place in memory stays a band's until you calibrate it. The Custom range
  screen now names the calibration a range will use, or says NO CAL.
- **New: type any frequency in Antenna Check.** TARGET used to refuse a
  frequency outside the band on screen ("Outside this band's sweep"). Now
  Antenna Check goes there: to the band the frequency belongs to, or, when no
  band has it, to a custom range 5% either side of it. With Everything
  calibrated that is any frequency from 1.5 to 1000 MHz with nothing to
  calibrate first.
- **Calibrate shows what is done.** A range calibrated on this unit is listed
  in green, and so is This band only when the band has a calibration of its
  own. The note under the list says it for the highlighted row.
- **New: PORT 2 screens, under Advanced.** They measure what gets from PORT 1 to
  PORT 2.
  - **Loss / Gain**: the curve in dB with a marker, the loss or gain at the
    marker and the least loss in the sweep. BAND shows the band as Antenna
    Check sweeps it, WIDE a third of its frequency to three times it.
  - **Filter Check**: connect a filter between the ports and press MEASURE. It
    says whether it is a band-pass, low-pass, high-pass or notch, how much
    your band loses in it, where it passes (down 3 dB at the edges), and what
    it does at half, twice and three times your frequency. Two sweeps: a wide
    one for the shape, a close one for the edges.
  - **Choke Check**: a common-mode choke between the two center pins, and how
    many dB it blocks on each HF band, 160m to 10m, with a rating and the
    impedance that goes with it (30 dB is about 3 k ohm).

  Readings under about -60 dB are shown as "under -60 dB": the H4 cannot
  tell less than that from nothing.
- **New: the THRU step of the calibration.** After OPEN, SHORT and LOAD the
  calibration is saved, and a fourth step offers to measure a cable joining
  PORT 1 to PORT 2. It is optional: SKIP leaves the calibration as it is. A
  PORT 2 screen that finds its calibration without it asks for it and adds it
  with one reading, to a starter calibration as well. If PORT 2 hears nothing
  (no cable), it says so and keeps the calibration as it was.
- **Calibration steps: a tap on the highlighted step measures.** The row has
  a "now" arrow and looks like a button, and tapping it did nothing, so a
  calibration could be tapped through without ever being measured.
- **Calibrate: CLEAR removes one calibration.** On a row that is calibrated
  on this unit, CLEAR (twice) removes it. A band that used it then uses the
  next calibration that covers it, and a range left with nothing gets its
  starter back.
- **A band's own calibration reads BAND ONLY** in the band lists. It used to
  read "SLOT 5".
- **Fixed: a typed 0 on the number pad was called "too high".**
- **Fixed: a band list could name another calibration than the one the band
  was measured with.** A band is swept half a band wider than its edges, and
  the list looked at the edges only.
- **Fixed: with nothing connected, Antenna Check flickered between "No load"
  and HIGH** on a calibration that was not perfect (issue #170). It says No
  load when most of the sweep reflects everything. KJ5HST's fix.
- **Fixed: with every band slot in use, This band only made band
  calibrations take turns in one slot.** It now uses a preset slot whose
  imported calibration no band needs, and starter calibrations go to a free
  slot. KJ5HST's fix.
- **Fixed: BACK on the main menu before any band was chosen** opened an
  Antenna Check with no band. It opens the band list. KJ5HST's fix.
- **Fixed: "press again" in Settings** stayed armed after leaving the screen
  (issue #228), and **Cable Check named a band for a loss** it had not
  measured yet. tanganyika's fixes.
- **8 KB of working memory freed:** the display list moved to memory the H4
  was not using. tanganyika's change.
- The Windows kit's closing text now says plainly that an update needs
  nothing more: the three things it lists are for a first install.
- **Fixed: an exFAT card stopped the unit** (issue #262). With a card
  formatted exFAT, the usual format of cards of 64 GB and larger, Back up to
  SD created the DIPSTICK folder and then froze, and Restore from SD froze as
  well. It came in with DT-1.17 and affected every H4. FAT32 cards were not
  affected. Reported by cbyrdmo. KJ5HST showed that a FAT32 card works on the
  same hardware.
- **No calibration, no verdict.** A band that nothing is calibrated for
  still opened with a verdict: 23cm read "1.42 GOOD" in green on a dummy load
  with no calibration at all. Antenna Check and Tune Mode now show that
  number in gray and say NO CAL where GOOD, OK or HIGH would be. Reported by
  TrashHauler.
- **A whole range replaces the older band calibrations inside it.** A band
  with a calibration of its own kept using it after its whole range was
  calibrated again, and then read differently from its neighbors for no
  reason anyone could see. HF all bands, VHF / UHF and LoRa / 33cm now
  replace the calibrations made on this unit inside them. START names them
  first, for example "Replaces your 20m calibration too. START again.", and
  nothing is removed until the new calibration is saved. Everything replaces
  nothing. To keep a band's own calibration, do This band only again
  afterwards.
- **The THRU step shows the cable**, with an arrow at each port, as steps 1
  to 3 point at PORT 1. Opened from a PORT 2 screen, its second key reads
  BACK: there it said SKIP, with nothing to skip.
- **About shows when the file was built**, for example 2026-12-16 11:40
  (UTC). A test build and a release both show DT-2.0, and this tells them
  apart.
- **The second-part warning can be read.** When the second part of the
  firmware is missing, the message now stays for 10 seconds before the unit
  goes to update mode and the screen goes dark. It used to vanish before it
  had finished drawing. KJ5HST's fix.
- **Fixed: "Measuring..." forever after a PC program** (issue #259, second
  part). NanoVNA-Saver leaves the unit's sweep paused, and DipStick has no
  RESUME key. A key or a touch on the unit now starts sweeping again.
  KJ5HST's fix. The 2.8-inch H gets it with its next test build.
- **Loss / Gain says so when a loss is past what the H4 can tell.** With
  nothing between the ports it read 73 dB on 70cm, as if that were a
  measurement. Past 60 dB the marker now reads "LOSS, AT LEAST 60 dB" and
  the line under it "over 60 dB", as Filter Check already did. Reported by
  KJ5HST.
- **More room.** The key font moved to the second part, and About's
  "Community built" line uses the regular small font, which made the bold one
  unnecessary (found by ukbodypilot). About 8 KB are free in the first part
  again.
- Windows kit: another USB device with an update mode of its own, an audio
  interface for example, no longer stops the install. Reported by alekm.
- **Rolling the wheel up raises the value too** (issue #315, ukbodypilot).
  Rolling up moved up a list but moved a value down. Now up is up everywhere:
  Tune Mode's frequency, Antenna Check's TARGET, the charts, Coax Test and
  Cable Check's custom VF. Settings > Jog direction still reverses everything.
- **Fixed: tapping the frequency in Tune Mode could type a digit** (issue
  #292, found by ukeharley on an F V2). The tap that opened the number pad was
  also read as a key on it.
- **Fixed: Tune Mode on a frequency that no calibration covers** (issue #147,
  reported by TrashHauler; the fix is from romeo-echo-mike's #165). Tune Mode
  kept correcting with the calibration of another range, so an uncalibrated
  custom range could read "No load" with anything connected. It now measures
  uncalibrated there, under NOT CALIBRATED HERE, and loads the right
  calibration again on the next frequency that has one.
- **Fixed: ON TARGET at a very high SWR** (issue #324, found and fixed on Lite
  by Slushy90, #326). The trim advice came from the lowest point of the sweep
  whatever its SWR. With a best SWR of 10 or more, Antenna Check now says NO
  DIP, with "Best SWR is 10 or more: no match here."
- **Choke Check: green, yellow and red.** The dB figure of each band is green
  for a good choke (30 dB or more), yellow for okay (20 to 29 dB) and red for
  not effective (under 20 dB). Each band is rated by the dB as shown.
- The THRU step's note names the key that is on the screen (#306 by KJ5HST).
- Windows kit: libusb's license file is in the kit, and the README links the
  source of dfu-util and libusb in the versions included.
- **New: the Smith and R + jX charts mark resonance** (tanganyika, #76). A
  ring where the reactance crosses zero, on the Smith chart's real axis and on
  the R + jX chart's zero line, and under the chart the one nearest the
  marker, for example "RESONANT 14.050 MHz  R 60 ohm  SWR 1.20". Up to four
  are marked. Checked on a unit against the raw data by KJ5HST.
- **New: Choke Check on 6m and 2m, with JIG** (tanganyika, #76). Two rows
  after 10m, measured on the VHF/UHF calibration with its own THRU step. JIG
  measures your test leads, joined and then apart, and takes them out of the
  result, which matters on 2m. A row the leads upset is shown in orange. Not
  yet confirmed with a known 2m choke on a unit: treat the 6m and 2m figures
  as a guide until it is.
- **Fixed: Choke Check rows in orange that had nothing wrong** (#330, KJ5HST).
  With nothing joining the ports, rows turned orange at random, and an orange
  row stayed orange for the next choke. A warning now belongs to the reading
  that caused it, and a reading under -60 dB is not judged.
- **Fixed: Filter Check showed the last band's result under the new band's
  name** (#331, KJ5HST). Opened on another band, it asks for the filter again.
- **Fixed: "No load" on every band straight after an update** (#329, KJ5HST).
  When update mode was entered from the unit itself (Settings, Firmware
  update, or `reset dfu`), the first start afterwards could measure with the
  two receive paths swapped and read "No load" everywhere until the unit was
  switched off and on. This was in DT-1.17 too.
- **Fixed: Firmware update sometimes hung** on its text, and the computer
  never saw the unit (#332, KJ5HST, about one time in ten on his H4). Update
  mode now starts from a reset, as on the 2.8" H. Holding the jog in at
  power-on works as before.
- **Fixed: "press again" followed a tap to another row** (#228, reported by
  TrashHauler). Rolling the wheel to another row already cleared it; a tap
  did not.
- **Windows kit: it shows that it is working and cannot wait for ever.** Each
  step shows a row of dots and has a time limit. A transfer that stops partway
  (#286, #293) is ended, and the window says so, says the H4 is not harmed and
  how to try again. A dfu-util left over from an earlier try is stopped first
  (#305). The kit no longer uses PowerShell: it checks the install by reading
  each part back and comparing it with the `check-*.dat` files in the kit.

## DT-1.17 (4" NanoVNA-H4)
Fixes only, no new features. Most of them came from KJ5HST's review of the H4
build (issues #120 to #130).
- **Fixed: installing over the stock firmware erased the factory calibration**
  (issue #127). The DT-1.16 file was slightly too big and ran into the place
  where the stock firmware keeps its first saved calibration. The file now
  ends before it, and the build stops if it ever grows past that point. If
  DT-1.16 cost you the factory calibration and you kept the backup from the
  install steps: flash the backup, then DT-1.17, and it is imported.
- **Fixed: importing from stock could lose calibrations.** Stock slots were
  erased before they had been read (issue #120), and the stock firmware's
  delay, offset and TDR settings came across with them (issue #121).
- **"This band only" no longer overwrites another band's calibration without
  asking** (issue #129). It picks a free slot first. When it has to replace
  one, the row reads "press again" and the note names the band, for example
  "Replaces what 70cm uses. START again." Calibrations brought in from stock
  are replaced before ones made on the unit, narrowest first. The band list
  shows each band's own slot.
- **Fixed: a new band could show the previous band's sweep** in Antenna Check
  and Tune Mode (issue #123), and BACK from the main menu could show Antenna
  Check with another range's sweep (issue #124).
- **Calibrate refuses a calibration whose OPEN and SHORT read alike**, with no
  IGNORE (issue #122). BACK out of a calibration loads the saved one again.
- **Starter calibrations say STARTER on every screen** and earn no rating
  (issue #126).
- Fixed: long numbers overran their space on the impedance, band-edge, Saved
  Results and COMPARE screens (issue #125).
- Fixed: on Saved Results the armed DELETE key now reads CONFIRM (issue #128).
- Fixed: after changing the Generator chip setting, the receiver gain and the
  generator are set up again at once (pull request #148).
- The H4 waits for its measuring converter to be ready at start-up.
- Known: with nothing connected, Antenna Check can flick between "No load" and
  HIGH on a few bands, MURS among them (issue #170). It was in DT-1.16 too. A
  fix is written and waits for room in the next version.
- Known: "This band only" has four slots. Once all four hold calibrations
  made on the unit, a fifth replaces one of them, and two bands can take turns
  in the same slot. It asks first. A fix waits for room in the next version.
- Known: on the very first start, before any band has been chosen, BACK on the
  main menu does nothing. Choose a band once and it works.
- Known: calibrations saved by stock firmware older than about v1.2.20 are
  kept in a different place and are not imported. Calibrate after installing.
- Run on real units. Across the test builds every line of the release
  checklist passed on at least two different H4s (hardware 4.2, 4.3_MS and
  4.4_ZK; the reports are in issue #176). Test 4, which is this file byte for
  byte, was run on three of them: the general checks, the new "This band only"
  questions and BACK from the menu on hardware 4.2 (alekm); the whole list but
  USB and updating on a 4.4_ZK from stock, where the two "Known" items above
  about "No load" and "This band only" were found (TrashHauler); and the
  import, "This band only" and factory calibration checks on a second 4.4_ZK
  (KJ5HST).

## DT-1.16 (4" NanoVNA-H4)
- **MENU and BACK are always the last key, at the bottom right** (issue #100,
  asked for by mikepesh). The key that leaves a screen sat in five different
  places, under two names. It now reads MENU when it goes to the main menu and
  BACK when it goes one step back, and the main action is the key just left
  of it. Lists are UP, DOWN, the action, then BACK or MENU. Antenna Check is
  down, BAND, up, SAVE, MENU. Tune Mode is STEP, -, +, FREQ, MENU. A chart is
  down, up, CHART, MENU. Cable Check is COAX, FT or M, TABLE, MEASURE, MENU.
  Holding the push still goes back, as before. DipStick Lite 0.15 has the way
  out at the bottom left; it moves to the right in the next Lite.
- **Main menu: Advanced is number 8 and Settings is number 9**, so Settings
  is last.
- **New: type an exact TARGET in Antenna Check** (issue #68, asked for by
  doodlecomms). Tap the TARGET row for the number pad, type the frequency and
  press kHz or MHz. It can be anywhere in the sweep on screen. RESET puts the
  target back to the MODE's frequency, which is what a tap on TARGET used to
  do. The jog still nudges it. The target's value is drawn in a box, so it
  reads as something to tap.
- The rating is drawn as five squares, as on DipStick Lite, in place of the
  stars. What earns each step is unchanged. A star rating is a common way to
  show a score, but RigExpert's analyzers use one too, and out of respect for
  them and their quality products DipStick now has its own look. No
  disrespect to RigExpert was ever meant.
- Touch calibration: the Settings screen now says to use the stylus or a
  fingernail, not a fingertip. A fingertip gives a rough calibration, and
  taps then land a little off. The FAQ has the same advice.
- **Fixed: a touch that never lifts could freeze DipStick.** After a tap,
  DipStick waits for the finger to lift before it reads the next one. A panel
  that kept reporting a touch held it there, and the jog did nothing either.
  The wait now gives up after 2 seconds, and a touch that is still down does
  not repeat the tap. From Specter242's pull request #37.
- **Fixed: `touchcal`, `touchtest` and `msg` over USB drew on the wrong
  screen shape.** Those screens are laid out for landscape and DipStick draws
  in portrait. Only the menu rows turned the screen first, so a PC program
  that sent the command got a landscape screen on the portrait one. They now
  turn the screen themselves and turn it back. The `msg` box is centered on
  the portrait screen; before, part of it was off the screen. By
  raveofthewaves (pull request #60).
- 176 bytes of memory freed in the calibration repair (from Specter242's
  pull request #37).
- Known: with a VNA Air bridge, a sweep can fail with an error on the bridge's
  web page ("Cannot read properties of undefined"), and the bridge may then
  reconnect. Seen on one H4 and one 2.8" H. On that setup the page reported
  the bridge's own firmware as out of date and asked for it to be updated.
  Whether a bridge update clears it is not confirmed yet (issue #56).
- Known: on Saved Results, some of the data in a row can overlap. It needs
  better formatting, and that is planned for a later build.
- Run on a real H4 (hardware 4.3_MS) as test builds before release: flashing,
  calibration, Antenna Check, the typed target and the Tune Mode number pad,
  the menus, Multi-band Scan, Saved Results, Cable Check, Coax Test and Touch
  calibration.

## DipStick Lite 0.16 (2.8" NanoVNA-H)
- **MENU and BACK are the last key, at the bottom right**, as on the H4 since
  DT-1.16 (issue #100, asked for by mikepesh). The main action is the key just
  left of it.
- **New: ADS-B 978 and ADS-B 1090** in the band list, with an ADS-B
  calibration range (940 to 1120 MHz) as the fourth row under Calibrate. From
  chevybowtie's pull request #104, asked for again by TrashHauler (issue #111).
- **Cable Check reads short cables better** (issue #113, reported by
  Jetfixxxer). It measured on the HF sweep only, where a cable of a few feet
  barely turns the phase. For a short cable it now measures again on the
  VHF/UHF sweep, when that range is calibrated, and keeps that reading.
- **Fixed: the unit could hang at power-on or after a reset**, most often seen
  as `capture` hanging soon after start (issue #80, reported by
  raveofthewaves). The start-up of the ADC now waits properly. By pid1 (pull
  request #107).
- Cable Check's coax choice is saved when you measure or leave the screen, not
  on every jog step, which saves wear on the flash. By Specter242 (pull
  request #109).
- Text drawn at the right edge of the screen is clipped safely. By superLost2
  (pull request #87).
- Smaller and faster number printing: numbers are no longer converted to
  double precision on the way to the screen or the USB port, which frees about
  1.5 KB. A new automatic check makes sure every number printed in Lite goes
  the new way. By raveofthewaves (pull request #88).
- **Long lists say when there is more.** MORE BELOW and MORE ABOVE show under
  a list that goes past the screen. On the Smith chart build Settings is the
  ninth row of the main menu, and nothing showed it was there (issue #118,
  reported by AlainTH).
- **Fixed: Coax Test read some cables wrong.** 30 to 45 ft of cable read "Too
  long", about 49 ft read as a shorted far end, and a real short around 40 ft
  down read "Too long". Coax Test now only uses the VHF/UHF sweep for cables
  under 5 m.
- Cable Check: "Far end loaded" now adds that a very long or lossy cable reads
  the same way.
- About says "Community built by Dude Tested and Friends".

## DipStick Lite 0.15 (2.8" NanoVNA-H)
- **The first full release of Lite, in two files. Install one or the other:**
  `NanoVNA-H_DipStick-Lite-0.15.bin` keeps SD card support and has no Smith
  chart. `NanoVNA-H_DipStick-Lite-0.15-smith.bin` has the Smith chart and no
  SD card support. The chip has no room for both. SD card support on Lite
  means the `sd_list`, `sd_read` and `sd_delete` console commands and running
  a `config.ini` from a card at power-on. Lite's screens never use the card.
  The Smith file no longer has "experimental" in its name.
- **The settings are under a Settings entry**, as on the H4 (issue #97, by
  pid1, pull request #98, who tried it on a real 2.8" H). The main menu is
  down from 16 entries to 8, so it fits on one page: Antenna Check, Tune Mode,
  SWR Chart, HF Overview, Cable Check, Coax Test, Calibrate and Settings (9
  with the Smith chart). Generator, Screen, Jog, Power on, ITU region, PC
  link, Touch cal, Firmware and About are under Settings, each working as it
  did. About goes back to Settings.
- **UP and DOWN on a long list move a whole page** (pid1, pull request #96).
  The band list has 24 entries on 8-row pages, so it is a press or two and a
  tap. The jog still moves one row, and a list that fits on one page keeps one
  row per press.
- **MENU and BACK are always the first key, at the bottom left** (issue #100,
  asked for by mikepesh), as in DT-1.16 on the H4. It reads MENU when it goes
  to the main menu and BACK when it goes one step back, and the main action
  stays at the bottom right. Lists are MENU, UP, DOWN, then the action.
  Antenna Check and the SWR Chart are MENU, BAND-, BAND+, BANDS. Tune Mode is
  MENU, STEP, -, +. Cable Check is MENU, COAX, FT or M, MEASURE. The
  Calibrated screen gains a MENU key. A long push still goes back.
- **New: a number pad, to type an exact TARGET in Antenna Check** (issue #68,
  asked for by doodlecomms) **and an exact frequency in Tune Mode.** Tap the
  TARGET row or the FREQUENCY row, type the number and press kHz or MHz. A
  target can be anywhere in the sweep on screen. RESET puts the target back to
  the MODE's frequency, which is what a tap on TARGET used to do.
- HF Overview: the ZOOM key is now CHECK, since it opens the band at the
  marker in Antenna Check. It does what it did.
- Fixed: the line under NO DIP ran off the edge of the screen. It now reads
  "Dummy load, lossy coax or broadband."
- Touch cal: use the stylus or a fingernail, not a fingertip (see the FAQ).
  A fingertip gives a rough calibration, and taps then land a little off.
- **About 4.8 KB of flash freed**, with the same pixels on every screen. Lite
  is now built for size, and the code that runs for every sweep point or
  every pixel keeps its speed setting (raveofthewaves, pull request #59). That
  made room for the number pad and the Settings entry, and the standard file
  still ends this version with about 6 KB free.
- Faster text drawing: the large SWR reading decodes about a third of the
  pixels it did (raveofthewaves, pull request #61).
- **Fixed: `touchcal`, `touchtest` and `msg` over USB drew a landscape screen
  onto the portrait one.** These screens now turn the screen themselves and
  turn it back, and the `msg` box is centered (raveofthewaves, pull request
  #60, who tried the Lite part on a NanoVNA-H).
- **Fixed: a touch that never lifts could freeze DipStick.** The wait for the
  finger to lift now gives up after 2 seconds, and a touch that is still down
  does not repeat the tap. From Specter242's pull request #37.
- Known: `touchcal` sent over USB straight after a DFU flash, before the unit
  has been switched off and on, hung one unit twice (issue #80). The cause is
  not found yet. Switching off and on after flashing avoids it.
- Known: with a VNA Air bridge, one 2.8" H stopped answering the bridge over
  USB during a session, while its screen carried on working. Switching the H
  off and on cleared it, and it did not come back on the main menu or on About.
  The cause is not found (issue #56, first reported on Lite 0.11). If your
  bridge says it cannot reach the NanoVNA over USB, check that PC link reads
  USB, then switch the H off and on.
- Both files were run on a real 2.8" NanoVNA-H before release, as test builds
  from the same source. Across the 0.15 test builds that covered flashing,
  calibration, a calibration kept through power off, Antenna Check on a 50 ohm
  load, HF Overview and its CHECK key, the number pad, Touch cal and the Smith
  chart. Not run on a unit in this version: Cable Check and Coax Test.

## DipStick for the original NanoVNA-F, V0.1 (experimental)
- A first DipStick build for the original NanoVNA-F (BH5HNU / Deepelec, hardware 2.3 and
  3.1): the same screens as the F V2 build, 50 kHz to 1.3 GHz.
- The hardware check file ran on three owners' units first (issue #52): clock, processor,
  screen, keys, pressure touch and both signal chips all answered.
- The measuring code uses the maker's published Si5351 and codec drivers (flyoob/NanoVNA-F,
  GPL v3, by BH5HNU) and follows the stock sweep step for step. It has run against a test
  signal on a PC, not on a unit.
- Known gaps: the battery gauge may read wrong, no USB link to PC programs, hardware 2.2 and
  3.2 untried.
- The F V2 and F V3 files build byte for byte as before.

## DipStick for the NanoVNA-F V2, V0.17 (experimental)
- **New: ADS-B 978 and ADS-B 1090 in Antenna Check**, under Other services
  (from chevybowtie's pull request #104). The F V2 needs no new calibration
  for them: 978 MHz is inside the LoRa / 33cm range and 1090 MHz inside the
  1 to 3 GHz range. The sweeps are 958 to 998 MHz and 1070 to 1110 MHz. Coax
  loses a lot up there, so an antenna on a long thin lead reads better than
  it really is.
- The H4 and DipStick Lite do not have these two bands yet. On those units
  the pull request also adds a calibration range and moves a calibration
  slot, which needs its own testing.
- Everything else is V0.16, which ran on a real Rev.D unit. The two ADS-B
  bands pass the simulator and have not run on a unit yet.

## DipStick for the NanoVNA-F V2, V0.16 (experimental)
- **MENU and BACK are always the last key, at the bottom right** (issue #100,
  asked for by mikepesh), as in DT-1.16 on the H4. It reads MENU when it goes
  to the main menu and BACK when it goes one step back, and the main action
  is the key just left of it. Holding the middle key still goes back.
- Main menu: Advanced is number 8 and Settings is number 9.
- **The picture fills the screen.** The layout is 798 of the panel's 800
  lines, where it was 720 with a dark band above and below. The keys along
  the bottom are 64 lines tall against 36, so they are easier to hit, and
  lists, notes and help pages have 24 more lines.
- **New: type an exact TARGET in Antenna Check** (issue #68, asked for by
  doodlecomms). Tap the boxed TARGET value for the number pad, type the
  frequency and press kHz or MHz. RESET puts the target back to the MODE's
  frequency.
- The rating is drawn as five squares, as on DipStick Lite, in place of the
  stars. What earns each step is unchanged. A star rating is a common way to
  show a score, but RigExpert's analyzers use one too, and out of respect for
  them and their quality products DipStick now has its own look. No
  disrespect to RigExpert was ever meant.
- Touch calibration: the Settings screen now says to use the stylus or a
  fingernail, not a fingertip. A fingertip gives a rough calibration, and
  taps then land a little off. The FAQ has the same advice.
- **Fixed: a white screen on a Rev.D unit with `LCD:008000`** (issue #30,
  reported and tested by sorensandvold-spec). On a Rev.D board, for any
  screen other than `004000`, DipStick now leaves the screen as the
  bootloader set it up, as the Rev.C file always has. V0.12 to V0.15 reset
  the screen and sent the stock firmware's v0.6.5 settings, which are wrong
  for that unit's newer panel. Confirmed on that unit with a test build of
  V0.15 that carried this one change.
- If the picture is wrong on V0.16 where V0.15 was right, hold the right key
  while switching on, and please report it. That sends the v0.6.5 settings
  for that session (for `008000`, the second of its two sets).
- Nothing changes on `LCD:004000` units, or at the screen in the Rev.C file.
- **The SWR Chart is back on the main menu**, after Tune Mode, as in DT-1.15
  on the H4. The main menu has 9 entries. Advanced keeps the Smith and R + jX
  charts and Coax Test.
- **Fixed: a touch that never lifts could freeze DipStick.** The wait for the
  finger to lift now gives up after 2 seconds, and a touch that is still down
  does not repeat the tap. From Specter242's pull request #37.
- Run on a real Rev.D unit with the `004000` screen before release, as a test
  build from the same source: the full-height picture, touch on the keys,
  lists and the number pad, calibration, Antenna Check and the typed target.
  The Rev.C file and other screens have not been run on a unit in this
  version.

## DT-1.15 (4" NanoVNA-H4, experimental)
- **The SWR Chart is back on the main menu**, after Tune Mode. The main menu
  has 9 entries. Advanced keeps the Smith and R + jX charts and Coax Test. A
  chart returns to the menu it was opened from.
- **Fixed: `touch` then `release` over USB could hang the unit**, so a PC
  program that remote-controls it could hang it (issue #93, found and traced
  by pid1 on Lite 0.13; DT-1.14 has the same code). Only `capture` and the
  three SD card commands wait for the screen now. Everything else runs
  straight away again, as in DT-1.13, and a touch that is still held no
  longer keeps a waiting command out. Confirmed on a real 2.8" H with Lite
  0.14.
- Run on one real H4 by cbyrdmo (issue #73): the SWR Chart is on the main
  menu, and NanoVNA Saver 0.7.3 works with it over USB. DT-1.13 stays the
  tested version for now.

## DipStick Lite 0.14 (2.8" NanoVNA-H, experimental)
- **Fixed: `touch` then `release` over USB hung the unit** in Lite 0.13 (issue
  #93, found and traced by pid1). The 0.13 fix for `capture` made every console
  command wait while one of DipStick's screens was up. After a `touch`, the
  screen waits for the touch to lift, and the `release` that lifts it was
  waiting behind it. Now only the commands that use the screen's bus wait:
  `capture` and the three SD card commands. Everything else runs straight
  away again, as in 0.12.
- A touch that is still held no longer keeps a waiting console command out,
  so `touch`, `capture`, `release` in that order cannot hang either.
- The `capture` fix from 0.13 stays. It is confirmed on a real 2.8" H: 10
  captures out of 10 on a live screen (pid1, issue #80).
- If you installed 0.13 and use a PC program that remote-controls the unit,
  update to this or go back to 0.12.
- The corrected fix is confirmed on a real 2.8" H by pid1 (issue #93, the
  Smith file): `touch` then `release` 5 times out of 5, `capture` 10 out of
  10, and `touch`, `capture`, `release` 3 out of 3.

## DT-1.14 (4" NanoVNA-H4, experimental)
- **The main menu is shorter.** It had grown to 11 entries. It now has 8:
  Antenna Check, Multi-band Scan, Tune Mode, Cable Check, Saved Results,
  Calibrate, Settings and Advanced. The SWR, Smith and R + jX charts and Coax
  Test moved under **Advanced**, one press further away. Hold the push in a
  chart or in Coax Test to return to Advanced, and again for the main menu.
  New technical screens will go under Advanced, so the first screen stays
  short.
- The help line under the main menu shows again. With 11 rows there was no
  room for it. Each entry also has the right line: a missing Coax Test line
  had shifted the ones after it (found and fixed by tanganyika).
- **Fixed: the wrong-part check during calibration could reject a correct
  kit** on a unit with a weak signal near 1 GHz (issue #72, found and measured
  by NickLD on a 2.8" H; the H4 uses the same rule). The SHORT step now warns
  only when the parts are clearly wrong. Where it is not clear, the LOAD step
  settles it: a LOAD that reads the same as the OPEN step did shows "OPEN and
  LOAD match" and offers REDO OPEN. On some units, on the 800 to 1000 MHz
  range, a LOAD at the OPEN step is caught one step later than in DT-1.13.
- **Fixed: the `capture` command over USB could hang the unit** when it
  arrived while a live screen was drawing (issue #80, reported on Lite by
  raveofthewaves; the H4 has the same code). Found by reading the code; not
  yet confirmed on hardware.
- ITU Region 1: 60m now spans the UK allocation, 5.2585 to 5.4065 MHz, which
  also covers the 5.3515 to 5.3665 MHz most of Region 1 has (by tanganyika).
  Regions 2 and 3 are unchanged.
- **Known issue:** `touch` then `release` over USB can hang the unit until it
  is switched off and on, so a PC program that remote-controls it can hang it
  (issue #93, found on Lite 0.13, which has the same code). Fixed in the next
  version.
- Run on one real H4 by cbyrdmo (issue #73): calibration on all three ranges,
  with the wrong part caught at the SHORT step on HF and VHF/UHF and at the
  LOAD step on LoRa/33cm. DT-1.13 stays the tested version for now.

## DipStick Lite 0.13 (2.8" NanoVNA-H, experimental)
- **Fixed: on a unit with a weak signal near 1 GHz, the LoRa/33cm range could
  not be calibrated** (issue #72, found and measured by NickLD). The wrong-part
  check added in 0.12 expects a correct OPEN and SHORT to read close to equal
  and opposite. On his unit they are further apart than the limit allowed, so
  the SHORT step always said "The OPEN step read a LOAD", and that warning had
  no IGNORE key. The SHORT step now warns only when the parts are clearly
  wrong. Where it is not clear, the LOAD step settles it: if the LOAD reads
  the same as the OPEN step did, the screen says "OPEN and LOAD read alike"
  and offers REDO.
- Every calibration warning now has IGNORE, so a warning can never block a
  range.
- On some units, on the 800 to 1000 MHz range, a LOAD fitted at the OPEN step
  is now caught at the LOAD step, one step later than in 0.12.
- **Fixed: the `capture` command over USB could hang the unit** when it
  arrived while a live screen was drawing (issue #80, reported by
  raveofthewaves). The command now waits for the drawing to finish. The cause
  was found by reading the code; the fix has not yet been confirmed on the
  unit that showed the hang.
- ITU Region 1: 60m now spans the UK allocation, 5.2585 to 5.4065 MHz, which
  also covers the 5.3515 to 5.3665 MHz most of Region 1 has (by tanganyika).
  Regions 2 and 3 are unchanged. Lite shares its band table with the H4, so
  this came in with 0.13.
- NickLD's readings are in the simulator tests as a second real unit, next to
  the one measured for 0.12.
- The Smith chart file is rebuilt with the same fixes:
  `NanoVNA-H_DipStick-Lite-0.13-smith-experimental.bin`.
- **Known issue:** `touch` then `release` over USB hangs the unit until it is
  switched off and on, so a PC program that remote-controls it can hang it
  (issue #93). Fixed in 0.14.
- Run on a real 2.8" H by pid1: `capture` worked 10 times out of 10 on a live
  screen. The calibration change has not been reported on yet. 0.12 stays the
  tested version.

## DipStick for the NanoVNA-F V2, V0.15 (experimental)
- **A shorter main menu, and a new Advanced menu**, as in DT-1.14 on the H4.
  The main menu now has 8 entries: Antenna Check, Multi-band Scan, Tune Mode,
  Cable Check, Saved Results, Calibrate, Settings and Advanced. The SWR, Smith
  and R + jX charts and Coax Test are under **Advanced**. Hold the middle key
  in a chart or in Coax Test to return to Advanced, and again for the main
  menu. More technical features will be added under Advanced in later
  versions.
- The help line under the main menu shows again; with 11 rows there was no
  room for it (the lines themselves were put right by tanganyika).
- New: your call sign on the main menu, by olibob. Put a text file called
  `callsign.txt` (up to 50 characters) on the drive `update.bin` goes on, and
  switch off and on. The stock firmware reads the same file. DipStick only
  reads the drive. The line sits just above the keys.
- **Fixed: the wrong-part check during calibration could reject a correct
  kit** on a unit with a weak signal near 1 GHz (issue #72, measured by NickLD
  on a 2.8" H; the F V2 uses the same rule). The SHORT step now warns only
  when the parts are clearly wrong. Where it is not clear, the LOAD step
  settles it, with "OPEN and LOAD match" and REDO OPEN.
- ITU Region 1: 60m now spans the UK allocation, 5.2585 to 5.4065 MHz (by
  tanganyika). Regions 2 and 3 are unchanged.
- The call sign was run on a Rev.C unit by olibob and on a Rev.D unit, in a
  test build before this one. **The V0.15 files themselves have not run on
  hardware yet.**
- The call sign is not on the H4 (its RAM is nearly full) or DipStick Lite
  (its flash is nearly full). Not on the F V3 yet: how its drive's chip is
  wired has not been checked.

## DipStick for the NanoVNA-F V3, V0.2 (experimental)
- **V0.1 has now run on a real V3**, tested by anribeson on one unit (Rev.B
  board, MAX-type synthesizers, screen ID 008000). The screen and touch work,
  it calibrates, it read antennas the tester knows well and a 50 ohm load correctly
  after calibrating, and going back to the stock firmware worked. Boards with
  LMX-type synthesizers are still untried.
- V0.2 has the same signal code as V0.1, with the changes in F V2 V0.15: the
  shorter main menu with Advanced, the calibration fix, the help line and the
  Region 1 60m range. No call sign line on the V3 yet.
- The file is now `NanoVNA-FV3_DipStick-V0.2.bin`, without "untested" in its
  name. **V0.2 itself has not run on a real unit yet.**
- The picture is 480 x 720 on a 480 x 800 panel, so about 5 mm at the top and
  at the bottom stays dark. That is by design, as on the F V2.

## DipStick Lite text clipping regression check (contribution)

- Add simulator coverage for text placed exactly at the right edge, where
  clipping must return safely when no drawable area remains.

## DT-1.13 (4" NanoVNA-H4, experimental)

- **The wrong-part check during calibration now holds on every band.** Until now
  it judged by the size of the readings, and on the 800 to 1000 MHz range a LOAD
  fitted at the OPEN step was only just caught on the unit measured (by one point
  out of 201); other units would miss it. The check now looks at the shape: a real
  OPEN and SHORT read close to equal and opposite, and a real LOAD sits well away
  from both. The limits come from readings recorded on a real H4 (hardware 4.3_MS)
  on all three ranges, and those readings are now part of the simulator tests.
- A wrong OPEN is reported at the SHORT step, as "OPEN read like a LOAD". The OPEN
  step itself cannot be judged alone. The calibration screen's tip now says so.
- Antenna Check: "No dip: dummy load or lossy feedline?" now reads "NO DIP:
  Broadband antenna, dummy load or lossy coax." Broadband antennas with a lossy
  matching unit (the Comet CHA-250B type) really do read flat.
- The `info` command over USB adds a DipStick support link, and marks the existing
  donation line as NanoVNA-D's (DiSlord's).
- DT-1.12 was run on a real H4 (4.3_MS) before this: it installs, keeps
  calibrations, calibrates on all three ranges, and works over USB. On that
  unit all three Generator chip settings calibrated and measured correctly.

## DipStick for the NanoVNA-F V3, V0.1 (untested)

- A first build for SYSJOINT's NanoVNA-F V3: `NanoVNA-FV3_DipStick-V0.1-untested.bin`
  (`make -C NANOVNA_F_V2 V3=1`). **It has never run on a real V3.** It is the
  F V2 port with a new signal file, `rf_v3.c`, written from what the V3's stock
  firmware (App v0.6.0) sends to its chips: two Si5351s, and LMX2572-type or
  MAX2870-type synthesizers depending on the board.
- Checked in an emulator against the stock firmware: the same chip settings for
  370 frequencies and for start-up, on both board types. Not checked, because it
  needs a real unit: the screen, the touch panel, and whether a measurement works.
- 50 kHz to 3 GHz, port 1 only. Settings are kept after the program in flash.
- The two F V2 files are unchanged, byte for byte.

## DipStick for the NanoVNA-F V2, V0.14 (experimental)
- New: a build for Rev.C units, by olibob (pull request #47), in its own file:
  `NanoVNA-FV2-RevC_DipStick-V0.14.bin` (`make -C NANOVNA_F_V2 REVC=1`). Their
  processor has less memory, so the standard file stops at `Running APP...`.
  Rev.C also has other signal generator chips above 135 MHz. Tested by olibob on
  one Rev.C unit, with screen ID `008000`: against the stock firmware on the
  same unit it read SWR 1.07 where stock read 1.1.
- Which one do you have? Look at the stock firmware's About screen before
  installing: the Hardware line says `Rev.C` or `Rev.D`. The two files are
  not interchangeable.
- Rev.C keeps its settings and calibrations just after the firmware, where the
  stock file also reaches. So going from stock to DipStick, or back, loses
  them: redo the touch calibration and the calibrations. Updating DipStick
  keeps both.
- Rev.D: no change to how it works. The file differs from V0.13 only through
  the shared calibration code changed in DT-1.12 (which the F V2 already
  behaved like) and the version number.

## DT-1.12 (4" NanoVNA-H4, experimental)
- Fixed: the OPEN calibration step could warn "That reads like a LOAD" with an
  OPEN fitted, on a unit whose raw signal is small. This is the same fault
  Damien0505 found on the 2.8" H (issue #45): below 300 MHz the OPEN step
  compared the raw reading with a fixed number. The OPEN step is no longer
  judged on its own on any band: the SHORT step compares the two, and sends
  you back to OPEN if that step read a LOAD. No H4 has been reported with
  this fault; the check now works the same way on the H4, the H and the F V2.
- `info` over USB reports DT-1.12.

## DT-1.11 (4" NanoVNA-H4, experimental)
- Fixed: on the calibration screen, fitting the wrong part at the SHORT step
  wrote 4 bytes past the end of a text buffer (the "Step 2 needs the SHORT..."
  line is 67 characters and the buffer held 63). Found by raveofthewaves by
  running the simulators under AddressSanitizer (pull request #38).
- Fixed: screenshots taken over USB (the `capture` command, used by PC programs
  and VNA Mirror) came out scrambled, because the screen is drawn in portrait
  and was read in landscape. By ruchirguitar (pull request #40), who tested it
  on the 2.8" H; not yet tried on an H4.
- Tests: the simulators now run under AddressSanitizer and UBSan in CI, and an
  out-of-bounds read in one test is fixed (raveofthewaves, pull request #38).
- `info` over USB reports DT-1.11.

## DipStick Lite 0.12 (2.8" NanoVNA-H, experimental)
- **The wrong-part check during calibration now holds on every range**, as on the
  H4 in DT-1.13. Lite judged by the size of the readings; on the 800 to 1000 MHz
  range a LOAD fitted at the OPEN step was caught on some runs and missed on
  others (41 of 101 points on a real H, where it needs more than half). It now
  looks at the shape: a real OPEN and SHORT read close to equal and opposite, and
  a real LOAD sits well away from both. Readings recorded on a real 2.8" H on all
  three ranges are in the simulator tests.
- Antenna Check: a flat reading now says "NO DIP" with "Broadband antenna, dummy
  load or lossy coax." under it.
- The `info` command over USB adds a DipStick support link.
- **A second, experimental file with a Smith chart:**
  `NanoVNA-H_DipStick-Lite-0.12-smith-experimental.bin` (`make TARGET=F072
  SMITH=1`). It leaves out SD card support, which Lite's screens never used, and
  that frees about 8 KB on a chip that had 3 KB left. Menu → Smith Chart shows
  the band's trace on the chart with the 50 ohm circle and the SWR 2:1 circle, a
  marker moved with the jog, and frequency, SWR and R ± jX at the marker. What
  it loses: the `sd_list`, `sd_read` and `sd_delete` console commands and
  running a `config.ini` from a card at power-on. If your H has a card slot,
  take the card out for this build.
- Tested on a real 2.8" H through the Smith file: it installs, keeps
  calibrations, calibrates, catches a LOAD at the OPEN step on the 800 to
  1000 MHz range, and the Smith chart reads correctly with a load, an open, a
  short and an antenna. The standard 0.12 file is the same code without the
  Smith screen and has not been run on hardware separately.

## DipStick Lite 0.11 (2.8" NanoVNA-H, experimental)
- Fixed: on some units the OPEN calibration step always warned "That reads
  like a LOAD", whatever was fitted (issue #45, found and traced by
  Damien0505). The OPEN step compared the raw reading with a fixed number, and
  the raw signal is about ten times smaller on some units than on others. The
  OPEN step is no longer judged on its own: the SHORT step compares the two,
  and sends you back to OPEN if that step read a LOAD.
- New: Menu → HF Overview. One sweep from 1.5 to 31 MHz with the SWR curve, the
  HF bands marked, and the best SWR in each of the 10 HF bands. ZOOM opens
  Antenna Check on the band at the marker. It uses the HF ALL calibration. For
  multiband antennas such as an EFHW (related to issue #27). By ruchirguitar
  (pull request #43).
- New: hold the jog to keep moving, as on the H4: the menu, the SWR Chart
  marker, Tune Mode and the Coax Test length. By ruchirguitar (pull request
  #41).
- New: Menu → Power on: start on the last band (as before, the default) or on
  the menu. By ruchirguitar (pull request #42).
- Fixed: on a list, a tap in the gap between the last row and the keys opened a
  row that was not on screen (at the top of the menu it reversed the jog), and
  that gap kept part of the previous screen. By ruchirguitar (pull request
  #39).
- Fixed: screenshots over USB (`capture`) came out scrambled (issue #26). By
  ruchirguitar (pull request #40).
- Changed: `info` over USB reports `Board: NanoVNA-H`, as the stock firmware
  does, so NanoVNA-Saver allows sweeps up to 1.5 GHz. It was `NanoVNA`, which
  NanoVNA-Saver limits to 300 MHz. By Specter242 (pull request #36).
- About 3 KB of flash is left on the H.

## DipStick for the NanoVNA-F V2, V0.13 (experimental)
- Fixed: the 4-byte text buffer overrun on the calibration wrong-part screen
  (see DT-1.11; the screens are shared).
- Everything else is as in V0.12.

## DT-1.10 (4" NanoVNA-H4, experimental)
- Fixed: PC programs such as NanoVNA-Saver connected but failed as soon as
  they asked for a sweep, scan or calibration, and the H4 froze until it was
  switched off (issue #29). The H4 build has no serial console, and the USB-only
  start-up path never set up the queue a PC command waits on. Found and fixed by
  Specter242 (pull request #35). DipStick Lite was not affected.
- `info` over USB reports DT-1.10.

## DipStick for the NanoVNA-F V2, V0.12 (experimental)
- New: other LCD panels. F V2 units are built with several different screens,
  told apart by a screen ID (the six digits after `LCD:` on the update screen).
  Until now DipStick only had the settings for `LCD:004000`, so units with
  another panel stayed blank or showed a broken picture (issues #30, #33).
  DipStick now reads the ID at start-up and sends the settings the stock
  firmware (v0.6.5) sends for that panel. Only `004000` has been tested on a
  real unit: please report how yours behaves.
- New: Settings → About shows the screen ID.
- Units with `LCD:008000` have two possible settings. Holding the right key at
  power-on selects the second one for that session.
- Nothing changes on `LCD:004000` units: the same settings are sent as before.

## DT-1.09 (2.8" and 4" NanoVNA-H4, test build)
- Fixed: Touch calibration started by tapping its Settings row took that same
  tap as its first point. "TOUCH UPPER LEFT" was gone before you could read
  it, and the routine then waited for one tap more than it asked for (issue
  #19, thanks dtpoirot-git). It now waits for your finger to lift first.
  Starting it with the jog push always worked. If taps have landed in the
  wrong place since you calibrated by tap, run Touch calibration once more.
- Fixed: in Settings, a tap on a row in the lower half of the list could act
  on the row above it (a tap on About armed Firmware update). The list has
  been drawn with tighter rows since DT-1.08 added a twelfth, and the tap code
  still used the old row height. The jog was not affected.
- Fixed: the Antenna Check help page split a word across two lines and its
  last section ran off the bottom. Cable Check's help is easier to read. The
  tests now open every help page and fail if any text does not fit.
- `info` over USB reports DT-1.09.

## DipStick Lite 0.10 (2.8" NanoVNA-H, test build)
- Fixed: Touch cal started by tapping its row took that tap as its first
  point, so only "TOUCH LOWER RIGHT" could be seen, more than once (issue #19,
  thanks dtpoirot-git). It now waits for your finger to lift first.
- Fixed: the touch calibration is now saved when it finishes. Before, it was
  lost at power-off unless another setting was changed afterwards.
- New: Menu → PC link (USB or serial port). This is the stock firmware's
  CONNECTION setting, which DipStick Lite kept but gave no way to see or
  change. A unit left on SERIAL answers nothing over USB, so PC programs and
  USB bridges cannot find it; it should read USB. (The H4 build has no serial
  console: its link is always USB.)
- `info` over USB now says DipStick Lite and its own version.

## DipStick for the NanoVNA-F V2, V0.11 (experimental)
- Fixed: Touch calibration started by tapping its Settings row took the first
  cross from that tap (the F V2's form of issue #19). It now waits for your
  finger to lift. Starting it with the middle key always worked.
- Fixed: typing too high a frequency in Tune Mode said "Too high for the H4".
- Help pages: the main menu page now describes the three keys and no longer
  mentions starter calibrations (this build has none); the Settings page no
  longer mentions an SD card; the Antenna Check page fix from DT-1.09.

## DipStick for the NanoVNA-F V2, V0.10 (experimental, first pre-release)
- New hardware: DipStick as its own firmware for SYSJOINT's NanoVNA-F V2,
  written from scratch for the board (`NANOVNA_F_V2/`). Antenna Check,
  Multi-band Scan, Tune Mode, Cable Check, Coax Test, the charts, the
  calibration wizard, saved results and settings work. Not yet: brightness,
  USB, PORT 2 (S21), turning the screen over.
- Installed through the unit's own update drive: rename the download to
  `update.bin`. Tested on one Rev.D unit.

## DipStick Lite 0.9 (2.8" NanoVNA-H, test release)
- New: battery percentage at the right end of the title bar, on every screen
  (issue #15, thanks Diaz-762). It turns white on red at 10% or less. Worked
  out from the battery voltage, so treat it as a rough guide: it reads high
  while the unit is charging. Boards that cannot measure the battery (older
  NanoVNA-H boards without diode D2) show nothing, as before.

## DipStick Lite 0.8 (2.8" NanoVNA-H, test release)
- New: MODE under TARGET in Antenna Check (BAND, CW, DIGITAL, SSB, AM, FM).
  Tap it or push the jog: TARGET moves to the middle of that part of the band
  plan. Only the modes a band uses come up. From whelgeson (PR #12).
- New: Menu → ITU region (Region 1, 2 or 3). Sets the MODE targets and the band
  edges that differ by region. Region 2 (the Americas) is the default.
- Jog push in Antenna Check now steps MODE. Hold the jog in, or press MENU, to
  go back to the menu.
- Easier to read: the small text is now bold, and labels are a lighter grey.
  "Firmware update" in the menu is now "Firmware".

## DipStick Lite 0.7 (2.8" NanoVNA-H, test release)
- Fixed: the first Coax Test screen (the length) had no way back to the menu
  except holding the jog in (issue #11, thanks qetuo). Keys are now MENU, -, +,
  NEXT; tap the STEP row to change the step.

## DipStick Lite 0.6 (2.8" NanoVNA-H, test release)
- New: Coax Test (menu). Measure a cable with the far end open, then shorted:
  it shows the impedance Z0 (from Z_open x Z_short, so no length or VF needed)
  and the one-way delay. Enter the real length first and it also shows the
  velocity factor. Suggested by coreymckay4433 on YouTube.
- DipStick's smooth fonts (Atkinson Hyperlegible) instead of the stock 6x10,
  drawn a strip at a time through the stock screen buffer: no extra RAM.
- Faster text drawing (no divide per pixel; the H's chip has no divide).
- Includes the 0.4 fix for ST7789 screens.
- Flash: about 88 of 96 KB used; RAM about 14.5 of 16 KB.

## DipStick Lite 0.4 (2.8" NanoVNA-H)
- Fixed: on Hs with an ST7789 screen, the picture came up upside down while
  touch and the jog were set for the right way up (issue #9, thanks
  Kalib-KN4V). The ST7789's two portrait orientations were the wrong way round.
  If you changed Screen, Jog or mirrored the touch calibration to work around
  it, set Screen to "ports up", Jog to "normal" and run Touch cal again.

## DipStick Lite 0.3 (2.8" NanoVNA-H, first public test)
- DipStick for the 2.8" NanoVNA-H: Antenna Check, Tune Mode, SWR Chart, Cable
  Check and the calibration wizard (HF ALL, VHF/UHF, LoRa/33cm), in portrait
  with the ports on top, using the H's stock font.
- Sweeps redraw values in place instead of clearing the screen, so nothing
  blinks once a second.
- Menu: Firmware update (press twice), Screen (turn it the other way up), Jog
  (reverse), Touch cal, Generator chip, About (tap five times).

## DT-1.08
- New: MODE under TARGET in Antenna Check (BAND, CW, DIGITAL, SSB, AM, FM).
  Tap it or push the jog: TARGET moves to the middle of that part of the IARU
  band plan. Only the modes a band uses come up. From whelgeson (PR #12).
- New: Settings → ITU region (Region 1, 2 or 3). Sets the MODE targets and the
  band edges that differ by region (160m, 80m, 40m, 6m, 2m, 70cm). Region 2
  (the Americas) is the default; units updated from DT-0.4/0.5 stay on Region 2.
- Jog push in Antenna Check now steps MODE. Hold the jog in, or press MENU, to
  go back to the menu.

## DT-1.07
- Fixed: the first Coax Test screen (the length) had no way back to the menu
  except holding the jog in (issue #11, thanks qetuo). Keys are now MENU, STEP,
  -, +, NEXT.

## DT-1.06
- New: Coax Test (main menu). Measure a cable with the far end open, then
  shorted: it shows the impedance Z0 (Z_open x Z_short, so no length or VF
  needed) and the one-way delay. Enter the real length first and it also shows
  the velocity factor, and USE VF saves it as Cable Check's custom VF. Same
  measurement as DipStick Lite 0.6. Suggested by coreymckay4433 on YouTube.
- Fixed RAM is 32,648 of the 32,768 bytes guaranteed on 128 KB-reporting H4s
  (the build checks it).

## DT-1.05
- The DUDE APPROVED easter egg no longer flickers on and off when the SWR
  hovers around 1.00: it has moved to the About screen (tap it five times).
- About now reads "DipStick by Dude Tested".

## DT-1.04
- Cable Check: COAX opens a list of every cable with its velocity factor, and
  CUSTOM lets you type your own (0.30 to 0.99). Thanks to whelgeson (PR #8).
- If a calibration doesn't read back from flash after saving, DipStick now says
  "Not saved" instead of "Calibrated". On H4s whose chip reports 128 KB of
  flash, the upper flash is not guaranteed (see the README, *128 KB units*).
- The build now stops if fixed RAM would pass 32 KB, the RAM guaranteed on
  those H4s.
- README and manual: install with STM32CubeProgrammer after checking NVM size,
  or dfu-util (Mac, Linux, 128 KB units); backup, recovery, and SWC5351 for
  hardware 4.4_ZK. Thanks to Mesh Dealer Dave for reporting it, and to
  whelgeson for the dfu-util tip (issue #7).

## DT-1.03
- Fixed: the built-in STARTER calibrations (HF, VHF/UHF and LoRa / 33cm) had
  OPEN and SHORT swapped. I mixed up the OPEN and SHORT plugs when I made
  them. SWR was right, but Cable Check called every open cable a SHORT, and
  the Smith chart and R + jX showed impedances mirrored. The starters are
  corrected, and an old swapped starter already on your H4 is replaced at
  power-on. Calibrations you made yourself are never touched.
- The starters are better now, but they come from another H4: always
  calibrate each range with your own kit. If every cable reads SHORT in
  Cable Check, check your own calibration plugs the same way: an empty
  PORT 1 is always a true OPEN.

## DT-1.02
- Settings → About: two QR codes, Buy Me a Coffee and the Dude Tested YouTube
  channel, drawn dark on white so phones scan them on any theme.
- Cable Check: loss at LoRa 868 and 915 MHz too, measured with your LoRa / 33cm
  calibration when you have one. The loss table now has 12 bands, and long
  lists tighten their rows to fit the screen.

## DT-1.01
- Cable Check: loss on the band you're using ("LOSS ON 20m"), plus the other
  side of 28 / 146 MHz.
- Cable Check: new TABLE key with the loss on every band, 160m to 70cm, one
  way through the cable and per 100 ft (or 100 m) from the measured length.
  Bands losing more than 3 dB (half the power) show in orange.
- Cable Check keys: COAX, FT / M, TABLE, MENU, MEASURE.
- Hold the jog up or down to keep moving: after 0.4 s it repeats (target
  frequency, Tune frequency, chart marker, lists), and speeds up after 2 s
  and 4 s. Let go to stop.
- Fixed: touch and the jog worked upside down (screen fine) on H4s where
  the stock firmware's FLIP DISPLAY had been turned on. DipStick now clears
  that setting at power-on. If you mirrored your touch calibration to work
  around it, run Settings → Touch calibration again normally. Thanks to
  k2ece and ensjens for reporting it (issue #5).

## DT-1.0
- **Classic Mode removed** from the H4 build: DipStick draws every screen.
  That freed about 30 KB of flash for everything below. For the stock
  NanoVNA-D screens, flash stock NanoVNA-D. USB / PC programs unchanged.
- **Charts**: DipStick's own portrait SWR, Smith (2:1 circle) and R + jX
  charts with a marker (jog or tap): frequency, SWR, impedance, return loss.
  Jog push or CHART switches chart; the arrows step bands.
- **Cable Check**: coax length in feet or metres from the coax type's velocity
  factor (RG-58, RG-8X, RG-213, LMR-240, LMR-400, RG-174, RG-316, RG-6,
  RG-59), loss at 28 and 146 MHz, open or shorted far end with the distance to
  a short, and a warning when an antenna is still connected.
- **Starter calibrations built in** for HF, VHF/UHF and LoRa/33cm, used for
  any of those ranges with nothing else: a freshly flashed H4 measures
  straight away. Shown as STARTER (status bar in orange); calibrating a range
  replaces it. Calibrate still says START HERE until you do.
- **Help pages**: tap a title with a ? for what that screen does.
- **75 Ω reference** in Settings: SWR and the Smith chart against 75 Ω.
- **Tune Mode**: new |Z|, phase and Q row.
- **Settings**: Generator chip (Si5351 / MS5351 / SWC5351, was only in Classic)
  and Firmware update (DFU, press twice).

## DT-0.94
- Calibration on 23cm (and other high ranges): the OPEN step no longer says
  "reads like a LOAD" when the part is right. Above 300 MHz the H4's raw
  signal is much weaker, so the OPEN is now only judged on its own up to
  300 MHz. Above that, the SHORT step compares the two, and if the OPEN was
  really a LOAD it says "OPEN read like a LOAD" with a REDO OPEN key.
- Reported by qetuo, thanks!

## DT-0.93
- Antenna Check's big number is now the SWR at your TARGET frequency (where
  you'll operate), with GOOD / OK / HIGH and the stars rating it. Before, it
  was the lowest SWR in the sweep, which is misleading when that lowest point
  is just the edge of the sweep.
- New BEST SWR row: the lowest SWR and its frequency, e.g. "1.20 at 14.050
  MHz", or "1.24 at low edge" in orange when the real dip is outside the sweep
- The impedance row is now at the target too (Z AT TARGET)
- SHORTEN / LENGTHEN hint unchanged
- Reported by qetuo, thanks!

## DT-0.92
- Band ▲ / ▼ now also open bands with no calibration (e.g. LoRa 433 to
  LoRa 868). They show NO CAL, NOT CALIBRATED and a CAL key instead of being
  skipped, so it doesn't look like the key did nothing.
- Soft keys are drawn as buttons (filled, outlined, with gaps) in every
  theme. Before, only the last key stood out and the others looked like
  plain text on the dark themes.
- No star rating when there is no calibration (readings are rough)
- Both issues reported by qetuo, thanks!

## DT-0.91
- Type a frequency in Tune Mode: FREQ (or tap the frequency) opens a number
  pad. Type e.g. 14.074 and press MHz, or 7150 and press kHz. Jog push is
  MHz, BACK leaves it unchanged. 10 kHz up to the H4's top end.
- Star rating (0-5) in Tune Mode too, under GOOD / OK / HIGH
- H4 build leaves out Classic Mode's SD file browser, TIFF screenshots and
  firmware dump to make room. DipStick's SD backup and restore are unchanged.

## DT-0.9
- Band up / down on Antenna Check: the two arrow keys either side of BAND
  step to the next calibrated band (30m to 20m, 10m to 6m). Amateur bands
  are one chain; LoRa and the other services step among themselves. Bands
  with no calibration are skipped. The band is remembered for power-up once
  it has stayed for 5 seconds (one flash write, not one per press).
- Tap the TARGET row to put the target back at band center (was a key)
- Debug build: the "alive" log line is every 30 s instead of 3 s

## DT-0.8
- SD card (H4 hardware 4.3 and later): Settings > Back up to SD writes every
  calibration slot to DIPSTICK/SLOTn.CAL; Restore from SD (press twice)
  puts them back. On a first start with nothing calibrated, DipStick loads
  any DIPSTICK/*.CAL from the card and shows them as FROM SD.
- Calibration spike repair: readings taken right after the generator
  changes mode (300 MHz on the H4) could leave a few nonsense points;
  they are now replaced from their neighbours after every calibration
- H4 build leaves out backup-register restore, data smoothing, grid values
  and resonance search (Classic-only) to make room
- Jog wheel direction fixed for the ports-on-top screen (rolling up moves
  up); the flipped screen swaps it back, and Settings > Jog still reverses it
- Fixed: 201-point builds never drew DipStick (the Classic Smith chart
  stayed up). Its drawing memory was borrowed from the classic plot's
  trace index, which shrinks with the point count to about 4 KB; DipStick
  now has its own 8 KB.
- Fixed: a freeze at power-on after moving from a 401-point build. Marker
  positions and the point count restored from flash or the backup
  registers could point past the end of the 201-point arrays; both are
  now clamped. The calibration import is marked done before it runs.
- Imports calibrations kept in the stock layout once, on the first start:
  a seller's factory calibration, or one made in DipStick 0.6. They are
  resampled to 201 points, saved to free slots and shown as IMPORTED.
  Your own calibrations of the same range take priority.
- Stars are larger (their own 16 and 24 px fonts) and always yellow
- Star rating (0-5) for the dip SWR in Antenna Check, Multi-band Scan and
  Saved Results: 5 at 1.20 or lower, 4 to 1.50, 3 to 2.00, 2 to 2.50,
  1 to 3.00
- Fixed: 0.7 could stop at power-on on the Classic Smith chart. Drawing
  Antenna Check ran out of stack on the UI thread; the curve points now
  live off the stack and the thread has 1.5 KB instead of 1 KB
- Always starts in DipStick at power-on, even if Classic Mode was in use
  (hold the jog up or down at power-on for Classic)
- Tune Mode: one frequency, live. SWR, impedance, series L or C, return
  loss and an SWR meter with a best-seen mark. Jog or - / + moves the
  frequency; STEP (or a jog press) cycles 100 Hz to 1 MHz.
- Sweeps are 201 points (was 401): faster, about 11 KB more free RAM,
  and calibrations take half the flash, so all 7 slots are back
  (HF, VHF/UHF, LoRa/33cm and 4 single-band). Recalibrate after updating.
- Saved results now live in a fixed flash page next to the settings, so
  later calibration changes never move them. Results saved in 0.7 are
  not carried over.

## DT-0.7
- Saved Results: SAVE in Antenna Check keeps the result (newest 10).
  COMPARE draws a saved curve under a live sweep of the same band, with
  "was 1.20 · 14.050" under the verdict. DELETE asks before deleting.
- Antenna Check keys are now BAND, TARGET, SAVE, MENU (theme stays in
  Settings). While comparing, TARGET becomes CLEAR.
- Fixed: ON TARGET could show leftover numbers after it
- H4 flash layout: 5 calibration slots instead of 7 (HF, VHF/UHF,
  LoRa/33cm and 2 single-band), freeing 32 KB for new features.
  Recalibrate once after updating.

## DT-0.6
- Powers up on the last band used (if a calibration still covers it)
- New presets: 23cm, CB (26.965–27.405 MHz)

## DT-0.5
- Multi-band scan (best SWR and dip frequency per band, per group)
- First run lands on Calibrate (START HERE)
- Not-calibrated warning on Antenna Check with a CAL key
- Settings: brightness, touch calibration
- Never stuck in classic screens: long-press the jog, or ◀ DT MENU
- Bands with no dip show HIGH
- Removed from the H4 build to free flash: old classic analyzer panel,
  S21 lab measurements, serial-header console

## DT-0.4.1
- Start-in-Classic shortcut moved to jog up/down at power-on
  (jog press at power-on is the H4's DFU mode)

## DT-0.4
- Portrait full-screen interface, ports on top
- Calibration wizard with port arrow and wrong-part check
- Atkinson Hyperlegible anti-aliased text, five themes

## DT-0.3
- DUDE APPROVED easter egg

## DT-0.2
- 33cm, LoRa 433/868/915, Airband, MURS, Marine, GMRS/FRS presets

## DT-0.1
- Antenna check mode on the classic screen, ham band presets, yellow/black theme
