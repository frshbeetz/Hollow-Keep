# v0.2.9 playtest checklist — The Dungeon Has A Voice

Before flashing, backup full internal flash + SD; erase disabled; do not initialize storage. Retain working 0.2.8.3. Start with low volume.

- [ ] Compile in existing Arduino environment; record program and global memory output, exact app capacity in System Status, audio stats via serial M. Confirm boot, correct v0.2.9 label, one startup theme, no resets or unexpected noises. 
- [ ] Existing internal/SD Campaign and Endless loads, coatings, fractional potions, archives; verify save, reboot, resume. Test without SD separately (do not remove mounted SD while powered).
- [ ] Music/ambience/effects/master separately, interface toggles, master zero silences all; leave settings, reboot, verify persistence. Restore defaults; no unexpected selection bounce/arrow mismatch.
- [ ] Greyhaven Shop, Inn, Temple, Guild, Lodgings, Town Gate, Keep entrance cues. Return from Shop submenus without repeating doorbell. Listen to music and quiet intervals; no obvious short loops.
- [ ] Ordinary enemy encounter and guardian/Depth Sentinel, sword/miss/ranged/hits/death, cast Divine/Arcane/Elemental, victory and reward. Listen for annoying overlaps. Compare pacing to silent firmware and to lab. Check whether sound on every hit or click is too frequent.
- [ ] Door, secret door, lever success (not replay when used), stairs both directions, successful lift, locked/failed actions, chest/trap, fountain/bottling, crystal, harvested mushrooms, rest, shrine, altar consecration, slot spin/loss/win, potion use, digging. Rare cues should feel distinct, not too loud.
- [ ] Long dungeon exploration with ambience, pauses and combat transitions; no constant footsteps. Note repetition, unnatural variation, balance, or missing cues. No sound should reveal undiscovered secrets.
- [ ] Repeated e-ink refresh and physical gamepad, Bluetooth controller, SD writes/loads, listen for clicks/dropouts/stalls; compare with v0.2.8.3. Record serial M after busy play and after an idle period.
- [ ] Safe shutdown with existing save, verify audio stops and farewell screen is retained. Power cycle and resume. Observe idle/play battery drain, amplifier heat/brownouts; stop on issues.

If sound seems too quiet/loud, include volume settings, whether music/ambience/effects are all active, and the event. If issues arise, master zero is immediate software mute; no need to reformat or initialize anything.
