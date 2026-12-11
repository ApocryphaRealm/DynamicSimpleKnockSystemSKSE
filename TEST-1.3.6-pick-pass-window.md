# Knock 1.3.6 - Pick the lock must not bring the knock box back (Nexus 181500060)

Profile: Njordlinger Test. Enable "test Dynamic Simple Knock System SKSE 1.3.6", disable "test ... 1.3.5" (rule 40), with mo2-ctl.
Log to watch: Documents\My Games\Skyrim Special Edition\SKSE\DynamicSimpleKnock.log - lines starting "pick:" and "... inside the pass window".
Confirm first: the log's Loading line says 1.3.6.

A. Plain lock (ESO Lockpick Menu as enabled in the profile; Ordinator off)
1. New disposable save in a town with a locked lived-in house (the spot used for the 1.3.5 Knock test 34ed works), night (set gamehour to 23), player NOT sneaking, at a locked lived-in house door (e.g. Whiterun, Carlotta's / Uthgerd's house door showing "Knock").
2. Press Activate -> EXPECTED: the knock box (Knock / Pick the lock / ... / Leave).
3. Choose Pick the lock -> EXPECTED: the lockpicking menu opens (ESO's or vanilla); the knock box does NOT reappear, before or after. Log: "pick: <door> handed to the player's own activation" then "pick: <door> pass window open for 3.0 s".
4. Leave the lockpicking menu (Esc) and press Activate again within about 1 s -> EXPECTED: lockpicking again, no knock box; log "the Activate button on <door> inside the pass window ... to the game".
5. Wait 5 s or more looking at the door, then press Activate -> EXPECTED: the knock box comes back (the window closed; log "pick: pass window on <door> closed").

B. Delayed re-activation (simulates a lock mod that re-activates the door a moment later)
6. Box -> Pick the lock -> leave the lockpicking menu. Within 2 s open the console, click the door (or prid <door id from the log>), type: activate player, close the console -> EXPECTED: lockpicking opens, the knock box does NOT; log "activation on <door> inside the pass window".
7. Repeat step 6 but wait 5 s before the console activate -> EXPECTED: now the knock box opens (normal press behaviour; proves the window ends).

C. Perk activate-choice box (Ordinator style - the most likely cause of the report)
8. Enable "test Ordinator - Perks of Skyrim 9.35.0" (restart needed), then in game: player.addperk 58209 (Seen This Before / Bypass Lock choice on locked doors).
9. At a locked house door: Activate -> knock box -> Pick the lock -> EXPECTED: the game's activate-choice box (Bypass Lock / the default) appears. Choose the DEFAULT (not Bypass Lock) -> EXPECTED: lockpicking opens; the knock box does NOT come back. Log: "the perk choice box's activation on <door> inside the pass window". On 1.3.5 this step reopens the knock box (the bug).
10. Choose Bypass Lock instead on another try -> EXPECTED: Ordinator's own Bypass Lock runs.

Falsified if: in step 3, 6 or 9 the knock box reappears on 1.3.6, or the lockpicking menu never opens.
Not ours if: with Knock disabled, step 9 also loops.
