# Away-mission puzzles

This page gives the puzzle chain of each away mission: what the player must do on the planet or station, which objects and flags carry each step, how each step can fail, and which flags record the result. It picks up where [story-flow.md](story-flow.md) §3 stops. That page covers how each mission starts and how its ending changes the story; this one covers what happens in between.

Evidence tags as elsewhere: **[data]** read from the game's scripts; **[advice]** from the designers' own comment on a hint in the world's advice table (`w0WWa000.json`, field `comment`); **[inf]** inferred. Object ids are `WWSSII` (world, screen, index).

Each world's advice comments list the steps in the order the designers intended. Each puzzle section below starts from that list, then gives the objects that implement it.

---

## How puzzles are built

The same few patterns appear on every world [data]:

| Pattern | How it looks in the scripts |
|---|---|
| **Use X on Y** | Y's USE list has an entry with `other == X`. A wrong item falls through to the crew's stock "that doesn't work" line (`@95,34`). |
| **Pick up** | The GET list sets `+inventory`. Many GETs need the actor close (`near(…) <= d`); headless, the VM skips that check. |
| **Only a specialist can** | `who == 000006 'La Forge'` (or Data, Crusher…) in the condition. Others get nothing or a hint. |
| **Hidden state** | Flag objects, usually named in dashes or asterisks (`-cable cut?-`, `**Current Pattern`), hold puzzle state in their state byte. |
| **Phaser** | `p_WWSSII.json` holds the object's PhaserData lists: STUN, GTP (the setting between stun and kill) and KILL. The VM runs them with `ScriptVM.combat_event(id, 0/1/2)`. |
| **Countdowns** | An object's TIMER list runs every N seconds while it is active on the current screen ([script-vm.md](script-vm.md) §5). Scripts set `timer=Ns` to start a fuse and `timer off` to defuse it. |
| **Trigger spots** | Objects named `TS…` or `AS…` are invisible hotspots. Walking onto one USEs it. Most move the team to another screen. |
| **Advice** | An `ADVISOR` / `-adviser-` object walks a chain of `ADVICE TRIGGER n` flags and sets the screen's hint (SCREEN result `advice N`). The hint is what a crew member says when you TALK to them. |
| **Fail** | A crew member dies (REACTION kill), the mission's bad finish runs, or the game ends (SCREEN 254, [story-flow.md](story-flow.md) §2.5). |

Tools inside a world: the standard kit is the med tricorder `007000`, tricorder `007001`, phaser `007003` and med kit `007004`. The tricorder is the most-used item. Using it on something prints a reading (`~N`) or a line, and often sets a flag.

---

## Mertens Orbital Station (world 04)

**Goal:** save the station from the alien probe's damage before life support fails and the core has to be dumped. The result decides the good, medium or bad Mertens ending ([story-flow.md](story-flow.md) §3.1).

Steps from the advice comments [advice]:
1. Go to the injured doctor's room.
2. Go to the transporter room to beam up the cable.
3. Go to Station Administration.
4. Talk to Benyt about the code.
5. Go to Engineering.
6. Go to the lower shaft room.
7. Cut the cable, then tricorder the cable piece.
8. Have Bev use the med kit to wake the doctor.
9. Use the life-support panel to fix life support.
10. Repair the conduit and shut off power to conduit 3.
11. Get the phase inverter and the wave converter.
12. Talk to Griems with Geordi or Troi.

**Screens** (from the scripts' exits and panels) [data]:
- 1: beam-in point, with the transporter pad `040100`.
- 2: amphitheatre.
- 3: Dr. Benyt's room.
- 4: corridor to the turbolift.
- 5: Station Administration, with the holotable `040504`.
- 6: the central shaft, with the probe `040603 'strange machine'`.
- 7: power control, with the equipment cart.
- 8: main engineering, with Dr. Griems.
- Panel screens: 10 (transporter console), 11 (administration panel), 12 (power control panel), 13 (main engineering panel).

### Dr. Benyt and the cable

Benyt is trapped under a power cable (`040308 'big cable'`) [data]. There are three ways out:

| Action | Result |
|---|---|
| Phaser on **stun** on the cable (`p_040308` STUN) | Cuts it: `-cable cut?-` 1, cable state flag `040314` = 1. A loose piece of cable (`040300`) appears. |
| Phaser on **kill** (`p_040308` KILL) | Kills Benyt: dead woman `040309` shown, `040314` = 2, `040a01 lock-on` and `040a02 energize` reset, `04090f '-Benyt dies-'` runs. |
| **Transporter** (console, screen 10) | Tricordering the cable or Benyt gives the console a lock-on (`040a01`: 1 cable, 2 Benyt, 3 both). `040a01` USE asks "Select target for transporter lock." Energize (`040a02`) then beams the chosen target. |

Beaming the **cable piece** moves it to screen 1 (`040101`) and frees Benyt (`040210` / `04030c 'injured woman'`). Beaming **Benyt** runs the energize-state-2 path, which shows `040102 'dead woman'` on the pad and runs `-Benyt dies-`. The console's texts (`t_040a00`) include "WARNING! Power flux has caused loss of pattern information." [data].

Once she is free, the med kit wakes her (`040316` and the other `-medtric/… user-` timers, advice 11). Conversation `@4,0` (sits 2 and 5) then sets `040b02 'emergency systems'` to 1. That is the authorization code: the administration panel shows "Enter authorization code: 334L42. Access granted." (`^21`) [data].

### Life support and the power redirect

On the administration panel (screen 11), `040b02 'emergency systems'` at state 1 shows two buttons [data]:
- `040b03 'shutdown'` toggles an emergency shutdown (`^30` / `^31`).
- `040b04 'power redirect'` toggles `040b01 'status'`.

| `status` | Panel text | Effect |
|---|---|---|
| 0 → 1 | `^40` "Life support disconnected from main power. Operating on emergency power only. Life support is stable at minimum levels." | Disables life-support triggers 65–68 and zeroes their `5f034x` states; sets every advice flag. |
| 1 → 0 | `^41` "Connecting life support to main power. WARNING! …danger of failing…" | Re-arms triggers 65 and 67 |

A second press runs entry [1] (1 → 0) and then entry [2] in the same list, because nothing stops the list in between: `status` is 1 again, and the panel repeats `^40`. The redirect cannot be undone [data; dec `result_run_entries`, which tests each entry's condition when it comes to it].

**`status` decides the jettison ending:** `040901`'s GET list enables `t84 Medium Mertens` when it is 1 and `t83 Bad Mertens end` when it is 0 [data].

### The probe and the core repair

The probe (`040603 'strange machine'`, screen 6) guards the shaft. Walking in front of it hits the `-stun zone-` / `-kill zone-` hotspots, which make the four `gun port` objects stun or injure the walker [data].

1. **Drive the probe out.** On the power control panel (screen 12), `040c01 'temporary shutdown'` shows four groups. Group 3 (`040c04`) starts `-probe exit timer-`. `040c08 '-probe exit-'` then plays `probesc.fvf`, sets `-probe gone?-`, removes the probe and its zones, and exposes `040618 'damaged conduit'`, `04060c 'hull breach'` and `04060b 'hole in casing'` [data].
2. **Get the tools.** The equipment cart (screen 7) holds six parts:
   - the two that matter: `040704 'inverter coupling'` and `040708 'wave converter'`;
   - four others: `040701 'flux router'`, `040705 'pulse negator'`, `040709 'plasma shunt'`, `04070a 'graviton probe'`.

   La Forge can use the flux router on the holotable (`040504`) to show a hologram of the station.
3. **Ask Griems.** `@4,1` sit 5 (La Forge) and sit 7 (Troi) react to which tools you carry. Sit 5.4 activates the casing (`04060b` state 1) [data].
4. **Repair.** La Forge or Data, within 10, uses the inverter coupling on the casing (state 1 → 2), then the wave converter. That runs `040617 '-core repair-'`: next-warp movie, **trigger 133 `t85 Good Mertens`**, core timer 70 off [data].

### Running out of time

The crisis timers (story-flow §3.1) and the seven `-probe&jett timer-` objects force the jettison (`040901`) if the repair isn't done [data]:
- If the acting member is in main engineering when life support fails, `-LS fails-` kills Griems (`04061f`).
- The main engineering panel's touchbar (`040d01`) jettisons the core and starts the beam-out timer `040809`. If Griems has not been told, a warning plays first (`04080e`).

| Result | How | Trigger |
|---|---|---|
| Good | Core repaired | 133 |
| Medium | Core jettisoned with `status` 1 | 132 |
| Bad | Core jettisoned with `status` 0 | 131 |

---

## Morassia (world 03)

**Goal:** find Dr. Hyunh-Foertsch ("HF") at the Morassia zoo and catch the creature behind the disappearances. The team goes unarmed: trigger 53 takes the phaser away ([story-flow.md](story-flow.md) §3.2).

Steps from the advice comments; the screens are theirs [advice]:
1. Screen 3: go to the lab.
2. Screen 4: get the carcasses, put them on the biotable, use the sonic scope.
3. Screen 4: use the computer ("what was HF doing before she disappeared?"), and talk to Melas on the comm.
4. Screen 3: talk to Constable LLiksze.
5. Screen 4: talk to Iydia on the comm. Get the field units and the bioprobe.
6. Screens 6–8: go to the biotopes and get the microgenerator for the kiosks.
7. Fire up a kiosk to tell the field units where to go, then send them out.
8. Screen 4: examine the samples on the sonic scope, then talk to Zzolis on the comm.
9. Screen 9: go to the quarantine shelter, see Tzudan and talk to him, then the tricorder.
10. Screen 3: HF is about to show up. Get back to the entry room and wait for the constable and her minions.
11. Screen 10: go to the shuttle bay. Screen 5: use the shuttle. Screen 10: wait for LLiksze's signal, then rephase the energy.
12. Screen 9: go back to the quarantine shelter and listen to HF to catch the beast.
13. Go back to the constable with your conclusions.

### The carcasses (screen 4)

Three carcasses `030417`–`030419` go on the biotable (`030403`). Placing one names it: the myecordae mole, the frednorean boar, the kuojon gibbon. It also lights the sensor array [data].

### Field units and samples (screens 6–8)

There are three biotopes, and each has a kiosk map. Powering a kiosk with the microgenerator `03050c` lights its map [data]:
- the canyon: `03071b` power port;
- the bog forest: `030811` power port;
- the marine habitat (`03080d` habitat pools).

USEing a field unit on a site on the map sends the unit there, and the site's state becomes 1. The bioprobe `030414` used on the unit then puts that site's sample in the inventory and sets the site to 2. When a unit has visited every site in its biotope, its own state becomes 1 and the advice moves on [data]:

| Unit | Biotope sites → samples |
|---|---|
| A `030426` | crater `03061a` → **sunil**, pit `030620` → umblumba, caverns `030605` → genser |
| B `030427` | tunnel 1 → granger, **tunnel 2 `030715` → dyerwood**, tunnel 3 → comte, tunnel 4 → neerowolf |
| C `030428` | **jellycorals `030802` → edlen**, jellycorals `030819` → grath, `030804` → birkby, `030805` → kordic |

A unit sent to the wrong biotope stalls (the `… STALL` objects) and walks back [data].

Every sample can go under the sonic scope `03040c` (USE sample on scope), which uses it up. Only the three **bold** samples count: sunil, dyerwood and edlen each set a `… CHECK` flag and start `030437 'IYDIA AND SAMPLES'`. With all three, `030803 'FIRE ADIVCE!'` moves the advice on [data].

### Catching the creature (screen 9)

In the quarantine shelter, the harmonic collector `03090a` and consoles 1–3 (`030923`–`030925`) trap the sultis reptile `03090b` [data]:
1. **Console 2** starts the collector (state 1) and arms the reptile, which reaches state 2 after 10 s.
2. **Console 1** must be on (state 1) when the reptile arrives. The collector then goes to state 2. If it isn't, `SULTIS REVERSE CHK` undoes the step.
3. **Console 3**, with the collector at 2, finishes the catch (state 4, then 9). HF: "We did it! Now, what took you so long to find me?"

### End

HF's `@3,9` sit 0.80, "Beam us up.", ends the mission [data]. It:
- clears every sample and tool;
- enables Starfleet's lines `@5f,17` sit 16.1 and 3.1;
- beams the team up;
- enables `t3b Morassia Ending` (59);
- stops triggers 51 and 53.

`030312 'FINISH WORLD'` does the same, but nothing in the scripts uses it.

---

## Frigis I (world 05)

**Goal:** recover the Fifth Scroll from the Frigis temple ([story-flow.md](story-flow.md) §3.2). There is one test, the vault, and it decides success or failure.

Steps from the advice comments [advice]:
1. Talk to Laraq, the temple leaders and Stamblyr.
2. Investigate the Door of Enlightenment and talk to the Gatekeeper. Choose answers that admit your ignorance, then go through the door.
3. Look around screen 9 carefully. Translate the sign; look at it again and try to free Aelont.
4. Use the instrument panel, talk to Aelont and open the vault.
5. Do something for Madia, then for Stamblyr.
6. Use the transporter.
7. Examine the puzzle room, collect the orchestrions, look for overlapping patterns.
8. Open the door and take the manuscript.

### The Gatekeeper (`050a13`, `@5,13`)

He asks three of nine questions, chosen at random, and then always "Who are you?" [data]. A wrong answer moves `050a14 '-Incorrect Response'` from 0 to 1 to 2; after the third question a state of 1 or 2 ends the talk ("You are approaching enlightenment..." or "Your answers are inappropriate..."), sets it back to 0, and he can be asked again. Several wordings of each answer exist, one for each member of the team. The answers that count:

| Question | Right answer |
|---|---|
| Who was the Lawgiver? | ...but I have no personal knowledge of him. |
| Define your Prime Directive. | [It] doesn't have a single definition. Its interpretation depends on the circumstances. |
| Why are you here? | I'm beginning to wonder that myself. |
| By what right are you here? | I don't know if we have any right to be here at all. |
| What is the central principle of the Fifth Scroll? | Everybody seems to have a different interpretation. I am not sure what to believe. |
| Which of the sects has correctly interpreted the Fifth Scroll? | I don't have enough facts to answer that properly. |
| Why do you wish to pass through the Door of Enlightenment? | I don't know what is beyond it. |
| How can the sects be made to cooperate? | I have no idea. That would take a better diplomat than I am. |
| How does a person reach enlightenment? | I don't know. |
| Who are you? | There is no way I can easily answer that. |

After a right answer to the last one the door opens: `050a17` goes and `050a19`, the way through, comes.

### The puzzle room and the vault (screens 4 and 5)

Four orchestrions are collected at the room's points (`05044e`–`050451` → `05044a`–`05044d`). Each orchestrion lays its own path of floor tiles: `*Insert N` first clears the present one (`050444 '*Clear Current'`) and then sets `050443 '**Current Pattern'` to N. A path is what lets the team reach the next orchestrion [data]:

| Pattern | Made with | Within reach on it |
|---|---|---|
| 1 | the orchestrion the team brings (`05060f`) | `05044a` and `05044c` |
| 2 | `05044a` | `05044b` |
| 3 | `05044b` | - |
| 4 | `05044c` | `05044d` and the niche |
| 5 | `05044d` | - |

So 1 and then 4 is enough. While the pattern is 4, the niche `050400` accepts a talisman. `050454 '**Get talis'` gives two of them [data]:

| Talisman in the niche | Door | What happens |
|---|---|---|
| `050d06` | Blue (`050404`) | The door opens; screen 5 after 8 s |
| `050d07` | Yellow (`05043d`) | The door opens, and `05050a '[anim-manuscript]'` starts a **5 s fuse**. When it burns, the manuscript is gone and `050512 '**bad finish'` runs. |

Taking the manuscript (`050502` GET, or the `050504 'TS-manuscript'` hotspot) defuses the fire and puts `05050b` in the inventory. Its GET walks to `050511 '**good finish'` [data].

| Finish | Object | Trigger | `5f0619` |
|---|---|---|---|
| Scroll recovered | `050511` | 90 `t5a` | 1 |
| Scroll burnt | `050512` | 91 `t5b` | 2 |

Both finishes close the doors, remove the mission items and play the next warp movie [data]. Which door the designers meant as the "right" one is not stated [inf: the yellow door is the trap].

**Frigis II** (beamed as world 8, which loads the world 5 data) is mostly conversation. `@5,2` sit 15 and `@5,7` sit 5 give the team the isolinear rod `050114`, which Horst III needs. The rod programmer `050116` is set in the same conversation files [data].

---

## Horst III (world 07)

**Goal:** explore the Chodak site and bring back the star chart and the time standard ([story-flow.md](story-flow.md) §3.5).

Steps from the advice comments [advice]:
1. Explore the site as much as possible.
2. Use the phaser on the cave-in.
3. Look at the panel.
4. Use the isolinear rod on the panel.
5. Use the rod programmer on the isolinear rod.
6. Use the tricorder on the screen.
7. Examine everything here carefully.
8. Mission complete.

Two puzzles [data]:
- **The cave-in (screen 1).** Phaser GTP on `07010c 'rubble'` reveals `070103`. Phaser KILL on that opens `070102 'passageway'` and shows the rock pile `070107`.
- **The Chodak panel (screen 4).**
  1. USE the isolinear rod `050114` on `070402 'aperture'`. The rod (`070406`) goes in and leaves the inventory.
  2. USE the rod programmer `050116` on the rod. This lights `070403 'screen'` and sets `070400` to 1.
  3. USE the tricorder on the screen: **`5f0601 'Star Chart'` = 1**.

  Taking the rod back (USE with nothing) reverses the steps.

The time standard is in the investigation area (screen 3). Tricorder `070307 'instrument'`: **`5f0600 'Time Standard'` = 1**. Setup (`070100`) enables `t79 - Post Horst 2` [data].

---

## Allanor (world 02)

**Goal:** get into the Chodak installation on Allanor, find the Unity Device's location and get out alive ([story-flow.md](story-flow.md) §3.8). This is the biggest world: 481 objects and 45 advice entries.

Steps from the advice comments [advice]:
1. Find a way to remove the grille, then turn off the drone.
2. Point out the display panels.
3. Use the Chodak isolinear rod and program it, then access the database.
4. Turn on the drone repair facility.
5. Open the door and remove the logic inhibitor.
6. Turn on the charging station ("Is it safe to cross?").
7. Put the station online, then use the phaser to rupture the capacitor (and wait for it to drain).
8. Follow the aliens, then the Optimators. "These aliens won't deal with us."
9. The transporter is the only way out. Don't use the transporter, then use its control panel.
10. Deal with the security system: know how to disable the sensors, and leave before they come on again.
11. "We might be able to help the injured Chodak." "We're very close to goal." "Close to Cochrane field."
12. "Found the info, let's get out of here."

The same steps with their objects, as [the script of the playthrough](../../tools/playthrough/story.txt) does them [obs]:

| Screen | Step |
|---|---|
| 1 | Tricorder on `02010e`; the phaser at 15 on the three alloy seals of the grille (`020100`, `020109`, `020121`). The way to screen 3 is open. |
| 3 → 16 | The display panels `020303`. The isolinear rod `02010c` into the port `021016`, then the rod programmer `020112` on the rod. "Initialize System" (`021002`), "Activate Facility" (`021008`), "Access Database" (`021001`), "Dispatch Drone" (`021007`), and take the rod back (`02100d`). |
| 4 | Take the sheet of metal `020404` and wait until the drone is held (`020419` = 1). |
| 1 | At once: tricorder on the drone `02011e`, and take the logic inhibitor from it (`02011c`, which becomes `02012a`). |
| 5 | Tricorder on the alien device `020509`; put the inhibitor on the door `020506`; when the drone control `02050e` is 0, tricorder on the drone `02050a`; take the inhibitor back (`020507`). |
| 6 → 19 | The display panel `02060c`: rod into the port `021301`, programmer on it, "POWER OFF" (`021304`) and "STATION OFFLINE" (`021305`) to 1, take the rod. Wait until the capacitor `02060d` is 3. |
| 6 → 19 | The panel again, "POWER OFF" to 0. Wait for the capacitor at 1 and the drone `020604` at 2, then the phaser on the capacitor (4: ruptured). |
| 7 | Follow the aliens through `020602`. |

The objects that decide the outcome [data]:

| Event | Object | Effect |
|---|---|---|
| Tricorder the ashes on arrival (skill check `0x3500`, first two tries) | `02012d` → `02012b 'hazard reaction'` | Hazard lines (`@2,26` sits 10–11) |
| Tricorder the star chart (screen 15) | `020f19` | **`t22 Admin success`** (34) on, `t23` off; `5f0322` = 2 |
| The "sudden realization" at the schedule (screen 1) | `02011f 'TS-Schedule'` | **`t22`** on; `5f0322` = 1 |
| USE the lens with itself (`other == 020a06`; tricordered, it is a "disruptor") | `020a06` | `t23` failure state; the user is injured 15; then the `020a29 'Injury'` check |
| All of the team stunned in the firefight (screen 7) | `020708` | **Game over, code 2** |
| After an injury, no crew member is left in the away team | `020a29` / `020b0e` / `020c1b 'Injury'` | **Code 2**, 1 s later |
| The rod is taken while nobody is on screen 12 | `020c19` | **Code 2** with `chodesc.fvf`. With someone there, the team is healed instead. |
| `@2,9` sits 1 and 6 | `020817` / `020d0d 'Endgame'` → `021116` | Moves the team, then **code 2** after 20 s |
| The Optimator's transporter | `020812 '8-d'` | Sends the team, the Chodak master and the Optimators to screen 1 |
| Brodnack leaves | `020b1f 'Ts - Deact Chodak'` | `chodesc.fvf`; **`5f0626 'Chodak left Allanor'` = 1** |
| Phaser kill on the Chodak master or an Optimator | `p_020c06`–`08` | **Code 2** |

---

## The Unity Device (world 06)

**Goal:** reach the device's control centre with Admiral Brodnack (the Chodak) and Captain Pentara (the Romulan), pass the Guardian's tests, and refuse to use the device as a weapon. Picard leads; the team starts as Picard, Data, Worf and Butler (`060108` places them) [data].

Advice is thin (five entries: exterior bay, interior bay, use the transporter, "no report from the first person through") [advice]. The steps below come from the objects [data]:

1. **The bays (screens 1–2).** Tricorder the alien device (`060201`) to reveal it as a transporter. The warning hotspots `060217`–`060219` let the team react. Worf and Butler go through first and vanish (`060214` / `060215`).
2. **The leaders (screen 5).** Brodnack and Pentara arrive by shuttle (`060509`), and Picard talks with Pentara.
3. **The forcefield trap (screens 6, 12, 13).**
   - Forcefields surround the party (`060646`). Touching one zaps Picard (`060642`–`060645`, injure 1).
   - The God of the Disks (`060d0a`, screen 13) hands out a disk on each USE: `06062a`, then `060628`, then `060629`.
   - LOOKing at the field coil and both air gaps (`060c00`, `060c01`, `060c03`) gives the Revelation (`060c17`).
   - Picard puts the three disks in the air gap `060c03`. The forcefields, the beams and the zap hotspots go away, and a path opens (`06062f`).
4. **The test of turns (screen 6).** `060603 'Turn'` picks a victim each turn and hurts them (`060605 'Pick Victim'`).
   - Brodnack dies on his fifth hurt and Pentara on her fourth. Each drops disk halves (`060624`–`060627`).
   - Disk halves go into the receptacles (`060d05` / `060d06`) or are paired on each other.
   - **If Picard is the one hurt (`060610` state 0), `060619 'end of game'` ends the game: code 10.**
5. **The crossing (screen 7).** The artifact `060b02` lets one person at a time cross (state 0 Picard, 1 Pentara, 2 Brodnack).
6. **Stasis and the tower (screens 8, 9, 14).**
   - The panel `060e01` frees the creature that points the way ("The Unity Device control center lies in the tower beyond.").
   - Pentara may spring a trap (`060e05` / `060e07`, if `06050e 'friends w Pentara'` is 0).
   - **Picard walking to the tower with neither leader on screen 14 (`060e15`) ends the game: code 10.**
7. **The control centre (screens 10 and 15).** The Guardian (`@6,37` sit 15) warns of a Borg invasion fleet and offers the panel (screen 15):

| Panel choice | Result |
|---|---|
| "Eliminate Borg Race" (`060f06`) or "Destroy Borg Fleet" (`060f07`), with a leader present | `060a05 'choice made'` = 1, then `@6,37` sit 11 "You have failed…" The Guardian walks to `060a0b 'Bad ending ts'`: `finale1.fvf`, **code 10**. |
| "Deactivate panel without making choice?" Yes (`060f01` → `060f04 'done'`) | `choice made` = 0, then `@6,24` sit 3, then `060a0a 'Thanks'` |

`060a0a 'Thanks'` picks the Guardian's farewell by who is still alive on screen 10 [data]:
- both leaders: `@6,25`;
- Brodnack only: `@6,27`;
- Pentara only: `@6,26`;
- neither: `@6,28`.

Only `@6,25` and `@6,27` contain the move to **screen 16**. There, `061003 'Startup & End'` plays `finale1.fvf` and `finale2.fvf` and ends with **code 3 (the win, credits)**. `@6,26` and `@6,28` end in the Guardian's bad ending (code 10) or in `060a0c 'Picard assimilation'`, which leads there as well.

**The Guardian's last talk** (`@6,26`) [data]. "No. You ask too much." and "Wait... I've changed my mind." send the Guardian to `060a0b 'Bad ending ts'`. "I am ready." USEs `060a0c 'Picard assimilation'`, which makes the Guardian say "It is no use... You are not Chodak... Your essence is not compatible..." and then walk there too. So every answer ends with **code 10**.

---

## How the endings are reached

COMMAND WALK to an object that has a transition object sends the walker to the transition's spot and queues a USE of it for the walker's arrival (`object_perform_action` case 4 → `object_queue_delayed`, run by `Object::queue_op`) [dec]. `060a0b`'s transition is itself, so the Guardian's arrival runs the bad ending. Separately, "action squares" (walk_type 3) USE themselves for any walker that ends a walk in their region (`object_walk_done`, `Object::rebuild_presence`) [dec].
