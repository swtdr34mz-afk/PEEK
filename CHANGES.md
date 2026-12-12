# PIPAPO (until 1.4: PEEK) – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 1.8.4
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 1.8.3
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 1.8.2
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.8.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 1.8.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - Oxford Pad (pad), Poly Brass (poly) and Fat Mono Bass (bass). PIPAPO is an instrument to learn, not a preset dispenser
- Already had PIPAPO? Your own programs stay right where they are, and the old factory programs are kept for you in Programs/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 1.7.0
- New: PEAK LINK - PIPAPO's knobs turn a real Novation Peak's, or a Summit part's (patch menu > PEAK LINK). Choose the MIDI output and channel, CONNECT, FOLLOW: the whole sound is sent, then every knob you turn (CCs and NRPNs as the Peak's MIDI list has them). On a Summit, load a Single Patch and use its Global MIDI channel.

## 1.6.2
- MPE: switch it on in the patch menu - each note its own pitch bend (48 semitones), pressure and slide (CC 74); saved with the project

## 1.6.1
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.6.0
- New: VCM (OSC COMN 1 page, also on the phone): every voice gets its own small, fixed character - its oscillators a few cents off, its filter a little brighter or darker, its envelopes a shade quicker or slower - like a real instrument built from voice cards. 0 = off, so existing sounds stay as they are.
- The ? now sits right beside PHONE, and Section zoom (the magnifiers) can be switched on or off there (off by default).

## 1.5.10
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 1.5.9
- Fix: no more clicks when you turn the chorus, delay or reverb level up from zero or down to zero (turning the reverb off clicked hard): the levels glide over 10 ms now.
- Tests: a click test (wave, each effect in and out, chorus type, distortion, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 1.5.8
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.5.7
- Fix: a note-on that simply comes twice (with one note-off) no longer leaves the note hanging. <!-- no-announce -->

## 1.5.6
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 1.5.5
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 1.5.4
- The value knob next to the display now follows the mouse like the other knobs: dragging up/down about 250 px covers the selected value's whole range (e.g. Spread), Shift for fine steps – no more endless dragging.

## 1.5.3
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.5.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.5.1
- PIPAPO's final look: midnight blue with gold section bars, brushed metal end cheeks, and the black knobs with the brushed aluminium caps are back.

## 1.5.0
- PEEK is now called PIPAPO - with all the trimmings. Same synth, same sounds: your projects and patches load as before (your patches move along from Documents/PEEK to Documents/PIPAPO by themselves).
- A new look of its own: an olive-green panel with orange bars, black knobs, amber display and LEDs, and a new arrangement - the sound (oscillators, mixer, filter, effects) on top, envelopes and LFOs below, the display on the right.
- When you update, delete the old PEEK plugin file (PEEK.vst3, on the Mac also PEEK.component), otherwise it shows up twice. On the MPC: delete the folder "swtdr34mz - VST - PEEK".

## 1.4.5
- Fix: sounds no longer lean to the left or wander from left to right with SPREAD up. In DIVERGE the first note now sits in the middle and the next ones spread to both sides; the mono modes sit in the middle; ALTERNATE swaps sides note by note. (Thanks MichealW WA for the report!)

## 1.4.4
<!-- no-announce -->
- An imported patch without a name is now called Imported Patch.

## 1.4.3
- Larger print on the panel: the knob legends and the small print are easier to read, also on a 1080p screen.

## 1.4.2
Smoother filter: turning the cutoff no longer steps. The cutoff knob's 256 steps (half a semitone each) now glide into one another, and modulation of the cutoff from the mod matrix moves smoothly too - no stair-step sound when you sweep the filter, also with high resonance. (Also in the MPC version.)

## 1.4.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.4.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.3.1
Fix: the Peak import now also reads the patches the Peak itself sends (its own SysEx dumps start a little differently from the ones Novation Components saves) - before, such a file came in as "not a patch".

## 1.3.0
New: import your sounds from a real Novation Peak. SAVE -> Import... now also takes Peak SysEx files (.syx) - a single patch or a whole bank of 128, as Novation Components or any SysEx tool saves them (a .zip of them works too). Every patch in the file shows up under your own patches with its name.
Brought over: oscillators, wavetables, mixer, filter, the three envelopes, all four LFOs, ANIMATE, arp and clock, the effects and both mod matrices; the 2.0 firmware's FM page lands in free matrix slots. PEEK's wavetables and FX are its own, so a sound can come out a little different from the hardware. Patches that sound off? Post the .syx on the Discord.

## 1.2.0
New: PHONE REMOTE. Click PHONE in the bottom strip (after HOST SYNC), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, the envelopes, the effects, Arp / Latch / Glide, ANIMATE (held), PANIC and the patches - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.1.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.1.1
Easier to read: the panel's small print is larger - the lists next to the buttons (Manual, Mod Env 1, Low, High ...), Active Voices, Hold and the like.

## 1.1.0
Sharing sounds made easy: the SAVE window has two new buttons.
- **Folder** opens the folder with your own patches in Explorer, Finder or the file manager.
- **Import...** takes in patches from someone else: pick one or more `.peek` files, or a `.zip` of them. They show up in the list right away; a patch you already have is not replaced.

## 1.0.10
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.0.9
New: section zoom. Every section's name has a small magnifier - click the name and that section fills the window, sharp and fully playable, so knobs and labels are easy to read and hit on a small laptop screen. Click the X, next to the section or the name again to see the whole panel.

## 1.0.8
New: PEEK for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.0.7
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.0.6
(see the release page on GitHub)
